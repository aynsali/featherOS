// Files that came from outside wait for a parent. A waiting file is handed to root and closed to everyone else,
// so the system itself keeps the terminal, LibreOffice and the players out, whatever it is renamed to. The yes is
// remembered against what is in the file, so replacing or changing it means asking again.
#pragma once
#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>

struct Review : Rules {
    std::string kidHome;
    gid_t childGid = 0;
    // files already looked at and found fine: (disk, file) -> size and time, so nothing is read twice
    std::map<std::pair<dev_t, ino_t>, std::pair<off_t, long long>> fine;
    double lookedAt = -100;

    static std::string lower(std::string s) {
        for (char &c : s) c = std::tolower((unsigned char)c);
        return s;
    }
    static std::string extOf(const std::string &name) {
        const size_t dot = name.rfind('.');
        return dot == std::string::npos || dot == 0 ? "" : lower(name.substr(dot));
    }
    static long long stamp(const struct stat &st) { return (long long)st.st_mtim.tv_sec * 1000000000LL + st.st_mtim.tv_nsec; }
    static bool halfDone(const std::string &name) {
        const std::string e = extOf(name);
        return e == ".part" || e == ".crdownload" || e == ".wkdownload" || e == ".download" || e == ".partial" || e == ".aria2";
    }

    // Opens a path under a folder one step at a time and never through a link, so nothing can be swapped under us.
    static int openUnder(const std::string &top, const std::string &rel, int flags) {
        int fd = ::open(top.c_str(), O_RDONLY | O_DIRECTORY | O_CLOEXEC | O_NOFOLLOW);
        std::stringstream parts(rel);
        std::vector<std::string> list;
        for (std::string part; std::getline(parts, part, '/');)
            if (!part.empty()) list.push_back(part);
        for (size_t i = 0; fd >= 0 && i < list.size(); ++i) {
            if (list[i] == "." || list[i] == "..") { close(fd); return -1; }
            const bool last = i + 1 == list.size();
            int next = openat(fd, list[i].c_str(), (last ? flags : O_RDONLY | O_DIRECTORY) | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK);
            close(fd);
            fd = next;
        }
        return fd;
    }
    // which of the two places a full path is in, and the rest of it
    bool split(const std::string &path, std::string &top, std::string &rel) const {
        for (const std::string &root : {kidHome, std::string("/tmp"), std::string("/var/tmp"), std::string("/dev/shm")})
            if (!root.empty() && path.rfind(root + "/", 0) == 0) {
                top = root;
                rel = path.substr(root.size() + 1);
                return true;
            }
        return false;
    }
    // what the file really is, whatever it is called
    static std::string sniff(int fd) {
        unsigned char b[600] = {};
        const ssize_t n = pread(fd, b, sizeof b, 0);
        if (n <= 0) return "empty";
        auto is = [&](size_t at, const char *m, size_t len) { return at + len <= (size_t)n && std::memcmp(b + at, m, len) == 0; };
        if (is(0, "%PDF-", 5)) return "pdf";
        if (is(0, "PK\3\4", 4)) return "zip";
        if (is(0, "\x89PNG", 4)) return "png";
        if (is(0, "\xff\xd8\xff", 3)) return "jpeg";
        if (is(0, "GIF8", 4)) return "gif";
        if (is(0, "RIFF", 4) && is(8, "WEBP", 4)) return "webp";
        if (is(0, "RIFF", 4) && is(8, "WAVE", 4)) return "wav";
        if (is(0, "ID3", 3) || (b[0] == 0xff && (b[1] & 0xe0) == 0xe0)) return "mp3";
        if (is(0, "OggS", 4)) return "ogg";
        if (is(0, "fLaC", 4)) return "flac";
        if (is(4, "ftyp", 4)) return "mp4";
        if (is(0, "\x1a\x45\xdf\xa3", 4)) return "mkv";
        if (is(0, "\xd0\xcf\x11\xe0", 4)) return "ole";
        if (is(0, "\x7f" "ELF", 4)) return "program";
        if (is(0, "MZ", 2)) return "program";
        if (is(0, "#!", 2)) return "script";
        for (ssize_t i = 0; i < n; ++i)
            if (b[i] == 0) return "other";
        return "text";
    }
    static bool matches(const std::string &ext, const std::string &kind) {
        static const std::map<std::string, std::string> M = {
            {".pdf", "pdf"}, {".docx", "zip"}, {".xlsx", "zip"}, {".pptx", "zip"}, {".odt", "zip"}, {".ods", "zip"}, {".odp", "zip"}, {".epub", "zip"},
            {".zip", "zip"}, {".png", "png"}, {".jpg", "jpeg"}, {".jpeg", "jpeg"}, {".gif", "gif"}, {".webp", "webp"}, {".mp3", "mp3"}, {".wav", "wav"},
            {".ogg", "ogg"}, {".opus", "ogg"}, {".flac", "flac"}, {".m4a", "mp4"}, {".mp4", "mp4"}, {".m4v", "mp4"}, {".mov", "mp4"}, {".3gp", "mp4"},
            {".mkv", "mkv"}, {".webm", "mkv"}, {".doc", "ole"}, {".xls", "ole"}, {".ppt", "ole"}, {".txt", "text"}, {".md", "text"}, {".csv", "text"}};
        auto it = M.find(ext);
        return it != M.end() && it->second == kind;
    }
    static bool runnable(const std::string &ext, const std::string &kind) {
        if (kind == "program" || kind == "script") return true;
        for (const char *e : {".sh", ".py", ".pl", ".rb", ".desktop", ".appimage", ".deb", ".jar", ".run", ".bin", ".exe", ".msi", ".js", ".bat", ".so"})
            if (ext == e) return true;
        return false;
    }
    static bool audioName(const std::string &name) {
        const std::string e = extOf(name);
        return e == ".mp3" || e == ".ogg" || e == ".opus" || e == ".wav" || e == ".flac" || e == ".m4a" || e == ".aac";
    }
    bool typeAllowed(const std::string &name, int fd) {
        const std::string ext = extOf(name), kind = sniff(fd);
        if (runnable(ext, kind) || !matches(ext, kind)) return false;
        for (auto &x : s["settings"]["file_types"])
            if (x == ext) return true;
        return false;
    }
    // A fingerprint of what is in the file. Very large files are sampled in sixteen places, to keep it quick.
    static std::string mark(int fd, off_t size) {
        EVP_MD_CTX *c = EVP_MD_CTX_new();
        EVP_DigestInit_ex(c, EVP_sha256(), nullptr);
        EVP_DigestUpdate(c, &size, sizeof size);
        std::vector<char> buf(1 << 20);
        const off_t big = 64LL << 20;
        const int pieces = size > big ? 16 : (int)((size + buf.size() - 1) / buf.size());
        for (int i = 0; i < pieces; ++i) {
            const off_t at = size > big ? (size - (off_t)buf.size()) / 15 * i : (off_t)i * (off_t)buf.size();
            const ssize_t n = pread(fd, buf.data(), buf.size(), at);
            if (n <= 0) break;
            EVP_DigestUpdate(c, buf.data(), n);
        }
        unsigned char out[32];
        unsigned len = 0;
        EVP_DigestFinal_ex(c, out, &len);
        EVP_MD_CTX_free(c);
        static const char *H = "0123456789abcdef";
        std::string hex;
        for (unsigned i = 0; i < len; ++i) { hex += H[out[i] >> 4]; hex += H[out[i] & 15]; }
        return hex;
    }
    json *heldAt(dev_t dev, ino_t ino) {
        for (auto &h : s["held"])
            if (h.value("dev", 0ULL) == (unsigned long long)dev && h.value("ino", 0ULL) == (unsigned long long)ino) return &h;
        return nullptr;
    }
    void rememberAudio(const std::string &path) {
        if (!audioName(path)) return;
        for (auto &x : s["audio"])
            if (x == path) return;
        s["audio"].push_back(path);
        while (s["audio"].size() > 500) s["audio"].erase(s["audio"].begin());
    }
    // hands a waiting file back to the child, without any right to run it
    bool giveBack(int fd, const json &h) {
        const mode_t mode = (h.value("mode", 0644) & 0666) | 0400;
        return fchown(fd, childUid, childGid) == 0 && fchmod(fd, mode) == 0;
    }

    // Look at one file: leave it, or close it until a parent has seen it. from says how it arrived.
    void consider(const std::string &path, const std::string &from) {
        std::string top, rel;
        if (!split(path, top, rel)) return;
        const std::string name = rel.substr(rel.rfind('/') + 1);
        if (halfDone(name)) return;
        int fd = openUnder(top, rel, O_RDONLY);
        if (fd < 0) return;
        struct stat st;
        if (fstat(fd, &st) != 0 || !S_ISREG(st.st_mode) || (st.st_uid != childUid && st.st_uid != 0)) { close(fd); return; }
        const auto key = std::make_pair(st.st_dev, st.st_ino);
        if (json *h = heldAt(st.st_dev, st.st_ino)) {
            (*h)["path"] = path;
            (*h)["name"] = name;
            // still waiting: a file that has since finished arriving may be one that is already allowed
            if ((*h).value("size", -1LL) != st.st_size || (*h).value("stamp", 0LL) != stamp(st)) {
                (*h)["size"] = (long long)st.st_size;
                (*h)["stamp"] = stamp(st);
                if (s["approved"].contains(mark(fd, st.st_size)) || typeAllowed(name, fd)) release(fd, *h);
                dirty = true;
            }
            close(fd);
            return;
        }
        // root's own files here are not the child's downloads
        if (st.st_uid != childUid) { close(fd); return; }
        auto known = fine.find(key);
        if (known != fine.end() && known->second == std::make_pair((off_t)st.st_size, stamp(st))) { close(fd); return; }
        if ((st.st_size > 0 && s["approved"].contains(mark(fd, st.st_size))) || typeAllowed(name, fd)) {
            fine[key] = {st.st_size, stamp(st)};
            rememberAudio(path);
            close(fd);
            return;
        }
        if (fchown(fd, 0, 0) != 0 || fchmod(fd, 0) != 0) { close(fd); return; }
        close(fd);
        fine.erase(key);
        char id[24];
        std::snprintf(id, sizeof id, "f%llx%llx", (unsigned long long)st.st_ino, (unsigned long long)st.st_dev);
        s["held"].push_back({{"id", id}, {"path", path}, {"name", name}, {"size", (long long)st.st_size}, {"stamp", stamp(st)}, {"at", (long)nowSec()},
                             {"mode", (int)(st.st_mode & 0777)}, {"dev", (unsigned long long)st.st_dev}, {"ino", (unsigned long long)st.st_ino}, {"from", from}});
        activity("file", "A file is waiting for you: " + name + " (" + from + ")");
        message("\"" + name + "\" is waiting for your parent before you can open it.", "info");
        dirty = true;
    }
    // the parent's yes, or a kind of file that is now always allowed
    void release(int fd, const json &h) {
        struct stat st;
        if (fstat(fd, &st) != 0 || !giveBack(fd, h)) return;
        const std::string path = h.value("path", ""), name = h.value("name", "");
        const std::string sha = st.st_size > 0 ? mark(fd, st.st_size) : "";
        if (!sha.empty()) s["approved"][sha] = name;
        fine[{st.st_dev, st.st_ino}] = {st.st_size, stamp(st)};
        rememberAudio(path);
        activity("file", "Allowed the file " + name);
        message("You can open \"" + name + "\" now.", "notice");
        const std::string id = h.value("id", "");
        for (size_t i = 0; i < s["held"].size(); ++i)
            if (s["held"][i].value("id", "") == id) { s["held"].erase(i); break; }
        dirty = true;
    }
    // a waiting file, found where it is now; "" when it is gone
    std::string findIno(const std::string &folder, dev_t dev, ino_t ino, int depth, int &budget) {
        DIR *d = opendir(folder.c_str());
        if (!d) return "";
        std::string found;
        while (dirent *e = found.empty() && budget > 0 ? readdir(d) : nullptr) {
            const std::string n = e->d_name;
            if (n == "." || n == "..") continue;
            --budget;
            const std::string path = folder + "/" + n;
            struct stat st;
            if (lstat(path.c_str(), &st) != 0) continue;
            if (st.st_ino == ino && st.st_dev == dev) found = path;
            else if (S_ISDIR(st.st_mode) && depth < 6 && (n[0] != '.' || n == ".local")) found = findIno(path, dev, ino, depth + 1, budget);
        }
        closedir(d);
        return found;
    }
    // opens a waiting file for the parent's answer; nullptr-like -1 when it is gone or no longer the same file
    int openHeld(json &h) {
        std::string top, rel;
        for (int again = 0; again < 2; ++again) {
            const std::string path = h.value("path", "");
            if (split(path, top, rel)) {
                int fd = openUnder(top, rel, O_RDONLY);
                struct stat st;
                if (fd >= 0 && fstat(fd, &st) == 0 && (unsigned long long)st.st_ino == h.value("ino", 0ULL) &&
                    (unsigned long long)st.st_dev == h.value("dev", 0ULL)) return fd;
                if (fd >= 0) close(fd);
            }
            int budget = 20000;
            const std::string now = findIno(kidHome, (dev_t)h.value("dev", 0ULL), (ino_t)h.value("ino", 0ULL), 0, budget);
            if (now.empty()) break;
            h["path"] = now;
            h["name"] = now.substr(now.rfind('/') + 1);
            dirty = true;
        }
        return -1;
    }
    void sweep(const std::string &folder, int depth, int &budget) {
        DIR *d = opendir(folder.c_str());
        if (!d) return;
        while (dirent *e = budget > 0 ? readdir(d) : nullptr) {
            const std::string n = e->d_name;
            if (n == "." || n == "..") continue;
            --budget;
            const std::string path = folder + "/" + n;
            struct stat st;
            if (lstat(path.c_str(), &st) != 0) continue;
            if (S_ISDIR(st.st_mode) && depth < 6) sweep(path, depth + 1, budget);
            else if (S_ISREG(st.st_mode)) consider(path, "in Downloads");
        }
        closedir(d);
    }
    // Once a second: everything in Downloads, what the recorder saw a downloader write elsewhere, and the list
    // of waiting files.
    void reviewTick(const std::string &incoming, double m) {
        if (kidHome.empty() || !s["settings"].value("review_files", true)) return;
        const std::string taken = incoming + ".now";
        if (rename(incoming.c_str(), taken.c_str()) == 0) {
            std::istringstream in(fileText(taken));
            unlink(taken.c_str());
            int n = 0;
            for (std::string path; std::getline(in, path) && n < 500; ++n) consider(path, "downloaded");
        }
        int budget = 3000;
        sweep(kidHome + "/Downloads", 0, budget);
        if (m - lookedAt < 5) return;
        lookedAt = m;
        for (size_t i = 0; i < s["held"].size();) {
            int fd = openHeld(s["held"][i]);
            if (fd < 0) { s["held"].erase(i); dirty = true; continue; }
            close(fd);
            ++i;
        }
    }
    // Sticks and other outside disks are closed to the child's programs: what is wanted from them is copied
    // into Downloads, where it waits like any other download.
    void closeDrives() {
        if (testMode()) return;
        for (const char *d : {"/media", "/mnt", "/run/media"}) {
            struct stat st;
            if (lstat(d, &st) != 0 || !S_ISDIR(st.st_mode) || st.st_uid != 0) continue;
            if (st.st_gid != childGid && chown(d, 0, childGid) != 0) continue;
            if ((st.st_mode & 0777) != 0705) chmod(d, 0705);
        }
    }
};
