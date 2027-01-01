// The file format for tutorials and tests (docs/files.md): plain text, made to be written by hand or by an AI.
// Reading it only builds a list of what it holds and what is wrong with it, line by line; nothing is kept here.
#pragma once

namespace ff {

struct Problem { int line; std::string message; };
struct Item {
    int line = 0;
    std::string subject, chapter, head, type, title, id, text, url, file;
    std::vector<std::string> steps;
    json cards = json::array();
    bool approve = true;
    int pass = 60;
};
struct Doc {
    std::string kind;               // "tutorials" or "test"
    std::map<std::string, std::string> head;
    std::vector<Item> items;        // tutorials
    json questions = json::array(); // a test's
    std::vector<Problem> problems;
};

inline std::string low(std::string s) {
    for (char &c : s) c = std::tolower((unsigned char)c);
    return s;
}

// Inside $...$ only, so that code and prices are never touched: x^2 and H_2O get small figures, -> an arrow.
inline std::string maths(const std::string &in) {
    static const std::map<char, const char *> up = {{'0', "⁰"}, {'1', "¹"}, {'2', "²"}, {'3', "³"}, {'4', "⁴"}, {'5', "⁵"}, {'6', "⁶"}, {'7', "⁷"}, {'8', "⁸"}, {'9', "⁹"}, {'+', "⁺"}, {'-', "⁻"}, {'n', "ⁿ"}};
    static const std::map<char, const char *> down = {{'0', "₀"}, {'1', "₁"}, {'2', "₂"}, {'3', "₃"}, {'4', "₄"}, {'5', "₅"}, {'6', "₆"}, {'7', "₇"}, {'8', "₈"}, {'9', "₉"}, {'+', "₊"}, {'-', "₋"}};
    static const std::vector<std::pair<std::string, std::string>> words = {{"<=>", "⇌"}, {"->", "→"}, {"<=", "≤"}, {">=", "≥"}, {"!=", "≠"}, {"+-", "±"},
        {"\\times", "×"}, {"\\div", "÷"}, {"\\sqrt", "√"}, {"\\pi", "π"}, {"\\theta", "θ"}, {"\\Delta", "Δ"}, {"\\lambda", "λ"}, {"\\mu", "μ"}, {"\\Omega", "Ω"}, {"\\degree", "°"}, {"\\infty", "∞"}};
    std::string out;
    size_t at = 0;
    while (at < in.size()) {
        const size_t open = in.find('$', at), shut = open == std::string::npos ? std::string::npos : in.find('$', open + 1);
        if (shut == std::string::npos) { out += in.substr(at); break; }
        out += in.substr(at, open - at);
        std::string m = in.substr(open + 1, shut - open - 1);
        for (auto &[from, to] : words)
            for (size_t p = 0; (p = m.find(from, p)) != std::string::npos; p += to.size()) m.replace(p, from.size(), to);
        std::string done;
        for (size_t i = 0; i < m.size(); ++i) {
            if ((m[i] == '^' || m[i] == '_') && i + 1 < m.size()) {
                const auto &table = m[i] == '^' ? up : down;
                const bool braced = m[i + 1] == '{';
                size_t j = i + 1 + braced;
                std::string small;
                while (j < m.size() && table.count(m[j])) { small += table.at(m[j]); ++j; if (!braced && !std::isdigit((unsigned char)m[j - 1]) && m[j - 1] != '+' && m[j - 1] != '-') break; }
                if (!small.empty() && (!braced || (j < m.size() && m[j] == '}'))) { done += small; i = j + braced - 1; continue; }
            }
            done += m[i];
        }
        out += done;
        at = shut + 1;
    }
    return out;
}

// "key: value" or "" when the line is not one with that key
inline bool field(const std::string &line, const char *key, std::string &value) {
    const std::string k = std::string(key) + ":";
    if (low(line.substr(0, k.size())) != k) return false;
    value = trim(line.substr(k.size()));
    return true;
}

// One question as it is being read.
struct Ask {
    int line = 0, marks = 1, right = 0;
    bool written = false;
    std::string q, answer, why, model;
    std::vector<std::string> options;
    std::string *more = nullptr;   // what a following plain line continues
};

inline void finish(Ask &a, json &into, Doc &doc, bool test) {
    if (!a.line) return;
    const int line = a.line;
    auto bad = [&](const std::string &m) { doc.problems.push_back({line, m}); };
    json card;
    if (trim(a.q).empty()) bad("The question is empty.");
    else if (a.written) {
        if (!test) bad("A written question (W:) belongs in a test, not in a quiz.");
        card = {{"type", "written"}, {"q", maths(trim(a.q))}, {"answer", maths(trim(a.model))}};
    } else if (!a.options.empty()) {
        if (a.options.size() < 2 || a.options.size() > 6) bad("Give 2 to 6 choices.");
        if (a.right != 1) bad(a.right ? "Mark only one choice with *." : "Mark the right choice with * instead of -.");
        json options = json::array();
        for (auto &o : a.options) options.push_back(maths(o));
        card = {{"type", "choice"}, {"q", maths(trim(a.q))}, {"options", options}, {"answer", maths(a.answer)}};
    } else if (!a.answer.empty())
        card = {{"type", "type"}, {"q", maths(trim(a.q))}, {"answer", maths(a.answer)}};
    else
        bad("Give choices (lines starting - and *) or the answer (a line starting =).");
    if (!card.is_null()) {
        if (!a.why.empty()) card["why"] = maths(trim(a.why));
        if (test) card["marks"] = a.marks;
        into.push_back(card);
    }
    a = Ask{};
}

// A line inside a quiz or a test. False when it means nothing there.
inline bool questionLine(const std::string &raw, const std::string &line, int at, Ask &a, json &into, Doc &doc, bool test) {
    std::string v;
    const bool q = line.rfind("Q:", 0) == 0, w = line.rfind("W:", 0) == 0, s = line.rfind("S:", 0) == 0;
    if (q || w || s) {
        finish(a, into, doc, test);
        a.line = at;
        a.written = w;
        a.q = trim(line.substr(2));
        a.more = &a.q;
        // "(marks: 5)" at the end of the question
        const size_t open = a.q.rfind("(marks:");
        if (open != std::string::npos && a.q.back() == ')') {
            a.marks = std::max(1, std::min(100, std::atoi(a.q.c_str() + open + 7)));
            a.q = trim(a.q.substr(0, open));
        }
        return true;
    }
    if (!a.line) return line.empty();
    if (line.rfind("- ", 0) == 0 || line.rfind("* ", 0) == 0) {
        a.options.push_back(trim(line.substr(2)));
        if (line[0] == '*') { a.answer = a.options.back(); ++a.right; }
        a.more = nullptr;
    } else if (line.rfind("= ", 0) == 0) {
        a.answer = trim(line.substr(2));
        a.more = nullptr;
    } else if (field(line, "why", v)) { a.why = v; a.more = &a.why; }
    else if (field(line, "model", v)) { a.model = v; a.more = &a.model; }
    else if (field(line, "marks", v)) { a.marks = std::max(1, std::min(100, std::atoi(v.c_str()))); a.more = nullptr; }
    else if (a.more) *a.more += (a.more->empty() ? "" : "\n") + (line.empty() ? "" : raw);
    else if (!line.empty()) return false;
    return true;
}

inline Doc read(const std::string &text) {
    Doc doc;
    std::vector<std::string> lines;
    std::istringstream in(text.rfind("\xEF\xBB\xBF", 0) == 0 ? text.substr(3) : text);
    for (std::string l; std::getline(in, l);) {
        if (!l.empty() && l.back() == '\r') l.pop_back();
        lines.push_back(l);
    }
    size_t i = 0;
    while (i < lines.size() && trim(lines[i]).empty()) ++i;
    if (i >= lines.size() || trim(lines[i]) != "---") { doc.problems.push_back({(int)i + 1, "The file starts with a header between two lines of ---."}); return doc; }
    for (++i; i < lines.size() && trim(lines[i]) != "---"; ++i) {
        const std::string l = trim(lines[i]);
        const size_t colon = l.find(':');
        if (l.empty()) continue;
        if (colon == std::string::npos) { doc.problems.push_back({(int)i + 1, "A header line reads like  name: value"}); continue; }
        doc.head[low(trim(l.substr(0, colon)))] = trim(l.substr(colon + 1));
    }
    if (i >= lines.size()) { doc.problems.push_back({(int)i, "The header is not closed with ---."}); return doc; }
    doc.kind = low(doc.head["feather"]);
    if (doc.kind == "tutorial") doc.kind = "tutorials";
    if (doc.kind != "tutorials" && doc.kind != "test") { doc.problems.push_back({1, "The header needs  feather: tutorials  or  feather: test"}); return doc; }
    const bool test = doc.kind == "test";

    std::string chapter = doc.head["chapter"], head;
    Item item;
    Ask ask;
    bool open = false, fenced = false, skipping = false;   // skipping: inside an item already reported
    auto close = [&] {
        if (!open) return;
        if (item.type == "quiz") finish(ask, item.cards, doc, false);
        item.text = maths(trim(item.text));
        auto bad = [&](const char *m) { doc.problems.push_back({item.line, m}); };
        if (item.type == "text" && item.text.empty()) bad("There is nothing to read here.");
        if (item.type == "youtube" && item.url.empty()) bad("Put the YouTube address on its own line.");
        if ((item.type == "video" || item.type == "audio") && item.file.empty()) bad("Name the file on its own line.");
        if (item.type == "todo" && item.steps.empty()) bad("Write the things to do, one per line, starting with -");
        if (item.type == "todo" && item.steps.size() > 12) bad("Twelve steps at most.");
        if (item.type == "quiz" && item.cards.empty()) bad("A quiz needs at least one question.");
        if (item.type == "quiz" && item.cards.size() > 20) bad("Twenty questions at most in a quiz; use a test for more.");
        if (item.text.size() > 12000) bad("This reading is too long (about 12,000 English or 4,000 Bangla letters at most). Split it in two.");
        doc.items.push_back(item);
        open = false;
    };
    for (++i; i < lines.size(); ++i) {
        const std::string &raw = lines[i], line = trim(raw);
        const int at = (int)i + 1;
        std::string v;
        const bool reading = open && item.type == "text";
        if (line.rfind("```", 0) == 0) fenced = !fenced;
        if (!fenced && line.rfind("# ", 0) == 0) {
            close();
            if (field(trim(line.substr(2)), "chapter", v)) { chapter = v; head.clear(); }
            else if (field(trim(line.substr(2)), "topic", v)) head = v;
            else doc.problems.push_back({at, "A line starting # names a chapter or a topic:  # chapter: physics.force"});
            continue;
        }
        if (!fenced && line.rfind("## ", 0) == 0 && !test) {
            close();
            item = Item{};
            item.line = at;
            std::string rest = trim(line.substr(3));
            const size_t colon = rest.find(':');
            item.type = low(trim(colon == std::string::npos ? rest : rest.substr(0, colon)));
            rest = colon == std::string::npos ? "" : trim(rest.substr(colon + 1));
            const size_t brace = rest.rfind("{id:");
            if (brace != std::string::npos && rest.back() == '}') {
                item.id = trim(rest.substr(brace + 4, rest.size() - brace - 5));
                rest = trim(rest.substr(0, brace));
            }
            item.title = rest;
            item.chapter = chapter;
            item.head = head;
            item.subject = doc.head["subject"];
            static const std::set<std::string> kinds = {"text", "youtube", "video", "audio", "todo", "quiz"};
            skipping = !kinds.count(item.type);
            if (skipping) { doc.problems.push_back({at, "Unknown kind. Use text, youtube, video, audio, todo or quiz."}); continue; }
            if (item.title.empty()) doc.problems.push_back({at, "Give it a title:  ## " + item.type + ": A title"});
            if (item.title.size() > 200) doc.problems.push_back({at, "That title is too long."});
            open = true;
            continue;
        }
        if (test) {
            if (!questionLine(raw, line, at, ask, doc.questions, doc, true)) doc.problems.push_back({at, "Not understood. A question starts with Q: (or W: for a written one)."});
            continue;
        }
        if (!open) {
            if (!line.empty() && !skipping) doc.problems.push_back({at, "Text before the first item. An item starts like  ## text: A title"});
            continue;
        }
        if (reading) item.text += raw + "\n";
        else if (item.type == "quiz") {
            if (field(line, "pass", v)) item.pass = std::max(10, std::min(100, std::atoi(v.c_str())));
            else if (!questionLine(raw, line, at, ask, item.cards, doc, false)) doc.problems.push_back({at, "Not understood in a quiz. A question starts with Q:"});
        } else if (line.empty())
            continue;
        else if (item.type == "todo") {
            if (line.rfind("- ", 0) == 0) item.steps.push_back(maths(trim(line.substr(2))));
            else if (field(line, "approve", v)) item.approve = !(low(v) == "no" || low(v) == "false");
            else doc.problems.push_back({at, "A step starts with -"});
        } else if (item.type == "youtube" && item.url.empty()) item.url = line;
        else if ((item.type == "video" || item.type == "audio") && item.file.empty()) {
            if (line.find('/') != std::string::npos || line.find('\\') != std::string::npos) doc.problems.push_back({at, "Only the file's name, without folders."});
            item.file = line;
        } else
            doc.problems.push_back({at, "Not understood here."});
    }
    close();
    if (test) {
        finish(ask, doc.questions, doc, true);
        if (doc.head["title"].empty()) doc.problems.push_back({1, "A test needs  title:  in its header."});
        if (doc.head["subject"].empty()) doc.problems.push_back({1, "A test needs  subject:  in its header."});
        if (doc.questions.empty() && doc.problems.empty()) doc.problems.push_back({1, "There are no questions in this test."});
        if (doc.questions.size() > 60) doc.problems.push_back({1, "Sixty questions at most in one test."});
    } else if (doc.items.empty() && doc.problems.empty())
        doc.problems.push_back({1, "There is nothing in this file."});
    return doc;
}

}  // namespace ff
