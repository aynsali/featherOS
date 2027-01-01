// The Files app's hands. It runs as the child and shows only the child's own folders and plugged-in drives:
// no hidden folders, no links that lead elsewhere, and no "open with" window that could browse further.
#pragma once
#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QCryptographicHash>
#include <QImageReader>
#include <QStandardPaths>
#include <QObject>
#include <QPainter>
#include <QPainterPath>
#include <QProcess>
#include <QQuickImageProvider>
#include <QUrl>
#include <QVariant>

namespace filebox {

inline QString home() { return QFileInfo(QDir::homePath()).canonicalFilePath(); }
inline QString binFiles() { return home() + "/.local/share/Trash/files"; }
inline QString binInfo() { return home() + "/.local/share/Trash/info"; }

// Sticks and cards that were plugged in. The computer's other partitions are not the child's to browse.
inline bool removable(const QString &source, const QString &at) {
    if (qEnvironmentVariableIsSet("FEATHER_TEST") && source == "tmpfs" && at.contains("usb")) return true;  // the test's stand-in
    if (!source.startsWith("/dev/")) return false;
    const QString name = QFileInfo(source).canonicalFilePath().section('/', -1);
    const QString sys = QFileInfo("/sys/class/block/" + name).canonicalFilePath();
    if (sys.isEmpty()) return false;
    if (sys.contains("/usb")) return true;
    for (const QString &flag : {sys + "/removable", sys + "/../removable"}) {
        QFile f(flag);
        if (f.open(QIODevice::ReadOnly)) return f.readAll().trimmed() == "1";
    }
    return false;
}
inline QStringList drives() {
    QStringList out;
    QFile m("/proc/self/mountinfo");
    if (!m.open(QIODevice::ReadOnly)) return out;
    for (const QByteArray &line : m.readAll().split('\n')) {
        const QList<QByteArray> f = line.split(' ');
        const int dash = f.indexOf("-");
        if (f.size() < 5 || dash < 0 || f.size() < dash + 3) continue;
        const QString at = QString::fromUtf8(QByteArray(f[4]).replace("\\040", " "));
        if ((at.startsWith("/media/") || at.startsWith("/mnt/") || at.startsWith("/run/media/")) && removable(QString::fromUtf8(f[dash + 2]), at)) out << at;
    }
    return out;
}
inline bool under(const QString &path, const QString &root) { return path == root || path.startsWith(root + "/"); }
// May the child's Files app look at or change this? Links are followed first, so none can lead outside.
inline bool allowed(const QString &path) {
    const QString real = QFileInfo(path).canonicalFilePath();
    if (real.isEmpty()) return false;
    QStringList roots = drives();
    roots.prepend(home());
    if (under(real, binFiles())) return true;
    for (const QString &root : roots)
        if (under(real, root)) return !real.mid(root.size()).contains("/.");
    return false;
}
// the folders the sidebar is built on stay where they are
inline bool standardFolder(const QString &real) {
    for (const char *d : {"Documents", "Pictures", "Music", "Videos", "Downloads"})
        if (real == home() + "/" + d) return true;
    return false;
}
inline bool goodName(const QString &n) { return !n.isEmpty() && n.size() <= 120 && !n.startsWith('.') && !n.contains('/') && !n.contains(QChar(0)) && n != ".."; }
inline QString kindOf(const QFileInfo &f) {
    if (f.isDir()) return "folder";
    const QString s = f.suffix().toLower();
    if (QStringList{"jpg", "jpeg", "png", "gif", "bmp", "webp", "svg"}.contains(s)) return "image";
    if (QStringList{"mp4", "mkv", "webm", "avi", "mov", "m4v", "3gp"}.contains(s)) return "video";
    if (QStringList{"mp3", "ogg", "wav", "flac", "m4a", "opus", "aac"}.contains(s)) return "audio";
    if (s == "pdf") return "pdf";
    if (QStringList{"doc", "docx", "odt", "rtf"}.contains(s)) return "doc";
    if (QStringList{"xls", "xlsx", "ods"}.contains(s)) return "sheet";
    if (QStringList{"ppt", "pptx", "odp"}.contains(s)) return "slides";
    if (QStringList{"zip", "tar", "gz", "xz", "bz2", "7z", "rar"}.contains(s)) return "archive";
    if (QStringList{"py", "sh", "js", "html", "css", "c", "cpp", "h", "java"}.contains(s)) return "code";
    if (QStringList{"txt", "md", "log", "csv", "json", "xml", "ini", "conf", "yml", "yaml"}.contains(s)) return "text";
    return "file";
}
// a free name in a folder: "Photo.jpg", then "Photo 2.jpg"
inline QString freeName(const QString &dir, const QString &name) {
    QString out = dir + "/" + name;
    const int dot = name.lastIndexOf('.');
    const QString stem = dot > 0 ? name.left(dot) : name, tail = dot > 0 ? name.mid(dot) : QString();
    for (int i = 2; QFileInfo::exists(out) || QFileInfo(out).isSymLink(); ++i) out = dir + "/" + stem + " " + QString::number(i) + tail;
    return out;
}

// Small pictures for the grid, for photos and videos. They are made away from the screen thread, only when a tile
// is on screen, and kept in the cache folder so the hard disk is read once. A file that waits for a parent is not
// readable, so nothing of it is ever drawn.
inline QString thumbCache() { return home() + "/.cache/feather/thumbs"; }
inline void trimThumbs(qint64 limit = 60 * 1024 * 1024) {
    const QFileInfoList all = QDir(thumbCache()).entryInfoList(QDir::Files, QDir::Time);  // newest first
    qint64 total = 0;
    for (const QFileInfo &f : all)
        if ((total += f.size()) > limit) QFile::remove(f.filePath());
}
class Thumbs : public QQuickImageProvider {
public:
    Thumbs() : QQuickImageProvider(QQuickImageProvider::Image, QQmlImageProviderBase::ForceAsynchronousImageLoading) {}
    QImage requestImage(const QString &id, QSize *size, const QSize &) override {
        const QString path = QString::fromUtf8(QByteArray::fromBase64(id.section('/', 0, 0).toLatin1(), QByteArray::Base64UrlEncoding));
        const QSize tile(240, 180);
        if (size) *size = tile;
        const QFileInfo file(path);
        if (!allowed(path) || !file.isReadable()) return {};
        const QString key = thumbCache() + "/" + QString::fromLatin1(QCryptographicHash::hash((path + "\n" + QString::number(file.size()) + "\n" +
                                                                     QString::number(file.lastModified().toMSecsSinceEpoch())).toUtf8(), QCryptographicHash::Sha1).toHex()) + ".png";
        QImage kept(key);
        if (!kept.isNull()) return kept;
        QImage picture = kindOf(file) == "video" ? frame(path) : still(path, tile);
        if (picture.isNull()) return {};
        if (picture.width() < tile.width() || picture.height() < tile.height()) picture = picture.scaled(tile, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
        QImage out(tile, QImage::Format_ARGB32_Premultiplied);
        out.fill(Qt::transparent);
        QPainter p(&out);
        p.setRenderHint(QPainter::Antialiasing);
        QPainterPath round;
        round.addRoundedRect(QRectF(0, 0, tile.width(), tile.height()), 26, 26);
        p.setClipPath(round);
        p.drawImage(QPoint((tile.width() - picture.width()) / 2, (tile.height() - picture.height()) / 2), picture);
        p.end();
        QDir().mkpath(thumbCache());
        out.save(key, "PNG");
        return out;
    }
    static QImage still(const QString &path, const QSize &tile) {
        if (QFileInfo(path).size() > 40 * 1024 * 1024) return {};
        QImageReader reader(path);
        reader.setAutoTransform(true);
        const QSize full = reader.size();
        if (full.isValid()) {
            if (full.width() * qint64(full.height()) > 80000000) return {};
            QSize want = full.scaled(tile, Qt::KeepAspectRatioByExpanding);
            if (reader.transformation() & QImageIOHandler::TransformationRotate90) want = full.scaled(tile.transposed(), Qt::KeepAspectRatioByExpanding);
            reader.setScaledSize(want);
        }
        return reader.read();
    }
    static QImage frame(const QString &path) {
        const QString tool = QStandardPaths::findExecutable("ffmpeg");
        if (tool.isEmpty()) return {};
        QProcess p;
        p.start(tool, {"-v", "error", "-nostdin", "-protocol_whitelist", "file", "-ss", "1", "-i", path, "-frames:v", "1", "-vf", "scale=360:-1", "-f", "image2pipe", "-vcodec", "png", "-"});
        if (!p.waitForFinished(4000)) { p.kill(); p.waitForFinished(500); return {}; }
        return QImage::fromData(p.readAllStandardOutput(), "PNG");
    }
};

}  // namespace filebox

class FileBox : public QObject {
    Q_OBJECT
public:
    explicit FileBox(QObject *parent = nullptr) : QObject(parent) {}

    Q_INVOKABLE QVariantList places() const {
        using namespace filebox;
        QVariantList out;
        const QString h = home();
        auto add = [&](const QString &name, const QString &path, const QString &icon, const QString &tile) {
            out << QVariantMap{{"name", name}, {"path", path}, {"icon", icon}, {"tile", tile}};
        };
        add("My files", h, "home", "#8e8e93");
        for (const auto &p : {std::pair<const char *, const char *>{"Downloads", "download"}, {"Documents", "doc"}, {"Pictures", "pic"}, {"Videos", "video"}}) {
            QDir().mkpath(h + "/" + p.first);
            add(p.first, h + "/" + p.first, p.second, "#0a84ff");
        }
        if (QDir(h + "/Pictures/Screenshots").exists()) add("Screenshots", h + "/Pictures/Screenshots", "camera", "#5856d6");
        if (QDir(h + "/Videos/Screen recordings").exists()) add("Screen recordings", h + "/Videos/Screen recordings", "play", "#c5221f");
        for (const QString &d : drives())   // a stick is looked at through the rules service, which copies from it
            add(d.section('/', -1), "usb:" + d.section('/', -1), "usb", "#5856d6");
        add("Bin", "bin", "trash", "#8e8e93");
        return out;
    }

    static QVariantMap row(const QFileInfo &f) {
        using namespace filebox;
        const QString kind = kindOf(f);
        const bool locked = !f.isReadable();   // waiting for a parent
        QString thumb;
        if ((kind == "image" || kind == "video") && !locked)
            thumb = "image://thumb/" + QString::fromLatin1(f.filePath().toUtf8().toBase64(QByteArray::Base64UrlEncoding)) + "/" + QString::number(f.lastModified().toSecsSinceEpoch());
        return {{"name", f.fileName()}, {"path", f.filePath()}, {"kind", kind}, {"size", f.size()}, {"at", f.lastModified().toSecsSinceEpoch()}, {"thumb", thumb},
                {"locked", locked}, {"url", kind == "image" && !locked ? QUrl::fromLocalFile(f.filePath()).toString() : QString()}};
    }
    // sort: "name", "date" (newest first), "size" (largest first) or "type"; folders stay on top
    static void order(QVariantList &rows, const QString &sort) {
        std::stable_sort(rows.begin(), rows.end(), [&](const QVariant &x, const QVariant &y) {
            const QVariantMap a = x.toMap(), b = y.toMap();
            const bool fa = a["kind"] == "folder", fb = b["kind"] == "folder";
            if (fa != fb) return fa;
            if (sort == "date") return a["at"].toLongLong() > b["at"].toLongLong();
            if (sort == "size" && !fa) return a["size"].toLongLong() > b["size"].toLongLong();
            if (sort == "type" && a["kind"] != b["kind"]) return a["kind"].toString() < b["kind"].toString();
            return QString::localeAwareCompare(a["name"].toString().toLower(), b["name"].toString().toLower()) < 0;
        });
    }
    Q_INVOKABLE QVariantMap list(const QString &path, const QString &sort = "name") const {
        using namespace filebox;
        QVariantList rows;
        const bool bin = path == "bin";
        const QString dir = bin ? binFiles() : path;
        if (bin) QDir().mkpath(dir);
        if (!allowed(dir)) return {{"rows", rows}, {"missing", true}};
        const QFileInfoList all = QDir(dir).entryInfoList(QDir::Dirs | QDir::Files | QDir::NoDotAndDotDot | QDir::NoSymLinks, QDir::DirsFirst | QDir::Name);
        for (const QFileInfo &f : all) {
            if (rows.size() >= 1500) break;
            rows << row(f);
        }
        order(rows, sort);
        return {{"rows", rows}, {"more", int(all.size() - rows.size())}};
    }
    // names holding the words, in this folder and the folders under it
    Q_INVOKABLE QVariantList search(const QString &dir, const QString &words, const QString &sort = "name") const {
        using namespace filebox;
        QVariantList rows;
        if (words.trimmed().isEmpty() || !allowed(dir)) return rows;
        QDirIterator it(dir, QDir::Dirs | QDir::Files | QDir::NoDotAndDotDot | QDir::NoSymLinks, QDirIterator::Subdirectories);
        for (int seen = 0; it.hasNext() && seen < 8000 && rows.size() < 200; ++seen) {
            const QFileInfo f(it.next());
            if (f.fileName().contains(words.trimmed(), Qt::CaseInsensitive) && allowed(f.filePath())) rows << row(f);
        }
        order(rows, sort);
        return rows;
    }
    // the path bar: [name, path] from the top folder down to this one
    Q_INVOKABLE QVariantList crumbs(const QString &path) const {
        using namespace filebox;
        QVariantList out;
        if (path == "bin") return {QVariantMap{{"name", "Bin"}, {"path", "bin"}}};
        const QString h = home();
        QString root = h, name = "My files";
        for (const QString &d : drives())
            if (under(path, d)) root = d, name = d.section('/', -1);
        out << QVariantMap{{"name", name}, {"path", root}};
        QString at = root;
        for (const QString &part : path.mid(root.size()).split('/', Qt::SkipEmptyParts)) {
            at += "/" + part;
            out << QVariantMap{{"name", part}, {"path", at}};
        }
        return out;
    }
    Q_INVOKABLE QString newFile(const QString &dir, const QString &name) {
        QString n = name.trimmed();
        if (!n.contains('.')) n += ".txt";
        if (!filebox::allowed(dir) || !filebox::goodName(n)) return "That name cannot be used.";
        QFile f(dir + "/" + n);
        if (f.exists() || !f.open(QIODevice::WriteOnly | QIODevice::NewOnly)) return "Something with that name is already there.";
        f.close();
        emit changed();
        return {};
    }

    Q_INVOKABLE QString readText(const QString &path) const {
        if (!filebox::allowed(path)) return {};
        QFile f(path);
        if (!f.open(QIODevice::ReadOnly)) return {};
        QString text = QString::fromUtf8(f.read(100 * 1024));
        if (!f.atEnd()) text += "\n\n… the rest of this file is not shown here.";
        return text;
    }
    // video and PDF open in players that have no window for browsing to other files. Sound belongs to the Audio app.
    Q_INVOKABLE QString play(const QString &path, const QStringList &blocked) {
        if (!filebox::allowed(path) || !QFileInfo(path).isReadable()) return "That file cannot be opened.";
        const QString kind = filebox::kindOf(QFileInfo(path));
        QStringList cmd;
        if (kind == "video") cmd = {"mpv", "--no-config", "--no-terminal", "--ytdl=no", "--load-scripts=no", "--force-window=yes", "--", path};
        else if (kind == "pdf") cmd = {"mupdf", path};
        if (cmd.isEmpty()) return "Files cannot show this kind of file. Open it from its own app.";
        if (blocked.contains(cmd[0])) return "Your parent has stopped the app that opens this.";
        const QString program = cmd.takeFirst();
        if (QStandardPaths::findExecutable(program).isEmpty()) return "The app that opens this is not installed.";
        auto *p = new QProcess(this);
        connect(p, &QProcess::finished, p, &QObject::deleteLater);
        p->start(program, cmd);
        return {};
    }

    Q_INVOKABLE QString newFolder(const QString &dir, const QString &name) {
        const QString n = name.trimmed();
        if (!filebox::allowed(dir) || !filebox::goodName(n)) return "That name cannot be used.";
        if (QFileInfo::exists(dir + "/" + n)) return "Something with that name is already there.";
        if (!QDir(dir).mkdir(n)) return "The folder could not be made here.";
        emit changed();
        return {};
    }
    Q_INVOKABLE QString rename(const QString &path, const QString &name) {
        const QString n = name.trimmed();
        const QFileInfo f(path);
        if (!filebox::allowed(path) || f.isSymLink() || !filebox::goodName(n)) return "That name cannot be used.";
        if (n == f.fileName()) return {};
        if (filebox::standardFolder(f.canonicalFilePath())) return "That folder stays.";
        const QString to = f.path() + "/" + n;
        if (QFileInfo::exists(to)) return "Something with that name is already there.";
        if (!QDir().rename(path, to)) return "It could not be renamed.";
        emit changed();
        return {};
    }
    // copying and moving run beside the screen, so a big video does not freeze it
    Q_INVOKABLE QString paste(const QString &source, const QString &dir, bool move) {
        const QFileInfo f(source);
        if (!filebox::allowed(source) || !filebox::allowed(dir) || f.isSymLink()) return "That cannot be done here.";
        if (filebox::under(QFileInfo(dir).canonicalFilePath(), f.canonicalFilePath())) return "A folder cannot go inside itself.";
        if (move && f.path() == dir) return {};
        if (move && filebox::standardFolder(f.canonicalFilePath())) return "That folder stays.";
        run(move ? QStringList{"mv", "-n", "--", source, filebox::freeName(dir, f.fileName())} : QStringList{"cp", "-a", "--", source, filebox::freeName(dir, f.fileName())});
        return {};
    }
    // deleting puts it in the bin, where it stays until someone restores it
    Q_INVOKABLE QString remove(const QString &path) {
        using namespace filebox;
        const QFileInfo f(path);
        if (!allowed(path) || f.isSymLink()) return "That cannot be deleted here.";
        const QString real = f.canonicalFilePath();
        if (real == home() || drives().contains(real) || under(real, binFiles())) return "That cannot be deleted.";
        if (standardFolder(real)) return "That folder stays.";
        QDir().mkpath(binFiles());
        QDir().mkpath(binInfo());
        const QString to = freeName(binFiles(), f.fileName());
        QFile info(binInfo() + "/" + QFileInfo(to).fileName() + ".trashinfo");
        if (!info.open(QIODevice::WriteOnly)) return "The bin is not working.";
        info.write("[Trash Info]\nPath=" + QUrl::toPercentEncoding(real, "/") + "\nDeletionDate=" + QDateTime::currentDateTime().toString("yyyy-MM-ddTHH:mm:ss").toUtf8() + "\n");
        info.close();
        run({"mv", "-n", "--", real, to});
        return {};
    }
    Q_INVOKABLE QString restore(const QString &path) {
        using namespace filebox;
        const QFileInfo f(path);
        if (!under(f.absoluteFilePath(), binFiles()) || f.absoluteFilePath() == binFiles()) return "That is not in the bin.";
        QFile info(binInfo() + "/" + f.fileName() + ".trashinfo");
        QString to;
        if (info.open(QIODevice::ReadOnly))
            for (const QByteArray &line : info.readAll().split('\n'))
                if (line.startsWith("Path=")) to = QString::fromUtf8(QByteArray::fromPercentEncoding(line.mid(5)));
        // where it came from, if that is still a place the child may write; otherwise Documents
        QString dir = QFileInfo(to).path();
        if (!to.startsWith('/') || !QDir().exists(dir) || !allowed(dir)) dir = home() + "/Documents";
        run({"mv", "-n", "--", path, freeName(dir, to.isEmpty() ? f.fileName() : QFileInfo(to).fileName())}, info.fileName());
        return {};
    }

signals:
    void changed();
    void failed(const QString &message);

private:
    void run(QStringList cmd, const QString &forget = QString()) {
        auto *p = new QProcess(this);
        const QString program = cmd.takeFirst();
        connect(p, &QProcess::finished, this, [this, p, forget](int code, QProcess::ExitStatus) {
            if (code != 0) emit failed("It could not be done. The drive may be full or read-only.");
            else if (!forget.isEmpty()) QFile::remove(forget);
            emit changed();
            p->deleteLater();
        });
        connect(p, &QProcess::errorOccurred, this, [this, p](QProcess::ProcessError e) {
            if (e == QProcess::FailedToStart) { emit failed("It could not be done on this computer."); p->deleteLater(); }
        });
        p->start(program, cmd);
    }
};
