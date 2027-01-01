// Parent dashboard. Listens only on this computer's Tailscale address and passes requests to featherd.
#include "content.hpp"
#include <arpa/inet.h>
#include <fcntl.h>
#include <sys/statvfs.h>
#include <unistd.h>
#include <vector>
#include <atomic>
#include <iostream>
#include <map>
#include <netinet/in.h>
#include <nlohmann/json.hpp>
#include <thread>

using json = nlohmann::json;
static std::string WEB, FONTS;
static std::atomic<int> busy{0};

static bool tailnet(in_addr a) { return (ntohl(a.s_addr) & 0xFFC00000u) == 0x64400000u; }  // 100.64.0.0/10

static void respond(int fd, int code, const std::string &body, const std::string &type, const std::string &cookie = "") {
    const char *word = code == 200 ? "OK" : code == 404 ? "Not Found" : code == 403 ? "Forbidden" : "Bad Request";
    std::string h = "HTTP/1.1 " + std::to_string(code) + " " + word + "\r\nServer: Feather\r\nContent-Type: " + type +
                    "\r\nContent-Length: " + std::to_string(body.size()) +
                    "\r\nCache-Control: no-store\r\nX-Content-Type-Options: nosniff\r\nX-Frame-Options: DENY\r\nReferrer-Policy: no-referrer"
                    "\r\nContent-Security-Policy: default-src 'self'; style-src 'self' 'unsafe-inline'; img-src 'self' data:; frame-ancestors 'none'\r\nConnection: close\r\n";
    if (!cookie.empty()) h += "Set-Cookie: " + cookie + "\r\n";
    sendAll(fd, h + "\r\n" + body);
}

static std::string sessionOf(const std::string &cookies) {
    std::istringstream cs(cookies);
    for (std::string part; std::getline(cs, part, ';');) {
        part = trim(part);
        if (part.rfind("feather=", 0) == 0) return part.substr(8);
    }
    return "";
}

// A class video from the parent. It is written to the spool folder as it arrives; featherd then takes it from there.
static void upload(int fd, const std::string &cookies, const std::string &topic, long long length, const std::string &already) {
    auto reply = [fd](const json &o) { respond(fd, 200, o.dump(), "application/json"); };
    auto no = [&](const char *why) { reply({{"ok", false}, {"error", why}}); };
    std::string token = sessionOf(cookies), answer;
    // the session is checked before a single byte is kept
    json ping = {{"op", "ping"}, {"token", token}, {"args", {{"topic", topic}}}};
    if (!askSocket(socketPath(), ping.dump(-1, ' ', false, json::error_handler_t::replace), answer, 15)) return no("Feather is not running on the computer.");
    json ok = json::parse(answer, nullptr, false);
    if (ok.is_discarded()) return no("Feather is not running on the computer.");
    if (!ok.value("ok", false)) {
        std::string why = ok.value("error", std::string("signin"));
        return no(why.c_str());
    }
    std::string app;
    if (ok["data"].is_object() && ok["data"]["app"].is_string()) app = ok["data"]["app"].get<std::string>();
    bool known = false;
    for (auto &a : contentApps()) known = known || a == app;
    if (!known) return no("Pick a topic for the video first.");
    std::string dir = contentRoot() + "/" + app + "/.upload";
    struct statvfs space;
    if (length <= 0 || length > (4ll << 30)) return no("A class can be up to 4 GB.");
    if (statvfs(dir.c_str(), &space) != 0 || (long long)space.f_bavail * (long long)space.f_frsize < length + (1ll << 30))
        return no("There is not enough free space on the computer.");
    unsigned char raw[16];
    int random = open("/dev/urandom", O_RDONLY);
    if (random < 0 || read(random, raw, sizeof raw) != (ssize_t)sizeof raw) return no("Could not keep the file.");
    close(random);
    std::string name;
    for (unsigned char c : raw) { name += "0123456789abcdef"[c >> 4]; name += "0123456789abcdef"[c & 15]; }
    std::string path = dir + "/" + name;
    int out = open(path.c_str(), O_WRONLY | O_CREAT | O_EXCL, 0600);
    if (out < 0) return no("Could not keep the file.");
    long long got = 0;
    auto keep = [&](const char *p, size_t n) {
        while (n) {
            ssize_t w = write(out, p, n);
            if (w <= 0) return false;
            p += w;
            n -= w;
            got += w;
        }
        return true;
    };
    bool fine = keep(already.data(), std::min<long long>(already.size(), length));
    std::vector<char> buf(1 << 18);
    setTimeouts(fd, 60);
    while (fine && got < length) {
        ssize_t n = recv(fd, buf.data(), std::min<long long>(buf.size(), length - got), 0);
        if (n <= 0) fine = false;
        else fine = keep(buf.data(), n);
    }
    close(out);
    if (!fine || got != length) { unlink(path.c_str()); return no("The upload stopped early. Try again."); }
    reply({{"ok", true}, {"data", name}});
}

static void serve(int fd, sockaddr_in peer, in_addr self) {
    setTimeouts(fd, 20);
    std::string data;
    char buf[4096];
    size_t end;
    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(30);
    while ((end = data.find("\r\n\r\n")) == std::string::npos) {
        ssize_t n = recv(fd, buf, sizeof buf, 0);
        if (n <= 0 || data.size() > 16384 || std::chrono::steady_clock::now() > deadline) return;
        data.append(buf, n);
    }
    std::istringstream head(data.substr(0, end));
    std::string method, path, line, body = data.substr(end + 4);
    head >> method >> path;
    std::getline(head, line);
    std::map<std::string, std::string> h;
    while (std::getline(head, line)) {
        size_t c = line.find(':');
        if (c == std::string::npos) continue;
        std::string k = line.substr(0, c);
        for (char &ch : k) ch = std::tolower((unsigned char)ch);
        h[k] = trim(line.substr(c + 1));
    }
    // not from the child's own computer; a parent there uses the lock screen
    bool allowed = testMode() || (peer.sin_addr.s_addr != self.s_addr && tailnet(peer.sin_addr));
    if (!testMode() && peer.sin_addr.s_addr == self.s_addr) {   // written down: it may be the child trying the password
        std::string answer;
        askSocket(socketPath(), "{\"op\":\"web_refused\"}", answer, 5);
    }
    if (method == "GET") {
        if (!testMode() && peer.sin_addr.s_addr == self.s_addr)  // say why, or it looks broken
            return respond(fd, 403, "Open this page on your phone or another computer in your Tailscale. It stays closed on this computer.", "text/plain");
        static const std::map<std::string, std::pair<std::string, std::string>> files = {
            {"/", {"index.html", "text/html; charset=utf-8"}}, {"/app.js", {"app.js", "text/javascript"}}, {"/subjects.js", {"subjects.js", "text/javascript"}}, {"/apps.js", {"apps.js", "text/javascript"}}, {"/school.js", {"school.js", "text/javascript"}}, {"/goals.js", {"goals.js", "text/javascript"}}, {"/monitor.js", {"monitor.js", "text/javascript"}}, {"/icons.js", {"icons.js", "text/javascript"}}, {"/marks.js", {"marks.js", "text/javascript"}}, {"/control.js", {"control.js", "text/javascript"}}, {"/feather.js", {"feather.js", "text/javascript"}}, {"/salah.js", {"salah.js", "text/javascript"}}, {"/yawmi.js", {"yawmi.js", "text/javascript"}},
            {"/habit-book.svg", {"habit-book.svg", "image/svg+xml"}}, {"/habit-water.svg", {"habit-water.svg", "image/svg+xml"}}, {"/habit-bed.svg", {"habit-bed.svg", "image/svg+xml"}}, {"/habit-run.svg", {"habit-run.svg", "image/svg+xml"}}, {"/habit-tooth.svg", {"habit-tooth.svg", "image/svg+xml"}}, {"/habit-tidy.svg", {"habit-tidy.svg", "image/svg+xml"}}, {"/habit-plant.svg", {"habit-plant.svg", "image/svg+xml"}}, {"/habit-pencil.svg", {"habit-pencil.svg", "image/svg+xml"}}, {"/habit-heart.svg", {"habit-heart.svg", "image/svg+xml"}}, {"/habit-star.svg", {"habit-star.svg", "image/svg+xml"}}, {"/empty-tasks.svg", {"empty-tasks.svg", "image/svg+xml"}}, {"/empty-habits.svg", {"empty-habits.svg", "image/svg+xml"}},
            {"/sky-fajr.svg", {"sky-fajr.svg", "image/svg+xml"}}, {"/sky-dhuhr.svg", {"sky-dhuhr.svg", "image/svg+xml"}}, {"/sky-asr.svg", {"sky-asr.svg", "image/svg+xml"}}, {"/sky-maghrib.svg", {"sky-maghrib.svg", "image/svg+xml"}}, {"/sky-isha.svg", {"sky-isha.svg", "image/svg+xml"}},
            {"/style.css", {"style.css", "text/css"}}, {"/tokens.css", {"tokens.css", "text/css"}}, {"/chest-wood.svg", {"chest-wood.svg", "image/svg+xml"}}, {"/chest-silver.svg", {"chest-silver.svg", "image/svg+xml"}}, {"/chest-gold.svg", {"chest-gold.svg", "image/svg+xml"}}, {"/chest-gem.svg", {"chest-gem.svg", "image/svg+xml"}}, {"/geist.woff2", {"geist.woff2", "font/woff2"}}};
        auto it = files.find(path.substr(0, path.find('?')));
        std::string content;
        if (it == files.end() || !allowed || !readFile(WEB + "/" + it->second.first, content)) return respond(fd, 404, "Not found", "text/plain");
        return respond(fd, 200, content, it->second.second);
    }
    std::string origin = h["origin"];
    if (origin.find("//") != std::string::npos) origin = origin.substr(origin.find("//") + 2);
    if (method != "POST" || !allowed || (path != "/api" && path != "/upload") || h["x-feather"] != "1" || (!h["origin"].empty() && origin != h["host"]))
        return respond(fd, 403, "{}", "application/json");
    if (path == "/upload") return upload(fd, h["cookie"], h["x-feather-topic"], std::atoll(h["content-length"].c_str()), body);
    long n = std::atol(h["content-length"].c_str());
    if (n <= 0 || n > 110000) return respond(fd, 400, "{}", "application/json");
    while ((long)body.size() < n) {
        ssize_t got = recv(fd, buf, sizeof buf, 0);
        if (got <= 0 || std::chrono::steady_clock::now() > deadline) return;
        body.append(buf, got);
    }
    if (!shallow(body.substr(0, n))) return respond(fd, 400, "{}", "application/json");
    json req = json::parse(body.substr(0, n), nullptr, false);
    if (req.is_discarded() || !req.is_object() || !req.contains("op") || !req["op"].is_string()) return respond(fd, 400, "{}", "application/json");
    std::string op = req["op"], token, cookies = h["cookie"], part, reply, cookie;
    std::istringstream cs(cookies);
    while (std::getline(cs, part, ';')) {
        part = trim(part);
        if (part.rfind("feather=", 0) == 0) token = part.substr(8);
    }
    json out;
    char where[INET_ADDRSTRLEN] = "";
    inet_ntop(AF_INET, &peer.sin_addr, where, sizeof where);
    json send = {{"op", op}, {"args", req.value("args", json::object())}, {"token", token}, {"from", where}};
    if (askSocket(socketPath(), send.dump(-1, ' ', false, json::error_handler_t::replace), reply, 15))
        out = json::parse(reply, nullptr, false);
    if (out.is_discarded() || !out.is_object()) out = {{"ok", false}, {"error", "Feather is not running on the computer."}};
    if (op == "login" && out.value("ok", false)) {
        cookie = "feather=" + out["data"]["token"].get<std::string>() + "; HttpOnly; SameSite=Strict; Path=/; Max-Age=43200";
        out = {{"ok", true}, {"data", true}};
    }
    if (op == "logout") cookie = "feather=; Max-Age=0; Path=/";
    respond(fd, 200, out.dump(-1, ' ', false, json::error_handler_t::replace), "application/json", cookie);
}

static std::string address() {
    if (testMode()) return envOr("FEATHER_BIND", "127.0.0.1");
    std::istringstream out(runCmd({"tailscale", "ip", "-4"}, 10).out);
    for (std::string ip; out >> ip;) {
        in_addr a;
        if (inet_pton(AF_INET, ip.c_str(), &a) == 1 && tailnet(a)) return ip;
    }
    return "";
}

int main() {
    WEB = envOr("FEATHER_WEB", "/usr/share/feather/web");
    int port = std::atoi(envOr("FEATHER_PORT", "8787").c_str()), server = -1;
    std::string bound;
    in_addr self{};
    auto checked = std::chrono::steady_clock::now() - std::chrono::hours(1);
    signal(SIGPIPE, SIG_IGN);
    for (;;) {
        if (std::chrono::steady_clock::now() - checked >= std::chrono::seconds(15)) {
            checked = std::chrono::steady_clock::now();
            std::string ip = address();
            if (ip != bound) {
                if (server >= 0) close(server);
                server = -1;
                bound.clear();
                sockaddr_in a{};
                a.sin_family = AF_INET;
                a.sin_port = htons(port);
                if (!ip.empty() && inet_pton(AF_INET, ip.c_str(), &a.sin_addr) == 1) {
                    int fd = socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, 0), one = 1;
                    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
                    if (bind(fd, (sockaddr *)&a, sizeof a) == 0 && listen(fd, 16) == 0) {
                        server = fd;
                        self = a.sin_addr;
                        bound = ip;
                        std::cout << "dashboard on http://" << ip << ":" << port << std::endl;
                    } else {
                        std::cerr << "cannot listen on " << ip << std::endl;
                        close(fd);
                    }
                }
            }
        }
        if (server < 0) { sleep(1); continue; }
        pollfd p{server, POLLIN, 0};
        if (poll(&p, 1, 1000) <= 0) continue;
        sockaddr_in peer{};
        socklen_t len = sizeof peer;
        int fd = accept4(server, (sockaddr *)&peer, &len, SOCK_CLOEXEC);
        if (fd < 0) continue;
        if (busy >= 32) { close(fd); continue; }
        ++busy;
        std::thread([fd, peer, self] {
            try { serve(fd, peer, self); } catch (const std::exception &e) { std::cerr << e.what() << std::endl; }
            close(fd);
            --busy;
        }).detach();
    }
}
