// The Feather desktop: Qt Quick windows run as the child inside an X11 session. No browser engine.
// It can do nothing the child account could not do. Rules, XP and coins live in featherd.
#include <sys/prctl.h>
#include "files.hpp"
#include "hwkeys.hpp"
#include "art.h"
#include "common.hpp"
#include "packages.hpp"

#include <QCloseEvent>
#include <QDBusAbstractAdaptor>
#include <QDBusConnection>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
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
#include <QPointer>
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
#include "practice.hpp"
#include "notes.hpp"
#include "pointer.hpp"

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
static void execute(QObject *owner, const QString &source, const QString &input, std::function<void(int, QString)> done) {
    QDir().mkpath(HOME + "/FeatherCode");
    practice::run(owner, {"/usr/bin/python3", {"-c", source.left(30000)}, HOME + "/FeatherCode", input.left(8000).toUtf8()}, done);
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


static const QMap<QString, QString> NAMES = {{"arena", "Arena"}, {"rewards", "Feather"}, {"academic", "Academic"}, {"ilm", "Ilm"}, {"build", "Build"}, {"learn", "Learn"}, {"quran", "Qur'an"},
                                             {"code", "Code"}, {"notes", "Notes"}, {"parent", "Parent"}, {"browser", "Browser"}, {"settings", "Settings"}, {"screentime", "Screen Time"}, {"games", "Games"}, {"files", "Files"}, {"terminal", "Terminal"}, {"audio", "Audio"}};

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

// An outside program that asks for no title bar gets one all the same, with minimise, maximise and close:
// it must always be possible to move a window and to close it. Openbox reads the change at once.
static void giveTitleBar(xcb_window_t w) {
    const QByteArray cls = xprop(w, "WM_CLASS").toLower();
    if (cls.contains(QByteArray("feather\0", 8)) || cls.contains("featherbrowser")) return;   // these draw their own
    const QList<quint32> type = xlist(w, "_NET_WM_WINDOW_TYPE");
    if (!type.isEmpty() && !type.contains(xatom("_NET_WM_WINDOW_TYPE_NORMAL")) && !type.contains(xatom("_NET_WM_WINDOW_TYPE_DIALOG"))) return;
    QList<quint32> h = xlist(w, "_MOTIF_WM_HINTS");   // flags, functions, decorations, ...
    if (h.size() < 3 || !(h[0] & 2)) return;      // it asked for nothing: openbox draws the bar
    if (!xprop(w, "_GTK_FRAME_EXTENTS").isEmpty()) return;   // it draws its own bar, with buttons
    const QList<quint32> frame = xlist(w, "_NET_FRAME_EXTENTS");    // left, right, top, bottom
    if ((h[2] & 1) || (frame.size() > 2 && frame[2] > 1)) return;     // it asked for it all, or the bar is there
    if (xlist(w, "_NET_WM_STATE").contains(xatom("_NET_WM_STATE_FULLSCREEN"))) return;
    auto *x = qGuiApp->nativeInterface<QNativeInterface::QX11Application>();
    xcb_delete_property(x->connection(), w, xatom("_MOTIF_WM_HINTS"));   // with no request, openbox draws it all
    xcb_flush(x->connection());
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
    Q_PROPERTY(int pointer READ pointerSize WRITE setPointerSize NOTIFY pointerChanged)
public:
    int pointerSize() const { return pointer::size(HOME); }
    // the session reads the size as it starts, so that every program gets the same one
    void setPointerSize(int n) {
        pointer::setSize(HOME, n);
        emit pointerChanged();
        note("The new pointer size is used after you log out and in again.");
    }
    QQmlEngine engine;
    std::unique_ptr<QQmlEngine> playEngine;
    FileBox *fb = nullptr;
    QQmlPropertyMap S, M;
    QMap<QString, QQuickView *> views, apps;
    QJsonObject state;
    QMap<QString, QByteArray> seen;
    QList<DesktopApp> found;
    int W, H, X, Y, shots = 0;
    bool light = false;   // the white theme
    int lockAsked = -1;
    bool fsUser = false, onBreak = false, locked = false, live = false, composited = true;
    QString openPanel, active, front, lastMessage;
    QMap<QString, quint32> winOf;   // one window of each running app, for the shelf to bring forward
    QImage shot;                    // the screen as it was when the screenshot bar opened
    QTimer tuckTimer, lockTimer, beat, clock, activeTimer, shapeTimer, frontTimer, toastTimer, osdTimer;
    QProcess *browser = nullptr;
    QString appsOn;             // the last list of apps that may open
    QProcess *tune = nullptr;   // the sound being played
    QStringList songPaths;
    QString tuneSock;
    quint64 cpuBusy = 0, cpuAll = 0, dialBusy = 0, dialAll = 0;
    QTimer dialTimer;
    QString heatFile;   // the processor's temperature sensor, if this laptop has one

    // ---------- the performance widget ----------
    static QByteArray firstOf(const QString &path) {
        QFile f(path);
        return f.open(QIODevice::ReadOnly) ? f.read(4096) : QByteArray();
    }
    static QString findHeat() {
        const QString root = qEnvironmentVariable("FEATHER_TEST") == "1" ? qEnvironmentVariable("FEATHER_SYSROOT") : QString();   // stand-in sensors for tests
        for (int i = 0; i < 16; ++i) {
            const QString dir = root + QStringLiteral("/sys/class/hwmon/hwmon%1/").arg(i);
            const QByteArray name = firstOf(dir + "name").trimmed();
            if (name == "coretemp" || name == "k10temp" || name == "zenpower" || name == "cpu_thermal") return dir + "temp1_input";
        }
        for (int i = 0; i < 16; ++i) {
            const QString dir = root + QStringLiteral("/sys/class/thermal/thermal_zone%1/").arg(i);
            const QByteArray type = firstOf(dir + "type").toLower();
            if (type.contains("pkg_temp") || type.contains("cpu")) return dir + "temp";
        }
        return {};
    }
    // Three small files every few seconds, and only while the widgets can be seen.
    void readDials() {
        if (locked) return;
        for (QQuickView *a : apps)
            if (a->isVisible() && a->property("maxed").toBool()) return;
        const QList<QByteArray> cpu = firstOf("/proc/stat").split('\n').value(0).simplified().split(' ');
        quint64 all = 0, idle = cpu.value(4).toULongLong() + cpu.value(5).toULongLong();
        for (int i = 1; i < cpu.size() && i < 9; ++i) all += cpu[i].toULongLong();
        const quint64 busy = all - idle;
        const int share = all > dialAll && busy >= dialBusy ? int(100 * (busy - dialBusy) / (all - dialAll)) : 0;
        const bool first = dialAll == 0;   // needs two readings before "busy right now" means anything
        dialAll = all, dialBusy = busy;
        if (first) {
            QTimer::singleShot(1000, this, &Shell::readDials);
            return;
        }
        double total = 0, free = 0;
        for (const QByteArray &l : firstOf("/proc/meminfo").split('\n')) {
            if (l.startsWith("MemTotal:")) total = l.mid(9).simplified().split(' ').value(0).toDouble();
            if (l.startsWith("MemAvailable:")) free = l.mid(13).simplified().split(' ').value(0).toDouble();
        }
        const int mem = total > 0 ? int(100 * (total - free) / total) : 0;
        const int heat = heatFile.isEmpty() ? -1 : int(firstOf(heatFile).trimmed().toLongLong() / 1000);
        const QVariantMap next{{"cpu", share}, {"mem", mem}, {"temp", heat > 0 ? heat : -1}};
        if (M.value("perf").toMap() != next) M.insert("perf", next);
    }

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
    int radiusOf(const QString &name) const { return name == "shot" || name == "moment" ? 0 : name == "osd" ? OSD_H / 2 : name == "toast" ? 16 : PANEL_R; }
    void watchCompositor() {
        const bool now = compositorRunning();
        if (now == composited) return;
        composited = now;
        M.insert("composited", now);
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
        for (auto kv : {std::pair<const char *, QVariant>{"batt", -1}, {"charging", false}, {"live", false}, {"now", 0}, {"playing", ""},
                        {"net", "off"}, {"fsUser", false}, {"panel", ""}, {"front", ""}, {"quiet", false}, {"running", QStringList()}, {"track", ""}, {"trackAt", -1}, {"paused", false},
                        {"userName", user}, {"recording", -1}, {"toast", ""}, {"osdKind", "sound"}, {"osdLevel", -1}, {"shot", 0}, {"shotWin", QRect()}, {"qpage", ""}, {"perf", QVariantMap{{"cpu", 0}, {"mem", 0}, {"temp", -1}}}})
            M.insert(kv.first, kv.second);
        filebox::trimThumbs();
        fb = new FileBox(this);
        prepare(engine, false);

        make("desktop", QRect(X, Y, W, H), false, 0x2);
        make("shelf", QRect(X, Y + H - SHELF, W, SHELF), false, 0x4);
        views["shelf"]->setFlags(views["shelf"]->flags() | Qt::WindowDoesNotAcceptFocus);
        make("lock", QRect(X, Y, W, H), false, 0);
        make("prayer", QRect(X, Y, W, H), false, 0);
        make("powermenu", QRect(X, Y, W, H), true, 0);
        for (const char *v : {"desktop", "shelf"}) views[v]->show();
        for (auto *v : views) v->installEventFilter(this);

        heatFile = findHeat();
        connect(&dialTimer, &QTimer::timeout, this, &Shell::readDials);
        dialTimer.start(4000);
        readDials();
        connect(&shapeTimer, &QTimer::timeout, this, &Shell::watchCompositor);
        shapeTimer.start(1500);
        M.insert("composited", composited);
        watchCompositor();
        frontTimer.setSingleShot(true);
        connect(&frontTimer, &QTimer::timeout, this, &Shell::refreshFront);
        tuckTimer.setSingleShot(true);
        connect(&tuckTimer, &QTimer::timeout, this, [this] { if (fsUser && openPanel.isEmpty()) tuck(true); });
        toastTimer.setSingleShot(true);
        connect(&toastTimer, &QTimer::timeout, this, [this] { dropView("toast"); });
        osdTimer.setSingleShot(true);
        connect(&osdTimer, &QTimer::timeout, this, [this] { dropView("osd"); });
        connect(&lockTimer, &QTimer::timeout, this, [this] { if (powering) return holdPower(); holdLock(); if (praying) holdSheet(); });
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
        oneDesktop();
        watchWindows();
    }

    // Learning, games and Feather have their own colours (Settings picks them), so they get their own engine:
    // Theme is one object for each engine. It is made when the first of those windows opens.
    void prepare(QQmlEngine &e, bool play) {
        e.addImageProvider("art", new Art(SHARE + "/ui"));
        e.addImportPath(SHARE + "/qml");   // FeatherUI, for screens that come as packages
        e.addImageProvider("thumb", new filebox::Thumbs);
        e.addImageProvider("shot", new ShotImage(&shot));
        e.rootContext()->setContextProperty("fb", fb);
        e.rootContext()->setContextProperty("S", &S);
        e.rootContext()->setContextProperty("M", &M);
        e.rootContext()->setContextProperty("sh", this);
        e.rootContext()->setContextProperty("uiDir", QUrl::fromLocalFile(SHARE + "/ui").toString());
        e.rootContext()->setContextProperty("PLAY", play);
    }
    bool isPlay(const QString &name) {
        if (!name.startsWith("app:")) return false;
        const QString id = name.mid(4);
        static const QStringList own = {"academic", "ilm", "build", "english", "arabic", "typing", "quran", "rewards", "arena", "games", "code", "yawmi"};
        const QString type = package(id).value("type").toString();
        return own.contains(id) || type == "learning" || type == "game";
    }
    QQmlEngine *engineFor(const QString &name) {
        if (!isPlay(name)) return &engine;
        if (!playEngine) {
            playEngine = std::make_unique<QQmlEngine>();
            prepare(*playEngine, true);
        }
        return playEngine.get();
    }
    // an app that was updated is read afresh the next time it opens, with no restart
    void newApps() {
        const std::string was = packageSignature(appsRoot());
        if (was == appsSeen) return;
        appsSeen = was;
        shellPackages(true);
        engine.trimComponentCache();
        if (playEngine) playEngine->trimComponentCache();
    }
    std::string appsSeen = packageSignature(appsRoot());
    QQuickView *view(const QString &name, const QString &arg) {
        newApps();
        auto *v = new QQuickView(engineFor(name), nullptr);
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
        // no screenshot is taken while a password is being typed
        const QObject *field = qGuiApp->focusObject();
        const bool secret = field && field->property("echoMode").isValid() && field->property("echoMode").toInt() != 0;
        // for the updater: is something on that must not be disturbed, and would a restart close anything
        bool open = !active.isEmpty() && active != "Desktop";
        for (auto it = apps.begin(); it != apps.end(); ++it)
            if (it.value()->isVisible()) open = true;
        const bool occupied = !holds.isEmpty() || gameOpen() || (player && player->state() != QProcess::NotRunning);
        daemonAsk(this, "heartbeat", {{"break", onBreak}, {"app", active}, {"secret", secret}, {"busy", occupied}, {"open", open}}, [this](bool ok, const QJsonValue &v) {
            if (ok) return apply(v.toObject());
            fprintf(stderr, "heartbeat refused: %s\n", qPrintable(v.toString()));
            refresh();  // still draw the desktop, even if this report was refused
        }, 10000);
    }
    Q_INVOKABLE void refresh() {
        daemonAsk(this, "state", {}, [this](bool ok, const QJsonValue &v) { if (ok) apply(v.toObject()); }, 10000);
    }
    void apply(QJsonObject next) {
        // another program tried to lock the screen (xlock): Feather's own lock takes its place
        const int asked = next["lock_asked"].toInt();
        const bool lockNow = lockAsked >= 0 && asked > lockAsked && !onBreak;
        lockAsked = asked;
        if (lockNow) onBreak = true;
        if (onBreak && next["lock"].toString().isEmpty()) next["lock"] = "break";
        state = next;
        closeTurnedOff();
        if (!mayCapture()) {   // switched off while in use
            if (recorder) recordStop();
            if (views.contains("shot")) shotCancel();
        }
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
        if (!next["study"].toObject()["on"].toBool() && !waiting.isEmpty()) {   // other programs' notices from study mode
            note(waiting.size() == 1 ? waiting.first() : QString::number(waiting.size()) + " notices arrived during study mode.");
            waiting.clear();
        }
        if (newest["id"].toString() != lastMessage) {
            // when study mode starts or ends the list changes by itself: an older notice is not news again
            const bool first = lastMessage.isNull() || newest["at"].toDouble() < lastAt;
            lastAt = std::max(lastAt, newest["at"].toDouble());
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
        prayerCheck();
        momentCheck();
    }

    // ---------- requests from the screens ----------
    // Learning and games run in their own QML engine, so the answer is made by the engine the caller lives in.
    static void answerTo(const QJSValue &callback, bool ok, const QJsonValue &v) {
        QJSValue f = callback;
        if (!f.isCallable()) return;
        const QByteArray text = QJsonDocument(QJsonArray{v.isUndefined() ? QJsonValue(QJsonValue::Null) : v}).toJson(QJsonDocument::Compact);
        const QJSValue maker = f.property("constructor");
        const QJSValue read = maker.call({QJSValue("text"), QJSValue("return JSON.parse(text)[0]")});
        f.call({QJSValue(ok), read.call({QJSValue(QString::fromUtf8(text))})});
    }
    Q_INVOKABLE void call(const QString &op, const QVariantMap &args, const QJSValue &callback) {
        QJsonObject a = QJsonObject::fromVariantMap(args);
        Done reply = [callback](bool ok, const QJsonValue &v) { answerTo(callback, ok, v); };
        static const QStringList daemonOps = {"state", "file_opened", "lesson", "answer", "reading_start", "reading_done", "claim", "chest_open", "exchange", "buy", "quest_done",
                                              "wall", "mode", "play_theme", "widgets", "puzzle_solved", "puzzle_keep", "note_open", "chapter_studied", "chapter_revise", "check_revise", "chapter_open", "note_read", "check_tick", "check_send", "update_check", "update_now", "update_ask", "game_start", "read_messages", "clear_messages", "parent_here", "child_unlock", "class_download", "exam_start", "exam_answer", "exam_finish", "battle_start", "battle_answer", "battle_quit", "net_list", "token_buy", "token_use", "profile_save", "recap_seen", "gift_open", "moment_seen", "calm",
                                              "net_connect", "bt_list", "bt_power", "bt_toggle", "brightness", "power", "salah_answer", "salah_qadha", "day_save", "day_delete", "day_tick", "calendar",
                                              "usb_list", "usb_take", "app_done"};
        if (daemonOps.contains(op)) {
            static const QStringList quiet = {"state", "net_list", "bt_list", "lesson", "brightness", "child_unlock", "usb_list", "calendar", "puzzle_keep"};
            daemonAsk(this, op, a, [this, reply, op](bool ok, const QJsonValue &v) {
                if (!quiet.contains(op)) refresh();
                reply(ok, v);
            }, op == "usb_take" ? 30 * 60 * 1000 : 45000);  // a large file from a slow stick takes minutes
            return;
        }
        if (op == "sys.class") {
            playClass(a["id"].toString(), reply);
        } else if (op.startsWith("sys.code_") || op.startsWith("sys.term_")) {
            practising(op, a, reply);
        } else if (op.startsWith("sys.file_py")) {   // the programs kept in the Code app
            const QString folder = HOME + "/FeatherCode";
            QDir().mkpath(folder);
            if (op == "sys.file_pys") {
                QStringList n = QDir(folder).entryList({"*.py"}, QDir::Files | QDir::NoSymLinks, QDir::Time);
                for (QString &x : n) x.chop(3);
                return reply(true, QJsonArray::fromStringList(n.mid(0, 200)));
            }
            const QString name = notes::Store::cleaned(a["name"].toString());
            if (name.isEmpty()) return reply(false, QString("Give the program a name."));
            QFile f(folder + "/" + name + ".py");
            if (QFileInfo(f).isSymLink()) return reply(false, QString("Feather could not do that."));
            if (op == "sys.file_py_save") {
                if (!f.open(QIODevice::WriteOnly)) return reply(false, QString("Feather could not save it."));
                f.write(a["text"].toString().left(100000).toUtf8());
                return reply(true, name);
            }
            if (!f.open(QIODevice::ReadOnly)) return reply(false, QString("That program is not there."));
            reply(true, QString::fromUtf8(f.read(200000)));
        } else if (op == "sys.run") {
            execute(this, a["code"].toString().left(20000), a["stdin"].toString(), [this, reply](int code, QString text) {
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
        } else if (op.startsWith("sys.note")) {
            const notes::Store store{HOME};
            if (op == "sys.notes") return reply(true, store.list());
            if (op == "sys.note_delete") return reply(store.remove(a["name"].toString()), QString("Feather could not delete it."));
            if (op != "sys.note_save") return reply(false, QString("Unknown request."));
            const QString name = store.save(a["name"].toString(), a["old"].toString(), a["text"].toString(), a["colour"].toString(), a["pinned"].toBool());
            if (name.isEmpty()) return reply(false, QString("Feather could not save the note."));
            reply(true, name);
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

    // ---------- the practice cards of the Python and Linux paths ----------
    practice::Box box;
    practice::Terminal *terminal = nullptr;
    QJsonObject termCard;   // what featherd said about the terminal card that is open
    void practising(const QString &op, const QJsonObject &a, const Done &reply) {
        box.data = SHARE + "/data/paths/linux";
        const QString id = a["id"].toString();
        const int step = a["step"].toInt(-1);
        if (op == "sys.code_run") {   // the Run button: nothing is judged and nothing is counted
            const QString source = a["code"].toString().left(20000), input = a["stdin"].toString().left(8000);
            daemonAsk(this, "code_example", {{"id", id}, {"step", step}}, [this, source, input, reply](bool ok, const QJsonValue &v) {
                if (!ok) return reply(false, v);
                const QJsonObject job = v.toObject();
                if (job["check"].toString() == "bash")
                    return practice::example(this, box, source, job, input, [reply](const QString &out) { reply(true, QJsonObject{{"out", out.left(8000)}}); });
                practice::python(this, source, input.toUtf8(), job["files"].toObject(),
                                 [reply](int, QString text) { reply(true, QJsonObject{{"out", text.left(8000)}}); });
            });
            return;
        }
        if (op == "sys.code_check") {
            const QString source = a["code"].toString().left(20000);
            daemonAsk(this, "code_start", {{"id", id}, {"step", step}, {"source", source}}, [this, id, step, source, reply](bool ok, const QJsonValue &v) {
                if (!ok) return reply(false, v);
                const QJsonObject o = v.toObject();
                if (o.contains("blocked")) return reply(true, o);
                const QString key = o["key"].toString();
                practice::tryJob(this, box, source, o["job"].toObject(), [this, id, step, key, reply](const QJsonArray &results, const QString &printed) {
                    sendPractice(id, step, QJsonObject{{"key", key}, {"results", results}}, printed, reply);
                });
            });
            return;
        }
        if (op == "sys.term_close") {
            if (terminal) terminal->stop();
            termCard = {};
            return reply(true, QJsonObject{});
        }
        if (op == "sys.term_open") {
            daemonAsk(this, "term_start", {{"id", id}, {"step", step}}, [this, reply](bool ok, const QJsonValue &v) {
                if (!ok) return reply(false, v);
                termCard = v.toObject();   // its check stays here: the screen is never given it
                if (!terminal) terminal = new practice::Terminal(box, this);
                terminal->open(termCard, [reply](const QJsonObject &o) { reply(true, o); });
            });
            return;
        }
        if (!terminal || termCard.isEmpty()) return reply(false, "Start the terminal again.");
        if (op == "sys.term_line")
            return terminal->line(a["line"].toString().left(2000), [this, reply](const QJsonObject &o) {
                if (o.contains("busy") || o.contains("ok")) return reply(true, o);
                terminal->check([o, reply](const QJsonObject &c) {   // quietly, after each line
                    QJsonObject both = o;
                    both["solved"] = c["ok"].toBool();
                    reply(true, both);
                });
            });
        if (op == "sys.term_check")
            return terminal->check([this, id, step, reply](const QJsonObject &c) {
                if (c.contains("busy")) return reply(true, c);
                const QString key = termCard["key"].toString();
                sendPractice(id, step, QJsonObject{{"key", key}, {"ok", c["ok"].toBool()}}, {}, [this, id, step, reply](bool ok, const QJsonValue &v) {
                    const QJsonObject r = v.toObject();
                    // a miss leaves the terminal as it is; the next Check needs a new key
                    if (ok && !r["correct"].toBool() && !r["failed"].toBool() && !r["next"].toBool())
                        daemonAsk(this, "term_start", {{"id", id}, {"step", step}}, [this](bool again, const QJsonValue &n) {
                            if (again) termCard = n.toObject();
                        });
                    reply(ok, v);
                });
            });
        reply(false, "That does not work here.");
    }
    void sendPractice(const QString &id, int step, const QJsonObject &seen, const QString &printed, const Done &reply) {
        const QString value = QString::fromUtf8(QJsonDocument(seen).toJson(QJsonDocument::Compact));
        daemonAsk(this, "answer", {{"id", id}, {"step", step}, {"value", value}}, [this, printed, reply](bool ok, const QJsonValue &v) {
            if (!ok) return reply(false, v);
            QJsonObject r = v.toObject();
            r["out"] = printed;
            refresh();
            reply(true, r);
        });
    }

    void runTrial(const QString &id, const QString &source, Done reply) {
        // The rules service picks the inputs and judges the answers; only the running happens here.
        daemonAsk(this, "trial_start", {{"id", id}}, [this, id, source, reply](bool ok, const QJsonValue &v) {
            if (!ok) return reply(false, v);
            QString key = v.toObject()["key"].toString(), mark = "@" + QString::number(QRandomGenerator::system()->generate64(), 16);
            QString program = source + "\n\nfor _a in " + v.toObject()["py"].toString() + ":\n    print('" + mark + "', repr(solve(_a)))\n";
            execute(this, program, {}, [this, id, key, mark, reply](int, QString text) {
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
        for (auto &p : shellPackages(true))
            if (p.type != "screens") out.insert(QString::fromStdString(p.id), QStringList{QString::fromStdString(p.name), QString::fromStdString(p.note)});
        return out;
    }
    // how to show one: a learning app uses Feather's lesson screen, a game brings its own
    Q_INVOKABLE QVariantMap package(const QString &id) {
        const Package *p = packageFor(id);
        if (!p) return {};
        return {{"type", QString::fromStdString(p->type)}, {"qml", p->qml.empty() ? QString() : QUrl::fromLocalFile(QString::fromStdString(p->dir + "/" + p->qml)).toString()}};
    }
    // What the rules service says may open right now: the parent's switches, and study mode.
    bool allowed(const QString &id) const {
        return !state.contains("apps_on") || state["apps_on"].toArray().contains(id);
    }
    void turnedAway(const QString &id, const QString &name) {
        const bool studying = state["study"].toObject()["on"].toBool() && !state["study"].toObject()["apps"].toArray().contains(id);
        QString blocked, reason;
        for (const auto &b : state["blocks"].toArray())
            if (b.toObject()["apps"].toArray().contains(id)) blocked = "1", reason = b.toObject()["reason"].toString();
        note(!blocked.isEmpty() ? name + " is blocked" + (reason.isEmpty() ? QString(".") : ": " + reason)
             : studying ? name + " opens after study mode." : "Your parent has switched " + name + " off.");
        daemonAsk(this, "tried", {{"name", name}, {"why", !blocked.isEmpty() ? QString("it is blocked") : studying ? QString("study mode is on") : QString("your parent has it switched off")}},
                  [](bool, const QJsonValue &) {});
    }
    static QString shortId(const QString &file) { return file.endsWith(".desktop") ? file.chopped(8) : file; }
    Q_INVOKABLE QVariantList appList() {
        found = desktopApps(blocked());
        QVariantList out;
        for (const auto &a : found)
            if (allowed(shortId(a.id))) out << QVariantMap{{"id", a.id}, {"name", a.name}, {"sub", a.sub}, {"desktop", true}};
        return out;
    }
    Q_INVOKABLE void launch(const QString &id) {
        for (const auto &a : found) {
            if (a.id != id) continue;
            if (!allowed(shortId(a.id))) return turnedAway(shortId(a.id), a.name);
            QStringList args = QProcess::splitCommand(a.exec);
            args.removeIf([](const QString &x) { return x.size() == 2 && x[0] == '%'; });
            if (a.terminal) args = QStringList{"x-terminal-emulator", "-e"} + args;
            std::vector<std::string> v;
            for (const QString &x : args) v.push_back(x.toStdString());
            if (blocked().contains(args.value(0).section('/', -1))) return;
            const pid_t started = spawnFor(v, HOME.toStdString());   // so that its helpers count as this app
            if (started > 0) daemonAsk(this, "launched", {{"id", shortId(a.id)}, {"pid", int(started)}}, [](bool, const QJsonValue &) {});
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
    // a screen would not load: the reason is in the log already (Qt prints it), and the parent should know
    Q_INVOKABLE void screenFailed(const QString &app) {
        fprintf(stderr, "the screen of %s did not load\n", qPrintable(app));
        daemonAsk(this, "screen_failed", {{"name", appName(app)}}, [](bool, const QJsonValue &) {});
    }
    Q_INVOKABLE void forgetScreens() {
        engine.trimComponentCache();
        if (playEngine) playEngine->trimComponentCache();
    }
    QStringList waiting;
    double lastAt = 0;
    void otherNotice(const QString &text) {   // from another program: in study mode it waits
        if (state["study"].toObject()["on"].toBool()) {
            if (waiting.size() < 20) waiting << text.left(160);
        } else
            note(text);
    }
    Q_INVOKABLE void note(const QString &text) {
        emit noted(text.left(160));
        if (locked || M.value("quiet").toBool()) return;
        M.insert("toast", text.left(160));
        if (!views.value("toast")) show("toast", QRect(X + W - GAP - TOAST_W, Y + H - SHELF - GAP - 72, TOAST_W, 72));
        views["toast"]->raise();
        toastTimer.start(6000);
    }

    void closeTurnedOff() {
        const QString now = QString::fromUtf8(QJsonDocument(state["apps_on"].toArray()).toJson(QJsonDocument::Compact));
        if (now == appsOn) return;
        appsOn = now;
        for (const QString &id : apps.keys())
            if (!allowed(id)) winClose(id);
        if (browser && browser->state() != QProcess::NotRunning && !allowed("browser")) browser->terminate();
        if (!allowed("audio")) musicStop();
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
        if (!appName(app).isEmpty() && !allowed(app)) return turnedAway(app, appName(app));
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
    Q_INVOKABLE void winFull(const QString &app, bool on) {   // a lesson takes the whole screen
        if (QQuickView *v = apps.value(app); v && v->property("maxed").toBool() != on) winMax(app);
    }
    Q_INVOKABLE bool winIsFull(const QString &app) { QQuickView *v = apps.value(app); return v && v->property("maxed").toBool(); }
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
            if (!id.isEmpty()) {
                if (!apps.contains(id)) giveTitleBar(w);
                now[id] = w;
            }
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

    // ---------- moments: a cheer over the screen, never over a lesson, a test or a game ----------
    QSet<QString> holds;   // the screens that must not be covered just now
    Q_INVOKABLE void hold(const QString &key, bool on) {
        if (on) holds.insert(key); else holds.remove(key);
        prayerCheck();
        momentCheck();
    }
    bool gameOpen() {
        for (auto it = apps.begin(); it != apps.end(); ++it)
            if (it.value()->isVisible() && package(it.key()).value("type").toString() == "game") return true;
        return false;
    }
    // ---------- prayers ----------
    // The sheet covers the desktop while a prayer whose time has ended is not answered. The one still running is
    // asked at log in and after an unlock, and can be put off. It never comes up in the middle of a test.
    bool prayerAsk = true, prayerByHand = false, praying = false;
    void prayerCheck() {
        if (!live) return;
        bool ended = false, running = false;
        for (const QJsonValue &p : state["salah"].toObject()["ask"].toArray()) (p.toObject()["running"].toBool() ? running : ended) = true;
        if (!ended && !running) prayerAsk = false;
        const bool want = !locked && !onBreak && holds.isEmpty() && (ended || prayerByHand || (running && prayerAsk));
        if (want == praying) return;
        praying = want;
        QQuickView *v = views["prayer"];
        if (!want) {
            v->setKeyboardGrabEnabled(false);
            v->setMouseGrabEnabled(false);
            v->hide();
            return;
        }
        prayerAsk = true;   // while it is up, the running one stays on it
        panelClose();
        shotCancel();
        dropView("toast");
        dropView("osd");
        dropView("moment");
        stopClass();
        musicStop();
        v->show();
        holdSheet();
        emit prayerShown();
    }
    void holdSheet() {
        if (powering) return holdPower();   // the power menu stays on top
        QQuickView *v = views["prayer"];
        v->raise();
        v->requestActivate();
        v->setKeyboardGrabEnabled(true);
        v->setMouseGrabEnabled(true);
    }
    Q_INVOKABLE void prayers() {   // opened by hand, from the home screen
        if (locked) return;
        prayerByHand = true;
        prayerCheck();
    }
    Q_INVOKABLE void prayerLater() {   // "Not yet", or Close: a prayer whose time has ended keeps the sheet up
        prayerByHand = prayerAsk = false;
        prayerCheck();
        momentCheck();
    }

    void momentCheck() {
        const QJsonArray queue = state["moments"].toArray();
        const bool busy = !live || locked || onBreak || praying || !holds.isEmpty() || !openPanel.isEmpty() || views.contains("shot")
                          || (player && player->state() != QProcess::NotRunning) || (!queue.isEmpty() && gameOpen());
        if (busy || queue.isEmpty()) return dropView("moment");
        const bool banner = queue.first().toObject()["strength"].toInt() <= 1;
        const QRect r = banner ? QRect(X + (W - 520) / 2, Y + 18, 520, 96) : QRect(X, Y, W, H);
        QQuickView *v = views.value("moment");
        if (!v) {
            v = show("moment", r);
        } else if (v->geometry() != r) {
            v->setKeyboardGrabEnabled(false);
            v->setGeometry(r);
            roundMask(v, banner ? 24 : 0);
        }
        if (banner) v->setKeyboardGrabEnabled(false);
        else if (!v->property("grabbed").toBool()) {
            v->requestActivate();
            v->setKeyboardGrabEnabled(true);
        }
        v->setProperty("grabbed", !banner);
        v->raise();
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
            // exactly as tall as whole rows of apps (Launcher.qml: 92 around the rows, 98 a row): none is cut in half
            const int w = std::min(LAUNCH_W, W - 2 * GAP), h = 92 + std::max(1, (std::min(LAUNCH_H, room) - 92) / 98) * 98;
            return QRect(X + GAP, bottom - h, w, h);
        }
        if (name == "appmenu") return QRect(std::clamp(X + menuAt - 120, X + GAP, X + W - GAP - 240), bottom - 180, 240, 180);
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
        if (locked || praying) return;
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
    // ---------- the shelf's right-click menu ----------
    int menuAt = 0;
    Q_INVOKABLE void appMenu(const QString &id, int x) {
        menuAt = x;
        M.insert("menuApp", id);
        panel("appmenu", id);
    }
    // forward, whatever it is doing; tucked away; or closed altogether
    Q_INVOKABLE void appShow(const QString &id) {
        if (front != id || (apps.value(id) && (apps.value(id)->windowStates() & Qt::WindowMinimized))) return shelfApp(id);
        panelClose();
    }
    Q_INVOKABLE void appHide(const QString &id) {
        panelClose();
        if (apps.contains(id)) return winMin(id);
        for (quint32 w : windowsOf(id)) spawnDetached({"wmctrl", "-i", "-r", "0x" + QString::number(w, 16).toStdString(), "-b", "add,hidden"});
    }
    Q_INVOKABLE void appQuit(const QString &id) {
        panelClose();
        winClose(id);
        for (quint32 w : windowsOf(id)) spawnDetached({"wmctrl", "-i", "-c", "0x" + QString::number(w, 16).toStdString()});
        if (id == "videos" && player) player->terminate();
        frontTimer.start(300);
    }
    // the windows of other programs that the shelf shows under this name
    QList<quint32> windowsOf(const QString &id) const {
        QList<quint32> out, own;
        for (QQuickView *v : apps) own << v->winId();
        for (quint32 w : xlist(xroot(), "_NET_CLIENT_LIST"))
            if (!own.contains(w) && idOf(w) == id) out << w;
        return out;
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

    // ---------- screenshots and screen recording ----------
    // a parent can switch both off
    bool mayCapture() const { return state["settings"].toObject()["capture"].toBool(true) && !state["study"].toObject()["on"].toBool(); }
    // The screen is pictured first, then the bar opens over that picture: the bar is never in the picture.
    Q_INVOKABLE void shotStart() {
        if (recorder) return recordStop();   // the same key ends a recording
        if (locked || views.value("shot")) return;
        if (state["study"].toObject()["on"].toBool()) return note("Capture opens after study mode.");
        if (!mayCapture()) return note("Your parent has switched off screenshots and recording.");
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
    // what was chosen becomes the picture, which can then be cut and drawn on before it is saved
    Q_INVOKABLE bool shotTake(int x, int y, int w, int h) {
        const QRect r = QRect(x, y, w, h) & shot.rect();
        if (r.width() < 4 || r.height() < 4) return false;
        shot = shot.copy(r);
        M.insert("shot", ++shots);
        return true;
    }
    // strokes: [{c: colour, p: [x, y, x, y, ...]}] in the picture's own pixels
    void drawStrokes(const QVariantList &strokes) {
        if (strokes.isEmpty() || shot.isNull()) return;
        shot = shot.convertToFormat(QImage::Format_ARGB32_Premultiplied);
        QPainter p(&shot);
        p.setRenderHint(QPainter::Antialiasing);
        for (const QVariant &v : strokes) {
            const QVariantMap m = v.toMap();
            const QVariantList n = m["p"].toList();
            if (n.size() < 4) continue;
            p.setPen(QPen(QColor(m["c"].toString()), 4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            QPainterPath path(QPointF(n[0].toDouble(), n[1].toDouble()));
            for (int i = 2; i + 1 < n.size() && i < 20000; i += 2) path.lineTo(n[i].toDouble(), n[i + 1].toDouble());
            p.drawPath(path);
        }
    }
    Q_INVOKABLE void shotCrop(const QVariantList &strokes, int x, int y, int w, int h) {
        drawStrokes(strokes);
        shotTake(x, y, w, h);
    }
    static QString freeName(const QString &dir, const QString &what, const QString &type) {
        QDir().mkpath(dir);
        const QString stem = dir + "/" + what + " " + QDateTime::currentDateTime().toString("yyyy-MM-dd HH.mm.ss");
        QString path = stem + type;
        for (int i = 2; QFile::exists(path); ++i) path = stem + " " + QString::number(i) + type;
        return path;
    }
    Q_INVOKABLE void shotStore(const QVariantList &strokes) {
        if (shot.isNull()) return;
        drawStrokes(strokes);
        const bool ok = shot.save(freeName(HOME + "/Pictures/Screenshots", "Screenshot", ".png"), "PNG");
        shotCancel();
        note(ok ? "Screenshot saved in Files, Screenshots" : "The screenshot could not be saved.");
    }

    QProcess *recorder = nullptr;
    QTimer recordClock;
    QString recordFile;
    static const int RECORD_LIMIT = 600;   // ten minutes: a longer one would fill the disk
    Q_INVOKABLE void recordStart(int x, int y, int w, int h, bool mic) {
        shotCancel();
        if (recorder || locked || !mayCapture()) return;
        if (!onPath("ffmpeg")) return note("The screen recorder is not installed.");
        const QRect r = QRect(x, y, w, h) & QRect(0, 0, W, H);
        const int wide = r.width() & ~1, high = r.height() & ~1;   // video needs even sizes
        if (wide < 16 || high < 16) return;
        recordFile = freeName(HOME + "/Videos/Screen recordings", "Recording", ".mp4");
        QStringList args{"-loglevel", "error", "-nostats", "-y", "-f", "x11grab", "-draw_mouse", "1", "-framerate", "15",
                         "-video_size", QString("%1x%2").arg(wide).arg(high),
                         "-i", qEnvironmentVariable("DISPLAY", ":0") + QString("+%1,%2").arg(X + r.x()).arg(Y + r.y())};
        if (mic) args << "-f" << "pulse" << "-i" << "default" << "-c:a" << "aac" << "-b:a" << "96k";
        args << "-c:v" << "libx264" << "-preset" << "ultrafast" << "-crf" << "28" << "-pix_fmt" << "yuv420p"
             << "-t" << QString::number(RECORD_LIMIT) << "-movflags" << "+frag_keyframe+empty_moov" << recordFile;   // playable even if it is cut off
        recorder = new QProcess(this);
        recorder->setStandardOutputFile(QProcess::nullDevice());
        recorder->setStandardErrorFile(QProcess::nullDevice());
        connect(recorder, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this, [this](int code, QProcess::ExitStatus how) {
            recordClock.stop();
            recorder->deleteLater();
            recorder = nullptr;
            M.insert("recording", -1);
            const bool ok = how == QProcess::NormalExit && (code == 0 || code == 255) && QFileInfo(recordFile).size() > 1000;
            if (!ok) QFile::remove(recordFile);
            note(ok ? "Recording saved in Files, Screen recordings" : "The screen could not be recorded.");
        });
        recordClock.disconnect();
        connect(&recordClock, &QTimer::timeout, this, [this] { M.insert("recording", M.value("recording").toInt() + 1); });
        // a moment for the bar to leave the screen, so that it is not in the recording
        QTimer::singleShot(250, this, [this, args] {
            if (!recorder) return;
            recorder->start("ffmpeg", args);
            M.insert("recording", 0);
            recordClock.start(1000);
        });
    }
    Q_INVOKABLE void recordStop() {
        if (!recorder) return;
        if (recorder->state() == QProcess::NotRunning) {
            recorder->deleteLater();
            recorder = nullptr;
            M.insert("recording", -1);
            return;
        }
        recorder->write("q");   // ffmpeg finishes the file properly
        QPointer<QProcess> asked = recorder;
        QTimer::singleShot(6000, this, [asked] { if (asked) asked->terminate(); });
    }
    Q_INVOKABLE void shotCancel() {
        if (QQuickView *v = views.value("shot")) {
            v->setMouseGrabEnabled(false);
            v->setKeyboardGrabEnabled(false);
        }
        dropView("shot");
        shot = QImage();
    }

    // ---------- audio: only the files a parent put there or allowed ----------
    Q_INVOKABLE QVariantList songs() {
        songPaths.clear();
        QVariantList out;
        for (const auto &x : state["audio"].toArray()) {
            const QJsonObject a = x.toObject();
            songPaths << a["path"].toString();
            out << QVariantMap{{"name", QFileInfo(a["name"].toString()).completeBaseName()}, {"path", a["path"].toString()}, {"parent", a["from"].toString() == "parent"}};
        }
        return out;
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
        songs();   // the list may have changed since it was drawn
        if (locked || at < 0 || at >= songPaths.size()) return;
        if (!onPath("mpv") || blocked().contains("mpv") || !allowed("audio")) return note("Audio can't play here.");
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
        daemonAsk(this, "opened", {{"name", "Audio"}}, [](bool, const QJsonValue &) {});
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
            recordStop();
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
            prayerAsk = true, prayerByHand = false;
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
    // ---------- the power button ----------
    // Its own screen over everything, the lock and the prayer sheet too. The key and acpid both report one press,
    // so a second report straight after the first is the same press.
    bool powering = false;
    QElapsedTimer powerPressed;
    void powerMenu() {
        if (powering || (powerPressed.isValid() && powerPressed.elapsed() < 1500)) return;
        powerPressed.start();
        powering = true;
        panelClose();
        shotCancel();
        dropView("toast");
        dropView("osd");
        views["powermenu"]->show();
        holdPower();
        emit powerShown();
    }
    void holdPower() {
        QQuickView *v = views["powermenu"];
        v->raise();
        v->requestActivate();
        v->setKeyboardGrabEnabled(true);
        v->setMouseGrabEnabled(true);
    }
    Q_INVOKABLE void powerClose() {
        if (!powering) return;
        powering = false;
        powerPressed.start();
        QQuickView *v = views["powermenu"];
        v->setKeyboardGrabEnabled(false);
        v->setMouseGrabEnabled(false);
        v->hide();
        holdLock();
        if (praying) holdSheet();
    }
    void holdLock() {
        if (!locked) return;
        if (powering) return holdPower();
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
            if (k == Qt::Key_PowerOff || k == Qt::Key_PowerDown) {
                powerMenu();
                return true;
            }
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
                    const bool right = static_cast<QMouseEvent *>(e)->button() == Qt::RightButton;
                    panelClose();
                    if (onShelf && shelf->rootObject())
                        QMetaObject::invokeMethod(shelf->rootObject(), "pressAt", Q_ARG(QVariant, at.x() - shelf->x()), Q_ARG(QVariant, at.y() - shelf->y()), Q_ARG(QVariant, right));
                    return true;
                }
            } else if (w != views.value("shelf") && w != views.value("shot") && w != views.value("moment")) {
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
    // Feather 3.0 had four desktops. A window manager still running with them after an update is brought down to
    // one, so no window is left on a desktop that can no longer be reached: openbox moves them over itself.
    void oneDesktop() {
        auto *x = qGuiApp->nativeInterface<QNativeInterface::QX11Application>();
        if (!x) return;
        xcb_connection_t *c = x->connection();
        const xcb_window_t root = xcb_setup_roots_iterator(xcb_get_setup(c)).data->root;
        uint32_t count = 0;
        if (auto *r = xcb_get_property_reply(c, xcb_get_property(c, 0, root, xatom("_NET_NUMBER_OF_DESKTOPS"), XCB_ATOM_CARDINAL, 0, 1), nullptr)) {
            if (xcb_get_property_value_length(r) == 4) memcpy(&count, xcb_get_property_value(r), 4);
            free(r);
        }
        if (count <= 1) return;
        writeOpenbox(fsUser, light);  // the old key bindings go too
        spawnDetached({"openbox", "--reconfigure"});
        QTimer::singleShot(700, this, [c, root] {
            auto send = [c, root](const char *what, uint32_t value) {
                xcb_client_message_event_t e{};
                e.response_type = XCB_CLIENT_MESSAGE;
                e.format = 32;
                e.window = root;
                e.type = xatom(what);
                e.data.data32[0] = value;
                xcb_send_event(c, 0, root, XCB_EVENT_MASK_SUBSTRUCTURE_REDIRECT | XCB_EVENT_MASK_SUBSTRUCTURE_NOTIFY, reinterpret_cast<const char *>(&e));
            };
            send("_NET_NUMBER_OF_DESKTOPS", 1);
            send("_NET_CURRENT_DESKTOP", 0);
            xcb_flush(c);
        });
    }
    void watchWindows() {
        // told by the X server when the front window or the list of windows changes: nothing is polled
        auto *p = new QProcess(this);
        connect(p, &QProcess::readyReadStandardOutput, this, [this, p] {
            while (p->canReadLine()) {
                p->readLine();
                frontTimer.start(60);
            }
        });
        p->start("xprop", {"-spy", "-root", "_NET_ACTIVE_WINDOW", "_NET_CLIENT_LIST"});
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
    // For the tests: every place, in the windows that are open, where words lie under or over a button.
    static QRectF shownRect(QQuickItem *item) {   // what of it can be seen, after everything that clips it
        QRectF r = item->mapRectToScene(QRectF(0, 0, item->width(), item->height()));
        for (QQuickItem *p = item->parentItem(); p; p = p->parentItem())
            if (p->clip()) r &= p->mapRectToScene(QRectF(0, 0, p->width(), p->height()));
        return r;
    }
    static void gather(QQuickItem *item, QList<QQuickItem *> &words, QList<QQuickItem *> &buttons) {
        if (!item->isVisible() || item->opacity() < 0.05) return;
        if (item->inherits("QQuickText") && !item->property("text").toString().trimmed().isEmpty()) words << item;
        if (item->property("ringRadius").isValid()) buttons << item;   // Tap, and all that is built on it
        for (QQuickItem *child : item->childItems()) gather(child, words, buttons);
    }
    void overlaps() {
        int found = 0;
        for (auto it = apps.begin(); it != apps.end(); ++it) {
            if (!it.value()->rootObject()) continue;
            QList<QQuickItem *> words, buttons;
            gather(it.value()->rootObject(), words, buttons);
            for (QQuickItem *w : words)
                for (QQuickItem *b : buttons) {
                    bool inside = false;
                    for (QQuickItem *p = w; p; p = p->parentItem()) inside = inside || p == b;
                    if (inside) continue;
                    // the drawn letters, not the empty rest of a wide line
                    const double wide = std::min(w->width(), w->property("contentWidth").toDouble());
                    const double left = w->property("effectiveHorizontalAlignment").toInt() == Qt::AlignHCenter ? (w->width() - wide) / 2
                                        : w->property("effectiveHorizontalAlignment").toInt() == Qt::AlignRight ? w->width() - wide : 0;
                    const QRectF text = w->mapRectToScene(QRectF(left, 0, wide, w->property("contentHeight").toDouble())) & shownRect(w).adjusted(0, -2, 0, 2);
                    const QRectF hit = text & shownRect(b);
                    if (hit.width() < 3 || hit.height() < 4 || shownRect(b).contains(shownRect(w))) continue;
                    ++found;
                    fprintf(stderr, "overlap in %s: \"%s\" and a button, %dx%d at %d,%d\n", qPrintable(it.key()), qPrintable(w->property("text").toString().left(40)),
                            int(hit.width()), int(hit.height()), int(hit.x()), int(hit.y()));
                }
        }
        fprintf(stderr, "overlaps: %d\n", found);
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
                if (cmd == "power") return powerMenu();   // and so does the power button, on the prayer sheet as well
                if (locked || praying || powering) return;
                if (cmd == "launcher") panel("launcher");
                else if (cmd == "screenshot") shotStart();
                else if (cmd == "lock") breakStart();
                else if (cmd == "fullscreen") fullscreen();
                else if (cmd == "terminal") open("terminal");
                else if (cmd == "escape") { panelClose(); shotCancel(); }
                else if (testMode() && cmd == "overlaps") overlaps();
                else if (testMode() && cmd.startsWith("open:")) { const QStringList w = QString::fromUtf8(cmd).split(':'); open(w.value(1), w.mid(2).join(':')); }  // screenshot runs
            });
        });
    }

signals:
    void pointerChanged();
    void noted(const QString &text);
    void keyLevel(const QString &kind, const QVariant &level);
    void lockShown();
    void powerShown();
    void prayerShown();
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
        shell->otherNotice(summary);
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

// The pictures the login screen (slimski) shows: the wallpaper behind, and a panel with the child's profile card and
// the two boxes slimski types into. The installer draws them once, and featherd draws them again when the level,
// rank or card changes. Only what the card shows is handed in; nothing private is read here.
static const int LOGIN_W = 480, LOGIN_H = 500, LOGIN_PASS_Y = 416, LOGIN_BOX_X = 36, LOGIN_BOX_H = 52;
// Test mode only: draws one design page to a picture. --render-sheet page.qml out.png width height dark|light base
static int renderSheet(int, char **argv) {
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QQuickWindow::setSceneGraphBackend("software");
    int count = 1;
    QGuiApplication app(count, argv);
    for (const QString &f : QDir(SHARE + "/ui/fonts").entryList({"*.ttf"})) QFontDatabase::addApplicationFont(SHARE + "/ui/fonts/" + f);
    QQmlPropertyMap state, local;
    QObject none;
    state.insert("mode", QString::fromLocal8Bit(argv[6]));
    state.insert("wall", "dusk");
    state.insert("base", QString::fromLocal8Bit(argv[7]));
    local.insert("now", (double)time(nullptr));
    QQuickView view;
    view.engine()->addImageProvider("art", new Art(SHARE + "/ui"));
    view.rootContext()->setContextProperty("S", &state);
    view.rootContext()->setContextProperty("M", &local);
    view.rootContext()->setContextProperty("sh", &none);
    view.rootContext()->setContextProperty("uiDir", QUrl::fromLocalFile(SHARE + "/ui").toString());
    view.setResizeMode(QQuickView::SizeRootObjectToView);
    view.resize(QByteArray(argv[4]).toInt(), QByteArray(argv[5]).toInt());
    view.setSource(QUrl::fromLocalFile(QString::fromLocal8Bit(argv[2])));
    view.show();
    QElapsedTimer clock;
    clock.start();
    const int film = QByteArray(qgetenv("FRAMES_MS")).toInt();   // a recording: frames for this long, named by their time
    if (film > 0) {
        while (clock.elapsed() < film) {
            const qint64 at = clock.elapsed();
            view.grabWindow().save(QString::fromLocal8Bit(argv[3]) + QString("-%1.png").arg(at, 6, 10, QChar('0')), "PNG", 90);
            while (clock.elapsed() < at + 40) app.processEvents(QEventLoop::AllEvents, 5);
        }
        return 0;
    }
    while (clock.elapsed() < 1500) app.processEvents(QEventLoop::AllEvents, 50);
    return view.grabWindow().save(QString::fromLocal8Bit(argv[3])) ? 0 : 1;
}

static int renderLogin(int argc, char **argv) {
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QGuiApplication app(argc, argv);
    for (const QString &f : QDir(SHARE + "/ui/fonts").entryList({"*.ttf"})) QFontDatabase::addApplicationFont(SHARE + "/ui/fonts/" + f);
    const QString out = QString::fromLocal8Bit(argv[2]), size = QString::fromLocal8Bit(argv[3]);
    QString name = QString::fromLocal8Bit(argv[4]).trimmed().left(24);
    const int w = size.section('x', 0, 0).toInt(), h = size.section('x', 1, 1).toInt();
    if (w < 640 || h < 480 || w > 8000 || h > 8000 || name.isEmpty()) return 2;
    name[0] = name[0].toUpper();
    const QJsonObject pub = argc > 5 ? QJsonDocument::fromJson(argv[5]).object() : QJsonObject();
    auto word = [&](const char *k, const char *other) { const QString v = pub[k].toString(); return v.isEmpty() || v.contains('/') ? QString(other) : v; };
    Art art(SHARE + "/ui");
    auto pic = [&](const QString &id, int pw, int ph) { QSize got; return art.requestImage(id, &got, QSize(pw, ph)); };

    QImage back(w, h, QImage::Format_RGB32);
    back.fill(QColor("#130f2a"));
    {
        QPainter p(&back);
        p.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform | QPainter::TextAntialiasing);
        QImage wall(SHARE + "/ui/walls/" + word("wall", "dusk") + ".jpg");
        if (wall.isNull()) wall = QImage(SHARE + "/ui/walls/dusk.jpg");
        if (!wall.isNull()) {
            const QImage big = wall.scaled(w, h, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
            p.drawImage(0, 0, big, (big.width() - w) / 2, (big.height() - h) / 2, w, h);
        }
        p.fillRect(back.rect(), QColor(10, 8, 28, 120));
        QFont f("Roboto");
        if ((h - LOGIN_H) / 2 >= 70) {   // room above the card for a greeting
            f.setPixelSize(36);
            f.setWeight(QFont::Bold);
            p.setFont(f);
            p.setPen(QColor(255, 255, 255));
            p.drawText(QRect(0, (h - LOGIN_H) / 2 - 66, w, 46), Qt::AlignCenter, "Welcome back");
            f.setWeight(QFont::Normal);
        }
        f.setPixelSize(15);
        p.setFont(f);
        p.setPen(QColor(255, 255, 255, 225));
        p.drawText(QRect(0, h - 76, w, 24), Qt::AlignCenter, "Type your password and press Enter");
        p.setPen(QColor(255, 255, 255, 160));
        p.drawText(QRect(0, h - 50, w, 24), Qt::AlignCenter, "Someone else? Press Enter with the password empty, then type your name");
    }
    QImage card(LOGIN_W, LOGIN_H, QImage::Format_ARGB32_Premultiplied);
    card.fill(Qt::transparent);
    {
        QPainter p(&card);
        p.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing | QPainter::SmoothPixmapTransform);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#1f1a3d"));
        p.drawRoundedRect(QRectF(0, 0, LOGIN_W, LOGIN_H), 36, 36);
        p.drawImage(16, 16, pic("card/" + word("card", "dawn") + "/24", LOGIN_W - 32, 150));
        p.setBrush(QColor(0, 0, 0, 50));
        p.drawRoundedRect(QRectF(16, 16, LOGIN_W - 32, 150), 24, 24);
        p.setBrush(QColor("#1f1a3d"));   // the portrait stands out of the banner
        p.drawEllipse(QPointF(LOGIN_W / 2, 152), 70, 70);
        p.drawImage(LOGIN_W / 2 - 64, 88, pic("avatar/" + word("avatar", "robin") + "/" + word("frame", "plain"), 128, 128));
        QFont f("Roboto");
        auto text = [&](const QRect &r, int px, bool bold, const QColor &c, const QString &s, int align = Qt::AlignCenter) {
            f.setPixelSize(px);
            f.setWeight(bold ? QFont::Bold : QFont::Normal);
            p.setFont(f);
            p.setPen(c);
            p.drawText(r, align, QFontMetrics(f).elidedText(s, Qt::ElideRight, r.width()));
        };
        const int level = qBound(1, pub["level"].toInt(1), 100);
        text(QRect(30, 228, LOGIN_W - 60, 42), 32, true, Qt::white, name);
        // the rank's medal and name, centred together
        const QString title = word("rank", "Hatchling");
        f.setPixelSize(16);
        f.setWeight(QFont::Bold);
        const int wide = 34 + QFontMetrics(f).horizontalAdvance(title), left = (LOGIN_W - wide) / 2;
        p.drawImage(left, 276, pic("rankmedal/" + QString::number(qBound(0, pub["art"].toInt(), 999)), 28, 28));
        text(QRect(left + 34, 276, wide - 30, 28), 16, true, QColor("#e8ecff"), title, Qt::AlignLeft | Qt::AlignVCenter);
        // three things worth coming back for
        const int streak = qMax(0, pub["streak"].toInt());
        const QString league = word("league", "");
        const struct { QString value, what; QColor colour; } tiles[] = {
            {QString::number(level), "Level", QColor("#7cc0ff")},
            {QString::number(streak), "Day streak", QColor("#ffa24c")},
            {league.isEmpty() ? QString("-") : league, "League", QColor("#ffd75e")}};
        const int each = (LOGIN_W - 2 * LOGIN_BOX_X - 16) / 3;
        for (int i = 0; i < 3; ++i) {
            const QRect r(LOGIN_BOX_X + i * (each + 8), 318, each, 62);
            p.setPen(Qt::NoPen);
            p.setBrush(QColor("#2a2450"));
            p.drawRoundedRect(r, 18, 18);
            text(QRect(r.x() + 6, r.y() + 8, r.width() - 12, 28), i == 2 ? 18 : 23, true, tiles[i].colour, tiles[i].value);
            text(QRect(r.x() + 6, r.y() + 36, r.width() - 12, 18), 12, false, QColor("#b9b3dc"), tiles[i].what);
        }
        text(QRect(LOGIN_BOX_X + 4, LOGIN_PASS_Y - 24, 200, 18), 13, false, QColor("#c9c4e8"), "Password", Qt::AlignLeft | Qt::AlignVCenter);
        p.setPen(QPen(QColor("#8f7cf0"), 2));
        p.setBrush(QColor("#332c5c"));
        p.drawRoundedRect(QRectF(LOGIN_BOX_X + 1, LOGIN_PASS_Y + 1, LOGIN_W - 2 * LOGIN_BOX_X - 2, LOGIN_BOX_H - 2), 25, 25);
    }
    QDir().mkpath(out);
    return back.save(out + "/background.png") && card.save(out + "/panel.png") ? 0 : 1;
}

int main(int argc, char **argv) {
    if (argc == 2 && std::string(argv[1]) == "--encode-screen") {   // raw pixels in, a JPEG out; runs as nobody
        QCoreApplication app(argc, argv);
        QFile in;
        if (!in.open(stdin, QIODevice::ReadOnly)) return 1;
        const QByteArray head = in.readLine(64);
        int w = 0, h = 0;
        if (sscanf(head.constData(), "FGRB %d %d", &w, &h) != 2 || w < 1 || h < 1 || w > 7680 || h > 4320) return 1;
        const QByteArray pixels = in.readAll();
        if (pixels.size() != qsizetype(w) * h * 4) return 1;
        const QImage image(reinterpret_cast<const uchar *>(pixels.constData()), w, h, w * 4, QImage::Format_RGB32);
        QFile out;
        return out.open(stdout, QIODevice::WriteOnly) && image.save(&out, "JPG", 82) ? 0 : 1;
    }
    // Nor may another program of the child's reach into it while it runs (a debugger, or its memory).
    if (!testMode()) prctl(PR_SET_DUMPABLE, 0);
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
    if (argc > 1 && std::string(argv[1]) == "--write-pointer") return pointer::write(QDir::homePath()) ? 0 : 1;
    if (argc > 1 && std::string(argv[1]) == "--write-openbox") {
        QString path = Shell::writeOpenbox(false);
        puts(qPrintable(path));
        return path.isEmpty() ? 1 : 0;
    }
    if (argc > 3 && std::string(argv[1]) == "--warn") return warning(argc, argv);
    if (argc > 4 && std::string(argv[1]) == "--render-login") return renderLogin(argc, argv);
    if (argc > 7 && std::string(argv[1]) == "--render-sheet" && testMode()) return renderSheet(argc, argv);
    bool selfTest = argc > 1 && std::string(argv[1]) == "--self-test";
    if (selfTest) qputenv("QT_QPA_PLATFORM", "offscreen");
    QQuickWindow::setDefaultAlphaBuffer(true);
    QGuiApplication app(argc, argv);
    if (selfTest) {  // used by the installer: can every screen be loaded with this system's Qt?
        // Each screen is built once with nothing to show: some faults only appear when an object is made. One engine
        // serves many windows, and what it has loaded can change what a name means later (3.1.0: after a learning
        // app, the Feather app stayed black). So everything is built twice, the packages first and then last.
        QQuickWindow window;
        int bad = 0;
        QStringList own, packaged, names;
        for (const QString &f : QDir(SHARE + "/qml").entryList({"*.qml"})) own << SHARE + "/qml/" + f;
        for (auto &p : scanPackages(appsRoot())) {   // screens that packages bring, and the parts they load later
            if (p.qml.empty()) continue;
            const QString dir = QString::fromStdString(p.dir);
            for (const QString &f : QDir(dir).entryList({"*.qml"})) packaged << dir + "/" + f;
        }
        if (own.isEmpty()) ++bad;
        for (const QString &f : own + packaged) {   // two files of one name are that same fault waiting to happen
            const QString name = f.section('/', -1);
            if (names.contains(name)) { fprintf(stderr, "Two screen files are called %s\n", qPrintable(name)); ++bad; }
            names << name;
        }
        const QStringList orders[] = {packaged + own, own + packaged};
        for (const QStringList &order : orders) {
            QQmlEngine engine;
            engine.addImageProvider("art", new Art(SHARE + "/ui"));
            engine.addImportPath(SHARE + "/qml");   // FeatherUI, for screens that come as packages
            engine.setOutputWarningsToStandardError(false);   // empty data makes the bindings complain; that is expected
            QQmlPropertyMap state, local;
            QObject none;
            engine.rootContext()->setContextProperty("S", &state);
            engine.rootContext()->setContextProperty("M", &local);
            engine.rootContext()->setContextProperty("sh", &none);
            FileBox box;
            engine.rootContext()->setContextProperty("fb", &box);
            engine.rootContext()->setContextProperty("uiDir", QUrl::fromLocalFile(SHARE + "/ui").toString());
            for (const QString &f : order) {
                QQmlComponent c(&engine, QUrl::fromLocalFile(f));
                QObject *made = c.isError() || f.endsWith("/qml/Theme.qml") ? nullptr : c.create();
                for (const auto &e : c.errors()) { fprintf(stderr, "%s\n", qPrintable(e.toString())); ++bad; }
                delete made;
            }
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
