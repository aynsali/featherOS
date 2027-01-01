// The school curriculum: a built-in list of subjects and chapters, the tutorials a parent puts on a chapter, and
// when a chapter counts as done.
//
// A tutorial is kept as a topic record with "tut" set, so it uses the same class download, watch tracking, notes,
// offline checklists and questions as everything else:
//   video, youtube, audio -> "video" or "link"    text -> "note"    todo -> "checks"    quiz -> "cards" + "pass"
// A chapter is done when everything on it is done. A chapter with nothing on it yet can be marked as studied from
// the book; that counts at once unless the parent asks to approve it, and only a few can be marked in a day.
#pragma once
#include "fileformat.hpp"

struct Academic : Apps {
    static constexpr int STUDIED_PER_DAY = 3, TUTORIALS_IN_CHAPTER = 30, QUIZ_PASS = 60;

    // ---------- the built-in curriculum ----------
    static std::string digest(const std::string &text) {   // only to notice that the file was replaced
        unsigned long long h = 1469598103934665603ULL;
        for (unsigned char c : text) h = (h ^ c) * 1099511628211ULL;
        return std::to_string(h);
    }
    static json curriculumFile(const std::string &path, std::string *sum = nullptr) {
        const std::string text = fileText(path);
        if (sum) *sum = digest(text);
        json file = json::parse(text, nullptr, false);
        if (file.is_discarded() || !file.is_object() || !file.contains("id") || !file.contains("subjects") || !file["subjects"].is_array()) return nullptr;
        return file;
    }
    static std::string sayOf(const json &o, const char *k, size_t max = 300) { return o.contains(k) && o[k].is_string() ? cut(o[k].get<std::string>(), max) : ""; }

    // Adds and renames by id. Nothing a parent added or a child did is ever removed: a chapter that has left the
    // file stays if it holds anything. Subjects the parent removed stay removed until they are asked for again.
    int mergeCurriculum(const json &file) {
        const std::string cid = sayOf(file, "id", 60);
        json &state = s["curricula"][cid];
        if (!state.is_object()) state = {{"removed", json::array()}};
        if (!s["subjects"].is_array()) s["subjects"] = json::array();
        int added = 0;
        for (const json &src : file["subjects"]) {
            const std::string name = sayOf(src, "name_en", 70), sid = "c-" + sayOf(src, "id", 70);
            if (name.empty() || sid.size() < 3 || has(state["removed"], sid)) continue;
            json *x = subject(sid);
            if (!x) {
                s["subjects"].push_back({{"id", sid}, {"title", name}, {"kind", "academic"}, {"modules", json::array({{{"id", sid + ".all"}, {"title", "Chapters"}}})},
                                         {"chapters", json::array()}, {"builtin", cid}});
                x = &s["subjects"].back();
            }
            (*x)["title"] = name;
            (*x)["title_bn"] = sayOf(src, "name_bn", 140);
            (*x)["type"] = sayOf(src, "type", 30);
            (*x)["parts"] = json::array();
            if (src.contains("parts"))
                for (const json &p : src["parts"]) (*x)["parts"].push_back({{"id", sayOf(p, "id", 40)}, {"title", sayOf(p, "name_en", 70)}, {"title_bn", sayOf(p, "name_bn", 140)}});
            std::map<std::string, json> old;
            for (json &c : (*x)["chapters"]) old[c["id"].get<std::string>()] = c;
            json next = json::array();
            std::vector<const json *> list;
            if (src.contains("modules")) for (const json &m : src["modules"]) list.push_back(&m);
            std::stable_sort(list.begin(), list.end(), [](const json *a, const json *b) { return a->value("order", 0) < b->value("order", 0); });
            for (const json *m : list) {
                const std::string id = sayOf(*m, "id", 80);
                if (id.empty()) continue;
                json c = old.count(id) ? old[id] : json{{"id", id}, {"topics", json::array()}, {"module", sid + ".all"}};
                added += !old.count(id);
                old.erase(id);
                c["title"] = sayOf(*m, "title_en");
                c["title_bn"] = sayOf(*m, "title_bn");
                c["author_bn"] = sayOf(*m, "author_bn", 100);
                c["part"] = sayOf(*m, "part", 40);
                c["number"] = m->value("number", 0);
                c["builtin"] = true;
                next.push_back(c);
            }
            for (json &c : (*x)["chapters"]) {   // left over: the parent's own, or dropped by a newer file but in use
                const std::string id = c["id"].get<std::string>();
                if (old.count(id) && (!c.value("builtin", false) || !c["topics"].empty() || (s["studied"].is_object() && s["studied"].contains(id)))) next.push_back(c);
            }
            (*x)["chapters"] = next;
        }
        state["edition"] = sayOf(file, "edition", 60);
        state["title"] = sayOf(file, "title_en", 90);
        changed();
        return added;
    }
    std::string curriculumPath;   // the file this laptop ships
    // Once, when Feather first starts with the file; again when the file has been replaced by a corrected one.
    void startCurriculum(const std::string &path) {
        curriculumPath = path;
        std::string sum;
        const json file = curriculumFile(path, &sum);
        if (file.is_null()) return;
        const std::string cid = sayOf(file, "id", 60);
        if (s["curricula"].is_object() && s["curricula"].contains(cid) && s["curricula"][cid].value("sum", "") == sum) return;
        mergeCurriculum(file);
        s["curricula"][cid]["sum"] = sum;
        log("Loaded the curriculum: " + sayOf(file, "title_en", 90));
    }
    void removedSubject(const std::string &id) {
        const json *x = subject(id);
        if (x && x->contains("builtin")) s["curricula"][(*x)["builtin"].get<std::string>()]["removed"].push_back(id);
    }

    // ---------- is a chapter done? ----------
    json academicRules() const {
        json r = {{"per_day", STUDIED_PER_DAY}};
        if (s.contains("academic") && s["academic"].is_object()) r.update(s["academic"]);
        r["approval"] = true;   // it is only a click, so a parent always agrees first
        return r;
    }
    std::string studiedState(const std::string &chapter) const {
        return s.contains("studied") && s["studied"].contains(chapter) ? s["studied"][chapter].value("state", "") : "";
    }
    void chapterView(const json &x, const json &c, json &out) override {
        const std::string id = c["id"];
        for (const char *k : {"title_bn", "author_bn", "part"})
            if (c.contains(k)) out[k] = c[k];
        if (c.contains("number")) out["number"] = c["number"];
        out["heads"] = c.value("heads", json::array());
        const std::string mark = studiedState(id);
        const int total = out["total"], done = out["done"];
        out["studied"] = mark;
        // a lesson added since puts a finished chapter back to where it stood
        const bool complete = total > 0 ? done == total : mark == "done";
        out["complete"] = complete;
        bool gold = complete;
        if (total > 0) {
            for (auto &t : out["topics"]) {
                for (const char *k : {"practice", "video", "note"})
                    if (t.contains(k) && t[k].is_object() && t[k].value("revised", 0) < GOLD) gold = false;
                for (auto &k : t.value("checks", json::array()))
                    if (k.value("revised", 0) < GOLD) gold = false;
            }
        } else {
            gold = gold && revisions("b:" + id) >= GOLD;
            out["revised"] = revisions("b:" + id);
            out["revise_waiting"] = claimState("rb:" + id) == "waiting";
            out["may_revise"] = complete && mayReviseBook(id);
        }
        out["gold"] = gold;
        if (complete && x.contains("builtin") && !s["credit"].contains("m:" + id)) {
            s["credit"]["m:" + id] = {{"app", "academic"}, {"xp", 0}, {"day", todayDate()}};
            if (mark != "done") s["credit"]["m:" + id]["tut"] = true;   // its tutorials already counted as steps
            moment("chapter", "Chapter finished", c.value("title", ""), 2);
            dirty = true;
        }
    }

    void learnView(json &out) override {
        out["academic"]["opened"] = s.value("opened", "");
        out["academic"]["rules"] = academicRules();
    }
    // remembered so that the shelf can offer to carry on
    json chapterOpened(const std::string &id) {
        if (chapter(id) && s.value("opened", "") != id) { s["opened"] = id; dirty = true; }
        return true;
    }

    // a chapter with no tutorial is revised from the book too: one a day, and a parent agrees to each
    bool mayReviseBook(const std::string &id) {
        return studiedState(id) == "done" && claimState("rb:" + id) != "waiting" && mayRevise("b:" + id, s["studied"][id].value("day", std::string("2000-01-01")));
    }
    json chapterRevise(const std::string &id) {
        json *c = chapter(id);
        if (!c) throw Refused{"That chapter is gone."};
        if (closedChapter(*c)) throw Refused{"Your parent has locked this for now."};
        if (claimState("rb:" + id) == "waiting") return {{"waiting", true}};
        if (!mayReviseBook(id)) throw Refused{"One revision a day. Come back tomorrow."};
        return claim("rb:" + id, (*c)["title"].get<std::string>(), "Revised from the book");
    }

    // ---------- the child: "I studied this from the book" ----------
    int marksToday() const {
        int n = 0;
        if (s.contains("studied"))
            for (auto &[id, m] : s["studied"].items()) n += m.value("asked", "") == s["today"].value("date", "-");
        return n;
    }
    json chapterStudied(const std::string &id) {
        json *owner = nullptr, *c = chapter(id, &owner);
        if (!c || !owner->contains("builtin")) throw Refused{"That chapter is gone."};
        if (closedChapter(*c)) throw Refused{"Your parent has locked this for now."};
        for (auto &t : (*c)["topics"])
            if (!t["cards"].empty() || t["video"].is_object() || pendingLink(t) || !noteOf(t).empty() || (t.contains("checks") && !t["checks"].empty()))
                throw Refused{"This chapter has tutorials. Finish those."};
        const std::string mark = studiedState(id);
        if (!mark.empty() && mark != "back") return {{"state", mark}};
        const json rules = academicRules();
        if (marksToday() >= rules["per_day"].get<int>()) throw Refused{"That is enough chapters for one day. Carry on tomorrow."};
        const std::string state = "waiting";
        s["studied"][id] = {{"state", state}, {"asked", todayDate()}, {"day", todayDate()}};
        log(std::string("Marked as studied from the book: ") + (*c)["title"].get<std::string>() + ", waiting for a parent");
        message("Your parent will check: " + (*c)["title"].get<std::string>(), "study");
        rebuild();
        save(true);
        return {{"state", state}};
    }

    // ---------- the parent ----------
    static std::string typeName(const std::string &tut) {
        return tut == "video" ? "Video" : tut == "youtube" ? "YouTube video" : tut == "audio" ? "Audio" : tut == "text" ? "Reading" : tut == "todo" ? "To-do" : "Quiz";
    }
    // makes or changes one tutorial; returns its id
    std::string tutorial(const json &a) {
        const std::string tut = word(a, "tut", 10), id = word(a, "id", 80);
        if (tut != "video" && tut != "youtube" && tut != "audio" && tut != "text" && tut != "todo" && tut != "quiz") throw Refused{"Pick the kind of tutorial."};
        json *c = nullptr, *t = id.empty() ? nullptr : topic(id, &c);
        if (!id.empty() && !t) throw Refused{"That tutorial is gone."};
        if (!t) {
            c = chapter(word(a, "chapter", 80));
            if (!c) throw Refused{"That chapter is gone."};
            if ((*c)["topics"].size() >= TUTORIALS_IN_CHAPTER) throw Refused{"Thirty tutorials in a chapter at most."};
        }
        std::string title = word(a, "title", 200);
        if (title.empty()) title = typeName(tut);
        const std::string head = word(a, "head", 80);
        // everything is checked before anything is kept
        json cards = json::array(), steps = json::array();
        std::string text, url, vid;
        if (tut == "quiz") {
            cards = cleanCards(a.value("cards", json::array()), false);
            if (cards.empty()) throw Refused{"Add at least one question."};
        } else if (tut == "text") {
            text = word(a, "text", 12000);
            if (text.empty()) throw Refused{"Write the text to read."};
        } else if (tut == "todo") {
            if (a.contains("steps") && a["steps"].is_array())
                for (auto &v : a["steps"]) {
                    const std::string step = v.is_string() ? cut(trim(v.get<std::string>()), 360) : "";
                    if (!step.empty()) steps.push_back(step);
                }
            if (steps.empty()) throw Refused{"Write at least one thing to do."};
            if (steps.size() > 12) throw Refused{"Twelve steps at most."};
        } else if (tut == "youtube") {
            url = word(a, "url", 200);
            vid = yt::videoId(url);
            if (vid.empty()) throw Refused{"That is not the address of a YouTube video."};
        }
        if (rehearsal && t && tut == "youtube" && (*t)["video"].is_object() && t->contains("link") && (*t)["link"].value("vid", "") != vid)
            return (*t)["id"];   // trying a file out must not delete the old video
        const bool fresh = !t;
        if (fresh) {
            (*c)["topics"].push_back({{"id", "t" + randomHex(6)}, {"title", title}, {"cards", json::array()}, {"video", nullptr}, {"tut", tut}});
            t = &(*c)["topics"].back();
        } else if (t->value("tut", "") != tut)
            throw Refused{"A tutorial cannot change its kind. Remove it and add another."};
        const std::string key = (*t)["id"];
        (*t)["title"] = title;
        (*t)["head"] = head;
        if (tut == "quiz") {
            if ((*t)["cards"] != cards) s["run"].erase(key);
            (*t)["cards"] = cards;
            (*t)["pass"] = (int)std::max(10L, std::min(100L, integer(a, "pass", QUIZ_PASS)));
        } else if (tut == "text") {
            if (text != noteOf(*t)) { s["notes_read"].erase(key); s["revised"].erase("n:" + key); }
            (*t)["note"] = text;
        } else if (tut == "todo") {
            const bool approve = !a.contains("approve") || truth(a, "approve");
            const int xp = approve ? 20 : 5;   // unchecked work pays little
            if (!t->contains("checks") || (*t)["checks"].empty())
                (*t)["checks"] = json::array({{{"id", "k" + randomHex(5)}, {"title", title}, {"steps", steps}, {"xp", xp}, {"approve", approve}}});
            else {
                json &k = (*t)["checks"][0];
                const std::string kid = k["id"];
                if (k["steps"] != steps && s["checks"].contains(kid) && s["checks"][kid]["state"] != "approved") s["checks"].erase(kid);
                k = {{"id", kid}, {"title", title}, {"steps", steps}, {"xp", xp}, {"approve", approve}};
            }
        } else if (tut == "youtube" && (!t->contains("link") || (*t)["link"].value("vid", "") != vid)) {
            if ((*t)["video"].is_object()) { const std::string old = (*t)["video"]["file"]; (*t)["video"] = nullptr; s["watch"].erase(key); dropMedia(old); }
            (*t)["link"] = {{"url", yt::canonical(vid)}, {"vid", vid}};
            downloadError.erase(key);
            if (!s["links"].is_array()) s["links"] = json::array();
            prepend(s["links"], {{"topic", key}, {"title", title}, {"url", yt::canonical(vid)}, {"added", (long)nowSec()}, {"downloaded", 0}}, 100);
        }
        if (fresh && !rehearsal) message("New in " + (*c)["title"].get<std::string>() + ": " + title, "notice");
        return key;
    }

    // ---------- files: tutorials and tests written as text (see docs/files.md) ----------
    bool rehearsal = false;   // a file is being tried out: everything is put back afterwards
    std::string childName;
    static std::string slug(const std::string &in) {
        std::string out;
        for (unsigned char c : trim(in)) out += c < 128 ? (std::isalnum(c) ? (char)std::tolower(c) : '-') : (char)c;
        return out;
    }
    static bool same(const std::string &a, const std::string &b) { return !a.empty() && slug(a) == slug(b); }
    json *subjectNamed(const std::string &name) {
        for (auto &x : s["subjects"])
            if (x["id"] == name || x["id"] == "c-" + name || same(x["title"], name) || same(x.value("title_bn", ""), name)) return &x;
        return nullptr;
    }
    // by its id, its English or Bangla title, or its number in the subject
    json *chapterNamed(json *x, const std::string &name, json **owner) {
        if (name.empty()) return nullptr;
        if (json *c = chapter(name, owner))
            if (!x || *owner == x) return c;
        if (!x) return nullptr;
        *owner = x;
        for (auto &c : (*x)["chapters"])
            if (same(c["title"], name) || same(c.value("title_bn", ""), name)) return &c;
        const bool number = name.find_first_not_of("0123456789") == std::string::npos;
        if (number)
            for (auto &c : (*x)["chapters"])
                if (c.value("number", 0) == std::atoi(name.c_str()) && c.value("part", "").empty()) return &c;
        return nullptr;
    }
    static json tutorialArgs(const ff::Item &it) {
        json a = {{"tut", it.type}, {"title", it.title}};
        if (it.type == "text") a["text"] = it.text;
        if (it.type == "youtube") a["url"] = it.url;
        if (it.type == "todo") { a["steps"] = it.steps; a["approve"] = it.approve; }
        if (it.type == "quiz") { a["cards"] = it.cards; a["pass"] = it.pass; }
        return a;
    }
    void importTutorials(const ff::Doc &doc, json &out) {
        std::set<std::string> seen;
        for (const ff::Item &it : doc.items) {
            auto bad = [&](const std::string &m) { out["problems"].push_back({{"line", it.line}, {"message", m}}); };
            json *x = it.subject.empty() ? nullptr : subjectNamed(it.subject), *owner = nullptr;
            if (!it.subject.empty() && !x) { bad("There is no subject called \"" + it.subject + "\"."); continue; }
            if (it.chapter.empty()) { bad("Say which chapter: chapter: in the header, or a line  # chapter: ..."); continue; }
            json *c = chapterNamed(x, it.chapter, &owner);
            if (!c) { bad(std::string("No chapter \"") + it.chapter + "\"" + (x ? " in " + (*x)["title"].get<std::string>() : ". Add  subject:  to the header, or use the chapter's id") + "."); continue; }
            const std::string chapterId = (*c)["id"], key = it.id.empty() ? it.type + ":" + slug(it.title) : it.id;
            if (!seen.insert(chapterId + "\n" + key).second) { bad("Two items in this chapter have the same title. Give one of them its own {id: ...}."); continue; }
            json args = tutorialArgs(it);
            args["chapter"] = chapterId;
            bool update = false;
            for (auto &t : (*c)["topics"])
                if (t.value("key", "") == key || (it.id.empty() && !t.contains("key") && t.value("tut", "") == it.type && same(t["title"], it.title))) {
                    args["id"] = t["id"];
                    update = true;
                    break;
                }
            if (!it.head.empty()) {
                json &heads = (*c)["heads"];
                if (!heads.is_array()) heads = json::array();
                std::string id;
                for (auto &h : heads) if (same(h["title"], it.head)) id = h["id"];
                if (id.empty()) { id = "d" + randomHex(5); heads.push_back({{"id", id}, {"title", cut(it.head, 200)}}); }
                args["head"] = id;
            }
            const std::string chapterTitle = (*c)["title"], subjectTitle = (*owner)["title"];
            try {
                const std::string id = tutorial(args);
                if (json *t = topic(id)) (*t)["key"] = key;
                out["rows"].push_back({{"line", it.line}, {"subject", subjectTitle}, {"chapter", chapterTitle}, {"title", it.title}, {"type", it.type},
                                       {"change", update ? "update" : "new"}, {"media", it.file}});
                if (it.type == "quiz") out["rows"].back()["cards"] = it.cards;
                if (!it.file.empty()) out["media"].push_back({{"topic", id}, {"file", it.file}, {"type", it.type}});
            } catch (const Refused &no) {
                bad(no.why);
            }
        }
    }
    void importTest(const ff::Doc &doc, json &out) {
        auto value = [&](const char *k) { auto f = doc.head.find(k); return f == doc.head.end() ? std::string() : f->second; };
        auto bad = [&](const std::string &m) { out["problems"].push_back({{"line", 1}, {"message", m}}); };
        json *x = subjectNamed(value("subject")), *owner = nullptr, *c = nullptr;
        if (!x) return bad("There is no subject called \"" + value("subject") + "\".");
        if (!value("chapter").empty() && !(c = chapterNamed(x, value("chapter"), &owner))) return bad("No chapter \"" + value("chapter") + "\" in that subject.");
        const std::string title = value("title"), key = value("id").empty() ? slug(title) : value("id"), sid = (*x)["id"];
        json args = {{"title", title}, {"subject", sid}, {"chapter", c ? (*c)["id"] : json("")}, {"questions", doc.questions},
                     {"minutes", std::atoi(value("minutes").c_str())}, {"tries", std::max(1, std::atoi(value("tries").c_str()))}};
        bool update = false;
        for (auto &e : s["exams"])
            if (e["subject"] == sid && (e.value("key", "") == key || (value("id").empty() && !e.contains("key") && same(e["title"], title)))) {
                args["id"] = e["id"];
                update = true;
                break;
            }
        const std::string subjectTitle = (*x)["title"], chapterTitle = c ? (*c)["title"].get<std::string>() : "";
        try {
            made.clear();
            parentStudy("exam_save", args);
            const std::string id = update ? args["id"].get<std::string>() : s["exams"].back()["id"].get<std::string>();
            if (json *e = exam(id)) (*e)["key"] = key;
            out["rows"].push_back({{"line", 1}, {"subject", subjectTitle}, {"chapter", chapterTitle}, {"title", title}, {"type", "test"}, {"change", update ? "update" : "new"},
                                   {"questions", doc.questions.size()}, {"media", ""}});
        } catch (const Refused &no) {
            bad(no.why);
        }
    }
    // Reads a file and does what it says on a copy first; nothing is kept unless "apply" and nothing is wrong.
    json fileImport(const std::string &text, bool apply) {
        const ff::Doc doc = ff::read(text);
        json out = {{"kind", doc.kind}, {"problems", json::array()}, {"rows", json::array()}, {"media", json::array()}, {"applied", false}};
        for (const auto &p : doc.problems) out["problems"].push_back({{"line", p.line}, {"message", p.message}});
        if (doc.kind != "tutorials" && doc.kind != "test") return out;
        const json before = s;
        rehearsal = true;
        if (doc.kind == "test") {
            if (doc.problems.empty()) importTest(doc, out);
        } else
            importTutorials(doc, out);
        const bool keep = apply && out["problems"].empty();
        s = before;
        if (!keep) {
            rebuild();
            return out;
        }
        rehearsal = false;   // once more, for real
        out["rows"] = json::array();
        out["media"] = json::array();
        if (doc.kind == "test") importTest(doc, out);
        else importTutorials(doc, out);
        rehearsal = false;
        out["applied"] = true;
        const int n = (int)out["rows"].size();
        if (doc.kind == "tutorials") message(std::to_string(n) + (n == 1 ? " new tutorial is" : " new tutorials are") + " waiting in your subjects", "notice");
        log("Parent added a file of " + std::string(doc.kind == "test" ? "test questions" : "tutorials"));
        changed();
        return out;
    }

    // ----- writing the same format back -----
    static std::string oneLine(std::string v) {
        for (char &c : v) if (c == '\n' || c == '\r') c = ' ';
        return v;
    }
    static std::string below(const std::string &v) {   // further lines of an answer stay inside it
        std::string out;
        for (char c : v) { out += c; if (c == '\n') out += "  "; }
        return out;
    }
    static std::string questionText(const json &q, bool test) {
        const bool written = q["type"] == "written";
        std::string out = (written ? "W: " : "Q: ") + oneLine(q["q"]);
        if (test && q.value("marks", 1) != 1) out += " (marks: " + std::to_string(q.value("marks", 1)) + ")";
        out += "\n";
        if (q["type"] == "choice")
            for (auto &o : q["options"]) out += (o == q["answer"] ? "* " : "- ") + oneLine(o) + "\n";
        else if (q["type"] == "type")
            out += "= " + oneLine(q["answer"]) + "\n";
        else if (!q["answer"].get<std::string>().empty())
            out += "model: " + oneLine(q["answer"]) + "\n";
        if (q.contains("why")) out += "why: " + oneLine(q["why"]) + "\n";
        return out;
    }
    std::string tutorialText(const json &t) {
        const std::string tut = t.value("tut", "");
        if (tut.empty()) return "";
        std::string key = t.value("key", ""), out = "## " + tut + ": " + oneLine(t["title"]);
        if (!key.empty() && key != tut + ":" + slug(t["title"])) out += " {id: " + key + "}";
        out += "\n";
        if (tut == "text") out += noteOf(t) + "\n";
        if (tut == "youtube") out += (t.contains("link") ? (*t.find("link")).value("url", "") : "") + "\n";
        if (tut == "video" || tut == "audio") out += (t["video"].is_object() ? t["video"].value("name", "") : "") + "\n";
        if (tut == "todo" && t.contains("checks") && !t["checks"].empty()) {
            const json &k = t["checks"][0];
            for (auto &step : k["steps"]) out += "- " + oneLine(step) + "\n";
            if (!k.value("approve", true)) out += "approve: no\n";
        }
        if (tut == "quiz") {
            out += "pass: " + std::to_string(t.value("pass", 60)) + "\n\n";
            for (auto &q : t["cards"]) out += questionText(q, false) + "\n";
        }
        return out + "\n";
    }
    json fileExport(const json &a) {
        std::string out;
        if (!word(a, "exam", 80).empty()) {
            json *e = exam(word(a, "exam", 80));
            if (!e) throw Refused{"That test is gone."};
            out = "---\nfeather: test\ntitle: " + oneLine((*e)["title"]) + "\nsubject: " + (*e)["subject"].get<std::string>() + "\n";
            if (!(*e)["chapter"].get<std::string>().empty()) out += "chapter: " + (*e)["chapter"].get<std::string>() + "\n";
            if (e->contains("key")) out += "id: " + (*e)["key"].get<std::string>() + "\n";
            out += "minutes: " + std::to_string((*e)["minutes"].get<int>()) + "\ntries: " + std::to_string((*e)["tries"].get<int>()) + "\n---\n\n";
            for (auto &q : (*e)["questions"]) out += questionText(q, true) + "\n";
            return {{"name", slug((*e)["title"]) + ".md"}, {"text", out}};
        }
        const std::string one = word(a, "chapter", 80);
        json *owner = nullptr, *c = one.empty() ? nullptr : chapter(one, &owner);
        json *x = c ? owner : subject(word(a, "subject", 80));
        if (!x) throw Refused{"Pick a subject or a chapter."};
        out = "---\nfeather: tutorials\nsubject: " + (*x)["id"].get<std::string>() + "\n---\n\n";
        for (auto &ch : (*x)["chapters"]) {
            if (c && ch["id"] != one) continue;
            std::string body, head;
            for (auto &t : ch["topics"]) {
                if (t.value("tut", "").empty()) continue;
                std::string under;
                if (ch.contains("heads")) for (auto &h : ch["heads"]) if (h["id"] == t.value("head", "")) under = h["title"];
                if (under != head) { body += "# topic: " + under + "\n\n"; head = under; }
                body += tutorialText(t);
            }
            if (!body.empty()) out += "# chapter: " + ch["id"].get<std::string>() + "\n\n" + body;
        }
        return {{"name", slug(c ? (*c)["title"] : (*x)["title"]) + "-tutorials.md"}, {"text", out}};
    }
    // an empty file to fill in, with the chapter's id already there
    json fileTemplate(const json &a) {
        const std::string one = word(a, "chapter", 80);
        json *owner = nullptr, *c = one.empty() ? nullptr : chapter(one, &owner);
        json *x = c ? owner : subject(word(a, "subject", 80));
        if (!x) throw Refused{"Pick a subject or a chapter."};
        const std::string sid = (*x)["id"], cid = c ? one : "", title = c ? (*c)["title"].get<std::string>() : (*x)["title"].get<std::string>();
        const std::string where = "subject: " + sid + "\n" + (c ? "chapter: " + cid + "\n" : "");
        if (word(a, "kind", 12) == "test")
            return {{"name", "test-" + slug(title) + ".md"}, {"text", "---\nfeather: test\ntitle: " + oneLine(title) + " test\n" + where + "minutes: 20\ntries: 1\n---\n\n"
                "Q: Write a question with choices here (marks: 1)\n- a wrong choice\n* the right choice\n- another wrong choice\nwhy: one line on why (only you see this)\n\n"
                "Q: A question answered in a word or two\n= the answer\n\nW: A question answered in sentences (marks: 5)\nmodel: what a good answer says (only you see this)\n"}};
        return {{"name", "tutorials-" + slug(title) + ".md"}, {"text", "---\nfeather: tutorials\n" + where + "---\n\n"
            + (c ? "" : "# chapter: put a chapter id or title here\n\n") +
            "## text: A title\nWrite what your child should read.\nMaths goes between dollar signs: $x^2$, $H_2O$, $2H_2 + O_2 -> 2H_2O$\n\n"
            "## youtube: A title\nhttps://youtu.be/XXXXXXXXXXX\n\n## todo: A title\n- first thing to do\n- second thing to do\n\n"
            "## quiz: A title\npass: 60\n\nQ: A question?\n- wrong\n* right\n"}};
    }

    // ---------- answer files: one for every test handed in, kept where only the rules service can read ----------
    void keepAnswers(const json &result) override {
        mkdir((VAR + "/answers").c_str(), 0700);
        json record = result;
        record["child"] = childName;
        char day[16] = "";
        const time_t at = result.value("at", 0L);
        strftime(day, sizeof day, "%Y%m%d", localtime(&at));
        writePrivate(VAR + "/answers/" + day + "-" + result.value("id", "x") + ".json", record);
    }
    static std::vector<std::string> answerFiles() {
        std::vector<std::string> names;
        if (DIR *d = opendir((VAR + "/answers").c_str())) {
            while (dirent *e = readdir(d)) {
                const std::string n = e->d_name;
                if (n.size() > 5 && n.compare(n.size() - 5, 5, ".json") == 0) names.push_back(n);
            }
            closedir(d);
        }
        std::sort(names.rbegin(), names.rend());
        return names;
    }
    json answersList() {
        std::vector<json> rows;
        for (const auto &n : answerFiles()) {
            const json r = json::parse(fileText(VAR + "/answers/" + n), nullptr, false);
            if (r.is_discarded()) continue;
            rows.push_back({{"file", n}, {"id", r["id"]}, {"title", r["title"]}, {"subject", r["subject"]}, {"chapter", r.value("chapter", "")}, {"at", r["at"]},
                            {"score", r["score"]}, {"total", r["total"]}, {"seconds", r["seconds"]}, {"pending", r.value("pending", 0)}, {"attempt", r.value("attempt", 1)}});
            if (rows.size() >= 300) break;
        }
        std::stable_sort(rows.begin(), rows.end(), [](const json &a, const json &b) { return a["at"].get<long>() > b["at"].get<long>(); });
        return rows;
    }
    static std::string answerText(const json &r, bool full) {
        char when[40] = "";
        const time_t at = r.value("at", 0L);
        strftime(when, sizeof when, "%Y-%m-%d %H:%M", localtime(&at));
        const int seconds = r.value("seconds", 0), pending = r.value("pending", 0);
        std::string out = "---\nfeather: answers\ntest: " + oneLine(r["title"]) + "\nsubject: " + oneLine(r["subject"]) + "\n";
        if (!r.value("chapter", "").empty()) out += "chapter: " + oneLine(r["chapter"]) + "\n";
        out += "child: " + oneLine(r.value("child", "")) + "\ndate: " + when + "\ntime taken: " + std::to_string(seconds / 60) + " min " + std::to_string(seconds % 60) + " s\n";
        out += "attempt: " + std::to_string(r.value("attempt", 1)) + "\nscore: " + std::to_string(r.value("score", 0)) + " of " + std::to_string(r.value("total", 0))
             + (pending ? " (" + std::to_string(pending) + " written answers wait for your marks)" : "") + "\n---\n\n";
        int n = 0;
        for (auto &a : r["answers"]) {
            ++n;
            const std::string type = a.value("type", "type"), given = a.value("given", "");
            const bool waiting = a.contains("earned") && a["earned"].is_null();
            const std::string marks = waiting ? "waiting for marks" : std::to_string(a.value("earned", a.value("ok", false) ? 1 : 0)) + " of " + std::to_string(a.value("marks", 1));
            const std::string mark = given.empty() ? "not answered" : type == "written" ? (waiting ? "written" : "marked") : a.value("ok", false) ? "correct" : "wrong";
            if (!full) {
                out += "Q" + std::to_string(n) + ": " + below(given.empty() ? "(no answer)" : given) + "  [" + mark + ", " + marks + "]\n";
                continue;
            }
            out += "Q" + std::to_string(n) + ": " + below(a["q"]) + "\n";
            if (a.contains("options")) for (auto &o : a["options"]) out += (o == a["right"] ? "* " : "- ") + oneLine(o) + "\n";
            out += "answered: " + below(given.empty() ? "(no answer)" : given) + "\n";
            if (type == "written") { if (!a.value("right", "").empty()) out += "model: " + below(a["right"]) + "\n"; }
            else out += "right answer: " + oneLine(a["right"]) + "\n";
            out += "result: " + mark + ", " + marks + "\n";
            if (a.contains("why")) out += "why: " + oneLine(a["why"]) + "\n";
            out += "\n";
        }
        return out;
    }
    json answersFile(const json &a) {
        std::set<std::string> wanted;
        if (a.contains("files") && a["files"].is_array()) for (auto &f : a["files"]) if (f.is_string()) wanted.insert(f.get<std::string>());
        const bool full = truth(a, "full");
        std::string text, name;
        for (const auto &n : answerFiles()) {   // only names that are really there
            if (!wanted.count(n)) continue;
            const json r = json::parse(fileText(VAR + "/answers/" + n), nullptr, false);
            if (r.is_discarded()) continue;
            if (!text.empty()) text += "\n\n";
            text += answerText(r, full);
            name = name.empty() ? slug(r["title"]) + (full ? "-questions-and-answers.md" : "-answers.md") : (full ? "questions-and-answers.md" : "answers.md");
            if (text.size() > 4000000) break;
        }
        if (text.empty()) throw Refused{"Pick at least one."};
        return {{"name", name}, {"text", text}};
    }
    // what the parent's dashboard asks for and gets back
    bool parentFiles(const std::string &op, const json &a, json &out) {
        if (op == "file_check" || op == "file_apply") {
            const std::string text = a.contains("text") && a["text"].is_string() ? a["text"].get<std::string>() : "";
            if (text.size() > 100000) throw Refused{"A file can be up to 100 KB. Split it into two."};
            out = fileImport(text, op == "file_apply");
        } else if (op == "file_template") out = fileTemplate(a);
        else if (op == "file_export") out = fileExport(a);
        else if (op == "answers_list") out = answersList();
        else if (op == "answers_file") out = answersFile(a);
        else if (op == "exam_mark") {
            examMark(word(a, "result", 40), (int)integer(a, "n", -1), (int)integer(a, "marks", 0));
            out = answersList();
        } else
            return false;
        return true;
    }

    bool parentAcademic(const std::string &op, const json &a) {
        if (op == "curriculum_add") {   // load it again: brings back removed subjects and picks up a corrected file
            std::string sum;
            const json file = curriculumFile(curriculumPath, &sum);
            if (file.is_null()) throw Refused{"This computer has no curriculum file."};
            const std::string cid = sayOf(file, "id", 60);
            s["curricula"][cid]["removed"] = json::array();
            mergeCurriculum(file);
            s["curricula"][cid]["sum"] = sum;
            log("Parent loaded the curriculum again");
        } else if (op == "tutorial_save") {
            made = tutorial(a);
            changed();
        } else if (op == "tutorial_many") {
            if (!a.contains("items") || !a["items"].is_array() || a["items"].empty() || a["items"].size() > 20) throw Refused{"Add between one and twenty at a time."};
            const json keep = s["subjects"];
            int n = 0;
            try {
                for (json item : a["items"]) {
                    ++n;
                    item["chapter"] = a.value("chapter", "");
                    item.erase("id");
                    tutorial(item);
                }
            } catch (const Refused &no) {
                s["subjects"] = keep;   // all or none
                throw Refused{"Number " + std::to_string(n) + ": " + no.why};
            }
            changed();
        } else if (op == "tutorial_move") {
            json *c = nullptr;
            if (!topic(word(a, "id", 80), &c)) throw Refused{"That tutorial is gone."};
            json &list = (*c)["topics"];
            const long by = integer(a, "by", 0);
            for (size_t i = 0; i < list.size(); ++i)
                if (list[i]["id"] == word(a, "id", 80)) {
                    const long j = (long)i + (by < 0 ? -1 : 1);
                    if (j >= 0 && j < (long)list.size()) std::swap(list[i], list[j]);
                    break;
                }
            changed();
        } else if (op == "head_save") {   // an optional topic heading inside a chapter
            const std::string title = word(a, "title", 200), id = word(a, "id", 80);
            json *c = chapter(word(a, "chapter", 80));
            if (!c) throw Refused{"That chapter is gone."};
            if (title.empty()) throw Refused{"Give the topic a name."};
            json &heads = (*c)["heads"];
            if (!heads.is_array()) heads = json::array();
            if (id.empty()) {
                if (heads.size() >= 20) throw Refused{"Twenty topics in a chapter at most."};
                made = "d" + randomHex(5);
                heads.push_back({{"id", made}, {"title", title}});
            } else
                for (auto &h : heads) if (h["id"] == id) h["title"] = title;
            changed();
        } else if (op == "head_delete") {
            json *c = chapter(word(a, "chapter", 80));
            if (!c) throw Refused{"That chapter is gone."};
            const std::string id = word(a, "id", 80);
            json keep = json::array();
            for (auto &h : (*c)["heads"]) if (h["id"] != id) keep.push_back(h);
            (*c)["heads"] = keep;
            for (auto &t : (*c)["topics"]) if (t.value("head", "") == id) t["head"] = "";
            changed();
        } else if (op == "studied_review") {
            const std::string id = word(a, "chapter", 80);
            json *c = chapter(id);
            if (!c || studiedState(id) != "waiting") throw Refused{"That one is not waiting for you."};
            const bool yes = truth(a, "approve");
            s["studied"][id]["state"] = yes ? "done" : "back";
            if (yes) s["studied"][id]["day"] = todayDate();
            message((yes ? "Your parent approved: " : "Study this once more: ") + (*c)["title"].get<std::string>(), "notice");
            changed();
        } else if (op == "academic_save") {
            json r = academicRules();
            if (a.contains("per_day")) r["per_day"] = (int)std::max(0L, std::min(20L, integer(a, "per_day", STUDIED_PER_DAY)));
            s["academic"] = r;
            log("Parent changed the rule for chapters studied from the book");
            dirty = true;
        } else
            return false;
        return true;
    }
};
