// featherd: the only process that can change Feather's rules, XP and coins. Runs as root.
// Callers are identified by the kernel (SO_PEERCRED), not by anything they send:
//   the child account -> child operations only
//   the web account   -> parent sign-in, then parent operations with the session token
#include "game.hpp"
#include "sysctl.hpp"
#include "update.hpp"
#include "monitor.hpp"
#include "monitor_read.hpp"
#include <filesystem>
#include <cstdio>
#include <dirent.h>
#include <memory>
#include <iostream>
#include <mutex>
#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <pwd.h>
#include <regex>
#include <sys/file.h>
#include <atomic>
#include <crypt.h>
#include <shadow.h>
#include <thread>

static std::string ETC, VAR, RUN, SHELL_PATH, SHARE, UPDATER;
static const std::vector<std::string> BROWSERS = {"firefox", "firefox-esr", "chromium", "chrome", "seamonkey", "seamonkey-bin", "dillo", "links2",
                                                  "palemoon", "badwolf", "surf", "lynx", "w3m", "elinks", "netsurf-gtk", "epiphany"};
static const std::vector<std::string> SITES = {"wikipedia.org", "khanacademy.org", "python.org", "quran.com", "scratch.mit.edu"};
static const std::vector<std::string> GAMES = {"supertux2", "supertuxkart", "frozen-bubble", "extremetuxracer", "minetest", "luanti", "steam"};
// Helpers that may linger after logout. Anything else running as the child means the child is using the computer.
static const std::set<std::string> BACKGROUND = {"/usr/bin/pipewire", "/usr/bin/wireplumber", "/usr/bin/pulseaudio", "/usr/bin/dbus-daemon",
                                                 "/usr/bin/dbus-launch", "/usr/bin/dbus-run-session", "/usr/bin/ssh-agent", "/usr/bin/gpg-agent"};
// Seconds a locked session may run without its lock screen. Counted from login, so a slow start is not cut off.
constexpr double GRACE = 60;

static double mono() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

static json newDay() {
    return {{"date", dayString()}, {"used", 0.0}, {"bonus", 0}, {"launches", json::array()}, {"game_used", 0.0}, {"free_used", 0.0}, {"apps", json::object()}, {"hours", json::object()}, {"xp", 0}, {"lessons", 0}, {"read", false},
            {"rings_bonus", false}, {"code", false}};
}
static json newState() {
    json o = json::object();
    return {{"settings", {{"daily_minutes", 120}, {"weekend_minutes", 180}, {"day_max", 240}, {"week_max", 0}, {"game_day_max", 60}, {"game_week_max", 0}, {"bed_enabled", true}, {"bed_on", "21:30"}, {"bed_off", "06:00"},
                          {"allowed_sites", SITES}, {"blocked", BROWSERS}, {"games", GAMES}, {"only_installed", true}, {"game_minutes", 0},
                          {"apps", o}, {"file_types", json::array()}, {"review_files", true}, {"capture", true}}},
            {"study", {{"on", false}, {"from", 0.0}, {"paused_until", 0.0}, {"plan", json::array()}, {"apps", {"academic", "ilm", "build", "english", "arabic", "typing", "quran", "notes"}}}},
            {"held", json::array()}, {"approved", o}, {"audio", json::array()}, {"system_apps", nullptr},
            {"lock", {{"manual", false}, {"note", ""}}}, {"blocks", json::array()}, {"today", newDay()}, {"days", o}, {"xp", 0}, {"wallet", {{"g", 0}, {"s", 0}, {"b", 0}}},
            {"ready", json::array()}, {"chests", json::array()}, {"moments", json::array()}, {"calm", false}, {"owned", o}, {"skin", "gold"}, {"accent", ""}, {"wall", "dusk"}, {"mode", "dark"}, {"play_theme", "ink"}, {"widgets", "card"}, {"done", o}, {"step", o},
            {"streak", {{"count", 0}, {"last", ""}}}, {"streaks", o}, {"quests", json::array()}, {"requests", json::array()}, {"items", json::array()},
            {"messages", json::array()}, {"events", json::array()}, {"override_until", 0.0}, {"game_until", 0.0}, {"stars", o}, {"run", o},
            {"combo", 0}, {"stats", {{"correct", 0}, {"flawless", 0}, {"daily_wins", 0}}}, {"bosses", o}, {"trials", o}, {"badges", o}, {"battle", nullptr},
            {"subjects", json::array()}, {"exams", json::array()}, {"results", json::array()}, {"watch", o}, {"taken", o}, {"sitting", nullptr}, {"checks", o}, {"notes_read", o}, {"credit", o}, {"revised", o}, {"claims", o},
            {"update_by_itself", false}, {"update_child", false}, {"update_ask", true}, {"update_told", ""}, {"update_skipped", ""}, {"update_asked", ""}, {"lock_asked", 0},
            {"game_left", 0.0}, {"game_tags", o}, {"game_stats", o}, {"puzzles_solved", 0}};
}

static json hashPassword(const std::string &password, std::string saltHex = "") {
    if (saltHex.empty()) saltHex = randomHex(16);
    std::vector<unsigned char> salt;
    for (size_t i = 0; i + 1 < saltHex.size(); i += 2) salt.push_back((unsigned char)std::stoi(saltHex.substr(i, 2), nullptr, 16));
    unsigned char key[32];
    if (EVP_PBE_scrypt(password.data(), password.size(), salt.data(), salt.size(), 1 << 14, 8, 1, 64 << 20, key, sizeof key) != 1)
        throw std::runtime_error("scrypt failed");
    static const char *H = "0123456789abcdef";
    std::string hex;
    for (unsigned char c : key) { hex += H[c >> 4]; hex += H[c & 15]; }
    return {{"salt", saltHex}, {"key", hex}};
}

static std::string sniffText(const std::string &data) {
    auto starts = [&](const char *m) { return data.rfind(m, 0) == 0; };
    if (starts("%PDF-")) return "application/pdf";
    if (starts("\x89PNG")) return "image/png";
    if (starts("\xff\xd8\xff")) return "image/jpeg";
    if (starts("GIF8")) return "image/gif";
    if (starts("RIFF") && data.size() > 12 && data.compare(8, 4, "WEBP") == 0) return "image/webp";
    if (starts("ID3")) return "audio/mpeg";
    if (starts("OggS")) return "audio/ogg";
    if (data.size() > 8 && data.compare(4, 4, "ftyp") == 0) return "video/mp4";
    return data.find('\0') == std::string::npos ? "text/plain" : "";
}

static void writePrivate(const std::string &path, const json &data) {
    std::string tmp = path + ".tmp", text = data.dump(-1, ' ', false, json::error_handler_t::replace);
    int fd = open(tmp.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (fd < 0) throw std::runtime_error("cannot write " + tmp);
    size_t done = 0;
    while (done < text.size()) {
        ssize_t n = write(fd, text.data() + done, text.size() - done);
        if (n <= 0) { close(fd); throw std::runtime_error("cannot write " + tmp); }
        done += n;
    }
    fsync(fd);
    close(fd);
    if (rename(tmp.c_str(), path.c_str()) != 0) throw std::runtime_error("cannot replace " + path);
}

// ---------- reading request arguments safely ----------
static std::string str(const json &a, const char *k, const std::string &d = "") {
    if (!a.is_object() || !a.contains(k)) return d;
    return a[k].is_string() ? a[k].get<std::string>() : a[k].dump();
}
static long integer(const json &a, const char *k, long d) {
    if (!a.is_object() || !a.contains(k)) return d;
    if (a[k].is_number()) return (long)std::max(-1e15, std::min(1e15, a[k].get<double>()));
    if (a[k].is_string()) return std::stol(a[k].get<std::string>());
    throw std::invalid_argument("number");
}
static bool truth(const json &a, const char *k) {
    if (!a.is_object() || !a.contains(k)) return false;
    const json &v = a[k];
    return v.is_boolean() ? v.get<bool>() : v.is_number() ? v.get<double>() != 0 : v.is_string() ? !v.get<std::string>().empty() : !v.empty();
}
static std::string cut(const std::string &s, size_t n) {  // never splits a UTF-8 character
    if (s.size() <= n) return s;
    while (n && (s[n] & 0xC0) == 0x80) --n;
    return s.substr(0, n);
}
static void prepend(json &list, const json &item, size_t keep) {
    list.insert(list.begin(), item);
    while (list.size() > keep) list.erase(list.size() - 1);
}

#include "study.hpp"
#include "apps.hpp"
#include "journey.hpp"
#include "enforce.hpp"
#include "rules.hpp"
#include "salah.hpp"
#include "yawmi.hpp"
#include "review.hpp"
#include "screens.hpp"

struct Feather : Yawmi {
    uid_t webUid;
    gid_t webGid = 0;
    double storageAt = -1e9;
    bool netServiceUp = true;  // looked at every 20 seconds, for the dashboard
    int netRetries = 0;
    std::recursive_mutex lock;
    std::atomic<bool> copying{false};
    std::map<std::string, double> tokens, blockedUntil, blockedSeen;
    std::map<std::string, int> fails;
    double beatAt = 0, webSeen = 0, lastTick = mono(), savedAt = 0, readingAt = 0, lastBeatOk = -100;
    bool beatBreak = false, beatBusy = false, beatOpen = false;
    std::string beatApp;
    double updateLooked = 0, updateStarted = -1000, updateTried = 0, updateAutoTried = 0;

    double noDeskSince = 0, lastLeft = 0, refusedAt = -100;
    std::string installState, installName, installError;

    Feather(uid_t child, uid_t web) : webUid(web) {
        childUid = child;
        if (const passwd *p = getpwuid(child)) childName = p->pw_name;
        appDirs = envOr("FEATHER_APPDIRS", appDirs.c_str());
        s = newState();
        std::string text;
        bool hadNoMost = false, hadNoGameMax = false;   // progress from before there was a most in a day, of screen or games
        if (readFile(VAR + "/state.json", text)) {
            try {
                json saved = json::parse(text), settings = newState()["settings"];
                if (!saved.is_object()) throw std::runtime_error("not an object");
                if (saved.contains("settings")) settings.update(saved["settings"]);
                hadNoMost = saved.contains("settings") && !saved["settings"].contains("day_max");
                hadNoGameMax = saved.contains("settings") && !saved["settings"].contains("game_day_max");
                // from now on an update waits for the parent's yes, until they switch that off
                if (!saved.contains("update_ask")) saved["update_by_itself"] = saved["update_child"] = false;
                s.update(saved);
                s["settings"] = settings;
                keepDayMax(s["settings"]);   // an earlier version had none: four hours, or the longest normal day if more
                // 3.1: the purple wallpaper is the new starting one; a child who had never picked another gets it
                if (!saved.contains("study") && s["wall"] == "forest") s["wall"] = "dusk";
            } catch (const std::exception &) {
                rename((VAR + "/state.json").c_str(), (VAR + "/state.json.broken").c_str());
                s = newState();
            }
        }
        if (hadNoGameMax) keepFreePlay(s["settings"]);
        if (hadNoMost && today()["bonus"].get<int>() > 0)   // what was already added today stays
            today()["over_max"] = std::min(DAY, baseSeconds() + today()["bonus"].get<int>());
        rebuild();
        const std::string shipped = testMode() ? "" : SHARE + "/data/curriculum/class-9-10-science.json";
        startCurriculum(envOr("FEATHER_CURRICULUM", shipped.c_str()));
        activityDir = VAR + "/monitor";
        mkdir(activityDir.c_str(), 0700);
        if (const passwd *p = getpwuid(childUid)) {
            kidHome = p->pw_dir;
            childGid = p->pw_gid;
        }
    }

    // ---------- backups and updates ----------
    void keepBackup(const std::string &name) {
        mkdir((VAR + "/backups").c_str(), 0700);
        try {
            writePrivate(VAR + "/backups/" + name + ".json", s);
        } catch (const std::exception &e) {  // a full disk must not stop the rules
            std::cerr << "backup not written: " << e.what() << std::endl;
            return;
        }
        upd::trimBackups(VAR, "day-", 14);
        upd::trimBackups(VAR, "manual-", 5);
        upd::trimBackups(VAR, "before-", 5);
    }
    static std::string stamp() {
        time_t at = (time_t)nowSec();
        std::tm local{};
        localtime_r(&at, &local);
        char out[32];
        strftime(out, sizeof out, "%Y%m%d-%H%M%S", &local);
        return out;
    }
    // brings back progress and study material; today's screen time and any lock stay as they are
    void restoreBackup(const std::string &name) {
        std::string text;
        if (!upd::backupName(name) || !readFile(VAR + "/backups/" + name, text)) throw Refused{"That backup is gone."};
        json saved = json::parse(text, nullptr, false);
        if (saved.is_discarded() || !saved.is_object() || !saved.contains("xp")) throw Refused{"That backup cannot be read."};
        keepBackup("before-restore-" + stamp());
        json fresh = newState(), settings = fresh["settings"];
        if (saved.contains("settings")) settings.update(saved["settings"]);
        fresh.update(saved);
        fresh["settings"] = settings;
        keepDayMax(fresh["settings"]);
        if (saved.contains("settings") && !saved["settings"].contains("game_day_max")) keepFreePlay(fresh["settings"]);
        for (const char *k : {"today", "week", "saved_week", "saved_through", "lock", "override_until", "game_until", "game_left", "game_tags", "update_by_itself", "update_child", "update_ask", "update_told", "update_skipped", "update_asked", "lock_asked"}) fresh[k] = s[k];
        for (const char *k : {"journey", "market"})   // the parent's rules for ranks and tokens
            if (s.contains(k)) fresh[k] = s[k];
        for (const char *k : {"plan", "plan_rev", "goals", "screen_owed", "locks", "study", "held", "approved", "audio", "system_apps", "audit_ack", "screens", "blocks", "salah", "salah_days", "salah_full"})   // what the parent set stays
            if (s.contains(k)) fresh[k] = s[k];
        fresh["battle"] = nullptr;
        fresh["sitting"] = nullptr;
        if (fresh["today"].is_object()) fresh["today"].erase("passes_used");   // the passes came from the backup
        s = fresh;
        rebuild();
        log("Parent restored progress from a backup");
        message("Your parent restored your progress from a backup.", "notice");
    }
    void runUpdater(const char *what) {
        if (truth(upd::status(VAR), "busy") || mono() - updateStarted < 10) throw Refused{"The updater is already busy."};
        if (access(UPDATER.c_str(), X_OK) != 0) throw Refused{"The updater is not installed. Run install.sh again."};
        updateStarted = mono();
        if (!spawnDetached({UPDATER, what})) throw Refused{"The updater could not start."};
    }
    static std::string currentVersion() { return trim(fileText(SHARE + "/VERSION")); }
    // where updates come from: the address that came with the code, or the one the parent gave
    static json updateAddress() { return upd::readObject(ETC + "/update.json", json::object()); }
    static bool updatesSetUp() { return !upd::text(updateAddress(), "repo").empty(); }
    // only an address on GitHub is taken: "owner/name", or a link to it
    void setUpdateAddress(const json &a) {
        std::string repo = trim(str(a, "repo")), branch = trim(a.contains("branch") ? str(a, "branch") : "");
        repo = std::regex_replace(repo, std::regex("^(https?://)?(www\\.)?github\\.com/", std::regex::icase), "");
        repo = std::regex_replace(repo, std::regex("(\\.git)?/*$"), "");
        if (!repo.empty() && !std::regex_match(repo, std::regex("(?!\\.)[A-Za-z0-9_.-]{1,100}/(?!\\.)[A-Za-z0-9_.-]{1,100}")))
            throw Refused{"Give the repository as owner/name, or paste its GitHub address."};
        if (!branch.empty() && (!std::regex_match(branch, std::regex("[A-Za-z0-9_./-]{1,100}")) || branch.find("..") != std::string::npos))
            throw Refused{"That is not a branch name."};
        if (truth(upd::status(VAR), "busy")) throw Refused{"Wait for the update to finish."};
        json next = updateAddress();
        if (upd::text(next, "repo") == repo && upd::text(next, "branch") == branch) return;
        next["repo"] = repo, next["branch"] = branch;
        if (!next.contains("signed")) next["signed"] = false;
        writePrivate(ETC + "/update.json", next);
        chmod((ETC + "/update.json").c_str(), 0644);
        // what was found at the old address counts no more; the way back to the version before stays
        const json u = upd::status(VAR);
        mkdir((VAR + "/update").c_str(), 0700);
        writePrivate(VAR + "/update/status.json", json{{"state", "idle"}, {"previous", upd::text(u, "previous")}});
        unlink((VAR + "/update/last.json").c_str());
        s["update_told"] = "";
        updateTried = updateAutoTried = 0;
        log(repo.empty() ? "Parent took the update address away" : "Parent set updates to come from " + repo + (branch.empty() ? "" : ", branch " + branch));
    }
    json updateView(bool parent) {
        json u = upd::status(VAR);
        const json address = updateAddress();
        json out = {{"configured", updatesSetUp()}, {"repo", upd::text(address, "repo")}, {"branch", upd::text(address, "branch")}, {"current", currentVersion()}, {"available", upd::text(u, "available")},
                    {"ready", truth(u, "ready")}, {"notes", upd::text(u, "notes")}, {"published", upd::text(u, "published")},
                    {"state", upd::text(u, "state")}, {"error", upd::text(u, "error")}, {"checked_at", upd::number(u, "checked_at")},
                    {"busy", truth(u, "busy")}, {"child_may", s["update_child"]}, {"auto", s["update_by_itself"]},
                    {"waiting", upd::text(u, "waiting")}, {"progress", u.contains("progress") && u["progress"].is_number() ? u["progress"] : json(-1)}};
        const std::string next = upd::text(u, "available");
        out["skipped"] = !next.empty() && s["update_skipped"] == next;   // the parent said "Not this one"
        out["asked"] = !next.empty() && s["update_asked"] == next;       // the child asked for it
        out["parts"] = u.contains("parts") && u["parts"].is_array() ? u["parts"] : json::array();
        if (!parent) return out;
        out["apps"] = json::array();
        for (auto &p : scanPackages(appsRoot())) out["apps"].push_back({{"name", p.name}, {"version", p.version}});
        out["previous"] = trim(fileText(SHARE + ".previous/VERSION"));
        out["log"] = upd::readObject(VAR + "/update/log.json", json::array());
        return out;
    }
    void updateTick(bool loggedIn, double m) {
        if (m - updateLooked < 30) return;
        updateLooked = m;
        if (!updatesSetUp()) return;
        json u = upd::status(VAR);
        if (truth(u, "busy")) return;
        std::string next = upd::text(u, "available");
        bool ready = truth(u, "ready") && !next.empty();
        if (ready && s["update_told"] != next && s["update_child"].get<bool>() && !s["update_by_itself"].get<bool>()) {
            s["update_told"] = next;
            message("Version " + next + " is ready. Open Settings, then Update.", "info");
            dirty = true;
        }
        try {
            // once a day; if it could not reach GitHub, again in an hour
            if (nowSec() - upd::number(u, "checked_at") > 86400 && (updateTried == 0 || m - updateTried > 3600)) {
                updateTried = m;
                runUpdater("check");
            } else if (ready && s["update_by_itself"].get<bool>() && s["update_skipped"] != next && (updateAutoTried == 0 || m - updateAutoTried > 3600)) {
                // builds beside the child's work; the updater itself waits for a quiet moment to switch over
                const json sha = upd::text(u, "sha");
                bool failedBefore = u.contains("bad") && u["bad"].is_array() && std::find(u["bad"].begin(), u["bad"].end(), sha) != u["bad"].end();
                if (failedBefore) return;
                updateAutoTried = m;
                runUpdater("install");
            }
        } catch (const Refused &e) {
            std::cerr << "update: " << e.why << std::endl;
        }
    }

    // ---------- storage ----------
    void save(bool force = false) override {
        if (force || (dirty && (testMode() || mono() - savedAt > 4))) {  // not the wall clock, which can be set back
            writePrivate(VAR + "/state.json", s);
            dirty = false;
            savedAt = mono();
        }
    }
    // ---------- every use of the parent password, and what was done with it ----------
    // Kept in its own file, apart from the state: restoring a backup cannot wind it back, and no dashboard
    // action removes anything from it.
    std::string actor;                    // the device doing something with the parent password right now
    std::string outcome;                  // what really came of the parent's last change, for the page to say
    std::vector<std::string> actorLines;  // what was done, as the rules service says it
    std::map<std::string, std::string> deviceNames;
    void audit(const std::string &device, const std::string &text, bool local) {
        const std::string file = VAR + "/parent-log.jsonl";
        struct stat st;
        if (stat(file.c_str(), &st) == 0 && st.st_size > (4L << 20)) rename(file.c_str(), (VAR + "/parent-log.1.jsonl").c_str());
        const std::string line = json{{"at", (long)nowSec()}, {"device", device}, {"text", cut(text, 600)}, {"local", local}}.dump(-1, ' ', false, json::error_handler_t::replace) + "\n";
        int fd = ::open(file.c_str(), O_WRONLY | O_APPEND | O_CREAT | O_CLOEXEC, 0600);
        if (fd < 0) return;
        if (::write(fd, line.data(), line.size()) < 0) {}
        ::close(fd);
    }
    std::vector<json> auditRows() {
        std::vector<json> rows;
        for (const char *name : {"/parent-log.1.jsonl", "/parent-log.jsonl"}) {
            std::ifstream in(VAR + name);
            for (std::string l; std::getline(in, l);) {
                json row = json::parse(l, nullptr, false);
                if (row.is_object()) rows.push_back(row);
            }
        }
        std::reverse(rows.begin(), rows.end());
        return rows;
    }
    // Named from what the service can check itself: Tailscale says which of the parent's devices an address is.
    std::string deviceName(const std::string &ip) {
        if (ip.empty()) return "an unknown device";
        auto it = deviceNames.find(ip);
        if (it != deviceNames.end()) return it->second;
        std::string name;
        if (!testMode() && ip.find_first_not_of("0123456789.") == std::string::npos) {
            json who = json::parse(runCmd({"tailscale", "whois", "--json", ip}, 5).out, nullptr, false);
            if (who.is_object() && who.contains("Node") && who["Node"].is_object()) {
                const json &node = who["Node"];
                name = node.value("ComputedName", node.value("Name", std::string()));
            }
        }
        if (deviceNames.size() > 64) deviceNames.clear();
        return deviceNames[ip] = name.empty() ? "the device at " + cut(ip, 45) : cut(name, 60) + " (" + ip + ")";
    }
    // the things a parent can change, in words, so that each change is written down with its old and new value
    std::map<std::string, std::string> parentSettings() {
        std::map<std::string, std::string> out;
        const json &st = s["settings"];
        auto text = [](const json &v) { return v.is_string() ? v.get<std::string>() : v.dump(); };
        out["Screen time today"] = S(limitSeconds() / 60) + " min";
        out["Game time saved"] = S((int)(s["game_left"].get<double>() / 60)) + " min";
        out["Gold coins"] = S(num(s["wallet"], "g"));
        out["Silver coins"] = S(num(s["wallet"], "s"));
        out["Bronze coins"] = S(num(s["wallet"], "b"));
        out["Locked by parent"] = s["lock"].value("manual", false) ? "yes" : "no";
        out["Study mode"] = s["study"].value("on", false) ? "on" : "off";
        static const std::pair<const char *, const char *> NAMES[] = {{"daily_minutes", "School day limit (min)"}, {"weekend_minutes", "Weekend limit (min)"}, {"day_max", "Most in a day (min)"}, {"week_max", "Most in a week (min, 0: none)"}, {"game_day_max", "Games most in a day (min)"}, {"game_week_max", "Games most in a week (min, 0: none)"},
            {"bed_enabled", "Bedtime"}, {"bed_on", "Bedtime starts"}, {"bed_off", "Bedtime ends"}, {"weekend", "Weekend days"}, {"only_installed", "Only installed programs"},
            {"game_minutes", "Free game minutes"}, {"allowed_sites", "Allowed sites"}, {"blocked", "Blocked programs"}, {"games", "Programs counted as games"},
            {"file_types", "File types opened without asking"}, {"review_files", "Downloads wait for approval"}, {"capture", "Screenshots and recording by the child"}};
        for (auto &[key, name] : NAMES)
            if (st.contains(key)) out[name] = cut(text(st[key]), 200);
        if (st.contains("apps") && st["apps"].is_object())
            for (auto &[id, on] : st["apps"].items()) out["App " + nameOfApp(id)] = on.is_boolean() && on.get<bool>() ? "on" : "off";
        out["Study times"] = cut(s["study"]["plan"].dump(), 200);
        out["Study apps"] = cut(s["study"]["apps"].dump(), 200);
        return out;
    }
    // runs something that used the parent password, and writes down who did what
    template <class F> json audited(const std::string &device, bool local, const std::string &op, F run) {
        const auto before = parentSettings();
        actor = device;
        actorLines.clear();
        json result;
        try {
            result = run();
        } catch (...) {
            actor.clear();
            throw;
        }
        std::string did;
        for (auto &line : actorLines) did += (did.empty() ? "" : ". ") + line;
        std::string changes;
        const auto after = parentSettings();
        for (auto &[name, value] : after) {
            auto was = before.find(name);
            if (was != before.end() && was->second != value) changes += (changes.empty() ? "" : "; ") + name + ": " + was->second + " \u2192 " + value;
            else if (was == before.end()) changes += (changes.empty() ? "" : "; ") + name + ": " + value;
        }
        if (did.empty()) did = "Parent used " + op;
        audit(device, changes.empty() ? did : did + " (" + changes + ")", local);
        actor.clear();
        return result;
    }
    void log(const std::string &text) override {
        if (!actor.empty()) actorLines.push_back(text);
        prepend(s["events"], {{"at", (long)nowSec()}, {"text", text}}, 150);
        if (text.rfind("Stopped ", 0) != 0) activity("event", text);  // blocked tries are written by themselves
    }
    void message(const std::string &text, const std::string &kind = "parent") override {
        prepend(s["messages"], {{"id", randomHex(4)}, {"at", (long)nowSec()}, {"text", text}, {"kind", kind}, {"read", false}}, 30);
    }

    // ---------- a YouTube class, fetched by the download account ----------
    void download(const std::string &id) {
        if (closed(id)) throw Refused{"Your parent has locked this for now."};
        const std::string dir = testMode() ? envOr("FEATHER_YTDLP_DIR", (VAR + "/ytdlp").c_str()) : "/var/lib/feather-ytdlp";
        static passwd account;
        static bool have = false;
        if (const passwd *p = testMode() ? nullptr : getpwnam("feather-dl")) { account = *p; have = true; }
        if (!testMode() && !have) throw Refused{"The downloader is not set up on this computer. Ask your parent to run the installer again."};
        const std::string tool = testMode() ? envOr("FEATHER_YTDLP", (dir + "/venv/bin/yt-dlp").c_str()) : dir + "/venv/bin/yt-dlp";
        const auto job = downloadStart(id);
        const passwd *as = testMode() ? nullptr : &account;
        std::thread([this, id, job, dir, tool, as] {
            yt::Result got;
            try {
                mkdir(dir.c_str(), 0755);
                if (!testMode()) yt::renew(dir, as);
                if (access(tool.c_str(), X_OK) != 0) got.error = "The downloader could not be installed. Is the internet working?";
                else got = yt::fetch(tool, dir, as, job.first, [this](int percent) {
                    std::lock_guard<std::recursive_mutex> g(lock);
                    downloaded = percent;
                });
            } catch (const std::exception &e) {
                got.error = e.what();
            }
            std::lock_guard<std::recursive_mutex> g(lock);
            try {
                downloadDone(id, job.second, got);
                save(true);
            } catch (const std::exception &e) {
                downloading.clear();
                std::cerr << "download failed: " << e.what() << std::endl;
            } catch (const Refused &e) {
                downloading.clear();
            }
        }).detach();
    }

    // ---------- password ----------
    void checkPassword(const std::string &password, const std::string &where) {
        // counted per place, so wrong guesses at the computer cannot lock the parent out of the dashboard
        double until = blockedUntil[where];
        if (nowSec() < until) throw Refused{"Too many wrong tries. Wait " + S((int)(until - nowSec() + 1)) + " seconds."};
        std::string text;
        if (!readFile(ETC + "/parent.json", text)) throw Refused{"No parent password is set yet."};
        json rec = json::parse(text, nullptr, false);
        if (rec.is_discarded() || !rec.contains("salt") || !rec.contains("key")) throw Refused{"No parent password is set yet."};
        std::string got = hashPassword(cut(password, 800), rec["salt"])["key"], want = rec["key"];
        if (got.size() != want.size() || CRYPTO_memcmp(got.data(), want.data(), got.size()) != 0) {
            int n = ++fails[where];
            if (n >= 5) {
                blockedUntil[where] = nowSec() + std::min(3600.0, 60.0 * std::pow(2, n - 5));
                log("Several wrong parent passwords were tried");
            }
            throw Refused{"That password is not right."};
        }
        fails[where] = 0;
    }

    // ---------- time rules ----------
    static constexpr int DAY = 86400, WARNING = 300;
    int dayLimit(int wd) {   // the day's own limit, in seconds; wd: 0 is Sunday
        json &st = s["settings"];
        bool weekend = st.value("weekend", "") == "fri-sat" ? (wd == 5 || wd == 6) : (wd == 6 || wd == 0);
        return st[weekend ? "weekend_minutes" : "daily_minutes"].get<int>() * 60;
    }
    // The most in a day is never less than a normal day.
    static void keepDayMax(json &st) {
        st["day_max"] = std::min(1440, std::max({st.value("day_max", 240), st.value("daily_minutes", 0), st.value("weekend_minutes", 0)}));
    }
    // Free game time the parent had already set stays, where it is more than the new hour a day.
    static void keepFreePlay(json &st) {
        st["game_day_max"] = std::min(1440, std::max(st.value("game_day_max", 60), st.value("game_minutes", 0)));
    }
    int baseSeconds() { return std::min(DAY, dayLimit(localNow().tm_wday)); }
    // The most today can hold: the parent's "Most in a day", or what they chose to go past it today, and never
    // more than 24 hours.
    int mostSeconds() {
        return std::min(DAY, std::max({baseSeconds(), s["settings"].value("day_max", 240) * 60, today().value("over_max", 0)}));
    }
    // ---------- the week, from Monday ----------
    static std::string mondayOf(const std::string &date) {
        const long day = prayer::dayNumber(date);
        return dateOf(day - mondayFirst(day));
    }
    // What has been used since Monday has a record of its own, so that a restart, a restored backup or a clock set
    // back gives none of it back. It goes by today's record, whose date only moves forward.
    json &week() {
        json &w = s["week"];
        const std::string date = today().value("date", dayString()), start = mondayOf(date);
        if (w.is_object() && w.value("start", "") >= start) return w;
        double screen = today().value("used", 0.0), game = today().value("game_used", 0.0);
        if (!w.is_object())   // progress from before there were weeks: this week's days on record count
            for (auto &[day, row] : s["days"].items())
                if (day >= start && day < date) screen += row.value("used", 0);
        w = {{"start", start}, {"screen", screen}, {"game", game}, {"over", 0}, {"over_game", 0}};
        dirty = true;
        return w;
    }
    // what the week still allows today, as a ceiling on today's limit; a whole day when there is no weekly maximum
    int weekRoom() {
        const int max = s["settings"].value("week_max", 0) * 60;
        if (!max) return DAY;
        const json &w = week();
        const double earlier = w["screen"].get<double>() - today()["used"].get<double>();
        return (int)std::max(0.0, std::min<double>(DAY, max + w.value("over", 0) - earlier));
    }
    // the most today can hold, by the day's maximum and by the week's: the lower one
    int ceilingSeconds() { return std::min(mostSeconds(), weekRoom()); }
    // The one place that says what today's limit is: the normal time plus what was added, and never past the most.
    // What is over it is not thrown away, so raising the maximum again gives it back.
    int limitSeconds() { return std::min(ceilingSeconds(), baseSeconds() + today()["bonus"].get<int>()); }
    json maximaView() {
        const json &st = s["settings"];
        const json &w = week();
        const int most = st.value("week_max", 0) * 60, games = st.value("game_week_max", 0) * 60;
        const int used = (int)w["screen"].get<double>(), played = (int)w["game"].get<double>();
        return {{"screen_week_used", used}, {"screen_week_left", most ? std::max(0, most + w.value("over", 0) - used) : -1},
                {"screen_week_spent", most > 0 && weekRoom() - (int)today()["used"].get<double>() < 60},
                {"game_week_used", played}, {"game_week_left", games ? std::max(0, games + w.value("over_game", 0) - played) : -1},
                {"game_room", (int)gameRoom()}, {"screen_week_binds", weekRoom() < mostSeconds()}, {"game_week_binds", games && gameWeekRoom() <= gameDayRoom()}};
    }
    static int secondsToMidnight() {
        const std::tm tm = localNow();
        return DAY - (tm.tm_hour * 3600 + tm.tm_min * 60 + tm.tm_sec);
    }
    // Adds screen time, but never past what is left of today, and never past the most in a day unless the
    // parent asked for that (past). Returns the whole minutes really added.
    int addScreen(int minutes, bool past = false) {
        json &t = today();
        const int used = (int)t["used"].get<double>(), limit = limitSeconds();
        const int most = std::min(past ? DAY : ceilingSeconds(), used + secondsToMidnight());
        const int give = std::min(minutes, std::max(0, most - std::max(limit, used)) / 60);
        if (give <= 0) return 0;
        // time already used past the limit is made good first, so that all of what was added can be used
        const int next = std::max(limit, used) + give * 60;
        if (next > mostSeconds()) t["over_max"] = next;
        if (const int room = weekRoom(); next > room) week()["over"] = week().value("over", 0) + next - room;
        // what was already added and is held back by a maximum stays
        t["bonus"] = std::max(t["bonus"].get<int>(), next - baseSeconds());
        t["added"] = t.value("added", 0) + give * 60;
        return give;
    }
    // whether adding this many minutes by hand would go past a maximum, and whether the week's is the one
    bool pastMost(int minutes) { return std::max(limitSeconds(), (int)today()["used"].get<double>()) + minutes * 60 > ceilingSeconds(); }
    bool weekBinds() { return weekRoom() < mostSeconds(); }
    static std::string hoursWords(int minutes) {
        return minutes < 60 ? S(minutes) + " min" : minutes % 60 ? S(minutes / 60) + " h " + S(minutes % 60) + " min" : S(minutes / 60) + " h";
    }
    bool inBedtime() {
        json &st = s["settings"];
        if (!st.value("bed_enabled", false)) return false;
        std::tm tm = localNow();
        char hm[8];
        std::strftime(hm, sizeof hm, "%H:%M", &tm);
        std::string now = hm, a = st["bed_on"], b = st["bed_off"];
        return a > b ? (a <= now || now < b) : (a <= now && now < b);
    }
    std::string lockReason() {
        if (s["lock"].value("manual", false)) return "parent";
        if (nowSec() < s["override_until"].get<double>()) return "";
        if (inBedtime()) return "bedtime";
        if (today()["used"].get<double>() >= limitSeconds()) return "time";
        return "";
    }
    // Screen time left unused becomes a pass: a part of it (the parent's percent) for each day that has ended,
    // also days the laptop stayed off. Only the day's own limit counts, never time that was added, so nothing is
    // saved twice. Each date gives one pass at most (saved_through only moves forward), and a day the parent
    // locked gives none.
    void savedTime(const json &ended) {
        const std::string now = dayString(), last = dateOf(prayer::dayNumber(now) - 1);
        const std::string through = s.value("saved_through", "");
        const int percent = jint("saved_pass_percent"), keeps = jint("token_days");
        long day = std::max(prayer::dayNumber(ended["date"].get<std::string>()), prayer::dayNumber(last) - 29);
        if (!through.empty()) day = std::max(day, prayer::dayNumber(through) + 1);
        int passes = 0, minutes = 0, unused = 0;
        for (; day <= prayer::dayNumber(last); ++day) {
            const std::string date = dateOf(day);
            if (!percent || s["lock"].value("manual", false)) break;
            int own = std::min(DAY, dayLimit((int)((day + 4) % 7))), used = 0;
            if (date == ended["date"]) own = std::max(0, own - ended.value("taken", 0)), used = (int)ended["used"].get<double>();
            // under a weekly maximum, only what the week still had room for could have been used
            json &claim = s["saved_week"];
            if (const std::string start = mondayOf(date); !claim.is_object() || claim.value("start", "") != start) {
                double before = 0;
                for (auto &[d, row] : s["days"].items())
                    if (d >= start && d < date) before += row.value("used", 0);
                claim = {{"start", start}, {"seconds", (int)before}};
            }
            if (const int most = s["settings"].value("week_max", 0) * 60) own = std::max(0, std::min(own, most - claim["seconds"].get<int>()));
            claim["seconds"] = claim["seconds"].get<int>() + std::max(own, used);
            const int saved = std::max(0, own - used) / 60, pass = saved * percent / 100;
            if (pass < 5) continue;
            const std::string until = keeps ? dateOf(day + keeps) : std::string();
            if (!until.empty() && until < now) continue;
            if (!savedPass()) {
                json fresh = newToken("screen", 0, false);
                fresh["saved"] = true;
                fresh["parts"] = json::array();
                Journey::tokens().push_back(fresh);
            }
            json *grows = savedPass();
            if (!grows) continue;
            (*grows)["parts"].push_back({{"day", date}, {"minutes", pass}, {"until", until}});
            sumParts(*grows);
            const std::string what = "Saved " + S(saved) + " minutes, added " + S(pass) + " to your Saved time pass";
            ledgerAdd(what, 0, json());
            log(what + " (" + date + ")");
            ++passes, minutes += pass, unused = saved;
        }
        s["saved_through"] = std::max(through, last);
        if (passes == 1) message("You saved " + S(unused) + " minutes of screen time: " + S(minutes) + " went onto your Saved time pass.", "info");
        else if (passes) message("You saved screen time on " + S(passes) + " days: " + S(minutes) + " minutes went onto your Saved time pass.", "info");
    }
    // Minutes taken from a pass and not used by the end of the day go back onto it. The day's own time, and what
    // was added by hand, count as used first.
    void returnUnused(const json &ended) {
        if (!ended.contains("passes_used") || !ended["passes_used"].is_array() || ended["passes_used"].empty()) return;
        const long day = prayer::dayNumber(ended["date"].get<std::string>());
        const int own = std::min(DAY, dayLimit((int)((day + 4) % 7)));
        const int spare = (own + ended.value("bonus", 0) - (int)ended.value("used", 0.0)) / 60;
        int back = std::max(0, spare), given = 0;
        const json &list = ended["passes_used"];
        for (size_t i = list.size(); i-- > 0 && back > 0;) {
            const int n = std::min(back, list[i].value("minutes", 0));
            if (n <= 0) continue;
            passBack(list[i], n);
            back -= n, given += n;
        }
        if (!given) return;
        ledgerAdd("Not used: " + S(given) + " minutes went back on your pass", 0, json());
        log(S(given) + " unused pass minutes went back");
        message(S(given) + " minutes you did not use went back onto your pass.", "info");
    }
    // days a streak may not yet count as missed: something done then still waits for the parent's yes
    std::set<std::string> heldDays(const std::string &app) {
        std::set<std::string> out;
        if (s.contains("claims"))
            for (auto &[key, c] : s["claims"].items())
                if (c.value("state", "") == "waiting" && (key.rfind("n:", 0) == 0 || key.rfind("read:", 0) == 0) && (app.empty() || c.value("app", "") == app))
                    out.insert(c.value("day", ""));
        for (auto &[id, p] : s["checks"].items())
            if (p.value("state", "") == "waiting" && (app.empty() || appOfCheck(id) == app)) out.insert(p.value("sent", ""));
        return out;
    }
    long daysMissed(json &row, const std::string &app, const std::string &yesterday) {
        const std::string last = row["last"].get<std::string>();
        if (!row["count"].get<int>() || last.empty() || last >= yesterday) return 0;
        const auto held = heldDays(app);
        long missed = 0;
        for (long d = prayer::dayNumber(last) + 1; d <= prayer::dayNumber(yesterday); ++d) {
            const std::string date = dateOf(d);
            missed += !held.count(date) && !(row.contains("days") && has(row["days"], date));
        }
        return missed;
    }
    void streakCheck() override {
        json &streak = s["streak"];
        const std::string yesterday = dayString(1);
        bool shielded = false;
        const std::string missedFrom = streak["last"].get<std::string>();
        if (const long missed = daysMissed(streak, "", yesterday)) {
            // one shield covers one missed day; without enough of them the streak ends and they are kept
            if (num(s["owned"], "shield") >= missed) {
                s["owned"]["shield"] = num(s["owned"], "shield") - (int)missed;
                streak["last"] = yesterday;
                shielded = true;
                log(missed == 1 ? "A streak shield kept the streak" : S((int)missed) + " streak shields kept the streak");
            } else
                streak["count"] = 0;
        }
        // an app's own streak ends the same way; a shield also saves those that were still going that day
        for (auto &[app, own] : s["streaks"].items()) {
            if (!daysMissed(own, app, yesterday)) continue;
            if (shielded && own["last"].get<std::string>() >= missedFrom) own["last"] = yesterday;
            else own["count"] = 0;
        }
        dirty = true;
    }
    // A day that was held open and then sent back, with later days already counted past it: a shield covers it,
    // or the streak starts again after it.
    void streakGap(const std::string &day, const std::string &app) override {
        auto cut = [&](json &row, const std::string &who) {
            if (!row.is_object() || !row["count"].get<int>() || day >= row["last"].get<std::string>() || !row.contains("days")) return false;
            const json &days = row["days"];
            if (days.empty() || has(days, day) || days[0].get<std::string>() > day || heldDays(who).count(day)) return false;
            int after = 0;
            for (auto &d : days) after += d.get<std::string>() > day;
            return after < row["count"].get<int>();
        };
        auto after = [&](json &row) {
            int n = 0;
            for (auto &d : row["days"]) n += d.get<std::string>() > day;
            return n;
        };
        const bool whole = cut(s["streak"], "");
        const bool shield = whole && num(s["owned"], "shield") > 0;
        if (shield) {
            s["owned"]["shield"] = num(s["owned"], "shield") - 1;
            log("A streak shield kept the streak");
        } else if (whole) s["streak"]["count"] = after(s["streak"]);
        if (s["streaks"].contains(app) && cut(s["streaks"][app], app) && !shield) s["streaks"][app]["count"] = after(s["streaks"][app]);
        dirty = true;
    }
    void rollDay() {
        json &t = today();
        if (t["date"].is_string() && dayString() <= t["date"].get<std::string>()) return;
        keepBackup("day-" + t["date"].get<std::string>());
        yawmiPrune();
        json apps = json::object();   // kept for the week view of Screen Time
        for (auto &[name, secs] : t["apps"].items()) apps[name] = (int)secs.get<double>();
        returnUnused(t);
        savedTime(t);
        s["days"][t["date"].get<std::string>()] = {{"used", (int)t["used"].get<double>()}, {"xp", t["xp"]}, {"apps", apps}};
        while (s["days"].size() > 14) s["days"].erase(s["days"].begin());  // keys are dates, oldest first
        s["today"] = newDay();
        s["ready_day"] = dayString();
        streakCheck();
        // minutes a goal still owes, as much as the new day can take
        if (const int owed = s.value("screen_owed", 0))
            if (const int got = screenReward(owed)) s["screen_owed"] = owed - got;
        dirty = true;
    }

    // ---------- rewards ----------
    json items() {
        json all = CONTENT["items"];
        // screen and game time are sold as tokens now; the comparison with the earlier version keeps the old pair
        if (!(testMode() && envOr("FEATHER_BOARD", "1") == "0"))
            for (size_t i = 0; i < all.size();)
                if (all[i]["kind"] == "game" || all[i]["kind"] == "time") all.erase(i);
                else ++i;
        for (auto &i : s["items"]) all.push_back(i);
        return all;
    }
    void pay(const json &cost, int sign = 1) {
        for (auto &[k, v] : cost.items()) s["wallet"][k] = s["wallet"][k].get<int>() - sign * v.get<int>();
    }

    // ---------- views ----------
    // in study mode only the parent's word, prayers, study mode itself and rewards reach the child; the rest waits
    static bool shownInStudy(const json &m) {
        const std::string k = m.value("kind", "");
        return k == "parent" || k == "notice" || k == "prayer" || k == "study" || k == "reward";
    }
    json studyMessages() const {
        json out = json::array();
        for (auto &m : s["messages"])
            if (shownInStudy(m)) out.push_back(m);
        return out;
    }
    json view(bool parent = false) {
        int xp = s["xp"], lv = levelOf(xp), rank = std::min(9, (lv - 1) / 5);
        json list = json::array();
        std::set<std::string> openNext;
        expireExam();
        for (auto &les : all) {
            std::string id = les["id"], track = les["track"];
            const bool shut = closed(id);
            bool done = s["done"].contains(id), locked = shut || (!done && openNext.count(track));
            if (!done && !shut) openNext.insert(track);
            json row = {{"id", id}, {"track", track}, {"title", les["title"]}, {"xp", les["xp"]}, {"mins", les["mins"]},
                        {"done", done}, {"locked", locked}, {"stars", num(s["stars"], id)}};
            if (shut) row["closed"] = true;
            if (les.contains("module"))
                for (const char *k : {"module", "chapter", "step"}) row[k] = les[k];
            if (les.contains("subject"))
                for (const char *k : {"subject", "kind", "chapter", "video"}) row[k] = les[k];
            if (les.contains("app")) row["app"] = les["app"];
            row["cards"] = les["cards"].size();
            list.push_back(row);
        }
        json requests = json::array(), events = json::array(), badges = json::array();
        for (size_t i = 0; i < s["requests"].size() && i < 20; ++i) requests.push_back(s["requests"][i]);
        for (size_t i = 0; i < s["events"].size() && i < 60; ++i) events.push_back(s["events"][i]);
        for (auto &b : CONTENT["badges"])
            badges.push_back({{"id", b[0]}, {"title", b[1]}, {"how", b[2]}, {"medal", b[3]}, {"coins", b[4]}, {"got", s["badges"].contains(b[0].get<std::string>())}});
        json &t = today();
        json v = {{"xp", xp}, {"level", lv}, {"rank", CONTENT["ranks"][rank]}, {"rank_i", rank}, {"xp_from", xpAt(lv)},
                  {"xp_to", xpAt(std::min(MAXLV, lv + 1))}, {"wallet", s["wallet"]}, {"ready", s["ready"]}, {"chests", s["chests"].is_array() ? s["chests"] : json::array()}, {"chest_inside", chestInside()}, {"moments", s["moments"].is_array() ? s["moments"] : json::array()}, {"calm", s.value("calm", false)}, {"owned", s["owned"]},
                  {"skin", s["skin"]}, {"accent", s["accent"]}, {"wall", s["wall"]}, {"mode", s["mode"]}, {"play_theme", s["play_theme"]}, {"widgets", s.value("widgets", "card")}, {"streak", s["streak"]["count"]}, {"streak_today", s["streak"]["last"] == t["date"]},
                  {"lessons", list},
                  {"quests", s["quests"]}, {"requests", requests}, {"items", items()}, {"messages", parent || !studyNow() ? s["messages"] : studyMessages()}, {"events", events},
                  {"settings", s["settings"]}, {"used", (int)t["used"].get<double>()}, {"limit", limitSeconds()}, {"day_max", ceilingSeconds()}, {"maxima", maximaView()}, {"today_xp", t["xp"]},
                  {"today_lessons", t["lessons"]}, {"read", t["read"]}, {"goal_xp", GOAL_XP}, {"apps", t["apps"]}, {"hours", t.value("hours", json::object())}, {"days", s["days"]},
                  {"lock", lockReason()}, {"lock_note", s["lock"]["note"]}, {"parent_online", nowSec() - webSeen < 30},
                  {"game_left", (int)gameLeft()}, {"game_running", game ? game->name : ""},
                  {"game_stats", s["game_stats"]}, {"puzzles_solved", s.value("puzzles_solved", 0)},
                  {"mult", multiplier()}, {"day", t["date"]}, {"puzzles", t.value("puzzles", json::object())},
                  {"puzzle_log", puzzleLog()}, {"puzzle_boards", t.value("puzzle_boards", json::object())}, {"arena", arena()}, {"badges", badges}};
        studyView(v, parent);
        v["learn"] = studyApps();
        for (auto &app : appIds()) v["streaks"][app] = streakOf(app);
        boardView(v, parent);
        journeyView(v, parent);
        salahView(v, parent);
        yawmiView(v, parent);
        v["update"] = updateView(parent);
        v["lock_asked"] = s["lock_asked"];
        v["claims"] = parent ? claimsWaiting() : json::array();
        v["reading_waiting"] = claimState("read:" + today()["date"].get<std::string>()) == "waiting";
        v["launches"] = t.value("launches", json::array());
        json shelf = json::array();
        for (auto &a : apps)
            if (a.game && (parent || (!tagOf(a.id).empty() && appAllowed(a.id)))) shelf.push_back({{"id", a.id}, {"name", a.name}, {"tag", tagOf(a.id)}});
        v["games"] = shelf;
        controlView(v, parent);
        if (parent) v["install"] = {{"state", installState}, {"name", installName}, {"error", installError}};
        if (parent) {
            json kept = json::array();
            for (auto &b : upd::backups(VAR)) kept.push_back({{"name", b.name}, {"at", (long)b.at}});
            v["backups"] = kept;
            v["health"] = upd::health();
            v["content"] = contentState();
            v["net_service"] = netServiceUp;
            v["monitor"] = monitorState();
            v["online"] = nowSec() - beatAt < 15;
            v["on_break"] = beatBreak;
            v["app"] = beatApp;
        }
        if (parent && !outcome.empty()) v["said"] = outcome, outcome.clear();
        return v;
    }

    bool isGamePackage(const std::string &id) {
        for (auto &pk : catalog().packages)
            if (pk.id == id) return pk.type == "game";
        return false;
    }
    // every app there is, in the three groups the dashboard shows
    std::vector<std::pair<std::string, std::string>> everyApp() {
        std::vector<std::pair<std::string, std::string>> out;
        for (auto &b : BUILT_IN) out.push_back({b.first, "feather"});
        for (auto &pk : catalog().packages) {
            bool seen = false;
            for (auto &x : out) seen = seen || x.first == pk.id;
            if (!seen && pk.type != "screens") out.push_back({pk.id, "feather"});
        }
        for (auto &a : apps)
            if (a.id.rfind("feather", 0) != 0) out.push_back({a.id, cameWithSystem(a.id) ? "system" : "added"});
        return out;
    }
    // sound files the parent allowed that are still there: their own uploads, then approved downloads
    json audioList() {
        json out = json::array();
        const std::string dir = MEDIA + "/audio";
        std::vector<std::string> names;
        if (DIR *d = opendir(dir.c_str())) {
            while (dirent *e = readdir(d))
                if (e->d_name[0] != '.' && audioName(e->d_name)) names.push_back(e->d_name);
            closedir(d);
        }
        std::sort(names.begin(), names.end());
        for (auto &n : names) out.push_back({{"name", n}, {"path", dir + "/" + n}, {"from", "parent"}});
        for (auto &x : s["audio"]) {
            const std::string path = x.get<std::string>();
            struct stat st;
            if (lstat(path.c_str(), &st) == 0 && S_ISREG(st.st_mode) && st.st_uid == childUid)
                out.push_back({{"name", path.substr(path.rfind('/') + 1)}, {"path", path}, {"from", "download"}});
        }
        return out;
    }
    void controlView(json &v, bool parent) {
        readApps(mono());
        json on = json::array();
        for (auto &[id, group] : everyApp())
            if (appAllowed(id)) on.push_back(id);
        v["apps_on"] = on;
        json blocks = json::array();   // what is blocked now, why, since when and until when
        for (auto &b : s["blocks"])
            if (b.value("until", 0.0) == 0 || nowSec() < b.value("until", 0.0)) {
                json row = b;
                const std::string what = b.value("what", "");
                row["name"] = what.rfind("app:", 0) == 0 ? nameOfApp(what.substr(4)) : "All " + what.substr(what.find(':') + 1) + " apps";
                row["apps"] = json::array();
                for (auto &[id, group] : everyApp())
                    if (!ALWAYS_ON.count(id) && (what == "app:" + id || what == "group:" + groupOf(id))) row["apps"].push_back(id);
                blocks.push_back(row);
            }
        v["blocks"] = blocks;
        v["study"] = {{"on", studyNow()}, {"starts", studyStarts()}, {"ends", studyEnds()}, {"apps", s["study"]["apps"]}};
        json held = json::array();
        for (auto &h : s["held"])
            held.push_back({{"id", h["id"]}, {"name", h["name"]}, {"path", h["path"]}, {"size", h["size"]}, {"at", h["at"]}, {"from", h["from"]}});
        v["held"] = held;
        v["audio"] = audioList();
        if (!parent) return;
        json list = json::array();
        for (auto &[id, group] : everyApp()) {
            const App *a = findApp(id);
            list.push_back({{"id", id}, {"name", nameOfApp(id)}, {"group", group}, {"on", appSwitch(id)}, {"fixed", ALWAYS_ON.count(id) > 0},
                            {"study", inStudyList(id)}, {"game", (a && a->game) || isGamePackage(id)}});
        }
        v["apps_list"] = list;
        json alerts = json::array();
        const double seen = s.value("audit_ack", 0.0);
        for (auto &row : auditRows()) {
            if (row.value("at", 0L) <= seen || alerts.size() >= 20) break;
            if (row.value("local", false)) alerts.push_back(row);
        }
        v["laptop_alerts"] = alerts;
        pruneScreens();
        v["screens"] = s["screens"];
        v["study"]["plan"] = s["study"]["plan"];
        v["study"]["manual"] = s["study"].value("on", false);
        v["file_types"] = s["settings"]["file_types"];
        v["review_files"] = s["settings"].value("review_files", true);
    }

    // ---------- child operations ----------
    json childOp(const std::string &op, const json &a, pid_t pid) {
        // Any program running as the child may ask these few. Everything else counts only from the desktop
        // itself, so that a script cannot earn XP and coins, answer a test or collect a reward.
        static const std::set<std::string> anyone = {"state", "api", "site_blocked", "game_on", "game_end", "brightness_key"};
        if (!anyone.count(op) && !isShell(pid) && !(testMode() && !std::getenv("FEATHER_SHELL")))
            throw Refused{"Only the Feather desktop may do this."};
        if (op == "state") return view();
        if (op == "heartbeat") {
            if (!isShell(pid)) throw Refused{"Only the Feather desktop may do this."};
            beatAt = nowSec();
            lastBeatOk = mono();
            beatBreak = truth(a, "break");
            beatApp = cut(str(a, "app"), 40);
            beatBusy = truth(a, "busy"), beatOpen = truth(a, "open");
            secretTyping = truth(a, "secret");
            noteDisplay(pid);
            return view();
        }
        if (op == "update_ask") {   // the child cannot install, only ask
            if (!isShell(pid)) throw Refused{"Only the Feather desktop may do this."};
            const json u = upd::status(VAR);
            const std::string next = upd::text(u, "available");
            if (!truth(u, "ready") || next.empty()) throw Refused{"There is nothing new to ask for."};
            if (s["update_asked"] != next) {
                s["update_asked"] = next;
                s["update_skipped"] = "";
                log("The child asked for version " + next);
                save(true);
            }
            return view();
        }
        if (op == "update_check" || op == "update_now") {
            if (!isShell(pid)) throw Refused{"Only the Feather desktop may do this."};
            if (!updatesSetUp()) throw Refused{"Updates are not set up yet. Ask your parent."};
            if (!s["update_child"].get<bool>()) throw Refused{"Ask your parent to update."};
            if (op == "update_now") {
                json u = upd::status(VAR);
                if (!truth(u, "ready")) throw Refused{"There is nothing new to install."};
                runUpdater("install");
                log("The update was started from this computer");
            } else
                runUpdater("check");
            save(true);
            return view();
        }
        if (op == "game_end") {  // Super+Esc: the child can always get the desktop back
            if (game) endGame(processes(), "", mono());
            return true;
        }
        if (op == "file_opened") {  // the Files app showing a picture or text itself; other programs are seen by the recorder
            if (!isShell(pid)) throw Refused{"Only the Feather desktop may do this."};
            std::string path = mon::clean(str(a, "path"), 400);
            passwd *kid = getpwuid(childUid);
            std::string home = kid ? std::string(kid->pw_dir) + "/" : "/nonexistent/";
            if (path.rfind(home, 0) == 0) path = path.substr(home.size());
            int f = ::open((VAR + "/monitor/files-" + dayString() + ".tsv").c_str(), O_WRONLY | O_APPEND | O_CLOEXEC | O_CREAT, 0600);
            if (f >= 0) {
                std::string line = std::to_string((long)nowSec()) + "\tchild\tFiles\topened\t" + path + "\t\t-1\t0\n";
                struct stat st;
                if (!path.empty() && fstat(f, &st) == 0 && st.st_size < 6 << 20 && write(f, line.data(), line.size()) < 0) {}
                close(f);
            }
            return true;
        }
        if (op == "brightness_key") {  // a keyboard key: one step, never below a tenth, so the screen cannot go black
            json now = sys::brightness(json());
            if (now.is_null()) return nullptr;
            long step = integer(a, "step", 0) > 0 ? 10 : -10;
            return sys::brightness(std::max(10L, std::min(100L, now.get<long>() + step)));
        }
        if (op == "game_on") return game && game->action;  // the session script waits on this before it redraws the desktop
        if (op == "api") {
            json apps = json::array();
            for (auto &[id, group] : everyApp()) apps.push_back({{"id", id}, {"group", groupOf(id)}, {"allowed", appAllowed(id)}});
            return {{"api", APP_API}, {"core", currentVersion()}, {"apps", apps}};
        }
        if (op == "app_done") {   // an app says its user finished something: Feather decides what it is worth
            if (!isShell(pid)) throw Refused{"Only the Feather desktop may do this."};
            return appDone(str(a, "app"), str(a, "item"));
        }
        if (op == "launched" || op == "tried" || op == "usb_list") {
            if (!isShell(pid)) throw Refused{"Only the Feather desktop may do this."};
            if (op == "launched") {   // the desktop says which app it just started, so its helpers count as it
                const pid_t started = (pid_t)integer(a, "pid", 0);
                Proc p;
                if (started > 1 && process(started, p) && appAllowed(str(a, "id"))) launched[p.sid] = str(a, "id");
                return true;
            }
            if (op == "tried") {   // something the desktop itself turned away
                const std::string name = cut(str(a, "name"), 60), why = cut(str(a, "why"), 80);
                if (!name.empty()) stopped(name, why.empty() ? "it is not allowed" : why, mono());
                return true;
            }
            return usbList(cut(str(a, "path"), 600));
        }
        if (op == "screen_failed") {   // an app's window could not be drawn: told to the parent once an hour
            if (!isShell(pid)) throw Refused{"Only the Feather desktop may do this."};
            const std::string name = cut(str(a, "name"), 40);
            if (!name.empty() && nowSec() - blockedSeen["screen:" + name] > 3600) {
                blockedSeen["screen:" + name] = nowSec();
                log("The " + name + " app could not open its screen. Please pass this on to whoever looks after Feather (version " + currentVersion() + ").");
                dirty = true;
            }
            return true;
        }
        if (op == "game_start" || op == "opened") {
            if (!isShell(pid)) throw Refused{"Only the Feather desktop may do this."};
            if (op == "opened") { opened(cut(str(a, "name"), 40), mono()); return true; }
            return startGame(str(a, "id"));
        }
        if (op == "chapter_open") {
            if (!isShell(pid)) throw Refused{"Only the Feather desktop may do this."};
            return chapterOpened(str(a, "chapter"));
        }
        if (op == "chapter_revise" || op == "check_revise") {
            if (!isShell(pid)) throw Refused{"Only the Feather desktop may do this."};
            return op == "chapter_revise" ? chapterRevise(str(a, "id")) : checkRevise(str(a, "id"));
        }
        if (op == "chapter_studied") {
            if (!isShell(pid)) throw Refused{"Only the Feather desktop may do this."};
            return chapterStudied(str(a, "chapter"));
        }
        if (op == "note_open" || op == "note_read" || op == "check_tick" || op == "check_send") {
            if (!isShell(pid)) throw Refused{"Only the Feather desktop may do this."};
            if (op == "note_open") return noteOpen(str(a, "id"));
            if (op == "note_read") return noteRead(str(a, "id"));
            if (op == "check_tick") return checkTick(str(a, "id"), (int)integer(a, "step", -1), truth(a, "on"));
            return checkSend(str(a, "id"));
        }
        if (op == "lesson") return lessonOpen(str(a, "id"));
        if (op == "class_download") {
            if (!testMode() && !isShell(pid)) throw Refused{"Only the Feather desktop may do this."};
            download(str(a, "id"));
            return true;
        }
        if (op == "class_open" || op == "class_report") {
            // only the desktop itself may say what was watched
            if (!isShell(pid)) throw Refused{"Only the Feather desktop may do this."};
            if (op == "class_open") return classOpen(str(a, "id"), mono());
            auto real = [&](const char *k) { return a.contains(k) && a[k].is_number() ? a[k].get<double>() : -1.0; };
            json out = classReport(str(a, "id"), real("from"), real("to"), real("duration"), mono());
            classPaid(str(a, "id"), out);
            save();
            return out;
        }
        if (op == "exam_start") return examStart(str(a, "id"));
        if (op == "exam_answer") return examAnswer(str(a, "id"), (int)integer(a, "step", -1), str(a, "value"));
        if (op == "exam_finish") {
            if (!s["sitting"].is_object() || s["sitting"]["id"] != str(a, "id")) throw Refused{"Open the exam again."};
            return finishExam();
        }
        if (op == "code_start" || op == "code_example" || op == "term_start") {
            if (!isShell(pid)) throw Refused{"Only the Feather desktop may do this."};
            if (op == "code_start") return codeStart(str(a, "id"), (int)integer(a, "step", -1), str(a, "source"));
            if (op == "code_example") return codeExample(str(a, "id"), (int)integer(a, "step", -1));
            return termStart(str(a, "id"), (int)integer(a, "step", -1));
        }
        if (op == "answer") {
            json out = lessonAnswer(str(a, "id"), (int)integer(a, "step", -1), str(a, "value"));
            save(out.value("finished", false) || out.value("failed", false));
            return out;
        }
        if (op == "battle_start") return battleStart(str(a, "id"));
        if (op == "battle_answer") return battleAnswer(cut(str(a, "value"), 200));
        if (op == "battle_quit") { s["battle"] = nullptr; dirty = true; return true; }
        if (op == "trial_start") return trialOpen(str(a, "id"));
        if (op == "trial_check") return trialCheck(str(a, "id"), str(a, "key"), a.value("outputs", json()));
        if (op == "code_ok") {
            tally("build", "programs", 1, "day");
            if (!today()["code"].get<bool>()) {
                today()["code"] = true;
                const int xp = studyXp(10);
                award(xp, "First working program today", "build");
                return {{"gained", xp}};
            }
            return {{"gained", 0}};
        }
        if (op == "reading_start") { readingAt = nowSec(); return true; }
        if (op == "reading_done") {
            const std::string key = "read:" + today()["date"].get<std::string>();
            if (today()["read"].get<bool>()) return {{"gained", 0}};
            if (claimState(key) == "waiting") return {{"waiting", true}, {"gained", 0}};
            if (readingAt == 0 || nowSec() - readingAt < (testMode() ? 1 : 60)) throw Refused{"Take your time. Read for at least a minute."};
            return claim(key, "Daily reading", "Qur'an", {{"spent", std::min(nowSec() - readingAt, 600.0)}, {"app", "ilm"}});
        }
        if (op == "salah_answer" || op == "salah_qadha") {
            if (!testMode() && !isShell(pid)) throw Refused{"Only the Feather desktop may do this."};
            if (op == "salah_answer") salahAnswer(str(a, "date"), str(a, "key"), str(a, "answer"));
            else salahQadha(str(a, "date"), str(a, "key"));
            return view();
        }
        if (op == "day_save") { daySave(a, false); save(true); return view(); }
        if (op == "day_delete") { dayDelete(str(a, "id"), false); save(true); return view(); }
        if (op == "day_tick") {
            json out = dayTick(str(a, "id"), truth(a, "on"), integer(a, "step", -1));
            save(true);
            return out;
        }
        if (op == "calendar") return calendarView(cut(str(a, "month"), 7), cut(str(a, "date"), 10), view());
        if (op == "chest_open") {
            if (!isShell(pid)) throw Refused{"Only the Feather desktop may do this."};
            return openChest(str(a, "id"));
        }
        if (op == "claim") {
            json total = json::object();
            for (auto &r : s["ready"])
                for (auto &[k, v] : r["c"].items()) total[k] = num(total, k) + v.get<int>();
            s["ready"] = json::array();
            pay(total, -1);
            save(true);
            return total;
        }
        if (op == "token_buy" || op == "token_use" || op == "profile_save" || op == "recap_seen" || op == "gift_open" || op == "moment_seen" || op == "calm") {
            if (!isShell(pid)) throw Refused{"Only the Feather desktop may do this."};
            if (op == "token_buy") return tokenBuy(str(a, "item"));
            if (op == "token_use") {
                // a token may end a "time is up" lock, and nothing else
                if (s["lock"]["manual"].get<bool>()) throw Refused{"Your parent has locked the computer."};
                if (inBedtime()) throw Refused{"Tokens do not work at bedtime."};
                if (studyNow()) throw Refused{"Tokens wait while study mode is on."};
                return tokenUse(str(a, "id"), (int)std::max(0L, std::min(1440L, integer(a, "minutes", 0))));
            }
            if (op == "profile_save") return profileSave(a);
            if (op == "recap_seen") season()["recap"] = nullptr;
            if (op == "moment_seen" && s["moments"].is_array()) {
                json &q = s["moments"];
                if (truth(a, "all")) q = json::array();
                else
                    for (auto it = q.begin(); it != q.end();) it = (*it)["id"] == str(a, "id") ? q.erase(it) : it + 1;
            }
            if (op == "calm") s["calm"] = truth(a, "on");
            if (op == "gift_open")
                for (auto &g : s["gifts"])
                    if (g["id"] == str(a, "id")) g["seen"] = true;
            dirty = true;
            save(true);
            return true;
        }
        if (op == "exchange") {
            std::string k = str(a, "coin");
            json &w = s["wallet"];
            if (k == "g") {  // break one gold into silver
                if (w["g"].get<int>() < 1) throw Refused{"You have no gold coin."};
                w["g"] = w["g"].get<int>() - 1;
                w["s"] = w["s"].get<int>() + 10;
            } else if ((k == "b" || k == "s") && w[k].get<int>() >= 10) {
                w[k] = w[k].get<int>() - 10;
                const char *up = k == "b" ? "s" : "g";
                w[up] = w[up].get<int>() + 1;
            } else
                throw Refused{"You need 10 of that coin."};
            save(true);
            return true;
        }
        if (op == "buy") return buy(str(a, "item"));
        if (op == "puzzle_solved" && !puzzlesAllowed()) throw Refused{"Puzzles are not open right now."};
        if (op == "puzzle_keep") return puzzleKeep(str(a, "puzzle"), str(a, "board"));
        if (op == "puzzle_solved") {   // the puzzle screens are part of the desktop; each puzzle pays once a day
            if (!testMode() && !isShell(pid)) throw Refused{"Only the Feather desktop may do this."};
            return puzzleSolved(str(a, "puzzle"), integer(a, "seconds", 0), integer(a, "hints", 0));
        }
        if (op == "quest_done") {
            for (auto &q : s["quests"])
                if (q["id"] == str(a, "id") && q["status"] == "open") {
                    q["status"] = "waiting";
                    log("Marked done, waiting for parent: " + q["title"].get<std::string>());
                    save(true);
                    return true;
                }
            throw Refused{"That quest is not open."};
        }
        if (op == "mode") {
            std::string m = str(a, "mode");
            if (m != "dark" && m != "light") throw Refused{"No such theme."};
            s["mode"] = m;
            save(true);
            return view();
        }
        if (op == "play_theme") {   // the colours of learning and games
            std::string name = str(a, "theme");
            if (name != "ink" && name != "teal" && name != "graphite") throw Refused{"No such theme."};
            s["play_theme"] = name;
            dirty = true;
            return true;
        }
        if (op == "widgets") {   // how the home widgets look
            std::string name = str(a, "style");
            if (name != "card" && name != "glass") throw Refused{"No such widget style."};
            s["widgets"] = name;
            dirty = true;
            return true;
        }
        if (op == "wall") {
            std::string w = str(a, "wall");
            if (w != "dusk" && w != "forest" && w != "alpine" && w != "meadow" && w != "dunes") throw Refused{"No such wallpaper."};
            s["wall"] = w;
            dirty = true;
            return true;
        }
        if (op == "clear_messages") {   // from the child's own list: one by its id, or all of them
            const std::string id = a.contains("id") ? str(a, "id") : std::string();
            json keep = json::array();
            for (auto &m : s["messages"])
                if (!id.empty() ? m["id"] != id : studyNow() && !shownInStudy(m)) keep.push_back(m);
            s["messages"] = keep;
            dirty = true;
            return view();
        }
        if (op == "read_messages") {
            for (auto &m : s["messages"])
                if (!studyNow() || shownInStudy(m)) m["read"] = true;   // what is waiting has not been seen
            dirty = true;
            return true;
        }
        if (op == "child_unlock") {   // coming back from a break: the child's own password, checked the way the login does
            if (!testMode() && !isShell(pid)) throw Refused{"Only the Feather desktop may do this."};
            passwd *kid = getpwuid(childUid);
            const spwd *sp = kid ? getspnam(kid->pw_name) : nullptr;
            const char *want = sp ? sp->sp_pwdp : nullptr;
            if (!want || !*want || *want == '!' || *want == '*') return {{"open", true}};   // no password to ask for
            const std::string password = str(a, "password");
            if (password.empty()) return {{"open", false}};
            const double until = blockedUntil["child"];
            if (nowSec() < until) throw Refused{"Too many wrong tries. Wait " + S((int)(until - nowSec() + 1)) + " seconds."};
            auto data = std::make_unique<crypt_data>();
            const char *got = crypt_r(cut(password, 500).c_str(), want, data.get());
            const size_t n = strlen(want);
            if (!got || strlen(got) != n || CRYPTO_memcmp(got, want, n) != 0) {
                if (++fails["child"] >= 5) { fails["child"] = 0; blockedUntil["child"] = nowSec() + 60; }
                throw Refused{"That password is not right."};
            }
            fails["child"] = 0;
            return {{"open", true}};
        }
        if (op == "parent_here") {
            // only the lock screen asks, so no script can lock the parent out by guessing wrong on purpose
            if (!testMode() && !isShell(pid)) throw Refused{"Only the Feather desktop may do this."};
            try {
                checkPassword(str(a, "password"), "computer");
            } catch (const Refused &) {
                audit("this laptop", "Wrong parent password at the lock screen", true);
                throw;
            }
            return audited("this laptop", true, "the lock screen", [&] {
                const int minutes = (int)std::max(5L, std::min(240L, integer(a, "minutes", 30)));
                if (!truth(a, "over") && pastMost(minutes)) return json({{"over", true}, {"max", ceilingSeconds() / 60}, {"week", weekBinds()}});
                grant(minutes, "Parent at the computer", truth(a, "over"));
                return json(true);
            });
        }
        if (op == "site_blocked") {
            std::string host = cut(str(a, "host"), 80);
            if (nowSec() - blockedSeen[host] > 60) {
                for (auto it = blockedSeen.begin(); it != blockedSeen.end();)
                    it = nowSec() - it->second >= 60 ? blockedSeen.erase(it) : std::next(it);
                if (blockedSeen.size() >= 6) return true;  // made-up names must not push the real history out
                blockedSeen[host] = nowSec();
                log("Browser stopped a site that is not allowed: " + host);
                dirty = true;
            }
            return true;
        }
        throw Refused{"Unknown request."};
    }

    json buy(const std::string &item) {
        json all = items();
        const json *it = find(all, item);
        if (!it) throw Refused{"That item is gone."};
        std::string kind = (*it)["kind"], id = (*it)["id"], title = (*it)["title"];
        const json &cost = (*it)["cost"];
        bool look = kind == "skin" || kind == "theme";
        if (look && num(s["owned"], id)) {
            const char *key = kind == "skin" ? "skin" : "accent";
            std::string val = (*it)[key];
            s[key] = s[key] == val ? (kind == "skin" ? "gold" : "") : val;
            save(true);
            return true;
        }
        if (levelOf(s["xp"]) < it->value("lv", 1)) throw Refused{"Reach level " + S(it->value("lv", 1)) + " first."};
        std::string need = it->value("need", "");
        if (!need.empty() && !s["bosses"].contains(need)) throw Refused{"Beat the " + (*find(bosses(), need))["title"].get<std::string>() + " first."};
        if ((kind == "heart" || kind == "clock") && num(s["owned"], kind) >= 3) throw Refused{"You can hold three at most."};
        if (kind == "shield" && num(s["owned"], kind) >= 2) throw Refused{"You can keep two streak freezes at a time."};
        for (auto &[k, v] : cost.items())
            if (s["wallet"][k].get<int>() < v.get<int>()) throw Refused{"Not enough coins yet."};
        bool asks = kind == "time" || kind == "family" || kind == "custom";
        if (asks)
            for (auto &r : s["requests"])
                if (r["item"] == id && r["status"] == "waiting") throw Refused{"Already waiting for your parent."};
        pay(cost);
        if (look) {
            s["owned"][id] = 1;
            const char *key = kind == "skin" ? "skin" : "accent";
            s[key] = (*it)[key];
        } else if (kind == "shield" || kind == "heart" || kind == "clock")
            s["owned"][kind] = num(s["owned"], kind) + 1;
        else if (kind == "game")
            s["game_left"] = s["game_left"].get<double>() + 1200;
        else
            prepend(s["requests"], {{"id", randomHex(4)}, {"item", id}, {"title", title}, {"cost", cost}, {"kind", kind}, {"status", "waiting"},
                                    {"at", (long)nowSec()}}, 60);
        {
            json spent = json::object();
            for (auto &[k, v] : cost.items()) spent[k] = -v.get<int>();
            ledgerAdd("Bought: " + title, 0, spent);
        }
        log("Bought in the Fun Market: " + title);
        save(true);
        return true;
    }

    // The parent adds game time. Past a maximum only when they were asked (past, for today or this week), or it is
    // kept for another day (keep). Otherwise the question comes back and nothing is added.
    json grantGame(int minutes, bool past, bool keep) {
        const double need = gameLeft() + minutes * 60;
        if (need > gameRoom() && !keep) {
            if (!past) return {{"over", true}, {"week", gameWeekRoom() < gameDayRoom()}, {"max", (int)gameRoom() / 60}};
            if (const double room = gameDayRoom(); need > room) today()["over_game"] = today().value("over_game", 0) + (int)(need - room);
            if (const double room = gameWeekRoom(); need > room) week()["over_game"] = week().value("over_game", 0) + (int)(need - room);
            log("Parent added game time past a maximum");
        }
        s["game_left"] = s["game_left"].get<double>() + minutes * 60;
        return nullptr;
    }

    int grant(int minutes, const std::string &who, bool past = false) {
        const bool beyond = pastMost(minutes), weekly = weekBinds();
        const int got = addScreen(minutes, past);
        const std::string why = !beyond || past ? "today has no room for more time"
                              : weekly ? "this week's maximum is " + hoursWords(s["settings"].value("week_max", 0))
                                       : "today's maximum is " + hoursWords(mostSeconds() / 60);
        if (inBedtime())   // past bedtime until the time asked for, but not into tomorrow
            s["override_until"] = std::min(nowSec() + secondsToMidnight(), std::max(nowSec(), s["override_until"].get<double>()) + minutes * 60);
        s["lock"] = {{"manual", false}, {"note", ""}};
        outcome = got == minutes ? "Added " + S(got) + " minutes" : got ? "Added " + S(got) + " of " + S(minutes) + " minutes: " + why : "Nothing added: " + why;
        log(who + " added " + S(got) + " minutes" + (got && beyond && past ? weekly ? ", past this week's maximum" : ", past today's maximum" : "") + (got < minutes ? " (" + S(minutes) + " asked: " + why + ")" : ""));
        save(true);
        return got;
    }

    // ---------- the pictures of other programs, for the parent's page ----------
    // Only files under the system's own folders are read: a launcher the child wrote cannot point at a private file.
    static std::string base64Of(const std::string &data) {
        static const char *A = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
        std::string out;
        for (size_t i = 0; i < data.size(); i += 3) {
            unsigned v = (unsigned char)data[i] << 16 | (i + 1 < data.size() ? (unsigned char)data[i + 1] << 8 : 0) | (i + 2 < data.size() ? (unsigned char)data[i + 2] : 0);
            out += A[v >> 18];
            out += A[(v >> 12) & 63];
            out += i + 1 < data.size() ? A[(v >> 6) & 63] : '=';
            out += i + 2 < data.size() ? A[v & 63] : '=';
        }
        return out;
    }
    static std::string iconFile(const std::string &icon) {
        if (icon.empty() || icon.size() > 200) return "";
        std::vector<std::string> tries;
        if (icon[0] == '/') tries.push_back(icon);
        else if (icon.find('/') == std::string::npos) {
            const bool named = icon.size() > 4 && (icon.rfind(".png") == icon.size() - 4 || icon.rfind(".svg") == icon.size() - 4);
            for (const char *dir : {"/usr/share/icons/hicolor/64x64/apps/", "/usr/share/icons/hicolor/48x48/apps/", "/usr/share/icons/hicolor/128x128/apps/",
                                    "/usr/share/icons/hicolor/96x96/apps/", "/usr/share/icons/hicolor/scalable/apps/", "/usr/share/icons/hicolor/256x256/apps/",
                                    "/usr/share/pixmaps/", "/usr/local/share/icons/hicolor/48x48/apps/"})
                if (named) tries.push_back(dir + icon);
                else
                    for (const char *ext : {".png", ".svg"}) tries.push_back(dir + icon + ext);
        }
        for (auto &t : tries) {
            const std::string real = realOf(t);
            struct stat st;
            if ((real.rfind("/usr/share/", 0) == 0 || real.rfind("/usr/local/share/", 0) == 0 || real.rfind("/opt/", 0) == 0)
                && stat(real.c_str(), &st) == 0 && S_ISREG(st.st_mode) && st.st_size > 0 && st.st_size < 64 * 1024)
                return real;
        }
        return "";
    }
    json appIcons() {
        readApps(mono());
        json out = json::object();
        size_t total = 0;
        for (auto &app : apps) {
            const std::string file = iconFile(app.icon);
            if (file.empty()) continue;
            const std::string data = fileText(file);
            const char *kind = data.size() > 8 && (unsigned char)data[0] == 0x89 ? "image/png" : file.size() > 4 && file.rfind(".svg") == file.size() - 4 ? "image/svg+xml" : nullptr;
            if (!kind || total + data.size() > 1500 * 1024) continue;
            total += data.size();
            out[app.id] = std::string("data:") + kind + ";base64," + base64Of(data);
        }
        return out;
    }

    // ---------- the login screen ----------
    // slimski shows two pictures; they are drawn again when what the profile card shows has changed. The drawing is
    // done by a separate program that is given only the card's words, never the records.
    pid_t loginPid = 0;
    double loginAt = -100;
    std::string loginDrawn, loginDrawing;
    static std::string loginTheme() { return envOr("FEATHER_LOGIN", testMode() ? "" : "/usr/share/slimski/themes/feather"); }
    void keepLogin(double m) {
        const std::string theme = loginTheme(), fresh = theme + "/.new";
        if (theme.empty()) return;
        if (loginPid > 0) {
            int status = 0;
            if (waitpid(loginPid, &status, WNOHANG) == 0) {
                if (m - loginAt > 60) kill(loginPid, SIGKILL);
                return;
            }
            loginPid = 0;
            if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
                for (const char *name : {"/background.png", "/panel.png"}) {
                    chmod((fresh + name).c_str(), 0644);
                    rename((fresh + name).c_str(), (theme + name).c_str());
                }
                // where the boxes are goes with the pictures, so an update cannot leave the two apart
                std::error_code copied;
                std::filesystem::copy_file(envOr("FEATHER_SHARE", "/usr/share/feather") + "/config/login/slimski.theme", theme + "/slimski.theme",
                                           std::filesystem::copy_options::overwrite_existing, copied);
                loginDrawn = loginDrawing;
            }
        }
        if (m - loginAt < 30) return;
        loginAt = m;
        const std::string card = publicCard().dump();
        if (card == loginDrawn) return;
        // the screen's size is read back from the picture the installer drew
        unsigned char head[24] = {0};
        if (FILE *f = fopen((theme + "/background.png").c_str(), "rb")) {
            if (fread(head, 1, sizeof head, f) != sizeof head) head[0] = 0;
            fclose(f);
        }
        if (head[0] != 0x89) return;
        const auto at = [&](int i) { return (head[i] << 24) | (head[i + 1] << 16) | (head[i + 2] << 8) | head[i + 3]; };
        const std::string size = std::to_string(at(16)) + "x" + std::to_string(at(20));
        passwd *kid = getpwuid(childUid);
        if (!kid) return;
        std::string name = kid->pw_gecos ? std::string(kid->pw_gecos).substr(0, std::string(kid->pw_gecos).find(',')) : "";
        if (name.empty()) name = kid->pw_name;
        loginDrawing = card;
        mkdir(fresh.c_str(), 0755);
        const std::string shellPath = envOr("FEATHER_SHARE", "/usr/share/feather") + "/bin/feather-shell";
        pid_t pid = fork();
        if (pid == 0) {
            execl(shellPath.c_str(), "feather-shell", "--render-login", fresh.c_str(), size.c_str(), name.c_str(), card.c_str(), (char *)nullptr);
            _exit(127);
        }
        if (pid > 0) loginPid = pid;
    }

    // ---------- the monitor ----------
    mon::Sampler sampler;
    pid_t monitorPid = 0;
    double monitorAt = -100;
    long alertsSeen() { return atol(fileText(VAR + "/monitor/seen").c_str()); }
    // The recorder is a process of its own, so a busy download never slows the rules down. It is started again if it stops.
    void keepMonitor(double m) {
        if (envOr("FEATHER_MONITOR", "1") == "0") return;
        if (monitorPid > 0 && waitpid(monitorPid, nullptr, WNOHANG) == 0) return;
        if (m - monitorAt < 10) return;
        if (monitorPid > 0) log("The activity recorder stopped and was started again");
        monitorAt = m;
        char *const argv[] = {(char *)"featherd", (char *)"--monitor", nullptr};
        pid_t pid = fork();
        if (pid == 0) {
            for (int f = 3; f < 1024; ++f) close(f);
            execv("/proc/self/exe", argv);
            _exit(127);
        }
        monitorPid = pid;
    }
    void stopMonitor() {
        if (monitorPid <= 0) return;
        kill(monitorPid, SIGTERM);
        for (int i = 0; i < 40 && waitpid(monitorPid, nullptr, WNOHANG) == 0; ++i) usleep(50000);
        monitorPid = 0;
    }
    json monitorOp(const std::string &op, const json &a) {
        std::string dir = VAR + "/monitor";
        if (op == "system") {
            std::map<std::string, std::string> names = {{"feather-shell", "Feather desktop"}, {"feather-browser", "Browser"}, {"featherd", "Feather service"},
                                                        {"feather-web", "Parent dashboard"}, {"tailscaled", "Tailscale"}};
            for (auto &app : apps)
                if (!app.program.empty()) names.emplace(baseOf(app.program), app.name);
            return sampler.sample(childUid, names, mono());
        }
        if (op == "net_seen") {
            mon::writeFile(dir + "/seen", std::to_string((long)nowSec()) + "\n");
            return true;
        }
        passwd *kid = getpwuid(childUid);
        std::string home = kid ? kid->pw_dir : "/nonexistent";
        if (op == "files_list") return mon::fileList(home, cut(str(a, "path"), 600));
        if (op == "files_get") {
            json got = mon::fileGet(home, cut(str(a, "path"), 600));
            if (got.is_null()) throw Refused{"That file cannot be shown here. Files over 8 MB stay on the computer."};
            return got;
        }
        mon::Query q;
        q.day = str(a, "day");
        if (!mon::validDay(q.day)) q.day = dayString();
        q.user = str(a, "user") == "all" ? "all" : "child";
        q.text = cut(str(a, "q"), 80);
        q.from = (int)std::max(0L, std::min(23L, integer(a, "from", 0)));
        q.to = (int)std::max(1L, std::min(24L, integer(a, "to", 24)));
        q.offset = std::max(0L, integer(a, "offset", 0));
        if (op == "net_log") return mon::netLog(dir, q);
        if (op == "files_log") {
            json out = mon::fileLog(dir, q);
            out["days"] = mon::days(dir);
            out["keep"] = mon::KEEP_DAYS;
            return out;
        }
        json out = op == "procs" ? mon::procLog(dir, q) : mon::netSummary(dir, q);
        out["day"] = q.day;
        out["days"] = mon::days(dir);
        out["keep"] = mon::KEEP_DAYS;
        out["stored"] = mon::userDiskBytes(dir);
        if (op == "net") {
            out["alerts"] = mon::alertList(dir, alertsSeen());
            json live = json::parse(fileText(RUN + "/monitor-live.json"), nullptr, false);
            if (live.is_object() && nowSec() - live.value("at", 0L) < 20) out["live"] = live;
        }
        return out;
    }
    // what happened on one day, newest first; the same thing tried again and again is one line with a count
    json activityLog(const json &a) {
        const std::string dir = VAR + "/monitor";
        std::string day = str(a, "day");
        if (!mon::validDay(day)) day = dayString();
        const bool blockedOnly = truth(a, "blocked");
        std::vector<json> rows;
        std::ifstream in(dir + "/activity-" + day + ".tsv");
        for (std::string l; std::getline(in, l);) {
            const size_t one = l.find('\t'), two = one == std::string::npos ? one : l.find('\t', one + 1);
            if (two == std::string::npos) continue;
            const long at = std::atol(l.c_str());
            const std::string kind = l.substr(one + 1, two - one - 1), text = l.substr(two + 1);
            if (blockedOnly && kind != "blocked") continue;
            if (!rows.empty() && rows.back()["text"] == text && at - rows.back()["at"].get<long>() < 600) {
                rows.back()["at"] = at;
                rows.back()["times"] = rows.back()["times"].get<int>() + 1;
                continue;
            }
            rows.push_back({{"at", at}, {"kind", kind}, {"text", text}, {"times", 1}});
        }
        std::reverse(rows.begin(), rows.end());
        const size_t offset = std::min<size_t>(rows.size(), std::max(0L, integer(a, "offset", 0)));
        json page = json::array();
        for (size_t i = offset; i < rows.size() && page.size() < 100; ++i) page.push_back(rows[i]);
        return {{"day", day}, {"rows", page}, {"total", rows.size()}, {"offset", offset}, {"days", mon::days(dir)}, {"keep", mon::KEEP_DAYS}};
    }
    json monitorState() {
        json alerts = mon::alertList(VAR + "/monitor", alertsSeen());
        json live = json::parse(fileText(RUN + "/monitor-live.json"), nullptr, false);
        bool running = live.is_object() && nowSec() - live.value("at", 0L) < 20;
        std::string last;
        for (auto &x : alerts["list"])
            if (x.value("new", false)) { last = x.value("text", ""); break; }
        return {{"unseen", alerts["unseen"]}, {"last", last}, {"recording", running && live.value("capture", false)}};
    }

    static json contentState() {
        json missing = json::array();
        for (auto &app : contentApps())
            if (contentMissing(MEDIA, app)) missing.push_back(app);
        json c = {{"root", MEDIA}, {"missing", missing}};
        struct statvfs d;
        if (missing.empty() && statvfs(MEDIA.c_str(), &d) == 0) {
            c["free"] = (double)d.f_bavail * d.f_frsize;
            c["total"] = (double)d.f_blocks * d.f_frsize;
        }
        return c;
    }

    // ---------- parent operations ----------
    json parentOp(const std::string &op, const json &a) {
        json &st = s["settings"];
        if (op == "overview") return view(true);
        if (op == "ping") {  // the web service asks this before it takes a file, and learns where to put it
            std::string id = a.is_object() && a.contains("topic") && a["topic"].is_string() ? a["topic"].get<std::string>() : "";
            if (id.empty()) return true;
            std::string app = folderOfTopic(id);
            if (app.empty()) throw Refused{"That topic is gone."};
            if (contentMissing(MEDIA, app)) throw Refused{"The classes disk is not connected."};
            return {{"app", app}};
        }
        if (op == "net" || op == "net_log" || op == "net_seen" || op == "procs" || op == "system" || op.rfind("files_", 0) == 0) return monitorOp(op, a);
        if (op == "screenshot") return takeScreen();
        if (op == "app_icons") return appIcons();
        if (op == "screen_view" || op == "screen_keep" || op == "screen_delete") return screenOp(op, a);
        if (op == "activity") return activityLog(a);
        if (op == "parent_log") {
            const std::vector<json> rows = auditRows();
            const size_t offset = std::min<size_t>(rows.size(), std::max(0L, integer(a, "offset", 0)));
            json page = json::array();
            for (size_t i = offset; i < rows.size() && page.size() < 100; ++i) page.push_back(rows[i]);
            return {{"rows", page}, {"total", rows.size()}, {"offset", offset}};
        }
        if (op == "file_preview") {
            for (auto &h : s["held"])
                if (h.value("id", "") == str(a, "id")) {
                    int fd = openHeld(h);
                    struct stat file;
                    std::string data;
                    if (fd >= 0 && fstat(fd, &file) == 0 && file.st_size <= mon::FILE_SHOWN) {
                        std::vector<char> buf(1 << 16);
                        for (ssize_t n; (n = read(fd, buf.data(), buf.size())) > 0 && (long)data.size() <= mon::FILE_SHOWN;) data.append(buf.data(), n);
                        close(fd);
                        return {{"name", h["name"]}, {"kind", sniffText(data)}, {"data", mon::base64(data)}};
                    }
                    if (fd >= 0) close(fd);
                    throw Refused{"That file cannot be shown here. Files over 8 MB stay on the computer."};
                }
            throw Refused{"That file is gone."};
        }
        if (op == "update_address") {
            // asked again here, so that a dashboard left open on a phone cannot be used to send updates elsewhere
            checkPassword(str(a, "password"), "dashboard");
            setUpdateAddress(a);
            save(true);
            return view(true);
        }
        if (op == "update_skip") {
            const json u = upd::status(VAR);
            const std::string next = upd::text(u, "available");
            if (next.empty()) throw Refused{"No update is waiting."};
            s["update_skipped"] = next;
            s["update_asked"] = "";
            log("Parent said no to version " + next);
            save(true);
            return view(true);
        }
        if (op == "update_check" || op == "update_install" || op == "update_rollback") {
            if (!updatesSetUp() && op != "update_rollback") throw Refused{"Add the address for updates first, under Software Update."};
            runUpdater(op == "update_check" ? "check" : op == "update_install" ? "install" : "rollback");
            if (op == "update_install") s["update_skipped"] = s["update_asked"] = "";
            if (op != "update_check") log(std::string("Parent asked for ") + (op == "update_install" ? "the update to be installed" : "the earlier version"));
            save(true);
            return view(true);
        }
        {
            json out;
            if (parentFiles(op, a, out)) { save(true); return out; }
        }
        made.clear();
        if (parentStudy(op, a) || parentApps(op, a) || parentAcademic(op, a) || planOp(op, a) || goalOp(op, a) || lockOp(op, a) || journeyOp(op, a)) {
            save(true);
            json v = view(true);
            if (!made.empty()) v["made"] = made;
            return v;
        }
        if (op == "game_tag") {
            const App *found = findApp(str(a, "id"));
            std::string tag = str(a, "tag");
            if (!found || !found->game || (tag != "puzzle" && tag != "action" && tag != "off")) throw Refused{"That game is not on the computer."};
            if (tag == "off") s["game_tags"].erase(found->id);
            else {   // choosing its type also switches it on
                s["game_tags"][found->id] = tag;
                st["apps"][found->id] = true;
            }
            log("Parent set " + found->name + " to " + (tag == "off" ? "not allowed" : tag + " game"));
        } else if (op == "game_time") {
            long n = integer(a, "minutes", 0);
            if (n < 5 || n > 240) throw Refused{"Give from 5 to 240 minutes."};
            if (json ask = grantGame((int)n, truth(a, "over"), truth(a, "keep")); !ask.is_null()) return ask;
            log("Parent added " + S((int)n) + " minutes of game time");
            message("Your parent gave you " + S((int)n) + " minutes of game time.", "notice");
        } else if (op == "game_install") {
            installGame(str(a, "name"));
        } else if (op == "update_options") {
            s["update_by_itself"] = truth(a, "auto");
            if (truth(a, "auto")) s["update_skipped"] = "";
            s["update_child"] = truth(a, "child");
            log(std::string("Parent ") + (s["update_child"].get<bool>() ? "let" : "stopped") + " the child update from Settings, automatic updates " +
                (s["update_by_itself"].get<bool>() ? "on" : "off"));
        } else if (op == "backup_now") {
            keepBackup("manual-" + stamp());
        } else if (op == "backup_restore") {
            restoreBackup(str(a, "name"));
        } else if (op == "lock") {
            bool on = truth(a, "on");
            s["lock"] = {{"manual", on}, {"note", on ? cut(str(a, "note"), 200) : ""}};
            if (on) s["override_until"] = 0.0;
            log(std::string("Parent ") + (on ? "locked" : "unlocked") + " the computer");
            if (!on) message("Your parent unlocked the computer.", "notice");
        } else if (op == "add_time") {
            int minutes = (int)std::max(5L, std::min(240L, integer(a, "minutes", 15)));
            if (const int got = grant(minutes, "Parent", truth(a, "over"))) message("Your parent added " + S(got) + " minutes.", "notice");
        } else if (op == "adjust") {   // the parent adds or takes away screen time, game time or coins; it counts at once
            const std::string what = str(a, "what");
            const long amount = std::max(-999L, std::min(999L, integer(a, "amount", 0)));
            if (!amount) throw Refused{"Say how much to add or take away."};
            std::string signedWord = amount > 0 ? "added " + S((int)amount) : "took away " + S((int)-amount);
            std::string unit;
            if (what == "screen") {
                unit = " minutes of screen time";
                json &t = today();
                if (amount > 0) signedWord = "added " + S(grant((int)std::min(240L, amount), "Parent", truth(a, "over")));
                else {   // never below nothing for the day
                    const int base = baseSeconds();
                    t["bonus"] = limitSeconds() - base;   // what was over the maximum is not what is taken from
                    const int before = t["bonus"].get<int>();
                    t["bonus"] = std::max(-base, before + (int)amount * 60);
                    // what was added before goes first; the rest comes out of the day's own time
                    const int gone = before - t["bonus"].get<int>(), added = t.value("added", 0), from = std::min(gone, added);
                    t["added"] = added - from;
                    t["taken"] = t.value("taken", 0) + gone - from;
                    if (t.value("over_max", 0)) t["over_max"] = limitSeconds();   // a pass cannot fill it up again
                }
            } else if (what == "game") {
                unit = " minutes of game time";
                if (amount > 0) {
                    if (json ask = grantGame((int)std::min(240L, amount), truth(a, "over"), truth(a, "keep")); !ask.is_null()) return ask;
                } else {   // bought time goes first, then today's free play
                    double take = -amount * 60.0, bought = std::min(take, std::max(0.0, s["game_left"].get<double>()));
                    s["game_left"] = s["game_left"].get<double>() - bought;
                    const double free = std::min(take - bought, freeLeft());
                    if (free > 0) today()["free_used"] = today().value("free_used", 0.0) + free;
                }
            } else if (what == "g" || what == "s" || what == "b") {
                unit = what == "g" ? " gold coins" : what == "s" ? " silver coins" : " bronze coins";
                s["wallet"][what] = std::max(0L, std::min(99999L, s["wallet"][what].get<long>() + amount));
            } else
                throw Refused{"Pick screen time, game time or a coin."};
            if (!(what == "screen" && amount > 0)) log("Parent " + signedWord + unit);   // grant() has its own line
            if (signedWord != "added 0") message("Your parent " + signedWord + unit + ".", "notice");
            dirty = true;
        } else if (op == "message") {
            std::string text = cut(trim(str(a, "text")), 300);
            if (text.empty()) throw Refused{"Write a message first."};
            message(text);
            log("Parent sent a message");
        } else if (op == "settings") {
            json next = st;
            for (const char *key : {"daily_minutes", "weekend_minutes"})
                if (a.contains(key)) next[key] = (int)std::max(0L, std::min(1440L, integer(a, key, 0)));
            for (const char *key : {"bed_on", "bed_off"})
                if (a.contains(key)) {
                    if (!std::regex_match(str(a, key), std::regex("([01]\\d|2[0-3]):[0-5]\\d"))) throw Refused{"Times look like 21:30."};
                    next[key] = a[key];
                }
            if (a.contains("bed_enabled")) next["bed_enabled"] = truth(a, "bed_enabled");
            std::string weekend = str(a, "weekend");
            if (weekend == "sat-sun" || weekend == "fri-sat") next["weekend"] = weekend;
            if (a.contains("only_installed")) st["only_installed"] = truth(a, "only_installed");
            if (a.contains("capture")) st["capture"] = truth(a, "capture");
            if (a.contains("game_minutes")) st["game_minutes"] = (int)std::max(0L, std::min(600L, integer(a, "game_minutes", 0)));
            for (std::string key : {"allowed_sites", "blocked", "games"}) {
                if (!a.contains(key)) continue;
                if (!a[key].is_array()) throw std::invalid_argument("list");
                json vals = json::array();
                for (auto &x : a[key]) {
                    std::string v = trim(x.is_string() ? x.get<std::string>() : x.dump());
                    if (v.empty() || vals.size() >= 100) continue;
                    for (char &c : v) c = std::tolower((unsigned char)c);
                    v = cut(v, 80);
                    if (key == "allowed_sites") {
                        v = std::regex_replace(v, std::regex("^https?://"), "");
                        v = v.substr(0, v.find('/'));
                        if (v.rfind("www.", 0) == 0) v = v.substr(4);
                        if (!std::regex_match(v, std::regex("[a-z0-9-]+(\\.[a-z0-9-]+)+"))) continue;
                    }
                    vals.push_back(v);
                }
                next[key] = vals;
            }
            const int most = next.value("day_max", 240), left = limitSeconds() - (int)today()["used"].get<double>();
            const int weekly = next.value("week_max", 0), gameDay = next.value("game_day_max", 60), gameWeek = next.value("game_week_max", 0);
            for (auto [key, top] : {std::pair<const char *, long>{"week_max", 10080}, {"game_day_max", 1440}, {"game_week_max", 10080}})
                if (a.contains(key)) next[key] = (int)std::max(0L, std::min(top, integer(a, key, 0)));
            if (a.contains("day_max")) next["day_max"] = (int)std::max(0L, std::min(1440L, integer(a, "day_max", 240)));
            const int asked = next.value("day_max", 240);
            keepDayMax(next);
            s["settings"] = next;
            auto most_words = [](int minutes) { return minutes ? hoursWords(minutes) : std::string("none"); };
            if (next["day_max"] != most) log("Parent set the most in a day to " + hoursWords(next["day_max"]));
            if (next["week_max"] != weekly) log("Parent set the most in a week to " + most_words(next["week_max"]));
            if (next["game_day_max"] != gameDay) log("Parent set the most game time in a day to " + hoursWords(next["game_day_max"])), today().erase("over_game");
            if (next["game_week_max"] != gameWeek) log("Parent set the most game time in a week to " + most_words(next["game_week_max"])), week()["over_game"] = 0;
            // a new maximum counts at once, and drops what was allowed past the old one; if it ends the day now,
            // there is still the usual warning
            if (next["day_max"] != most || next["week_max"] != weekly) {
                if (next["day_max"] != most) today().erase("over_max");
                if (next["week_max"] != weekly) week()["over"] = 0;
                const int used = (int)today()["used"].get<double>(), until = used + std::min(left, WARNING);
                if (nowSec() - beatAt < 15 && left > 0 && limitSeconds() < until) {
                    if (mostSeconds() < until) today()["over_max"] = until;
                    if (const int room = weekRoom(); room < until) week()["over"] = week().value("over", 0) + until - room;
                }
            }
            if (next["day_max"] != asked) outcome = "Most in a day is now " + hoursWords(next["day_max"]) + ", to match the normal limit";
            log("Parent changed the rules");
            message("Your parent changed the rules. Open Parent to see them.", "notice");
        } else if (op == "request") {
            json *found = nullptr;
            for (auto &r : s["requests"])
                if (r["id"] == str(a, "id") && r["status"] == "waiting") { found = &r; break; }
            if (!found) throw Refused{"That request is already answered."};
            bool ok = truth(a, "approve");
            if ((*found)["kind"] == "token") {
                const std::string id = (*found)["item"];
                if (ok) tokenApply(id, (*found).value("minutes", 0));   // if it cannot be used just now, the request stays open
                else if (json *t = token(id)) (*t)["state"] = "held";
            }
            const bool over = truth(a, "over");
            if (ok && (*found)["kind"] == "time" && !over && ceilingSeconds() - std::max(limitSeconds(), (int)today()["used"].get<double>()) < 60)
                throw Refused{std::string(weekBinds() ? "This week's" : "Today's") + " maximum is reached. Add it anyway, or say no to give the coins back."};
            (*found)["status"] = ok ? "approved" : "declined";
            json r = *found;
            std::string title = r["title"];
            if (!ok) pay(r["cost"], -1);
            else if (r["kind"] == "time") {
                const int got = grant(15, "Parent", over);
                if (got < 15) {   // what does not fit today is not lost
                    Journey::tokens().push_back(newToken("screen", 15 - got, false));
                    outcome = "Added " + S(got) + " minutes, and the other " + S(15 - got) + " are kept as a pass";
                }
            }
            log(std::string("Parent ") + (ok ? "approved" : "declined") + ": " + title);
            message(std::string(ok ? "Approved" : "Not this time, coins returned") + ": " + title, "notice");
        } else if (op == "give") {
            std::string coin = str(a, "coin");
            long n = integer(a, "n", 0);
            if ((coin != "g" && coin != "s" && coin != "b") || n < 1 || n > 500) throw Refused{"Pick a coin and a number from 1 to 500."};
            s["wallet"][coin] = s["wallet"][coin].get<int>() + (int)n;
            std::string name = coin == "g" ? "gold" : coin == "s" ? "silver" : "bronze";
            log("Parent gave " + S((int)n) + " " + name + " coins");
            message("Your parent gave you " + S((int)n) + " " + name + " coins.", "notice");
        } else if (op == "quest_add") {
            std::string title = cut(trim(str(a, "title")), 80);
            if (title.empty()) throw Refused{"Give the quest a name."};
            prepend(s["quests"], {{"id", randomHex(4)}, {"title", title}, {"detail", cut(str(a, "detail"), 300)},
                                  {"xp", (int)std::max(5L, std::min(100L, integer(a, "xp", 20)))}, {"status", "open"}}, 40);
            log("Parent added a quest: " + title);
            message("New quest from your parent: " + title, "notice");
        } else if (op == "quest_review" || op == "quest_delete") {
            size_t i = 0;
            while (i < s["quests"].size() && s["quests"][i]["id"] != str(a, "id")) ++i;
            if (i == s["quests"].size()) throw Refused{"That quest is gone."};
            std::string title = s["quests"][i]["title"];
            if (op == "quest_delete") {
                s["quests"].erase(i);
                log("Parent removed a quest: " + title);
            } else if (s["quests"][i]["status"] != "waiting")
                throw Refused{"That quest is not waiting."};
            else if (truth(a, "approve")) {
                s["quests"][i]["status"] = "done";
                award(s["quests"][i]["xp"], "Quest: " + title);
                message("Quest approved: " + title, "notice");
            } else {
                s["quests"][i]["status"] = "open";
                message("Have another go: " + title, "notice");
            }
        } else if (op == "item_add") {
            std::string title = cut(trim(str(a, "title")), 50), coin = str(a, "coin");
            long n = integer(a, "n", 0);
            if (title.empty() || (coin != "g" && coin != "s" && coin != "b") || n < 1 || n > 500)
                throw Refused{"Give a name, a coin and a price from 1 to 500."};
            while (s["items"].size() > 19) s["items"].erase(0);
            s["items"].push_back({{"id", "c" + randomHex(4)}, {"cat", "Family"}, {"kind", "custom"}, {"title", title},
                                  {"sub", "Your parent says yes first"}, {"cost", {{coin, (int)n}}}, {"lv", 1}});
        } else if (op == "item_delete") {
            json keep = json::array();
            for (auto &i : s["items"]) if (i["id"] != str(a, "id")) keep.push_back(i);
            s["items"] = keep;
        } else if (op == "power") {
            std::string action = str(a, "action");
            if (action != "off" && action != "reboot") throw Refused{"Unknown action."};
            log(std::string("Parent asked the computer to ") + (action == "off" ? "shut down" : "restart"));
            save(true);
            std::thread([action] { sleep(3); sys::power(action); }).detach();
        } else if (op == "day_save") {
            daySave(a, true);
        } else if (op == "day_delete") {
            dayDelete(str(a, "id"), true);
        } else if (op == "day_review") {
            dayReview(str(a, "date"), str(a, "id"), truth(a, "approve"), false);
        } else if (op == "approve_all") {   // everything the child says is done, in one go
            approveAll();
        } else if (op == "salah_save") {
            salahSave(a);
        } else if (op == "salah_set") {
            salahSet(str(a, "date"), str(a, "key"), str(a, "state"));
        } else if (op == "salah_seen") {
            s["salah_news"] = json::array();
        } else if (op == "salah_ok") {
            salahApprove(str(a, "date"), str(a, "key"));
        } else if (op == "block") {
            const std::string what = str(a, "what"), reason = cut(str(a, "reason"), 120);
            bool known = what == "group:study" || what == "group:build" || what == "group:play" || what == "group:tool";
            for (auto &x : everyApp()) known = known || (what == "app:" + x.first && !ALWAYS_ON.count(x.first));
            if (!known) throw Refused{"That cannot be blocked."};
            const long minutes = std::max(0L, std::min(integer(a, "minutes", 0), 60L * 24 * 30));
            json &blocks = s["blocks"];
            for (auto it = blocks.begin(); it != blocks.end();)   // one block for each thing: the new one replaces the old
                it = it->value("what", "") == what || (it->value("until", 0.0) > 0 && nowSec() >= it->value("until", 0.0)) ? blocks.erase(it) : it + 1;
            if (blocks.size() >= 60) throw Refused{"There are too many blocks. Lift some first."};
            blocks.push_back({{"id", randomHex(6)}, {"what", what}, {"reason", reason}, {"since", (long)nowSec()},
                              {"until", minutes ? (long)nowSec() + minutes * 60 : 0L}, {"by", "parent"}});
            log("Parent blocked " + what + (reason.empty() ? "" : ": " + reason));
        } else if (op == "unblock") {
            json &blocks = s["blocks"];
            bool found = false;
            for (auto it = blocks.begin(); it != blocks.end();)
                if (it->value("id", "") == str(a, "id")) {
                    log("Parent lifted the block on " + it->value("what", ""));
                    salahLifted(it->value("id", ""));
                    it = blocks.erase(it), found = true;
                } else ++it;
            if (!found) throw Refused{"That block is already lifted."};
        } else if (op == "app_switch") {
            const std::string id = str(a, "id");
            bool known = false;
            for (auto &x : everyApp()) known = known || x.first == id;
            if (!known || ALWAYS_ON.count(id)) throw Refused{"That app cannot be changed."};
            st["apps"][id] = truth(a, "on");
            log(std::string("Parent switched ") + (truth(a, "on") ? "on " : "off ") + nameOfApp(id));
        } else if (op == "study") {
            json &plan = s["study"];
            const bool on = truth(a, "on");
            if (on) {
                const bool already = studyNow();   // asked before it is switched on, or the answer is always yes
                plan["on"] = true;
                plan["from"] = nowSec() + (already ? 0 : 60);  // a minute to save the work that is open
                plan["paused_until"] = 0.0;
                log("Parent started study mode");
                if (plan["from"].get<double>() > nowSec()) warn("Study mode starts in a minute", "Save your work. Games and other apps will close.");
            } else {
                long ends = 0;
                plan["on"] = false;
                if (planned(0, &ends)) plan["paused_until"] = (double)ends;  // off means off for the rest of this stretch
                log("Parent stopped study mode");
            }
        } else if (op == "study_plan") {
            if (!a.contains("plan") || !a["plan"].is_array() || a["plan"].size() > 20) throw Refused{"That plan cannot be read."};
            json rows = json::array();
            for (auto &x : a["plan"]) {
                const std::string from = str(x, "from"), to = str(x, "to");
                if (!std::regex_match(from, std::regex("([01]\\d|2[0-3]):[0-5]\\d")) || !std::regex_match(to, std::regex("([01]\\d|2[0-3]):[0-5]\\d")))
                    throw Refused{"Times look like 16:00."};
                if (from == to) throw Refused{"The start and end are the same."};
                json days = json::array();
                for (auto &d : x.value("days", json::array()))
                    if (d.is_number_integer() && d.get<int>() >= 0 && d.get<int>() <= 6 && !has(days, std::to_string(d.get<int>()))) days.push_back(d.get<int>());
                if (days.empty()) throw Refused{"Pick at least one day."};
                rows.push_back({{"days", days}, {"from", from}, {"to", to}});
            }
            s["study"]["plan"] = rows;
            s["study"]["paused_until"] = 0.0;
            log("Parent changed the study times");
        } else if (op == "study_apps") {
            if (!a.contains("apps") || !a["apps"].is_array()) throw Refused{"That list cannot be read."};
            json rows = json::array();
            for (auto &x : everyApp())
                for (auto &want : a["apps"])
                    if (want == x.first) { rows.push_back(x.first); break; }
            s["study"]["apps"] = rows;
            log("Parent changed the study apps");
        } else if (op == "file_allow" || op == "file_delete" || op == "file_allow_all") {
            std::vector<std::string> ids;
            for (auto &h : s["held"])
                if (op == "file_allow_all" || h.value("id", "") == str(a, "id")) ids.push_back(h.value("id", ""));
            if (ids.empty()) throw Refused{"That file is gone."};
            for (auto &id : ids)
                for (size_t i = 0; i < s["held"].size(); ++i) {
                    if (s["held"][i].value("id", "") != id) continue;
                    json h = s["held"][i];
                    int fd = openHeld(s["held"][i]);
                    h = s["held"][i];
                    if (op == "file_delete") {
                        if (fd >= 0) unlink(h.value("path", "").c_str());
                        s["held"].erase(i);
                        log("Parent deleted the file " + h.value("name", ""));
                    } else if (fd >= 0)
                        release(fd, h);
                    else
                        s["held"].erase(i);
                    if (fd >= 0) close(fd);
                    break;
                }
        } else if (op == "file_types") {
            static const std::set<std::string> OK = {".pdf", ".docx", ".xlsx", ".pptx", ".odt", ".ods", ".odp", ".epub", ".txt", ".md", ".csv",
                                                     ".png", ".jpg", ".jpeg", ".gif", ".webp", ".mp3", ".ogg", ".wav", ".m4a", ".flac", ".mp4", ".mkv", ".webm", ".zip"};
            json rows = json::array();
            for (auto &x : a.value("types", json::array())) {
                std::string e = lower(trim(x.is_string() ? x.get<std::string>() : ""));
                if (!e.empty() && e[0] != '.') e = "." + e;
                if (e.empty()) continue;
                if (!OK.count(e)) throw Refused{"Files ending in " + e + " are always checked one by one."};
                if (!has(rows, e)) rows.push_back(e);
            }
            st["file_types"] = rows;
            for (auto &h : s["held"]) h["stamp"] = 0;  // look at the waiting ones again
            log("Parent changed which kinds of file open without asking");
        } else if (op == "audio_remove") {
            const std::string path = str(a, "path");
            json rows = json::array();
            for (auto &x : s["audio"])
                if (x != path) rows.push_back(x);
            s["audio"] = rows;
            if (path.rfind(MEDIA + "/audio/", 0) == 0 && path.find("/..") == std::string::npos) unlink(path.c_str());
            log("Parent removed an audio file");
        } else if (op == "password") {
            checkPassword(str(a, "old"), "dashboard");
            std::string fresh = str(a, "new");
            if (fresh.size() < 10) throw Refused{"Use at least 10 characters."};
            writePrivate(ETC + "/parent.json", hashPassword(fresh));
            tokens.clear();
            log("Parent password changed");
        } else
            throw Refused{"Unknown request."};
        save(true);
        return view(true);
    }

    // ---------- sticks: looked at for the child, and copied in to wait like a download ----------
    // "NAME/folder/file" under a plugged-in drive
    // the plugged-in drives; the tests stand a folder in for a stick
    static std::vector<std::pair<std::string, bool>> drives() {
        auto out = mon::extraMounts();
        const std::string stick = envOr("FEATHER_USB", "");
        if (!stick.empty()) out.push_back({stick, true});
        return out;
    }
    bool onDrive(const std::string &rel, std::string &top, std::string &rest) {
        const size_t cut = rel.find('/');
        const std::string name = rel.substr(0, cut);
        for (auto &[at, usb] : drives())
            if (usb && at.substr(at.rfind('/') + 1) == name) {
                top = at;
                rest = cut == std::string::npos ? "" : rel.substr(cut + 1);
                return rest.empty() || (rest[0] != '.' && rest.find("/.") == std::string::npos);
            }
        return false;
    }
    json usbList(const std::string &rel) {
        json rows = json::array();
        std::string top, rest;
        if (rel.empty()) {
            for (auto &[at, usb] : drives())
                if (usb) rows.push_back({{"name", at.substr(at.rfind('/') + 1)}, {"dir", true}, {"size", 0}});
            return {{"path", ""}, {"rows", rows}};
        }
        if (!onDrive(rel, top, rest)) throw Refused{"That drive is not plugged in."};
        int fd = openUnder(top, rest, O_RDONLY | O_DIRECTORY);
        DIR *d = fd < 0 ? nullptr : fdopendir(fd);
        if (!d) throw Refused{"That folder cannot be opened."};
        while (dirent *e = rows.size() < 500 ? readdir(d) : nullptr) {
            struct stat st;
            if (e->d_name[0] == '.' || fstatat(fd, e->d_name, &st, AT_SYMLINK_NOFOLLOW) != 0 || !(S_ISDIR(st.st_mode) || S_ISREG(st.st_mode))) continue;
            rows.push_back({{"name", e->d_name}, {"dir", S_ISDIR(st.st_mode)}, {"size", (long long)st.st_size}});
        }
        closedir(d);
        return {{"path", rel}, {"rows", rows}};
    }
    // Copying can take minutes from a slow stick to a hard disk. It runs outside the lock, so that time limits,
    // the dashboard and the desktop carry on; only the review of the finished file is done under it.
    json usbTake(const std::string &rel) {
        std::string top, rest;
        if (!onDrive(rel, top, rest) || rest.empty()) throw Refused{"That drive is not plugged in."};
        const int from = openUnder(top, rest, O_RDONLY);
        struct stat st;
        if (from < 0 || fstat(from, &st) != 0 || !S_ISREG(st.st_mode)) { if (from >= 0) close(from); throw Refused{"That file cannot be read."}; }
        if (st.st_size > (2LL << 30)) { close(from); throw Refused{"That file is too large to copy in."}; }
        const int dir = openUnder(kidHome, "Downloads", O_RDONLY | O_DIRECTORY);
        if (dir < 0) { close(from); throw Refused{"There is no Downloads folder."}; }
        std::string name = rest.substr(rest.rfind('/') + 1), use = name;
        int to = -1;
        for (int i = 2; i < 50 && (to = openat(dir, use.c_str(), O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC | O_NOFOLLOW, 0600)) < 0; ++i) {
            const size_t dot = name.rfind('.');
            use = dot == std::string::npos || dot == 0 ? name + " " + std::to_string(i) : name.substr(0, dot) + " " + std::to_string(i) + name.substr(dot);
        }
        close(dir);
        if (to < 0) { close(from); throw Refused{"It could not be copied."}; }
        struct One {  // one copy at a time
            std::atomic<bool> &flag; bool mine;
            ~One() { if (mine) flag = false; }
        } one{copying, !copying.exchange(true)};
        if (!one.mine) {
            close(from); close(to); unlink((kidHome + "/Downloads/" + use).c_str());
            throw Refused{"Another file is still being copied. Wait for it to finish."};
        }
        std::vector<char> buf(1 << 20);
        bool ok = true;
        for (ssize_t n; ok && (n = read(from, buf.data(), buf.size())) != 0;) ok = n > 0 && write(to, buf.data(), n) == n;
        ok = ok && fchown(to, childUid, childGid) == 0 && fchmod(to, 0644) == 0;
        close(from);
        close(to);
        const std::string path = kidHome + "/Downloads/" + use;
        if (!ok) { unlink(path.c_str()); throw Refused{"It could not be copied. Is there room on the disk?"}; }
        std::lock_guard<std::recursive_mutex> g(lock);
        rollDay();
        consider(path, "from a USB drive");
        save(true);
        return view();
    }

    // ---------- dispatch ----------
    json handle(uid_t uid, pid_t pid, const json &req) {
        std::string op = str(req, "op");
        if (req.contains("v") && req["v"].is_number() && req["v"].get<double>() > APP_API) throw Refused{"This app needs a newer Feather."};
        json a = req.contains("args") && req["args"].is_object() ? req["args"] : json::object();
        if (uid == childUid) {
            if (op == "net_list" || op == "net_connect" || op == "bt_list" || op == "bt_power" || op == "bt_toggle" || op == "brightness" || op == "power")
                return hardware(op, a);  // slow calls stay outside the lock
            if (op == "usb_take") {
                if (!isShell(pid)) throw Refused{"Only the Feather desktop may do this."};
                return usbTake(cut(str(a, "path"), 600));
            }
            std::lock_guard<std::recursive_mutex> g(lock);
            rollDay();
            return childOp(op, a, pid);
        }
        if (uid == webUid || uid == 0) {
            std::lock_guard<std::recursive_mutex> g(lock);
            rollDay();
            if (uid == 0 && op == "health") {
                const bool on = nowSec() - beatAt < 15;   // somebody is at the desktop
                return {{"version", currentVersion()}, {"busy", on && beatBusy && !beatBreak}, {"idle", !on || !beatOpen}};
            }
            // only the dashboard server may say where a request came from
            const std::string from = uid == webUid ? cut(str(req, "from"), 45) : "";
            if (op == "web_refused") {
                if (mono() - refusedAt > 60) {
                    refusedAt = mono();
                    audit("this laptop", "Tried to open the parent dashboard on the laptop itself (refused)", true);
                }
                return true;
            }
            const std::string device = uid == 0 ? "the laptop's administrator account" : deviceName(from);
            if (op == "login") {
                try {
                    checkPassword(str(a, "password"), "dashboard " + from);
                } catch (const Refused &e) {
                    audit(device, "Wrong parent password at the dashboard", uid == 0);
                    throw;
                }
                audit(device, "Signed in to the dashboard", uid == 0);
                std::string token = randomHex(32);
                for (auto it = tokens.begin(); it != tokens.end();) it = it->second <= nowSec() ? tokens.erase(it) : std::next(it);
                tokens[token] = nowSec() + 12 * 3600;
                log("Parent signed in to the dashboard");
                webSeen = nowSec();
                save(true);
                return {{"token", token}};
            }
            std::string token = req.contains("token") && req["token"].is_string() ? req["token"].get<std::string>() : "";
            if (token.empty() || !tokens.count(token) || tokens[token] < nowSec()) throw Refused{"signin"};
            if (op == "logout") {
                tokens.erase(token);
                webSeen = 0;
                return true;
            }
            webSeen = nowSec();
            static const std::set<std::string> READS = {"overview", "ping", "net", "net_log", "net_seen", "procs", "system", "files_list", "files_get", "files_log",
                                                        "activity", "file_preview", "parent_log", "update_check", "screen_view", "app_icons"};
            if (READS.count(op)) return parentOp(op, a);
            if (op == "audit_ack") {   // the alert can only be put away from here, and putting it away is written down too
                s["audit_ack"] = nowSec();
                audit(device, "Acknowledged the alert about the laptop", false);
                save(true);
                return view(true);
            }
            return audited(device, uid == 0, op, [&] { return parentOp(op, a); });
        }
        throw Refused{"This account may not use Feather."};
    }

    json hardware(const std::string &op, const json &a) {
        if (op == "net_list") {
            std::string service = sys::netService();
            if (service.empty()) throw Refused{"Wi-Fi can't be used: this computer's network service isn't running. Ask your parent."};
            return sys::netList(service);
        }
        if (op == "net_connect") return sys::netConnect(str(a, "id"), str(a, "passphrase"));
        if (op == "bt_list") return sys::btList();
        if (op == "bt_power") return sys::btPower(truth(a, "on"));
        if (op == "bt_toggle") return sys::btToggle(str(a, "id"));
        if (op == "brightness") return sys::brightness(a.value("value", json()));
        {
            std::lock_guard<std::recursive_mutex> g(lock);
            save(true);
        }
        return sys::power(str(a, "action"));
    }

    // ---------- games ----------
    double freeLeft() {
        return std::max(0.0, s["settings"]["game_minutes"].get<int>() * 60.0 - today().value("free_used", 0.0));
    }
    // what the maximums still allow to be played, by the day and by the week, whatever the time comes from
    double gameDayRoom() {
        const double most = s["settings"].value("game_day_max", 60) * 60.0 + today().value("over_game", 0);
        return std::max(0.0, std::min<double>(DAY, most) - today().value("game_used", 0.0));
    }
    double gameWeekRoom() {
        const int most = s["settings"].value("game_week_max", 0) * 60;
        if (!most) return DAY;
        return std::max(0.0, most + week().value("over_game", 0) - week()["game"].get<double>());
    }
    double gameRoom() { return std::min(gameDayRoom(), gameWeekRoom()); }
    // the saved balance may carry over; playing it stops at the maximums
    double gameLeft() { return std::min(freeLeft() + std::max(0.0, s["game_left"].get<double>()), gameRoom()); }
    std::string gameOverWhy() {
        if (gameWeekRoom() < 1) return "This week's game time is used up. It starts again on Monday.";
        if (gameDayRoom() < 1) return "You've reached today's most game time.";
        return "Game time is up.";
    }
    // how many minutes more a game pass can add to what can be played; why, when it is none
    std::string noGame(int &fits) override {
        fits = (int)std::max(0.0, (gameRoom() - freeLeft() - std::max(0.0, s["game_left"].get<double>())) / 60);
        if (fits > 0) return "";
        return gameWeekRoom() <= gameDayRoom() ? "No more game time fits this week. It stays on your pass." : "No more game time fits today. It stays on your pass.";
    }
    // how long each game has been played, and on how many days; the Games app shows it
    void played(const std::string &name, double gap) {
        if (!s["game_stats"].is_object()) s["game_stats"] = json::object();
        json &g = s["game_stats"][name];
        if (!g.is_object()) g = {{"seconds", 0.0}, {"days", 0}, {"day", ""}, {"last", 0}};
        g["seconds"] = g["seconds"].get<double>() + gap;
        g["last"] = (long)nowSec();
        if (g["day"] != today()["date"]) {
            g["day"] = today()["date"];
            g["days"] = g["days"].get<int>() + 1;
        }
    }
    bool puzzlesAllowed() {
        for (auto &p : catalog().packages)
            if (p.type == "game") return appAllowed(p.id);
        return false;
    }
    bool puzzleOpen(const std::string &app) const {
        for (auto &p : catalog().packages)
            if (p.type == "game" && p.name == app) return true;
        return false;
    }
    // For each puzzle: the best time without hints, days in a row, and the days it was solved on. Shown in Puzzles.
    json puzzleLog() {
        json out = s.value("puzzle_log", json::object());
        const std::string now = today()["date"], before = dayBefore(now);
        for (auto &[id, l] : out.items())
            if (l["last"] != now && l["last"] != before) l["run"] = 0;
        return out;
    }
    static std::string dayBefore(const std::string &date) {
        std::tm t{};
        if (sscanf(date.c_str(), "%d-%d-%d", &t.tm_year, &t.tm_mon, &t.tm_mday) != 3) return "";
        t.tm_year -= 1900; t.tm_mon -= 1; t.tm_mday -= 1; t.tm_hour = 12; t.tm_isdst = -1;
        std::mktime(&t);
        char b[16];
        std::strftime(b, sizeof b, "%Y-%m-%d", &t);
        return b;
    }
    json puzzleSolved(const std::string &puzzle, long seconds, long hints) {
        bool known = false;
        for (auto &p : catalog().packages) known |= p.type == "game";
        if (!known || !std::regex_match(puzzle, std::regex("[a-z]{3,16}"))) throw Refused{"No such puzzle."};
        json &done = today()["puzzles"];
        if (!done.is_object()) done = json::object();
        if (done.contains(puzzle)) return {{"gained", 0}};
        if (seconds < 3 || gameLeft() < 1) throw Refused{"That did not count."};
        s["puzzles_solved"] = s.value("puzzles_solved", 0) + 1;
        done[puzzle] = seconds;
        if (today()["puzzle_boards"].is_object()) today()["puzzle_boards"].erase(puzzle);
        if (!s["puzzle_log"].is_object()) s["puzzle_log"] = json::object();
        if (s["puzzle_log"].contains(puzzle) || s["puzzle_log"].size() < 40) {
            json &l = s["puzzle_log"][puzzle];
            if (!l.is_object()) l = {{"best", 0}, {"run", 0}, {"longest", 0}, {"last", ""}, {"count", 0}, {"days", json::array()}};
            const std::string now = today()["date"];
            l["run"] = l["last"] == dayBefore(now) ? l["run"].get<int>() + 1 : 1;
            l["longest"] = std::max(l["longest"].get<int>(), l["run"].get<int>());
            l["last"] = now;
            l["count"] = l["count"].get<int>() + 1;
            l["days"].push_back(now);
            while (l["days"].size() > 14) l["days"].erase(l["days"].begin());
            if (hints < 1 && (l["best"] == 0 || seconds < l["best"].get<long>())) l["best"] = seconds;
        }
        const json coins = {{"b", 3}};
        const int xp = 5;
        chest("Puzzle solved", coins);
        award(xp, "Puzzle solved");
        save(true);
        return {{"gained", xp}, {"coins", coins}, {"run", s["puzzle_log"].value(puzzle, json::object()).value("run", 1)}};
    }
    // A half done board, kept until the end of the day. Only the puzzle screen reads it; nothing is paid by it.
    json puzzleKeep(const std::string &puzzle, const std::string &board) {
        if (!std::regex_match(puzzle, std::regex("[a-z]{3,16}")) || board.size() > 400 || board.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789.") != std::string::npos) throw Refused{"No such puzzle."};
        json &all = today()["puzzle_boards"];
        if (!all.is_object()) all = json::object();
        if (board.empty() || (today()["puzzles"].is_object() && today()["puzzles"].contains(puzzle))) all.erase(puzzle);
        else if (all.contains(puzzle) || all.size() < 10) all[puzzle] = board;
        dirty = true;
        save();
        return true;
    }
    // One chest, once: the coins go in the wallet, XP counts like any other, a pass becomes a token.
    json openChest(const std::string &id) {
        json &list = s["chests"];
        for (size_t i = 0; list.is_array() && i < list.size(); ++i) {
            if (list[i]["id"] != id) continue;
            const json c = list[i];
            list.erase(i);
            pay(c["c"], -1);
            const std::string what = "Opened a chest: " + c["why"].get<std::string>();
            ledgerAdd(what, 0, c["c"]);
            if (c["xp"].get<int>() > 0) award(c["xp"], what);
            if (c["pass"].get<int>() > 0) Journey::tokens().push_back(newToken("game", c["pass"], true));
            save(true);
            return c;
        }
        throw Refused{"That chest has already been opened."};
    }
    // one answer for everything the child says is done: My day, offline checklists and chores
    void approveAll() {
        int n = 0;
        const json mine = dayWaiting();
        for (auto &w : mine) dayReview(w["date"], w["id"], true, true), ++n;
        std::vector<std::string> checks;
        for (auto &[id, p] : s["checks"].items())
            if (p.value("state", "") == "waiting") checks.push_back(id);
        for (auto &id : checks) {
            try {
                if (parentApps("check_review", {{"id", id}, {"approve", true}})) ++n;
            } catch (const Refused &) {
            }   // its checklist has been removed since
        }
        for (auto &q : s["quests"])
            if (q["status"] == "waiting") {
                q["status"] = "done";
                award(q["xp"], "Quest: " + q["title"].get<std::string>());
                ++n;
            }
        for (auto &w : claimsWaiting()) claimReview(w["id"], true), ++n;
        std::vector<std::string> books;
        for (auto &[id, m] : s["studied"].items())
            if (m.value("state", "") == "waiting") books.push_back(id);
        for (auto &id : books) {
            try {
                if (parentAcademic("studied_review", {{"chapter", id}, {"approve", true}})) ++n;
            } catch (const Refused &) {
            }   // its chapter has been removed since
        }
        if (!n) throw Refused{"Nothing is waiting for you."};
        outcome = "Approved " + S(n) + (n == 1 ? " thing" : " things");
        message("Your parent approved " + S(n) + (n == 1 ? " thing" : " things") + " you did.", "notice");
        log("Parent approved everything that was waiting: " + S(n));
    }
    // why screen time cannot be added just now; empty when it can
    std::string noScreen() override {
        if (inBedtime() || s["lock"]["manual"].get<bool>()) return "Screen tokens do not work during bedtime or a parent's lock.";
        const int used = (int)today()["used"].get<double>(), at = std::max(limitSeconds(), used);
        if (mostSeconds() - at < 60) return "You've reached today's maximum.";
        if (weekRoom() - at < 60) return "You've reached this week's maximum.";
        if (used + secondsToMidnight() - at < 60) return "Today has no room for more time.";
        return "";
    }
    // screen time from a goal: only when it can be used, so bedtime and a parent's lock stay as they are
    int screenReward(int minutes) override {
        if (inBedtime() || s["lock"]["manual"].get<bool>()) return 0;
        const int got = addScreen(minutes);
        if (got) log("A reward added " + S(got) + " minutes of screen time");
        return got;
    }
    void spendGame(double secs) {
        json &t = today();
        secs = std::min(secs, gameLeft());   // a game left open past its end counts for nothing more
        t["game_used"] = t.value("game_used", 0.0) + secs;
        week()["game"] = week()["game"].get<double>() + secs;
        double free = std::min(secs, freeLeft());
        if (free > 0) t["free_used"] = t.value("free_used", 0.0) + free;
        s["game_left"] = std::max(0.0, s["game_left"].get<double>() - (secs - free));
        dirty = true;
    }
    json startGame(const std::string &id) {
        readApps(mono());
        const App *found = findApp(id);
        std::string tag = found && found->game ? tagOf(id) : "";
        if (!tag.empty() && (!appAllowed("games") || !appAllowed(id))) {
            stopped(found->name, whyNot(appSwitch("games") ? id : "games"), mono());
            throw Refused{studyNow() ? "Games wait while study mode is on." : "That game is not allowed."};
        }
        if (tag.empty()) throw Refused{"That game is not allowed."};
        if (game) throw Refused{game->name + " is already open."};
        if (!lockReason().empty()) throw Refused{"Not now."};
        if (gameRoom() < 1) throw Refused{gameOverWhy()};
        if (gameLeft() < 1) throw Refused{"No game time left. Get a game pass in the Feather app."};
        auto g = std::make_unique<Running>();
        g->id = id;
        g->name = found->name;
        g->action = tag == "action";
        g->token = randomHex(12);
        g->started = mono();
        g->leader = startAsChild(found->exec, {"FEATHER_GAME=" + g->token, "SDL_VIDEO_MINIMIZE_ON_FOCUS_LOSS=0"});
        if (!g->leader) throw Refused{found->name + " could not start."};
        g->members.insert(g->leader);
        game = std::move(g);
        opened(found->name, mono());
        log("Game started: " + found->name + (game->action ? " (game mode)" : ""));
        save(true);
        return {{"mode", tag}, {"name", found->name}};
    }
    void endGame(const std::vector<Proc> &procs, const std::string &why, double m) {
        if (!game || game->ending) return;
        game->ending = m;
        for (auto &p : procs)
            if (ofGame(p)) kill(p.pid, SIGTERM);
        if (!why.empty()) message(why, "info");
    }
    void warn(const std::string &title, const std::string &text) {
        std::vector<std::string> extra = {"QT_QUICK_BACKEND=software"};
        if (testMode()) { extra.push_back("FEATHER_TEST=1"); extra.push_back("FEATHER_SHARE=" + SHARE); }
        if (pid_t pid = startAsChild({SHARE + "/bin/feather-shell", "--warn", title, text}, extra)) helpers.insert(pid);
    }
    // the game's clock, its warning and its end
    void gameTick(const std::vector<Proc> &procs, const std::string &reason, bool paused, double gap, double m) {
        // only our own two kinds of child are collected here; other parts of the service wait for theirs
        for (auto it = helpers.begin(); it != helpers.end();) it = waitpid(*it, nullptr, WNOHANG) == *it ? helpers.erase(it) : std::next(it);
        if (game) waitpid(game->leader, nullptr, WNOHANG);
        if (!game) return;
        bool alive = false;
        for (auto &p : procs)
            if (ofGame(p)) alive = true;
        if (!alive && m - game->started > 2) {
            int minutes = (int)(game->played / 60 + 0.5);
            log("Game closed: " + game->name + " after " + S(minutes) + " min");
            if (game->played < 4 && !game->ending) message(game->name + " would not start.", "info");
            game.reset();
            lastBeatOk = m;
            save(true);
            return;
        }
        if (game->ending) {
            if (m - game->ending > 3)
                for (auto &p : procs)
                    if (ofGame(p)) kill(p.pid, SIGKILL);
            return;
        }
        if (!reason.empty()) return endGame(procs, "", m);
        if (paused) return;
        spendGame(gap);
        game->played += gap;
        double left = std::min(gameLeft(), secondsToStop());
        if (left < 1) return endGame(procs, gameOverWhy(), m);
        if (left <= 120 && !game->warned) {
            game->warned = true;
            warn(left > 90 ? "2 minutes left" : "Less than " + S((int)(left / 60) + 1) + " minutes left", game->name + " will close. Save your game now.");
        }
        if (left > 180) game->warned = false;  // more time was given
    }
    // seconds until the computer locks, by screen time or bedtime
    double secondsToStop() {
        double screen = limitSeconds() - today()["used"].get<double>(), over = s["override_until"].get<double>() - nowSec();
        double bed = 1e9;
        const json &st = s["settings"];
        if (st.value("bed_enabled", false)) {
            time_t at = (time_t)nowSec();
            std::tm local{};
            localtime_r(&at, &local);
            int h = 0, mi = 0;
            if (sscanf(st["bed_on"].get<std::string>().c_str(), "%d:%d", &h, &mi) == 2) {
                int left = (h * 3600 + mi * 60) - (local.tm_hour * 3600 + local.tm_min * 60 + local.tm_sec);
                bed = left < 0 ? left + 86400 : left;
            }
        }
        if (over > 0) return over;
        return std::max(0.0, std::min(screen, bed));
    }
    void installGame(const std::string &name) {
        if (!std::regex_match(name, std::regex("[a-z0-9][a-z0-9+.-]{1,60}"))) throw Refused{"Give the game's package name, like supertux."};
        if (installState == "installing") throw Refused{"Another game is being installed."};
        std::string apt = envOr("FEATHER_APT", "/usr/bin/apt-get"), cache = envOr("FEATHER_APTCACHE", "/usr/bin/apt-cache");
        installState = "installing";
        installName = name;
        installError = "";
        log("Parent asked to install the game " + name);
        readApps(mono());
        std::set<std::string> had;
        for (auto &app : apps) had.insert(app.id);
        std::thread([this, name, apt, cache, had] {
            std::string error;
            Ran shown = runCmd({cache, "show", "--no-all-versions", name}, 60);
            bool isGame = shown.code == 0 && std::regex_search(shown.out, std::regex("\nSection: (\\S+/)?games\n"));
            if (shown.code != 0) error = "There is no package with that name. Is the computer online and up to date?";
            else if (!isGame) error = "That package is not a game, so it was not installed.";
            else if (runCmd({apt, "install", "-y", "--no-remove", "--no-install-recommends", name}, 1800).code != 0)
                error = "It could not be installed.";
            std::lock_guard<std::recursive_mutex> g(lock);
            installState = error.empty() ? "done" : "failed";
            installError = error;
            appsLooked = -100;
            appsAt = 0;
            readApps(mono());
            if (error.empty())
                for (auto &app : apps)
                    if (app.game && !had.count(app.id)) s["settings"]["apps"][app.id] = true;
            log(error.empty() ? "Installed the game " + name : "Could not install " + name + ": " + error);
            save(true);
        }).detach();
    }

    // ---------- enforcement ----------
    // ---------- screenshots a parent asks for ----------
    bool secretTyping = false;
    std::string seenDisplay, seenXauth;   // of the child's desktop, from its own last report
    void noteDisplay(pid_t pid) {
        const std::string env = fileText("/proc/" + S(pid) + "/environ");
        auto value = [&](const std::string &name) {
            for (size_t at = 0; at < env.size();) {
                const size_t stop = std::min(env.find('\0', at), env.size());
                if (env.compare(at, name.size() + 1, name + "=") == 0) return env.substr(at + name.size() + 1, stop - at - name.size() - 1);
                at = stop + 1;
            }
            return std::string();
        };
        const std::string display = value("DISPLAY");
        if (!std::regex_match(display, std::regex(":[0-9]{1,3}(\\.[0-9])?"))) return;
        struct stat st{};
        const std::string socket = "/tmp/.X11-unix/X" + display.substr(1, display.find('.') - 1);
        // only a display the computer itself started, never one the child could run to show a made-up picture
        if (!testMode() && (stat(socket.c_str(), &st) != 0 || st.st_uid != 0)) return;
        seenDisplay = display;
        seenXauth = value("XAUTHORITY");
        if (seenXauth.empty()) seenXauth = kidHome + "/.Xauthority";
    }
    void pruneScreens() {
        if (!s["screens"].is_array()) s["screens"] = json::array();
        json &all = s["screens"];
        const double now = nowSec();
        double bytes = 0;
        for (auto &x : all) bytes += x.value("size", 0);
        for (size_t i = 0; i < all.size();) {   // oldest first
            const bool keep = all[i].value("keep", false);
            if (!keep && (now - all[i].value("at", 0.0) > 7 * 86400 || bytes > 120e6 || all.size() > 150)) {
                bytes -= all[i].value("size", 0);
                unlink((VAR + "/screens/" + all[i].value("id", "") + ".jpg").c_str());
                all.erase(i);
            } else
                ++i;
        }
    }
    json takeScreen() {
        const bool online = nowSec() - beatAt < 15 || game != nullptr;
        if (!online || seenDisplay.empty()) throw Refused{"There is no screen to picture: no one is logged in to Feather."};
        if (secretTyping) throw Refused{"A password is being typed there right now. Try again in a moment."};
        pruneScreens();
        if (s["screens"].size() >= 150) throw Refused{"There are too many kept screenshots. Delete some first."};
        const std::string jpg = screens::take("/proc/self/exe", SHARE + "/bin/feather-shell", seenDisplay, seenXauth);
        if (jpg.empty()) throw Refused{"The screen could not be pictured just now."};
        const std::string id = std::to_string((long)nowSec()) + "-" + randomHex(4);
        mkdir((VAR + "/screens").c_str(), 0700);
        {
            const int fd = open((VAR + "/screens/" + id + ".jpg").c_str(), O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
            const bool saved = fd >= 0 && write(fd, jpg.data(), jpg.size()) == (ssize_t)jpg.size();
            if (fd >= 0) close(fd);
            if (!saved) throw Refused{"The picture could not be saved."};
        }
        s["screens"].push_back({{"id", id}, {"at", (long)nowSec()}, {"size", jpg.size()}, {"keep", false}});
        log("Parent took a screenshot");
        warn("Screenshot taken", "A parent just took a picture of this screen.");
        save(true);
        return {{"id", id}};
    }
    json screenOp(const std::string &op, const json &a) {
        json &all = s["screens"];
        for (size_t i = 0; all.is_array() && i < all.size(); ++i) {
            if (all[i].value("id", "") != str(a, "id")) continue;
            const std::string path = VAR + "/screens/" + all[i].value("id", "") + ".jpg";
            if (op == "screen_view") return {{"data", mon::base64(fileText(path))}};
            if (op == "screen_keep") {
                all[i]["keep"] = truth(a, "on");
                log(truth(a, "on") ? "Parent kept a screenshot" : "Parent stopped keeping a screenshot");
            }
            else {
                unlink(path.c_str());
                all.erase(i);
                log("Parent deleted a screenshot");
            }
            save(true);
            return view(true);
        }
        throw Refused{"That screenshot is gone."};
    }

    bool isShell(pid_t pid) {
        if (link("/proc/" + S(pid) + "/exe") != SHELL_PATH) return false;
        // nor is one with a debugger attached, which could make it say anything
        if (("\n" + fileText("/proc/" + S(pid) + "/status")).find("\nTracerPid:\t0\n") == std::string::npos) return false;
        // a desktop told to load extra code from somewhere else is not believed
        std::string env = "\n" + fileText("/proc/" + S(pid) + "/environ");
        for (const char *bad : {"QML_IMPORT_PATH=", "QML2_IMPORT_PATH=", "QT_PLUGIN_PATH=", "QT_QPA_PLATFORM_PLUGIN_PATH=", "LD_PRELOAD=", "LD_LIBRARY_PATH=", "LD_AUDIT="})
            if (!(testMode() && bad == std::string("LD_LIBRARY_PATH=")) &&   // the tests run the desktop on another Qt
                (env.find(std::string("\n") + bad) != std::string::npos || env.find(std::string(1, '\0') + bad) != std::string::npos)) return false;
        return true;
    }

    // Looked at the moment a program starts, and again on every tick. True when it was closed.
    // antiX's own screen lock has no place on this desktop: Feather's lock screen comes up instead, without a pop-up
    double xlockSeen = 0;
    bool otherLock(const Proc &p, double m) {
        if (p.exe != "xlock" && p.comm != "xlock") return false;
        std::string by = fileText("/proc/" + std::to_string(p.ppid) + "/cmdline");
        std::replace(by.begin(), by.end(), '\0', ' ');
        kill(p.pid, SIGKILL);
        if (!xlockSeen || m - xlockSeen > 5) {
            log("xlock was started by " + (trim(by).empty() ? std::string("an unknown program") : cut(trim(by), 160)) + ", so Feather's lock screen came up instead");
            s["lock_asked"] = s["lock_asked"].get<int>() + 1;
            dirty = true;
        }
        xlockSeen = m;
        return true;
    }
    bool judge(const Proc &p, double m, bool fresh, const std::vector<Proc> *all = nullptr) {
        if (helpers.count(p.pid)) return false;
        if (otherLock(p, m)) return true;
        bool mine = ofGame(p);
        std::string detail;
        if (fresh) mapsChecked.erase(p.pid);
        bool sound = installed(p, m, detail) || !s["settings"]["only_installed"].get<bool>();
        if (fresh) mapsChecked.erase(p.pid);  // a program that has only just started has not loaded everything yet
        if (!sound) {
            // the child is told the program's name; the parent and the log also get where it was and what gave it away
            const std::string name = p.exe;
            const std::string parent = trim(fileText("/proc/" + std::to_string(p.ppid) + "/comm"));
            const std::string all = name + " (" + p.path + ", process " + std::to_string(p.pid) + ", started by " +
                                    (parent.empty() ? std::string("unknown") : parent) + " " + std::to_string(p.ppid) + "). It ran " + detail;
            kill(p.pid, SIGKILL);
            std::fprintf(stderr, "featherd: closed %s\n", all.c_str());
            stopped(name, "it was not installed on this computer", m);
            say("own:" + name, "Stopped a program that was not installed on this computer: " + all, name + " is not allowed. Only installed programs can run.", m);
            return true;
        }
        std::string hit;
        for (auto &x : s["settings"]["blocked"]) {
            std::string b = x.get<std::string>();
            if (p.exe == b || p.comm == b.substr(0, 15) || (!p.argv.empty() && baseOf(p.argv[0]) == b) || (p.argv.size() > 1 && interpreter(p.exe) && baseOf(p.argv[1]) == b)) hit = b;
        }
        if (!hit.empty()) {
            kill(p.pid, SIGKILL);
            stopped(hit, "it is on the blocked list", m);
            say("blocked:" + hit, "Stopped an app that is not allowed: " + hit, hit + " is not allowed.", m);
            return true;
        }
        if (mine) return false;
        const App *a = appOf(p);
        bool isGame = a && a->game;
        for (auto &x : s["settings"]["games"]) {
            std::string b = x.get<std::string>();
            if (p.exe == b || p.comm == b.substr(0, 15) || (!p.argv.empty() && baseOf(p.argv[0]) == b)) isGame = true;
        }
        if (isGame) {  // games run only when this service started them, so their time is counted
            kill(p.pid, SIGKILL);
            std::string name = a ? a->name : p.exe;
            stopped(name, "games open from Games, where their time is counted", m);
            say("game:" + name, "Stopped a game opened outside Games: " + name, "Open games from Games, so your game time is counted.", m);
            return true;
        }
        return appRule(p, all, m);
    }
    void heardOf(pid_t pid, pid_t parent) {
        std::lock_guard<std::recursive_mutex> g(lock);
        if (parent) {  // a fork: a game's children are part of the game
            if (game && game->members.count(parent)) game->members.insert(pid);
            return;
        }
        Proc p;
        if (!process(pid, p)) return;
        double m = mono();
        if (judge(p, m, true)) return;
        if (game && game->action && !ofGame(p) && !helpers.count(p.pid)) {
            std::vector<Proc> all = processes();
            if (!essentials(all).count(p.pid)) { kill(p.pid, SIGKILL); return; }
        }
        if (helpers.count(p.pid) || (game && game->members.count(pid))) return;
        const App *a = appOf(p);
        if (a) opened(a->name, m);
        else if (p.exe == "feather-browser") opened("Browser", m);
        else if (p.exe == "mpv") opened("Video player", m);
        else if (p.exe == "xterm" || p.exe == "roxterm" || p.exe == "lxterminal" || p.exe == "urxvt") opened("Terminal", m);
    }

    void forgetEnded(const std::vector<Proc> &procs) {
        std::set<pid_t> alive, sessions;
        for (auto &p : procs) alive.insert(p.pid), sessions.insert(p.sid);
        for (auto it = closing.begin(); it != closing.end();) it = alive.count(it->first) ? std::next(it) : closing.erase(it);
        for (auto it = gui.begin(); it != gui.end();) it = alive.count(it->first) ? std::next(it) : gui.erase(it);
        for (auto it = launched.begin(); it != launched.end();) it = sessions.count(it->first) ? std::next(it) : launched.erase(it);
    }
    // 5 XP for each thing an app reports, once a day each, and no more than five a day from one app
    json appDone(const std::string &app, const std::string &item) {
        const Package *pack = nullptr;
        for (auto &p : catalog().packages)
            if (p.id == app) pack = &p;
        if (!pack || pack->type == "screens") throw Refused{"That app is not installed."};
        if (!appAllowed(app)) throw Refused{"That app is not open: " + whyNot(app) + "."};
        static const std::regex plain("[A-Za-z0-9_.-]{1,60}");
        if (!std::regex_match(item, plain)) throw Refused{"An item is named with letters, numbers, dots and dashes."};
        json &seen = today()["app_done"][app];
        if (!seen.is_array()) seen = json::array();
        if (std::find(seen.begin(), seen.end(), json(item)) != seen.end() || seen.size() >= 5) return {{"gained", 0}};
        seen.push_back(item);
        const int xp = studyXp(5);
        award(xp, "Finished something in " + pack->name, app);
        tally(app, "lessons", 1, "day");
        save(true);
        return {{"gained", xp}};
    }

    // warns before study mode starts, notes when it begins and ends, and closes a game that is still open
    void studyTick(const std::vector<Proc> &procs, double m) {
        const bool on = studyNow();
        const int soon = studyStarts();
        if (soon > 0 && soon <= 90 && m - studyWarned > 300) {
            studyWarned = m;
            warn("Study mode starts soon", "Save your work. Games and other apps will close.");
            message("Study mode starts in a minute or two. Save your work.", "study");
        }
        if (on && game && (!appAllowed("games") || !appAllowed(game->id))) endGame(procs, "Study mode is on, so the game was closed.", m);
        if (on != studyWas) {
            studyWas = on;
            log(on ? "Study mode started" : "Study mode ended");
            message(on ? "Study mode is on. Only your study apps open." : "Study mode is over.", "study");
            dirty = true;
        }
        const std::string lock = lockReason();
        if (lock != lockedFor) {
            activity("lock", lock.empty() ? "The computer unlocked" : "The computer locked: " + lock);
            lockedFor = lock;
        }
    }
    double drivesAt = -100, studyWarned = -1000;
    std::string lockedFor;

    void tick() {
        std::lock_guard<std::recursive_mutex> g(lock);
        rollDay();
        expireExam();
        if (mono() - storageAt >= 20) {  // a lesson disk may be plugged in late, and old class videos may wait to move
            storageAt = mono();
            netServiceUp = !sys::netService().empty();
            if (!netServiceUp && !testMode() && netRetries < 3 && sys::reviveConnman()) ++netRetries;
            storage::prepareContent(MEDIA, webUid, webGid);
            storage::moveOldClasses(OLD_MEDIA, MEDIA, [this](const std::string &file) { return folderOfFile(file); });
            if (packageSignature(appsRoot()) != catalog().signature) {   // an app package was added, removed or updated
                catalog() = loadCatalog();
                rebuild();
            }
        }
        // the steady clock stops while the computer sleeps, so sleep is never counted
        double m = mono(), gap = std::max(0.0, std::min(60.0, m - lastTick));
        lastTick = m;
        readApps(m);
        if (!s["system_apps"].is_array() && !apps.empty()) {  // what was on the computer when this started
            s["system_apps"] = json::array();
            for (auto &app : apps) s["system_apps"].push_back(app.id);
            dirty = true;
        }
        auto procs = processes();
        keepNow = essentials(procs);
        studyTick(procs, m);
        bool beating = nowSec() - beatAt < 15, loggedIn = beating || (game && !game->ending);
        for (auto &p : procs)
            if (!helpers.count(p.pid) && (p.tty || !(BACKGROUND.count(p.path) || p.path.rfind("/usr/libexec/", 0) == 0))) loggedIn = true;
        std::string reason = lockReason();
        bool paused = beating && beatBreak;
        // Text consoles (Ctrl+Alt+F1 to F6) have no lock screen, so they close while locked or on a break.
        std::set<int> desk;
        for (auto &p : procs) if (p.comm == "openbox") desk.insert(p.tty);
        if (!reason.empty() || paused)
            for (auto &p : procs)
                if (p.tty >> 8 == 4 && (p.tty & 255) >= 1 && (p.tty & 255) <= 6 && !desk.count(p.tty)) kill(p.pid, SIGKILL);
        if (loggedIn && reason.empty() && !paused) {
            json &t = today();
            t["used"] = t["used"].get<double>() + gap;
            week()["screen"] = week()["screen"].get<double>() + gap;
            boostTick(gap);
            time_t at = (time_t)nowSec();
            std::tm local{};
            localtime_r(&at, &local);
            std::string hour = std::to_string(local.tm_hour);
            t["hours"][hour] = (t["hours"].contains(hour) ? t["hours"][hour].get<double>() : 0.0) + gap;
            std::string app = game ? game->name : beating ? beatApp : "";
            if (!game && puzzleOpen(app)) spendGame(gap);
            if (!app.empty()) t["apps"][app] = (t["apps"].contains(app) ? t["apps"][app].get<double>() : 0.0) + gap;
            if (!app.empty() && (game || puzzleOpen(app))) played(app, gap);
            dirty = true;
            double left = secondsToStop();  // screen time or bedtime, whichever comes first
            for (int mark : {300, 60})
                if (lastLeft > mark && left <= mark) warn(mark == 300 ? "5 minutes left" : "1 minute left", "The computer locks soon. Save your work.");
            lastLeft = left;
        }
        salahTick(loggedIn && reason.empty() && !paused ? gap : 0);
        if (loggedIn && reason.empty() && !paused) dayRemind();
        if (!reason.empty() || paused) freeze(procs);
        else thaw(procs);
        for (auto it = mapsChecked.begin(); it != mapsChecked.end();)
            it = it->first && kill(it->first, 0) != 0 ? mapsChecked.erase(it) : std::next(it);
        for (auto it = doubts.begin(); it != doubts.end();) it = kill(it->first, 0) != 0 ? doubts.erase(it) : std::next(it);
        for (auto &p : procs) judge(p, m, false, &procs);
        forgetEnded(procs);
        reviewTick(RUN + "/incoming", m);
        if (m - drivesAt > 10) {
            drivesAt = m;
            closeDrives();
        }
        gameTick(procs, reason, paused, loggedIn && reason.empty() && !paused ? gap : 0, m);
        // Game mode: the bars, the effects and every other program close; only the desktop's bones and the game stay.
        if (game && game->action) {
            std::set<pid_t> keep = essentials(procs);
            for (auto &p : procs) {
                if (ofGame(p) || helpers.count(p.pid)) continue;
                if (p.exe == "feather-shell" || p.exe == "picom") {
                    if (m - game->started > 1) kill(p.pid, SIGTERM);
                } else if (!keep.count(p.pid))
                    kill(p.pid, SIGKILL);
            }
        }
        // A desktop without its bars (killed, frozen by hand or replaced) shows no lock and no warnings, so it ends.
        bool desktop = false;
        for (auto &p : procs)
            if (p.comm == "openbox") desktop = true;
        bool actionNow = game && game->action;
        if (loggedIn && !beating && !actionNow && (!reason.empty() || desktop) && m - lastBeatOk > 5) {
            if (noDeskSince == 0) noDeskSince = m;
            if (m - noDeskSince > GRACE) {
                for (auto &p : procs) kill(p.pid, SIGKILL);
                log("Ended the session: the Feather bars were not running");
                noDeskSince = 0;
                save(true);
            }
        } else
            noDeskSince = 0;
        updateTick(loggedIn, m);
        keepMonitor(m);
        keepLogin(m);
        save();
    }
};

static Feather *APP;
static volatile sig_atomic_t stopping = 0;

// Connections open at once, by who is calling. The child's programs can never use up the places the
// dashboard and the administrator need.
static std::atomic<int> open_[3];
constexpr int PLACES[3] = {24, 8, 64};  // the child, anyone else, the dashboard and root
static void serveOne(int fd);
static void welcome(int fd, uid_t childUid, uid_t webUid) {
    ucred cred{};
    socklen_t len = sizeof cred;
    if (getsockopt(fd, SOL_SOCKET, SO_PEERCRED, &cred, &len) != 0) { close(fd); return; }
    const int kind = cred.uid == childUid ? 0 : cred.uid == webUid || cred.uid == 0 ? 2 : 1;
    if (open_[kind] >= PLACES[kind]) { close(fd); return; }
    ++open_[kind];
    try {
        std::thread([fd, kind] { serveOne(fd); --open_[kind]; }).detach();
    } catch (const std::system_error &) {
        --open_[kind];
        close(fd);
    }
}

static void serveOne(int fd) {
    ucred cred{};
    socklen_t len = sizeof cred;
    std::string line;
    setTimeouts(fd, 10);
    if (getsockopt(fd, SOL_SOCKET, SO_PEERCRED, &cred, &len) == 0 && recvLine(fd, line, 1u << 17, 15)) {
        json out;
        try {
            if (!shallow(line)) throw std::invalid_argument("too deep");
            json req = json::parse(line);
            if (!req.is_object()) throw std::invalid_argument("request");
            out = {{"ok", true}, {"data", APP->handle(cred.uid, cred.pid, req)}};
        } catch (const Refused &e) {
            out = {{"ok", false}, {"error", e.why}};
        } catch (const json::exception &e) {
            std::cerr << "bad request: " << e.what() << std::endl;
            out = {{"ok", false}, {"error", "That request did not make sense."}};
        } catch (const std::logic_error &) {
            out = {{"ok", false}, {"error", "That request did not make sense."}};
        } catch (const std::exception &e) {  // always answer, and leave the detail in the service log
            std::cerr << "request failed: " << e.what() << std::endl;
            out = {{"ok", false}, {"error", "That did not work on this computer."}};
        }
        sendAll(fd, out.dump(-1, ' ', false, json::error_handler_t::replace) + "\n");
    }
    close(fd);
}

int main(int argc, char **argv) {
    ETC = envOr("FEATHER_ETC", "/etc/feather");
    VAR = envOr("FEATHER_VAR", "/var/lib/featherOS");
    RUN = envOr("FEATHER_RUN", "/run/feather");
    MEDIA = contentRoot();
    OLD_MEDIA = testMode() ? envOr("FEATHER_OLD_MEDIA", "") : "/var/lib/feather-classes";
    SHELL_PATH = envOr("FEATHER_SHELL", "/usr/share/feather/bin/feather-shell");
    SHARE = envOr("FEATHER_SHARE", "/usr/share/feather");
    UPDATER = envOr("FEATHER_UPDATER", "/usr/local/sbin/feather-update");
    mkdir(ETC.c_str(), 0755);
    if (argc == 4 && std::string(argv[1]) == "--grab") return screens::grab(argv[2], argv[3]);
    if (argc > 1 && std::string(argv[1]) == "--monitor") {
        json config = json::parse(fileText(ETC + "/config.json"), nullptr, false);
        passwd *kid = config.is_object() ? getpwnam(config.value("child", "").c_str()) : nullptr;
        if (!kid || kid->pw_uid == 0) return 1;
        static mon::Monitor monitor;
        monitor.childUid = kid->pw_uid;
        monitor.childName = kid->pw_name;
        monitor.dir = VAR + "/monitor";
        monitor.run = RUN;
        return monitor.serve();
    }
    if (argc > 1 && std::string(argv[1]) == "--set-password") {
        for (int i = 0; i < 3; ++i) {
            std::string a = getpass("Choose a parent password (at least 10 characters): ");
            if (a.size() < 10) std::puts("Too short.");
            else if (a != getpass("Type it again: ")) std::puts("They did not match.");
            else {
                writePrivate(ETC + "/parent.json", hashPassword(a));
                VAR = envOr("FEATHER_VAR", "/var/lib/featherOS");
                const std::string line = json{{"at", (long)nowSec()}, {"device", "this laptop"}, {"text", "The parent password was set from the laptop's administrator account"}, {"local", true}}.dump() + "\n";
                int log = ::open((VAR + "/parent-log.jsonl").c_str(), O_WRONLY | O_APPEND | O_CREAT | O_CLOEXEC, 0600);
                if (log >= 0) { if (::write(log, line.data(), line.size()) < 0) {} ::close(log); }
                std::puts("Parent password saved.");
                return 0;
            }
        }
        return 1;
    }
    json cfg = json::parse(fileText(ETC + "/config.json"));
    passwd *child = getpwnam(cfg["child"].get<std::string>().c_str());
    if (!child || child->pw_uid == 0) { std::cerr << "The child account is missing or is root." << std::endl; return 1; }
    uid_t childUid = child->pw_uid;
    passwd *web = getpwnam(cfg["web_user"].get<std::string>().c_str());
    if (!web) { std::cerr << "The web account is missing." << std::endl; return 1; }
    uid_t webUid = web->pw_uid;
    mkdir(RUN.c_str(), 0755);
    chmod(RUN.c_str(), 0755);
    // one copy only, whichever init system started it
    int guard = open((RUN + "/featherd.lock").c_str(), O_WRONLY | O_CREAT | O_CLOEXEC, 0600);
    if (guard < 0 || flock(guard, LOCK_EX | LOCK_NB) != 0) { std::cerr << "featherd is already running" << std::endl; return 1; }
    VAR = storage::moveState(testMode() ? envOr("FEATHER_OLD_VAR", "") : "/var/lib/feather", VAR);
    storage::prepareContent(MEDIA, webUid, web->pw_gid);
    storage::clearOldUploads(MEDIA);
    if (!testMode()) rmdir("/var/spool/feather-upload");  // older versions took uploads here
    static Feather app(childUid, webUid);
    app.webGid = web->pw_gid;
    APP = &app;
    std::string path = socketPath();
    unlink(path.c_str());
    sockaddr_un addr;
    int server = unixAddress(path, addr);
    if (server < 0 || bind(server, (sockaddr *)&addr, sizeof addr) != 0 || listen(server, 32) != 0) { std::perror("socket"); return 1; }
    chmod(path.c_str(), 0666);  // access is decided by the caller's kernel-reported uid
    signal(SIGPIPE, SIG_IGN);
    auto stop = [](int) { stopping = 1; };
    signal(SIGTERM, stop);
    signal(SIGINT, stop);
    listenForPrograms([](pid_t pid, pid_t parent) { APP->heardOf(pid, parent); });
    std::thread([server, childUid, webUid] {
        for (;;) {
            int fd = accept4(server, nullptr, nullptr, SOCK_CLOEXEC);
            if (fd >= 0) welcome(fd, childUid, webUid);
            else usleep(100000);
        }
    }).detach();
    // the power button: Feather's menu for the child, antiX's own handlers for everyone else
    if (!testMode()) spawnDetached({"/usr/bin/python3", "-I", SHARE + "/tools/feather-button", "wire"});
    while (!stopping) {
        try {
            app.tick();
        } catch (const std::exception &e) {  // keep enforcing even if one tick fails
            std::cerr << "tick failed: " << e.what() << std::endl;
        }
        sleep(2);
    }
    std::lock_guard<std::recursive_mutex> g(app.lock);
    app.thaw(app.processes());  // never leave the child's programs frozen with nothing watching
    app.save(true);
    app.stopMonitor();
    _exit(0);
}
