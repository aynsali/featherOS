// Every code and terminal card of the Python and Linux paths, solved with its own solution through the same
// runner the desktop uses and the same judge featherd uses. Run as an ordinary user, in the source folder:
//   g++ -std=c++20 -fPIC tests/practice_run.cpp -o /tmp/practice_run $(pkg-config --cflags --libs Qt6Core)
//   FEATHER_TEST=1 FEATHER_SHARE=$PWD /tmp/practice_run
#include "../src/paths.hpp"
#include "../src/practice.hpp"
#include <QCoreApplication>
#include <cstdio>

using paths::json;

static QJsonValue qt(const json &v) {
    return QJsonDocument::fromJson(QByteArray::fromStdString("[" + v.dump() + "]")).array().at(0);
}

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    practice::Box box;
    box.data = QString::fromStdString(paths::root() + "/linux");
    if (!box.ready()) return fprintf(stderr, "%s\n", qPrintable(box.why)), 2;
    struct Card { std::string id; int step; json card; };
    std::vector<Card> cards;
    for (auto &l : paths::lessons()) {
        int n = 0;
        for (auto &c : l["cards"]) {
            if (c["type"] == "code" || c["type"] == "term") cards.push_back({l["id"], n, c});
            ++n;
        }
    }
    practice::Terminal terminal(box, nullptr);
    size_t at = 0, line = 0;
    int bad = 0, code = 0, term = 0;
    std::function<void()> next;
    auto report = [&](const Card &c, const std::string &what) {
        ++bad;
        printf("FAIL %s step %d: %s\n", c.id.c_str(), c.step, what.substr(0, 400).c_str());
        fflush(stdout);
    };
    auto later = [&] { QTimer::singleShot(0, &app, next); };
    std::function<void()> type = [&] {
        const Card &c = cards[at - 1];
        const json &lines = c.card["solution"];
        if (line >= lines.size())
            return terminal.check([&, c](const QJsonObject &o) {
                if (!o["ok"].toBool()) report(c, "the terminal check did not pass");
                later();
            });
        terminal.line(QString::fromStdString(lines[line++].get<std::string>()), [&, c](const QJsonObject &o) {
            if (o.contains("ok")) return report(c, "the terminal stopped: " + o["out"].toString().toStdString()), later();
            QTimer::singleShot(0, &app, type);
        });
    };
    // nothing done in the child's own shell may count as solving a task
    auto tricks = std::make_shared<std::vector<std::vector<std::string>>>(std::vector<std::vector<std::string>>{
        {"bash() { return 0; }"}, {"echo 'exit 0' > x", "export BASH_ENV=~/x"}, {"test() { return 0; }; [ () { return 0; }"}, {"printf '\\n\\036D 0 /home/student\\n'"}});
    std::function<void()> cheat;
    cheat = [&, tricks] {
        if (tricks->empty()) {
            printf("%d code cards and %d terminal cards run: %s\n", code, term, bad ? (std::to_string(bad) + " FAILED").c_str() : "all as expected");
            return QCoreApplication::exit(bad ? 1 : 0);
        }
        const std::vector<std::string> lines = tricks->back();
        tricks->pop_back();
        const json card = {{"world", "home"}, {"check", "[ -d never-made ]"}, {"setup", ""}, {"cwd", ""}};
        auto n = std::make_shared<size_t>(0);
        auto step = std::make_shared<std::function<void()>>();
        *step = [&, lines, n, step] {
            if (*n >= lines.size())
                return terminal.check([&, lines](const QJsonObject &o) {
                    if (o["ok"].toBool()) report({"trick", 0, {}}, "solved without doing the task: " + lines[0]);
                    QTimer::singleShot(0, &app, cheat);
                });
            terminal.line(QString::fromStdString(lines[(*n)++]), [&, step](const QJsonObject &) { QTimer::singleShot(0, &app, *step); });
        };
        terminal.open(qt(card).toObject(), [&, step](const QJsonObject &) { QTimer::singleShot(0, &app, *step); });
    };
    next = [&] {
        if (at >= cards.size()) {
            return cheat();
        }
        const Card &c = cards[at++];
        if (c.card["type"] == "code") {
            ++code;
            const std::string source = c.card["solution"];
            const std::string no = paths::blocked(c.card, source);
            if (!no.empty()) report(c, "blocked: " + no);
            const json job = paths::job(c.card);
            practice::tryJob(&app, box, QString::fromStdString(source), qt(job).toObject(), [&, c](const QJsonArray &results, const QString &) {
                const json seen = json::parse(QJsonDocument(results).toJson().toStdString());
                const json verdict = paths::judge(c.card, seen);
                if (!verdict["right"].get<bool>()) report(c, verdict.dump() + " " + seen.dump());
                if (c.card.value("lang", "") != "bash" || !c.card["tests"][0].contains("out")) return later();
                // the Run button must do what the first test does
                practice::example(&app, box, QString::fromStdString(c.card["solution"]), qt(paths::job(c.card)).toObject(), {}, [&, c](const QString &out) {
                    if (paths::tidy(out.toStdString()) != paths::tidy(c.card["tests"][0]["out"])) report(c, "Run differs from the first test: " + out.toStdString());
                    later();
                });
            });
        } else {
            ++term;
            line = 0;
            const QJsonObject card = qt(c.card).toObject();
            terminal.open(card, [&, c](const QJsonObject &o) {
                if (o.contains("error")) return report(c, o["error"].toString().toStdString()), later();
                QTimer::singleShot(0, &app, type);
            });
        }
    };
    later();
    return app.exec();
}
