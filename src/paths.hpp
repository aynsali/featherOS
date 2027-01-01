// The Python and Linux paths: lessons kept as files under data/paths, and the judging of the two card
// types they add. "code" is a program checked against tests; "term" is commands in the practice terminal.
// The running happens in the child's session; what is right is decided here.
#pragma once
#include "common.hpp"
#include <algorithm>
#include <cctype>
#include <cstring>
#include <map>
#include <nlohmann/json.hpp>

namespace paths {
using json = nlohmann::json;

inline std::string root() {
    return (testMode() ? envOr("FEATHER_SHARE", "/usr/share/feather") : std::string("/usr/share/feather")) + "/data/paths";
}
inline json read(const std::string &file) {
    json v = json::parse(fileText(root() + "/" + file), nullptr, false);
    return v.is_discarded() ? json() : v;
}

// every lesson of both paths in running order, with the names of its module and chapter
inline json lessons() {
    json out = json::array();
    for (const char *track : {"python", "linux"}) {
        const json list = read(std::string(track) + "/lessons.json"), plan = read(std::string(track) + "/curriculum.json");
        if (!list.is_array() || !plan.is_object()) continue;
        // a lesson names its module by id and its chapter by title
        std::map<std::string, std::string> titles, chapters;
        for (auto &m : plan.value("modules", json::array())) {
            titles[m.value("id", "")] = m.value("title", "");
            for (auto &c : m.value("chapters", json::array())) chapters[m.value("id", "") + "/" + c.value("title", "")] = c.value("id", "");
        }
        for (json l : list) {
            if (!l.is_object() || !l.contains("id") || !l.contains("cards") || l["cards"].empty()) continue;
            l["step"] = l.value("kind", "lesson");   // "kind" means something else on a lesson row
            l.erase("kind");
            const std::string module = l.value("module", ""), chapter = l.value("chapter", "");
            l["module_id"] = module;
            l["module"] = titles[module];
            l["chapter_id"] = chapters[module + "/" + chapter];
            out.push_back(l);
        }
    }
    return out;
}

// what the screen is given: nothing that gives the answer away
inline json shown(json c) {
    for (const char *k : {"answer", "why", "accept", "solution", "after", "setup"}) c.erase(k);
    if (c.value("type", "") == "term") c.erase("check");
    if (c.contains("tests") && c["tests"].is_array() && !c["tests"].empty()) {
        json first = json::object();   // one test as an example
        for (const char *k : {"run", "want", "in", "out", "args"})
            if (c["tests"][0].contains(k)) first[k] = c["tests"][0][k];
        c["tests"] = json::array({first});
    }
    return c;
}

inline std::string tidy(const std::string &s) {
    std::string out, line;
    for (char ch : s + "\n") {
        if (ch == '\r') continue;
        if (ch != '\n') { line += ch; continue; }
        while (!line.empty() && std::isspace((unsigned char)line.back())) line.pop_back();
        out += line + "\n";
        line.clear();
    }
    size_t a = out.find_first_not_of('\n'), b = out.find_last_not_of('\n');
    return a == std::string::npos ? "" : out.substr(a, b - a + 1);
}

// the names and signs of a Python program; what is in comments and text does not count
inline void words(const std::string &s, std::vector<std::string> &out, int depth = 0) {
    static const char *const SIGNS[] = {"**=", "//=", ">>=", "<<=", "...", "==", "!=", "<=", ">=", "->", ":=", "+=", "-=", "*=", "/=", "%=",
                                        "&=", "|=", "^=", "**", "//", "<<", ">>"};
    auto name = [](unsigned char c) { return std::isalnum(c) || c == '_' || c >= 0x80; };
    for (size_t i = 0; i < s.size();) {
        const char c = s[i];
        std::string prefix;
        if (std::isspace((unsigned char)c)) { ++i; continue; }
        if (c == '#') { while (i < s.size() && s[i] != '\n') ++i; continue; }
        if (name(c)) {
            size_t j = i;
            while (j < s.size() && name(s[j])) ++j;
            const std::string word = s.substr(i, j - i);
            std::string low = word;
            for (char &x : low) x = std::tolower((unsigned char)x);
            const bool opens = j < s.size() && (s[j] == '"' || s[j] == '\'') &&
                               (low == "r" || low == "b" || low == "f" || low == "u" || low == "rb" || low == "br" || low == "fr" || low == "rf");
            i = j;
            if (!opens) { out.push_back(word); continue; }
            prefix = low;
        }
        if (s[i] == '"' || s[i] == '\'') {
            const std::string q = i + 2 < s.size() && s[i + 1] == s[i] && s[i + 2] == s[i] ? std::string(3, s[i]) : std::string(1, s[i]);
            size_t j = i + q.size();
            while (j < s.size() && s.compare(j, q.size(), q) != 0) j += s[j] == '\\' ? 2 : 1;
            const std::string body = s.substr(i + q.size(), std::min(j, s.size()) - i - q.size());
            i = std::min(s.size(), j + q.size());
            if (prefix.find('f') != std::string::npos && depth < 3)   // the code inside { } of an f-string does count
                for (size_t k = 0; k < body.size(); ++k) {
                    if (body[k] != '{') continue;
                    if (k + 1 < body.size() && body[k + 1] == '{') { ++k; continue; }
                    size_t end = k + 1;
                    for (int open = 1; end < body.size(); ++end) {
                        if (body[end] == '{') ++open;
                        if (body[end] == '}' && --open == 0) break;
                    }
                    words(body.substr(k + 1, end - k - 1), out, depth + 1);
                    k = end;
                }
            continue;
        }
        std::string sign(1, s[i]);
        for (const char *x : SIGNS)
            if (s.compare(i, std::strlen(x), x) == 0) { sign = x; break; }
        out.push_back(sign);
        i += sign.size();
    }
}

// "" when the program uses what it must and nothing it must not, else what to tell the child
inline std::string blocked(const json &card, const std::string &source) {
    std::vector<std::string> have;
    std::string bare;
    const bool bash = card.value("lang", "") == "bash";
    if (bash) {
        for (auto &l : lines(source))
            if (trim(l).rfind("#", 0) != 0) bare += l + "\n";
    } else
        words(source, have);
    auto uses = [&](const std::string &x) {
        return bash ? bare.find(x) != std::string::npos : std::find(have.begin(), have.end(), x) != have.end();
    };
    for (auto &x : card.value("need", json::array()))
        if (!uses(x.get<std::string>())) return "Use " + x.get<std::string>() + " in your program.";
    for (auto &x : card.value("ban", json::array()))
        if (uses(x.get<std::string>())) return "Do it without " + x.get<std::string>() + ".";
    return "";
}

// what the runner needs to try a program: the inputs, never the right answers
inline json job(const json &card) {
    json j = {{"check", card.value("lang", "") == "bash" ? "bash" : card.value("check", "print")},
              {"files", card.value("files", json::object())}, {"after", card.value("after", "")},
              {"world", card.value("world", "empty")}, {"setup", card.value("setup", "")}, {"tests", json::array()}};
    for (auto &t : card.value("tests", json::array())) {
        json one = json::object();
        for (const char *k : {"run", "in", "args", "setup", "check"})
            if (t.contains(k)) one[k] = t[k];
        j["tests"].push_back(one);
    }
    return j;
}

// {"right": bool, "fail": {n, call, got, want}} for what the runner saw, test by test
inline json judge(const json &card, const json &results) {
    const json tests = card.value("tests", json::array());
    const bool bash = card.value("lang", "") == "bash", value = !bash && card.value("check", "") == "value";
    for (size_t n = 0; n < tests.size(); ++n) {
        const json &t = tests[n];
        const json got = results.is_array() && n < results.size() && results[n].is_object() ? results[n] : json::object();
        const std::string out = got.contains("out") && got["out"].is_string() ? got["out"].get<std::string>() : "";
        const int code = got.contains("code") && got["code"].is_number() ? got["code"].get<int>() : 1;
        bool ok = !got.empty();
        std::string want;
        if (value) {
            want = t.value("want", "");
            ok = ok && code == 0 && out == want;
        } else {
            if (t.contains("out")) want = t["out"].get<std::string>(), ok = ok && tidy(out) == tidy(want);
            if (!bash) ok = ok && code == 0;
            if (t.contains("exit")) ok = ok && code == t["exit"].get<int>();
            if (t.contains("check")) ok = ok && got.contains("check") && got["check"] == 0;
        }
        if (ok) continue;
        json fail = {{"n", n + 1}, {"got", out.substr(0, 600)}, {"want", want.substr(0, 600)}};
        if (t.contains("args")) fail["args"] = t["args"];
        if (t.contains("run")) fail["call"] = t["run"];
        else if (t.contains("in")) fail["call"] = t["in"];
        return {{"right", false}, {"fail", fail}};
    }
    return {{"right", !tests.empty()}};
}
}
