// Hardware actions the root daemon performs: network, Bluetooth, brightness, power. No shell is ever used.
#pragma once
#include "common.hpp"
#include <glob.h>
#include <nlohmann/json.hpp>
#include <openssl/sha.h>
#include <regex>
#include <set>

namespace sys {
using json = nlohmann::json;

// Does a program hold this name on the system message bus right now?
inline bool busOwned(const std::string &name) {
    return runCmd({"dbus-send", "--system", "--print-reply", "--reply-timeout=3000", "--dest=org.freedesktop.DBus", "/org/freedesktop/DBus",
                   "org.freedesktop.DBus.NameHasOwner", "string:" + name}, 5).out.find("boolean true") != std::string::npos;
}
// The network service that answers now: "connman", "networkmanager", or "" when none does. A program being
// installed says nothing: antiX ships connmanctl even when ConnMan is switched off.
inline std::string netService() {
    if (onPath("connmanctl") && busOwned("net.connman")) return "connman";
    if (onPath("nmcli") && busOwned("org.freedesktop.NetworkManager")) return "networkmanager";
    return "";
}

// antiX gives up on ConnMan for the whole session when the message bus is late at boot: its status then reads
// "down, normally up". So while the computer has only just started, ConnMan is asked to run once more. It is left
// alone when it is switched off on purpose (no link, or a "down" file) or when something else runs the network.
inline bool reviveConnman() {
    if (access("/etc/sv/connman/down", F_OK) == 0 || busOwned("net.connman.iwd")) return false;
    if (std::atof(fileText("/proc/uptime").c_str()) > 300) return false;
    for (const char *file : {"/etc/network/interfaces"})
        for (auto &line : lines(fileText(file))) {
            std::string l = trim(line);
            if (l.rfind("iface wl", 0) == 0) return false;  // set up with ceni
        }
    for (const char *dir : {"/etc/service/connman", "/etc/runit/runsvdir/current/connman"})
        if (access(dir, F_OK) == 0) return runCmd({"sv", "up", dir}, 10).code == 0;
    return false;
}

inline json netList(const std::string &service, bool scan = true) {
    json out = json::array();
    if (service == "connman") {
        static const std::regex known("^(wifi|ethernet)_[A-Za-z0-9_]+$");
        const std::string tool = systemTool("connmanctl");
        if (scan) runCmd({tool, "scan", "wifi"}, 12);
        for (auto &line : lines(runCmd({tool, "services"}).out)) {
            if (line.size() < 5) continue;
            std::string flags = line.substr(0, 4), rest = trim(line.substr(4)), name, sid;
            size_t at = rest.find_last_of(" \t");
            if (rest.empty()) continue;
            if (at == std::string::npos) { name = "Hidden network"; sid = rest; }
            else { name = trim(rest.substr(0, at)); sid = rest.substr(at + 1); }
            bool wifi = sid.rfind("wifi_", 0) == 0;
            if (!std::regex_match(sid, known)) continue;  // only real connections, never a line of other text
            bool open = sid.size() >= 5 && sid.compare(sid.size() - 5, 5, "_none") == 0;
            out.push_back({{"id", sid}, {"name", name}, {"on", flags.find('O') != std::string::npos || flags.find('R') != std::string::npos},
                           {"known", flags.find('*') != std::string::npos}, {"secure", !open && wifi}});
            if (out.size() >= 30) break;
        }
    } else if (service == "networkmanager") {
        std::set<std::string> seen;
        for (auto &line : lines(runCmd({"nmcli", "-t", "-f", "IN-USE,SECURITY,SSID", "dev", "wifi", "list"}, 20).out)) {
            size_t a = line.find(':'), b = a == std::string::npos ? a : line.find(':', a + 1);
            if (b == std::string::npos) continue;
            std::string ssid = line.substr(b + 1);
            if (ssid.empty() || !seen.insert(ssid).second) continue;
            out.push_back({{"id", ssid}, {"name", ssid}, {"on", line.substr(0, a) == "*"}, {"known", false}, {"secure", b > a + 1}});
            if (out.size() >= 30) break;
        }
    }
    return out;
}

inline bool netConnect(const std::string &sid, const std::string &pass) {
    json target;
    const std::string service = netService(), tool = systemTool("connmanctl");
    for (auto &n : netList(service)) if (n["id"] == sid) target = n;
    if (target.is_null()) return false;
    if (!pass.empty() && (pass.find_first_of("\r\n") != std::string::npos || pass.size() < 8 || pass.size() > 63)) return false;
    if (service == "connman") {
        if (!pass.empty()) {
            std::string name = target["name"];
            if (name.find_first_of("\r\n") != std::string::npos) return false;
            unsigned char d[SHA_DIGEST_LENGTH];
            SHA1((const unsigned char *)sid.data(), sid.size(), d);
            char hex[13];
            for (int i = 0; i < 6; ++i) std::snprintf(hex + i * 2, 3, "%02x", d[i]);
            std::string escaped;
            for (char c : pass) { if (c == '\\') escaped += '\\'; escaped += c; }
            std::string text = "[service_feather]\nType=wifi\nName=" + name + "\nPassphrase=" + escaped + "\n";
            int fd = open((std::string("/var/lib/connman/feather-") + hex + ".config").c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0600);
            if (fd < 0) return false;
            bool ok = write(fd, text.data(), text.size()) == (ssize_t)text.size();
            close(fd);
            if (!ok) return false;
        }
        runCmd({tool, "connect", sid}, 30);
        // connmanctl can exit 0 after a refused password, so look at what is really connected
        for (auto &n : netList(service, false)) if (n["id"] == sid && n["on"].get<bool>()) return true;
        return false;
    }
    std::vector<std::string> args = {"nmcli", "dev", "wifi", "connect", sid};
    if (!pass.empty()) { args.push_back("password"); args.push_back(pass); }
    return runCmd(args, 40).code == 0;
}

inline json btList() {
    if (!onPath("bluetoothctl")) return {{"present", false}, {"on", false}, {"devices", json::array()}};
    std::string show = runCmd({"bluetoothctl", "show"}, 5).out;
    static const std::regex mac("^([0-9A-F]{2}:){5}[0-9A-F]{2}$");
    json devices = json::array();
    for (auto &line : lines(runCmd({"bluetoothctl", "devices"}, 5).out)) {
        size_t a = line.find(' '), b = a == std::string::npos ? a : line.find(' ', a + 1);
        if (b == std::string::npos) continue;
        std::string id = line.substr(a + 1, b - a - 1);
        if (!std::regex_match(id, mac) || devices.size() >= 12) continue;
        bool on = runCmd({"bluetoothctl", "info", id}, 5).out.find("Connected: yes") != std::string::npos;
        devices.push_back({{"id", id}, {"name", line.substr(b + 1)}, {"on", on}});
    }
    return {{"present", show.find("Controller") != std::string::npos}, {"on", show.find("Powered: yes") != std::string::npos}, {"devices", devices}};
}
inline bool btPower(bool on) { return runCmd({"bluetoothctl", "power", on ? "on" : "off"}, 8).code == 0; }
inline bool btToggle(const std::string &mac) {
    for (auto &d : btList()["devices"])
        if (d["id"] == mac) return runCmd({"bluetoothctl", d["on"].get<bool>() ? "disconnect" : "connect", mac}, 25).code == 0;
    return false;
}

// Read or set screen brightness as a percentage. Null on machines without a backlight.
inline json brightness(const json &value) {
    glob_t g{};
    std::string dir;
    // found each time, whatever the computer: the firmware's control first, then the maker's, then the raw one
    if (glob((envOr("FEATHER_BACKLIGHT", "/sys/class/backlight") + "/*").c_str(), 0, nullptr, &g) == 0) {
        int best = 9;
        for (size_t i = 0; i < g.gl_pathc; ++i) {
            std::string kind = trim(fileText(std::string(g.gl_pathv[i]) + "/type"));
            int rank = kind == "firmware" ? 0 : kind == "platform" ? 1 : 2;
            if (rank < best) { best = rank; dir = g.gl_pathv[i]; }
        }
    }
    globfree(&g);
    if (dir.empty()) return nullptr;
    long top = std::atol(fileText(dir + "/max_brightness").c_str());
    if (top <= 0) return nullptr;
    if (value.is_number()) {
        long v = std::max(10L, std::min(100L, value.get<long>()));
        std::ofstream f(dir + "/brightness");
        f << std::max(1L, top * v / 100);
        if (!f) return nullptr;
    }
    std::string now;
    if (!readFile(dir + "/brightness", now)) return nullptr;
    return std::atol(now.c_str()) * 100 / top;
}

inline bool power(const std::string &action) {
    if (testMode()) return true;
    if (action == "off") spawnDetached({"/sbin/poweroff"});
    else if (action == "reboot") spawnDetached({"/sbin/reboot"});
    else if (action == "sleep") {
        if (access("/usr/sbin/pm-suspend", F_OK) == 0) return spawnDetached({"/usr/sbin/pm-suspend"});  // antiX's own suspend tool
        std::ofstream f("/sys/power/state");
        f << "mem";
        return (bool)f;
    } else
        return false;
    return true;
}
}  // namespace sys
