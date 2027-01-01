// Lessons, levels, fresh puzzles and the game rules (hearts, stars, battles, code trials, quests, medals).
// Everything here runs inside the root daemon, so answers never reach the child's session.
#pragma once
#include "common.hpp"
#include "content_json.hpp"
#include "packages.hpp"
#include "paths.hpp"
#include <cmath>
#include <ctime>
#include <map>
#include <nlohmann/json.hpp>
#include <openssl/rand.h>
#include <random>
#include <set>

using json = nlohmann::json;
struct Refused { std::string why; };

inline const json CONTENT = json::parse(CONTENT_JSON);
constexpr int HEARTS = 3, TRIES = 3, MAXLV = 100, GOAL_XP = 30;

inline double nowSec() {
    return std::chrono::duration<double>(std::chrono::system_clock::now().time_since_epoch()).count();
}
inline std::tm localNow(int daysAgo = 0) {
    std::time_t t = std::time(nullptr);
    std::tm tm{};
    localtime_r(&t, &tm);
    if (daysAgo) { tm.tm_mday -= daysAgo; tm.tm_hour = 12; std::mktime(&tm); }
    return tm;
}
inline std::string dayString(int daysAgo = 0) {
    std::tm tm = localNow(daysAgo);
    char b[16];
    std::strftime(b, sizeof b, "%Y-%m-%d", &tm);
    return b;
}
inline std::string randomHex(int bytes) {
    std::vector<unsigned char> raw(bytes);
    RAND_bytes(raw.data(), bytes);
    static const char *H = "0123456789abcdef";
    std::string s;
    for (unsigned char c : raw) { s += H[c >> 4]; s += H[c & 15]; }
    return s;
}

// ---------- randomness from the operating system ----------
struct Rng {
    std::random_device dev;
    int range(int a, int b) { return std::uniform_int_distribution<int>(a, b)(dev); }
    int below(int n) { return range(0, n - 1); }
    double unit() { return std::uniform_real_distribution<double>(0, 1)(dev); }
    template <class T> T pick(const std::vector<T> &v) { return v[below((int)v.size())]; }
    template <class T> std::vector<T> sample(std::vector<T> v, int k) {
        for (int i = 0; i < k; ++i) std::swap(v[i], v[range(i, (int)v.size() - 1)]);
        v.resize(k);
        return v;
    }
};
inline Rng RNG;

inline std::string S(int n) { return std::to_string(n); }
inline std::string join(const std::vector<std::string> &v, const std::string &sep) {
    std::string out;
    for (size_t i = 0; i < v.size(); ++i) out += (i ? sep : "") + v[i];
    return out;
}
// The text Python's repr() would give, for the few kinds of value the trials use.
inline std::string pyrepr(const json &v) {
    if (v.is_boolean()) return v.get<bool>() ? "True" : "False";
    if (v.is_string()) return "'" + v.get<std::string>() + "'";
    if (v.is_array()) {
        std::vector<std::string> parts;
        for (auto &x : v) parts.push_back(pyrepr(x));
        return "[" + join(parts, ", ") + "]";
    }
    return v.dump();
}
inline std::string norm(const std::string &value) {
    std::istringstream in(value);
    std::string word, out;
    while (in >> word) out += (out.empty() ? "" : " ") + word;
    return out;
}

// ---------- puzzles: answers are worked out here; nothing is executed ----------
namespace puzzles {
const char *const SHOW = "What does this print?";
inline std::vector<std::string> words() { return CONTENT["words"].get<std::vector<std::string>>(); }
inline json card(const std::string &q, const std::string &code, const std::string &answer) {
    return {{"type", "type"}, {"q", q}, {"code", code}, {"answer", answer}};
}
inline json make(const std::string &kind, bool hard) {
    const std::string show = SHOW;
    Rng &r = RNG;
    if (kind == "print") {
        auto w = r.sample(words(), 2);
        int f = r.below(3);
        const char *op[] = {"+ \" \" +", "+ \"-\" +", "+"}, *mid[] = {" ", "-", ""};
        return card(show, "a = \"" + w[0] + "\"\nb = \"" + w[1] + "\"\nprint(a " + op[f] + " b)", w[0] + mid[f] + w[1]);
    }
    if (kind == "math") {
        int a = r.range(3, hard ? 30 : 12), b = r.range(2, 9), c = r.range(2, 9), form = r.below(hard ? 4 : 2);
        if (form == 0) return card(show, "print(" + S(a) + " + " + S(b) + " * " + S(c) + ")", S(a + b * c));
        if (form == 1) return card(show, "print((" + S(a) + " + " + S(b) + ") * " + S(c) + ")", S((a + b) * c));
        int n = r.range(20, 90);
        if (form == 2) return card(show + " // divides and drops the rest.", "print(" + S(n) + " // " + S(b) + " + " + S(n) + " % " + S(c) + ")", S(n / b + n % c));
        return card(show, "print(" + S(a) + " * " + S(b) + " - " + S(c) + " * " + S(b) + ")", S(a * b - c * b));
    }
    if (kind == "vars") {
        int a = r.range(2, 15), b = r.range(2, 15), k = r.range(2, 4);
        if (!hard) return card(show, "x = " + S(a) + "\ny = " + S(b) + "\nx = x + y\nprint(x * " + S(k) + ")", S((a + b) * k));
        int x = a + b, y = a;
        return card(show, "x = " + S(a) + "\ny = " + S(b) + "\nx = x + y\ny = x - y\nx = x - y * " + S(k) + "\nprint(x + y)", S(x - y * k + y));
    }
    if (kind == "str") {
        std::string w = r.pick(words()), head = "w = \"" + w + "\"\n";
        int n = r.range(2, 4), form = r.below(3), len = (int)w.size();
        if (form == 0) return card(show, head + "print(len(w) * " + S(n) + ")", S(len * n));
        if (form == 1) {
            int i = r.range(1, len - 2);
            return card(show, head + "print(w[0] + w[" + S(i) + "] + w[-1])", std::string() + w[0] + w[i] + w.back());
        }
        if (hard) {
            int a = r.range(0, 2), b = r.range(3, 5);
            return card(show, head + "print(w[" + S(a) + ":" + S(b) + "] + str(len(w)))", w.substr(a, b - a) + S(len));
        }
        return card(show, head + "print(w[0] * " + S(n) + ")", std::string(n, w[0]));
    }
    if (kind == "if") {
        int score = r.range(1, 99), top = r.range(60, 85), mid = r.range(20, 55);
        if (r.unit() < 0.3) score = r.below(2) ? top : mid;  // the edges are where the thinking is
        bool ge = r.below(2);
        std::string op = ge ? ">=" : ">";
        auto passes = [&](int t) { return ge ? score >= t : score > t; };
        std::string code = "score = " + S(score) + "\nif score " + op + " " + S(top) + ":\n    print(\"gold\")\nelif score " + op + " " + S(mid) +
                           ":\n    print(\"silver\")\nelse:\n    print(\"again\")";
        return card(show, code, passes(top) ? "gold" : passes(mid) ? "silver" : "again");
    }
    if (kind == "list") {
        std::vector<int> pool;
        for (int i = 2; i < 30; ++i) pool.push_back(i);
        auto nums = r.sample(pool, hard ? 5 : 4);
        std::string text = "nums = " + pyrepr(json(nums)) + "\n";
        int form = r.below(hard ? 4 : 2);
        if (form == 0) { int i = r.below(3); return card(show, text + "print(nums[" + S(i) + "] + nums[-1])", S(nums[i] + nums.back())); }
        if (form == 1) { int x = r.range(2, 9); return card(show, text + "nums.append(" + S(x) + ")\nprint(len(nums) + nums[-1])", S((int)nums.size() + 1 + x)); }
        auto sorted = nums;
        std::sort(sorted.begin(), sorted.end());
        if (form == 2) return card(show, text + "nums.sort()\nprint(nums[1])", S(sorted[1]));
        return card(show, text + "print(max(nums) - min(nums))", S(sorted.back() - sorted.front()));
    }
    if (kind == "loop") {
        int a = r.range(0, 3), b = r.range(5, 8), k = r.range(1, 3), total = 0;
        if (!hard) {
            for (int i = a; i < b; ++i) total += i;
            return card(show, "total = 0\nfor i in range(" + S(a) + ", " + S(b) + "):\n    total = total + i\nprint(total)", S(total));
        }
        for (int i = a; i < b + 2; ++i) total = i % 2 == 0 ? total + i * k : total - 1;
        return card(show, "total = 0\nfor i in range(" + S(a) + ", " + S(b + 2) + "):\n    if i % 2 == 0:\n        total = total + i * " + S(k) +
                              "\n    else:\n        total = total - 1\nprint(total)", S(total));
    }
    if (kind == "while") {
        int n = r.range(40, 400), d = r.below(2) ? 2 : 3, m = n, steps = 0;
        while (m > 1) { m /= d; ++steps; }
        return card(show, "n = " + S(n) + "\nsteps = 0\nwhile n > 1:\n    n = n // " + S(d) + "\n    steps = steps + 1\nprint(steps)", S(steps));
    }
    if (kind == "nested") {
        int a = r.range(3, 5), b = r.range(4, 6), count = 0;
        for (int i = 0; i < a; ++i) for (int j = i; j < b; ++j) ++count;
        return card(show, "count = 0\nfor i in range(" + S(a) + "):\n    for j in range(i, " + S(b) + "):\n        count = count + 1\nprint(count)", S(count));
    }
    if (kind == "func") {
        int k = r.range(2, 4), m = r.range(1, 9), n = r.range(1, 6);
        auto f = [&](int x) { return x * k + m; };
        std::string def = "def f(x):\n    return x * " + S(k) + " + " + S(m) + "\n\n";
        if (!hard) return card(show, def + "print(f(" + S(n) + "))", S(f(n)));
        int j = r.range(1, 9);
        return card(show, def + "def g(x):\n    return f(x) - " + S(j) + "\n\nprint(g(f(" + S(n) + ")))", S(f(f(n)) - j));
    }
    if (kind == "slice") {
        std::string w = r.pick(words()), head = "w = \"" + w + "\"\n", out;
        int form = r.below(3);
        if (form == 0) return card(show, head + "print(w[::-1])", std::string(w.rbegin(), w.rend()));
        if (form == 1) {
            for (size_t i = 0; i < w.size(); i += 2) out += w[i];
            return card(show, head + "print(w[::2])", out);
        }
        return card(show, head + "print(w[-3:] + w[:2])", w.substr(w.size() - 3) + w.substr(0, 2));
    }
    if (kind == "cmd") {
        std::string name = r.pick<std::string>({"notes", "plan", "poem", "list", "diary"}) + ".txt";
        std::string other = r.pick<std::string>({"old", "new", "copy", "safe"}) + ".txt";
        std::string folder = r.pick<std::string>({"art", "maths", "songs", "trip"});
        switch (r.below(6)) {
        case 0: return card("Type the command that makes a folder called " + folder + ".", "", "mkdir " + folder);
        case 1: return card("Type the command that renames " + name + " to " + other + ".", "", "mv " + name + " " + other);
        case 2: return card("Type the command that copies " + name + " to " + other + ".", "", "cp " + name + " " + other);
        case 3: return card("Type the command that deletes the file " + name + ".", "", "rm " + name);
        case 4: return card("Type the command that makes an empty file called " + other + ".", "", "touch " + other);
        default: return card("Type the command that moves " + name + " into the folder " + folder + ".", "", "mv " + name + " " + folder);
        }
    }
    if (kind == "path") {
        auto folders = CONTENT["folders"].get<std::vector<std::string>>();
        std::vector<std::string> here = {"home", "you", r.pick(folders)}, steps;
        std::string start = "/" + join(here, "/");
        for (int i = 0; i < (hard ? 4 : 2); ++i) {
            std::string step = r.pick(folders);
            if (here.size() > 2 && r.below(2)) step = "..";  // the same as Python: count of "/" in the path above 2
            steps.push_back("cd " + step);
            if (step == "..") here.pop_back(); else here.push_back(step);
        }
        return card("You are in " + start + ". After these commands, what does pwd show?", join(steps, "\n"), "/" + join(here, "/"));
    }
    // files
    auto names = r.sample(std::vector<std::string>{"a.txt", "b.txt", "c.txt", "d.txt", "e.txt", "f.txt", "g.txt"}, 7);
    std::set<std::string> have(names.begin(), names.begin() + 3);
    std::vector<std::string> cmds = {"touch " + names[0] + " " + names[1] + " " + names[2], "mv " + names[0] + " " + names[3]};
    have.erase(names[0]); have.insert(names[3]);
    cmds.push_back("rm " + names[1]); have.erase(names[1]);
    if (hard) {
        cmds.push_back("cp " + names[2] + " " + names[4]); have.insert(names[4]);
        cmds.push_back("mv " + names[3] + " " + names[5]); have.erase(names[3]); have.insert(names[5]);
    }
    return card("The folder starts empty. What does ls show at the end? Type the names with spaces between.", join(cmds, "\n"),
                join(std::vector<std::string>(have.begin(), have.end()), " "));
}
}  // namespace puzzles

// ---------- levels and lookups ----------
inline int xpAt(int n) { return 100 * (n - 1) + 15 * (n - 1) * (n - 2); }
inline int levelOf(int xp) { int n = 1; while (n < MAXLV && xp >= xpAt(n + 1)) ++n; return n; }
inline json levelCoins(int lv) { return lv % 5 == 0 ? json{{"g", 3}, {"s", 5}} : json{{"s", 5}}; }
inline const json *find(const json &list, const std::string &id) {
    for (auto &x : list) if (x.value("id", "") == id) return &x;
    return nullptr;
}
// The apps that are installed as packages, their lessons, and every app that keeps a streak and XP of its own.
struct Catalog {
    std::vector<Package> packages;
    json lessons;                    // Python and Linux, then each package's
    std::vector<std::string> apps;   // the three core apps, then each learning package
    std::string signature;
};
inline Catalog loadCatalog() {
    Catalog c;
    const std::string root = appsRoot();
    c.signature = packageSignature(root);
    c.packages = scanPackages(root);
    c.lessons = paths::lessons();   // the Python and Linux paths, from their files
    if (c.lessons.empty()) c.lessons = CONTENT["lessons"];
    c.apps = {"academic", "ilm", "build"};
    for (auto &p : c.packages)
        if (p.type == "learning") {
            c.apps.push_back(p.id);
            for (auto &l : p.lessons) c.lessons.push_back(l);
        }
    return c;
}
inline Catalog &catalog() {
    static Catalog c = loadCatalog();
    return c;
}
inline const json &lessons() { return catalog().lessons; }
inline const std::vector<std::string> &appIds() { return catalog().apps; }
inline const json &bosses() { return CONTENT["bosses"]; }
inline const json &trialList() { return CONTENT["trials"]; }

// ---------- code trials: the child writes solve(x); the inputs are new every try ----------
namespace trials {
inline json make(const std::string &id) {
    Rng &r = RNG;
    auto w = puzzles::words();
    if (id == "double") return r.range(2, 900);
    if (id == "evens") { json a = json::array(); for (int i = r.range(4, 9); i > 0; --i) a.push_back(r.range(1, 60)); return a; }
    if (id == "vowels") return r.pick(w) + r.pick(w);
    if (id == "fizz") { int base[] = {3, 5, 15}; return base[r.below(3)] * r.range(1, 20) + (r.below(3) == 2 ? 1 : 0); }
    if (id == "backwards") return join(r.sample(w, r.range(3, 5)), " ");
    if (id == "second") { std::vector<int> pool; for (int i = 1; i < 500; ++i) pool.push_back(i); return r.sample(pool, r.range(4, 8)); }
    if (id == "palindrome") return r.pick<std::string>({"level", "radar", "noon", "civic", "kayak", r.pick(w), r.pick(w) + "r"});
    return r.range(8, 25);  // fib
}
inline json solve(const std::string &id, const json &in) {
    if (id == "double") return in.get<int>() * 2;
    if (id == "evens") { int t = 0; for (int x : in) if (x % 2 == 0) t += x; return t; }
    if (id == "vowels") { int n = 0; for (char c : in.get<std::string>()) n += std::strchr("aeiou", c) != nullptr; return n; }
    if (id == "fizz") { int n = in; return n % 15 == 0 ? "FizzBuzz" : n % 3 == 0 ? "Fizz" : n % 5 == 0 ? "Buzz" : S(n); }
    if (id == "backwards") {
        std::istringstream s(in.get<std::string>());
        std::vector<std::string> v;
        for (std::string x; s >> x;) v.push_back(x);
        std::reverse(v.begin(), v.end());
        return join(v, " ");
    }
    if (id == "second") { auto a = in.get<std::vector<int>>(); std::sort(a.begin(), a.end()); return a[a.size() - 2]; }
    if (id == "palindrome") { std::string s = in; return s == std::string(s.rbegin(), s.rend()); }
    long a = 0, b = 1;
    for (int i = 0, n = in; i < n; ++i) { long c = a + b; a = b; b = c; }
    return a;
}
}  // namespace trials

// ---------- the game ----------
struct Game {
    json s;  // everything saved in state.json
    bool dirty = false;
    json trialPending;
    json all = lessons();  // every lesson: the built-in ones, then the parent's topics
    virtual void rebuild() {}
    // which learning app a topic or an exam's subject belongs to; the study layers above know
    virtual std::string appOfTopic(const std::string &id) {
        for (auto &l : lessons())
            if (l["id"] == id) return l.value("app", "build");
        return "build";
    }
    virtual bool closed(const std::string &) { return false; }   // locked by the parent
    virtual void settle() {}   // quests, rank, badges and goals; the layer above knows them
    virtual void active(double, const std::string &) {}   // seconds of real study, for the boost and the growth curve
    virtual bool boosting() const { return false; }
    int studyXp(int xp) const { return boosting() ? xp * 2 : xp; }   // only what study itself earns is ever doubled
    json studyCoins(json coins) const {
        if (boosting())
            for (auto &[k, v] : coins.items()) v = v.get<int>() * 2;
        return coins;
    }
    virtual void ledgerAdd(const std::string &, int, const json &) {}   // XP and coins as they are earned, for the history
    virtual void gained(int before, int after) {   // XP went from one total to another
        for (int lv = levelOf(before) + 1; lv <= levelOf(after); ++lv) s["ready"].push_back({{"why", "Level " + S(lv) + " reached"}, {"c", levelCoins(lv)}});
    }
    virtual int screenReward(int) { return 0; }   // adds screen time now, as much as today can take: the minutes added

    virtual void log(const std::string &text) = 0;
    virtual void message(const std::string &text, const std::string &kind = "parent") = 0;
    virtual void save(bool force = false) = 0;
    virtual void streakCheck() {}   // ends a streak that has a day missing
    virtual void streakGap(const std::string &, const std::string &) {}   // a held day was sent back after all
    virtual ~Game() = default;

    static int num(const json &o, const std::string &k) { return o.is_object() && o.contains(k) ? o[k].get<int>() : 0; }
    json &today() { return s["today"]; }
    std::string todayDate() { return s["today"].value("date", ""); }
    static bool has(const json &list, const std::string &v) { return std::find(list.begin(), list.end(), v) != list.end(); }

    // ---------- coins ----------
    double multiplier() {
        int n = s["streak"].value("count", 0);
        return n >= 14 ? 1.5 : n >= 7 ? 1.25 : n >= 3 ? 1.1 : 1.0;
    }
    // Coins wait in the chest until the child claims them.
    json chest(const std::string &why, json coins, bool boost = true) {
        if (boost)
            for (auto &[k, v] : coins.items()) v = (int)(v.get<int>() * multiplier() + 0.5);
        ledgerAdd(why, 0, coins);
        json &ready = s["ready"];
        ready.push_back({{"why", why}, {"c", coins}});
        while (ready.size() > 60) ready.erase(0);
        dirty = true;
        return coins;
    }
    // ---------- moments worth a cheer ----------
    // Queued and saved, so each is shown once, even after a restart. Strength 1 is a banner, 2 a card, 3 the whole screen.
    void moment(const std::string &kind, const std::string &title, const std::string &line, int strength, int art = 0) {
        json &q = s["moments"];
        if (!q.is_array()) q = json::array();
        if (kind == "level" || kind == "boost" || kind == "rank")   // only the newest of these is worth showing
            for (auto it = q.begin(); it != q.end();) it = (*it)["kind"] == kind ? q.erase(it) : it + 1;
        q.push_back({{"id", randomHex(5)}, {"kind", kind}, {"title", title}, {"line", line}, {"strength", strength}, {"art", art}});
        while (q.size() > 30) q.erase(0);
        dirty = true;
    }

    // ---------- the four game chests ----------
    // wood: today's quests, silver: the week's quests, gold: moving up a league, gem: the season's goal. Earned, never bought.
    // What is inside each is the parent's to set; a chest keeps what it held when it was earned.
    json chestInside() const {
        auto row = [](int g, int sil, int b, int xp) { return json{{"g", g}, {"s", sil}, {"b", b}, {"xp", xp}, {"pass", 0}}; };
        json all = {{"wood", row(2, 6, 20, 30)}, {"silver", row(6, 15, 40, 120)}, {"gold", row(12, 30, 60, 250)}, {"gem", row(40, 80, 100, 800)}};
        if (s.contains("chest_inside") && s["chest_inside"].is_object())
            for (auto &[tier, held] : all.items())
                if (s["chest_inside"].contains(tier))
                    for (auto &[k, v] : held.items()) v = s["chest_inside"][tier].value(k, v.get<int>());
        return all;
    }
    void tierChest(const std::string &tier, const std::string &why) {
        const json in = chestInside()[tier];
        json &list = s["chests"];
        if (!list.is_array()) list = json::array();
        list.push_back({{"id", randomHex(5)}, {"tier", tier}, {"why", why}, {"c", {{"g", in["g"]}, {"s", in["s"]}, {"b", in["b"]}}}, {"xp", in["xp"]}, {"pass", in["pass"]}});
        while (list.size() > 200) list.erase(0);
        dirty = true;
    }
    // What was done, by day and app, kept four months: quests, the weekly rank and the streak calendar are read from it.
    void tally(const std::string &app, const std::string &metric, int n = 1, const std::string &once = "") {
        if (app.empty()) return;
        json &day = s["tally"][todayDate()];
        if (!day.is_object()) day = json::object();
        if (!once.empty()) {   // the same lesson twice in a day counts once
            json &seen = day["seen"];
            if (!seen.is_array()) seen = json::array();
            const std::string key = metric + ":" + once;
            if (has(seen, key)) return;
            seen.push_back(key);
        }
        auto bump = [&](const std::string &who, const std::string &what, int by) {
            json &row = s["life"][who];
            if (!row.is_object()) row = json::object();
            row[what] = row.value(what, 0) + by;
        };
        if (!day.contains(app)) {
            bool first = true;
            for (auto &other : appIds()) first &= !day.contains(other);
            if (first) bump("any", "days", 1);
            bump(app, "days", 1);
            day[app] = json::object();
        }
        day[app][metric] = day[app].value(metric, 0) + n;
        bump(app, metric, n);
        while (s["tally"].size() > 124) s["tally"].erase(s["tally"].begin());
        dirty = true;
        settle();
    }
    void answered(bool right, const std::string &app) {
        if (!right) { s["combo"] = 0; return; }
        s["combo"] = s["combo"].get<int>() + 1;
        s["stats"]["correct"] = num(s["stats"], "correct") + 1;
        if (s["combo"].get<int>() % 10 == 0) chest(S(s["combo"]) + " right in a row", {{"b", 5}});
        tally(app, "correct");
    }
    int builtDone() {
        int n = 0;
        for (auto &x : lessons()) n += !x.contains("app") && s["done"].contains(x["id"].get<std::string>());
        return n;
    }
    bool trackDone(const std::string &track) {
        for (auto &x : lessons()) if (x["track"] == track && !s["done"].contains(x["id"].get<std::string>())) return false;
        return true;
    }
    void checkBadges() {
        int lv = levelOf(s["xp"]), three = 0, streak = s["streak"].value("count", 0);
        size_t core = 0;   // the all-stars medal is about Python and Linux, as before
        for (auto &x : lessons())
            if (!x.contains("app")) ++core, three += num(s["stars"], x["id"]) == 3;
        bool allTrials = true;
        for (auto &t : trialList()) allTrials &= s["trials"].contains(t["id"].get<std::string>());
        std::map<std::string, bool> earned = {
            {"first", s["done"].size() >= 1}, {"pypath", trackDone("Python")}, {"lxpath", trackDone("Linux")},
            {"sharp", num(s["stats"], "flawless") >= 5}, {"flawless", three >= (int)core},
            {"trials", allTrials}, {"brain", num(s["stats"], "correct") >= 100}, {"week", streak >= 7}, {"month", streak >= 30},
            {"lv5", lv >= 5}, {"lv10", lv >= 10}, {"lv25", lv >= 25}};
        for (auto &b : bosses()) earned[b["id"]] = s["bosses"].contains(b["id"].get<std::string>());
        for (auto &b : CONTENT["badges"]) {
            std::string id = b[0], title = b[1];
            if (!earned[id] || s["badges"].contains(id)) continue;
            s["badges"][id] = todayDate();
            bool start = true;
            for (char &c : title) { c = start ? std::toupper((unsigned char)c) : std::tolower((unsigned char)c); start = !std::isalpha((unsigned char)c); }
            chest("Medal: " + title, b[4], false);
            message("New medal: " + title, "reward");
        }
    }
    void streakGift() {
        int n = s["streak"]["count"];
        const std::map<int, json> gifts = {{3, {{"s", 3}}}, {7, {{"g", 1}}}, {14, {{"g", 3}}}, {30, {{"g", 8}}}};
        if (gifts.count(n)) chest(S(n) + " day streak", gifts.at(n), false);
    }
    // Each learning app keeps its own streak. The one global streak is built from the three: a day counts
    // when any one of them has something new finished. Chores and quests alone keep neither.
    // "creditDay" is set while a parent approves something the child did earlier: it counts for that day.
    std::string creditDay;
    void studied(const std::string &app) {
        const std::string day = creditDay.empty() ? todayDate() : creditDay;
        auto count = [&](json &row) {
            json &days = row["days"];
            if (!days.is_array()) days = json::array();
            if (row["last"] == day || has(days, day)) return false;
            row["count"] = row["count"].get<int>() + 1;
            if (row["last"].get<std::string>() < day) row["last"] = day;
            days.push_back(day);
            while (days.size() > 31) days.erase(days.begin());
            dirty = true;
            return true;
        };
        json &own = s["streaks"][app];
        if (!own.is_object()) own = {{"count", 0}, {"last", ""}};
        count(own);
        if (count(s["streak"])) streakGift();
    }
    int streakOf(const std::string &app) { return s["streaks"].contains(app) ? s["streaks"][app].value("count", 0) : 0; }
    void award(int xp, const std::string &why, const std::string &app = "") {
        int before = s["xp"], after = before + xp;
        s["xp"] = after;
        today()["xp"] = num(today(), "xp") + xp;
        for (int m = before / 50 + 1; m <= after / 50; ++m) s["ready"].push_back({{"why", S(m * 50) + " XP reached"}, {"c", {{"b", 10}}}});
        gained(before, after);
        ledgerAdd(why, xp, json());
        log("+" + S(xp) + " XP: " + why);
        if (!app.empty()) {
            studied(app);
            tally(app, "xp", xp);
        }
        if (!today().value("rings_bonus", false) && num(today(), "lessons") && today().value("read", false) && num(today(), "xp") >= GOAL_XP) {
            today()["rings_bonus"] = true;
            award(10, "All three rings closed");
        }
        checkBadges();
        dirty = true;
    }

    // ---------- revisions ----------
    // A finished step really done again, on a later day, is a revision: one a day at most, two in all.
    // It turns the step gold on the path. It pays nothing by itself, so there is nothing to farm.
    static constexpr int GOLD = 2;   // revisions that turn a finished step gold
    int revisions(const std::string &key) { return s["revised"].contains(key) ? s["revised"][key].value("n", 0) : 0; }
    bool mayRevise(const std::string &key, const std::string &doneDay) {
        if (doneDay.empty() || doneDay == todayDate() || revisions(key) >= GOLD) return false;
        return !s["revised"].contains(key) || s["revised"][key].value("day", "") != todayDate();
    }
    bool revise(const std::string &key, const std::string &doneDay) {
        if (!mayRevise(key, doneDay)) return false;
        s["revised"][key] = {{"n", revisions(key) + 1}, {"day", todayDate()}};
        dirty = true;
        return true;
    }

    // ---------- lessons: three hearts, up to three stars ----------
    const json &lessonRow(const std::string &id) {
        const json *les = find(all, id);
        if (!les) throw Refused{"No such lesson."};
        if (closed(id)) throw Refused{"Your parent has locked this for now."};
        if (!s["done"].contains(id) && !les->value("free", false))   // tutorials open in any order
            for (auto &x : all) {
                if (x["id"] == id) break;
                if (x["track"] == (*les)["track"] && !s["done"].contains(x["id"].get<std::string>()) && !closed(x["id"]))
                    throw Refused{"Finish the lesson before this one first."};
            }
        return *les;
    }
    json newRun(const json &les) {
        json extra = json::array();
        if (CONTENT["kinds"].contains(les["id"].get<std::string>())) {  // challenge questions come with the built-in lessons only
            std::string kind = CONTENT["kinds"][les["id"].get<std::string>()];
            extra = json::array({puzzles::make(kind, false), puzzles::make(kind, false)});
            if (extra[0] == extra[1]) extra.erase(1);
        }
        json order = json::object();
        int n = 0;
        for (auto &c : les["cards"]) {
            if (c["type"] == "choice" || c["type"] == "order") {
                auto opts = c[c["type"] == "choice" ? "options" : "tiles"].get<std::vector<std::string>>();
                order[S(n)] = RNG.sample(opts, (int)opts.size());
            }
            ++n;
        }
        return {{"step", 0}, {"hearts", HEARTS}, {"miss", 0}, {"extra", extra}, {"order", order}};
    }
    json lessonOpen(const std::string &id) {
        const json &les = lessonRow(id);
        if (les["cards"].empty()) throw Refused{"Watch the class for this topic."};
        if (!s["run"].contains(id)) s["run"][id] = newRun(les);
        s["run"][id]["since"] = nowSec();   // a typing drill is timed from when it was shown
        const json &run = s["run"][id];
        dirty = true;
        json cards = json::array();
        int n = 0, own = (int)les["cards"].size();
        auto add = [&](const json &c) {
            json out = paths::shown(c);   // why and answers are told only once the question is answered
            if (c["type"] == "choice" && run["order"].contains(S(n))) out["options"] = run["order"][S(n)];
            if (c["type"] == "order" && run["order"].contains(S(n))) out["tiles"] = run["order"][S(n)];
            if (n >= own) out["challenge"] = true;
            cards.push_back(out);
            ++n;
        };
        for (auto &c : les["cards"]) add(c);
        for (auto &c : run["extra"]) add(c);
        return {{"cards", cards}, {"step", run["step"]}, {"hearts", run["hearts"]}, {"title", les["title"]}, {"xp", les["xp"]}, {"stars", num(s["stars"], id)}};
    }
    // the card the child is on, which has to be one that is run
    json stepCard(const std::string &id, int step, const char *type) {
        const json &cards = lessonRow(id)["cards"];
        if (!s["run"].contains(id) || step != s["run"][id]["step"].get<int>() || step < 0 || step >= (int)cards.size() || cards[step].value("type", "") != type)
            throw Refused{"Open the lesson again."};
        return cards[step];
    }
    json codeStart(const std::string &id, int step, const std::string &source) {
        const json card = stepCard(id, step, "code");
        const std::string no = paths::blocked(card, source);
        if (!no.empty()) return {{"blocked", no}};   // said before anything runs, and costs nothing
        const std::string key = randomHex(8);
        s["run"][id]["key"] = key;
        dirty = true;
        return {{"key", key}, {"job", paths::job(card)}};
    }
    // what the Run button is given: the same setup, arguments and input as the first test, and no judging
    json codeExample(const std::string &id, int step) { return paths::job(stepCard(id, step, "code")); }
    json termStart(const std::string &id, int step) {
        const json card = stepCard(id, step, "term");
        const std::string key = randomHex(8);
        s["run"][id]["key"] = key;
        dirty = true;
        return {{"key", key}, {"world", card.value("world", "empty")}, {"setup", card.value("setup", "")},
                {"cwd", card.value("cwd", "")}, {"check", card.value("check", "")}};
    }
    static json timed(json out, const json &score) {   // a drill's speed and accuracy ride along
        if (!score.is_null()) out["drill"] = score;
        return out;
    }
    json lessonAnswer(const std::string &id, int step, const std::string &value) {
        const json &cards = lessonRow(id)["cards"];
        const std::string why = step >= 0 && step < (int)cards.size() ? cards[step].value("why", "") : "";
        json fail;
        json out = lessonJudge(id, step, value, fail);
        // on the Python and Linux paths a miss is tried again, so the reason waits for the right answer
        if (!why.empty() && (out.value("correct", false) || !lessonRow(id).contains("module_id"))) out["why"] = why;
        if (!fail.is_null()) out["fail"] = fail;
        return out;
    }
    json lessonJudge(const std::string &id, int step, const std::string &value, json &fail) {
        const json &les = lessonRow(id);
        if (!s["run"].contains(id) || step != s["run"][id]["step"].get<int>()) throw Refused{"Open the lesson again."};
        json &run = s["run"][id];
        int own = (int)les["cards"].size(), total = own + (int)run["extra"].size();
        json card = step < own ? les["cards"][step] : run["extra"][step - own];
        // a program or a terminal task: what the desktop saw, for the run this service started
        json ran;
        if (card["type"] == "code" || card["type"] == "term") {
            ran = json::parse(value, nullptr, false);
            if (!ran.is_object() || !run.contains("key") || ran.value("key", "") != run["key"].get<std::string>()) throw Refused{"Run the check again."};
            run.erase("key");
        }
        dirty = true;
        active(std::clamp(nowSec() - run.value("since", nowSec()), 0.0, card["type"] == "drill" ? 90.0 : card["type"] == "code" || card["type"] == "term" ? 240.0 : 60.0), appOfTopic(id));
        const double since = nowSec();
        json score;   // a typing drill's speed and accuracy
        if (card["type"] != "learn") {
            bool right;
            if (card["type"] == "drill") {
                score = drill(id, card, value, nowSec() - run.value("since", nowSec()));
                right = score["passed"];
            } else if (card["type"] == "code") {
                const json verdict = paths::judge(card, ran.value("results", json()));
                right = verdict["right"];
                if (!right && verdict.contains("fail")) fail = verdict["fail"];
            } else if (card["type"] == "term") {
                right = ran.contains("ok") && ran["ok"] == true;
            } else {
                // what a parent typed is not case sensitive, nor is English; Linux and Python commands are
                std::string given = norm(value), want = norm(card["answer"]);
                if (les.contains("subject") || les.contains("app"))
                    for (std::string *x : {&given, &want}) {
                        for (char &c : *x) c = std::tolower((unsigned char)c);
                        if (les.contains("app") && card["type"] == "type")
                            while (!x->empty() && std::string(".!?").find(x->back()) != std::string::npos) x->pop_back();
                    }
                right = given == want;
                for (auto &other : card.value("accept", json::array())) right |= given == norm(other.get<std::string>());
            }
            run["since"] = nowSec();
            if (!right) {
                int hearts = run["hearts"].get<int>() - 1;
                run["hearts"] = hearts;
                run["miss"] = run["miss"].get<int>() + 1;
                answered(false, appOfTopic(id));
                if (les.contains("pass")) {   // a quiz goes on to the end and is judged by its score
                    run["hearts"] = hearts = HEARTS;
                    run["step"] = step + 1;
                    if (step + 1 < total) return {{"correct", false}, {"next", true}, {"finished", false}, {"hearts", hearts}};
                    return quizEnd(les, id, total, false);
                }
                if (hearts <= 0) {
                    s["run"].erase(id);
                    return timed({{"correct", false}, {"failed", true}, {"hearts", 0}}, score);
                }
                return timed({{"correct", false}, {"hearts", hearts}}, score);
            }
            // going over a finished lesson again the same day earns no run of right answers
            if (!s["done"].contains(id) || mayRevise("p:" + id, s["done"][id].get<std::string>())) answered(true, appOfTopic(id));
        }
        json &r = s["run"][id];
        r["step"] = step + 1;
        int hearts = r["hearts"], miss = r["miss"];
        if (step + 1 < total) return timed({{"correct", true}, {"finished", false}, {"hearts", hearts}}, score);
        if (les.contains("pass")) return quizEnd(les, id, total, true);
        s["run"].erase(id);
        json out = finishLesson(les, miss);
        out.update({{"correct", true}, {"finished", true}, {"hearts", hearts}});
        return timed(out, score);
    }
    // the last answer of a quiz: passed at the score the parent set, or tried again from the start
    json quizEnd(const json &les, const std::string &id, int total, bool right) {
        const int miss = s["run"][id]["miss"], score = total ? (total - miss) * 100 / total : 0, need = les["pass"];
        s["run"].erase(id);
        if (score < need) return {{"correct", right}, {"finished", true}, {"passed", false}, {"score", score}, {"need", need}, {"hearts", HEARTS}};
        json out = finishLesson(les, miss);
        out.update({{"correct", right}, {"finished", true}, {"passed", true}, {"score", score}, {"need", need}, {"hearts", HEARTS}});
        return out;
    }
    // The screen sends what was typed, how long it took and how many wrong keys were pressed. The time is
    // held to what really passed here, and to a speed no hand can beat.
    json drill(const std::string &id, const json &card, const std::string &value, double passed) {
        const json in = json::parse(value, nullptr, false);
        const std::string text = card["text"];
        if (!in.is_object() || !in.contains("typed") || !in["typed"].is_string() || in["typed"] != text)
            return {{"passed", false}, {"wpm", 0}, {"acc", 0}, {"need_wpm", card["wpm"]}, {"need_acc", card["acc"]}};
        const int errors = std::max(0, in.contains("errors") && in["errors"].is_number() ? (int)in["errors"].get<double>() : 0);
        double ms = in.contains("ms") && in["ms"].is_number() ? in["ms"].get<double>() : 0;
        ms = std::max({std::min(ms > 0 ? ms : passed * 1000, (passed + 2) * 1000), text.size() * 45.0, 500.0});
        const int wpm = (int)(text.size() / 5.0 / (ms / 60000.0) + 0.5), acc = (int)(100.0 * text.size() / (text.size() + errors));
        const bool ok = wpm >= card["wpm"].get<int>() && acc >= card["acc"].get<int>();
        if (ok) {
            json &best = s["typing"][id];
            if (!best.is_object()) best = {{"wpm", 0}, {"acc", 0}};
            best["wpm"] = std::max(best["wpm"].get<int>(), wpm);
            best["acc"] = std::max(best["acc"].get<int>(), acc);
        }
        return {{"passed", ok}, {"wpm", wpm}, {"acc", acc}, {"need_wpm", card["wpm"]}, {"need_acc", card["acc"]}};
    }
    json finishLesson(const json &les, int miss) {
        std::string id = les["id"], title = les["title"];
        int stars = miss == 0 ? 3 : miss == 1 ? 2 : 1, best = num(s["stars"], id);
        bool first = !s["done"].contains(id);
        const bool revised = !first && !les["cards"].empty() && revise("p:" + id, s["done"][id].get<std::string>());
        const int coinsFor[] = {0, 4, 7, 12};  // bronze
        int gain = coinsFor[stars] - coinsFor[best];  // replays pay only for doing better
        s["stars"][id] = std::max(best, stars);
        if (first) {
            s["done"][id] = todayDate();
            today()["lessons"] = num(today(), "lessons") + 1;
        }
        json coins = json::object();
        if (gain > 0) coins = chest(S(stars) + " star" + (stars == 1 ? "" : "s") + ": " + title, studyCoins({{"b", gain}}));
        const int xp = first ? studyXp(les["xp"].get<int>()) : 0;
        if (xp) award(xp, "Lesson: " + title, appOfTopic(les["id"]));
        const std::string app = appOfTopic(id);
        tally(app, "lessons", 1, id);
        if (stars == 3) {
            if (best < 3) s["stats"]["flawless"] = num(s["stats"], "flawless") + 1;
            tally(app, "stars3", 1, id);
        }
        checkBadges();
        json out = {{"gained", xp}, {"stars", stars}, {"coins", coins}};
        if (revised) out["revised"] = revisions("p:" + id);
        return out;
    }

    // ---------- battles ----------
    int triesLeft(const std::string &id) { return std::max(0, TRIES - (today().contains("tries") ? num(today()["tries"], id) : 0)); }
    std::string bossLock(const json &b) {
        if (b["after"].is_string() && !s["bosses"].contains(b["after"].get<std::string>()))
            return "Beat the " + (*find(bosses(), b["after"]))["title"].get<std::string>() + " first";
        for (auto &x : b["need"])
            if (!s["done"].contains(x.get<std::string>())) return "Finish the lesson " + (*find(lessons(), x))["title"].get<std::string>();
        return "";
    }
    json arena() {
        json won = today().value("won", json::array());
        json daily = {{"why", builtDone() >= 2 ? "" : "Finish two Python or Linux lessons to open this"}, {"won", has(won, "daily")},
                      {"left", triesLeft("daily")}, {"total", 5}, {"sec", 60}};
        json list = json::array();
        for (auto &b : bosses()) {
            std::string id = b["id"];
            json row;
            for (const char *k : {"id", "title", "sub", "total", "sec", "xp", "gold", "art"}) row[k] = b[k];
            row.update({{"beaten", s["bosses"].contains(id)}, {"why", bossLock(b)}, {"left", triesLeft(id)}, {"rematched", has(won, id)}});
            list.push_back(row);
        }
        bool open = true, py8 = s["done"].contains("py8");
        json tl = json::array();
        for (auto &tr : trialList()) {
            bool done = s["trials"].contains(tr["id"].get<std::string>());
            json row = tr;
            row["done"] = done;
            row["why"] = done || (open && py8) ? "" : !py8 ? "Finish the lesson Functions" : "Pass the one before";
            tl.push_back(row);
            open = done;
        }
        return {{"daily", daily}, {"bosses", list}, {"trials", tl}, {"battle", s["battle"].is_object() ? s["battle"]["id"] : json()},
                {"extra_heart", num(s["owned"], "heart")}, {"slow_clock", num(s["owned"], "clock")}};
    }
    void battleCard(json &b) {
        std::string kind = RNG.pick(b["kinds"].get<std::vector<std::string>>());
        b["card"] = puzzles::make(kind, b["hard"]);
        b["deadline"] = nowSec() + b["sec"].get<int>();
    }
    json battlePublic(const json &b) {
        return {{"id", b["id"]}, {"title", b["title"]}, {"n", b["n"]}, {"total", b["total"]}, {"hearts", b["hearts"]}, {"sec", b["sec"]},
                {"left", std::max(0, (int)(b["deadline"].get<double>() - nowSec()))}, {"q", b["card"]["q"]}, {"code", b["card"]["code"]}};
    }
    json battleStart(const std::string &id) {
        json current = s["battle"];
        if (current.is_object() && current["id"] == id && current["day"] == todayDate())
            return battlePublic(current);  // carry on; leaving the window is not a way to a new question
        json b;
        if (id == "daily") {
            if (builtDone() < 2) throw Refused{"Finish two Python or Linux lessons to open this."};
            if (has(today().value("won", json::array()), "daily")) throw Refused{"You won it today. Come back tomorrow."};
            json kinds = json::array();
            for (auto &[k, v] : s["done"].items())
                if (CONTENT["kinds"].contains(k)) kinds.push_back(CONTENT["kinds"][k]);
            b = {{"title", "Daily challenge"}, {"total", 5}, {"sec", 60}, {"kinds", kinds}, {"hard", levelOf(s["xp"]) >= 4}};
        } else if (const json *boss = find(bosses(), id)) {
            std::string why = bossLock(*boss);
            if (!why.empty()) throw Refused{why + "."};
            if (has(today().value("won", json::array()), id)) throw Refused{"You already won this one today."};
            b = {{"title", (*boss)["title"]}, {"total", (*boss)["total"]}, {"sec", (*boss)["sec"]}, {"kinds", (*boss)["kinds"]}, {"hard", true}};
        } else
            throw Refused{"No such battle."};
        if (triesLeft(id) <= 0) throw Refused{"No tries left today. Practise a lesson and come back tomorrow."};
        if (!today().contains("tries")) today()["tries"] = json::object();
        today()["tries"][id] = num(today()["tries"], id) + 1;
        b.update({{"id", id}, {"n", 0}, {"hearts", HEARTS}, {"day", todayDate()}, {"missed", 0}});
        if (num(s["owned"], "heart") > 0) {
            s["owned"]["heart"] = num(s["owned"], "heart") - 1;
            b["hearts"] = HEARTS + 1;
        }
        if (num(s["owned"], "clock") > 0) {
            s["owned"]["clock"] = num(s["owned"], "clock") - 1;
            b["sec"] = b["sec"].get<int>() * 3 / 2;
        }
        battleCard(b);
        s["battle"] = b;
        save(true);
        return battlePublic(b);
    }
    json battleAnswer(const std::string &value) {
        json b = s["battle"];
        if (!b.is_object() || b["day"] != todayDate()) {
            s["battle"] = nullptr;
            throw Refused{"That battle is over. Start a new one."};
        }
        bool late = nowSec() > b["deadline"].get<double>() + 2;
        bool right = !late && norm(value) == norm(b["card"]["answer"]);
        json out = {{"correct", right}, {"late", late}, {"answer", b["card"]["answer"]}};
        answered(right, "build");
        if (right) b["n"] = b["n"].get<int>() + 1;
        else {
            b["hearts"] = b["hearts"].get<int>() - 1;
            b["missed"] = b["missed"].get<int>() + 1;
        }
        dirty = true;
        if (b["n"].get<int>() >= b["total"].get<int>()) {
            s["battle"] = nullptr;
            out.update({{"result", "won"}, {"n", b["n"]}, {"hearts", b["hearts"]}});
            out.update(battleWon(b));
        } else if (b["hearts"].get<int>() <= 0) {
            s["battle"] = nullptr;
            out.update({{"result", "lost"}, {"n", b["n"]}, {"hearts", 0}, {"total", b["total"]}, {"tries", triesLeft(b["id"])}});
            log("Lost a battle: " + b["title"].get<std::string>());
        } else {
            battleCard(b);
            s["battle"] = b;
            out["next"] = battlePublic(b);
        }
        save(true);
        return out;
    }
    json battleWon(const json &b) {
        std::string id = b["id"], title = b["title"];
        if (!today().contains("won")) today()["won"] = json::array();
        today()["won"].push_back(id);
        bool flawless = b["missed"].get<int>() == 0;
        int xp = 0;
        json coins = json::object();
        if (id == "daily") {
            s["stats"]["daily_wins"] = num(s["stats"], "daily_wins") + 1;
            coins = chest("Daily challenge won", studyCoins({{"s", flawless ? 5 : 3}}));
            xp = 30;
        } else if (!s["bosses"].contains(id)) {
            const json &boss = *find(bosses(), id);
            s["bosses"][id] = todayDate();
            std::string name = boss["title"];
            coins = chest("Beat the " + name, {{"g", boss["gold"].get<int>() + (flawless ? 1 : 0)}}, false);
            xp = boss["xp"];
            message("You beat the " + name + "!", "reward");
        } else
            coins = chest("Rematch won: " + (*find(bosses(), id))["title"].get<std::string>(), studyCoins({{"b", 10}}));
        xp = studyXp(xp);
        if (xp) award(xp, title + " won", "build");
        log("Won a battle: " + title);
        checkBadges();
        return {{"xp", xp}, {"coins", coins}, {"flawless", flawless}};
    }

    // ---------- code trials ----------
    json trialOpen(const std::string &id) {
        json a = arena();
        const json *row = find(a["trials"], id);
        if (!row) throw Refused{"No such trial."};
        std::string why = (*row)["why"];
        if (!why.empty()) throw Refused{why + "."};
        json args = json::array();
        for (int i = 0; i < 6; ++i) args.push_back(trials::make(id));
        trialPending = {{"id", id}, {"args", args}, {"at", nowSec()}, {"key", randomHex(8)}};
        std::vector<std::string> reprs;
        for (auto &x : args) reprs.push_back(pyrepr(x));
        return {{"args", args}, {"py", "[" + join(reprs, ", ") + "]"}, {"key", trialPending["key"]}};
    }
    json trialCheck(const std::string &id, const std::string &key, const json &outputs) {
        json p = trialPending;
        if (!p.is_object() || p["id"] != id || p["key"] != key || nowSec() - p["at"].get<double>() > 60) throw Refused{"Run the tests again."};
        trialPending = nullptr;
        std::vector<std::string> got;
        if (outputs.is_array())
            for (auto &x : outputs) got.push_back((x.is_string() ? x.get<std::string>() : x.dump()).substr(0, 200));
        int right = 0, total = (int)p["args"].size(), bad = -1;
        std::vector<std::string> expected;
        for (int n = 0; n < total; ++n) {
            expected.push_back(pyrepr(trials::solve(id, p["args"][n])));
            if (n < (int)got.size() && got[n] == expected[n]) ++right;
            else if (bad < 0) bad = n;
        }
        json out = {{"passed", right == total}, {"right", right}, {"total", total}, {"xp", 0}, {"coins", json::object()}};
        const json &tr = *find(trialList(), id);
        std::string title = tr["title"];
        if (bad >= 0)
            out["fail"] = {{"input", pyrepr(p["args"][bad])}, {"expected", expected[bad]}, {"got", bad < (int)got.size() ? got[bad] : "nothing"}};
        else if (!s["trials"].contains(id)) {
            s["trials"][id] = todayDate();
            tally("build", "trials", 1, id);
            out["xp"] = tr["xp"];
            out["coins"] = chest("Code trial: " + title, tr["coins"], false);
            award(studyXp(tr["xp"]), "Code trial: " + title, "build");
            message("Code trial passed: " + title, "reward");
            checkBadges();
            save(true);
        }
        return out;
    }
};
