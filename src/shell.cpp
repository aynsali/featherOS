// The Feather desktop: Qt Quick windows run as the child inside an X11 session. No browser engine.
// It can do nothing the child account could not do. Rules, XP and coins live in featherd.
#include "files.hpp"
#include "hwkeys.hpp"
#include "art.h"
#include "common.hpp"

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
#include <thread>
#include <xcb/xcb.h>

// The frame is a thin bezel (EDGE) with the bar on the right. The island hangs from the top one and the dock rises
// from the bottom one, both over the wallpaper. TOP and BOTTOM are the room app windows leave for them.
static const int RAIL = 60, EDGE = 12, TOP = 48, BOTTOM = 78, DOCK_H = 116, DOCK_W = 880, POP_W = 320, ISL_W = 760, ISL_OPEN = 360, CORNER = 30, OSD_W = 130;
// a Feather window as the design draws it: 24 px inside the screen, 44 below its top, 78 above its bottom
static const int WIN_SIDE = 24, WIN_TOP = 44, WIN_MAX_W = 1080, WIN_R = 30;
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
                                             {"code", "Code"}, {"notes", "Notes"}, {"parent", "Parent"}, {"browser", "Browser"}, {"settings", "Settings"}, {"screentime", "Screen Time"}, {"games", "Games"}, {"files", "Files"}};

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

class Shell : public QObject {
    Q_OBJECT
public:
    QQmlEngine engine;
    QQmlPropertyMap S, M;
    QMap<QString, QQuickView *> views, apps;
    QJsonObject state;
    QMap<QString, QByteArray> seen;
    QList<DesktopApp> found;
    int W, H, X, Y, ws = 0;
    bool light = false;   // the white theme
    bool fs = false, fsUser = false, maxed = false, launcherOpen = false, onBreak = false, locked = false, pinned = false, live = false;
    QString popKind, active;
    QTimer popTimer, lockTimer, beat, clock, activeTimer, shapeTimer, frontTimer;
    QProcess *tune = nullptr;   // the song being played
    QStringList songPaths;
    QString tuneSock;
    quint64 cpuBusy = 0, cpuAll = 0;

    // ---------- shapes ----------
    // picom makes the see-through parts see-through. If it is not running they would show black, so until it
    // is back each of those windows is cut to the outline of what it draws.
    QHash<QString, QRegion> wanted, applied;  // wanted: the screens' own limits (a closed drawer, a tucked dock)
    QSet<QString> drawn;  // windows that have put a new picture up since they were last cut
    bool composited = true;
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
    void shape(const QString &name, const QRegion &region) {
        wanted[name] = region;
        applied.remove(name);
        applyShape(name);
    }
    void applyShape(const QString &name) {
        QQuickView *v = views.value(name);
        if (!v) return;
        QRegion r = wanted.value(name);
        if (!composited) {
            if (!v->isVisible()) return;
            const QRegion solid(QBitmap::fromImage(v->grabWindow().createAlphaMask()));
            r = r.isEmpty() ? solid : r & solid;
            if (r.isEmpty()) r = QRegion(0, 0, 1, 1);
        }
        if (applied.contains(name) && applied.value(name) == r) return;
        applied[name] = r;
        v->setMask(r);
    }
    void watchCompositor() {
        const bool now = compositorRunning(), was = composited;
        composited = now;
        shapeTimer.setInterval(now ? 700 : 150);
        if (now && was) return;
        for (QQuickView *a : apps) roundApp(a);
        for (const char *name : {"dock", "island", "osd", "pop", "launcher", "corner0", "corner1", "corner2", "corner3"}) {
            // without the effects program a window is pictured again only after it has redrawn, to spare the processor
            const bool redrawn = drawn.remove(name);
            if (now != was || redrawn) applyShape(name);
        }
    }
    QProcess *player = nullptr;
    QString classId;
    double lastPos = 0;
    QStringList classDone;

    Shell() {
        QRect g = QGuiApplication::primaryScreen()->geometry();
        X = g.x(); Y = g.y(); W = g.width(); H = g.height();
        for (auto kv : {std::pair<const char *, QVariant>{"ws", 0}, {"fs", false}, {"batt", -1}, {"charging", false}, {"pop", ""}, {"live", false}, {"now", 0}, {"launcher", false}, {"playing", ""},
                        {"net", "off"}, {"maxed", false}, {"fsUser", false}, {"appName", ""}, {"appId", ""}, {"quiet", false}, {"running", QStringList()}, {"track", ""}, {"trackAt", -1}, {"paused", false}, {"dockw", 620}})
            M.insert(kv.first, kv.second);
        engine.addImageProvider("art", new Art(SHARE + "/ui"));
        engine.addImageProvider("thumb", new filebox::Thumbs);
        engine.rootContext()->setContextProperty("fb", new FileBox(this));
        engine.rootContext()->setContextProperty("S", &S);
        engine.rootContext()->setContextProperty("M", &M);
        engine.rootContext()->setContextProperty("sh", this);
        engine.rootContext()->setContextProperty("uiDir", QUrl::fromLocalFile(SHARE + "/ui").toString());

        int lh = std::min(398, H - BOTTOM - TOP - 40);
        make("desktop", QRect(X, Y, W, H), false, 0x2);
        make("rail", QRect(X + W - RAIL, Y, RAIL, H), false, 0x4);
        int dw = std::min(DOCK_W, W - RAIL);
        make("dock", QRect(middle(dw), Y + H - DOCK_H, dw, DOCK_H), true, 0x4);
        make("island", QRect(middle(ISL_W), Y, ISL_W, std::min(ISL_OPEN, H - 40)), true, 0x4);
        // pop-up, launcher and lock sit exactly where asked, so the window manager must not place them
        // the left edge: only a strip as wide as the bezel listens until the pointer reaches it
        make("osd", QRect(X, Y + H / 4, OSD_W, H / 2), true, 0x4);
        make("pop", QRect(X + W - RAIL - POP_W, Y, POP_W, H), true, 0);
        // room for the dock's width as it starts, and a little head room for the spring
        int tall = lh + EDGE + 20;
        make("launcher", QRect(middle(dw), Y + H - tall, dw, tall), true, 0);
        make("lock", QRect(X, Y, W, H), false, 0);
        // full screen has no bezel, only these: four small windows that keep the corners round and let every click through
        for (int i = 0; i < 4; i++) {
            QQuickView *c = view("corner", QString::number(i));
            c->setFlags(Qt::FramelessWindowHint | Qt::WindowTransparentForInput | Qt::WindowDoesNotAcceptFocus);
            c->setTitle("Feather");
            c->setProperty("_q_xcb_wm_window_type", 0x4);
            c->setColor(QColor(0, 0, 0, 0));
            QRect r(i % 2 ? X + W - RAIL - CORNER : X, i > 1 ? Y + H - CORNER : Y, CORNER, CORNER);
            c->setGeometry(r);
            c->setMinimumSize(r.size());
            c->setMaximumSize(r.size());
            load(c);
            c->create();
            setRole(c, "feather-chrome");
            views["corner" + QString::number(i)] = c;
        }
        osdShape(false);
        shape("island", QRect((ISL_W - 340) / 2, 0, 340, EDGE + 34));
        for (const char *v : {"desktop", "rail", "dock", "island", "osd"}) views[v]->show();
        connect(&frontTimer, &QTimer::timeout, this, &Shell::watchFront);
        frontTimer.start(300);
        connect(&shapeTimer, &QTimer::timeout, this, &Shell::watchCompositor);
        shapeTimer.start(700);
        for (auto *v : views) v->installEventFilter(this);

        popTimer.setSingleShot(true);
        connect(&popTimer, &QTimer::timeout, this, &Shell::popClose);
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

    // left edge for something of width w centred over the screen, which starts after the bezel
    int middle(int w) const { return X + ((fs ? 0 : EDGE) + W - RAIL - w) / 2; }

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
        connect(v, &QQuickWindow::frameSwapped, this, [this, name] { drawn.insert(name); }, Qt::QueuedConnection);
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
            writeOpenbox(fs, light, maxed);
            spawnDetached({"openbox", "--reconfigure"});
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
                                              "wall", "mode", "note_read", "check_tick", "check_send", "update_check", "update_now", "game_start", "read_messages", "clear_messages", "parent_here", "exam_start", "exam_answer", "exam_finish", "battle_start", "battle_answer", "battle_quit", "net_list",
                                              "net_connect", "bt_list", "bt_power", "bt_toggle", "brightness", "power"};
        if (daemonOps.contains(op)) {
            static const QStringList quiet = {"state", "net_list", "bt_list", "lesson", "brightness"};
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

    Q_INVOKABLE void note(const QString &text) { emit noted(text.left(120)); }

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
        popClose();
        launcherClose();
        std::string home = HOME.toStdString();
        if (app == "music") return island("music");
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
        if (!NAMES.contains(app)) return;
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
            v->setWindowStates(v->windowStates() & ~Qt::WindowMinimized);  // back from the yellow button
            v->raise();
            v->requestActivate();
            if (!arg.isEmpty() && v->rootObject()) QMetaObject::invokeMethod(v->rootObject(), "openArg", Q_ARG(QVariant, arg));
            return;
        }
        QQuickView *v = view("app:" + app, arg);
        v->setFlags(Qt::Window | Qt::FramelessWindowHint);   // Feather draws its own title bar, smooth at any size
        v->setTitle(NAMES[app]);
        v->setColor(QColor(0, 0, 0, 0));
        v->setMinimumSize(QSize(520, 360));
        v->setGeometry(appRect());
        load(v);
        if (tab >= 0) onDesktop(v, tab);
        v->installEventFilter(this);
        apps[app] = v;
        M.insert("running", QStringList(apps.keys()));
        connect(v, &QWindow::visibleChanged, this, [this, app, v](bool visible) {
            if (visible || apps.value(app) != v) return;
            apps.remove(app);
            M.insert("running", QStringList(apps.keys()));
            frontTimer.start(80);
            v->deleteLater();  // a closed app gives its memory back
        });
        v->show();
        roundApp(v);
        v->requestActivate();
        frontTimer.start(80);
        daemonAsk(this, "opened", {{"name", NAMES[app]}}, [](bool, const QJsonValue &) {});  // for the parent's list of openings
    }

    // ---------- Feather's own windows ----------
    QRect appRect() const {
        const int e = fsUser ? 0 : EDGE, sw = W - RAIL - e, sh = H - 2 * e;
        const int w = std::min(WIN_MAX_W, sw - 2 * WIN_SIDE), h = sh - WIN_TOP - BOTTOM;
        return QRect(X + e + (sw - w) / 2, Y + e + WIN_TOP, w, h);
    }
    // without the effects program the corners are cut instead of smoothed
    void roundApp(QQuickView *v) {
        if (composited) return v->setMask(QRegion());
        const QRect r(QPoint(0, 0), v->size());
        QPainterPath path;
        path.addRoundedRect(r, WIN_R, WIN_R);
        v->setMask(QRegion(path.toFillPolygon().toPolygon()));
    }
    Q_INVOKABLE void winClose(const QString &app) { if (auto *v = apps.value(app)) v->close(); }
    Q_INVOKABLE void winMin(const QString &app) {
        if (auto *v = apps.value(app)) v->showMinimized();
        frontTimer.start(80);
    }
    // green: the window takes the whole screen under the island; again puts it back
    Q_INVOKABLE void winMax(const QString &app) {
        QQuickView *v = apps.value(app);
        if (!v) return;
        if (v->property("maxed").toBool()) {
            v->setProperty("maxed", false);
            v->setGeometry(v->property("normal").toRect());
        } else {
            v->setProperty("normal", v->geometry());
            v->setProperty("maxed", true);
            v->setGeometry(X, Y, W - RAIL, H);
        }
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

    // Which window is on top of the others, and does it fill the screen?
    void watchFront() {
        if (frontTimer.interval() != 300) frontTimer.start(300);
        bool full = false;
        QString name, id;
        const QList<quint32> stack = xlist(xroot(), "_NET_CLIENT_LIST_STACKING");
        const QList<quint32> here = xlist(xroot(), "_NET_CURRENT_DESKTOP");
        for (int i = stack.size() - 1; i >= 0; --i) {
            const xcb_window_t w = stack[i];
            const QList<quint32> type = xlist(w, "_NET_WM_WINDOW_TYPE");
            if (type.contains(xatom("_NET_WM_WINDOW_TYPE_DOCK")) || type.contains(xatom("_NET_WM_WINDOW_TYPE_DESKTOP"))) continue;
            const QList<quint32> state = xlist(w, "_NET_WM_STATE");
            if (state.contains(xatom("_NET_WM_STATE_HIDDEN"))) continue;
            const QList<quint32> desk = xlist(w, "_NET_WM_DESKTOP");
            if (!desk.isEmpty() && !here.isEmpty() && desk[0] != here[0] && desk[0] != 0xFFFFFFFF) continue;
            if (type.contains(xatom("_NET_WM_WINDOW_TYPE_DIALOG"))) continue;
            full = state.contains(xatom("_NET_WM_STATE_FULLSCREEN")) ||
                   (state.contains(xatom("_NET_WM_STATE_MAXIMIZED_VERT")) && state.contains(xatom("_NET_WM_STATE_MAXIMIZED_HORZ")));
            for (auto it = apps.begin(); it != apps.end(); ++it) {
                if (it.value()->winId() != w) continue;
                full = full || it.value()->property("maxed").toBool();
                id = it.key();
                name = NAMES[it.key()];
            }
            if (name.isEmpty()) {
                const QList<QByteArray> cls = xprop(w, "WM_CLASS").split('\0');
                const QString c = cls.size() > 1 ? QString::fromUtf8(cls[1]) : QString();
                const QString low = c.toLower();
                if (low.contains("term")) { name = "Terminal"; id = "terminal"; }
                else if (low == "featherclass") { name = "Class"; id = "videos"; }
                else if (low == "mpv") { name = "Video"; id = "videos"; }
                else if (low.contains("browser")) { name = "Browser"; id = "browser"; }
                else { name = c.isEmpty() ? "App" : c.left(1).toUpper() + c.mid(1); id = "program"; }
            }
            break;
        }
        M.insert("appName", full ? name : QString());
        M.insert("appId", full ? id : QString());
        if (full != maxed) {
            maxed = full;
            M.insert("maxed", maxed);
            relayout();
        }
    }
    // full screen, chosen in the settings or brought by a maximised window: no bezel, no dock, round corners
    void relayout() {
        fs = fsUser || maxed;
        writeOpenbox(fs, light, maxed);
        spawnDetached({"openbox", "--reconfigure"});
        for (const char *n : {"dock", "island", "launcher"}) views[n]->setPosition(middle(views[n]->width()), views[n]->y());
        M.insert("fsUser", fsUser);
        M.insert("fs", fs);
        osdShape(false);
        for (int i = 0; i < 4; i++) {
            QQuickView *c = views["corner" + QString::number(i)];
            c->setVisible(fs);
            if (fs) c->raise();
        }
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

    // ---------- pop-up joined to the right bar ----------
    Q_INVOKABLE void pop(const QString &kind, int y, bool hover = false) {
        popTimer.stop();
        QQuickView *p = views["pop"];
        if (kind == popKind && p->isVisible()) {
            if (hover) return;
            if (pinned) return popClose();
        }
        pinned = !hover;
        popKind = kind;
        M.insert("pop", kind);
        if (!p->isVisible()) shape("pop", QRegion(0, 0, 1, 1));
        p->show();
        p->raise();
        emit popChanged(kind, y);
    }
    Q_INVOKABLE void osdShape(bool open) {
        QQuickView *v = views["osd"];
        shape("osd", open ? QRegion(0, 0, v->width(), v->height()) : QRegion(0, 0, fs ? 4 : EDGE, v->height()));
    }
    // full screen keeps only the dock's lowest pixels reachable until the pointer touches them
    Q_INVOKABLE void dockTuck(bool tucked) {
        QQuickView *v = views["dock"];
        shape("dock", tucked ? QRegion(0, DOCK_H - 3, v->width(), 3) : QRegion());
    }
    Q_INVOKABLE void popShape(int top, int bottom) { shape("pop", QRegion(0, std::max(0, top), POP_W, std::max(1, bottom - std::max(0, top)))); }
    Q_INVOKABLE void popKeys() {
        pinned = true;
        popTimer.stop();
        views["pop"]->requestActivate();
        views["pop"]->setKeyboardGrabEnabled(true);
    }
    Q_INVOKABLE void popClose() {
        if (popKind.isEmpty()) return;
        if (!locked) views["pop"]->setKeyboardGrabEnabled(false);
        popKind.clear();
        pinned = false;
        M.insert("pop", "");
        emit popChanged("", 0);  // the screen shrinks it back into the bar, then calls popHidden
        if (locked) views["pop"]->hide();
    }
    Q_INVOKABLE void popHidden() { if (popKind.isEmpty()) views["pop"]->hide(); }

    // The dock grows into the launcher and shrinks back, so only one of the two is ever on screen.
    Q_INVOKABLE void launcher() {
        QQuickView *v = views["launcher"];
        if (launcherOpen) return launcherClose();
        popClose();
        launcherOpen = true;
        v->show();
        v->raise();
        v->requestActivate();
        v->setKeyboardGrabEnabled(true);
        v->setMouseGrabEnabled(true);
        M.insert("launcher", true);  // the dock's pill fades out under it
        emit shown();
    }
    Q_INVOKABLE void launcherClose() {
        if (!launcherOpen) return;
        launcherOpen = false;
        QQuickView *v = views["launcher"];
        if (!locked) { v->setKeyboardGrabEnabled(false); v->setMouseGrabEnabled(false); }
        M.insert("launcher", false);
        emit launcherHiding();
        if (locked) launcherHidden();
    }
    Q_INVOKABLE void launcherHidden() {
        if (launcherOpen) return;
        views["launcher"]->hide();
    }
    Q_INVOKABLE void escape() { popClose(); launcherClose(); emit closeIsland(); }
    Q_INVOKABLE void island(const QString &tab) { emit openIsland(tab); }
    // only the drawn part of the island's window takes the pointer
    Q_INVOKABLE void islandShape(int w, int h) {
        w = std::max(1, std::min(ISL_W, w));
        shape("island", QRect((ISL_W - w) / 2, 0, w, std::max(1, std::min(views["island"]->height(), h))));
    }
    Q_INVOKABLE void setQuiet(bool quiet) { M.insert("quiet", quiet); }
    // is the pointer really over the drawn part of this window? A row removed under it can make Qt think not.
    Q_INVOKABLE bool pointerOn(const QString &name) {
        QQuickView *v = views.value(name);
        return v && v->isVisible() && wanted.value(name).contains(QCursor::pos() - v->position());
    }
    // the dock's window is taller than the dock, for names and the lift of an icon
    Q_INVOKABLE void dockShape(int width, bool hovered) {
        QQuickView *v = views["dock"];
        M.insert("dockw", width);
        const int w = std::min(v->width(), width + 44), h = hovered ? DOCK_H : 80;
        shape("dock", QRect((v->width() - w) / 2, DOCK_H - h, w, h));
    }
    Q_INVOKABLE void workspace(int n) {
        n = std::max(0, std::min(3, n));
        popClose();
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
        relayout();
        for (QQuickView *v : apps)
            if (!v->property("maxed").toBool()) v->setGeometry(appRect());
    }

    static QString writeOpenbox(bool full, bool white = false, bool filled = false) {
        QString text = QString::fromStdString(fileText((SHARE + "/config/openbox-rc.xml").toStdString()));
        text.replace("@THEME@", SHARE + (white ? "/config/themes/FeatherLight" : "/config/themes/Feather"));
        text.replace("@TOP@", QString::number(filled ? 0 : TOP)).replace("@RIGHT@", QString::number(RAIL));
        text.replace("@BOTTOM@", QString::number(full ? 0 : BOTTOM)).replace("@LEFT@", QString::number(full ? 0 : EDGE));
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
            escape();
            stopClass();
            musicStop();
            views["pop"]->hide();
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
        QQuickView *v = views["osd"];
        v->raise();
        emit keyLevel(kind, level);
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
            if (w == views["launcher"]) {
                auto *m = static_cast<QMouseEvent *>(e);
                if (!w->geometry().contains(m->globalPosition().toPoint())) { launcherClose(); return true; }
            } else if (w != views["pop"]) {
                if (w != views["rail"]) popClose();
                if (w != views["island"]) emit closeIsland();
                frontTimer.start(80);
            }
        } else if (e->type() == QEvent::KeyPress && static_cast<QKeyEvent *>(e)->key() == Qt::Key_Escape) {
            escape();
        } else if ((e->type() == QEvent::Enter) && (w == views["rail"] || w == views["pop"])) {
            popTimer.stop();
        } else if (e->type() == QEvent::Leave && (w == views["rail"] || w == views["pop"]) && !popKind.isEmpty() && !pinned) {
            popTimer.start(450);
        }
        return false;
    }

    // ---------- the rest of the desktop ----------
    void watchWorkspace() {
        auto *p = new QProcess(this);
        connect(p, &QProcess::readyReadStandardOutput, this, [this, p] {
            while (p->canReadLine()) {
                QString line = QString::fromUtf8(p->readLine()).trimmed();
                bool ok = false;
                int n = line.section('=', -1).trimmed().toInt(&ok);
                if (ok && n >= 0 && n <= 3) { ws = n; M.insert("ws", n); }
            }
        });
        p->start("xprop", {"-spy", "-root", "_NET_CURRENT_DESKTOP"});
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
                if (it.value()->isActive()) name = NAMES[it.key()];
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
                if (cmd == "launcher") launcher();
                else if (cmd == "lock") breakStart();
                else if (cmd == "fullscreen") fullscreen();
                else if (cmd == "terminal") open("terminal");
                else if (cmd == "escape") escape();
            });
        });
    }

signals:
    void noted(const QString &text);
    void keyLevel(const QString &kind, const QVariant &level);
    void openIsland(const QString &tab);
    void closeIsland();
    void popChanged(const QString &kind, int y);
    void shown();
    void launcherHiding();
    void lockShown();
    void unlocked();
    void classProgress(const QString &id, int percent, bool done);
};

// Other apps' notifications show in the top bar.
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

int main(int argc, char **argv) {
    // Nothing the child puts in the environment may load code into the desktop: it is what shows the lock screen.
    for (const char *v : {"QML_IMPORT_PATH", "QML2_IMPORT_PATH", "QT_PLUGIN_PATH", "QT_QPA_PLATFORM_PLUGIN_PATH", "QT_QPA_PLATFORMTHEME",
                          "QT_STYLE_OVERRIDE", "QT_QPA_GENERIC_PLUGINS", "QT_QUICK_CONTROLS_STYLE", "QT_QPA_PLATFORM"})
        if (!testMode()) unsetenv(v);
    qputenv("QML_DISABLE_DISK_CACHE", "1");
    qputenv("QSG_RENDER_LOOP", "basic");  // one render thread for all windows: less memory
    SHARE = QString::fromStdString(envOr("FEATHER_SHARE", "/usr/share/feather"));
    HOME = QDir::homePath();
    if (argc > 1 && std::string(argv[1]) == "--write-openbox") {
        QString path = Shell::writeOpenbox(false);
        puts(qPrintable(path));
        return path.isEmpty() ? 1 : 0;
    }
    if (argc > 3 && std::string(argv[1]) == "--warn") return warning(argc, argv);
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
        puts(bad ? "Screens: FAILED" : "Screens: all load");
        return bad ? 1 : 0;
    }
    app.setApplicationName("Feather");
    app.setQuitOnLastWindowClosed(false);
    for (const QString &f : QDir(SHARE + "/ui/fonts").entryList({"*.ttf"})) QFontDatabase::addApplicationFont(SHARE + "/ui/fonts/" + f);
    QFont font("Geist");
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
