// The monitor: a second root process that featherd starts (featherd --monitor). It only watches and writes.
//
//  * Internet use: every packet on every network connection is seen through a capture socket, including inside a
//    VPN tunnel. It keeps who (account and program), where (name, address, port), how much and when. Encrypted
//    traffic is never opened: the site name comes from the name lookup or the unencrypted start of the connection.
//  * Programs: the kernel writes one accounting record for every process that ends, so a program that lives for a
//    few milliseconds is recorded too.
//
// Logs are in VAR/monitor, readable by root only. Old days are removed so they never fill the disk.
#pragma once
#include "monitor_common.hpp"
#include "files_watch.hpp"
#include <arpa/inet.h>
#include <deque>
#include <linux/acct.h>
#include <linux/cn_proc.h>
#include <linux/connector.h>
#include <linux/filter.h>
#include <linux/if_ether.h>
#include <linux/if_packet.h>
#include <linux/netlink.h>
#include <map>
#include <memory>
#include <net/if.h>
#include <set>
#include <sys/prctl.h>
#include <unordered_map>

namespace mon {

static volatile sig_atomic_t quit = 0;

struct Prog {
    pid_t pid = 0, ppid = 0;
    uid_t uid = 0;
    std::string comm, exe, name, detail;
    double start = 0, gone = 0, cpu = 0;
    bool own = false;  // a program file the child made, copied or downloaded
};

struct Flow {
    uint8_t proto = 0;
    std::string local, remote;  // 4 or 16 raw bytes
    uint16_t lport = 0, rport = 0;
    std::string iface, app, detail, user = "", host, hello;
    std::set<std::string> flags;
    double start = 0, last = 0, written = 0, closing = 0;
    uint64_t up = 0, down = 0, wup = 0, wdown = 0;  // w: already written to the log
    uint32_t next = 0;                              // next byte expected of the first message sent
    unsigned long id = 0, inode = 0;
    pid_t pid = 0;
    int tries = 0, packets = 0;
    bool inbound = false, child = false, looked = false, cont = false, judged = false, wantsHello = true, quiet = false;
};

struct Monitor {
    std::string dir, run, childName, childHome;
    uid_t childUid = 0;
    int sniff = -1, events = -1, acctFd = -1;
    bool accounting = false;
    off_t acctAt = 0;
    std::string acctPath;

    std::unordered_map<pid_t, Prog> live, ended;
    std::map<std::string, std::string> catalog;  // program file name -> the name in the app menu
    std::unordered_map<std::string, std::pair<std::string, double>> names;  // address -> looked-up name
    std::unordered_map<std::string, std::unique_ptr<Flow>> flows;
    std::vector<std::string> fresh;  // flows waiting to be matched to a program
    std::map<std::string, double> lookedUp, saidSlow;
    std::set<std::string> resolvers, tunnels, knownIfaces, alerted;
    struct Short { double first = 0, last = 0, total = 0, cpu = 0; int count = 0; std::string user, name, detail; };
    std::map<std::string, Short> brief;
    long shortMinute = 0;
    FILE *netOut = nullptr, *procOut = nullptr;
    std::string netDay, procDay;
    unsigned long flowIds = 0;
    json alerts = json::array();
    bool alertsDirty = false;
    uint64_t dropped = 0, missed = 0;
    double startedAt = nowSec(), boot = 0;
    std::unordered_map<unsigned long, pid_t> inodes;
    double inodeScan = 0;

    // ---------- small helpers ----------
    static std::string firstLine(const std::string &s) { return s.substr(0, s.find('\n')); }
    std::string userName(uid_t uid) {
        if (uid == childUid) return "child";
        if (uid < 1000 || uid == 65534) return "system";
        passwd *p = getpwuid(uid);
        return p ? p->pw_name : std::to_string(uid);
    }

    // ---------- alerts ----------
    void alert(const std::string &level, const std::string &kind, const std::string &key, const std::string &text) {
        std::string day = dayString(), mark = day + "|" + kind + "|" + key;
        if (!alerted.insert(mark).second) return;
        json entry = {{"at", (long)nowSec()}, {"level", level}, {"kind", kind}, {"key", key}, {"text", clean(text, 240)}};
        alerts.insert(alerts.begin(), entry);
        while (alerts.size() > 400) alerts.erase(alerts.end() - 1);
        alertsDirty = true;
    }
    void loadAlerts() {
        json a = json::parse(fileText(dir + "/alerts.json"), nullptr, false);
        if (a.is_array()) alerts = a;
        for (auto &x : alerts)
            if (x.contains("kind") && x.contains("key"))
                alerted.insert(dayOf(x.value("at", 0L)) + "|" + x.value("kind", "") + "|" + x.value("key", ""));
    }

    // ---------- files ----------
    FILE *dayFile(FILE *&f, std::string &day, const char *prefix, double at) {
        std::string d = dayOf((long)at);
        if (f && d == day) return f;
        if (f) std::fclose(f);
        day = d;
        std::string path = dir + "/" + prefix + d + ".tsv";
        struct stat st;
        // a day that has grown past its limit stops taking detail, so a flood cannot fill the disk
        long limit = std::string(prefix) == "net-" ? NET_DAY_BYTES : PROC_DAY_BYTES;
        if (stat(path.c_str(), &st) == 0 && st.st_size > limit) {
            alert("warn", "full", prefix, "Today's detail log is full. Totals stop growing until tomorrow.");
            f = nullptr;
            return nullptr;
        }
        int fd = ::open(path.c_str(), O_WRONLY | O_APPEND | O_CREAT | O_CLOEXEC, 0600);
        f = fd < 0 ? nullptr : fdopen(fd, "a");
        return f;
    }
    void checkFull() {
        struct stat st;
        if (netOut && fstat(fileno(netOut), &st) == 0 && st.st_size > NET_DAY_BYTES) { std::fclose(netOut); netOut = nullptr; netDay.clear(); }
        if (procOut && fstat(fileno(procOut), &st) == 0 && st.st_size > PROC_DAY_BYTES) { std::fclose(procOut); procOut = nullptr; procDay.clear(); }
    }
    void prune() {
        std::vector<std::pair<std::string, long>> days;  // date, file name
        std::vector<std::pair<std::string, std::string>> files;
        DIR *d = opendir(dir.c_str());
        if (!d) return;
        long total = 0;
        while (dirent *e = readdir(d)) {
            std::string n = e->d_name;
            if (n.size() < 8 || n.compare(n.size() - 4, 4, ".tsv") != 0) continue;
            struct stat st;
            if (stat((dir + "/" + n).c_str(), &st) == 0) total += st.st_size;
            size_t dash = n.find('-');
            if (dash != std::string::npos) files.push_back({n.substr(dash + 1, 10), n});
        }
        closedir(d);
        std::sort(files.begin(), files.end());
        std::string oldest = dayString(KEEP_DAYS - 1);
        for (auto &[date, n] : files) {
            if (date >= oldest && total <= TOTAL_BYTES) break;
            if (date == dayString()) continue;
            struct stat st;
            std::string path = dir + "/" + n;
            if (stat(path.c_str(), &st) == 0 && unlink(path.c_str()) == 0) total -= st.st_size;
        }
    }

    // ---------- programs ----------
    void readCatalog() {
        catalog.clear();
        for (const char *d : {"/usr/share/applications", "/usr/local/share/applications"}) {
            DIR *h = opendir(d);
            if (!h) continue;
            while (dirent *e = readdir(h)) {
                std::string file = e->d_name;
                if (file.size() < 9 || file.compare(file.size() - 8, 8, ".desktop") != 0) continue;
                std::string name, exec;
                bool inside = false, hidden = false;
                for (auto &line : lines(fileText(std::string(d) + "/" + file))) {
                    if (!line.empty() && line[0] == '[') inside = line == "[Desktop Entry]";
                    if (!inside) continue;
                    if (line.rfind("Name=", 0) == 0) name = line.substr(5);
                    else if (line.rfind("Exec=", 0) == 0) exec = line.substr(5);
                    else if (line == "NoDisplay=true") hidden = true;
                }
                std::string word = exec.substr(0, exec.find(' '));
                word = word.substr(word.rfind('/') + 1);
                if (!name.empty() && !word.empty() && !hidden && !interpreterName(word) && word != "env") catalog[word] = name;
            }
            closedir(h);
        }
        catalog["feather-browser"] = "Browser";
        catalog["feather-shell"] = "Feather desktop";
        catalog["featherd"] = "Feather service";
        catalog["feather-web"] = "Parent dashboard";
        catalog["tailscaled"] = "Tailscale";
    }
    bool readProg(pid_t pid, Prog &p) {
        std::string base = "/proc/" + std::to_string(pid);
        struct stat st;
        if (stat(base.c_str(), &st) != 0) return false;
        ProcStat s;
        if (!procStat(base, s)) return false;
        p.pid = pid;
        p.ppid = s.ppid;
        p.uid = st.st_uid;
        p.comm = s.comm;
        if (s.start > 0) p.start = boot + (double)s.start / sysconf(_SC_CLK_TCK);
        char buf[4096];
        ssize_t n = readlink((base + "/exe").c_str(), buf, sizeof buf - 1);
        p.exe = n > 0 ? std::string(buf, n) : "";
        if (p.exe.size() > 10 && p.exe.compare(p.exe.size() - 10, 10, " (deleted)") == 0) p.exe.resize(p.exe.size() - 10);
        std::vector<std::string> argv = cmdline(base);
        struct stat file;
        p.own = p.uid == childUid && stat((base + "/exe").c_str(), &file) == 0 && file.st_uid != 0;
        describe(p, argv);
        return true;
    }
    void describe(Prog &p, const std::vector<std::string> &argv) {
        std::string file = p.exe.empty() ? p.comm : p.exe.substr(p.exe.rfind('/') + 1);
        p.detail.clear();
        // the menu's names are only for installed programs: a copy called "feather-browser" stays a copy
        auto found = p.own ? catalog.end() : catalog.find(file);
        p.name = found != catalog.end() ? found->second : file;
        if (interpreterName(file))
            for (size_t i = 1; i < argv.size(); ++i) {
                if (argv[i] == "-c" || argv[i] == "-m") { if (argv[i] == "-m" && i + 1 < argv.size()) p.detail = argv[i + 1]; break; }
                if (argv[i].empty() || argv[i][0] == '-') continue;
                p.detail = argv[i].substr(argv[i].rfind('/') + 1);
                auto script = catalog.find(p.detail);
                if (script != catalog.end()) p.name = script->second;
                break;
            }
        if (p.detail.empty() && !p.exe.empty() && found == catalog.end() && p.uid == childUid && p.exe.rfind("/usr/", 0) != 0 && p.exe.rfind("/bin/", 0) != 0)
            p.detail = p.exe;  // a program from an unusual place: keep where it came from
        if (p.own) { p.name = file + " (child's own copy)"; p.detail = p.exe; }
        p.name = clean(p.name, 60);
        p.detail = clean(p.detail, 120);
    }
    const Prog *known(pid_t pid) {
        auto it = live.find(pid);
        if (it != live.end()) return &it->second;
        auto old = ended.find(pid);
        return old != ended.end() ? &old->second : nullptr;
    }
    // The name to show for a program's traffic: the web engine's helper processes are the app that started them,
    // and a terminal command says it came from a terminal.
    std::string appFor(const Prog &p, std::string &detail) {
        std::string name = p.name;
        detail = p.detail;
        bool helper = !p.own && p.comm.rfind("WebKit", 0) == 0 && p.exe.find("webkit") != std::string::npos;
        pid_t up = p.ppid;
        for (int i = 0; i < 12 && up > 1; ++i) {
            const Prog *a = known(up);
            if (!a) break;
            if (helper && a->comm.rfind("WebKit", 0) != 0 && a->comm != "bwrap" && a->comm != "xdg-dbus-proxy") { name = a->name; helper = false; }
            if (a->name == "Terminal" || a->comm == "xterm" || a->comm == "uxterm" || a->comm == "roxterm" || a->comm == "urxvt" || a->comm == "st") {
                if (detail.empty()) detail = "from a terminal";
                break;
            }
            up = a->ppid;
        }
        const Prog *parent = known(p.ppid);  // the Files app copies and moves with these two
        if (parent && parent->name == "Feather desktop" && (p.comm == "mv" || p.comm == "cp")) name = "Files";
        return name;
    }

    void seed() {
        DIR *d = opendir("/proc");
        if (!d) return;
        while (dirent *e = readdir(d)) {
            if (!std::isdigit((unsigned char)e->d_name[0])) continue;
            pid_t pid = atoi(e->d_name);
            Prog p;
            if (readProg(pid, p) && !kernelThread(p)) live[pid] = p;
        }
        closedir(d);
    }
    static bool kernelThread(const Prog &p) { return p.exe.empty() && (p.ppid == 2 || p.pid == 2); }
    void watchName(const Prog &p) {
        static const std::map<std::string, const char *> ways = {
            {"openvpn", "VPN"}, {"wg", "VPN"}, {"wg-quick", "VPN"}, {"wireguard-go", "VPN"}, {"openconnect", "VPN"}, {"vpnc", "VPN"}, {"pptp", "VPN"},
            {"xl2tpd", "VPN"}, {"charon", "VPN"}, {"nordvpn", "VPN"}, {"nordvpnd", "VPN"}, {"protonvpn", "VPN"}, {"mullvad", "VPN"}, {"mullvad-daemon", "VPN"},
            {"expressvpn", "VPN"}, {"windscribe", "VPN"}, {"warp-svc", "VPN"}, {"warp-cli", "VPN"}, {"zerotier-one", "VPN"}, {"tun2socks", "VPN"},
            {"psiphon", "proxy"}, {"proxychains", "proxy"}, {"proxychains4", "proxy"}, {"redsocks", "proxy"}, {"sing-box", "proxy"}, {"v2ray", "proxy"},
            {"xray", "proxy"}, {"trojan", "proxy"}, {"hysteria", "proxy"}, {"ss-local", "proxy"}, {"sslocal", "proxy"}, {"cloudflared", "proxy"},
            {"stunnel", "proxy"}, {"stunnel4", "proxy"}, {"tor", "Tor"}, {"obfs4proxy", "Tor"}, {"lyrebird", "Tor"}, {"snowflake-client", "Tor"},
            {"i2pd", "Tor"}, {"lokinet", "Tor"}, {"dnscrypt-proxy", "private DNS"}};
        auto w = ways.find(p.comm);
        if (w == ways.end()) w = ways.find(p.exe.substr(p.exe.rfind('/') + 1));
        if (w != ways.end())
            alert("high", "program", w->first, std::string("A ") + w->second + " program started: " + w->first + " (" + userName(p.uid) + ")");
    }

    // ---------- finished programs ----------
    void record(const Prog &p, double end, double cpu) {
        double dur = std::max(0.0, end - p.start);
        std::string user = userName(p.uid);
        if (dur < 5) {  // many tiny helpers come and go; keep one line a minute for each kind, with a count
            long minute = (long)end / 60;
            if (minute != shortMinute) flushShorts();
            shortMinute = minute;
            Short &s = brief[user + "\t" + p.name + "\t" + p.detail];
            if (!s.count) { s.first = p.start; s.user = user; s.name = p.name; s.detail = p.detail; }
            s.count++;
            s.last = end;
            s.total += dur;
            s.cpu += cpu;
            return;
        }
        writeProc(p.start, end, dur, user, p.name, p.detail, p.pid, cpu, 1);
    }
    void writeProc(double start, double end, double dur, const std::string &user, const std::string &name, const std::string &detail,
                   pid_t pid, double cpu, int count) {
        if (FILE *f = dayFile(procOut, procDay, "procs-", end))
            std::fprintf(f, "%.0f\t%.0f\t%.1f\t%s\t%s\t%s\t%d\t%.1f\t%d\n", start, end, dur, clean(user, 40).c_str(), name.c_str(), detail.c_str(), (int)pid, cpu, count);
    }
    void flushShorts() {
        for (auto &[key, s] : brief) writeProc(s.first, s.last, s.total, s.user, s.name, s.detail, 0, s.cpu, s.count);
        brief.clear();
    }

    // The kernel writes these itself as each process ends, so none is too short to be seen.
    bool startAccounting() {
        acctPath = run + "/monitor-acct";
        int fd = ::open(acctPath.c_str(), O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0600);
        if (fd < 0) return false;
        close(fd);
        if (acct(acctPath.c_str()) != 0) return false;
        acctFd = ::open(acctPath.c_str(), O_RDWR | O_CLOEXEC);
        acctAt = 0;
        return acctFd >= 0;
    }
    void readAccounting() {
        if (!accounting) return;
        acct_v3 r;
        while (pread(acctFd, &r, sizeof r, acctAt) == (ssize_t)sizeof r) {
            acctAt += sizeof r;
            if (r.ac_version != 3) continue;
            const double secs = 100.0;  // the record counts in hundredths of a second
            double dur = r.ac_etime / secs, cpu = (unpack(r.ac_utime) + unpack(r.ac_stime)) / secs;
            pid_t pid = r.ac_pid;
            Prog p;
            auto it = live.find(pid);
            bool seen = false;
            if (it != live.end()) { p = it->second; seen = true; }
            else {
                auto old = ended.find(pid);
                if (old != ended.end()) { p = old->second; seen = true; }
            }
            std::string comm(r.ac_comm, strnlen(r.ac_comm, sizeof r.ac_comm));
            if (!seen) {
                if (comm.rfind("kworker", 0) == 0 || r.ac_ppid == 2) continue;
                p.pid = pid;
                p.ppid = r.ac_ppid;
                p.uid = r.ac_uid;
                p.comm = comm;
                auto found = catalog.find(comm);
                p.name = clean(found != catalog.end() ? found->second : comm, 60);
            } else if (p.comm != comm && p.exe.substr(p.exe.rfind('/') + 1).rfind(comm, 0) != 0) {
                p.name = clean(comm, 60);  // it became another program before we could look
                p.detail.clear();
                p.comm = comm;
            }
            p.uid = r.ac_uid;
            double end = nowSec();
            p.start = end - dur;
            auto gone = ended.find(pid);
            if (gone != ended.end()) { end = gone->second.gone; p.start = end - dur; }
            record(p, end, cpu);
            watchName(p);
            live.erase(pid);
            ended.erase(pid);
        }
        if (acctAt > 1 << 20) {  // the raw file lives in memory; start it again once it has been read
            if (ftruncate(acctFd, 0) == 0) acctAt = 0;
        }
    }
    static double unpack(uint16_t c) { return (double)((c & 8191) << (3 * ((c >> 13) & 7))); }

    void openEvents() {
        events = socket(PF_NETLINK, SOCK_DGRAM | SOCK_CLOEXEC | SOCK_NONBLOCK, NETLINK_CONNECTOR);
        if (events < 0) return;
        sockaddr_nl a{};
        a.nl_family = AF_NETLINK;
        a.nl_groups = CN_IDX_PROC;
        int big = 4 << 20;
        setsockopt(events, SOL_SOCKET, SO_RCVBUFFORCE, &big, sizeof big);
        if (bind(events, (sockaddr *)&a, sizeof a) != 0) { close(events); events = -1; return; }
        char buf[NLMSG_SPACE(sizeof(cn_msg) + sizeof(int))] = {};
        nlmsghdr *h = (nlmsghdr *)buf;
        cn_msg *m = (cn_msg *)NLMSG_DATA(h);
        h->nlmsg_len = NLMSG_LENGTH(sizeof(cn_msg) + sizeof(int));
        h->nlmsg_type = NLMSG_DONE;
        m->id.idx = CN_IDX_PROC;
        m->id.val = CN_VAL_PROC;
        m->len = sizeof(int);
        int listen = PROC_CN_MCAST_LISTEN;
        std::memcpy(m->data, &listen, sizeof listen);
        if (send(events, buf, h->nlmsg_len, 0) < 0) { close(events); events = -1; }
    }
    void readEvents() {
        alignas(nlmsghdr) char buf[8192];
        for (int i = 0; i < 4000; ++i) {
            ssize_t n = recv(events, buf, sizeof buf, 0);
            if (n < 0) {
                if (errno == ENOBUFS) { ++missed; continue; }
                return;
            }
            for (nlmsghdr *h = (nlmsghdr *)buf; NLMSG_OK(h, n); h = NLMSG_NEXT(h, n)) {
                cn_msg *m = (cn_msg *)NLMSG_DATA(h);
                if (m->id.idx != CN_IDX_PROC || m->len < 24) continue;
                proc_event event{}, *e = &event;  // the message is not aligned for reading in place
                std::memcpy(&event, m->data, std::min<size_t>(m->len, sizeof event));
                if ((unsigned)e->what == 0x1) {  // a new process
                    pid_t pid = e->event_data.fork.child_pid, parent = e->event_data.fork.parent_tgid;
                    if (pid != e->event_data.fork.child_tgid) continue;
                    auto from = live.find(parent);
                    if (from == live.end()) continue;
                    Prog p = from->second;
                    p.pid = pid;
                    p.ppid = parent;
                    p.start = nowSec();
                    live[pid] = p;
                } else if ((unsigned)e->what == 0x2) {  // it became another program
                    pid_t pid = e->event_data.exec.process_tgid;
                    auto was = live.find(pid);
                    double start = was != live.end() ? was->second.start : nowSec();
                    Prog p;
                    if (readProg(pid, p)) {
                        p.start = start;
                        live[pid] = p;
                        watchName(p);
                    }
                } else if ((unsigned)e->what == 0x80000000u) {  // it ended
                    pid_t pid = e->event_data.exit.process_pid;
                    if (pid != e->event_data.exit.process_tgid) continue;
                    auto it = live.find(pid);
                    if (it == live.end()) continue;
                    Prog p = it->second;
                    p.gone = nowSec();
                    ended[pid] = p;
                    live.erase(it);
                }
            }
        }
    }
    // ---------- files ----------
    Files files;
    // Did a program that fetches things from outside write this? The rules service then holds the file for a parent.
    bool hasInternet(pid_t pid) {
        std::set<std::string> inodes;
        const std::string dir = "/proc/" + std::to_string(pid) + "/fd";
        if (DIR *d = opendir(dir.c_str())) {
            while (dirent *e = readdir(d)) {
                char to[64];
                const ssize_t n = readlink((dir + "/" + e->d_name).c_str(), to, sizeof to - 1);
                if (n > 8 && std::string(to, 8) == "socket:[") inodes.insert(std::string(to + 8, n - 9));
            }
            closedir(d);
        }
        if (inodes.empty()) return false;
        for (const char *table : {"/proc/net/tcp", "/proc/net/tcp6", "/proc/net/udp", "/proc/net/udp6"}) {
            std::istringstream in(fileText(table));
            std::string line;
            std::getline(in, line);
            while (std::getline(in, line)) {
                std::istringstream f(line);
                std::string word, inode;
                for (int i = 0; i < 10 && f >> word; ++i) inode = word;
                if (inodes.count(inode)) return true;
            }
        }
        return false;
    }
    void downloaded(pid_t pid, const std::string &path) {
        const Prog *p = known(pid);
        Prog read;
        if (!p) {
            if (!readProg(pid, read)) return;
            p = &read;
        }
        if (p->uid != childUid) return;
        const bool shared = path.rfind("/tmp/", 0) == 0 || path.rfind("/var/tmp/", 0) == 0 || path.rfind("/dev/shm/", 0) == 0;
        if (!shared && path.rfind(files.home + "/", 0) != 0 && !files.onStick(path)) return;
        const std::string name = p->exe.empty() ? p->comm : p->exe.substr(p->exe.rfind('/') + 1);
        static const std::set<std::string> TOOLS = {"wget", "curl", "aria2c", "yt-dlp", "youtube-dl", "scp", "sftp", "rsync", "ftp", "lftp", "axel",
                                                    "git-remote-http", "git-remote-https", "transmission-cli", "transmission-gtk", "qbittorrent"};
        static const std::set<std::string> BROWSERS = {"feather-browser", "firefox", "firefox-esr", "chromium", "seamonkey", "WebKitNetworkProcess", "QtWebEngineProcess"};
        bool outside = TOOLS.count(name) > 0;
        if (name == "git")
            for (auto &word : cmdline("/proc/" + std::to_string(pid))) outside = outside || word == "clone";
        // python -m yt_dlp and the like
        if (p->detail == "yt_dlp" || p->detail == "youtube_dl" || p->detail == "yt-dlp") outside = true;
        // browsers keep their own working files in the scratch folders; only what they put among the child's files counts
        if (!outside && !shared) outside = BROWSERS.count(name) || (interpreterName(name) && hasInternet(pid));
        if (!outside) return;
        const int fd = ::open((run + "/incoming").c_str(), O_WRONLY | O_APPEND | O_CREAT | O_CLOEXEC, 0600);
        if (fd < 0) return;
        const std::string line = path + "\n";
        if (path.find('\n') == std::string::npos && ::write(fd, line.data(), line.size()) < 0) {}
        ::close(fd);
    }
    bool actor(pid_t pid, std::string &user, std::string &app) {
        const Prog *p = known(pid);
        Prog read;
        if (!p) {
            if (!readProg(pid, read)) return false;
            p = &read;
        }
        std::string detail;
        user = userName(p->uid);
        app = appFor(*p, detail);
        return true;
    }
    void forgetEnded(bool all) {
        double now = nowSec();
        for (auto it = ended.begin(); it != ended.end();)
            if (all || now - it->second.gone > (accounting ? 20 : 2)) {
                // with accounting, a process still here ran a thread longer than its first one; without it this is the record
                if (!accounting) record(it->second, it->second.gone, 0);
                it = ended.erase(it);
            } else
                ++it;
    }

    // Programs still running are written down once a minute, so a power cut does not lose them.
    void saveRunning() {
        json list = json::array();
        double now = nowSec();
        for (auto &[pid, p] : live)
            if (now - p.start > 30) list.push_back({{"pid", pid}, {"uid", p.uid}, {"name", p.name}, {"detail", p.detail}, {"start", (long)p.start}});
        writeFile(dir + "/running.json", json{{"boot", bootId()}, {"at", (long)now}, {"list", list}}.dump(-1, ' ', false, json::error_handler_t::replace));
        writeFile(dir + "/alive", bootId() + " " + std::to_string((long)now) + "\n");
    }
    void recover() {
        json was = json::parse(fileText(dir + "/running.json"), nullptr, false);
        std::istringstream alive(fileText(dir + "/alive"));
        std::string lastBoot;
        long lastAt = 0;
        alive >> lastBoot >> lastAt;
        if (lastAt && lastBoot == bootId() && nowSec() - lastAt > 90)
            alert("high", "gap", std::to_string(lastAt), "The monitor was not running from " + clockOf(lastAt) + " to " + clockOf((long)nowSec()) + ".");
        if (!was.is_object() || !was.contains("list")) return;
        bool same = was.value("boot", "") == bootId();
        double at = was.value("at", 0L);
        for (auto &x : was["list"]) {
            pid_t pid = x.value("pid", 0);
            auto it = live.find(pid);
            if (same && it != live.end() && std::abs(it->second.start - x.value("start", 0L)) < 3) continue;  // still running
            writeProc(x.value("start", 0L), at, at - x.value("start", 0L), userName(x.value("uid", 0)), x.value("name", ""),
                      same ? x.value("detail", "") : "until the computer went off", pid, 0, 1);
        }
    }

    // ---------- network ----------
    bool openCapture() {
        sniff = socket(AF_PACKET, SOCK_DGRAM | SOCK_CLOEXEC | SOCK_NONBLOCK, htons(ETH_P_ALL));
        if (sniff < 0) return false;
        int big = 8 << 20;
        if (setsockopt(sniff, SOL_SOCKET, SO_RCVBUFFORCE, &big, sizeof big) != 0) setsockopt(sniff, SOL_SOCKET, SO_RCVBUF, &big, sizeof big);
        return true;
    }
    static std::string ifaceName(int index) {
        static std::map<int, std::pair<std::string, double>> cache;
        auto &c = cache[index];
        if (c.first.empty() || nowSec() - c.second > 5) {
            char n[IF_NAMESIZE] = {};
            c = {if_indextoname(index, n) ? n : "?", nowSec()};
        }
        return c.first;
    }
    void readPackets() {
        constexpr int N = 32, SIZE = 4096;
        static std::vector<unsigned char> store(N * SIZE);
        mmsghdr msgs[N];
        iovec iov[N];
        sockaddr_ll from[N];
        for (int round = 0; round < 64; ++round) {
            std::memset(msgs, 0, sizeof msgs);
            for (int i = 0; i < N; ++i) {
                iov[i] = {store.data() + i * SIZE, SIZE};
                msgs[i].msg_hdr.msg_iov = &iov[i];
                msgs[i].msg_hdr.msg_iovlen = 1;
                msgs[i].msg_hdr.msg_name = &from[i];
                msgs[i].msg_hdr.msg_namelen = sizeof from[i];
            }
            int got = recvmmsg(sniff, msgs, N, MSG_DONTWAIT | MSG_TRUNC, nullptr);
            if (got <= 0) break;
            for (int i = 0; i < got; ++i)
                packet(store.data() + i * SIZE, std::min<size_t>(msgs[i].msg_len, SIZE), msgs[i].msg_len, from[i]);
            if (fresh.size()) match();
            if (got < N) break;
        }
    }
    static bool isPrivate(const std::string &a) {
        const unsigned char *p = (const unsigned char *)a.data();
        if (a.size() == 4)
            return p[0] == 10 || p[0] == 127 || (p[0] == 172 && p[1] >= 16 && p[1] < 32) || (p[0] == 192 && p[1] == 168) || (p[0] == 169 && p[1] == 254) ||
                   (p[0] == 100 && p[1] >= 64 && p[1] < 128) || p[0] >= 224 || p[0] == 0;
        static const unsigned char one[16] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1};
        return (p[0] & 0xfe) == 0xfc || (p[0] == 0xfe && (p[1] & 0xc0) == 0x80) || p[0] == 0xff || std::memcmp(p, one, 16) == 0;
    }
    static std::string ipText(const std::string &a) {
        char out[INET6_ADDRSTRLEN] = "";
        if (a.size() == 4 || a.size() == 16) inet_ntop(a.size() == 4 ? AF_INET : AF_INET6, a.data(), out, sizeof out);
        return out;
    }

    void packet(const unsigned char *d, size_t have, size_t full, const sockaddr_ll &ll) {
        uint16_t ether = ntohs(ll.sll_protocol);
        std::string src, dst;
        uint8_t proto = 0;
        size_t at = 0, total = full;
        if (ether == ETH_P_IP) {
            if (have < 20 || (d[0] >> 4) != 4) return;
            at = (d[0] & 15) * 4;
            proto = d[9];
            src.assign((const char *)d + 12, 4);
            dst.assign((const char *)d + 16, 4);
            if (((d[6] & 0x1f) << 8 | d[7]) != 0) at = have;  // a later fragment: count the bytes, there is no header
        } else if (ether == ETH_P_IPV6) {
            if (have < 40) return;
            proto = d[6];
            src.assign((const char *)d + 8, 16);
            dst.assign((const char *)d + 24, 16);
            at = 40;
            for (int i = 0; i < 6 && (proto == 0 || proto == 43 || proto == 60 || proto == 44) && at + 8 <= have; ++i) {
                uint8_t next = d[at];
                at += proto == 44 ? 8 : (d[at + 1] + 1) * 8;
                proto = next;
            }
            if (proto == 58) return;  // housekeeping of the network itself
        } else
            return;
        std::string iface = ifaceName(ll.sll_ifindex);
        bool lo = ll.sll_hatype == 772, out = ll.sll_pkttype == PACKET_OUTGOING;
        if (lo && out) return;  // the same packet arrives again
        uint16_t sport = 0, dport = 0;
        const unsigned char *data = nullptr;
        size_t len = 0;
        uint32_t seq = 0;
        uint8_t tcp = 0;
        if ((proto == 6 || proto == 17) && at + 8 <= have) {
            sport = d[at] << 8 | d[at + 1];
            dport = d[at + 2] << 8 | d[at + 3];
            if (proto == 17) {
                data = d + at + 8;
                len = have - at - 8;
            } else if (at + 20 <= have) {
                size_t off = (d[at + 12] >> 4) * 4;
                seq = (uint32_t)d[at + 4] << 24 | d[at + 5] << 16 | d[at + 6] << 8 | d[at + 7];
                tcp = d[at + 13];
                if (at + off <= have) { data = d + at + off; len = have - at - off; }
            }
        }
        if (lo) {
            // On the loopback only two things matter: name lookups to a local resolver, and programs using a local proxy.
            bool dns = dport == 53 || sport == 53;
            bool proxy = proto == 6 && len >= 3 && ((data[0] == 5 && len == (size_t)data[1] + 2 && data[1] >= 1 && data[1] < 10) || (len > 8 && !std::memcmp(data, "CONNECT ", 8)));
            if (!dns && !proxy) return;
            out = dport == 53 || proxy;
        }
        const std::string &local = out ? src : dst, &remote = out ? dst : src;
        uint16_t lport = out ? sport : dport, rport = out ? dport : sport;
        if (proto == 17 && (rport == 67 || lport == 68 || rport == 547 || rport == 5353 || rport == 1900 || (remote.size() == 4 && (unsigned char)remote[0] >= 224))) return;
        if (rport == 546 || lport == 546) return;
        std::string key;
        key.reserve(48);
        key += (char)proto;
        key += local;
        key += (char)(lport >> 8);
        key += (char)lport;
        key += remote;
        key += (char)(rport >> 8);
        key += (char)rport;
        double now = nowSec();
        auto found = flows.find(key);
        if (found == flows.end()) {
            if (proto == 6 && (tcp & 4) && !len) return;  // a reset for something already closed
            if (flows.size() >= 3000) sweep(true);
            auto f = std::make_unique<Flow>();
            f->proto = proto;
            f->local = local;
            f->remote = remote;
            f->lport = lport;
            f->rport = rport;
            f->iface = iface;
            f->start = f->written = now;
            f->id = ++flowIds;
            f->inbound = !out && (proto != 6 || (tcp & 0x12) == 0x02) && !lo;
            if (tunnels.count(iface)) f->flags.insert("in-vpn");
            if (lo) f->quiet = true;
            found = flows.emplace(key, std::move(f)).first;
            if (proto == 6 || proto == 17) fresh.push_back(key);
        }
        Flow &f = *found->second;
        f.last = now;
        f.packets++;
        (out ? f.up : f.down) += total;
        if (proto == 6) {
            if (tcp & 4) f.closing = now;
            if (tcp & 1) f.closing = f.closing ? f.closing : now + 3;
            if (tcp & 2 && out) f.next = seq + 1;
        }
        if ((sport == 53 || dport == 53) && proto == 17 && len >= 12) dnsPacket(f, data, len);
        if (out && len && f.wantsHello) firstWords(f, data, len, seq);
        if (proto == 17 && out && len == 148 && data[0] == 1 && !data[1] && !data[2] && !data[3]) f.flags.insert("wireguard");
        if (proto == 17 && out && rport != 53 && (len == 14 || len == 42 || len == 54) && data && data[0] == 0x38) f.flags.insert("openvpn");
        if (proto == 47 || proto == 50) f.flags.insert("ipsec-gre");
    }

    // ---------- names ----------
    static std::string dnsName(const unsigned char *d, size_t len, size_t &at) {
        std::string out;
        size_t p = at;
        bool jumped = false;
        for (int hop = 0; hop < 60 && p < len; ++hop) {
            uint8_t n = d[p];
            if (!n) { ++p; break; }
            if ((n & 0xc0) == 0xc0) {
                if (p + 1 >= len) break;
                if (!jumped) at = p + 2;
                jumped = true;
                p = (n & 0x3f) << 8 | d[p + 1];
                continue;
            }
            if (p + 1 + n > len || out.size() > 250) break;
            if (!out.empty()) out += '.';
            for (size_t i = 0; i < n; ++i) {
                char c = d[p + 1 + i];
                out += std::isalnum((unsigned char)c) || c == '-' || c == '_' ? (char)std::tolower((unsigned char)c) : '?';
            }
            p += 1 + n;
        }
        if (!jumped) at = p;
        return out;
    }
    void dnsPacket(Flow &f, const unsigned char *d, size_t len) {
        bool answer = d[2] & 0x80;
        int questions = d[4] << 8 | d[5], answers = d[6] << 8 | d[7];
        if (questions != 1) return;
        size_t at = 12;
        std::string name = dnsName(d, len, at);
        at += 4;
        if (name.empty() || name.find('?') != std::string::npos) return;
        if (!answer) {
            pending.push_back({f.id, name});
            return;
        }
        for (int i = 0; i < answers && i < 40 && at + 10 < len; ++i) {
            dnsName(d, len, at);
            if (at + 10 > len) break;
            int type = d[at] << 8 | d[at + 1], size = d[at + 8] << 8 | d[at + 9];
            at += 10;
            if (at + size > len) break;
            if ((type == 1 && size == 4) || (type == 28 && size == 16)) {
                if (names.size() > 6000) names.clear();
                names[std::string((const char *)d + at, size)] = {name, nowSec()};
            }
            at += size;
        }
    }
    std::map<std::string, std::set<size_t>> under;
    std::vector<std::pair<unsigned long, std::string>> pending;  // lookups waiting to be matched to a program

    static bool serverName(const std::string &h, std::string &out) {
        const unsigned char *d = (const unsigned char *)h.data();
        size_t n = h.size();
        if (n < 43 || d[0] != 22) return false;
        // join the handshake records before reading them
        std::string body;
        for (size_t p = 0; p + 5 <= n && (unsigned char)h[p] == 22;) {
            size_t l = d[p + 3] << 8 | d[p + 4];
            body.append(h, p + 5, std::min(l, n - p - 5));
            p += 5 + l;
        }
        d = (const unsigned char *)body.data();
        n = body.size();
        if (n < 39 || d[0] != 1) return false;
        size_t p = 38;
        if (p >= n) return false;
        p += 1 + d[p];
        if (p + 2 > n) return false;
        p += 2 + (d[p] << 8 | d[p + 1]);
        if (p + 1 > n) return false;
        p += 1 + d[p];
        if (p + 2 > n) return false;
        p += 2;
        while (p + 4 <= n) {
            int type = d[p] << 8 | d[p + 1];
            size_t l = d[p + 2] << 8 | d[p + 3];
            p += 4;
            if (type == 0 && p + 5 <= n) {
                size_t len = d[p + 3] << 8 | d[p + 4];
                if (p + 5 + len > n) return false;
                out = body.substr(p + 5, len);
                return true;
            }
            p += l;
        }
        return false;
    }
    void firstWords(Flow &f, const unsigned char *data, size_t len, uint32_t seq) {
        if (f.proto == 17) { f.wantsHello = false; return; }
        if (f.hello.empty()) {
            if (len >= 4 && data[0] == 22 && data[1] == 3) {
                f.hello.assign((const char *)data, len);
                f.next = seq + len;
            } else {
                std::string s((const char *)data, std::min<size_t>(len, 2000));
                f.wantsHello = false;
                for (const char *m : {"GET ", "POST ", "HEAD ", "PUT ", "DELETE ", "OPTIONS ", "PATCH ", "CONNECT "})
                    if (s.rfind(m, 0) == 0) {
                        size_t h = s.find("\r\nHost:");
                        if (h == std::string::npos) h = s.find("\r\nhost:");
                        if (h != std::string::npos) f.host = hostOnly(s.substr(h + 7, s.find('\r', h + 7) - h - 7));
                        if (s.rfind("CONNECT ", 0) == 0) { f.flags.insert("proxy"); f.host = hostOnly(s.substr(8, s.find(' ', 8) - 8)); }
                        else if (s.compare(s.find(' ') + 1, 7, "http://") == 0) f.flags.insert("proxy");
                    }
                if (len >= 3 && data[0] == 5 && data[1] >= 1 && data[1] < 10 && len == (size_t)data[1] + 2) f.flags.insert("proxy");
                if (len >= 9 && data[0] == 4 && (data[1] == 1) && data[len - 1] == 0) f.flags.insert("proxy");
                if (s.rfind("SSH-2.0", 0) == 0) f.flags.insert("ssh");
                if (len >= 16 && data[2] == 0x38 && (size_t)(data[0] << 8 | data[1]) == len - 2) f.flags.insert("openvpn");
                return;
            }
        } else if (seq == f.next) {
            f.hello.append((const char *)data, len);
            f.next += len;
        } else
            return;
        std::string name;
        if (serverName(f.hello, name)) {
            f.host = hostOnly(name);
            f.wantsHello = false;
            f.hello.clear();
        } else if (f.hello.size() > 6000) {
            f.wantsHello = false;
            f.hello.clear();
        }
    }
    static std::string hostOnly(std::string h) {
        h = trim(h);
        if (!h.empty() && h[0] != '[' && std::count(h.begin(), h.end(), ':') == 1) h = h.substr(0, h.find(':'));
        std::string out;
        for (char c : h.substr(0, 200))
            if (std::isalnum((unsigned char)c) || std::strchr(".-_:[]", c)) out += (char)std::tolower((unsigned char)c);
        return out;
    }

    // ---------- which program ----------
    struct Sock { unsigned long inode; uid_t uid; std::string remote; uint16_t rport; };
    static void sockets(const char *file, std::multimap<uint16_t, Sock> &out) {
        FILE *f = std::fopen(file, "re");
        if (!f) return;
        char line[600];
        bool first = true;
        while (std::fgets(line, sizeof line, f)) {
            if (first) { first = false; continue; }
            char local[40], remote[40];
            unsigned lp, rp, state, uid;
            unsigned long inode;
            if (std::sscanf(line, "%*u: %32[0-9A-F]:%X %32[0-9A-F]:%X %X %*X:%*X %*X:%*X %*X %u %*d %lu", local, &lp, remote, &rp, &state, &uid, &inode) != 7) continue;
            // waiting for others to call, or already closed: a closed one no longer says whose it was
            if (state == 10 || !inode) continue;
            out.insert({(uint16_t)lp, {inode, (uid_t)uid, remote, (uint16_t)rp}});
        }
        std::fclose(f);
    }
    void scanOwners() {
        inodes.clear();
        DIR *d = opendir("/proc");
        if (!d) return;
        while (dirent *e = readdir(d)) {
            if (!std::isdigit((unsigned char)e->d_name[0])) continue;
            std::string base = std::string("/proc/") + e->d_name + "/fd";
            DIR *fds = opendir(base.c_str());
            if (!fds) continue;
            pid_t pid = atoi(e->d_name);
            while (dirent *fd = readdir(fds)) {
                char buf[64];
                ssize_t n = readlinkat(dirfd(fds), fd->d_name, buf, sizeof buf - 1);
                if (n <= 8 || std::strncmp(buf, "socket:[", 8)) continue;
                buf[n] = 0;
                unsigned long inode = std::strtoul(buf + 8, nullptr, 10);
                auto it = inodes.find(inode);
                // a socket handed to a helper is the helper's until the older owner is seen
                if (it == inodes.end() || pid < it->second) inodes[inode] = pid;
            }
            closedir(fds);
        }
        closedir(d);
        inodeScan = nowSec();
    }
    void match() {
        std::multimap<uint16_t, Sock> tcp, udp;
        bool needTcp = false, needUdp = false;
        for (auto &key : fresh) {
            auto it = flows.find(key);
            if (it == flows.end()) continue;
            (it->second->proto == 6 ? needTcp : needUdp) = true;
        }
        if (needTcp) { sockets("/proc/net/tcp", tcp); sockets("/proc/net/tcp6", tcp); }
        if (needUdp) { sockets("/proc/net/udp", udp); sockets("/proc/net/udp6", udp); }
        bool scanned = false;
        std::vector<std::string> again;
        for (auto &key : fresh) {
            auto it = flows.find(key);
            if (it == flows.end()) continue;
            Flow &f = *it->second;
            auto &table = f.proto == 6 ? tcp : udp;
            auto range = table.equal_range(f.lport);
            const Sock *best = nullptr;
            for (auto s = range.first; s != range.second; ++s) {
                if (s->second.rport == f.rport) { best = &s->second; break; }
                if (s->second.rport == 0) best = &s->second;
            }
            f.tries++;
            if (!best) {
                if (f.tries < 3) again.push_back(key);
                continue;
            }
            f.inode = best->inode;
            f.user = userName(best->uid);
            f.child = best->uid == childUid;
            auto owner = f.inode ? inodes.find(f.inode) : inodes.end();
            if (owner == inodes.end() && f.inode && !scanned) {
                scanOwners();
                scanned = true;
                owner = inodes.find(f.inode);
            }
            if (owner == inodes.end()) {
                if (f.tries < 3 && f.inode) again.push_back(key);
                continue;
            }
            f.pid = owner->second;
            Prog p;
            const Prog *who = known(f.pid);
            if (!who && readProg(f.pid, p)) {
                if (!kernelThread(p)) live[f.pid] = p;
                who = &p;
            }
            if (who) {
                f.app = appFor(*who, f.detail);
                if (who->own) f.flags.insert("own-program");
                if (f.child && proxySet(f.pid)) f.flags.insert("proxy");
            }
        }
        fresh = again;
    }
    static bool proxySet(pid_t pid) {
        std::string env = fileText("/proc/" + std::to_string(pid) + "/environ");
        for (size_t i = 0; i < env.size();) {
            size_t end = env.find('\0', i);
            if (end == std::string::npos) end = env.size();
            std::string v = env.substr(i, std::min<size_t>(end - i, 80));
            for (char &c : v) c = std::tolower((unsigned char)c);
            for (const char *k : {"http_proxy=", "https_proxy=", "all_proxy=", "socks_proxy="})
                if (v.rfind(k, 0) == 0 && v.size() > std::strlen(k)) return true;
            i = end + 1;
        }
        return false;
    }

    // ---------- judging a connection ----------
    static bool encryptedDnsName(const std::string &h) {
        for (const char *k : {"dns.google", "cloudflare-dns.com", "one.one.one.one", "dns.quad9.net", "doh.opendns.com", "dns.nextdns.io", "dns.adguard.com",
                              "doh.cleanbrowsing.org", "dns.controld.com", "freedns.controld.com", "doh.mullvad.net", "dns.mullvad.net", "doh.applied-privacy.net"}) {
            size_t n = std::strlen(k);
            if (h == k || (h.size() > n && h.compare(h.size() - n - 1, n + 1, std::string(".") + k) == 0)) return true;
        }
        return false;
    }
    bool ownService(const Flow &f) const { return f.user == "system" && f.app == "Tailscale"; }
    void judge(Flow &f) {
        if (f.host.empty()) {
            auto n = names.find(f.remote);
            if (n != names.end()) f.host = n->second.first;
        }
        if (ownService(f)) return;
        std::string who = f.app.empty() ? "An unknown program" : f.app, where = f.host.empty() ? ipText(f.remote) : f.host;
        std::string by = f.child ? " (your child)" : "";
        bool away = !isPrivate(f.remote);
        uint16_t port = f.rport;
        if (f.flags.count("wireguard") || f.flags.count("openvpn") || f.flags.count("ipsec-gre") || (away && (port == 1194 || port == 1723 || port == 1701 || port == 51820 || ((port == 500 || port == 4500) && f.proto == 17)))) {
            f.flags.insert("vpn");
            alert("high", "vpn", who + where, "VPN traffic: " + who + " to " + where + by);
        }
        if (port == 9001 || port == 9030 || port == 9050 || port == 9150 || (f.host.size() > 6 && f.host.compare(f.host.size() - 6, 6, ".onion") == 0)) {
            if (away || port == 9050 || port == 9150) {
                f.flags.insert("tor");
                alert("high", "tor", who, "Possible Tor use: " + who + " to " + where + ":" + std::to_string(port) + by);
            }
        }
        if (f.flags.count("proxy") || (away && (port == 1080 || port == 3128 || port == 8388))) {
            f.flags.insert("proxy");
            alert("high", "proxy", who, "A proxy is in use: " + who + " through " + ipText(f.remote) + ":" + std::to_string(port) + by);
        }
        if (f.flags.count("ssh") && f.child) alert("high", "ssh", who + where, who + " opened an SSH connection to " + where + ". It can be used as a tunnel.");
        if (port == 853 && away) {
            f.flags.insert("private-dns");
            alert("warn", "dns", who + where, who + " uses encrypted name lookups (" + where + ")" + by);
        } else if (away && encryptedDnsName(f.host)) {
            f.flags.insert("private-dns");
            alert("warn", "dns", who + where, who + " uses encrypted name lookups (" + where + ")" + by);
        } else if (port == 53 && f.child && !resolvers.count(ipText(f.remote))) {
            f.flags.insert("other-dns");
            alert("warn", "dns", who + where, who + " asked a different name server, " + ipText(f.remote) + by);
        }
        if (!f.child) return;
        if (f.flags.count("own-program")) alert("high", "own", who, "A program your child copied or built used the network: " + who + " to " + where);
        if (f.inbound && away) {
            f.flags.insert("incoming");
            alert("warn", "incoming", who, "Something outside connected to " + who + " on your child's account.");
        }
        if (away && f.host.empty() && !f.inbound && port != 53) {
            f.flags.insert("no-name");
            alert("warn", "noname", who + where, who + " connected straight to " + where + ":" + std::to_string(port) + " with no site name.");
        }
        if (away && port != 53 && !f.app.empty() && f.app != "Browser" && f.app != "Feather desktop" && f.app != "Feather service")
            alert("info", "app", f.app, f.app + (f.detail.empty() ? "" : " (" + f.detail + ")") + " used the internet: " + where);
    }

    void logFlow(Flow &f, bool last) {
        if (f.quiet) return;
        bool moved = f.up != f.wup || f.down != f.wdown;
        if (!moved && !(last && !f.cont)) return;
        if (!f.judged) { judge(f); f.judged = true; }
        // name lookups and the dashboard's own visits are not connections worth a line
        if ((f.rport == 53 && !f.flags.count("other-dns")) || (f.lport == 8787 && f.iface.rfind("tailscale", 0) == 0)) { f.wup = f.up; f.wdown = f.down; return; }
        if (FILE *o = dayFile(netOut, netDay, "net-", nowSec())) {
            std::string flags;
            for (auto &x : f.flags) flags += (flags.empty() ? "" : ",") + x;
            std::string app = f.app.empty() ? (f.proto == 6 || f.proto == 17 ? "Unknown (closed at once)" : f.proto == 1 ? "Ping" : "System") : f.app;
            std::fprintf(o, "c\t%.0f\t%.0f\t%s\t%s\t%s\t%s\t%s\t%u\t%s\t%llu\t%llu\t%s\t%s\t%lu-%lu\t%d\n", f.cont ? f.written : f.start, f.last,
                         clean(f.user.empty() ? "unknown" : f.user, 40).c_str(), clean(app, 60).c_str(), clean(f.detail, 120).c_str(),
                         f.host.c_str(), ipText(f.remote).c_str(), (unsigned)f.rport,
                         f.proto == 6 ? "tcp" : f.proto == 17 ? "udp" : f.proto == 1 ? "icmp" : std::to_string(f.proto).c_str(),
                         (unsigned long long)(f.up - f.wup), (unsigned long long)(f.down - f.wdown), clean(f.iface, 20).c_str(), flags.c_str(),
                         (unsigned long)startedAt, f.id, f.cont ? 1 : 0);
        }
        f.wup = f.up;
        f.wdown = f.down;
        f.written = f.last;
        f.cont = true;
    }
    void sweep(bool crowded) {
        double now = nowSec();
        for (auto it = flows.begin(); it != flows.end();) {
            Flow &f = *it->second;
            double idle = now - f.last;
            bool over = (f.closing && now > f.closing + 2) || idle > (f.proto == 6 ? 300 : 60) || (crowded && idle > 5);
            if (!f.judged && now - f.start > 3) { judge(f); f.judged = true; }
            if (f.proto == 1 && f.up > 1000000) alert("warn", "ping", ipText(f.remote), "A very large amount of ping traffic to " + ipText(f.remote) + ". It can hide a tunnel.");
            if (over) {
                logFlow(f, true);
                it = flows.erase(it);
            } else {
                if (now - f.written >= 60) logFlow(f, false);
                ++it;
            }
        }
        if (crowded && flows.size() >= 3000) {  // a flood of new connections: write them all out and start again
            for (auto &[k, f] : flows) logFlow(*f, true);
            flows.clear();
            alert("warn", "flood", "flood", "A very large number of connections were opened at once.");
        }
    }
    void lookups() {
        double now = nowSec();
        std::vector<std::pair<unsigned long, std::string>> todo;
        todo.swap(pending);
        std::unordered_map<unsigned long, Flow *> byId;
        for (auto &[k, f] : flows) byId[f->id] = f.get();
        for (auto &[id, name] : todo) {
            auto it = byId.find(id);
            if (it == byId.end()) continue;
            Flow &f = *it->second;
            if (f.app.empty() && f.tries < 3) { pending.push_back({id, name}); continue; }
            std::string app = f.app.empty() ? "Unknown (closed at once)" : f.app, user = f.user.empty() ? "unknown" : f.user;
            std::string key = app + "|" + name + "|" + user;
            auto said = lookedUp.find(key);
            if (said != lookedUp.end() && now - said->second < 600) continue;
            if (lookedUp.size() > 5000) lookedUp.clear();
            lookedUp[key] = now;
            size_t last = name.rfind('.'), before = last == std::string::npos || !last ? std::string::npos : name.rfind('.', last - 1);
            if (user == "child" && before != std::string::npos) {
                std::string domain = name.substr(before + 1);
                if (under.size() > 2000) under.clear();
                auto &set = under[domain];
                if (set.size() < 400) set.insert(std::hash<std::string>{}(name));
                if (set.size() == 300)
                    alert("high", "dns-tunnel", domain, "Hundreds of different names were looked up under " + domain + ". This can be a tunnel hidden in name lookups.");
            }
            if (FILE *o = dayFile(netOut, netDay, "net-", now))
                std::fprintf(o, "q\t%.0f\t%.0f\t%s\t%s\t%s\t%s\t\t53\tdns\t0\t0\t%s\t\t\t0\n", now, now, clean(user, 40).c_str(), clean(app, 60).c_str(),
                             clean(f.detail, 120).c_str(), name.c_str(), clean(f.iface, 20).c_str());
        }
    }

    // ---------- connections of the computer itself ----------
    static std::string tunnelKind(const std::string &n) {
        std::string base = "/sys/class/net/" + n;
        struct stat st;
        int type = atoi(fileText(base + "/type").c_str());
        if (fileText(base + "/uevent").find("DEVTYPE=wireguard") != std::string::npos) return "WireGuard VPN";
        if (stat((base + "/tun_flags").c_str(), &st) == 0) return "VPN tunnel";
        if (type == 512) return "VPN or dial-up link";
        if (type == 65534 || type == 768 || type == 769 || type == 778 || type == 823) return "tunnel";
        return "";
    }
    void interfaces(bool first) {
        std::set<std::string> now;
        DIR *d = opendir("/sys/class/net");
        if (!d) return;
        while (dirent *e = readdir(d))
            if (e->d_name[0] != '.') now.insert(e->d_name);
        closedir(d);
        for (auto &n : now) {
            std::string kind = tunnelKind(n);
            unsigned flags = strtoul(fileText("/sys/class/net/" + n + "/flags").c_str(), nullptr, 16);
            bool up = flags & 1;
            if (!kind.empty() && n != "tailscale0") {
                tunnels.insert(n);
                if (up) alert("high", "tunnel", n, "A " + kind + " is switched on: " + n);
            } else if (!first && !knownIfaces.count(n) && n != "lo")
                alert("warn", "newlink", n, "A new network connection appeared: " + n + " (a phone, adapter or virtual network).");
        }
        for (auto it = tunnels.begin(); it != tunnels.end();) it = now.count(*it) ? std::next(it) : tunnels.erase(it);
        knownIfaces.insert(now.begin(), now.end());
    }
    void readResolvers() {
        resolvers.clear();
        for (const char *p : {"/etc/resolv.conf"})
            for (auto &l : lines(fileText(p))) {
                std::istringstream in(l);
                std::string k, v;
                in >> k >> v;
                if (k == "nameserver") resolvers.insert(v);
            }
    }

    // ---------- status for the dashboard, kept in memory only ----------
    void writeLive() {
        json list = json::array();
        std::vector<Flow *> open;
        double now = nowSec();
        for (auto &[k, f] : flows)
            if (!f->quiet && f->rport != 53 && now - f->last < 30) open.push_back(f.get());
        std::sort(open.begin(), open.end(), [](Flow *a, Flow *b) { return a->up + a->down > b->up + b->down; });
        for (size_t i = 0; i < open.size() && i < 25; ++i) {
            Flow &f = *open[i];
            std::string host = f.host;
            if (host.empty()) {
                auto n = names.find(f.remote);
                host = n != names.end() ? n->second.first : ipText(f.remote);
            }
            list.push_back({{"app", f.app.empty() ? "Unknown" : f.app}, {"user", f.user}, {"host", host}, {"port", f.rport},
                            {"up", f.up}, {"down", f.down}, {"since", (long)f.start}});
        }
        uint64_t upPending = 0, downPending = 0;
        for (auto &[k, f] : flows)
            if (!f->quiet && f->rport != 53) { upPending += f->up - f->wup; downPending += f->down - f->wdown; }
        writeFile(run + "/monitor-live.json", json{{"at", (long)now}, {"capture", sniff >= 0}, {"accounting", accounting}, {"dropped", dropped},
                  {"missed", missed}, {"since", (long)startedAt}, {"open", flows.size()}, {"up", upPending}, {"down", downPending}, {"list", list},
                  {"tunnels", tunnels}}.dump(-1, ' ', false, json::error_handler_t::replace));
    }
    void countDrops() {
        tpacket_stats st{};
        socklen_t n = sizeof st;
        if (sniff >= 0 && getsockopt(sniff, SOL_PACKET, PACKET_STATISTICS, &st, &n) == 0 && st.tp_drops) {
            dropped += st.tp_drops;
            if (dropped > 500) alert("warn", "drops", "drops", "Traffic was too fast to record in full: some packets are missing from the totals.");
        }
    }

    int serve() {
        mkdir(dir.c_str(), 0700);
        chmod(dir.c_str(), 0700);
        prctl(PR_SET_PDEATHSIG, SIGTERM);
        auto stop = [](int) { quit = 1; };
        signal(SIGTERM, stop);
        signal(SIGINT, stop);
        signal(SIGPIPE, SIG_IGN);
        double up = atof(fileText("/proc/uptime").c_str());
        boot = nowSec() - up;
        readCatalog();
        readResolvers();
        loadAlerts();
        openEvents();
        accounting = startAccounting();
        seed();
        recover();
        if (!openCapture()) alert("high", "capture", "capture", "Network recording could not start on this computer.");
        if (events < 0 && !accounting) alert("high", "procs", "procs", "Program history could not start on this computer.");
        for (auto &[pid, p] : live) watchName(p);
        interfaces(true);
        passwd *kid = getpwuid(childUid);
        files.home = kid ? kid->pw_dir : "";
        files.dir = dir;
        files.who = [this](pid_t pid, std::string &user, std::string &app) { return actor(pid, user, app); };
        files.wrote = [this](pid_t pid, const std::string &path) { downloaded(pid, path); };
        files.drive = [this](const std::string &, const std::string &name) { alert("info", "usb", name, "A USB drive was plugged in: " + name); };
        if (files.home.empty() || !files.start()) alert("warn", "files", "files", "File history could not start on this computer.");
        else files.mounts(true);
        double slow = 0, minute = 0, hour = 0, liveAt = 0;
        while (!quit) {
            pollfd p[3] = {{sniff, POLLIN, 0}, {events, POLLIN, 0}, {files.fd, POLLIN, 0}};
            poll(p, 3, 500);
            // packets first: a connection must be matched to its program while it is still open
            if (p[0].revents) readPackets();
            if (p[1].revents) { readEvents(); readPackets(); }
            if (p[2].revents) files.read();
            double now = nowSec();
            if (!fresh.empty()) match();
            if (now - slow < 1) continue;
            slow = now;
            readAccounting();
            forgetEnded(false);
            sweep(false);
            lookups();
            if (now - liveAt >= 3) {
                liveAt = now;
                interfaces(false);
                files.mounts(false);
                files.tick();
                countDrops();
                writeLive();
            }
            if (netOut) std::fflush(netOut);
            if (alertsDirty) {
                writeFile(dir + "/alerts.json", alerts.dump(-1, ' ', false, json::error_handler_t::replace));
                alertsDirty = false;
            }
            if (now - minute >= 60) {
                minute = now;
                if ((long)now / 60 != shortMinute) flushShorts();
                if (procOut) std::fflush(procOut);
                saveRunning();
                readResolvers();
                checkFull();
                // names that were not looked up again in a day are dropped
                for (auto it = names.begin(); it != names.end();) it = now - it->second.second > 86400 ? names.erase(it) : std::next(it);
                if (dayString() != lastDay) { lastDay = dayString(); alerted.clear(); loadAlerts(); }
            } else if (procOut && (long)now % 5 == 0)
                std::fflush(procOut);
            if (now - hour >= 3600) {
                hour = now;
                readCatalog();
                prune();
            }
        }
        // switching off: write what is known before going
        readAccounting();
        forgetEnded(true);
        for (auto &[k, f] : flows) logFlow(*f, true);
        flushShorts();
        saveRunning();
        if (alertsDirty) writeFile(dir + "/alerts.json", alerts.dump(-1, ' ', false, json::error_handler_t::replace));
        files.stop();
        if (netOut) std::fclose(netOut);
        if (procOut) std::fclose(procOut);
        if (accounting) acct(nullptr);
        return 0;
    }
    std::string lastDay = dayString();
};

}  // namespace mon
