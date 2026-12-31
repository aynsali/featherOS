// featherd: the only process that can change Feather's rules, XP and coins. Runs as root.
// Callers are identified by the kernel (SO_PEERCRED), not by anything they send:
//   the child account -> child operations only
//   the web account   -> parent sign-in, then parent operations with the session token
#include "game.hpp"
#include "sysctl.hpp"
#include "update.hpp"
#include "monitor.hpp"
#include "monitor_read.hpp"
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
    return {{"settings", {{"daily_minutes", 120}, {"weekend_minutes", 180}, {"bed_enabled", true}, {"bed_on", "21:30"}, {"bed_off", "06:00"},
                          {"allowed_sites", SITES}, {"blocked", BROWSERS}, {"games", GAMES}, {"only_installed", true}, {"game_minutes", 0}}},
            {"lock", {{"manual", false}, {"note", ""}}}, {"today", newDay()}, {"days", o}, {"xp", 0}, {"wallet", {{"g", 0}, {"s", 0}, {"b", 0}}},
            {"ready", json::array()}, {"owned", o}, {"skin", "gold"}, {"accent", ""}, {"wall", "forest"}, {"mode", "dark"}, {"done", o}, {"step", o},
            {"streak", {{"count", 0}, {"last", ""}}}, {"streaks", o}, {"quests", json::array()}, {"requests", json::array()}, {"items", json::array()},
            {"messages", json::array()}, {"events", json::array()}, {"override_until", 0.0}, {"game_until", 0.0}, {"stars", o}, {"run", o},
            {"combo", 0}, {"stats", {{"correct", 0}, {"flawless", 0}, {"daily_wins", 0}}}, {"bosses", o}, {"trials", o}, {"badges", o}, {"battle", nullptr},
            {"subjects", json::array()}, {"exams", json::array()}, {"results", json::array()}, {"watch", o}, {"taken", o}, {"sitting", nullptr}, {"checks", o}, {"notes_read", o}, {"credit", o},
            {"update_auto", false}, {"update_child", true}, {"update_told", ""},
            {"game_left", 0.0}, {"game_tags", o}};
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
#include "quests.hpp"
#include "enforce.hpp"

struct Feather : Watch {
    uid_t webUid;
    gid_t webGid = 0;
    double storageAt = -1e9;
    bool netServiceUp = true;  // looked at every 20 seconds, for the dashboard
    int netRetries = 0;
    std::recursive_mutex lock;
    std::map<std::string, double> tokens, blockedUntil, blockedSeen;
    std::map<std::string, int> fails;
    double beatAt = 0, webSeen = 0, lastTick = mono(), savedAt = 0, readingAt = 0, lastBeatOk = -100;
    bool beatBreak = false;
    std::string beatApp;
    double updateLooked = 0, updateStarted = -1000, updateTried = 0, updateAutoTried = 0;

    double noDeskSince = 0, lastLeft = 0;
    std::string installState, installName, installError;

    Feather(uid_t child, uid_t web) : webUid(web) {
        childUid = child;
        appDirs = envOr("FEATHER_APPDIRS", appDirs.c_str());
        s = newState();
        std::string text;
        if (readFile(VAR + "/state.json", text)) {
            try {
                json saved = json::parse(text), settings = newState()["settings"];
                if (!saved.is_object()) throw std::runtime_error("not an object");
                if (saved.contains("settings")) settings.update(saved["settings"]);
                s.update(saved);
                s["settings"] = settings;
            } catch (const std::exception &) {
                rename((VAR + "/state.json").c_str(), (VAR + "/state.json.broken").c_str());
                s = newState();
            }
        }
        rebuild();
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
        for (const char *k : {"today", "lock", "override_until", "game_until", "game_left", "game_tags", "update_auto", "update_child", "update_told"}) fresh[k] = s[k];
        for (const char *k : {"plan", "plan_rev", "goals", "screen_owed", "locks"})   // what the parent set stays
            if (s.contains(k)) fresh[k] = s[k];
        fresh["battle"] = nullptr;
        fresh["sitting"] = nullptr;
        s = fresh;
        rebuild();
        log("Parent restored progress from a backup");
        message("Your parent restored your progress from a backup.", "info");
    }
    void runUpdater(const char *what) {
        if (truth(upd::status(VAR), "busy") || mono() - updateStarted < 10) throw Refused{"The updater is already busy."};
        if (access(UPDATER.c_str(), X_OK) != 0) throw Refused{"The updater is not installed. Run install.sh again."};
        updateStarted = mono();
        if (!spawnDetached({UPDATER, what})) throw Refused{"The updater could not start."};
    }
    static std::string currentVersion() { return trim(fileText(SHARE + "/VERSION")); }
    static bool updatesSetUp() { return access((ETC + "/update.json").c_str(), F_OK) == 0; }
    json updateView(bool parent) {
        json u = upd::status(VAR);
        json out = {{"configured", updatesSetUp()}, {"current", currentVersion()}, {"available", upd::text(u, "available")},
                    {"ready", truth(u, "ready")}, {"notes", upd::text(u, "notes")}, {"published", upd::text(u, "published")},
                    {"state", upd::text(u, "state")}, {"error", upd::text(u, "error")}, {"checked_at", upd::number(u, "checked_at")},
                    {"busy", truth(u, "busy")}, {"child_may", s["update_child"]}, {"auto", s["update_auto"]}};
        if (!parent) return out;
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
        if (ready && s["update_told"] != next && s["update_child"].get<bool>()) {
            s["update_told"] = next;
            message("Version " + next + " is ready. Open Settings, then Update.", "info");
            dirty = true;
        }
        try {
            // once a day; if it could not reach GitHub, again in an hour
            if (nowSec() - upd::number(u, "checked_at") > 86400 && (updateTried == 0 || m - updateTried > 3600)) {
                updateTried = m;
                runUpdater("check");
            } else if (ready && s["update_auto"].get<bool>() && !loggedIn && (updateAutoTried == 0 || m - updateAutoTried > 3600)) {
                bool failedBefore = u.contains("bad") && u["bad"].is_array() && std::find(u["bad"].begin(), u["bad"].end(), json(next)) != u["bad"].end();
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
    void log(const std::string &text) override { prepend(s["events"], {{"at", (long)nowSec()}, {"text", text}}, 150); }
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
    int limitSeconds() {
        json &st = s["settings"];
        int wd = localNow().tm_wday;  // 0 is Sunday
        bool weekend = st.value("weekend", "") == "fri-sat" ? (wd == 5 || wd == 6) : (wd == 6 || wd == 0);
        return st[weekend ? "weekend_minutes" : "daily_minutes"].get<int>() * 60 + today()["bonus"].get<int>();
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
    void rollDay() {
        json &t = today();
        if (t["date"].is_string() && dayString() <= t["date"].get<std::string>()) return;
        keepBackup("day-" + t["date"].get<std::string>());
        json apps = json::object();   // kept for the week view of Screen Time
        for (auto &[name, secs] : t["apps"].items()) apps[name] = (int)secs.get<double>();
        s["days"][t["date"].get<std::string>()] = {{"used", (int)t["used"].get<double>()}, {"xp", t["xp"]}, {"apps", apps}};
        while (s["days"].size() > 14) s["days"].erase(s["days"].begin());  // keys are dates, oldest first
        s["today"] = newDay();
        s["ready_day"] = dayString();
        json &streak = s["streak"];
        std::string yesterday = dayString(1);
        bool shielded = false;
        std::string missedFrom = streak["last"].get<std::string>();
        if (streak["count"].get<int>() && missedFrom < yesterday) {
            if (num(s["owned"], "shield") > 0) {
                s["owned"]["shield"] = num(s["owned"], "shield") - 1;
                streak["last"] = yesterday;
                shielded = true;
                log("A streak shield kept the streak");
            } else
                streak["count"] = 0;
        }
        // an app's own streak ends the same way; a shield also saves those that were still going that day
        for (auto &[app, own] : s["streaks"].items()) {
            std::string last = own["last"];
            if (!own["count"].get<int>() || last >= yesterday) continue;
            if (shielded && last >= missedFrom) own["last"] = yesterday;
            else own["count"] = 0;
        }
        dirty = true;
    }

    // ---------- rewards ----------
    json items() {
        json all = CONTENT["items"];
        for (auto &i : s["items"]) all.push_back(i);
        return all;
    }
    void pay(const json &cost, int sign = 1) {
        for (auto &[k, v] : cost.items()) s["wallet"][k] = s["wallet"][k].get<int>() - sign * v.get<int>();
    }

    // ---------- views ----------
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
                  {"xp_to", xpAt(std::min(MAXLV, lv + 1))}, {"wallet", s["wallet"]}, {"ready", s["ready"]}, {"owned", s["owned"]},
                  {"skin", s["skin"]}, {"accent", s["accent"]}, {"wall", s["wall"]}, {"mode", s["mode"]}, {"streak", s["streak"]["count"]}, {"streak_today", s["streak"]["last"] == t["date"]},
                  {"lessons", list},
                  {"quests", s["quests"]}, {"requests", requests}, {"items", items()}, {"messages", s["messages"]}, {"events", events},
                  {"settings", s["settings"]}, {"used", (int)t["used"].get<double>()}, {"limit", limitSeconds()}, {"today_xp", t["xp"]},
                  {"today_lessons", t["lessons"]}, {"read", t["read"]}, {"goal_xp", GOAL_XP}, {"apps", t["apps"]}, {"hours", t.value("hours", json::object())}, {"days", s["days"]},
                  {"lock", lockReason()}, {"lock_note", s["lock"]["note"]}, {"parent_online", nowSec() - webSeen < 30},
                  {"game_left", (int)gameLeft()}, {"game_running", game ? game->name : ""},
                  {"mult", multiplier()}, {"day", t["date"]}, {"puzzles", t.value("puzzles", json::object())}, {"arena", arena()}, {"badges", badges}};
        studyView(v, parent);
        v["learn"] = studyApps();
        for (auto &app : appIds()) v["streaks"][app] = streakOf(app);
        boardView(v, parent);
        v["update"] = updateView(parent);
        v["launches"] = t.value("launches", json::array());
        json shelf = json::array();
        for (auto &a : apps)
            if (a.game && (parent || !tagOf(a.id).empty())) shelf.push_back({{"id", a.id}, {"name", a.name}, {"tag", tagOf(a.id)}});
        v["games"] = shelf;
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
        return v;
    }

    // ---------- child operations ----------
    json childOp(const std::string &op, const json &a, pid_t pid) {
        if (op == "state") return view();
        if (op == "heartbeat") {
            if (!isShell(pid)) throw Refused{"Only the Feather desktop may do this."};
            beatAt = nowSec();
            lastBeatOk = mono();
            beatBreak = truth(a, "break");
            beatApp = cut(str(a, "app"), 40);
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
        if (op == "game_start" || op == "opened") {
            if (!isShell(pid)) throw Refused{"Only the Feather desktop may do this."};
            if (op == "opened") { opened(cut(str(a, "name"), 40), mono()); return true; }
            return startGame(str(a, "id"));
        }
        if (op == "note_read" || op == "check_tick" || op == "check_send") {
            if (!isShell(pid)) throw Refused{"Only the Feather desktop may do this."};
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
                award(10, "First working program today", "build");
                return {{"gained", 10}};
            }
            return {{"gained", 0}};
        }
        if (op == "reading_start") { readingAt = nowSec(); return true; }
        if (op == "reading_done") {
            if (today()["read"].get<bool>()) return {{"gained", 0}};
            if (readingAt == 0 || nowSec() - readingAt < (testMode() ? 1 : 60)) throw Refused{"Take your time. Read for at least a minute."};
            today()["read"] = true;
            tally("ilm", "reading", 1, "day");
            award(10, "Daily reading", "ilm");
            return {{"gained", 10}};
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
        if (op == "puzzle_solved") {   // the puzzle screens are part of the desktop; each puzzle pays once a day
            if (!testMode() && !isShell(pid)) throw Refused{"Only the Feather desktop may do this."};
            return puzzleSolved(str(a, "puzzle"), integer(a, "seconds", 0));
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
        if (op == "wall") {
            std::string w = str(a, "wall");
            if (w != "forest" && w != "alpine" && w != "meadow" && w != "dunes") throw Refused{"No such wallpaper."};
            s["wall"] = w;
            dirty = true;
            return true;
        }
        if (op == "clear_messages") {   // from the child's own list: one by its id, or all of them
            const std::string id = a.contains("id") ? str(a, "id") : std::string();
            json keep = json::array();
            if (!id.empty())
                for (auto &m : s["messages"])
                    if (m["id"] != id) keep.push_back(m);
            s["messages"] = keep;
            dirty = true;
            return view();
        }
        if (op == "read_messages") {
            for (auto &m : s["messages"]) m["read"] = true;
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
            checkPassword(str(a, "password"), "computer");
            grant((int)std::max(5L, std::min(240L, integer(a, "minutes", 30))), "Parent at the computer");
            return true;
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
        log("Bought in the Fun Market: " + title);
        save(true);
        return true;
    }

    void grant(int minutes, const std::string &who) {
        json &t = today();
        // Make sure the full grant is usable even if the clock is already past the limit.
        int over = std::max(0, (int)t["used"].get<double>() - limitSeconds());
        t["bonus"] = t["bonus"].get<int>() + over + minutes * 60;
        if (inBedtime()) s["override_until"] = std::max(nowSec(), s["override_until"].get<double>()) + minutes * 60;
        s["lock"] = {{"manual", false}, {"note", ""}};
        log(who + " added " + S(minutes) + " minutes");
        save(true);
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
        if (op == "update_check" || op == "update_install" || op == "update_rollback") {
            if (!updatesSetUp() && op != "update_rollback") throw Refused{"Set updates up on the computer first: sudo feather-update setup"};
            runUpdater(op == "update_check" ? "check" : op == "update_install" ? "install" : "rollback");
            if (op != "update_check") log(std::string("Parent asked for ") + (op == "update_install" ? "the update to be installed" : "the earlier version"));
            save(true);
            return view(true);
        }
        made.clear();
        if (parentStudy(op, a) || parentApps(op, a) || planOp(op, a) || goalOp(op, a) || lockOp(op, a)) {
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
            else s["game_tags"][found->id] = tag;
            log("Parent set " + found->name + " to " + (tag == "off" ? "not allowed" : tag + " game"));
        } else if (op == "game_time") {
            long n = integer(a, "minutes", 0);
            if (n < 5 || n > 240) throw Refused{"Give from 5 to 240 minutes."};
            s["game_left"] = s["game_left"].get<double>() + n * 60;
            log("Parent added " + S((int)n) + " minutes of game time");
            message("Your parent gave you " + S((int)n) + " minutes of game time.", "info");
        } else if (op == "game_install") {
            installGame(str(a, "name"));
        } else if (op == "update_options") {
            s["update_auto"] = truth(a, "auto");
            s["update_child"] = truth(a, "child");
            log(std::string("Parent ") + (s["update_child"].get<bool>() ? "let" : "stopped") + " the child update from Settings, automatic updates " +
                (s["update_auto"].get<bool>() ? "on" : "off"));
        } else if (op == "backup_now") {
            keepBackup("manual-" + stamp());
        } else if (op == "backup_restore") {
            restoreBackup(str(a, "name"));
        } else if (op == "lock") {
            bool on = truth(a, "on");
            s["lock"] = {{"manual", on}, {"note", on ? cut(str(a, "note"), 200) : ""}};
            if (on) s["override_until"] = 0.0;
            log(std::string("Parent ") + (on ? "locked" : "unlocked") + " the computer");
            if (!on) message("Your parent unlocked the computer.", "info");
        } else if (op == "add_time") {
            int minutes = (int)std::max(5L, std::min(240L, integer(a, "minutes", 15)));
            grant(minutes, "Parent");
            message("Your parent added " + S(minutes) + " minutes.", "info");
        } else if (op == "adjust") {   // the parent adds or takes away screen time, game time or coins; it counts at once
            const std::string what = str(a, "what");
            const long amount = std::max(-999L, std::min(999L, integer(a, "amount", 0)));
            if (!amount) throw Refused{"Say how much to add or take away."};
            const std::string signedWord = amount > 0 ? "added " + S((int)amount) : "took away " + S((int)-amount);
            std::string unit;
            if (what == "screen") {
                unit = " minutes of screen time";
                json &t = today();
                if (amount > 0) grant((int)std::min(240L, amount), "Parent");
                else {   // never below nothing for the day
                    const int base = limitSeconds() - t["bonus"].get<int>();
                    t["bonus"] = std::max(-base, t["bonus"].get<int>() + (int)amount * 60);
                }
            } else if (what == "game") {
                unit = " minutes of game time";
                if (amount > 0) s["game_left"] = s["game_left"].get<double>() + std::min(240L, amount) * 60;
                else {   // bought time goes first, then today's free play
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
            message("Your parent " + signedWord + unit + ".", "info");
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
            s["settings"] = next;
            log("Parent changed the rules");
            message("Your parent changed the rules. Open Parent to see them.", "info");
        } else if (op == "request") {
            json *found = nullptr;
            for (auto &r : s["requests"])
                if (r["id"] == str(a, "id") && r["status"] == "waiting") { found = &r; break; }
            if (!found) throw Refused{"That request is already answered."};
            bool ok = truth(a, "approve");
            (*found)["status"] = ok ? "approved" : "declined";
            json r = *found;
            std::string title = r["title"];
            if (!ok) pay(r["cost"], -1);
            else if (r["kind"] == "time") grant(15, "Parent");
            log(std::string("Parent ") + (ok ? "approved" : "declined") + ": " + title);
            message(std::string(ok ? "Approved" : "Not this time, coins returned") + ": " + title, "info");
        } else if (op == "give") {
            std::string coin = str(a, "coin");
            long n = integer(a, "n", 0);
            if ((coin != "g" && coin != "s" && coin != "b") || n < 1 || n > 500) throw Refused{"Pick a coin and a number from 1 to 500."};
            s["wallet"][coin] = s["wallet"][coin].get<int>() + (int)n;
            std::string name = coin == "g" ? "gold" : coin == "s" ? "silver" : "bronze";
            log("Parent gave " + S((int)n) + " " + name + " coins");
            message("Your parent gave you " + S((int)n) + " " + name + " coins.", "info");
        } else if (op == "quest_add") {
            std::string title = cut(trim(str(a, "title")), 80);
            if (title.empty()) throw Refused{"Give the quest a name."};
            prepend(s["quests"], {{"id", randomHex(4)}, {"title", title}, {"detail", cut(str(a, "detail"), 300)},
                                  {"xp", (int)std::max(5L, std::min(100L, integer(a, "xp", 20)))}, {"status", "open"}}, 40);
            log("Parent added a quest: " + title);
            message("New quest from your parent: " + title, "info");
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
                message("Quest approved: " + title, "info");
            } else {
                s["quests"][i]["status"] = "open";
                message("Have another go: " + title, "info");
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

    // ---------- dispatch ----------
    json handle(uid_t uid, pid_t pid, const json &req) {
        std::string op = str(req, "op");
        json a = req.contains("args") && req["args"].is_object() ? req["args"] : json::object();
        if (uid == childUid) {
            if (op == "net_list" || op == "net_connect" || op == "bt_list" || op == "bt_power" || op == "bt_toggle" || op == "brightness" || op == "power")
                return hardware(op, a);  // slow calls stay outside the lock
            std::lock_guard<std::recursive_mutex> g(lock);
            rollDay();
            return childOp(op, a, pid);
        }
        if (uid == webUid || uid == 0) {
            std::lock_guard<std::recursive_mutex> g(lock);
            rollDay();
            if (uid == 0 && op == "health") return {{"version", currentVersion()}};
            if (op == "login") {
                checkPassword(str(a, "password"), "dashboard");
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
            return parentOp(op, a);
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
    double gameLeft() { return freeLeft() + std::max(0.0, s["game_left"].get<double>()); }
    bool puzzleOpen(const std::string &app) const {
        for (auto &p : catalog().packages)
            if (p.type == "game" && p.name == app) return true;
        return false;
    }
    json puzzleSolved(const std::string &puzzle, long seconds) {
        bool known = false;
        for (auto &p : catalog().packages) known |= p.type == "game";
        if (!known || !std::regex_match(puzzle, std::regex("[a-z]{3,16}"))) throw Refused{"No such puzzle."};
        json &done = today()["puzzles"];
        if (!done.is_object()) done = json::object();
        if (done.contains(puzzle)) return {{"gained", 0}};
        if (seconds < 3 || gameLeft() < 1) throw Refused{"That did not count."};
        done[puzzle] = seconds;
        chest("Puzzle solved", {{"b", 3}});
        award(5, "Puzzle solved");
        save(true);
        return {{"gained", 5}};
    }
    // screen time from a goal: only when it can be used, so bedtime and a parent's lock stay as they are
    bool screenReward(int minutes) override {
        if (inBedtime() || s["lock"]["manual"].get<bool>()) return false;
        json &t = today();
        const int over = std::max(0, (int)t["used"].get<double>() - limitSeconds());
        t["bonus"] = t["bonus"].get<int>() + over + minutes * 60;
        log("A goal reward added " + S(minutes) + " minutes of screen time");
        return true;
    }
    void spendGame(double secs) {
        json &t = today();
        t["game_used"] = t.value("game_used", 0.0) + secs;
        double free = std::min(secs, freeLeft());
        if (free > 0) t["free_used"] = t.value("free_used", 0.0) + free;
        s["game_left"] = std::max(0.0, s["game_left"].get<double>() - (secs - free));
        dirty = true;
    }
    json startGame(const std::string &id) {
        readApps(mono());
        const App *found = findApp(id);
        std::string tag = found && found->game ? tagOf(id) : "";
        if (tag.empty()) throw Refused{"That game is not allowed."};
        if (game) throw Refused{game->name + " is already open."};
        if (!lockReason().empty()) throw Refused{"Not now."};
        if (gameLeft() < 1) throw Refused{"No game time left. Get some in Rewards."};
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
        if (left < 1) return endGame(procs, "Game time is up.", m);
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
        std::thread([this, name, apt, cache] {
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
            log(error.empty() ? "Installed the game " + name : "Could not install " + name + ": " + error);
            save(true);
        }).detach();
    }

    // ---------- enforcement ----------
    bool isShell(pid_t pid) {
        if (link("/proc/" + S(pid) + "/exe") != SHELL_PATH) return false;
        // a desktop told to load extra code from somewhere else is not believed
        std::string env = "\n" + fileText("/proc/" + S(pid) + "/environ");
        for (const char *bad : {"QML_IMPORT_PATH=", "QML2_IMPORT_PATH=", "QT_PLUGIN_PATH=", "QT_QPA_PLATFORM_PLUGIN_PATH=", "LD_PRELOAD="})
            if (env.find(std::string("\n") + bad) != std::string::npos || env.find(std::string(1, '\0') + bad) != std::string::npos) return false;
        return true;
    }

    // Looked at the moment a program starts, and again on every tick. True when it was closed.
    bool judge(const Proc &p, double m, bool fresh) {
        if (helpers.count(p.pid)) return false;
        bool mine = ofGame(p);
        std::string what;
        if (fresh) mapsChecked.erase(p.pid);
        bool sound = !s["settings"]["only_installed"].get<bool>() || installed(p, m, what);
        if (fresh) mapsChecked.erase(p.pid);  // a program that has only just started has not loaded everything yet
        if (!sound) {
            kill(p.pid, SIGKILL);
            say("own:" + what, "Stopped a program that was not installed on this computer: " + what, what + " is not allowed. Only installed programs can run.", m);
            return true;
        }
        std::string hit;
        for (auto &x : s["settings"]["blocked"]) {
            std::string b = x.get<std::string>();
            if (p.exe == b || p.comm == b.substr(0, 15) || (!p.argv.empty() && baseOf(p.argv[0]) == b) || (p.argv.size() > 1 && interpreter(p.exe) && baseOf(p.argv[1]) == b)) hit = b;
        }
        if (!hit.empty()) {
            kill(p.pid, SIGKILL);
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
            say("game:" + name, "Stopped a game opened outside Games: " + name, "Open games from Games, so your game time is counted.", m);
            return true;
        }
        return false;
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
        auto procs = processes();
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
            time_t at = (time_t)nowSec();
            std::tm local{};
            localtime_r(&at, &local);
            std::string hour = std::to_string(local.tm_hour);
            t["hours"][hour] = (t["hours"].contains(hour) ? t["hours"][hour].get<double>() : 0.0) + gap;
            std::string app = game ? game->name : beating ? beatApp : "";
            if (!game && puzzleOpen(app)) spendGame(gap);
            if (!app.empty()) t["apps"][app] = (t["apps"].contains(app) ? t["apps"][app].get<double>() : 0.0) + gap;
            dirty = true;
            double left = secondsToStop();  // screen time or bedtime, whichever comes first
            for (int mark : {300, 60})
                if (lastLeft > mark && left <= mark) warn(mark == 300 ? "5 minutes left" : "1 minute left", "The computer locks soon. Save your work.");
            lastLeft = left;
        }
        if (!reason.empty() || paused) freeze(procs);
        else thaw(procs);
        for (auto it = mapsChecked.begin(); it != mapsChecked.end();)
            it = it->first && kill(it->first, 0) != 0 ? mapsChecked.erase(it) : std::next(it);
        for (auto &p : procs) judge(p, m, false);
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
