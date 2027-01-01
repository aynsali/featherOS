// What the child's programs and terminal lines run in. Everything here runs as the child, with limits:
// Python programs in a new folder of their own, Bash in a sandbox (data/paths/linux/practice.sh) that sees
// none of the child's files and has no network. Nothing here knows a right answer; featherd judges.
#pragma once
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTimer>
#include <functional>
#include <memory>
#include <signal.h>
#include <sys/resource.h>
#include <sys/statvfs.h>
#include <unistd.h>

namespace practice {

// ---------- one program, with a time, memory and output limit ----------
struct Run { QString program; QStringList args; QString cwd; QByteArray input; QProcessEnvironment env = QProcessEnvironment::systemEnvironment(); int seconds = 5; };

inline void limits() {
    setsid();
    rlimit cpu{4, 4}, as{768ul << 20, 768ul << 20}, fs{1ul << 20, 1ul << 20};
    setrlimit(RLIMIT_CPU, &cpu);
    setrlimit(RLIMIT_AS, &as);
    setrlimit(RLIMIT_FSIZE, &fs);
}

inline void run(QObject *owner, const Run &r, std::function<void(int, QString)> done) {
    auto *p = new QProcess(owner);
    auto out = std::make_shared<QByteArray>();
    auto late = std::make_shared<bool>(false);
    auto pid = std::make_shared<qint64>(0);
    const int seconds = r.seconds;
    p->setWorkingDirectory(r.cwd);
    p->setProcessEnvironment(r.env);
    p->setProcessChannelMode(QProcess::MergedChannels);
    p->setChildProcessModifier(limits);
    auto take = [p, out] {
        QByteArray more = p->readAll();
        if (out->size() < 64000) out->append(more.left(64000 - out->size()));
    };
    QObject::connect(p, &QProcess::readyRead, p, take);
    auto *timer = new QTimer(p);
    timer->setSingleShot(true);
    QObject::connect(timer, &QTimer::timeout, p, [p, late] {
        *late = true;
        if (p->processId() > 0) ::kill(-(pid_t)p->processId(), SIGKILL);   // never group 0: that is us
        p->kill();
    });
    const QByteArray input = r.input;
    QObject::connect(p, &QProcess::started, p, [p, pid, input] {
        *pid = p->processId();
        p->write(input);
        p->closeWriteChannel();
    });
    QObject::connect(p, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), p, [=](int code, QProcess::ExitStatus status) {
        take();
        if (*pid > 0) ::kill(-(pid_t)*pid, SIGKILL);  // nothing the program started stays behind
        QString text = QString::fromUtf8(*out);
        if (*late) { code = 1; text += QString("\nStopped after %1 seconds. Is there a loop that never ends?").arg(seconds); }
        // the processor limit ends a busy loop a second before the clock does
        else if (status == QProcess::CrashExit && (code == SIGKILL || code == SIGXCPU)) text += "\nStopped: it ran too long. Is there a loop that never ends?";
        if (status == QProcess::CrashExit && code == 0) code = 1;
        p->deleteLater();
        done(status == QProcess::NormalExit ? code : 1, text);
    });
    QObject::connect(p, &QProcess::errorOccurred, p, [p, done](QProcess::ProcessError e) {
        if (e != QProcess::FailedToStart) return;
        p->deleteLater();
        done(1, "The program could not start.");
    });
    p->start(r.program, r.args);
    timer->start(seconds * 1000);
}

// ---------- the sandbox ----------
inline QString mark() { return "@" + QString::number(QRandomGenerator::system()->generate64(), 16); }
inline QString quoted(QString s) { return "'" + s.replace('\'', "'\\''") + "'"; }
// text as a variable, whatever is in it
inline QString heredoc(const QString &name, const QString &text) {
    const QString end = "END_" + mark().mid(1);
    return "IFS= read -r -d '' " + name + " <<'" + end + "'\n" + text + "\n" + end + "\n" + name + "=\"${" + name + "%?}\"\n";
}

class Box {
public:
    QString data;      // data/paths/linux
    QString why;       // why there is no practice terminal here

    bool ready() {
        if (!share.isEmpty()) return true;
        if (QStandardPaths::findExecutable("bwrap").isEmpty()) {
            why = "The practice terminal needs bubblewrap, git and bc. Ask your parent to run install.sh again.";
            return false;
        }
        QFile f(data + "/worlds.json");
        if (!f.open(QFile::ReadOnly)) { why = "The practice worlds are missing. Ask your parent to update Feather."; return false; }
        worlds = QJsonDocument::fromJson(f.readAll()).object();
        // ./go.sh needs a folder whose disk lets programs run, which the runtime folder may not
        QString at = qEnvironmentVariable("XDG_RUNTIME_DIR", QDir::tempPath());
        struct statvfs v {};
        if (statvfs(QFile::encodeName(at).constData(), &v) != 0 || (v.f_flag & ST_NOEXEC)) {
            at = QDir::homePath() + "/.cache";
            QDir().mkpath(at);
        }
        const QString base = at + "/feather-practice";
        QDir().mkpath(base + "/bin");
        for (const auto &t : worlds["tools"].toArray()) {
            const QString at = QStandardPaths::findExecutable(t.toString(), {"/usr/bin", "/bin"});
            if (!at.isEmpty()) QFile::link(at, base + "/bin/" + t.toString());
        }
        auto put = [&](const char *name, const char *line) {
            QFile out(base + "/" + name);
            if (out.open(QFile::WriteOnly)) out.write(line);
        };
        put("passwd", "student:x:1000:1000:Student:/home/student:/bin/bash\n");
        put("group", "student:x:1000:\n");
        share = base;
        return true;
    }
    Run command(const QString &home, const QStringList &bash) {
        Run r{"/bin/bash", QStringList{data + "/practice.sh", home} + bash, share, {}};
        r.env.insert("SHARE", share);
        return r;
    }
    // what every shell in the sandbox begins with
    QString settings() const {
        QString out = "umask 022\ncd ~\n";
        const QJsonObject env = worlds["env"].toObject();
        for (auto it = env.begin(); it != env.end(); ++it)
            if (it.key() != "HOME" && it.key() != "PATH") out += "export " + it.key() + "=" + quoted(it.value().toString()) + "\n";
        return out;
    }
    QString prepare(const QString &world, const QString &setup) const {
        return settings() + "{\n" + worlds["worlds"].toObject()[world].toString("true") + "\ntrue\n" + setup + "\n} </dev/null >/dev/null 2>&1\ncd ~\n";
    }
    std::shared_ptr<QTemporaryDir> freshHome() const {
        return std::make_shared<QTemporaryDir>(share + "/home-XXXXXX");
    }

private:
    QString share;
    QJsonObject worlds;
};

// ---------- trying a program against its tests ----------
inline bool writeFiles(const QString &dir, const QJsonObject &files) {
    for (auto it = files.begin(); it != files.end(); ++it) {
        if (it.key().contains('/') || it.key().startsWith('.')) continue;
        QFile f(dir + "/" + it.key());
        if (!f.open(QFile::WriteOnly)) return false;
        f.write(it.value().toString().toUtf8());
    }
    return true;
}

// one Python program in a folder of its own
inline void python(QObject *owner, const QString &program, const QByteArray &input, const QJsonObject &files,
                   std::function<void(int, QString)> done) {
    auto dir = std::make_shared<QTemporaryDir>();
    writeFiles(dir->path(), files);
    Run r{"/usr/bin/python3", {"-c", program.left(60000)}, dir->path(), input};
    run(owner, r, [dir, done](int code, QString text) { done(code, text); });
}

// a Bash script in a fresh practice home. Setting up, running and checking are three sandboxes on that one
// home: the script's own output and exit code come straight from its process, and nothing the script does
// reaches the check.
inline void script(QObject *owner, Box &box, const QString &source, const QString &world, const QString &setup, const QJsonObject &test,
                   std::function<void(int, QString, int)> done) {
    auto home = box.freshHome();
    const Run make = box.command(home->path(), {"-c", box.prepare(world, setup + "\n" + test["setup"].toString())});
    const QString check = test["check"].toString();
    const bool checked = test.contains("check");
    QStringList args{"-c", QString(), "script.sh"};
    const QString end = "END_" + mark().mid(1);
    args[1] = box.settings() + "cat > /tmp/script.sh <<'" + end + "'\n" + source + "\n" + end + "\nexec bash /tmp/script.sh \"$@\"\n";
    for (const auto &a : test["args"].toArray()) args << a.toString();
    Run r = box.command(home->path(), args);
    r.input = test["in"].toString().toUtf8();
    run(owner, make, [owner, &box, r, home, check, checked, done](int made, QString said) {
        if (made != 0) return done(1, "The practice folder could not be set up. " + said.left(200), -1);
        run(owner, r, [owner, &box, home, check, checked, done](int code, QString out) {
            if (!checked) return done(code, out, -1);
            QString shown = out;
            while (!shown.isEmpty() && shown.back().isSpace()) shown.chop(1);
            const QString s = box.settings() + heredoc("OUT", shown.right(8000)) + "export OUT\n" + heredoc("__c", check) + "bash -c \"$__c\" </dev/null >/dev/null 2>&1\n";
            run(owner, box.command(home->path(), {"-c", s}), [home, out, code, done](int passed, QString) { done(code, out, passed); });
        });
    });
}

// The Run button on a script: the first test's setup, arguments and input, or the child's own input.
inline void example(QObject *owner, Box &box, const QString &source, const QJsonObject &job, const QString &input,
                    std::function<void(QString)> done) {
    if (!box.ready()) return done(box.why);
    QJsonObject first = job["tests"].toArray().at(0).toObject();
    first.remove("check");
    if (!input.isEmpty()) first["in"] = input;
    script(owner, box, source, job["world"].toString("empty"), job["setup"].toString(), first,
           [done](int, const QString &out, int) { done(out); });
}

// Runs the tests of a job one after another: [{"out", "code", "check"}] for featherd to judge.
inline void tryJob(QObject *owner, Box &box, const QString &source, const QJsonObject &job, std::function<void(QJsonArray, QString)> done) {
    const QString kind = job["check"].toString();
    const QJsonArray tests = job["tests"].toArray();
    if (kind == "bash" && !box.ready()) return done({}, box.why);
    if (kind == "value") {   // one run of the program, then each expression in it
        const QString m = mark();
        QJsonArray runs;
        for (const auto &t : tests) runs.append(t.toObject()["run"]);
        const QString program = source + "\n\n" + job["after"].toString() + "\nfor _t in " +
                                QString::fromUtf8(QJsonDocument(runs).toJson(QJsonDocument::Compact)) +
                                ":\n    try: _r = repr(eval(_t))\n    except Exception as _e: _r = 'error: ' + type(_e).__name__\n    print('\\n" + m + "', _r)\n";
        return python(owner, program, {}, job["files"].toObject(), [m, done](int code, QString text) {
            QJsonArray results;
            QString other;
            for (const QString &line : text.split('\n')) {
                if (line.startsWith(m + " ")) results.append(QJsonObject{{"out", line.mid(m.size() + 1).left(2000)}, {"code", code}});
                else other += line + "\n";
            }
            done(results, other.trimmed().left(4000));
        });
    }
    auto results = std::make_shared<QJsonArray>();
    auto shown = std::make_shared<QString>();
    auto next = std::make_shared<std::function<void(int)>>();
    *next = [=, &box](int n) {
        if (n >= tests.size()) {
            done(*results, *shown);
            QTimer::singleShot(0, owner, [next] { *next = nullptr; });   // not while it is running
            return;
        }
        const QJsonObject t = tests[n].toObject();
        auto one = [=](int code, const QString &out, int check) {
            if (n == 0) *shown = out.left(4000);
            QJsonObject r{{"out", out.left(4000)}, {"code", code}};
            if (check >= 0) r["check"] = check;
            results->append(r);
            auto again = *next;
            again(n + 1);
        };
        if (kind == "bash") script(owner, box, source, job["world"].toString(), job["setup"].toString(), t, one);
        else python(owner, source, t["in"].toString().toUtf8(), job["files"].toObject(), [one](int code, QString text) { one(code, text, -1); });
    };
    auto start = *next;
    start(0);
}

// ---------- the terminal: one shell that stays open, so cd and variables last ----------
class Terminal : public QObject {
public:
    explicit Terminal(Box &b, QObject *parent) : QObject(parent), box(b) {
        timer.setSingleShot(true);
        connect(&timer, &QTimer::timeout, this, [this] { restart("Stopped: that took too long. The terminal was started again."); });
    }
    ~Terminal() override { stop(); }
    using Reply = std::function<void(QJsonObject)>;

    // a new home made from the world, and a shell in it
    void open(const QJsonObject &card, Reply reply) {
        stop();
        if (!box.ready()) return reply({{"error", box.why}});
        task = card;
        home = box.freshHome();
        cwd.clear();
        all.clear();
        commands.clear();
        Run make = box.command(home->path(), {"-c", box.prepare(card["world"].toString(), card["setup"].toString())});
        auto here = home;
        make.seconds = 20;   // laying out the files from a cold hard disk can take a while
        run(this, make, [this, here, reply](int code, QString text) {
            if (here != home) return;   // already reset
            if (code != 0) return reply({{"error", "The practice terminal could not start. " + text.left(200)}});
            shell();
            reply({{"cwd", shownDir()}});
        });
    }
    void line(const QString &text, Reply reply) {
        if (!process || waiting) return reply({{"busy", true}});
        commands << text;
        answer = reply;
        const QString end = "END_" + mark().mid(1);
        token = mark().mid(1);   // what is printed cannot pass for the end of the line
        send("IFS= read -r -d '' __l <<'" + end + "'\n" + text + "\n" + end +
             "\n(exit $__st); eval \"$__l\" </dev/null 2>&1\n__st=$?\nprintf '\\n\\036D" + token + " %d %s\\n' \"$__st\" \"$PWD\"\n");
    }
    // Runs the card's own check where the card began; exit code 0 means solved. It runs in a new sandbox on
    // the same home, so nothing defined or set in the child's shell can answer for it.
    void check(Reply reply) {
        if (!process || waiting) return reply({{"busy", true}});
        waiting = true;
        const QString start = task["cwd"].toString();
        const QString here = cwd.isEmpty() ? "/home/student" + (start.isEmpty() ? QString() : "/" + start) : cwd;
        const QString s = box.settings() + heredoc("OUT", last) + heredoc("ALL", all.right(8000)) +
                          heredoc("CMD", commands.isEmpty() ? QString() : commands.last()) + heredoc("CMDS", commands.join('\n').right(8000)) +
                          heredoc("HERE", here) + "export OUT ALL CMD CMDS HERE\n" + heredoc("__c", task["check"].toString()) +
                          (start.isEmpty() ? QString() : "cd " + quoted(start) + " && ") + "bash -c \"$__c\" </dev/null >/dev/null 2>&1\n";
        auto kept = home;
        run(this, box.command(home->path(), {"-c", s}), [this, kept, reply](int code, QString) {
            if (kept != home) return reply({{"busy", true}});   // started again meanwhile
            waiting = false;
            reply({{"ok", code == 0}});
        });
    }
    void stop() {
        timer.stop();
        waiting = false;
        answer = nullptr;
        if (process) {
            QProcess *p = process;
            process = nullptr;
            p->disconnect(this);
            if (p->processId() > 0) ::kill(-(pid_t)p->processId(), SIGKILL);   // never group 0: that is us
            p->kill();
            p->waitForFinished(500);
            p->deleteLater();
        }
    }

private:
    Box &box;
    QProcess *process = nullptr;
    QTimer timer;
    QByteArray buffer;
    QJsonObject task;
    QString cwd, all, last, token;
    QStringList commands;
    std::shared_ptr<QTemporaryDir> home;
    Reply answer;
    bool waiting = false;
    QElapsedTimer since;
    int restarts = 0;

    QString shownDir() const {
        QString at = cwd.isEmpty() ? "/home/student" + (task["cwd"].toString().isEmpty() ? QString() : "/" + task["cwd"].toString()) : cwd;
        return at.startsWith("/home/student") ? "~" + at.mid(13) : at;
    }
    void shell() {
        const Run r = box.command(home->path(), {"-s"});
        process = new QProcess(this);
        process->setProcessEnvironment(r.env);
        process->setWorkingDirectory(r.cwd);
        process->setProcessChannelMode(QProcess::MergedChannels);
        process->setChildProcessModifier([] {   // no processor limit here: the shell lives as long as the card
            setsid();
            rlimit as{768ul << 20, 768ul << 20}, fs{1ul << 20, 1ul << 20};
            setrlimit(RLIMIT_AS, &as);
            setrlimit(RLIMIT_FSIZE, &fs);
        });
        buffer.clear();
        connect(process, &QProcess::readyRead, this, [this] { read(); });
        connect(process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
                [this] { restart("The terminal closed, so it was started again."); });
        process->start(r.program, r.args);
        QString at = task["cwd"].toString();
        if (!cwd.isEmpty()) at = cwd;
        process->write((box.settings() + "__st=0\n" + (at.isEmpty() ? QString() : "cd " + quoted(at) + " 2>/dev/null\n")).toUtf8());
    }
    void send(const QString &script) {
        waiting = true;
        buffer.clear();
        timer.start(6000);
        process->write(script.toUtf8());
    }
    void read() {
        buffer += process->readAll();
        if (buffer.size() > 200000) return restart("Stopped: that printed too much. The terminal was started again.");
        const QByteArray tag = QByteArray("\n\x1e" "D") + token.toUtf8() + " ";
        const int at = buffer.indexOf(tag);
        const int end = at < 0 ? -1 : buffer.indexOf('\n', at + tag.size());
        if (!waiting || end < 0) return;
        timer.stop();
        waiting = false;
        const QString rest = QString::fromUtf8(buffer.mid(at + tag.size(), end - at - tag.size()));
        QString out = QString::fromUtf8(buffer.left(at));
        buffer.clear();
        Reply reply = std::move(answer);
        answer = nullptr;
        if (!reply) return;
        static const QRegularExpression numbered("^(/bin/)?bash: line \\d+: ", QRegularExpression::MultilineOption);
        out.replace(numbered, "bash: ");
        cwd = rest.section(' ', 1);
        all = (all + out).right(16000);
        QStringList kept = out.split('\n');
        for (QString &l : kept)
            while (!l.isEmpty() && l.back().isSpace()) l.chop(1);
        last = kept.join('\n');
        while (last.endsWith('\n')) last.chop(1);
        reply({{"out", out.left(8000)}, {"cwd", shownDir()}});
    }
    // the same home, a new shell
    void restart(const QString &message) {
        Reply reply = std::move(answer);
        const QString at = cwd;
        stop();
        cwd = at;
        if (!since.isValid() || since.elapsed() > 20000) since.start(), restarts = 0;
        if (++restarts > 4) {   // a shell that will not stay up is not started for ever
            if (reply) reply({{"out", "The practice terminal keeps closing. Press Start again.\n"}, {"cwd", shownDir()}, {"ok", false}});
            return;
        }
        shell();
        if (reply) reply({{"out", message + "\n"}, {"cwd", shownDir()}, {"ok", false}});
    }
};
}
