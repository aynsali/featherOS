// The child's notes: plain text files in Documents/Notes, so they can be read anywhere. Colour and pin are
// kept beside them in .meta.json. A deleted note goes to the bin in Files, from where it can be restored.
#pragma once
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QUrl>
#include <algorithm>
#include <vector>

namespace notes {

struct Store {
    QString home;
    QString folder() const { return home + "/Documents/Notes"; }

    static QString cleaned(const QString &name) {
        QString n;
        for (QChar c : name)
            if (c.isLetterOrNumber() || c.isMark() || c == ' ' || c == '-' || c == '_') n += c;
        return n.trimmed().left(60).trimmed();
    }
    QString path(const QString &name) const { return folder() + "/" + name + ".txt"; }

    QJsonObject meta() const {
        QFile f(folder() + "/.meta.json");
        return f.open(QFile::ReadOnly) ? QJsonDocument::fromJson(f.read(1 << 20)).object() : QJsonObject();
    }
    void setMeta(const QJsonObject &m) const {
        QSaveFile f(folder() + "/.meta.json");
        if (f.open(QFile::WriteOnly)) { f.write(QJsonDocument(m).toJson(QJsonDocument::Compact)); f.commit(); }
    }

    // pinned first, then the last one changed
    QJsonArray list() const {
        const QJsonObject m = meta();
        struct Row { bool pinned; qint64 at; QJsonObject o; };
        std::vector<Row> rows;
        for (const QFileInfo &i : QDir(folder()).entryInfoList({"*.txt"}, QDir::Files | QDir::NoSymLinks)) {
            const QString name = i.completeBaseName();
            QFile f(i.filePath());
            const QString text = f.open(QFile::ReadOnly) ? QString::fromUtf8(f.read(6000)) : QString();
            const QJsonObject e = m[name].toObject();
            const qint64 at = i.lastModified().toSecsSinceEpoch();
            rows.push_back({e["pinned"].toBool(), at, {{"name", name}, {"text", text}, {"colour", e["colour"].toString()}, {"pinned", e["pinned"].toBool()}, {"at", at}}});
            if (rows.size() >= 500) break;
        }
        std::sort(rows.begin(), rows.end(), [](const Row &a, const Row &b) { return a.pinned != b.pinned ? a.pinned : a.at > b.at; });
        QJsonArray out;
        for (const Row &r : rows) out.append(r.o);
        return out;
    }
    // Writes a note and gives the name it has now; "" when it could not. old is what it was called before:
    // a new title renames the file, and never lands on top of another note.
    QString save(const QString &title, const QString &old, const QString &text, const QString &colour, bool pinned) const {
        QDir().mkpath(folder());
        const QString was = cleaned(old);
        QString name = cleaned(title);
        if (name.isEmpty()) name = cleaned(text.section('\n', 0, 0).remove("[ ] ").remove("[x] ").left(30));
        if (name.isEmpty()) name = "Note";
        if (name != was) {
            const QString base = name;
            for (int n = 2; QFile::exists(path(name)) && name != was; ++n) name = base + " " + QString::number(n);
        }
        QSaveFile f(path(name));
        if (!f.open(QFile::WriteOnly)) return {};
        f.write(text.left(100000).toUtf8());
        if (!f.commit()) return {};
        QJsonObject m = meta();
        if (!was.isEmpty() && was != name) { QFile::remove(path(was)); m.remove(was); }
        m[name] = QJsonObject{{"colour", colour.left(10)}, {"pinned", pinned}};
        setMeta(m);
        return name;
    }
    bool remove(const QString &title) const {
        const QString name = cleaned(title), trash = home + "/.local/share/Trash";
        if (name.isEmpty() || !QFile::exists(path(name))) return false;
        QDir().mkpath(trash + "/files");
        QDir().mkpath(trash + "/info");
        QString kept = name + ".txt";
        for (int n = 2; QFile::exists(trash + "/files/" + kept); ++n) kept = name + " " + QString::number(n) + ".txt";
        QFile info(trash + "/info/" + kept + ".trashinfo");
        if (!info.open(QFile::WriteOnly)) return false;
        info.write("[Trash Info]\nPath=" + QUrl::toPercentEncoding(path(name), "/") + "\nDeletionDate=" +
                   QDateTime::currentDateTime().toString("yyyy-MM-ddTHH:mm:ss").toUtf8() + "\n");
        info.close();
        if (!QDir().rename(path(name), trash + "/files/" + kept)) return false;
        QJsonObject m = meta();
        m.remove(name);
        setMeta(m);
        return true;
    }
};
}
