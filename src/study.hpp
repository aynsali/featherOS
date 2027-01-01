// What the parent writes: subjects > chapters > topics (questions and a video class), and exams.
// Answers never leave this service except to the signed-in parent.
#pragma once
#include "storage.hpp"
#include "ytclass.hpp"
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>

static std::string MEDIA, OLD_MEDIA;  // the lesson folder, and where older versions kept class videos

struct Study : Game {
    std::map<std::string, double> watching;  // topic id -> when its player last reported
    std::string downloading;                 // the topic whose YouTube class is being fetched
    int downloaded = 0;                      // percent of it
    std::map<std::string, std::string> downloadError;
    // a YouTube link the child has not downloaded yet
    static bool pendingLink(const json &t) { return t.contains("link") && t["link"].is_object() && !t["video"].is_object(); }

    static constexpr int TOPIC_XP = 15, EXAM_XP = 30;

    static std::string low(const std::string &v) {
        std::string o = norm(v);
        for (char &c : o) c = std::tolower((unsigned char)c);
        return o;
    }
    static std::string word(const json &a, const char *k, size_t max) {
        std::string v = a.is_object() && a.contains(k) && a[k].is_string() ? a[k].get<std::string>() : "";
        return cut(trim(v), max);
    }
    static std::string kindWord(const std::string &k) { return k == "deeni" ? "Deeni" : k == "extra" ? "Extra-curricular" : "Academic"; }

    // ---------- finding things ----------
    json *subject(const std::string &id) {
        for (auto &x : s["subjects"]) if (x["id"] == id) return &x;
        return nullptr;
    }
    json *chapter(const std::string &id, json **owner = nullptr) {
        for (auto &x : s["subjects"])
            for (auto &c : x["chapters"])
                if (c["id"] == id) { if (owner) *owner = &x; return &c; }
        return nullptr;
    }
    json *topic(const std::string &id, json **chap = nullptr) {
        for (auto &x : s["subjects"])
            for (auto &c : x["chapters"])
                for (auto &t : c["topics"])
                    if (t["id"] == id) { if (chap) *chap = &c; return &t; }
        return nullptr;
    }
    json *exam(const std::string &id) {
        for (auto &e : s["exams"]) if (e["id"] == id) return &e;
        return nullptr;
    }

    // The built-in paths, then one path per subject, in the order the parent wrote it.
    // Curriculum > module > chapter > topic, the topic being optional. Chapters stay in one list per curriculum
    // and name their module. Material saved by earlier versions gets one module, and keeps all its progress.
    void shapeCurriculum() {
        for (auto &x : s["subjects"]) {
            if (!x.contains("modules") || !x["modules"].is_array()) x["modules"] = json::array();
            if (x["modules"].empty() && !x["chapters"].empty()) {
                x["modules"].push_back({{"id", "m" + x["id"].get<std::string>()}, {"title", "Module 1"}});
                dirty = true;
            }
            for (auto &c : x["chapters"]) {
                bool placed = false;
                for (auto &m : x["modules"]) placed |= c.value("module", "") == m["id"];
                if (!placed && !x["modules"].empty()) c["module"] = x["modules"][0]["id"], dirty = true;
            }
        }
    }
    json *module(const std::string &id, json **owner = nullptr) {
        for (auto &x : s["subjects"])
            if (x.contains("modules"))
                for (auto &m : x["modules"])
                    if (m["id"] == id) { if (owner) *owner = &x; return &m; }
        return nullptr;
    }
    // ---------- what the parent has locked: modules and chapters, nothing by default ----------
    // Progress stays as it is; locked material just cannot be opened, and does not hold back what follows it.
    bool lockedId(const std::string &id) const { return s.contains("locks") && s["locks"].contains(id); }
    bool closedChapter(const json &c) const { return lockedId(c.value("id", "")) || lockedId(c.value("module", "")); }
    bool closed(const std::string &id) override {
        if (!s.contains("locks") || s["locks"].empty()) return false;
        for (auto &x : s["subjects"])
            for (auto &c : x["chapters"])
                for (auto &t : c["topics"])
                    if (t["id"] == id) return closedChapter(c);
        for (auto &l : lessons())
            if (l["id"] == id) {
                const std::string base = "path-" + l["track"].get<std::string>(), level = std::to_string(l.value("level", 1));
                return lockedId(base + "-" + level) || lockedId(base + "-m" + level);
            }
        return false;
    }
    bool examClosed(const json &e) {
        json *c = e.value("chapter", "").empty() ? nullptr : chapter(e.value("chapter", ""));
        return c && closedChapter(*c);
    }
    void rebuild() override {
        shapeCurriculum();
        all = lessons();
        for (auto &x : s["subjects"])
            for (auto &c : x["chapters"])
                for (auto &t : c["topics"]) {
                    const bool link = pendingLink(t), video = t["video"].is_object() || link;
                    if (t["cards"].empty() && !video) continue;  // nothing to do in it yet
                    all.push_back({{"id", t["id"]}, {"track", x["id"]}, {"title", t["title"]}, {"xp", TOPIC_XP}, {"mins", std::max(3, (int)t["cards"].size())},
                                   {"cards", t["cards"]}, {"subject", x["title"]}, {"kind", x["kind"]}, {"chapter", c["title"]}, {"video", video}, {"link", link}});
                    if (t.contains("tut")) all.back()["free"] = true;   // a school follows its own order
                    if (t.value("tut", "") == "quiz") all.back()["pass"] = t.value("pass", 60);
                }
    }

    // ---------- checking what the parent sends ----------
    // "why" explains an answer and is never sent before it is answered; tests also weigh questions in marks and
    // can hold written ones, which a parent marks.
    static json cleanCards(const json &in, bool allowRead, size_t most = 20, bool test = false) {
        if (!in.is_array()) return json::array();
        if (in.size() > most) throw Refused{most == 20 ? "Twenty cards at most." : "Sixty questions at most."};
        json out = json::array();
        int n = 0;
        for (auto &c : in) {
            ++n;
            std::string type = word(c, "type", 10), at = "Card " + std::to_string(n) + ": ";
            if (type == "learn") {
                if (!allowRead) throw Refused{at + "an exam holds questions only."};
                std::string text = word(c, "text", 900);
                if (text.empty()) throw Refused{at + "write the text to read."};
                out.push_back({{"type", "learn"}, {"text", text}});
                continue;
            }
            const bool written = test && type == "written";
            std::string q = word(c, "q", 1200), answer = word(c, "answer", written ? 6000 : 360), why = word(c, "why", 1800);
            if (q.empty()) throw Refused{at + "write the question."};
            if (answer.empty() && !written) throw Refused{at + "give the right answer."};
            auto extras = [&] {
                if (!why.empty()) out.back()["why"] = why;
                if (test) out.back()["marks"] = (int)std::max(1L, std::min(100L, integer(c, "marks", 1)));
            };
            if (written) {
                out.push_back({{"type", "written"}, {"q", q}, {"answer", answer}});
                extras();
                continue;
            }
            if (type == "choice") {
                json opts = json::array();
                if (c.contains("options") && c["options"].is_array())
                    for (auto &o : c["options"]) {
                        std::string v = o.is_string() ? cut(trim(o.get<std::string>()), 360) : "";
                        if (!v.empty() && !has(opts, v)) opts.push_back(v);
                    }
                if (opts.size() < 2 || opts.size() > 6) throw Refused{at + "give 2 to 6 different choices."};
                if (!has(opts, answer)) throw Refused{at + "the right answer must be one of the choices."};
                out.push_back({{"type", "choice"}, {"q", q}, {"options", opts}, {"answer", answer}});
            } else if (type == "type")
                out.push_back({{"type", "type"}, {"q", q}, {"answer", answer}});
            else
                throw Refused{at + "unknown kind of card."};
            extras();
        }
        return out;
    }

    virtual void removedSubject(const std::string &) {}
    // ---------- the parent ----------
    void changed() {
        if (s["subjects"].dump().size() + s["exams"].dump().size() > 2000000) throw Refused{"That is more than Feather can hold. Remove something first."};
        rebuild();
        dirty = true;
    }
    static bool mediaName(const std::string &n) {
        if (n.empty() || n.size() > 150 || n[0] == '.') return false;
        for (char c : n) if (c == '/' || c == '\\' || (unsigned char)c < 32) return false;
        return true;
    }
    static bool isFile(const std::string &path) {
        struct stat st;
        return lstat(path.c_str(), &st) == 0 && S_ISREG(st.st_mode);
    }
    // the app a topic belongs to; empty when the topic is gone
    std::string folderOfTopic(const std::string &id) {
        for (auto &x : s["subjects"])
            for (auto &c : x["chapters"])
                for (auto &t : c["topics"])
                    if (t["id"] == id) return appFolder(x.value("kind", "academic"));
        return "";
    }
    std::string folderOfFile(const std::string &file) {
        for (auto &x : s["subjects"])
            for (auto &c : x["chapters"])
                for (auto &t : c["topics"])
                    if (t["video"].is_object() && t["video"]["file"] == file) return appFolder(x.value("kind", "academic"));
        return "academic";
    }
    // where a class file is now: its own app's folder first, then the others, then the folder older versions used
    static std::vector<std::string> mediaPaths(const std::string &file, const std::string &app = "") {
        std::vector<std::string> out, apps = contentApps();
        if (!mediaName(file)) return out;
        std::stable_partition(apps.begin(), apps.end(), [&](const std::string &a) { return a == app; });
        for (auto &a : apps) {
            std::string path = MEDIA + "/" + a + "/videos/" + file;
            if (!contentMissing(MEDIA, a) && isFile(path)) out.push_back(path);
        }
        if (!OLD_MEDIA.empty() && isFile(OLD_MEDIA + "/" + file)) out.push_back(OLD_MEDIA + "/" + file);
        return out;
    }
    // a file no topic points at any more is deleted
    void dropMedia(const std::string &file) {
        if (file.empty()) return;
        for (auto &x : s["subjects"])
            for (auto &c : x["chapters"])
                for (auto &t : c["topics"])
                    if (t["video"].is_object() && t["video"]["file"] == file) return;
        for (auto &path : mediaPaths(file)) unlink(path.c_str());
    }
    void forgetTopic(const std::string &id) {
        s["run"].erase(id);
        s["watch"].erase(id);
        watching.erase(id);
        for (const char *k : {"c:", "n:", "p:"}) s["revised"].erase(k + id);
    }
    void dropSitting(const std::string &examId) {
        if (s["sitting"].is_object() && s["sitting"]["id"] == examId) s["sitting"] = nullptr;
    }
    void setVideo(const std::string &topicId, const json &video) {
        json *t = topic(topicId);
        if (!t) { if (video.is_object()) dropMedia(video["file"].get<std::string>()); throw Refused{"That topic is gone."}; }
        std::string old = (*t)["video"].is_object() ? (*t)["video"]["file"].get<std::string>() : "";
        (*t)["video"] = video;
        t->erase("link");
        s["watch"].erase(topicId);  // a new class has not been watched
        s["revised"].erase("c:" + topicId);
        if (!video.is_object() || old != video["file"]) dropMedia(old);
        changed();
    }

    bool parentStudy(const std::string &op, const json &a) {
        std::string id = word(a, "id", 80), title = word(a, "title", 200);
        if (op == "subject_save") {
            std::string kind = word(a, "kind", 10);
            if (title.empty()) throw Refused{"Give the curriculum a name."};
            if (kind != "academic" && kind != "deeni" && kind != "extra") throw Refused{"Pick academic, deeni or extra-curricular."};
            if (id.empty()) {
                if (std::count_if(s["subjects"].begin(), s["subjects"].end(), [](const json &x) { return !x.contains("builtin"); }) >= 12) throw Refused{"Twelve curriculums of your own at most."};
                s["subjects"].push_back({{"id", "s" + randomHex(4)}, {"title", title}, {"kind", kind}, {"modules", json::array()}, {"chapters", json::array()}});
                made = s["subjects"].back()["id"];
                log("Parent added a curriculum: " + title);
            } else if (json *x = subject(id)) {
                (*x)["title"] = title;
                (*x)["kind"] = kind;
            } else
                throw Refused{"That curriculum is gone."};
            changed();
        } else if (op == "module_save") {
            if (title.empty()) throw Refused{"Give the module a name."};
            if (!id.empty()) {
                json *m = module(id);
                if (!m) throw Refused{"That module is gone."};
                (*m)["title"] = title;
            } else {
                json *x = subject(word(a, "subject", 80));
                if (!x) throw Refused{"That curriculum is gone."};
                if ((*x)["modules"].size() >= 20) throw Refused{"Twenty modules at most."};
                made = "m" + randomHex(4);
                (*x)["modules"].push_back({{"id", made}, {"title", title}});
            }
            changed();
        } else if (op == "chapter_direct") {   // the chapter's own class, note and questions, for a chapter without topics
            json *owner = nullptr, *c = chapter(word(a, "chapter", 80), &owner);
            if (!c) throw Refused{"That chapter is gone."};
            made.clear();
            for (auto &t : (*c)["topics"])
                if (t.value("direct", false)) made = t["id"];
            if (made.empty()) {
                made = "t" + randomHex(6);
                (*c)["topics"].insert((*c)["topics"].begin(), json{{"id", made}, {"title", (*c)["title"]}, {"cards", json::array()}, {"video", nullptr}, {"direct", true}});
            }
            changed();
        } else if (op == "module_delete") {
            json *owner = nullptr;
            if (!module(id, &owner)) throw Refused{"That is already gone."};
            for (auto &c : (*owner)["chapters"])
                if (c.value("module", "") == id) throw Refused{"Remove or move its chapters first."};
            json &list = (*owner)["modules"];
            for (size_t i = 0; i < list.size(); ++i)
                if (list[i]["id"] == id) { list.erase(i); break; }
            changed();
        } else if (op == "subject_delete" || op == "chapter_delete" || op == "topic_delete") {
            std::vector<std::string> topics, files;
            auto collect = [&](json &t) {
                topics.push_back(t["id"]);
                if (t["video"].is_object()) files.push_back(t["video"]["file"]);
            };
            bool found = false;
            auto cutOut = [&](json &list) {
                for (size_t i = 0; i < list.size(); ++i)
                    if (list[i]["id"] == id) { list.erase(i); found = true; return; }
            };
            if (op == "subject_delete") {
                removedSubject(id);
                if (json *x = subject(id)) for (auto &c : (*x)["chapters"]) for (auto &t : c["topics"]) collect(t);
                cutOut(s["subjects"]);
            } else if (op == "chapter_delete") {
                json *owner = nullptr;
                if (json *c = chapter(id, &owner)) { for (auto &t : (*c)["topics"]) collect(t); cutOut((*owner)["chapters"]); }
            } else {
                json *c = nullptr;
                if (json *t = topic(id, &c)) { collect(*t); cutOut((*c)["topics"]); }
            }
            if (!found) throw Refused{"That is already gone."};
            for (auto &t : topics) forgetTopic(t);
            for (auto &f : files) dropMedia(f);
            json keep = json::array();
            for (auto &e : s["exams"]) {
                std::string sub = e["subject"], ch = e["chapter"], tp = e["topic"];
                bool gone = !subject(sub) || (!ch.empty() && !chapter(ch)) || (!tp.empty() && !topic(tp));
                if (gone) dropSitting(e["id"]); else keep.push_back(e);
            }
            s["exams"] = keep;
            changed();
        } else if (op == "chapter_save") {
            if (title.empty()) throw Refused{"Give the chapter a name."};
            if (!id.empty()) {
                json *owner = nullptr, *c = chapter(id, &owner);
                if (!c) throw Refused{"That chapter is gone."};
                (*c)["title"] = title;
                for (auto &t : (*c)["topics"])
                    if (t.value("direct", false)) t["title"] = title;
                const std::string to = word(a, "module", 80);
                json *home = nullptr;
                if (!to.empty()) {
                    if (!module(to, &home) || home != owner) throw Refused{"That module is not in the curriculum."};
                    (*c)["module"] = to;
                }
            } else {
                const std::string to = word(a, "module", 80);
                json *home = nullptr;
                if (!to.empty() && !module(to, &home)) throw Refused{"That module is gone."};
                json *x = home ? home : subject(word(a, "subject", 80));
                if (!x) throw Refused{"That curriculum is gone."};
                if ((*x)["chapters"].size() >= 60) throw Refused{"Sixty chapters at most."};
                made = "h" + randomHex(4);
                (*x)["chapters"].push_back({{"id", made}, {"title", title}, {"module", to}, {"topics", json::array()}});
            }
            changed();
        } else if (op == "topic_save") {
            if (title.empty()) throw Refused{"Give the topic a name."};
            json cards = cleanCards(a.value("cards", json::array()), true);
            if (!id.empty()) {
                json *t = topic(id);
                if (!t) throw Refused{"That topic is gone."};
                if ((*t)["cards"] != cards) s["run"].erase(id);
                (*t)["title"] = title;
                (*t)["cards"] = cards;
            } else {
                json *owner = nullptr, *c = chapter(word(a, "chapter", 80), &owner);
                if (!c) throw Refused{"That chapter is gone."};
                if ((*c)["topics"].size() >= 40) throw Refused{"Forty topics in a chapter at most."};
                id = "t" + randomHex(6);
                (*c)["topics"].push_back({{"id", id}, {"title", title}, {"cards", cards}, {"video", nullptr}});
                message("New in " + (*owner)["title"].get<std::string>() + ": " + title, "notice");
            }
            changed();
            made = id;
        } else if (op == "class_attach") {  // a file the web service has just received
            std::string spool = word(a, "spool", 60), name = word(a, "name", 120), ext;
            for (char c : spool) if (!std::isxdigit((unsigned char)c)) throw Refused{"That upload is not there."};
            std::string topicId = word(a, "topic", 80), app = folderOfTopic(topicId), from;
            if (!spool.empty())
                for (auto &folder : contentApps())
                    if (isFile(MEDIA + "/" + folder + "/.upload/" + spool)) { from = MEDIA + "/" + folder + "/.upload/" + spool; break; }
            if (from.empty()) throw Refused{"That upload is not there."};
            if (app.empty()) { unlink(from.c_str()); throw Refused{"That topic is gone."}; }
            if (contentMissing(MEDIA, app)) throw Refused{"The classes disk is not connected."};
            size_t dot = name.rfind('.');
            if (dot != std::string::npos)
                for (char c : name.substr(dot + 1)) if (std::isalnum((unsigned char)c) && ext.size() < 5) ext += std::tolower((unsigned char)c);
            std::string file = "class-" + randomHex(6) + (ext.empty() ? "" : "." + ext), to = MEDIA + "/" + app + "/videos/" + file;
            if (!storage::moveFile(from, to)) { unlink(from.c_str()); throw Refused{"The computer could not keep that file."}; }
            chmod(to.c_str(), 0644);
            if (lchown(to.c_str(), geteuid(), getegid()) != 0) { unlink(to.c_str()); throw Refused{"The computer could not keep that file."}; }
            setVideo(topicId, {{"file", file}, {"name", name.empty() ? file : name}});
        } else if (op == "class_pick") {  // a file already copied into the classes folder
            std::string file = word(a, "file", 150);
            if (mediaPaths(file).empty()) throw Refused{"That file is not in the classes folder."};
            setVideo(word(a, "topic", 80), {{"file", file}, {"name", file}});
        } else if (op == "class_link") {   // a YouTube video the child may download; an empty address takes it away
            const std::string topicId = word(a, "topic", 80), url = word(a, "url", 200);
            json *t = topic(topicId);
            if (!t) throw Refused{"That topic is gone."};
            if (url.empty()) t->erase("link");
            else {
                if ((*t)["video"].is_object()) throw Refused{"Remove the current class first."};
                const std::string vid = yt::videoId(url);
                if (vid.empty()) throw Refused{"That is not the address of a YouTube video."};
                (*t)["link"] = {{"url", yt::canonical(vid)}, {"vid", vid}};
                downloadError.erase(topicId);
                if (!s["links"].is_array()) s["links"] = json::array();
                prepend(s["links"], {{"topic", topicId}, {"title", (*t)["title"]}, {"url", yt::canonical(vid)}, {"added", (long)nowSec()}, {"downloaded", 0}}, 100);
                message("A class is ready to download: " + (*t)["title"].get<std::string>(), "notice");
                log("Parent added a YouTube class link to " + (*t)["title"].get<std::string>());
            }
            changed();
        } else if (op == "class_remove") {
            if (json *t = topic(word(a, "topic", 80))) t->erase("link");
            setVideo(word(a, "topic", 80), nullptr);
        } else if (op == "exam_save") {
            if (title.empty()) throw Refused{"Give the exam a name."};
            std::string sub = word(a, "subject", 80), ch = word(a, "chapter", 80), tp = word(a, "topic", 80);
            json *x = subject(sub);
            if (!x) throw Refused{"Pick a subject."};
            json *owner = nullptr, *c = nullptr;
            if (!ch.empty() && (!chapter(ch, &owner) || owner != x)) throw Refused{"That chapter is not in the subject."};
            if (!tp.empty() && (!topic(tp, &c) || (*c)["id"] != ch)) throw Refused{"That topic is not in the chapter."};
            json questions = cleanCards(a.value("questions", json::array()), false, 60, true);
            if (questions.empty()) throw Refused{"Add at least one question."};
            json row = {{"title", title}, {"subject", sub}, {"chapter", ch}, {"topic", tp}, {"questions", questions},
                        {"minutes", (int)std::max(0L, std::min(180L, integer(a, "minutes", 0)))},
                        {"tries", (int)std::max(1L, std::min(10L, integer(a, "tries", 1)))}};
            if (id.empty()) {
                if (s["exams"].size() >= 200) throw Refused{"Two hundred tests at most. Remove an old one."};
                row["id"] = "e" + randomHex(5);
                s["exams"].push_back(row);
                message("New exam: " + title, "notice");
            } else {
                json *e = exam(id);
                if (!e) throw Refused{"That exam is gone."};
                row["id"] = id;
                if ((*e)["questions"] != questions) dropSitting(id);
                *e = row;
            }
            changed();
        } else if (op == "exam_delete") {
            json keep = json::array();
            for (auto &e : s["exams"]) if (e["id"] != id) keep.push_back(e);
            s["exams"] = keep;
            dropSitting(id);
            changed();
        } else
            return false;
        return true;
    }
    std::string made;  // id of the topic just written

    json downloadState(const std::string &id) {
        const bool busy = downloading == id;
        return {{"busy", busy}, {"percent", busy ? downloaded : 0}, {"error", downloadError.count(id) ? downloadError[id] : ""}};
    }
    // The child pressed Download. Only the topic is named: the address is the parent's.
    std::pair<std::string, std::string> downloadStart(const std::string &id) {   // the video id and the app's folder
        json *t = topic(id);
        if (!t || !pendingLink(*t)) throw Refused{"There is nothing to download for this topic."};
        if (!downloading.empty()) throw Refused{"Another class is downloading. Wait for it to finish."};
        const std::string app = folderOfTopic(id), vid = yt::videoId((*t)["link"].value("url", ""));
        if (vid.empty()) throw Refused{"That link is not usable. Ask your parent to add it again."};
        if (contentMissing(MEDIA, app)) throw Refused{"The classes disk is not connected. Ask your parent."};
        downloading = id;
        downloaded = 0;
        downloadError.erase(id);
        return {vid, app};
    }
    void downloadDone(const std::string &id, const std::string &app, const yt::Result &got) {
        downloading.clear();
        json *t = topic(id);
        std::string error = got.error;
        if (error.empty() && (!t || !pendingLink(*t))) error = "The parent removed this class.";
        const std::string url = t && t->contains("link") && (*t)["link"].is_object() ? (*t)["link"].value("url", "") : "";
        std::string file, to;
        if (error.empty()) {
            file = "class-" + randomHex(6) + got.file.substr(got.file.rfind('.'));
            to = MEDIA + "/" + app + "/videos/" + file;
            if (contentMissing(MEDIA, app) || !storage::moveFile(got.file, to)) error = "The computer could not keep that file.";
            else if (lchown(to.c_str(), geteuid(), getegid()) != 0 || chmod(to.c_str(), 0644) != 0) { unlink(to.c_str()); error = "The computer could not keep that file."; }
        }
        if (!got.file.empty()) unlink(got.file.c_str());
        if (!error.empty()) {
            downloadError[id] = error;
            log("A class download failed: " + error);
            return;
        }
        const std::string title = got.title.empty() ? std::string((*t)["title"]) : cut(got.title, 120);
        for (auto &l : s["links"])
            if (l.value("topic", "") == id && l.value("url", "") == url) { l["downloaded"] = (long)nowSec(); break; }
        setVideo(id, {{"file", file}, {"name", title}, {"from", url}});
        message("Your class has downloaded: " + title, "info");
        log("Downloaded a class from " + url);
    }

    static json classFiles() {
        std::set<std::string> names;
        std::vector<std::string> folders;
        for (auto &app : contentApps())
            if (!contentMissing(MEDIA, app)) folders.push_back(MEDIA + "/" + app + "/videos");
        if (!OLD_MEDIA.empty()) folders.push_back(OLD_MEDIA);
        for (auto &folder : folders)
            if (DIR *d = opendir(folder.c_str())) {
                while (dirent *e = readdir(d)) {
                    std::string name = e->d_name;
                    if (mediaName(name) && name.rfind(".part") + 5 != name.size() && isFile(folder + "/" + name) && names.size() < 200) names.insert(name);
                }
                closedir(d);
            }
        json out = json::array();
        for (auto &n : names) out.push_back(n);
        return out;
    }

    // ---------- video classes ----------
    static double covered(const json &spans) {
        double total = 0;
        for (auto &x : spans) total += x[1].get<double>() - x[0].get<double>();
        return total;
    }
    static void addSpan(json &spans, double from, double to) {
        std::vector<std::pair<double, double>> all_;
        for (auto &x : spans) all_.push_back({x[0], x[1]});
        all_.push_back({from, to});
        std::sort(all_.begin(), all_.end());
        json out = json::array();
        for (auto &x : all_) {
            if (!out.empty() && x.first <= out.back()[1].get<double>() + 0.6)
                out.back()[1] = std::max(out.back()[1].get<double>(), x.second);
            else
                out.push_back({x.first, x.second});
        }
        while (out.size() > 300) out.erase(out.size() - 1);
        spans = out;
    }
    static int percentOf(const json &w) {
        double d = w.value("duration", 0.0);
        return d > 0 ? std::min(100, (int)(covered(w["spans"]) / d * 100 + 0.5)) : 0;
    }
    json classOpen(const std::string &id, double now) {
        const json &les = lessonRow(id);
        json *t = topic(id);
        if (!t || !(*t)["video"].is_object()) throw Refused{"This topic has no class."};
        const std::string app = folderOfTopic(id);
        const auto found = mediaPaths((*t)["video"]["file"].get<std::string>(), app);
        if (found.empty())
            throw Refused{contentMissing(MEDIA, app) ? "The classes disk is not connected. Ask your parent."
                                                     : "The class video is missing. Ask your parent to add it again."};
        const std::string path = found.front();
        json &w = s["watch"][id];
        if (!w.is_object()) w = {{"spans", json::array()}, {"duration", 0.0}, {"spent", 0.0}, {"done", ""}, {"took", 0.0}, {"at", 0.0}, {"pos", 0.0}};
        watching[id] = now;
        double pos = w.value("pos", 0.0), d = w.value("duration", 0.0);
        if (d > 0 && pos > d - 5) pos = 0;
        return {{"path", path}, {"at", pos}, {"title", les["title"]}, {"percent", percentOf(w)}, {"done", !w["done"].get<std::string>().empty()}};
    }
    // The player says where it is once a second. Only seconds that could really have played since the last word count.
    json classReport(const std::string &id, double from, double to, double duration, double now) {
        if (!s["watch"].contains(id) || !watching.count(id)) throw Refused{"Open the class again."};
        json &w = s["watch"][id];
        double dt = std::max(0.0, std::min(now - watching[id], 5.0));
        watching[id] = now;
        w["spent"] = w["spent"].get<double>() + dt;
        w["at"] = nowSec();
        if (std::isfinite(duration) && duration > 1 && duration < 36000 && w["duration"].get<double>() <= 0) w["duration"] = duration;
        double d = w["duration"];
        if (std::isfinite(from) && std::isfinite(to)) {
            if (to >= 0 && (d <= 0 || to <= d + 1)) w["pos"] = to;
            if (d > 0 && from >= 0 && to > from && to <= d + 1 && to - from <= dt * 1.15 + 0.3) addSpan(w["spans"], from, std::min(to, d));
        }
        dirty = true;
        int gained = 0;
        if (std::isfinite(from) && std::isfinite(to) && from >= 0 && to > from && to - from <= dt * 1.15 + 0.3) active(std::min(to - from, dt), folderOfTopic(id));
        bool done = !w["done"].get<std::string>().empty();
        // watching a finished class through again, on a later day, revises it
        bool revised = false;
        if (done && mayRevise("c:" + id, w["done"].get<std::string>()) && d > 0 && std::isfinite(from) && std::isfinite(to)) {
            json &again = w["again"];
            if (!again.is_array()) again = json::array();
            if (from >= 0 && to > from && to <= d + 1 && to - from <= dt * 1.15 + 0.3) addSpan(again, from, std::min(to, d));
            if (covered(again) >= d - std::max(d * 0.05, std::min(3.0, d * 0.2))) {
                revised = revise("c:" + id, w["done"].get<std::string>());
                w.erase("again");
                if (const json *les = find(all, id)) log("Watched the class again: " + (*les)["title"].get<std::string>());
                save(true);
            }
        }
        // all of it, allowing a few seconds lost at the ends
        if (!done && d > 0 && covered(w["spans"]) >= d - std::max(d * 0.05, std::min(3.0, d * 0.2))) {
            done = true;
            w["done"] = todayDate();
            tally(appOfTopic(id), "classes", 1, id);
            w["took"] = w["spent"];
            const json *les = find(all, id);
            if (les) {
                log("Watched the whole class: " + (*les)["title"].get<std::string>());
                if ((*les)["cards"].empty()) gained = finishLesson(*les, 0)["gained"];  // a class on its own is the whole topic
            }
            save(true);
        }
        json out = {{"percent", percentOf(w)}, {"done", done}, {"gained", gained}};
        if (revised) out["revised"] = revisions("c:" + id);
        return out;
    }

    // ---------- exams ----------
    int taken(const std::string &id) {
        int n = 0;
        for (auto &r : s["results"]) n += r["exam"] == id;
        return std::max(n, num(s["taken"], id));
    }
    json sittingView() {
        json &w = s["sitting"], *e = exam(w["id"]);
        int step = w["step"];
        json q = (*e)["questions"][step];
        q.erase("answer");
        q.erase("why");
        if (w["order"].contains(std::to_string(step))) q["options"] = w["order"][std::to_string(step)];
        double ends = w["ends"];
        return {{"finished", false}, {"id", w["id"]}, {"title", (*e)["title"]}, {"step", step}, {"total", (*e)["questions"].size()},
                {"left", ends > 0 ? (int)std::max(0.0, ends - nowSec()) : -1}, {"card", q}};
    }
    virtual void keepAnswers(const json &) {}   // the answer file of a handed-in test
    static int marksOf(const json &q) { return q.value("marks", 1); }
    // what a test pays, once it is marked: only the first try counts
    void payExam(json &result, json &out) {
        const std::string id = result["exam"], title = result["title"];
        const int score = result["score"], total = result["total"];
        json *e = exam(id), *x = e ? subject((*e)["subject"]) : nullptr;
        int xp = 0;
        json coins = json::object();
        if (result.value("first", false) && total) {
            xp = studyXp((EXAM_XP * score + total / 2) / total);
            if (score * 5 >= total * 4) coins = chest("Exam: " + title, studyCoins({{"s", 2}}));
            if (score * 2 >= total) tally(x ? appFolder((*x)["kind"]) : "academic", "exams", 1, id);
        }
        if (xp) award(xp, "Exam: " + title, x ? appFolder((*x)["kind"]) : "academic");
        out["gained"] = xp;
        out["coins"] = coins;
    }
    json finishExam() {
        json w = s["sitting"];
        s["sitting"] = nullptr;
        json *e = exam(w["id"]);
        if (!e) throw Refused{"That exam is gone."};
        std::string id = w["id"], title = (*e)["title"];
        json answers = json::array();
        int score = 0, i = 0, total = 0, pending = 0;
        for (auto &q : (*e)["questions"]) {
            std::string given = i < (int)w["given"].size() ? w["given"][i].get<std::string>() : "";
            const bool written = q["type"] == "written";
            const int marks = marksOf(q);
            const bool ok = !written && !given.empty() && low(given) == low(q["answer"]);
            total += marks;
            score += ok ? marks : 0;
            json row = {{"q", q["q"]}, {"type", q["type"]}, {"given", given}, {"right", q["answer"]}, {"ok", ok}, {"marks", marks}, {"earned", ok ? marks : 0}};
            if (q.contains("why")) row["why"] = q["why"];
            if (q.contains("options")) row["options"] = q["options"];
            if (written && !given.empty()) { row["earned"] = nullptr; ++pending; }
            answers.push_back(row);
            ++i;
        }
        double end = nowSec(), ends = w["ends"];
        if (ends > 0) end = std::min(end, ends);
        int seconds = (int)std::max(0.0, end - w["started"].get<double>());
        const bool first = taken(id) == 0;
        const int attempt = taken(id) + 1;
        s["taken"][id] = attempt;
        json *x = subject((*e)["subject"]), *c = chapter((*e)["chapter"]);
        json result = {{"id", "r" + randomHex(6)}, {"exam", id}, {"title", title}, {"subject", x ? (*x)["title"] : json("")}, {"chapter", c ? (*c)["title"] : json("")},
                       {"at", (long)nowSec()}, {"score", score}, {"total", total}, {"seconds", seconds}, {"answers", answers}, {"pending", pending}, {"first", first}, {"attempt", attempt}};
        json paid = {{"gained", 0}, {"coins", json::object()}};
        if (!pending) payExam(result, paid);   // with written answers, it is paid when they are marked
        prepend(s["results"], result, 100);
        keepAnswers(result);
        log("Exam finished: " + title + ", " + std::to_string(score) + " of " + std::to_string(total) + (pending ? ", written answers to mark" : ""));
        checkBadges();
        save(true);
        return {{"finished", true}, {"id", id}, {"title", title}, {"score", score}, {"total", total}, {"seconds", seconds}, {"pending", pending},
                {"gained", paid["gained"]}, {"coins", paid["coins"]}};
    }
    // a parent marks one written answer
    void examMark(const std::string &result, int n, int marks) {
        for (auto &r : s["results"]) {
            if (r.value("id", "") != result) continue;
            if (n < 0 || n >= (int)r["answers"].size() || r["answers"][n].value("type", "") != "written") throw Refused{"That answer is not one to mark."};
            json &a = r["answers"][n];
            if (!a["earned"].is_null()) throw Refused{"It is marked already."};
            const int earned = std::max(0, std::min(marks, a["marks"].get<int>()));
            a["earned"] = earned;
            a["ok"] = earned * 2 >= a["marks"].get<int>();
            r["score"] = r["score"].get<int>() + earned;
            r["pending"] = r["pending"].get<int>() - 1;
            if (r["pending"] == 0) {
                json paid;
                payExam(r, paid);
                message("Your test is marked: " + r["title"].get<std::string>() + ", " + std::to_string(r["score"].get<int>()) + " of " + std::to_string(r["total"].get<int>()), "notice");
            }
            keepAnswers(r);
            checkBadges();
            save(true);
            return;
        }
        throw Refused{"That result is gone."};
    }

    // time runs out even if the child closed the window
    void expireExam() {
        if (s["sitting"].is_object() && s["sitting"]["ends"].get<double>() > 0 && nowSec() > s["sitting"]["ends"].get<double>() + 3) finishExam();
    }

    json examStart(const std::string &id) {
        expireExam();
        json *e = exam(id);
        if (!e) throw Refused{"That exam is gone."};
        if (examClosed(*e)) throw Refused{"Your parent has locked this for now."};
        if (s["sitting"].is_object()) {
            if (s["sitting"]["id"] == id) return sittingView();
            json *other = exam(s["sitting"]["id"]);
            if (other) throw Refused{"Finish \"" + (*other)["title"].get<std::string>() + "\" first."};
        }
        if (taken(id) >= (*e)["tries"].get<int>()) throw Refused{"You have used every try for this exam."};
        json order = json::object();
        int n = 0, minutes = (*e)["minutes"];
        for (auto &q : (*e)["questions"]) {
            if (q["type"] == "choice") {
                auto opts = q["options"].get<std::vector<std::string>>();
                order[std::to_string(n)] = RNG.sample(opts, (int)opts.size());
            }
            ++n;
        }
        s["sitting"] = {{"id", id}, {"step", 0}, {"given", json::array()}, {"order", order}, {"started", nowSec()},
                        {"ends", minutes ? nowSec() + minutes * 60 : 0.0}};
        save(true);
        return sittingView();
    }
    json examAnswer(const std::string &id, int step, const std::string &value) {
        if (!s["sitting"].is_object() || s["sitting"]["id"] != id) throw Refused{"Open the exam again."};
        double ends = s["sitting"]["ends"];
        if (ends > 0 && nowSec() > ends + 3) return finishExam();
        if (step != s["sitting"]["step"].get<int>()) return sittingView();
        s["sitting"]["given"].push_back(cut(value, 3000));
        s["sitting"]["step"] = step + 1;
        json *e = exam(id);
        if (!e || step + 1 >= (int)(*e)["questions"].size()) return finishExam();
        dirty = true;
        save(true);
        return sittingView();
    }

    // ---------- what each side is shown ----------
    void studyView(json &v, bool parent) {
        json exams = json::array();
        for (auto &e : s["exams"]) {
            std::string id = e["id"];
            json *x = subject(e["subject"]), *c = chapter(e["chapter"]), *t = topic(e["topic"]);
            int best = -1;
            for (auto &r : s["results"]) if (r["exam"] == id) best = std::max(best, r["score"].get<int>());
            exams.push_back({{"id", id}, {"title", e["title"]}, {"subject", x ? (*x)["title"] : json("")}, {"track", e["subject"]},
                             {"kind", x ? (*x)["kind"] : json("academic")}, {"chapter", c ? (*c)["title"] : json("")}, {"topic", t ? (*t)["title"] : json("")},
                             {"minutes", e["minutes"]}, {"total", e["questions"].size()}, {"left", std::max(0, e["tries"].get<int>() - taken(id))},
                             {"best", best}, {"running", s["sitting"].is_object() && s["sitting"]["id"] == id}, {"closed", examClosed(e)}});
        }
        v["exams"] = exams;
        json scores = json::array();   // what the child got, without the questions, for Screen Time
        for (auto &r : s["results"]) {
            if (scores.size() >= 20) break;
            json *e = exam(r["exam"]), *x = e ? subject((*e)["subject"]) : nullptr;
            scores.push_back({{"title", r["title"]}, {"subject", r["subject"]}, {"kind", x ? (*x)["kind"] : json("academic")},
                              {"score", r["score"]}, {"total", r["total"]}, {"seconds", r["seconds"]}, {"at", r["at"]}, {"pending", r.value("pending", 0)}});
        }
        v["scores"] = scores;
        for (auto &row : v["lessons"]) {
            std::string id = row["id"];
            if (!row.value("video", false)) continue;
            if (row.value("link", false)) row["download"] = downloadState(id);
            row["watched"] = s["watch"].contains(id) ? percentOf(s["watch"][id]) : 0;
            row["class_done"] = s["watch"].contains(id) && !s["watch"][id]["done"].get<std::string>().empty();
            row["class_spent"] = s["watch"].contains(id) ? (int)(s["watch"][id]["spent"].get<double>() / 60) * 60 : 0;   // whole minutes
        }
        if (!parent) return;
        v["subjects"] = s["subjects"];
        v["exam_papers"] = s["exams"];
        v["results"] = s["results"];
        json watch = json::object();
        for (auto &[id, w] : s["watch"].items())
            watch[id] = {{"percent", percentOf(w)}, {"spent", (int)w["spent"].get<double>()}, {"duration", (int)w["duration"].get<double>()},
                         {"done", w["done"]}, {"took", (int)w["took"].get<double>()}};
        v["watch"] = watch;
        v["class_files"] = classFiles();
        v["links"] = s["links"].is_array() ? s["links"] : json::array();
    }
};
