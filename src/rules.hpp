// Which apps may run, study mode, and the record of what was tried. Like the rest of the service it decides
// from the kernel's own list of processes, so it holds for the launcher, the terminal, Files and other apps alike.
#pragma once
#include <sys/file.h>

// The desktop's own apps. Settings, Screen Time and Parent are always there: without them there is no way to
// join Wi-Fi or to see the rules.
static const std::vector<std::pair<std::string, std::string>> BUILT_IN = {
    {"academic", "Academic"}, {"ilm", "Ilm"}, {"build", "Build"}, {"quran", "Qur'an"}, {"code", "Code"}, {"notes", "Notes"}, {"files", "Files"},
    {"terminal", "Terminal"}, {"browser", "Browser"}, {"arena", "Arena"}, {"rewards", "Feather"}, {"games", "Games"}, {"audio", "Audio"},
    {"settings", "Settings"}, {"screentime", "Screen Time"}, {"parent", "Parent"}};
static const std::set<std::string> ALWAYS_ON = {"settings", "screentime", "parent"};
static const std::map<std::string, std::string> BUILT_IN_GROUP = {{"academic", "study"}, {"ilm", "study"}, {"quran", "study"},
    {"build", "build"}, {"code", "build"}, {"arena", "play"}, {"games", "play"}};

static const std::set<std::string> TERMINALS = {"xterm", "uxterm", "roxterm", "lxterminal", "urxvt", "rxvt", "rxvt-unicode", "sakura", "qterminal",
                                                "xfce4-terminal", "st", "kitty", "alacritty", "terminator", "x-terminal-emulator"};
static const std::set<std::string> FILE_MANAGERS = {"spacefm", "zzzfm", "zzz-fm", "rox", "ROX-Filer", "pcmanfm", "thunar", "caja", "nemo", "nautilus", "dolphin"};
// Players and browsers that work inside a terminal. They count as apps, not as commands.
static const std::set<std::string> CONSOLE_APPS = {"mpg123", "mpg321", "ogg123", "mplayer", "ffplay", "cvlc", "vlc", "mocp", "cmus", "mpv", "mupdf",
                                                   "mupdf-x11", "mupdf-gl", "play", "aplay", "paplay", "pw-play", "w3m", "lynx", "links", "links2",
                                                   "elinks", "surf", "dillo"};
// Small parts of the system that draw on the screen but are not apps anyone opens.
static const std::set<std::string> SYSTEM_PARTS = {"xprop", "xdotool", "wmctrl", "xrandr", "xset", "xsetroot", "xinput", "xmodmap", "setxkbmap",
                                                   "xkbcomp", "xclip", "xsel", "xwininfo", "xrdb", "xdpyinfo", "numlockx", "unclutter", "xmessage",
                                                   "dconf-service", "fcitx", "fcitx5", "xss-lock", "picom", "openbox", "feather-shell", "feather-ctl",
                                                   "dbus-launch", "amixer", "wpctl", "pactl", "speech-dispatcher"};

struct Rules : Watch {
    std::map<pid_t, std::string> launched;  // session id of an app the desktop started -> that app
    std::map<pid_t, double> closing;        // asked to close, and when
    std::map<std::string, double> noted;    // blocked tries already written down
    std::string activityDir;
    bool studyWas = false;
    std::set<pid_t> keepNow;                // the desktop's own programs, worked out once a tick

    // ---------- the diary the parent reads ----------
    void activity(const std::string &kind, const std::string &text) {
        if (activityDir.empty()) return;
        const std::string file = activityDir + "/activity-" + dayString() + ".tsv";
        struct stat st;
        if (stat(file.c_str(), &st) == 0 && st.st_size > (2L << 20)) return;
        int fd = ::open(file.c_str(), O_WRONLY | O_APPEND | O_CREAT | O_CLOEXEC, 0600);
        if (fd < 0) return;
        std::string clean;
        for (unsigned char c : text.substr(0, 300)) clean += c < 32 || c == 127 ? ' ' : (char)c;
        const std::string line = std::to_string((long)nowSec()) + "\t" + kind + "\t" + clean + "\n";
        if (::write(fd, line.data(), line.size()) < 0) {}
        ::close(fd);
    }
    void openedNote(const std::string &name) override { activity("open", "Opened " + name); }
    // a try that was stopped; the same one over and over is written at most every few seconds
    void stopped(const std::string &name, const std::string &why, double m) {
        double &last = noted[name + why];
        if (last && m - last < 5) return;
        last = m;
        activity("blocked", "Tried to open " + name + ", blocked: " + why);
    }

    // ---------- what is allowed ----------
    std::string nameOfApp(const std::string &id) const {
        for (auto &b : BUILT_IN)
            if (b.first == id) return b.second;
        for (auto &p : catalog().packages)
            if (p.id == id) return p.name;
        if (const App *a = findApp(id)) return a->name;
        return id;
    }
    // came with antiX, as opposed to something a parent added after Feather was installed
    bool cameWithSystem(const std::string &id) const {
        const json &list = s["system_apps"];
        if (!list.is_array()) return true;
        for (auto &x : list)
            if (x == id) return true;
        return false;
    }
    bool appSwitch(const std::string &id) {
        if (ALWAYS_ON.count(id)) return true;
        const json &set = s["settings"]["apps"];
        if (set.is_object() && set.contains(id) && set[id].is_boolean()) return set[id];
        // Feather's own apps and packages start on; everything installed on the computer starts off,
        // except a game the parent has already sorted into puzzle or action
        return !findApp(id) || (s["game_tags"].is_object() && s["game_tags"].contains(id));
    }
    bool inStudyList(const std::string &id) {
        if (id == "yawmi") return true;          // the day is never study's enemy
        if (ALWAYS_ON.count(id)) return false;   // Settings and the parent's pages wait, even if listed
        for (auto &x : s["study"]["apps"])
            if (x == id) return true;
        return false;
    }
    // ---------- groups and blocks ----------
    std::string groupOf(const std::string &id) const {
        auto it = BUILT_IN_GROUP.find(id);
        if (it != BUILT_IN_GROUP.end()) return it->second;
        for (auto &p : catalog().packages)
            if (p.id == id) return p.group;
        return s["game_tags"].is_object() && s["game_tags"].contains(id) ? "play" : "tool";
    }
    // the block that holds this app now, or nothing: {id, what, reason, since, until (0: until lifted), by}
    const json *blockOn(const std::string &id) const {
        if (ALWAYS_ON.count(id) || !s.contains("blocks")) return nullptr;
        const std::string app = "app:" + id, group = "group:" + groupOf(id);
        for (auto &b : s["blocks"]) {
            const double until = b.value("until", 0.0);
            if ((until == 0 || nowSec() < until) && (b.value("what", "") == app || b.value("what", "") == group)) return &b;
        }
        return nullptr;
    }
    bool appAllowed(const std::string &id) { return appSwitch(id) && !blockOn(id) && (!studyNow() || inStudyList(id)); }
    std::string whyNot(const std::string &id) {
        if (!appSwitch(id)) return "your parent has it switched off";
        if (const json *b = blockOn(id)) {
            const std::string reason = b->value("reason", "");
            return reason.empty() ? "it is blocked" : "it is blocked: " + reason;
        }
        return "study mode is on";
    }

    // ---------- study mode ----------
    static int minuteOf(const std::string &hhmm) {
        return hhmm.size() == 5 ? std::atoi(hhmm.c_str()) * 60 + std::atoi(hhmm.c_str() + 3) : -1;
    }
    // Is a time on the weekly plan? ahead looks that many seconds into the future. Gives the end of that stretch.
    bool planned(long ahead, long *ends) {
        const time_t at = (time_t)nowSec() + ahead;
        std::tm t{};
        localtime_r(&at, &t);
        const int now = t.tm_hour * 60 + t.tm_min;
        for (auto &row : s["study"]["plan"]) {
            const int from = minuteOf(row.value("from", "")), to = minuteOf(row.value("to", ""));
            if (from < 0 || to < 0 || from == to) continue;
            bool today = false, yesterday = false;
            for (auto &d : row["days"]) {
                if (d == t.tm_wday) today = true;
                if (d == (t.tm_wday + 6) % 7) yesterday = true;
            }
            // a stretch may run past midnight
            const bool in = from < to ? today && now >= from && now < to : (today && now >= from) || (yesterday && now < to);
            if (in) {
                if (ends) *ends = at - t.tm_sec + 60L * ((to - now + 1440) % 1440);
                return true;
            }
        }
        return false;
    }
    bool studyNow() {
        const json &st = s["study"];
        if (st.value("on", false)) return nowSec() >= st.value("from", 0.0);
        if (nowSec() < st.value("paused_until", 0.0)) return false;
        return planned(0, nullptr);
    }
    // seconds until it starts, when that is close enough to warn about
    int studyStarts() {
        const json &st = s["study"];
        if (studyNow()) return 0;
        if (st.value("on", false)) return std::max(0, (int)(st.value("from", 0.0) - nowSec()));
        if (nowSec() + 120 < st.value("paused_until", 0.0)) return 0;
        for (int ahead = 15; ahead <= 120; ahead += 15)
            if (planned(ahead, nullptr)) return ahead;
        return 0;
    }
    std::string studyEnds() {
        long ends = 0;
        if (s["study"].value("on", false) || !studyNow() || !planned(0, &ends)) return "";
        std::tm t{};
        const time_t at = ends;
        localtime_r(&at, &t);
        char b[8];
        std::strftime(b, sizeof b, "%H:%M", &t);
        return b;
    }

    // ---------- whose program is this ----------
    static bool shellName(const std::string &n) { return n == "sh" || n == "bash" || n == "dash" || n == "zsh" || n == "fish"; }
    // The apps a process belongs to. A wrapper script's children belong to it; what is typed into a terminal
    // or opened from a file manager does not.
    std::vector<std::string> ownersOf(const Proc &p) {
        std::vector<std::string> out;
        Proc cur = p;
        for (int i = 0; i < 8; ++i) {
            const bool self = cur.pid == p.pid;
            if (TERMINALS.count(cur.exe)) {
                if (self) out.push_back("terminal");
                return out;
            }
            if (cur.path == SHARE + "/bin/feather-browser") return {"browser"};
            if (cur.exe == "feather-shell" || cur.exe == "openbox" || (!self && FILE_MANAGERS.count(cur.exe))) return out;
            for (auto &a : apps)
                if (runs(cur, a.program)) out.push_back(a.id);
            if (!out.empty()) return out;
            auto it = launched.find(cur.sid);
            if (it != launched.end()) return {it->second};
            if ((shellName(cur.exe) && cur.tty) || cur.ppid <= 1) return out;
            Proc up;
            if (!process(cur.ppid, up)) return out;
            cur = up;
        }
        return out;
    }
    bool fromDesktop(const Proc &p) {
        Proc up;
        bool gone = false;
        return p.ppid > 1 && process(p.ppid, up) && up.exe == "feather-shell" && rootFile("/proc/" + std::to_string(up.pid) + "/exe", gone);
    }
    static bool systemPart(const Proc &p) {
        if (SYSTEM_PARTS.count(p.exe) || p.path.rfind("/usr/libexec/", 0) == 0) return true;
        for (const char *start : {"ibus-", "gvfs", "at-spi", "xdg-", "polkit"})
            if (p.exe.rfind(start, 0) == 0) return true;
        return false;
    }
    // Closed when it is not an app that may run now. True when it was.
    bool appRule(const Proc &p, const std::vector<Proc> *all, double m) {
        if (keepNow.count(p.pid)) return false;
        // the class player, the audio app, the screen recorder and the reader for files the desktop itself opens
        if ((p.exe == "mpv" || p.exe == "ffmpeg" || p.exe.rfind("mupdf", 0) == 0) && fromDesktop(p)) return false;
        std::string name, why;
        const std::vector<std::string> owners = ownersOf(p);
        if (!owners.empty()) {
            for (auto &id : owners)
                if (appAllowed(id)) return false;
            name = nameOfApp(owners[0]);
            why = whyNot(owners[0]);
        } else {
            if (systemPart(p)) return false;
            if (!CONSOLE_APPS.count(p.exe) && !(gui.count(p.pid) && gui[p.pid])) return false;
            name = p.exe;
            why = "it is not one of the allowed apps";
        }
        // the desktop's own programs are never closed, whatever they look like
        if (all ? essentials(*all).count(p.pid) : essentials(processes()).count(p.pid)) return false;
        double &asked = closing[p.pid];
        // one that was running already is asked to close first, so work can be saved
        if (!asked && all && (studyNow() || blockOn(owners.empty() ? name : owners[0])) && appSwitch(owners.empty() ? name : owners[0])) {
            asked = m;
            kill(p.pid, SIGCONT);
            kill(p.pid, SIGTERM);
        } else if (!asked || m - asked > 8) {
            kill(p.pid, SIGKILL);
            asked = m - 8;
        }
        stopped(name, why, m);
        say("app:" + name, "Stopped an app: " + name + " (" + why + ")", name + " is closed: " + why + ".", m);
        return true;
    }
};
