// The Feather desktop: Qt Quick windows run as the child inside an X11 session. No browser engine.
// It can do nothing the child account could not do. Rules, XP and coins live in featherd.
#include "files.hpp"
#include "hwkeys.hpp"
#include "art.h"
#include "common.hpp"
#include "packages.hpp"

#include <QCloseEvent>
#include <QDBusAbstractAdaptor>
#include <QDBusConnection>
#include <QDir>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QKeyEvent>
#include <QLocalServer>
#include <QLocalSocket>
#include <QMouseEvent>
#include <QProcess>
#include <QPropertyAnimation>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQmlPropertyMap>
#include <QQuickItem>
#include <QQuickView>
#include <QQuickWindow>
#include <QRandomGenerator>
#include <QScreen>
#include <QBitmap>
#include <QCursor>
#include <QDirIterator>
#include <QStorageInfo>
#include <csignal>
#include <QPainterPath>
#include <QSettings>
#include <QSet>
#include <QTimer>
#include <QtGui/qguiapplication_platform.h>
#include <functional>
#include <memory>
#include <sys/resource.h>
#include <pwd.h>
#include <thread>
#include <xcb/xcb.h>

// The layout follows ChromeOS: one shelf along the bottom, and the launcher, quick settings and calendar floating above it.
static const int SHELF = 52, GAP = 8, QUICK_W = 368, LAUNCH_W = 620, LAUNCH_H = 540, TOAST_W = 360, OSD_W = 300, OSD_H = 56;
static const int WIN_MAX_W = 1080, WIN_R = 16, PANEL_R = 24;
static QString SHARE, HOME;

using Done = std::function<void(bool, const QJsonValue &)>;

// One request to featherd: a line out, a line back.
static void daemonAsk(QObject *owner, const QString &op, const QJsonObject &args, Done done, int timeoutMs = 45000) {
    auto *sock = new QLocalSocket(owner);
    auto *timer = new QTimer(sock);
    auto buffer = std::make_shared<QByteArray>();
    auto finished = std::make_shared<bool>(false);
    auto finish = [sock, done, finished](bool ok, const QJsonValue &v) {
        if (*finished) return;
        *finished = true;
        sock->deleteLater();
        if (done) done(ok, v);
    };
    QObject::connect(sock, &QLocalSocket::connected, sock, [sock, op, args] {
        sock->write(QJsonDocument(QJsonObject{{"op", op}, {"args", args}}).toJson(QJsonDocument::Compact) + "\n");
    });
    QObject::connect(sock, &QLocalSocket::readyRead, sock, [sock, buffer, finish] {
        buffer->append(sock->readAll());
        int end = buffer->indexOf('\n');
        if (end < 0) return;
        QJsonObject o = QJsonDocument::fromJson(buffer->left(end)).object();
        bool ok = o["ok"].toBool();
        finish(ok, ok ? o["data"] : o["error"]);
    });
    auto broken = [finish] { finish(false, QString("Feather's rules service did not answer.")); };
    QObject::connect(sock, &QLocalSocket::errorOccurred, sock, broken, Qt::QueuedConnection);
    QObject::connect(timer, &QTimer::timeout, sock, broken);
    timer->setSingleShot(true);
    timer->start(timeoutMs);
    sock->connectToServer(QString::fromStdString(socketPath()));
}

static int batteryLevel(bool *charging) {
    for (const QString &d : QDir("/sys/class/power_supply").entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        std::string base = "/sys/class/power_supply/" + d.toStdString(), cap;
        // the computer's own battery, whatever it is called; a mouse's or a phone's is not it
        if (trim(fileText(base + "/type")) != "Battery" || trim(fileText(base + "/scope")) == "Device") continue;
        if (!readFile(base + "/capacity", cap)) continue;
        *charging = trim(fileText(base + "/status")) == "Charging";
        return std::atoi(cap.c_str());
    }
    return -1;
}

static int volume(int value) {  // value < 0 only reads
    if (value >= 0) {
        std::string pc = std::to_string(std::min(100, value)) + "%";
        if (onPath("wpctl")) runCmd({"wpctl", "set-volume", "@DEFAULT_AUDIO_SINK@", pc}, 5);
        else if (onPath("pactl")) runCmd({"pactl", "set-sink-volume", "@DEFAULT_SINK@", pc}, 5);
        else runCmd({"amixer", "-q", "sset", "Master", pc}, 5);
        return value;
    }
    if (onPath("wpctl")) {
        std::string out = runCmd({"wpctl", "get-volume", "@DEFAULT_AUDIO_SINK@"}, 5).out;
        size_t at = out.find_first_of("0123456789");
        if (at != std::string::npos) return (int)std::lround(std::atof(out.c_str() + at) * 100);
    }
    for (auto args : {std::vector<std::string>{"pactl", "get-sink-volume", "@DEFAULT_SINK@"}, std::vector<std::string>{"amixer", "sget", "Master"}}) {
        std::string out = runCmd(args, 5).out;
        size_t pc = out.find('%');
        if (pc == std::string::npos) continue;
        size_t a = pc;
        while (a > 0 && isdigit((unsigned char)out[a - 1])) --a;
        if (a < pc) return std::atoi(out.substr(a, pc - a).c_str());
    }
    return -1;
}

// Run the child's program as the child, with a time, memory and output limit.
static void execute(QObject *owner, const QString &source, std::function<void(int, QString)> done) {
    QDir().mkpath(HOME + "/FeatherCode");
    auto *p = new QProcess(owner);
    auto out = std::make_shared<QByteArray>();
    auto late = std::make_shared<bool>(false);
    p->setWorkingDirectory(HOME + "/FeatherCode");
    p->setProcessChannelMode(QProcess::MergedChannels);
    p->setStandardInputFile(QProcess::nullDevice());
    p->setChildProcessModifier([] {
        setsid();
        rlimit cpu{4, 4}, as{768ul << 20, 768ul << 20}, fs{1ul << 20, 1ul << 20};
        setrlimit(RLIMIT_CPU, &cpu);
        setrlimit(RLIMIT_AS, &as);
        setrlimit(RLIMIT_FSIZE, &fs);
    });
    auto take = [p, out] {
        QByteArray more = p->readAll();
        if (out->size() < 64000) out->append(more.left(64000 - out->size()));
    };
    QObject::connect(p, &QProcess::readyRead, p, take);
    auto *timer = new QTimer(p);
    timer->setSingleShot(true);
    QObject::connect(timer, &QTimer::timeout, p, [p, late] {
        *late = true;
        ::kill(-(pid_t)p->processId(), SIGKILL);
        p->kill();
    });
    qint64 *pid = new qint64(0);
    QObject::connect(p, &QProcess::started, p, [p, pid] { *pid = p->processId(); });
    QObject::connect(p, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), p, [=](int code, QProcess::ExitStatus status) {
        take();
        if (*pid > 0) ::kill(-(pid_t)*pid, SIGKILL);  // nothing the program started stays behind
        delete pid;
        QString text = QString::fromUtf8(*out);
        if (*late) { code = 1; text += "\nStopped after 5 seconds. Is there a loop that never ends?"; }
        // the processor limit ends a busy loop a second before the clock does
        else if (status == QProcess::CrashExit && (code == SIGKILL || code == SIGXCPU)) text += "\nStopped: it ran too long. Is there a loop that never ends?";
        if (status == QProcess::CrashExit && code == 0) code = 1;
        p->deleteLater();
        done(status == QProcess::NormalExit ? code : 1, text);
    });
    QObject::connect(p, &QProcess::errorOccurred, p, [p, done](QProcess::ProcessError e) {
        if (e != QProcess::FailedToStart) return;
        p->deleteLater();
        done(1, "Python could not start.");
    });
    p->start("/usr/bin/python3", {"-c", source.left(30000)});
    timer->start(5000);
}

struct DesktopApp { QString id, name, sub, exec; bool terminal; };
static QList<DesktopApp> desktopApps(const QStringList &blocked) {
    QList<DesktopApp> out;
    QStringList seen;
    for (const QString &dir : {HOME + "/.local/share/applications", QString("/usr/local/share/applications"), QString("/usr/share/applications")}) {
        for (const QString &file : QDir(dir).entryList({"*.desktop"}, QDir::Files)) {
            if (seen.contains(file)) continue;
            seen << file;
            QMap<QString, QString> e;
            bool main = false;
            for (const auto &raw : lines(fileText((dir + "/" + file).toStdString()))) {
                QString l = QString::fromStdString(raw).trimmed();
                if (l.startsWith('[')) { main = l == "[Desktop Entry]"; continue; }
                int eq = l.indexOf('=');
                if (main && eq > 0) e[l.left(eq).trimmed()] = l.mid(eq + 1).trimmed();
            }
            if (e["Type"] != "Application" || e["NoDisplay"] == "true" || e["Hidden"] == "true") continue;
            if (!e["OnlyShowIn"].isEmpty() && !e["OnlyShowIn"].split(';').contains("Feather")) continue;
            if (e["NotShowIn"].split(';').contains("Feather")) continue;
            QStringList args = QProcess::splitCommand(e["Exec"]);
            if (args.isEmpty() || blocked.contains(args[0].section('/', -1))) continue;
            if (e["Categories"].split(';').contains("Game")) continue;  // games are opened from Games, where their time is counted
            out << DesktopApp{file, e["Name"], e["Comment"].isEmpty() ? QString("Installed app") : e["Comment"], e["Exec"], e["Terminal"] == "true"};
        }
    }
    std::sort(out.begin(), out.end(), [](const DesktopApp &a, const DesktopApp &b) { return a.name.compare(b.name, Qt::CaseInsensitive) < 0; });
    return out;
}

static QString notePath(const QString &name, QString *clean) {
    QString n;
    for (QChar c : name)
        if (c.isLetterOrNumber() || c == ' ' || c == '-' || c == '_') n += c;
    n = n.trimmed().left(60);
    *clean = n;
    if (n.isEmpty()) return {};
    QDir().mkpath(HOME + "/Documents/Notes");
    return HOME + "/Documents/Notes/" + n + ".txt";
}

static const QMap<QString, QString> NAMES = {{"arena", "Arena"}, {"rewards", "Rewards"}, {"academic", "Academic"}, {"ilm", "Ilm"}, {"build", "Build"}, {"learn", "Learn"}, {"quran", "Qur'an"},
                                             {"code", "Code"}, {"notes", "Notes"}, {"parent", "Parent"}, {"browser", "Browser"}, {"settings", "Settings"}, {"screentime", "Screen Time"}, {"games", "Games"}, {"files", "Files"}, {"music", "Music"}};

// apps installed as packages of their own, looked up again whenever the launcher or the shelf asks
static std::vector<Package> &shellPackages(bool again = false) {
    static std::vector<Package> list = scanPackages(appsRoot());
    static std::string seen = packageSignature(appsRoot());
    if (again && seen != packageSignature(appsRoot())) seen = packageSignature(appsRoot()), list = scanPackages(appsRoot());
    return list;
}
static const Package *packageFor(const QString &id) {
    for (auto &p : shellPackages())
        if (QString::fromStdString(p.id) == id) return &p;
    return nullptr;
}
static QString appName(const QString &id) {
    if (NAMES.contains(id)) return NAMES[id];
    const Package *p = packageFor(id);
    return p ? QString::fromStdString(p->name) : QString();
}

static void setRole(QWindow *w, const char *role) {
    auto *x = qGuiApp->nativeInterface<QNativeInterface::QX11Application>();
    if (!x) return;
    xcb_connection_t *c = x->connection();
    auto atom = [c](const char *name) {
        auto *r = xcb_intern_atom_reply(c, xcb_intern_atom(c, 0, strlen(name), name), nullptr);
        xcb_atom_t a = r ? r->atom : (xcb_atom_t)XCB_ATOM_NONE;
        free(r);
        return a;
    };
    xcb_change_property(c, XCB_PROP_MODE_REPLACE, w->winId(), atom("WM_WINDOW_ROLE"), XCB_ATOM_STRING, 8, strlen(role), role);
    uint32_t all = 0xFFFFFFFF;  // shown on every workspace
    xcb_change_property(c, XCB_PROP_MODE_REPLACE, w->winId(), atom("_NET_WM_DESKTOP"), XCB_ATOM_CARDINAL, 32, 1, &all);
    xcb_flush(c);
}

// puts a window on one workspace before it is first shown
static void onDesktop(QWindow *w, int desktop) {
    auto *x = qGuiApp->nativeInterface<QNativeInterface::QX11Application>();
    if (!x) return;
    xcb_connection_t *c = x->connection();
    auto *r = xcb_intern_atom_reply(c, xcb_intern_atom(c, 0, 15, "_NET_WM_DESKTOP"), nullptr);
    if (!r) return;
    uint32_t value = desktop;
    w->create();
    xcb_change_property(c, XCB_PROP_MODE_REPLACE, w->winId(), r->atom, XCB_ATOM_CARDINAL, 32, 1, &value);
    free(r);
    xcb_flush(c);
}

// an X atom by name, asked for once
static xcb_atom_t xatom(const char *name) {
    static QHash<QByteArray, xcb_atom_t> known;
    auto it = known.constFind(name);
    if (it != known.constEnd()) return *it;
    auto *x = qGuiApp->nativeInterface<QNativeInterface::QX11Application>();
    if (!x) return XCB_ATOM_NONE;
    xcb_connection_t *c = x->connection();
    auto *r = xcb_intern_atom_reply(c, xcb_intern_atom(c, 0, strlen(name), name), nullptr);
    const xcb_atom_t a = r ? r->atom : (xcb_atom_t)XCB_ATOM_NONE;
    free(r);
    known.insert(name, a);
    return a;
}
static QByteArray xprop(xcb_window_t w, const char *what) {
    auto *x = qGuiApp->nativeInterface<QNativeInterface::QX11Application>();
    QByteArray out;
    if (!x) return out;
    xcb_connection_t *c = x->connection();
    if (auto *r = xcb_get_property_reply(c, xcb_get_property(c, 0, w, xatom(what), XCB_GET_PROPERTY_TYPE_ANY, 0, 1024), nullptr)) {
        out = QByteArray(static_cast<const char *>(xcb_get_property_value(r)), xcb_get_property_value_length(r));
        free(r);
    }
    return out;
}
static QList<quint32> xlist(xcb_window_t w, const char *what) {
    const QByteArray raw = xprop(w, what);
    QList<quint32> out;
    for (int i = 0; i + 4 <= raw.size(); i += 4) {
        quint32 v;
        memcpy(&v, raw.constData() + i, 4);
        out << v;
    }
    return out;
}
static xcb_window_t xroot() {
    auto *x = qGuiApp->nativeInterface<QNativeInterface::QX11Application>();
    return x ? xcb_setup_roots_iterator(xcb_get_setup(x->connection())).data->root : 0;
}

// the picture of the screen, handed to the screenshot bar
class ShotImage : public QQuickImageProvider {
public:
    explicit ShotImage(const QImage *img) : QQuickImageProvider(QQuickImageProvider::Image), img(img) {}
    QImage requestImage(const QString &, QSize *size, const QSize &) override {
        if (size) *size = img->size();
        return *img;
    }
private:
    const QImage *img;
};

class Shell : public QObject {
    Q_OBJECT
public:
    QQmlEngine engine;
    QQmlPropertyMap S, M;
    QMap<QString, QQuickView *> views, apps;
    QJsonObject state;
    QMap<QString, QByteArray> seen;
    QList<DesktopApp> found;
    int W, H, X, Y, ws = 0, shots = 0;
    bool light = false;   // the white theme
    bool fsUser = false, onBreak = false, locked = false, live = false, composited = true;
    QString openPanel, active, front, lastMessage;
    QMap<QString, quint32> winOf;   // one window of each running app, for the shelf to bring forward
    QImage shot;                    // the screen as it was when the screenshot bar opened
    QTimer tuckTimer, lockTimer, beat, clock, activeTimer, shapeTimer, frontTimer, toastTimer, osdTimer;
    QProcess *tune = nullptr;   // the song being played
    QStringList songPaths;
    QString tuneSock;
    quint64 cpuBusy = 0, cpuAll = 0;

    // ---------- corners ----------
    // picom smooths round corners. If it is not running, the corners are cut instead, so nothing shows black.
    static bool compositorRunning() {
        auto *x = qGuiApp->nativeInterface<QNativeInterface::QX11Application>();
        if (!x) return true;
        xcb_connection_t *c = x->connection();
        xcb_intern_atom_reply_t *a = xcb_intern_atom_reply(c, xcb_intern_atom(c, 0, 13, "_NET_WM_CM_S0"), nullptr);
        if (!a) return true;
        xcb_get_selection_owner_reply_t *o = xcb_get_selection_owner_reply(c, xcb_get_selection_owner(c, a->atom), nullptr);
        const bool yes = o && o->owner;
        free(o);
        free(a);
        return yes;
    }
    void roundMask(QQuickView *v, int radius) {
        if (!v) return;
        if (composited || radius <= 0) return v->setMask(QRegion());
        QPainterPath path;
        path.addRoundedRect(QRect(QPoint(0, 0), v->size()), radius, radius);
        v->setMask(QRegion(path.toFillPolygon().toPolygon()));
    }
    int radiusOf(const QString &name) const { return name == "shot" ? 0 : name == "osd" ? OSD_H / 2 : name == "toast" ? 16 : PANEL_R; }
    void watchCompositor() {
        const bool now = compositorRunning();
        if (now == composited) return;
        composited = now;
        for (QQuickView *a : apps) roundApp(a);
        for (const char *n : {"launcher", "quick", "calendar", "toast", "osd"}) roundMask(views.value(n), radiusOf(n));
    }
    QProcess *player = nullptr;
    QString classId;
    double lastPos = 0;
    QStringList classDone;

    Shell() {
        QRect g = QGuiApplication::primaryScreen()->geometry();
        X = g.x(); Y = g.y(); W = g.width(); H = g.height();
        QString user;
        if (const passwd *pw = getpwuid(getuid())) {
            user = QString::fromUtf8(pw->pw_gecos).section(',', 0, 0).trimmed();
            if (user.isEmpty()) user = QString::fromUtf8(pw->pw_name);
        }
        if (!user.isEmpty()) user[0] = user[0].toUpper();
        for (auto kv : {std::pair<const char *, QVariant>{"ws", 0}, {"batt", -1}, {"charging", false}, {"live", false}, {"now", 0}, {"playing", ""},
                        {"net", "off"}, {"fsUser", false}, {"panel", ""}, {"front", ""}, {"quiet", false}, {"running", QStringList()}, {"track", ""}, {"trackAt", -1}, {"paused", false},
                        {"userName", user}, {"toast", ""}, {"osdKind", "sound"}, {"osdLevel", -1}, {"shot", 0}, {"shotWin", QRect()}, {"qpage", ""}})
            M.insert(kv.first, kv.second);
        engine.addImageProvider("art", new Art(SHARE + "/ui"));
        engine.addImageProvider("thumb", new filebox::Thumbs);
        engine.addImageProvider("shot", new ShotImage(&shot));
        engine.rootContext()->setContextProperty("fb", new FileBox(this));
        engine.rootContext()->setContextProperty("S", &S);
        engine.rootContext()->setContextProperty("M", &M);
        engine.rootContext()->setContextProperty("sh", this);
        engine.rootContext()->setContextProperty("uiDir", QUrl::fromLocalFile(SHARE + "/ui").toString());

        make("desktop", QRect(X, Y, W, H), false, 0x2);
        make("shelf", QRect(X, Y + H - SHELF, W, SHELF), false, 0x4);
        views["shelf"]->setFlags(views["shelf"]->flags() | Qt::WindowDoesNotAcceptFocus);
        make("lock", QRect(X, Y, W, H), false, 0);
        for (const char *v : {"desktop", "shelf"}) views[v]->show();
        for (auto *v : views) v->installEventFilter(this);

        connect(&shapeTimer, &QTimer::timeout, this, &Shell::watchCompositor);
        shapeTimer.start(1500);
        watchCompositor();
        frontTimer.setSingleShot(true);
        connect(&frontTimer, &QTimer::timeout, this, &Shell::refreshFront);
        tuckTimer.setSingleShot(true);
        connect(&tuckTimer, &QTimer::timeout, this, [this] { if (fsUser && openPanel.isEmpty()) tuck(true); });
        toastTimer.setSingleShot(true);
        connect(&toastTimer, &QTimer::timeout, this, [this] { dropView("toast"); });
        osdTimer.setSingleShot(true);
        connect(&osdTimer, &QTimer::timeout, this, [this] { dropView("osd"); });
        connect(&lockTimer, &QTimer::timeout, this, &Shell::holdLock);
        lockTimer.start(700);
        connect(&beat, &QTimer::timeout, this, &Shell::heartbeat);
        beat.start(2000);
        heartbeat();
        connect(&clock, &QTimer::timeout, this, [this] { M.insert("now", QDateTime::currentSecsSinceEpoch()); });
        M.insert("now", QDateTime::currentSecsSinceEpoch());
        clock.start(5000);
        connect(&activeTimer, &QTimer::timeout, this, &Shell::watchActive);
        activeTimer.start(2000);
        control();
        watchWorkspace();
    }

    QQuickView *view(const QString &name, const QString &arg) {
        auto *v = new QQuickView(&engine, nullptr);
        v->setTextRenderType(QQuickWindow::NativeTextRendering);
        v->setResizeMode(QQuickView::SizeRootObjectToView);
        v->setInitialProperties({{"view", name}, {"arg", arg}});
        return v;
    }
    void load(QQuickView *v) {
        v->setSource(QUrl::fromLocalFile(SHARE + "/qml/Root.qml"));
        for (const auto &e : v->errors()) fprintf(stderr, "qml: %s\n", qPrintable(e.toString()));
    }
    void make(const QString &name, const QRect &r, bool clear, int type) {
        QQuickView *v = view(name, "");
        Qt::WindowFlags flags = Qt::FramelessWindowHint;
        if (!type) flags |= Qt::X11BypassWindowManagerHint;
        v->setFlags(flags);
        v->setTitle("Feather");
        if (type) v->setProperty("_q_xcb_wm_window_type", type);
        v->setColor(clear ? QColor(0, 0, 0, 0) : QColor("#0a110e"));
        v->setGeometry(r);
        v->setMinimumSize(r.size());
        v->setMaximumSize(r.size());
        load(v);
        v->create();
        if (type) setRole(v, "feather-chrome");
        views[name] = v;
    }

    // ---------- state from featherd ----------
    void heartbeat() {
        // While this request is out, another is not started: a slow answer must not pile up.
        daemonAsk(this, "heartbeat", {{"break", onBreak}, {"app", active}}, [this](bool ok, const QJsonValue &v) {
            if (ok) return apply(v.toObject());
            fprintf(stderr, "heartbeat refused: %s\n", qPrintable(v.toString()));
            refresh();  // still draw the desktop, even if this report was refused
        }, 10000);
    }
    Q_INVOKABLE void refresh() {
        daemonAsk(this, "state", {}, [this](bool ok, const QJsonValue &v) { if (ok) apply(v.toObject()); }, 10000);
    }
    void apply(QJsonObject next) {
        if (onBreak && next["lock"].toString().isEmpty()) next["lock"] = "break";
        state = next;
        // only what changed is sent on, so typing and hovering are never disturbed
        // counted time moves every two seconds but is shown in minutes: passing the seconds on would redraw the screen all day
        QJsonObject shown = next;
        shown["used"] = next["used"].toInt() / 60 * 60;
        QJsonObject hours = next["hours"].toObject();
        for (const QString &hour : hours.keys()) hours[hour] = int(hours[hour].toDouble()) / 60 * 60;
        shown["hours"] = hours;
        for (auto it = shown.begin(); it != shown.end(); ++it) {
            QByteArray text = QJsonDocument(QJsonArray{it.value()}).toJson(QJsonDocument::Compact);
            if (seen.value(it.key()) == text) continue;
            seen[it.key()] = text;
            S.insert(it.key(), it.value().toVariant());
        }
        if ((next["mode"].toString() == "light") != light) {  // the window frames follow the theme
            light = !light;
            writeOpenbox(fsUser, light);
            spawnDetached({"openbox", "--reconfigure"});
        }
        const QJsonObject newest = next["messages"].toArray().first().toObject();
        if (newest["id"].toString() != lastMessage) {
            const bool first = lastMessage.isNull();
            lastMessage = newest["id"].toString().isEmpty() ? QString("") : newest["id"].toString();
            if (!first && !newest["read"].toBool() && !newest["text"].toString().isEmpty()) note(newest["text"].toString());
        }
        M.insert("net", netState());
        bool charging = false;
        int b = batteryLevel(&charging);
        M.insert("batt", b);
        M.insert("charging", charging);
        if (!live) { live = true; M.insert("live", true); }
        setLocked(!next["lock"].toString().isEmpty());
    }

    // ---------- requests from the screens ----------
    Q_INVOKABLE void call(const QString &op, const QVariantMap &args, const QJSValue &callback) {
        QJsonObject a = QJsonObject::fromVariantMap(args);
        Done reply = [this, callback](bool ok, const QJsonValue &v) {
            QJSValue f = callback;
            if (f.isCallable()) f.call({QJSValue(ok), engine.toScriptValue(v.toVariant())});
        };
        static const QStringList daemonOps = {"state", "file_opened", "lesson", "answer", "reading_start", "reading_done", "claim", "exchange", "buy", "quest_done",
                                              "wall", "mode", "puzzle_solved", "note_read", "check_tick", "check_send", "update_check", "update_now", "game_start", "read_messages", "clear_messages", "parent_here", "child_unlock", "class_download", "exam_start", "exam_answer", "exam_finish", "battle_start", "battle_answer", "battle_quit", "net_list",
                                              "net_connect", "bt_list", "bt_power", "bt_toggle", "brightness", "power"};
        if (daemonOps.contains(op)) {
            static const QStringList quiet = {"state", "net_list", "bt_list", "lesson", "brightness", "child_unlock"};
            daemonAsk(this, op, a, [this, reply, op](bool ok, const QJsonValue &v) {
                if (!quiet.contains(op)) refresh();
                reply(ok, v);
            });
            return;
        }
        if (op == "sys.class") {
            playClass(a["id"].toString(), reply);
        } else if (op == "sys.run") {
            execute(this, a["code"].toString().left(20000), [this, reply](int code, QString text) {
                text = text.left(8000);
                auto tell = [this, reply, text](int gained) {
                    reply(true, QJsonObject{{"out", text}, {"gained", gained}});
                    refresh();
                };
                if (code != 0 || text.trimmed().isEmpty()) return tell(0);
                daemonAsk(this, "code_ok", {}, [tell](bool ok, const QJsonValue &v) { tell(ok ? v.toObject()["gained"].toInt() : 0); });
            });
        } else if (op == "sys.trial") {
            runTrial(a["id"].toString(), a["code"].toString().left(20000), reply);
        } else if (op == "sys.volume") {
            int value = a.contains("value") ? std::max(0, a["value"].toInt()) : -1;
            std::thread([this, value, reply] {
                int got = volume(value);
                QMetaObject::invokeMethod(this, [got, reply] { reply(true, got < 0 ? QJsonValue() : QJsonValue(got)); });
            }).detach();
        } else if (op == "sys.plan") {
            reply(true, QJsonDocument::fromJson(QByteArray::fromStdString(fileText((SHARE + "/data/plan.json").toStdString()))).array());
        } else if (op == "sys.ayat") {
            reply(true, QJsonDocument::fromJson(QByteArray::fromStdString(fileText((SHARE + "/data/ayat.json").toStdString()))).array());
        } else if (op == "sys.notes") {
            QStringList n = QDir(HOME + "/Documents/Notes").entryList({"*.txt"}, QDir::Files, QDir::Name);
            for (QString &x : n) x.chop(4);
            reply(true, QJsonArray::fromStringList(n));
        } else if (op == "sys.note_read" || op == "sys.note_save") {
            QString name, path = notePath(a["name"].toString(), &name);
            if (path.isEmpty()) return reply(false, QString("Give the note a name."));
            QFile f(path);
            bool save = op == "sys.note_save";
            if (!f.open(save ? QIODevice::WriteOnly : QIODevice::ReadOnly)) return reply(false, QString("Feather could not do that."));
            if (save) { f.write(a["text"].toString().left(100000).toUtf8()); reply(true, name); }
            else reply(true, QString::fromUtf8(f.read(400000)));
        } else
            reply(false, QString("Unknown request."));
    }

    // ---------- video classes ----------
    // mpv plays the video. Once a second it is asked where it is, and featherd adds up what was really played.
    void playClass(const QString &id, Done reply) {
        if (player) return reply(false, QString("Close the class that is open first."));
        if (!onPath("mpv")) return reply(false, QString("The video player is not installed."));
        daemonAsk(this, "class_open", {{"id", id}}, [this, id, reply](bool ok, const QJsonValue &v) {
            if (!ok) return reply(false, v);
            if (player) return reply(false, QString("Close the class that is open first."));
            QJsonObject o = v.toObject();
            const char *run = std::getenv("XDG_RUNTIME_DIR");
            QString sock = QString::fromLocal8Bit(run && *run ? run : "/tmp") + "/feather-class-" + QString::number(QRandomGenerator::system()->generate()) + ".sock";
            player = new QProcess(this);
            classId = id;
            lastPos = o["at"].toDouble();
            auto *link = new QLocalSocket(player);
            auto *poll = new QTimer(player);
            auto state = std::make_shared<QJsonObject>();
            connect(link, &QLocalSocket::readyRead, this, [this, link, state] {
                while (link->canReadLine()) {
                    QJsonObject line = QJsonDocument::fromJson(link->readLine()).object();
                    int n = line["request_id"].toInt();
                    if (n < 1 || n > 5) continue;
                    static const char *names[] = {"", "pos", "duration", "pause", "end", "hidden"};
                    (*state)[names[n]] = line["data"];
                    if (n != 5) continue;   // the last answer of the round
                    if ((*state)["hidden"].toBool() && !(*state)["pause"].toBool()) link->write("{\"command\":[\"set_property\",\"pause\",true]}\n");
                    classTick(*state);
                }
            });
            connect(poll, &QTimer::timeout, this, [link, sock] {
                if (link->state() == QLocalSocket::UnconnectedState) return link->connectToServer(sock);
                if (link->state() != QLocalSocket::ConnectedState) return;
                int n = 0;
                for (const char *p : {"time-pos", "duration", "pause", "eof-reached", "window-minimized"})
                    link->write("{\"command\":[\"get_property\",\"" + QByteArray(p) + "\"],\"request_id\":" + QByteArray::number(++n) + "}\n");
            });
            auto gone = [this, sock] {
                if (!player) return;
                player->deleteLater();
                player = nullptr;
                QFile::remove(sock);
                M.insert("playing", "");
                refresh();
            };
            connect(player, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this, gone);
            connect(player, &QProcess::errorOccurred, this, [gone](QProcess::ProcessError e) { if (e == QProcess::FailedToStart) gone(); });
            QStringList args{"--no-config", "--no-terminal", "--load-scripts=no", "--osc=yes", "--ytdl=no", "--no-input-default-bindings",
                             "--input-conf=" + SHARE + "/config/class-input.conf", "--input-ipc-server=" + sock, "--keep-open=yes",
                             "--force-window=yes", "--hwdec=auto-safe", "--profile=fast", "--autofit=80%", "--x11-name=FeatherClass",
                             "--title=Class: " + o["title"].toString().remove('$'), "--start=" + QString::number(o["at"].toDouble(), 'f', 1),
                             "--", o["path"].toString()};
            player->start(QString::fromStdString(systemTool("mpv")), args);
            poll->start(1000);
            M.insert("playing", id);
            reply(true, o);
        });
    }
    void classTick(const QJsonObject &state) {
        if (!state["pos"].isDouble() || !player) return;
        double pos = state["pos"].toDouble(), from = lastPos;
        if (pos < from || pos - from > 1.4 || state["hidden"].toBool()) from = pos;  // a jump, or playing unseen, is not watching
        lastPos = pos;
        QString id = classId;
        daemonAsk(this, "class_report", {{"id", id}, {"from", from}, {"to", pos}, {"duration", state["duration"].toDouble()}},
                  [this, id](bool ok, const QJsonValue &v) {
                      if (!ok) return;
                      QJsonObject o = v.toObject();
                      bool finished = o["done"].toBool() && !classDone.contains(id);
                      if (o["done"].toBool()) classDone << id;
                      emit classProgress(id, o["percent"].toInt(), o["done"].toBool());
                      if (finished) { note("You watched the whole class"); refresh(); }
                  });
        if (state["end"].toBool() && player) player->terminate();
    }
    void stopClass() {
        if (player) player->terminate();
    }

    void runTrial(const QString &id, const QString &source, Done reply) {
        // The rules service picks the inputs and judges the answers; only the running happens here.
        daemonAsk(this, "trial_start", {{"id", id}}, [this, id, source, reply](bool ok, const QJsonValue &v) {
            if (!ok) return reply(false, v);
            QString key = v.toObject()["key"].toString(), mark = "@" + QString::number(QRandomGenerator::system()->generate64(), 16);
            QString program = source + "\n\nfor _a in " + v.toObject()["py"].toString() + ":\n    print('" + mark + "', repr(solve(_a)))\n";
            execute(this, program, [this, id, key, mark, reply](int, QString text) {
                QJsonArray results;
                QStringList other;
                for (const QString &line : text.split('\n')) {
                    if (line.startsWith(mark + " ")) results.append(line.mid(mark.size() + 1));
                    else other << line;
                }
                daemonAsk(this, "trial_check", {{"id", id}, {"key", key}, {"outputs", results}}, [this, other, reply](bool ok, const QJsonValue &v) {
                    if (!ok) return reply(false, v);
                    QJsonObject o = v.toObject();
                    o["out"] = other.join('\n').trimmed().left(4000);
                    refresh();
                    reply(true, o);
                });
            });
        });
    }

    // {id: [name, note]} of the installed app packages
    Q_INVOKABLE QVariantMap packageApps() {
        QVariantMap out;
        for (auto &p : shellPackages(true)) out.insert(QString::fromStdString(p.id), QStringList{QString::fromStdString(p.name), QString::fromStdString(p.note)});
        return out;
    }
    // how to show one: a learning app uses Feather's lesson screen, a game brings its own
    Q_INVOKABLE QVariantMap package(const QString &id) {
        const Package *p = packageFor(id);
        if (!p) return {};
        return {{"type", QString::fromStdString(p->type)}, {"qml", p->qml.empty() ? QString() : QUrl::fromLocalFile(QString::fromStdString(p->dir + "/" + p->qml)).toString()}};
    }
    Q_INVOKABLE QVariantList appList() {
        found = desktopApps(blocked());
        QVariantList out;
        for (const auto &a : found) out << QVariantMap{{"id", a.id}, {"name", a.name}, {"sub", a.sub}, {"desktop", true}};
        return out;
    }
    Q_INVOKABLE void launch(const QString &id) {
        for (const auto &a : found) {
            if (a.id != id) continue;
            QStringList args = QProcess::splitCommand(a.exec);
            args.removeIf([](const QString &x) { return x.size() == 2 && x[0] == '%'; });
            if (a.terminal) args = QStringList{"x-terminal-emulator", "-e"} + args;
            std::vector<std::string> v;
            for (const QString &x : args) v.push_back(x.toStdString());
            if (!blocked().contains(args.value(0).section('/', -1))) spawnDetached(v, HOME.toStdString());
            return;
        }
        note("That app is not allowed.");
    }
    QStringList blocked() {
        QStringList out;
        for (const auto &x : state["settings"].toObject()["blocked"].toArray()) out << x.toString();
        return out;
    }

    // a short notice above the shelf, for six seconds
    Q_INVOKABLE void note(const QString &text) {
        emit noted(text.left(160));
        if (locked || M.value("quiet").toBool()) return;
        M.insert("toast", text.left(160));
        if (!views.value("toast")) show("toast", QRect(X + W - GAP - TOAST_W, Y + H - SHELF - GAP - 72, TOAST_W, 72));
        views["toast"]->raise();
        toastTimer.start(6000);
    }

    // which study app holds a topic or an exam ("exam:ID"); the desktop's lesson buttons still say "learn"
    QString studyApp(const QString &arg) {
        if (arg.startsWith("exam:")) {
            for (const auto &e : state["exams"].toArray())
                if (e.toObject()["id"].toString() == arg.mid(5)) {
                    const QString kind = e.toObject()["kind"].toString();
                    return kind == "deeni" ? "ilm" : kind == "extra" ? "build" : "academic";
                }
        }
        const QJsonObject learn = state["learn"].toObject();
        for (const char *app : {"academic", "ilm", "build"})
            for (const auto &x : learn[app].toObject()["subjects"].toArray())
                for (const auto &c : x.toObject()["chapters"].toArray())
                    for (const auto &t : c.toObject()["topics"].toArray())
                        if (t.toObject()["id"].toString() == arg) return app;
        return "academic";
    }

    Q_INVOKABLE void open(const QString &app, const QString &arg = QString()) {
        if (app == "learn") return open(studyApp(arg), arg);
        // Academic and Ilm live on the Ilm tab, Build on the Build tab
        const int tab = app == "academic" || app == "ilm" ? 1 : app == "build" ? 2 : -1;
        if (tab >= 0 && tab != ws) workspace(tab);
        panelClose();
        std::string home = HOME.toStdString();
        static const QMap<QString, QList<QStringList>> external = {
            {"terminal", {{"lxterminal"}, {"roxterm"}, {"xterm", "-fa", "Monospace", "-fs", "12", "-bg", "#05080b", "-fg", "#dff5ea"}, {"x-terminal-emulator"}}}};
        if (external.contains(app)) {
            QStringList stop = blocked();
            for (const QStringList &cmd : external[app]) {
                if (!onPath(cmd[0].toStdString()) || stop.contains(cmd[0])) continue;
                std::vector<std::string> v;
                for (QString x : cmd) v.push_back(x.replace("~", HOME).toStdString());
                spawnDetached(v, home);
                return;
            }
            return note("No app for that is installed.");
        }
        if (appName(app).isEmpty()) return;
        if (app == "browser") {
            static QProcess *browser = nullptr;
            if (browser && browser->state() != QProcess::NotRunning) {
                spawnDetached({"wmctrl", "-a", "Browser"});
                return;
            }
            delete browser;
            browser = new QProcess(this);
            browser->setProcessChannelMode(QProcess::ForwardedChannels);
            browser->start(SHARE + "/bin/feather-browser", light ? QStringList{"--light"} : QStringList{});
            return;
        }
        if (QQuickView *v = apps.value(app); v && v->property("leaving").toBool()) {
            apps.remove(app);
            v->hide();
            v->deleteLater();
        }
        if (QQuickView *v = apps.value(app)) {
            v->setWindowStates(v->windowStates() & ~Qt::WindowMinimized);  // back from the shelf
            v->raise();
            v->requestActivate();
            if (!arg.isEmpty() && v->rootObject()) QMetaObject::invokeMethod(v->rootObject(), "openArg", Q_ARG(QVariant, arg));
            return;
        }
        QQuickView *v = view("app:" + app, arg);
        v->setFlags(Qt::Window | Qt::FramelessWindowHint);   // Feather draws its own title bar, smooth at any size
        v->setTitle(appName(app));
        v->setColor(QColor(0, 0, 0, 0));
        v->setMinimumSize(QSize(520, 360));
        v->setGeometry(appRect());
        load(v);
        if (tab >= 0) onDesktop(v, tab);
        v->installEventFilter(this);
        apps[app] = v;
        connect(v, &QWindow::visibleChanged, this, [this, app, v](bool visible) {
            if (visible || apps.value(app) != v) return;
            apps.remove(app);
            frontTimer.start(80);
            v->deleteLater();  // a closed app gives its memory back
        });
        v->show();
        roundApp(v);
        v->requestActivate();
        frontTimer.start(80);
        daemonAsk(this, "opened", {{"name", appName(app)}}, [](bool, const QJsonValue &) {});  // for the parent's list of openings
    }

    // ---------- Feather's own windows ----------
    QRect appRect() const {
        const int sh = H - (fsUser ? 0 : SHELF);
        const int w = std::min(WIN_MAX_W, W - 96), h = sh - 40;
        return QRect(X + (W - w) / 2, Y + 20, w, h);
    }
    void roundApp(QQuickView *v) { roundMask(v, v->property("maxed").toBool() ? 0 : WIN_R); }
    Q_INVOKABLE void winClose(const QString &app) { if (auto *v = apps.value(app)) v->close(); }
    Q_INVOKABLE void winMin(const QString &app) {
        if (auto *v = apps.value(app)) v->showMinimized();
        frontTimer.start(80);
    }
    // maximise: the whole screen above the shelf; again puts it back
    Q_INVOKABLE void winMax(const QString &app) {
        QQuickView *v = apps.value(app);
        if (!v) return;
        const bool big = !v->property("maxed").toBool();
        if (big) v->setProperty("normal", v->geometry());
        v->setProperty("maxed", big);
        v->setGeometry(big ? QRect(X, Y, W, H - (fsUser ? 0 : SHELF)) : v->property("normal").toRect());
        roundApp(v);
        if (v->rootObject()) QMetaObject::invokeMethod(v->rootObject(), "setMaxed", Q_ARG(QVariant, big));
        v->raise();
        frontTimer.start(80);
    }
    Q_INVOKABLE void winDrag(const QString &app) {
        QQuickView *v = apps.value(app);
        if (!v) return;
        if (v->property("maxed").toBool()) winMax(app);
        v->startSystemMove();
    }
    Q_INVOKABLE void winResize(const QString &app, int edges) {
        QQuickView *v = apps.value(app);
        if (v && !v->property("maxed").toBool()) v->startSystemResize(Qt::Edges(edges));
    }

    // ---------- the shelf: what is running and what is in front ----------
    static xcb_window_t activeWindow() {
        const QList<quint32> a = xlist(xroot(), "_NET_ACTIVE_WINDOW");
        return a.isEmpty() ? 0 : a[0];
    }
    QString idOf(xcb_window_t w) const {
        for (auto it = apps.begin(); it != apps.end(); ++it)
            if (it.value()->winId() == w) return it.key();
        const QList<quint32> type = xlist(w, "_NET_WM_WINDOW_TYPE");
        if (type.contains(xatom("_NET_WM_WINDOW_TYPE_DOCK")) || type.contains(xatom("_NET_WM_WINDOW_TYPE_DESKTOP"))) return {};
        const QList<QByteArray> cls = xprop(w, "WM_CLASS").split('\0');
        const QString low = (cls.size() > 1 ? QString::fromUtf8(cls[1]) : QString()).toLower();
        if (low.isEmpty() || low == "feather") return {};
        if (low.contains("term")) return "terminal";
        if (low == "featherclass" || low == "mpv") return "videos";
        if (low.contains("browser")) return "browser";
        return "program";
    }
    void refreshFront() {
        QMap<QString, quint32> now;
        for (quint32 w : xlist(xroot(), "_NET_CLIENT_LIST")) {
            const QString id = idOf(w);
            if (!id.isEmpty()) now[id] = w;
        }
        winOf = now;
        const xcb_window_t a = activeWindow();
        const QString id = a ? idOf(a) : QString();
        if (M.value("running").toStringList() != QStringList(now.keys())) M.insert("running", QStringList(now.keys()));
        // a panel closes when another window is brought forward
        if (id != front && !openPanel.isEmpty() && !id.isEmpty()) panelClose();
        front = id;
        M.insert("front", id);
    }
    // a press on a shelf icon: open it, bring it forward, or tuck it away if it is already in front
    Q_INVOKABLE void shelfApp(const QString &id) {
        panelClose();
        if (QQuickView *v = apps.value(id); v && !v->property("leaving").toBool()) {
            const bool down = v->windowStates() & Qt::WindowMinimized;
            if (front == id && !down) return winMin(id);
            return open(id);
        }
        if (winOf.contains(id) && id != "browser") {
            spawnDetached({"wmctrl", "-i", "-a", "0x" + QString::number(winOf[id], 16).toStdString()});
            return;
        }
        open(id);
    }
    // full screen hides the shelf; the pointer at the bottom edge brings it back
    void tuck(bool hidden) {
        QQuickView *v = views["shelf"];
        v->setPosition(X, Y + H - (hidden ? 2 : SHELF));
        if (!hidden) v->raise();
    }

    // ---------- panels above the shelf, made when opened and freed when closed ----------
    QQuickView *show(const QString &name, const QRect &r) {
        QQuickView *v = view(name, "");
        v->setFlags(Qt::FramelessWindowHint | Qt::X11BypassWindowManagerHint | (name == "toast" || name == "osd" ? Qt::WindowDoesNotAcceptFocus : Qt::Widget));
        v->setTitle("Feather");
        v->setColor(QColor(0, 0, 0, 0));
        v->setGeometry(r);
        views[name] = v;   // before loading: the screen reports its height as it loads
        v->installEventFilter(this);
        load(v);
        v->create();
        roundMask(v, radiusOf(name));
        v->show();
        v->raise();
        return v;
    }
    void dropView(const QString &name) {
        if (QQuickView *v = views.take(name)) {
            v->removeEventFilter(this);
            v->hide();
            v->deleteLater();
        }
    }
    QRect panelRect(const QString &name) const {
        const int bottom = Y + H - SHELF - GAP, room = H - SHELF - 2 * GAP;
        if (name == "launcher") {
            const int w = std::min(LAUNCH_W, W - 2 * GAP), h = std::min(LAUNCH_H, room);
            return QRect(X + GAP, bottom - h, w, h);
        }
        const int h = std::min(480, room);
        return QRect(X + W - GAP - QUICK_W, bottom - h, QUICK_W, h);
    }
    // a panel grows and shrinks with what it shows, keeping its lower edge above the shelf
    Q_INVOKABLE void panelSize(const QString &name, int height) {
        QQuickView *v = views.value(name);
        if (!v || height < 1) return;
        const int h = std::min(height, H - SHELF - 2 * GAP);
        const int y = name == "toast" && views.value("quick") ? views.value("quick")->y() - GAP - h : Y + H - SHELF - GAP - h;
        if (v->height() == h && v->y() == y) return;
        v->setGeometry(v->x(), y, v->width(), h);
        roundMask(v, radiusOf(name));
    }
    Q_INVOKABLE void panel(const QString &name, const QString &page = QString()) {
        if (locked) return;
        const bool same = openPanel == name && M.value("qpage").toString() == page;
        panelClose();
        if (same) return;
        if (fsUser) tuck(false);
        dropView("toast");
        openPanel = name;
        M.insert("panel", name);
        M.insert("qpage", page);
        QQuickView *v = show(name, panelRect(name));
        v->requestActivate();
        v->setKeyboardGrabEnabled(true);
        v->setMouseGrabEnabled(true);
    }
    Q_INVOKABLE void panelClose() {
        if (openPanel.isEmpty()) return;
        const QString name = openPanel;
        openPanel.clear();
        M.insert("panel", "");
        if (QQuickView *v = views.value(name)) {
            v->setMouseGrabEnabled(false);
            v->setKeyboardGrabEnabled(false);
        }
        dropView(name);
        if (fsUser) tuckTimer.start(900);
    }

    // ---------- screenshots ----------
    // The screen is pictured first, then the bar opens over that picture: the bar is never in the picture.
    Q_INVOKABLE void shotStart() {
        if (locked || views.value("shot")) return;
        panelClose();
        dropView("toast");
        dropView("osd");
        QTimer::singleShot(220, this, [this] {
            if (locked || views.value("shot")) return;
            shot = QGuiApplication::primaryScreen()->grabWindow(0, X, Y, W, H).toImage();
            if (shot.isNull()) return note("The screen could not be pictured.");
            M.insert("shotWin", frontRect());
            M.insert("shot", ++shots);
            QQuickView *v = show("shot", QRect(X, Y, W, H));
            v->requestActivate();
            v->setKeyboardGrabEnabled(true);
            v->setMouseGrabEnabled(true);
        });
    }
    QRect frontRect() const {
        const xcb_window_t w = activeWindow();
        auto *x = qGuiApp->nativeInterface<QNativeInterface::QX11Application>();
        if (!w || !x || idOf(w).isEmpty()) return {};
        xcb_connection_t *c = x->connection();
        auto *g = xcb_get_geometry_reply(c, xcb_get_geometry(c, w), nullptr);
        auto *t = xcb_translate_coordinates_reply(c, xcb_translate_coordinates(c, w, xroot(), 0, 0), nullptr);
        QRect r;
        if (g && t) r = QRect(t->dst_x - X, t->dst_y - Y, g->width, g->height);
        free(g);
        free(t);
        const QList<quint32> e = xlist(w, "_NET_FRAME_EXTENTS");   // left, right, top, bottom
        if (e.size() == 4) r.adjust(-int(e[0]), -int(e[2]), int(e[1]), int(e[3]));
        return r & QRect(0, 0, W, H);
    }
    Q_INVOKABLE void shotSave(int x, int y, int w, int h) {
        const QRect r = QRect(x, y, w, h) & shot.rect();
        if (r.width() < 4 || r.height() < 4) return;
        const QString dir = HOME + "/Pictures/Screenshots";
        QDir().mkpath(dir);
        const QString stem = dir + "/Screenshot " + QDateTime::currentDateTime().toString("yyyy-MM-dd HH.mm.ss");
        QString path = stem + ".png";
        for (int i = 2; QFile::exists(path); ++i) path = stem + " " + QString::number(i) + ".png";
        const bool ok = shot.copy(r).save(path, "PNG");
        shotCancel();
        note(ok ? "Screenshot saved in Pictures, Screenshots" : "The screenshot could not be saved.");
    }
    Q_INVOKABLE void shotCancel() {
        if (QQuickView *v = views.value("shot")) {
            v->setMouseGrabEnabled(false);
            v->setKeyboardGrabEnabled(false);
        }
        dropView("shot");
        shot = QImage();
    }

    // ---------- music: the child's own songs ----------
    Q_INVOKABLE QStringList songs() {
        songPaths.clear();
        QDirIterator it(HOME + "/Music", {"*.mp3", "*.ogg", "*.oga", "*.opus", "*.m4a", "*.aac", "*.flac", "*.wav"}, QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext() && songPaths.size() < 300) songPaths << it.next();
        songPaths.sort(Qt::CaseInsensitive);
        QStringList names;
        for (const QString &p : songPaths) names << QFileInfo(p).completeBaseName();
        return names;
    }
    void musicStop() {
        if (!tune) return;
        QProcess *old = tune;
        tune = nullptr;
        old->disconnect(this);
        connect(old, &QProcess::finished, old, &QObject::deleteLater);
        old->terminate();
        QFile::remove(tuneSock);
        M.insert("track", "");
        M.insert("trackAt", -1);
        M.insert("paused", false);
    }
    Q_INVOKABLE void musicPlay(int at) {
        if (songPaths.isEmpty()) songs();
        if (locked || at < 0 || at >= songPaths.size()) return;
        if (!onPath("mpv") || blocked().contains("mpv")) return note("Music can't play here.");
        musicStop();
        const char *run = std::getenv("XDG_RUNTIME_DIR");
        tuneSock = QString::fromLocal8Bit(run && *run ? run : "/tmp") + "/feather-music-" + QString::number(QRandomGenerator::system()->generate()) + ".sock";
        tune = new QProcess(this);
        connect(tune, &QProcess::finished, this, [this, at](int code, QProcess::ExitStatus how) {
            const bool ended = how == QProcess::NormalExit && code == 0;
            musicStop();
            if (ended && at + 1 < songPaths.size()) musicPlay(at + 1);
        });
        connect(tune, &QProcess::errorOccurred, this, [this](QProcess::ProcessError e) { if (e == QProcess::FailedToStart) musicStop(); });
        tune->start(QString::fromStdString(systemTool("mpv")), {"--no-config", "--no-terminal", "--load-scripts=no", "--no-video", "--audio-display=no", "--ytdl=no",
                                                               "--no-input-default-bindings", "--input-ipc-server=" + tuneSock, "--", songPaths[at]});
        M.insert("track", QFileInfo(songPaths[at]).completeBaseName());
        M.insert("trackAt", at);
        daemonAsk(this, "opened", {{"name", "Music"}}, [](bool, const QJsonValue &) {});
    }
    Q_INVOKABLE void musicToggle() {
        if (!tune) return musicPlay(0);
        auto *link = new QLocalSocket(this);
        const bool pause = !M.value("paused").toBool();
        connect(link, &QLocalSocket::connected, this, [this, link, pause] {
            link->write(QByteArray("{\"command\":[\"set_property\",\"pause\",") + (pause ? "true" : "false") + "]}\n");
            link->flush();
            link->disconnectFromServer();
            link->deleteLater();
            M.insert("paused", pause);
        });
        connect(link, &QLocalSocket::errorOccurred, link, &QObject::deleteLater);
        link->connectToServer(tuneSock);
    }
    Q_INVOKABLE void musicStep(int by) {
        if (songPaths.isEmpty()) songs();
        if (songPaths.isEmpty()) return;
        const int now = M.value("trackAt").toInt(), n = songPaths.size();
        musicPlay(now < 0 ? 0 : (now + by + n) % n);
    }

    // ---------- how the computer is doing ----------
    Q_INVOKABLE QVariantMap laptop() {
        const double GB = 1024.0 * 1024 * 1024;
        const QStringList f = QString::fromStdString(fileText("/proc/stat")).section('\n', 0, 0).split(' ', Qt::SkipEmptyParts);
        quint64 all = 0, idle = 0;
        for (int i = 1; i < f.size() && i < 9; ++i) {
            all += f[i].toULongLong();
            if (i == 4 || i == 5) idle += f[i].toULongLong();
        }
        const quint64 busy = all - idle;
        const double cpu = all > cpuAll && busy >= cpuBusy ? double(busy - cpuBusy) / double(all - cpuAll) : 0;
        cpuBusy = busy;
        cpuAll = all;
        double total = 0, free = 0;
        for (const auto &l : lines(fileText("/proc/meminfo"))) {
            if (l.rfind("MemTotal:", 0) == 0) total = std::atof(l.c_str() + 9) * 1024;
            if (l.rfind("MemAvailable:", 0) == 0) free = std::atof(l.c_str() + 13) * 1024;
        }
        const QStorageInfo disk(HOME);
        QString system = "Linux";
        for (const auto &l : lines(fileText("/etc/os-release")))
            if (l.rfind("PRETTY_NAME=", 0) == 0) system = QString::fromStdString(l.substr(12)).remove('"');
        return {{"cpu", cpu}, {"mem", (total - free) / GB}, {"memTotal", total / GB},
                {"disk", (disk.bytesTotal() - disk.bytesAvailable()) / GB}, {"diskTotal", disk.bytesTotal() / GB},
                {"up", std::atof(fileText("/proc/uptime").c_str())}, {"system", "Feather OS on " + system}};
    }
    // Is there a network, and is it Wi-Fi?
    static QString netState() {
        QString base = "/sys/class/net";
        if (testMode() && std::getenv("FEATHER_SYS_NET")) base = QString::fromLocal8Bit(std::getenv("FEATHER_SYS_NET"));
        QString out = "off";
        for (const QString &d : QDir(base).entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
            const std::string at = (base + "/" + d).toStdString();
            if (d == "lo" || trim(fileText(at + "/operstate")) != "up") continue;
            if (QFileInfo::exists(base + "/" + d + "/wireless") || QFileInfo::exists(base + "/" + d + "/phy80211")) return "wifi";
            if (QFileInfo::exists(base + "/" + d + "/device")) out = "wired";
        }
        return out;
    }

    Q_INVOKABLE void setQuiet(bool quiet) { M.insert("quiet", quiet); if (quiet) dropView("toast"); }
    Q_INVOKABLE void workspace(int n) {
        n = std::max(0, std::min(3, n));
        panelClose();
        spawnDetached({"wmctrl", "-s", std::to_string(n)});
        ws = n;
        M.insert("ws", n);
    }
    Q_INVOKABLE void breakStart() {
        onBreak = true;
        if (live) apply(state);
    }
    Q_INVOKABLE void breakEnd() {
        onBreak = false;
        state["lock"] = "";
        heartbeat();
    }
    Q_INVOKABLE void logout() { spawnDetached({"openbox", "--exit"}); }
    Q_INVOKABLE void fullscreen() {
        fsUser = !fsUser;
        M.insert("fsUser", fsUser);
        writeOpenbox(fsUser, light);
        spawnDetached({"openbox", "--reconfigure"});
        for (auto it = apps.begin(); it != apps.end(); ++it) {
            QQuickView *v = it.value();
            v->setGeometry(v->property("maxed").toBool() ? QRect(X, Y, W, H - (fsUser ? 0 : SHELF)) : appRect());
        }
        panelClose();
        tuck(fsUser);
    }

    static QString writeOpenbox(bool full, bool white = false) {
        QString text = QString::fromStdString(fileText((SHARE + "/config/openbox-rc.xml").toStdString()));
        text.replace("@THEME@", SHARE + (white ? "/config/themes/FeatherLight" : "/config/themes/Feather"));
        text.replace("@TOP@", "0").replace("@RIGHT@", "0");
        text.replace("@BOTTOM@", QString::number(full ? 0 : SHELF)).replace("@LEFT@", "0");
        QDir().mkpath(HOME + "/.config/openbox");
        QString path = HOME + "/.config/openbox/feather-rc.xml";
        QFile f(path);
        if (!f.open(QIODevice::WriteOnly)) return {};
        f.write(text.toUtf8());
        return path;
    }

    // ---------- lock ----------
    void setLocked(bool on) {
        if (on == locked) return;
        locked = on;
        QQuickView *v = views["lock"];
        if (on) {
            panelClose();
            shotCancel();
            dropView("toast");
            dropView("osd");
            stopClass();
            musicStop();
            v->show();
            holdLock();
            emit lockShown();
        } else {
            v->setKeyboardGrabEnabled(false);
            v->setMouseGrabEnabled(false);
            v->hide();
            emit unlocked();
        }
    }
    // a volume or brightness key: change the level, then show the drawer with it
    bool hardwareKey(const QByteArray &cmd) {
        if (cmd.startsWith("volume-")) {
            const int level = hwkeys::volume(cmd.toStdString());
            showLevel("sound", level < 0 ? QVariant() : QVariant(level));
            return true;
        }
        if (cmd == "brightness-up" || cmd == "brightness-down") {
            daemonAsk(this, "brightness_key", {{"step", cmd == "brightness-up" ? 1 : -1}}, [this](bool ok, const QJsonValue &d) {
                showLevel("display", ok && d.isDouble() ? QVariant(d.toInt()) : QVariant());
            });
            return true;
        }
        return false;
    }
    void showLevel(const QString &kind, const QVariant &level) {
        emit keyLevel(kind, level);    // the lock screen shows its own
        if (locked || openPanel == "quick" || views.value("shot")) return;
        M.insert("osdKind", kind);
        M.insert("osdLevel", level.isValid() ? level.toInt() : -1);
        if (!views.value("osd")) show("osd", QRect(X + W - GAP - OSD_W, Y + H - SHELF - GAP - OSD_H, OSD_W, OSD_H));
        views["osd"]->raise();
        osdTimer.start(1600);
    }
    void holdLock() {
        if (!locked) return;
        QQuickView *v = views["lock"];
        v->raise();
        v->requestActivate();
        v->setKeyboardGrabEnabled(true);
        v->setMouseGrabEnabled(true);
    }

    bool eventFilter(QObject *o, QEvent *e) override {
        auto *w = static_cast<QQuickView *>(o);
        if (e->type() == QEvent::KeyPress) {  // while a screen holds the keyboard (lock, search), the keys arrive here
            const int k = static_cast<QKeyEvent *>(e)->key();
            const char *cmd = k == Qt::Key_VolumeUp ? "volume-up" : k == Qt::Key_VolumeDown ? "volume-down" : k == Qt::Key_VolumeMute ? "volume-mute"
                            : k == Qt::Key_MonBrightnessUp ? "brightness-up" : k == Qt::Key_MonBrightnessDown ? "brightness-down" : nullptr;
            if (cmd) return hardwareKey(cmd);
        }
        if (e->type() == QEvent::Close && apps.values().contains(w)) {
            // an app window fades away, then goes; a second press closes it at once
            if (w->property("leaving").toBool()) return false;
            w->setProperty("leaving", true);
            auto *fade = new QPropertyAnimation(w, "opacity", w);
            fade->setDuration(160);
            fade->setEndValue(0.0);
            connect(fade, &QPropertyAnimation::finished, w, [w] { w->hide(); });
            fade->start();
            static_cast<QCloseEvent *>(e)->ignore();
            return true;
        }
        if (e->type() == QEvent::Resize && apps.values().contains(w)) roundApp(w);
        if (e->type() == QEvent::MouseButtonPress) {
            const QPoint at = static_cast<QMouseEvent *>(e)->globalPosition().toPoint();
            if (!openPanel.isEmpty() && w == views.value(openPanel)) {
                // the panel holds the pointer, so presses outside it arrive here too
                if (!w->geometry().contains(at)) {
                    QQuickView *shelf = views["shelf"];
                    const bool onShelf = shelf->geometry().contains(at);
                    panelClose();
                    if (onShelf && shelf->rootObject())
                        QMetaObject::invokeMethod(shelf->rootObject(), "pressAt", Q_ARG(QVariant, at.x() - shelf->x()), Q_ARG(QVariant, at.y() - shelf->y()));
                    return true;
                }
            } else if (w != views.value("shelf") && w != views.value("shot")) {
                panelClose();
                frontTimer.start(80);
            }
        } else if (e->type() == QEvent::KeyPress && static_cast<QKeyEvent *>(e)->key() == Qt::Key_Escape) {
            if (w == views.value("shot")) { shotCancel(); return true; }
            panelClose();
        } else if (e->type() == QEvent::Enter && w == views.value("shelf") && fsUser) {
            tuckTimer.stop();
            tuck(false);
        } else if (e->type() == QEvent::Leave && w == views.value("shelf") && fsUser) {
            tuckTimer.start(700);
        }
        return false;
    }

    // ---------- the rest of the desktop ----------
    void watchWorkspace() {
        // told by the X server when the workspace, the front window or the list of windows changes: nothing is polled
        auto *p = new QProcess(this);
        connect(p, &QProcess::readyReadStandardOutput, this, [this, p] {
            while (p->canReadLine()) {
                QString line = QString::fromUtf8(p->readLine()).trimmed();
                if (line.startsWith("_NET_CURRENT_DESKTOP")) {
                    bool ok = false;
                    int n = line.section('=', -1).trimmed().toInt(&ok);
                    if (ok && n >= 0 && n <= 3) { ws = n; M.insert("ws", n); }
                }
                frontTimer.start(60);
            }
        });
        p->start("xprop", {"-spy", "-root", "_NET_CURRENT_DESKTOP", "_NET_ACTIVE_WINDOW", "_NET_CLIENT_LIST"});
    }
    // which window is in front, asked of the X server itself
    static QString frontWindowClass() {
        auto *x = qGuiApp->nativeInterface<QNativeInterface::QX11Application>();
        if (!x) return {};
        xcb_connection_t *c = x->connection();
        auto read = [c](xcb_window_t w, xcb_atom_t what, xcb_atom_t type) {
            QByteArray out;
            if (auto *r = xcb_get_property_reply(c, xcb_get_property(c, 0, w, what, type, 0, 256), nullptr)) {
                out = QByteArray(static_cast<const char *>(xcb_get_property_value(r)), xcb_get_property_value_length(r));
                free(r);
            }
            return out;
        };
        auto *a = xcb_intern_atom_reply(c, xcb_intern_atom(c, 0, 18, "_NET_ACTIVE_WINDOW"), nullptr);
        if (!a) return {};
        const xcb_atom_t active = a->atom;
        free(a);
        const xcb_window_t root = xcb_setup_roots_iterator(xcb_get_setup(c)).data->root;
        const QByteArray id = read(root, active, XCB_ATOM_WINDOW);
        if (id.size() < 4) return {};
        xcb_window_t window;
        memcpy(&window, id.constData(), 4);
        if (!window) return {};
        const QList<QByteArray> names = read(window, XCB_ATOM_WM_CLASS, XCB_ATOM_STRING).split('\0');
        return names.size() > 1 ? QString::fromUtf8(names[1]) : QString();
    }
    void watchActive() {
        QString name = frontWindowClass();
        if (name.compare("Feather", Qt::CaseInsensitive) == 0) {
            name = "Desktop";
            for (auto it = apps.begin(); it != apps.end(); ++it)
                if (it.value()->isActive()) name = appName(it.key());
        }
        if (player && (name == "mpv" || name == "FeatherClass")) name = "Class";
        if (name == "FeatherBrowser") name = "Browser";
        active = name.left(40);
    }
    void control() {
        // Keyboard shortcuts reach the shell through a small socket in the child's private runtime folder.
        const char *run = std::getenv("XDG_RUNTIME_DIR");
        QString path = (run && *run ? QString::fromLocal8Bit(run) : "/tmp/runtime-" + QString::number(getuid())) + "/feather-shell.sock";
        QLocalServer::removeServer(path);
        auto *server = new QLocalServer(this);
        server->setSocketOptions(QLocalServer::UserAccessOption);
        server->listen(path);
        connect(server, &QLocalServer::newConnection, this, [this, server] {
            QLocalSocket *c = server->nextPendingConnection();
            connect(c, &QLocalSocket::disconnected, c, &QObject::deleteLater);
            connect(c, &QLocalSocket::readyRead, this, [this, c] {
                QByteArray cmd = c->readAll().trimmed();
                c->disconnectFromServer();
                if (hardwareKey(cmd)) return;  // these work on the lock screen too
                if (locked) return;
                if (cmd == "launcher") panel("launcher");
                else if (cmd == "screenshot") shotStart();
                else if (cmd == "lock") breakStart();
                else if (cmd == "fullscreen") fullscreen();
                else if (cmd == "terminal") open("terminal");
                else if (cmd == "escape") { panelClose(); shotCancel(); }
            });
        });
    }

signals:
    void noted(const QString &text);
    void keyLevel(const QString &kind, const QVariant &level);
    void lockShown();
    void unlocked();
    void classProgress(const QString &id, int percent, bool done);
};

// Other apps' notifications show as a toast above the shelf.
class Notifications : public QDBusAbstractAdaptor {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.Notifications")
public:
    Shell *shell;
    Notifications(Shell *s) : QDBusAbstractAdaptor(s), shell(s) {}
public slots:
    uint Notify(const QString &, uint, const QString &, const QString &summary, const QString &, const QStringList &, const QVariantMap &, int) {
        shell->note(summary);
        return 1;
    }
    void CloseNotification(uint) {}
    QStringList GetCapabilities() { return {"body"}; }
    QString GetServerInformation(QString &vendor, QString &version, QString &spec) {
        vendor = "Feather"; version = "2"; spec = "1.2";
        return "Feather";
    }
};

// A notice on top of everything for a few seconds. featherd opens it, so it shows with or without the bars.
static int warning(int argc, char **argv) {
    QQuickWindow::setDefaultAlphaBuffer(true);
    QGuiApplication app(argc, argv);
    for (const QString &f : QDir(SHARE + "/ui/fonts").entryList({"*.ttf"})) QFontDatabase::addApplicationFont(SHARE + "/ui/fonts/" + f);
    QQuickView v;
    v.setFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::X11BypassWindowManagerHint | Qt::WindowDoesNotAcceptFocus | Qt::WindowTransparentForInput);
    v.setColor(Qt::transparent);
    v.rootContext()->setContextProperty("warnTitle", QString::fromLocal8Bit(argv[2]).left(120));
    v.rootContext()->setContextProperty("warnText", QString::fromLocal8Bit(argv[3]).left(300));
    v.setResizeMode(QQuickView::SizeRootObjectToView);
    v.setSource(QUrl::fromLocalFile(SHARE + "/qml/Warn.qml"));
    QRect screen = QGuiApplication::primaryScreen()->geometry();
    v.setGeometry(screen.x() + (screen.width() - 440) / 2, screen.y() + 24, 440, 80);
    QPainterPath round;
    round.addRoundedRect(QRectF(0, 0, 440, 80), 20, 20);
    v.setMask(QRegion(round.toFillPolygon().toPolygon()));  // round corners even with no effects running
    v.show();
    QTimer raise;
    QObject::connect(&raise, &QTimer::timeout, &v, [&v] { v.raise(); });
    raise.start(300);
    QTimer::singleShot(9000, &app, &QCoreApplication::quit);
    return app.exec();
}

// The pictures the login screen (slimski) shows: the wallpaper behind, and a card with the child's picture, name and
// the two boxes slimski types into. Made once by the installer, at this screen's size.
static const int LOGIN_W = 400, LOGIN_H = 380, LOGIN_NAME_Y = 214, LOGIN_PASS_Y = 278, LOGIN_BOX_X = 40, LOGIN_BOX_H = 48;
static int renderLogin(int argc, char **argv) {
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QGuiApplication app(argc, argv);
    for (const QString &f : QDir(SHARE + "/ui/fonts").entryList({"*.ttf"})) QFontDatabase::addApplicationFont(SHARE + "/ui/fonts/" + f);
    const QString out = QString::fromLocal8Bit(argv[2]), size = QString::fromLocal8Bit(argv[3]);
    QString name = QString::fromLocal8Bit(argv[4]).trimmed().left(24);
    const int w = size.section('x', 0, 0).toInt(), h = size.section('x', 1, 1).toInt();
    if (w < 640 || h < 480 || w > 8000 || h > 8000 || name.isEmpty()) return 2;
    name[0] = name[0].toUpper();

    QImage back(w, h, QImage::Format_RGB32);
    back.fill(QColor("#0f1511"));
    {
        QPainter p(&back);
        p.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform | QPainter::TextAntialiasing);
        const QImage wall(SHARE + "/ui/walls/forest.jpg");
        if (!wall.isNull()) {
            const QImage big = wall.scaled(w, h, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
            p.drawImage(0, 0, big, (big.width() - w) / 2, (big.height() - h) / 2, w, h);
        }
        p.fillRect(back.rect(), QColor(5, 9, 7, 140));
        QFont f("Roboto");
        f.setPixelSize(15);
        p.setFont(f);
        p.setPen(QColor(255, 255, 255, 215));
        p.drawText(QRect(0, h - 76, w, 24), Qt::AlignCenter, "Type your password and press Enter");
        p.setPen(QColor(255, 255, 255, 150));
        p.drawText(QRect(0, h - 50, w, 24), Qt::AlignCenter, "Someone else? Press Enter with the password empty, then type your name");
    }
    QImage card(LOGIN_W, LOGIN_H, QImage::Format_ARGB32_Premultiplied);
    card.fill(Qt::transparent);
    {
        QPainter p(&card);
        p.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#1b211d"));
        p.drawRoundedRect(QRectF(0, 0, LOGIN_W, LOGIN_H), 28, 28);
        p.setBrush(QColor("#8ed5ab"));
        p.drawEllipse(QRectF(LOGIN_W / 2 - 48, 28, 96, 96));
        QFont f("Roboto");
        f.setPixelSize(44);
        f.setWeight(QFont::Medium);
        p.setFont(f);
        p.setPen(QColor("#003920"));
        p.drawText(QRect(LOGIN_W / 2 - 48, 28, 96, 96), Qt::AlignCenter, name.left(1));
        f.setPixelSize(22);
        p.setFont(f);
        p.setPen(QColor("#dee4dd"));
        p.drawText(QRect(0, 136, LOGIN_W, 30), Qt::AlignCenter, name);
        f.setPixelSize(12);
        f.setWeight(QFont::Normal);
        p.setFont(f);
        p.setPen(QColor("#c0c9c0"));
        p.drawText(QRect(LOGIN_BOX_X + 4, LOGIN_NAME_Y - 18, 200, 16), Qt::AlignLeft | Qt::AlignVCenter, "Name");
        p.drawText(QRect(LOGIN_BOX_X + 4, LOGIN_PASS_Y - 16, 200, 16), Qt::AlignLeft | Qt::AlignVCenter, "Password");
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#303632"));
        p.drawRoundedRect(QRectF(LOGIN_BOX_X, LOGIN_NAME_Y, LOGIN_W - 2 * LOGIN_BOX_X, LOGIN_BOX_H - 4), 22, 22);
        p.drawRoundedRect(QRectF(LOGIN_BOX_X, LOGIN_PASS_Y + 2, LOGIN_W - 2 * LOGIN_BOX_X, LOGIN_BOX_H), 24, 24);
    }
    QDir().mkpath(out);
    return back.save(out + "/background.png") && card.save(out + "/panel.png") ? 0 : 1;
}

int main(int argc, char **argv) {
    // Nothing the child puts in the environment may load code into the desktop: it is what shows the lock screen.
    for (const char *v : {"QML_IMPORT_PATH", "QML2_IMPORT_PATH", "QT_PLUGIN_PATH", "QT_QPA_PLATFORM_PLUGIN_PATH", "QT_QPA_PLATFORMTHEME",
                          "QT_STYLE_OVERRIDE", "QT_QPA_GENERIC_PLUGINS", "QT_QUICK_CONTROLS_STYLE", "QT_QPA_PLATFORM"})
        if (!testMode()) unsetenv(v);
    qputenv("QML_DISABLE_DISK_CACHE", "1");
    qputenv("QSG_RENDER_LOOP", "basic");  // one render thread for all windows: less memory
    // Drawn by the processor, without OpenGL: about half the memory on this flat design, and no driver to go wrong.
    if (!testMode() || qgetenv("QT_QUICK_BACKEND").isEmpty()) qputenv("QT_QUICK_BACKEND", "software");
    SHARE = QString::fromStdString(envOr("FEATHER_SHARE", "/usr/share/feather"));
    HOME = QDir::homePath();
    if (argc > 1 && std::string(argv[1]) == "--write-openbox") {
        QString path = Shell::writeOpenbox(false);
        puts(qPrintable(path));
        return path.isEmpty() ? 1 : 0;
    }
    if (argc > 3 && std::string(argv[1]) == "--warn") return warning(argc, argv);
    if (argc > 4 && std::string(argv[1]) == "--render-login") return renderLogin(argc, argv);
    bool selfTest = argc > 1 && std::string(argv[1]) == "--self-test";
    if (selfTest) qputenv("QT_QPA_PLATFORM", "offscreen");
    QQuickWindow::setDefaultAlphaBuffer(true);
    QGuiApplication app(argc, argv);
    if (selfTest) {  // used by the installer: can every screen be loaded with this system's Qt?
        // Each screen is built once with nothing to show: some faults only appear when an object is made.
        QQuickWindow window;
        QQmlEngine engine;
        engine.addImageProvider("art", new Art(SHARE + "/ui"));
        engine.setOutputWarningsToStandardError(false);   // empty data makes the bindings complain; that is expected
        QQmlPropertyMap state, local;
        QObject none;
        engine.rootContext()->setContextProperty("S", &state);
        engine.rootContext()->setContextProperty("M", &local);
        engine.rootContext()->setContextProperty("sh", &none);
        FileBox box;
        engine.rootContext()->setContextProperty("fb", &box);
        engine.rootContext()->setContextProperty("uiDir", QUrl::fromLocalFile(SHARE + "/ui").toString());
        int bad = 0;
        for (const QString &f : QDir(SHARE + "/qml").entryList({"*.qml"})) {
            QQmlComponent c(&engine, QUrl::fromLocalFile(SHARE + "/qml/" + f));
            QObject *made = c.isError() || f == "Theme.qml" ? nullptr : c.create();
            for (const auto &e : c.errors()) { fprintf(stderr, "%s\n", qPrintable(e.toString())); ++bad; }
            delete made;
        }
        if (QDir(SHARE + "/qml").entryList({"*.qml"}).isEmpty()) ++bad;
        for (auto &p : scanPackages(appsRoot())) {   // screens that packages bring
            if (p.qml.empty()) continue;
            QQmlComponent c(&engine, QUrl::fromLocalFile(QString::fromStdString(p.dir + "/" + p.qml)));
            QObject *made = c.isError() ? nullptr : c.create();
            for (const auto &e : c.errors()) { fprintf(stderr, "%s\n", qPrintable(e.toString())); ++bad; }
            delete made;
        }
        puts(bad ? "Screens: FAILED" : "Screens: all load");
        return bad ? 1 : 0;
    }
    app.setApplicationName("Feather");
    app.setQuitOnLastWindowClosed(false);
    for (const QString &f : QDir(SHARE + "/ui/fonts").entryList({"*.ttf"})) QFontDatabase::addApplicationFont(SHARE + "/ui/fonts/" + f);
    QFont font("Roboto");
    font.setPixelSize(15);
    app.setFont(font);
    Shell shell;
    new Notifications(&shell);
    QDBusConnection bus = QDBusConnection::sessionBus();
    bus.registerObject("/org/freedesktop/Notifications", &shell, QDBusConnection::ExportAdaptors);
    bus.registerService("org.freedesktop.Notifications");
    return app.exec();
}

#include "shell.moc"
