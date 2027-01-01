// What may run in the child's account, what gets counted, and game mode.
// Everything here is decided by the root service from the kernel's own list of processes, never from
// what the desktop says it started.
#pragma once
#include <sys/sysmacros.h>
#include <climits>
#include <grp.h>
#include <linux/cn_proc.h>
#include <linux/connector.h>
#include <linux/netlink.h>
#include <sys/socket.h>
#include <sys/wait.h>

struct Proc {
    pid_t pid = 0, ppid = 0, sid = 0;
    std::string comm, exe, path;
    std::vector<std::string> argv;  // the first few words of its command line
    int tty = 0;
    char state = 'S';
};

struct App {
    std::string id, name, program;  // program: the real file that runs, or "" when it is only an interpreter
    std::vector<std::string> exec;
    bool game = false;
    std::string icon;     // the launcher's own picture, by name or path
};

struct Running {
    std::string id, name, token;
    bool action = false, warned = false;
    pid_t leader = 0;
    std::set<pid_t> members;
    double started = 0, ending = 0, played = 0;
};

static std::string realOf(const std::string &path) {
    char out[4096];
    return realpath(path.c_str(), out) ? std::string(out) : "";
}
static std::string baseOf(const std::string &p) { return p.substr(p.rfind('/') + 1); }
static bool interpreter(const std::string &name) {
    for (const char *k : {"sh", "bash", "dash", "env", "python", "python3", "perl", "ruby", "java", "wine", "mono", "node", "lua", "love"})
        if (name == k || name.rfind(std::string(k) + ".", 0) == 0 || (name.rfind("python3.", 0) == 0)) return true;
    return false;
}

// words in a launcher that only carry the real program: a terminal or a helper that picks one
static bool skipWord(const std::string &name) {
    for (const char *k : {"xterm", "uxterm", "roxterm", "lxterminal", "urxvt", "x-terminal-emulator", "desktop-defaults-run", "sudo", "gksu", "gksudo", "nice", "ionice", "setsid", "nohup"})
        if (name == k) return true;
    return false;
}

struct Watch : Journey {
    uid_t childUid = 0;
    std::string appDirs = "/usr/local/share/applications:/usr/share/applications";
    std::vector<App> apps;
    time_t appsAt = 0;
    double appsLooked = -100;
    std::unique_ptr<Running> game;
    std::set<pid_t> frozen, helpers;  // helpers: the warning windows this service opened itself
    std::map<pid_t, double> mapsChecked;
    std::map<pid_t, int> doubts;   // looks that failed in a row, for each program
    std::map<pid_t, bool> gui;  // has loaded the library that puts windows on the screen
    std::map<std::string, double> saidAt, launchedAt;
    bool thawedOnce = false;

    // ---------- processes ----------
    static std::string link(const std::string &path) {
        char buf[4096];
        ssize_t n = readlink(path.c_str(), buf, sizeof buf - 1);
        return n > 0 ? std::string(buf, n) : "";
    }
    bool process(pid_t pid, Proc &p) {
        std::string dir = "/proc/" + std::to_string(pid);
        struct stat st;
        if (stat(dir.c_str(), &st) != 0 || st.st_uid != childUid) return false;
        std::string text = fileText(dir + "/stat");
        size_t a = text.find('('), b = text.rfind(')');
        if (a == std::string::npos || b == std::string::npos || b + 2 > text.size()) return false;
        std::istringstream fields(text.substr(b + 2));
        long ppid, pgrp, session;
        if (!(fields >> p.state >> ppid >> pgrp >> session >> p.tty) || p.state == 'Z' || p.state == 'X') return false;
        p.pid = pid;
        p.ppid = (pid_t)ppid;
        p.sid = (pid_t)session;
        p.comm = text.substr(a + 1, b - a - 1);
        p.path = link(dir + "/exe");
        if (p.path.empty()) p.path = p.comm;
        p.exe = baseOf(p.path);
        std::string line = fileText(dir + "/cmdline");
        for (size_t i = 0; i < line.size() && p.argv.size() < 4;) {
            size_t end = line.find('\0', i);
            if (end == std::string::npos) end = line.size();
            p.argv.push_back(line.substr(i, end - i));
            i = end + 1;
        }
        return true;
    }
    std::vector<Proc> processes() {
        std::vector<Proc> out;
        DIR *d = opendir("/proc");
        if (!d) return out;
        while (dirent *e = readdir(d)) {
            std::string name = e->d_name;
            if (name.empty() || name.find_first_not_of("0123456789") != std::string::npos) continue;
            Proc p;
            if (process((pid_t)std::stol(name), p)) out.push_back(p);
        }
        closedir(d);
        return out;
    }

    // Only root can have written a file that came with the system. Anything the child made, copied,
    // renamed or downloaded belongs to the child, and so does a copy on a USB stick.
    static bool rootFile(const std::string &through, bool &gone) {
        struct stat st;
        gone = false;
        if (stat(through.c_str(), &st) != 0) {
            gone = errno == ENOENT || errno == ESRCH;
            return false;
        }
        return st.st_uid == 0 && !(st.st_mode & S_IWOTH);
    }
    // What can be said about one file a program runs code from. Only THEIRS is proof against it: UNSURE means
    // that the look itself failed, and GONE that there is nothing left to look at.
    enum class Owner { ROOTS, THEIRS, UNSURE, GONE };
    static Owner ownerOf(const std::string &through, const std::string &name, struct stat &st, int &err) {
        err = 0;
        if (testMode()) {   // tests make the look fail for one file
            const char *fail = std::getenv("FEATHER_TEST_UNSURE");
            if (fail && *fail && name.find(fail) != std::string::npos) { err = EIO; return Owner::UNSURE; }
        }
        if (stat(through.c_str(), &st) != 0) {
            err = errno;
            return err == ENOENT || err == ESRCH ? Owner::GONE : Owner::UNSURE;
        }
        return st.st_uid == 0 && !(st.st_mode & S_IWOTH) ? Owner::ROOTS : Owner::THEIRS;
    }
    // the file at the mapped path, if it is the very file that is mapped (same device and inode) and root's
    static bool sameRootFile(const std::string &path, const std::string &dev, long long inode) {
        struct stat st;
        unsigned maj = 0, min = 0;
        if (path.empty() || path[0] != '/' || std::sscanf(dev.c_str(), "%x:%x", &maj, &min) != 2 || stat(path.c_str(), &st) != 0) return false;
        return (long long)st.st_ino == inode && major(st.st_dev) == maj && minor(st.st_dev) == min && st.st_uid == 0 && !(st.st_mode & S_IWOTH);
    }
    static std::string whose(const struct stat &st) {
        char out[48];
        std::snprintf(out, sizeof out, "owner uid %u, mode %04o", (unsigned)st.st_uid, (unsigned)(st.st_mode & 07777));
        return out;
    }
    // Is the program, and every file it runs code from, one that was installed? When it is not, `detail` says which
    // file gave it away and why, for the parent and the log.
    bool installed(const Proc &p, double now, std::string &detail) {
        std::string dir = "/proc/" + std::to_string(p.pid);
        bool ok = true;  // every file is looked at, so a window library is seen even in a program that is not allowed
        bool unsure = false;
        std::string doubt;
        struct stat st;
        int err = 0;
        const Owner exe = ownerOf(dir + "/exe", p.path, st, err);
        if (exe == Owner::THEIRS) { detail = p.path + " (" + whose(st) + ")"; ok = false; }
        else if (exe == Owner::UNSURE) {
            struct stat at;
            if (!(stat(p.path.c_str(), &at) == 0 && at.st_uid == 0 && !(at.st_mode & S_IWOTH)))
                unsure = true, doubt = p.path + " (could not be looked at: " + std::strerror(err) + ")";
        }
        // the program loader run by hand would hide the real program from the check above
        double &looked = mapsChecked[p.pid];
        if (looked && now - looked < (interpreter(p.exe) ? 3 : 20)) return ok;
        looked = now;
        std::istringstream maps(fileText(dir + "/maps"));
        std::string line;
        while (std::getline(maps, line)) {
            std::istringstream f(line);
            std::string range, perms, offset, dev, path;
            long long inode = 0;
            f >> range >> perms >> offset >> dev >> inode;
            std::getline(f >> std::ws, path);
            if (perms.size() < 3 || perms[2] != 'x' || inode == 0) continue;
            if (path.find("/libX11.so") != std::string::npos || path.find("/libxcb.so") != std::string::npos) gui[p.pid] = true;
            // memory the program made for itself: Qt and the web engine build their machine code this way
            if (path.rfind("/memfd:", 0) == 0 || path.rfind("/dev/zero", 0) == 0 || path.rfind("/SYSV", 0) == 0) continue;
            const std::string file = path.substr(0, path.find(" (deleted)"));
            const Owner owner = ownerOf(dir + "/map_files/" + range, file, st, err);
            if (owner == Owner::THEIRS) {
                if (ok) detail = file + " (" + whose(st) + ")";
                ok = false;
            } else if (owner == Owner::UNSURE && !sameRootFile(file, dev, inode)) {
                unsure = true;
                if (doubt.empty()) doubt = file + " (could not be looked at: " + std::strerror(err) + ")";
            }
        }
        // a failed look is tried again while the program still runs; one that keeps failing is closed all the same
        if (!unsure) doubts.erase(p.pid);
        else if (++doubts[p.pid] >= 3) {
            if (ok) detail = doubt;
            ok = false;
        } else
            looked = 0;
        return ok;
    }

    // ---------- what is installed ----------
    void readApps(double now) {
        if (now - appsLooked < 15) return;
        appsLooked = now;
        std::vector<std::string> dirs;
        std::stringstream list(appDirs);
        for (std::string d; std::getline(list, d, ':');) dirs.push_back(d);
        time_t newest = 0;
        for (auto &d : dirs) {
            struct stat st;
            if (stat(d.c_str(), &st) == 0) newest = std::max(newest, st.st_mtime);
        }
        if (newest == appsAt && !apps.empty()) return;
        appsAt = newest;
        apps.clear();
        std::set<std::string> seenIds;
        for (auto &dir : dirs) {
            DIR *d = opendir(dir.c_str());
            if (!d) continue;
            while (dirent *e = readdir(d)) {
                std::string file = e->d_name;
                if (file.size() < 9 || file.compare(file.size() - 8, 8, ".desktop") != 0) continue;
                std::string path = dir + "/" + file;
                struct stat st;
                if (stat(path.c_str(), &st) != 0 || st.st_uid != 0 || st.st_size > 65536) continue;
                App a;
                a.id = file.substr(0, file.size() - 8);
                if (!seenIds.insert(a.id).second) continue;
                bool inside = false, hidden = false;
                std::string exec, categories;
                for (auto &line : lines(fileText(path))) {
                    if (!line.empty() && line[0] == '[') inside = line == "[Desktop Entry]";
                    if (!inside) continue;
                    size_t eq = line.find('=');
                    if (eq == std::string::npos) continue;
                    std::string k = trim(line.substr(0, eq)), v = trim(line.substr(eq + 1));
                    if (k == "Name") a.name = v;
                    else if (k == "Exec") exec = v;
                    else if (k == "Icon") a.icon = v;
                    else if (k == "Categories") categories = v;
                    else if ((k == "NoDisplay" || k == "Hidden") && v == "true") hidden = true;
                }
                if (a.name.empty() || exec.empty() || hidden) continue;
                std::string word;
                bool quoted = false;
                for (char c : exec + " ") {
                    if (c == '"') quoted = !quoted;
                    else if (c == ' ' && !quoted) {
                        if (!word.empty() && !(word.size() == 2 && word[0] == '%')) a.exec.push_back(word);
                        word.clear();
                    } else
                        word += c;
                }
                if (a.exec.empty()) continue;
                a.game = (";" + categories + ";").find(";Game;") != std::string::npos;
                for (auto &w : a.exec) {
                    if (w[0] == '-' || w.find('=') != std::string::npos) continue;
                    std::string full = w[0] == '/' ? w : which(w);
                    if (full.empty()) continue;
                    full = realOf(full);
                    if (full.empty() || interpreter(baseOf(full)) || skipWord(baseOf(full))) continue;
                    a.program = full;
                    break;
                }
                apps.push_back(a);
            }
            closedir(d);
        }
        std::sort(apps.begin(), apps.end(), [](const App &x, const App &y) { return x.name < y.name; });
    }
    static std::string which(const std::string &name) {
        for (const char *dir : {"/usr/local/games/", "/usr/games/", "/usr/local/bin/", "/usr/bin/", "/bin/"})
            if (access((std::string(dir) + name).c_str(), X_OK) == 0) return std::string(dir) + name;
        return "";
    }
    static bool runs(const Proc &p, const std::string &program) {
        if (program.empty()) return false;
        if (p.path == program) return true;
        // only an interpreter runs the file named after it: "cat that-script" is not running the script
        const size_t words = interpreter(p.exe) ? 3 : 1;
        for (size_t i = 0; i < p.argv.size() && i < words; ++i)
            if (!p.argv[i].empty() && p.argv[i][0] == '/' && (p.argv[i] == program || realOf(p.argv[i]) == program)) return true;
        return false;
    }
    const App *appOf(const Proc &p) const {
        for (auto &a : apps)
            if (runs(p, a.program)) return &a;
        return nullptr;
    }
    const App *findApp(const std::string &id) const {
        for (auto &a : apps)
            if (a.id == id) return &a;
        return nullptr;
    }
    std::string tagOf(const std::string &id) {
        const json &t = s["game_tags"];
        std::string v = t.is_object() && t.contains(id) && t[id].is_string() ? t[id].get<std::string>() : "";
        return v == "puzzle" || v == "action" ? v : "";
    }

    // ---------- the diary of what was opened ----------
    void opened(const std::string &name, double now) {
        double &last = launchedAt[name];
        if (last && now - last < 5) { last = now; return; }  // a program and its helpers are one opening
        last = now;
        json &t = s["today"];
        if (!t["launches"].is_array()) t["launches"] = json::array();
        t["launches"].insert(t["launches"].begin(), json{{"at", (long)nowSec()}, {"app", name}});
        while (t["launches"].size() > 100) t["launches"].erase(t["launches"].size() - 1);
        dirty = true;
        openedNote(name);
    }
    virtual void openedNote(const std::string &) {}
    void say(const std::string &key, const std::string &logged, const std::string &told, double now) {
        double &last = saidAt[key];
        if (last && now - last < 60) return;
        last = now;
        log(logged);
        message(told, "info");
        dirty = true;
    }

    // ---------- the session's own programs ----------
    // The script that starts the desktop, and starts its bars again after a game or a crash. It is known by the
    // installed file it runs, so it counts as part of the desktop also while no bars are up: at login during
    // bedtime, and after an action game. Without this it was frozen or closed there, and the screen stayed blank.
    const std::string sessionPath = testMode() ? envOr("FEATHER_SESSION", "/usr/local/bin/feather-session") : "/usr/local/bin/feather-session";
    bool sessionScript(const Proc &p) const {
        static const std::string sh = [] { char real[PATH_MAX]; return std::string(realpath("/bin/sh", real) ? real : "/bin/sh"); }();
        return p.path == sh && p.argv.size() > 1 && p.argv[1] == sessionPath;
    }
    // The desktop itself: what keeps running while everything else is frozen or closed.
    std::set<pid_t> essentials(const std::vector<Proc> &procs) {
        static const std::set<std::string> OWN = {"feather-shell", "openbox", "picom", "dbus-daemon", "dbus-run-session", "dbus-launch",
                                                  "pipewire", "pipewire-pulse", "wireplumber", "pulseaudio", "ssh-agent", "gpg-agent",
                                                  "feather-ctl", "amixer", "wpctl", "pactl"};  // the keyboard shortcuts, Super+Esc and the volume keys among them
        static const std::set<std::string> TOOLS = {"xprop", "xdotool", "wmctrl", "amixer", "wpctl", "pactl", "sleep", "pgrep", "feather-ctl", "picom"};
        // what the session script itself runs while it starts the desktop and watches it
        static const std::set<std::string> SESSION = {"xprop", "sleep", "pgrep", "feather-ctl", "picom", "id", "date", "cat", "mkdir", "chmod",
                                                      "mv", "wc", "xsetroot", "xmessage", "openbox"};
        std::map<pid_t, const Proc *> by;
        for (auto &p : procs) by[p.pid] = &p;
        std::set<pid_t> out, chain, script;
        for (auto &p : procs)
            if (sessionScript(p)) { script.insert(p.pid); out.insert(p.pid); }
        for (auto &p : procs)
            if (script.count(p.ppid) && SESSION.count(p.exe)) out.insert(p.pid);
        for (auto &p : procs) {
            bool gone = false;
            if (!rootFile("/proc/" + std::to_string(p.pid) + "/exe", gone)) continue;
            if (OWN.count(p.exe) || p.path.rfind("/usr/libexec/", 0) == 0) out.insert(p.pid);
            if (p.exe == "feather-shell" || p.exe == "openbox") {  // and the scripts that started them
                pid_t up = p.ppid;
                for (int i = 0; i < 12 && by.count(up); ++i) { chain.insert(up); up = by[up]->ppid; }
            }
        }
        for (pid_t c : chain) out.insert(c);
        for (auto &p : procs)
            if (TOOLS.count(p.exe) && (chain.count(p.ppid) || (by.count(p.ppid) && by[p.ppid]->exe == "feather-shell"))) out.insert(p.pid);
        return out;
    }

    // ---------- freezing ----------
    void freeze(const std::vector<Proc> &procs) {
        std::set<pid_t> keep = essentials(procs);
        if (game && game->ending) keep.insert(game->members.begin(), game->members.end());  // let it close
        for (auto &p : procs)
            if (!keep.count(p.pid) && p.state != 'T' && kill(p.pid, SIGSTOP) == 0) frozen.insert(p.pid);
    }
    void thaw(const std::vector<Proc> &procs) {
        for (auto &p : procs)
            if (p.state == 'T' && (frozen.count(p.pid) || !thawedOnce)) kill(p.pid, SIGCONT);
        thawedOnce = true;
        frozen.clear();
    }

    // ---------- starting a program as the child ----------
    // The new program gets the child's screen and sound, and nothing else from the child's environment.
    pid_t startAsChild(const std::vector<std::string> &argv, const std::vector<std::string> &extra) {
        std::map<std::string, std::string> env;
        for (const char *who : {"openbox", "feather-shell"}) {
            for (auto &p : processes()) {
                bool gone = false;
                if (p.exe != who || !rootFile("/proc/" + std::to_string(p.pid) + "/exe", gone)) continue;
                std::string all = fileText("/proc/" + std::to_string(p.pid) + "/environ");
                for (size_t i = 0; i < all.size();) {
                    size_t end = all.find('\0', i);
                    if (end == std::string::npos) end = all.size();
                    std::string one = all.substr(i, end - i);
                    i = end + 1;
                    size_t eq = one.find('=');
                    std::string k = one.substr(0, eq);
                    for (const char *wanted : {"DISPLAY", "XAUTHORITY", "XDG_RUNTIME_DIR", "DBUS_SESSION_BUS_ADDRESS", "LANG", "PULSE_SERVER", "HOME"})
                        if (eq != std::string::npos && k == wanted) env[k] = one.substr(eq + 1);
                }
                break;
            }
            if (env.count("DISPLAY")) break;
        }
        if (!env.count("DISPLAY")) return 0;
        passwd *who = getpwuid(childUid);
        if (!who || argv.empty()) return 0;
        std::string program = argv[0][0] == '/' ? argv[0] : which(argv[0]);
        if (program.empty()) return 0;
        env["USER"] = env["LOGNAME"] = who->pw_name;
        if (!env.count("HOME")) env["HOME"] = who->pw_dir;
        env["PATH"] = "/usr/local/games:/usr/games:/usr/local/bin:/usr/bin:/bin";
        std::vector<std::string> pairs = extra;
        for (auto &[k, v] : env) pairs.push_back(k + "=" + v);
        std::vector<gid_t> groups(64);
        int count = (int)groups.size();
        if (getgrouplist(who->pw_name, who->pw_gid, groups.data(), &count) < 0) count = 0;
        std::vector<char *> a, e;
        for (auto &x : argv) a.push_back(const_cast<char *>(x.c_str()));
        for (auto &x : pairs) e.push_back(const_cast<char *>(x.c_str()));
        a.push_back(nullptr);
        e.push_back(nullptr);
        std::string home = env["HOME"];
        uid_t uid = childUid;
        gid_t gid = who->pw_gid;
        bool root = geteuid() == 0;
        pid_t pid = fork();
        if (pid == 0) {
            setsid();
            if (root && (setgroups(count, groups.data()) != 0 || setgid(gid) != 0 || setuid(uid) != 0)) _exit(126);
            if (chdir(home.c_str()) != 0 && chdir("/") != 0) _exit(126);
            int null = open("/dev/null", O_RDWR);
            dup2(null, 0);
            dup2(null, 1);
            dup2(null, 2);
            for (int f = 3; f < 1024; ++f) close(f);
            execve(program.c_str(), a.data(), e.data());
            _exit(127);
        }
        return pid > 0 ? pid : 0;
    }

    // Is this process part of the game that was started? A game may start helpers that leave its group.
    bool ofGame(const Proc &p) {
        if (!game) return false;
        if (game->members.count(p.pid)) return true;
        bool yes = p.sid == game->leader || game->members.count(p.ppid) ||
                   ("\n" + fileText("/proc/" + std::to_string(p.pid) + "/environ")).find("FEATHER_GAME=" + game->token) != std::string::npos;
        if (yes) game->members.insert(p.pid);
        return yes;
    }
};

// ---------- hearing about every program the moment it starts ----------
// The kernel reports each fork and exec to root. This catches programs that live for less than a tick.
template <class F> static void listenForPrograms(F heard) {
    int fd = socket(PF_NETLINK, SOCK_DGRAM | SOCK_CLOEXEC, NETLINK_CONNECTOR);
    if (fd < 0) return;
    sockaddr_nl me{};
    me.nl_family = AF_NETLINK;
    me.nl_groups = CN_IDX_PROC;
    struct alignas(NLMSG_ALIGNTO) {
        char bytes[NLMSG_LENGTH(sizeof(cn_msg) + sizeof(proc_cn_mcast_op))];
    } ask{};
    auto *h = (nlmsghdr *)ask.bytes;
    h->nlmsg_len = sizeof ask.bytes;
    h->nlmsg_type = NLMSG_DONE;
    auto *m = (cn_msg *)NLMSG_DATA(h);
    m->id.idx = CN_IDX_PROC;
    m->id.val = CN_VAL_PROC;
    m->len = sizeof(proc_cn_mcast_op);
    *(proc_cn_mcast_op *)m->data = PROC_CN_MCAST_LISTEN;
    if (bind(fd, (sockaddr *)&me, sizeof me) != 0 || send(fd, ask.bytes, sizeof ask.bytes, 0) < 0) {
        close(fd);
        return;
    }
    std::thread([fd, heard] {
        char buf[4096] __attribute__((aligned(NLMSG_ALIGNTO)));
        for (;;) {
            sockaddr_nl from{};
            socklen_t len = sizeof from;
            ssize_t n = recvfrom(fd, buf, sizeof buf, 0, (sockaddr *)&from, &len);
            if (n <= 0) { usleep(100000); continue; }
            if (from.nl_pid != 0) continue;  // only the kernel is believed
            for (auto *h = (nlmsghdr *)buf; NLMSG_OK(h, n); h = NLMSG_NEXT(h, n)) {
                auto *m = (cn_msg *)NLMSG_DATA(h);
                proc_event event{}, *ev = &event;  // the message is not aligned for reading in place
                std::memcpy(&event, m->data, std::min<size_t>(m->len, sizeof event));
                if ((unsigned)ev->what == 0x2u) heard(ev->event_data.exec.process_tgid, (pid_t)0);
                else if ((unsigned)ev->what == 0x1u && ev->event_data.fork.child_pid == ev->event_data.fork.child_tgid)
                    heard(ev->event_data.fork.child_tgid, ev->event_data.fork.parent_tgid);
            }
        }
    }).detach();
}
