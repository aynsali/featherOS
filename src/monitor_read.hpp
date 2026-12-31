// What the parent dashboard reads: the monitor's logs, and a live look at the computer.
// Nothing here runs unless the dashboard asks, so it costs nothing while nobody is looking.
#pragma once
#include "monitor_common.hpp"
#include <map>
#include <set>
#include <sys/statvfs.h>

namespace mon {

inline std::vector<std::string> fields(const std::string &line) {
    std::vector<std::string> out;
    size_t a = 0;
    for (size_t b; (b = line.find('\t', a)) != std::string::npos; a = b + 1) out.push_back(line.substr(a, b - a));
    out.push_back(line.substr(a));
    return out;
}
inline bool validDay(const std::string &d) {
    if (d.size() != 10) return false;
    for (size_t i = 0; i < d.size(); ++i)
        if (i == 4 || i == 7 ? d[i] != '-' : !std::isdigit((unsigned char)d[i])) return false;
    return true;
}
inline std::vector<std::string> days(const std::string &dir) {
    std::set<std::string> found;
    DIR *d = opendir(dir.c_str());
    if (!d) return {};
    while (dirent *e = readdir(d)) {
        std::string n = e->d_name;
        size_t dash = n.find('-');
        if (dash != std::string::npos && n.size() > dash + 11 && n.compare(n.size() - 4, 4, ".tsv") == 0 && validDay(n.substr(dash + 1, 10)))
            found.insert(n.substr(dash + 1, 10));
    }
    closedir(d);
    std::vector<std::string> out(found.rbegin(), found.rend());
    return out;
}
inline bool has(const std::string &hay, const std::string &needle) {
    if (needle.empty()) return true;
    return std::search(hay.begin(), hay.end(), needle.begin(), needle.end(),
                       [](unsigned char a, unsigned char b) { return std::tolower(a) == std::tolower(b); }) != hay.end();
}
inline bool userWanted(const std::string &user, const std::string &want) { return want != "child" || user == "child" || user == "unknown"; }

struct Query {
    std::string day, user = "child", text;
    int from = 0, to = 24;  // hours of the day
    long offset = 0;
};
inline int hourOf(long at) {
    time_t t = at;
    std::tm tm{};
    localtime_r(&t, &tm);
    return tm.tm_hour;
}

// One connection may have been written down once a minute while it was open; this puts the pieces together.
struct Line {
    long start = 0, end = 0;
    std::string kind, user, app, detail, host, ip, proto, iface, flags;
    int port = 0;
    unsigned long long up = 0, down = 0;
};
template <class F> inline void readNet(const std::string &dir, const std::string &day, F each) {
    std::ifstream in(dir + "/net-" + day + ".tsv");
    for (std::string l; std::getline(in, l);) {
        auto f = fields(l);
        if (f.size() < 16) continue;
        Line x;
        x.kind = f[0];
        x.start = atol(f[1].c_str());
        x.end = atol(f[2].c_str());
        x.user = f[3];
        x.app = f[4];
        x.detail = f[5];
        x.host = f[6];
        x.ip = f[7];
        x.port = atoi(f[8].c_str());
        x.proto = f[9];
        x.up = strtoull(f[10].c_str(), nullptr, 10);
        x.down = strtoull(f[11].c_str(), nullptr, 10);
        x.iface = f[12];
        x.flags = f[13];
        each(x, f[14], f[15] == "1");
    }
}
inline bool physical(const std::string &iface) {
    struct stat st;
    return iface == "lo" ? false : stat(("/sys/class/net/" + iface + "/tun_flags").c_str(), &st) != 0 && iface.rfind("tun", 0) != 0 && iface.rfind("wg", 0) != 0;
}

// The day at a glance: totals, by program, by site.
inline json netSummary(const std::string &dir, const Query &q) {
    struct Sum { unsigned long long up = 0, down = 0; long conns = 0, last = 0; std::set<std::string> flags, apps; std::string user; };
    std::map<std::string, Sum> apps, sites;
    std::map<std::string, bool> real;
    unsigned long long up = 0, down = 0, inside = 0;
    std::vector<unsigned long long> hours(24, 0);
    long conns = 0, lookups = 0;
    readNet(dir, q.day, [&](const Line &x, const std::string &, bool cont) {
        if (!userWanted(x.user, q.user)) return;
        std::string where = x.host.empty() ? x.ip : x.host;
        if (x.kind == "q") { ++lookups; return; }
        auto it = real.find(x.iface);
        if (it == real.end()) it = real.emplace(x.iface, physical(x.iface)).first;
        if (it->second) {  // inside a tunnel the same bytes are counted again on the real connection, so only that counts
            up += x.up;
            down += x.down;
            hours[hourOf(x.end)] += x.up + x.down;
        } else
            inside += x.up + x.down;
        if (!cont) ++conns;
        for (auto *s : {&apps[x.app + "\t" + x.user], &sites[where]}) {
            s->up += x.up;
            s->down += x.down;
            if (!cont) s->conns++;
            s->last = std::max(s->last, x.end);
            s->user = x.user;
            std::stringstream fl(x.flags);
            for (std::string f; std::getline(fl, f, ',');) s->flags.insert(f);
        }
        sites[where].apps.insert(x.app);
    });
    auto top = [&](std::map<std::string, Sum> &m, bool isApp) {
        std::vector<std::pair<std::string, Sum *>> v;
        for (auto &[k, s] : m)
            if (has(k, q.text)) v.push_back({k, &s});
        std::sort(v.begin(), v.end(), [](auto &a, auto &b) { return a.second->up + a.second->down > b.second->up + b.second->down; });
        json out = json::array();
        for (size_t i = 0; i < v.size() && i < (isApp ? 60 : 150); ++i) {
            Sum &s = *v[i].second;
            json row = {{"up", s.up}, {"down", s.down}, {"conns", s.conns}, {"last", s.last}, {"flags", s.flags}};
            if (isApp) { row["app"] = v[i].first.substr(0, v[i].first.find('\t')); row["user"] = s.user; }
            else { row["host"] = v[i].first; row["apps"] = s.apps; }
            out.push_back(row);
        }
        return out;
    };
    return {{"up", up}, {"down", down}, {"tunnel", inside}, {"conns", conns}, {"lookups", lookups}, {"hours", hours},
            {"apps", top(apps, true)}, {"sites", top(sites, false)}, {"site_count", sites.size()}};
}

// Every connection and name lookup, newest first, a page at a time.
inline json netLog(const std::string &dir, const Query &q, size_t size = 100) {
    std::vector<Line> rows;
    std::map<std::string, size_t> byId;
    readNet(dir, q.day, [&](const Line &x, const std::string &id, bool) {
        if (!userWanted(x.user, q.user)) return;
        if (x.kind == "c" && !id.empty()) {
            auto it = byId.find(id);
            if (it != byId.end()) {
                Line &r = rows[it->second];
                r.up += x.up;
                r.down += x.down;
                r.end = std::max(r.end, x.end);
                if (r.host.empty()) r.host = x.host;
                return;
            }
            byId[id] = rows.size();
        }
        rows.push_back(x);
    });
    std::vector<const Line *> keep;
    for (auto &r : rows) {
        int h = hourOf(r.start);
        if (h < q.from || h >= q.to) continue;
        if (!q.text.empty() && !has(r.app + " " + r.host + " " + r.ip + " " + r.detail + " " + r.flags + " " + std::to_string(r.port), q.text)) continue;
        keep.push_back(&r);
    }
    std::stable_sort(keep.begin(), keep.end(), [](const Line *a, const Line *b) { return a->start > b->start; });
    json out = json::array();
    for (size_t i = q.offset; i < keep.size() && out.size() < size; ++i) {
        const Line &r = *keep[i];
        out.push_back({{"kind", r.kind}, {"start", r.start}, {"end", r.end}, {"user", r.user}, {"app", r.app}, {"detail", r.detail}, {"host", r.host},
                       {"ip", r.ip}, {"port", r.port}, {"proto", r.proto}, {"up", r.up}, {"down", r.down}, {"iface", r.iface}, {"flags", r.flags}});
    }
    return {{"rows", out}, {"total", keep.size()}};
}

// Programs that have ended.
inline json procLog(const std::string &dir, const Query &q, size_t size = 100) {
    struct Row { long start, end; double dur, cpu; std::string user, name, detail; int pid, count; };
    std::vector<Row> rows;
    std::map<std::string, std::pair<double, long>> totals;
    std::ifstream in(dir + "/procs-" + q.day + ".tsv");
    for (std::string l; std::getline(in, l);) {
        auto f = fields(l);
        if (f.size() < 9) continue;
        Row r{atol(f[0].c_str()), atol(f[1].c_str()), atof(f[2].c_str()), atof(f[7].c_str()), f[3], f[4], f[5], atoi(f[6].c_str()), atoi(f[8].c_str())};
        if (!userWanted(r.user, q.user)) continue;
        int h = hourOf(r.start);
        // something that ran for hours belongs to every hour it covered
        if (h >= q.to || (r.end - r.start < 3600 && hourOf(r.end) < q.from)) continue;
        if (!q.text.empty() && !has(r.name + " " + r.detail, q.text)) continue;
        auto &t = totals[r.name];
        t.first += r.dur;
        t.second += r.count;
        rows.push_back(std::move(r));
    }
    std::stable_sort(rows.begin(), rows.end(), [](const Row &a, const Row &b) { return a.end > b.end; });
    json out = json::array(), top = json::array();
    for (size_t i = q.offset; i < rows.size() && out.size() < size; ++i) {
        const Row &r = rows[i];
        out.push_back({{"start", r.start}, {"end", r.end}, {"dur", r.dur}, {"cpu", r.cpu}, {"user", r.user}, {"name", r.name}, {"detail", r.detail}, {"pid", r.pid}, {"count", r.count}});
    }
    std::vector<std::pair<std::string, std::pair<double, long>>> v(totals.begin(), totals.end());
    std::sort(v.begin(), v.end(), [](auto &a, auto &b) { return a.second.first > b.second.first; });
    for (size_t i = 0; i < v.size() && i < 12; ++i) top.push_back({{"name", v[i].first}, {"dur", v[i].second.first}, {"count", v[i].second.second}});
    return {{"rows", out}, {"total", rows.size()}, {"top", top}};
}

// What happened to the child's files, newest first.
inline json fileLog(const std::string &dir, const Query &q, size_t size = 100) {
    std::vector<json> rows;
    std::ifstream in(dir + "/files-" + q.day + ".tsv");
    for (std::string l; std::getline(in, l);) {
        auto f = fields(l);
        if (f.size() < 8) continue;
        long at = atol(f[0].c_str());
        int h = hourOf(at);
        if (h < q.from || h >= q.to) continue;
        if (!q.text.empty() && !has(f[2] + " " + f[3] + " " + f[4] + " " + f[5], q.text)) continue;
        rows.push_back({{"at", at}, {"user", f[1]}, {"app", f[2]}, {"action", f[3]}, {"path", f[4]}, {"other", f[5]}, {"size", atoll(f[6].c_str())}, {"usb", f[7] == "1"}});
    }
    json out = json::array();
    for (size_t i = q.offset; i < rows.size() && out.size() < size; ++i) out.push_back(rows[rows.size() - 1 - i]);
    return {{"rows", out}, {"total", rows.size()}};
}

// ---------- looking at the child's files ----------
// The folders the parent may look into: the child's home and drives that are plugged in. Every step is opened
// without following links, so a link the child made cannot lead the service anywhere else.
inline std::map<std::string, std::string> fileRoots(const std::string &home) {
    std::map<std::string, std::string> roots = {{"Home", home}};
    for (auto &[at, usb] : extraMounts()) roots[(usb ? "USB " : "Drive ") + at.substr(at.rfind('/') + 1)] = at;
    return roots;
}
// rel is "Root/folder/file"; returns an open descriptor or -1
inline int openShared(const std::string &home, const std::string &rel, int flags) {
    auto roots = fileRoots(home);
    size_t cut = rel.find('/');
    auto root = roots.find(rel.substr(0, cut));
    if (root == roots.end()) return -1;
    int fd = ::open(root->second.c_str(), O_RDONLY | O_DIRECTORY | O_CLOEXEC | O_NOFOLLOW);
    std::string rest = cut == std::string::npos ? "" : rel.substr(cut + 1);
    std::stringstream parts(rest);
    for (std::string part; fd >= 0 && std::getline(parts, part, '/');) {
        if (part.empty()) continue;
        bool last = parts.peek() == EOF;
        bool bin = rest.rfind(".local/share/Trash/files", 0) == 0;
        if (part == "." || part == ".." || (part[0] == '.' && !bin)) { close(fd); return -1; }
        int next = openat(fd, part.c_str(), (last ? flags : O_RDONLY | O_DIRECTORY) | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK);
        close(fd);
        fd = next;
    }
    return fd;
}
inline json fileList(const std::string &home, std::string rel) {
    if (rel.empty()) rel = "Home";
    if (rel == "Bin") rel = "Home/.local/share/Trash/files";
    json roots = json::array();
    for (auto &[name, at] : fileRoots(home)) roots.push_back(name);
    int fd = openShared(home, rel, O_RDONLY | O_DIRECTORY);
    if (fd < 0) return {{"roots", roots}, {"path", rel}, {"missing", true}, {"rows", json::array()}};
    json rows = json::array();
    DIR *d = fdopendir(fd);
    int total = 0;
    while (dirent *e = d ? readdir(d) : nullptr) {
        std::string n = e->d_name;
        if (n[0] == '.') continue;
        struct stat st;
        if (fstatat(fd, e->d_name, &st, AT_SYMLINK_NOFOLLOW) != 0 || !(S_ISDIR(st.st_mode) || S_ISREG(st.st_mode))) continue;
        ++total;
        if (rows.size() < 1000) rows.push_back({{"name", n}, {"dir", S_ISDIR(st.st_mode)}, {"size", (long long)st.st_size}, {"at", (long)st.st_mtime}});
    }
    if (d) closedir(d);
    return {{"roots", roots}, {"path", rel}, {"rows", rows}, {"total", total}};
}
inline std::string base64(const std::string &in) {
    static const char *A = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    out.reserve((in.size() + 2) / 3 * 4);
    for (size_t i = 0; i < in.size(); i += 3) {
        unsigned v = (unsigned char)in[i] << 16 | (i + 1 < in.size() ? (unsigned char)in[i + 1] << 8 : 0) | (i + 2 < in.size() ? (unsigned char)in[i + 2] : 0);
        out += A[v >> 18];
        out += A[(v >> 12) & 63];
        out += i + 1 < in.size() ? A[(v >> 6) & 63] : '=';
        out += i + 2 < in.size() ? A[v & 63] : '=';
    }
    return out;
}
constexpr long FILE_SHOWN = 8L << 20;
inline json fileGet(const std::string &home, const std::string &rel) {
    int fd = openShared(home, rel, O_RDONLY);
    if (fd < 0) return nullptr;
    struct stat st;
    std::string data;
    if (fstat(fd, &st) == 0 && S_ISREG(st.st_mode) && st.st_size <= FILE_SHOWN) {
        char buf[65536];
        for (ssize_t n; (n = read(fd, buf, sizeof buf)) > 0 && (long)data.size() <= FILE_SHOWN;) data.append(buf, n);
        close(fd);
        return {{"size", (long long)st.st_size}, {"data", base64(data)}};
    }
    close(fd);
    return nullptr;
}

inline json alertList(const std::string &dir, long seen) {
    json a = json::parse(fileText(dir + "/alerts.json"), nullptr, false);
    if (!a.is_array()) a = json::array();
    int unseen = 0;
    for (auto &x : a) {
        bool fresh = x.value("at", 0L) > seen && x.value("level", "") != "info";
        x["new"] = fresh;
        unseen += fresh;
    }
    return {{"list", a}, {"unseen", unseen}};
}

inline long userDiskBytes(const std::string &dir) {
    long total = 0;
    DIR *d = opendir(dir.c_str());
    if (!d) return 0;
    while (dirent *e = readdir(d)) {
        struct stat st;
        if (e->d_name[0] != '.' && stat((dir + "/" + e->d_name).c_str(), &st) == 0) total += st.st_size;
    }
    closedir(d);
    return total;
}

// ---------- the computer right now ----------
struct Sampler {
    std::map<pid_t, std::pair<unsigned long long, unsigned long long>> ticks;  // pid -> start, cpu ticks at the last look
    std::vector<unsigned long long> busy, all;
    unsigned long long rx = 0, tx = 0, diskRead = 0, diskWrite = 0;
    double at = 0;
    std::map<uid_t, std::string> users;

    std::string userName(uid_t uid, uid_t child) {
        if (uid == child) return "child";
        if (uid < 1000 || uid == 65534) return "system";
        auto it = users.find(uid);
        if (it != users.end()) return it->second;
        passwd *p = getpwuid(uid);
        return users[uid] = p ? p->pw_name : std::to_string(uid);
    }
    json sample(uid_t child, const std::map<std::string, std::string> &appNames, double now) {
        double since = now - at;
        bool warm = at > 0 && since < 30 && since > 0.2;  // the first look after a break has nothing to compare with
        long hz = sysconf(_SC_CLK_TCK), page = sysconf(_SC_PAGESIZE);
        std::vector<unsigned long long> nowBusy, nowAll;
        for (auto &l : lines(fileText("/proc/stat"))) {
            if (l.rfind("cpu", 0) != 0) break;
            std::istringstream in(l);
            std::string k;
            unsigned long long v, sum = 0, idle = 0;
            in >> k;
            for (int i = 0; i < 8 && in >> v; ++i) { sum += v; if (i == 3 || i == 4) idle += v; }
            nowAll.push_back(sum);
            nowBusy.push_back(sum - idle);
        }
        json cores = json::array();
        double cpu = 0;
        for (size_t i = 0; i < nowAll.size(); ++i) {
            double p = 0;
            if (warm && i < all.size() && nowAll[i] > all[i]) p = 100.0 * (nowBusy[i] - busy[i]) / (nowAll[i] - all[i]);
            if (i == 0) cpu = p;
            else cores.push_back(std::round(p));
        }
        double total = nowAll.empty() || all.empty() ? 0 : (double)(nowAll[0] - all[0]) / std::max<size_t>(1, nowAll.size() - 1);
        busy = nowBusy;
        all = nowAll;

        std::map<std::string, unsigned long long> mem;
        for (auto &l : lines(fileText("/proc/meminfo"))) {
            std::istringstream in(l);
            std::string k;
            unsigned long long v = 0;
            in >> k >> v;
            mem[k] = v * 1024;
        }
        double up = atof(fileText("/proc/uptime").c_str());
        std::istringstream load(fileText("/proc/loadavg"));
        double l1 = 0, l5 = 0, l15 = 0;
        load >> l1 >> l5 >> l15;

        unsigned long long nrx = 0, ntx = 0;
        for (auto &l : lines(fileText("/proc/net/dev"))) {
            size_t c = l.find(':');
            if (c == std::string::npos) continue;
            std::string n = trim(l.substr(0, c));
            struct stat st;
            // real hardware only, so a tunnel's bytes are not counted twice
            if (stat(("/sys/class/net/" + n + "/device").c_str(), &st) != 0) continue;
            std::istringstream in(l.substr(c + 1));
            unsigned long long v[10] = {};
            for (auto &x : v) in >> x;
            nrx += v[0];
            ntx += v[8];
        }
        unsigned long long dr = 0, dw = 0;
        for (auto &l : lines(fileText("/proc/diskstats"))) {
            std::istringstream in(l);
            int major, minor;
            std::string n;
            unsigned long long v[7] = {};
            in >> major >> minor >> n;
            for (auto &x : v) in >> x;
            struct stat st;
            if (stat(("/sys/block/" + n + "/device").c_str(), &st) != 0) continue;
            dr += v[2] * 512;
            dw += v[6] * 512;
        }
        double temp = 0;
        for (int i = 0; i < 12; ++i) {
            std::string t = fileText("/sys/class/thermal/thermal_zone" + std::to_string(i) + "/temp");
            if (!t.empty()) temp = std::max(temp, atof(t.c_str()) / 1000);
        }

        json procs = json::array();
        std::map<pid_t, std::pair<unsigned long long, unsigned long long>> next;
        DIR *d = opendir("/proc");
        while (dirent *e = d ? readdir(d) : nullptr) {
            if (!std::isdigit((unsigned char)e->d_name[0])) continue;
            pid_t pid = atoi(e->d_name);
            std::string base = "/proc/" + std::string(e->d_name);
            ProcStat s;
            struct stat st;
            if (stat(base.c_str(), &st) != 0 || !procStat(base, s) || s.ppid == 2 || pid == 2) continue;
            unsigned long long spent = s.utime + s.stime;
            next[pid] = {s.start, spent};
            auto was = ticks.find(pid);
            double share = 0;  // of the whole computer, like the total
            if (warm && total > 0) {
                unsigned long long before = was != ticks.end() && was->second.first == s.start ? was->second.second : 0;
                share = 100.0 * (spent - before) / (total * std::max<size_t>(1, nowAll.size() - 1));
            }
            char buf[4096];
            ssize_t n = readlink((base + "/exe").c_str(), buf, sizeof buf - 1);
            std::string exe = n > 0 ? std::string(buf, n) : s.comm;
            std::string file = exe.substr(exe.rfind('/') + 1);
            file = file.substr(0, file.find(" (deleted)"));
            auto argv = cmdline(base);
            auto named = appNames.find(file);
            std::string name = named != appNames.end() ? named->second : file, detail;
            if (s.comm.rfind("WebKit", 0) == 0) name = "Web engine";
            if (interpreterName(file))
                for (size_t i = 1; i < argv.size(); ++i)
                    if (!argv[i].empty() && argv[i][0] != '-') { detail = argv[i].substr(argv[i].rfind('/') + 1); break; }
            procs.push_back({{"pid", pid}, {"name", clean(name, 60)}, {"detail", clean(detail, 80)}, {"user", userName(st.st_uid, child)},
                             {"cpu", std::round(share * 10) / 10}, {"mem", (unsigned long long)std::max(0L, s.rss) * page},
                             {"ran", (long)std::max(0.0, up - (double)s.start / hz)}, {"state", std::string(1, s.state)}});
        }
        if (d) closedir(d);
        ticks = next;

        struct statvfs v{};
        unsigned long long disk = 0, diskFree = 0;
        if (statvfs("/", &v) == 0) { disk = (unsigned long long)v.f_blocks * v.f_frsize; diskFree = (unsigned long long)v.f_bavail * v.f_frsize; }
        json homes = json::object();
        if (statvfs("/home", &v) == 0) homes = {{"total", (unsigned long long)v.f_blocks * v.f_frsize}, {"free", (unsigned long long)v.f_bavail * v.f_frsize}};

        json out = {{"warm", warm}, {"cpu", std::round(cpu * 10) / 10}, {"cores", cores}, {"load", {l1, l5, l15}}, {"up", (long)up}, {"temp", std::round(temp)},
                    {"mem_total", mem["MemTotal:"]}, {"mem_used", mem["MemTotal:"] - mem["MemAvailable:"]}, {"swap_total", mem["SwapTotal:"]},
                    {"swap_used", mem["SwapTotal:"] - mem["SwapFree:"]}, {"disk_total", disk}, {"disk_free", diskFree}, {"home", homes},
                    {"rx_rate", warm && nrx >= rx ? (nrx - rx) / since : 0}, {"tx_rate", warm && ntx >= tx ? (ntx - tx) / since : 0},
                    {"read_rate", warm && dr >= diskRead ? (dr - diskRead) / since : 0}, {"write_rate", warm && dw >= diskWrite ? (dw - diskWrite) / since : 0},
                    {"procs", procs}};
        rx = nrx;
        tx = ntx;
        diskRead = dr;
        diskWrite = dw;
        at = now;
        return out;
    }
};

}  // namespace mon
