// Shared by the monitor (which writes) and featherd (which reads for the parent dashboard).
#pragma once
#include "common.hpp"
#include "game.hpp"
#include <cctype>
#include <cmath>
#include <dirent.h>
#include <pwd.h>

namespace mon {

// How long history is kept, and how large it may grow.
constexpr int KEEP_DAYS = 30;
constexpr long NET_DAY_BYTES = 8L << 20, PROC_DAY_BYTES = 6L << 20, TOTAL_BYTES = 150L << 20;

inline std::string clean(const std::string &s, size_t max) {
    std::string out;
    for (unsigned char c : s) {
        if (out.size() >= max) break;
        out += c < 32 || c == 127 ? ' ' : (char)c;
    }
    return out;
}
inline std::string dayOf(long at) {
    time_t t = at;
    std::tm tm{};
    localtime_r(&t, &tm);
    char b[16];
    std::strftime(b, sizeof b, "%Y-%m-%d", &tm);
    return b;
}
inline std::string clockOf(long at) {
    time_t t = at;
    std::tm tm{};
    localtime_r(&t, &tm);
    char b[24];
    std::strftime(b, sizeof b, "%H:%M on %d %b", &tm);
    return b;
}
// Is this mount a stick or card someone plugged in, not a part of the computer's own disk?
inline bool removableMount(const std::string &source, const std::string &at) {
    if (testMode() && source == "tmpfs" && at.find("usb") != std::string::npos) return true;  // the test's stand-in
    if (source.rfind("/dev/", 0) != 0) return false;
    char real[4096];
    if (!realpath(source.c_str(), real)) return false;
    std::string name = real;
    name = name.substr(name.rfind('/') + 1);
    if (!realpath(("/sys/class/block/" + name).c_str(), real)) return false;
    std::string sys = real;
    if (sys.find("/usb") != std::string::npos) return true;
    std::string disk = trim(fileText(sys + "/removable"));
    if (disk.empty()) disk = trim(fileText(sys + "/../removable"));
    return disk == "1";
}
// Mounted drives outside the system: mount point -> is it removable
inline std::vector<std::pair<std::string, bool>> extraMounts() {
    std::vector<std::pair<std::string, bool>> out;
    for (auto &l : lines(fileText("/proc/self/mountinfo"))) {
        std::istringstream in(l);
        std::string id, parent, dev, sub, at, word, source;
        in >> id >> parent >> dev >> sub >> at;
        while (in >> word && word != "-") {}
        in >> word >> source;
        for (size_t p; (p = at.find("\\040")) != std::string::npos;) at.replace(p, 4, " ");
        if (at.rfind("/media/", 0) == 0 || at.rfind("/mnt/", 0) == 0 || at.rfind("/run/media/", 0) == 0) out.push_back({at, removableMount(source, at)});
    }
    return out;
}
inline std::string bootId() { return trim(fileText("/proc/sys/kernel/random/boot_id")); }
inline void writeFile(const std::string &path, const std::string &text) {
    std::string tmp = path + ".new";
    int fd = ::open(tmp.c_str(), O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0600);
    if (fd < 0) return;
    bool ok = ::write(fd, text.data(), text.size()) == (ssize_t)text.size();
    ::close(fd);
    if (ok) rename(tmp.c_str(), path.c_str());
    else unlink(tmp.c_str());
}
struct ProcStat {
    std::string comm;
    char state = '?';
    pid_t ppid = 0;
    unsigned long long utime = 0, stime = 0, start = 0;
    long rss = 0;
};
inline bool procStat(const std::string &base, ProcStat &s) {
    std::string text = fileText(base + "/stat");
    size_t a = text.find('('), b = text.rfind(')');
    if (a == std::string::npos || b == std::string::npos || b + 2 > text.size()) return false;
    s.comm = text.substr(a + 1, b - a - 1);
    std::istringstream in(text.substr(b + 2));
    std::string skip;
    in >> s.state >> s.ppid;
    for (int i = 0; i < 9; ++i) in >> skip;
    in >> s.utime >> s.stime;
    for (int i = 0; i < 6; ++i) in >> skip;
    in >> s.start >> skip >> s.rss;
    return !in.fail();
}
inline std::vector<std::string> cmdline(const std::string &base) {
    std::string line = fileText(base + "/cmdline");
    std::vector<std::string> out;
    for (size_t i = 0; i < line.size() && out.size() < 8;) {
        size_t end = line.find('\0', i);
        if (end == std::string::npos) end = line.size();
        out.push_back(line.substr(i, end - i));
        i = end + 1;
    }
    return out;
}
inline bool interpreterName(const std::string &n) {
    for (const char *k : {"sh", "bash", "dash", "python", "python3", "perl", "ruby", "java", "wine", "mono", "node", "lua", "love"})
        if (n == k) return true;
    return n.rfind("python3.", 0) == 0;
}

}  // namespace mon
