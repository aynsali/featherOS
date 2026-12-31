// Every emblem, icon, medal and wallpaper frame, drawn at the size it is shown.
#include "art.h"
#include "apps_art.hpp"
#include "art_json.hpp"
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QSvgRenderer>
#include <QUrl>
#include <cmath>

static const QJsonObject &data() {
    static const QJsonObject d = QJsonDocument::fromJson(ART_JSON).object();
    return d;
}
static QString n1(double v) { return QString::number(v, 'f', 1); }

// The hoopoe emblem. With `flat` set it is a single colour (used on medals).
static QString emblem(const QString &skin, const QString &flat = {}) {
    QJsonArray c = data()["SKINS"].toObject()[skin].toArray();
    if (c.isEmpty()) c = data()["SKINS"].toObject()["gold"].toArray();
    const QString c0 = c[0].toString(), c1 = c[1].toString(), c2 = c[2].toString(), c3 = c[3].toString();
    QString s;
    if (flat.isEmpty())
        s += QString("<defs><linearGradient id=\"ea\" x1=\"1\" y1=\"0\" x2=\"0\" y2=\"1\"><stop offset=\"0\" stop-color=\"%1\"/><stop offset=\".55\" stop-color=\"%2\"/>"
                     "<stop offset=\"1\" stop-color=\"%3\"/></linearGradient><linearGradient id=\"eb\" x1=\"1\" y1=\"0\" x2=\"0\" y2=\"1\"><stop offset=\"0\" stop-color=\"%2\"/>"
                     "<stop offset=\"1\" stop-color=\"%3\"/></linearGradient></defs>").arg(c0, c1, c2);
    const QString a = flat.isEmpty() ? "url(#ea)" : flat, b = flat.isEmpty() ? "url(#eb)" : flat;
    s += "<path fill=\"" + a + "\" d=\"M92 4C73 5 56 14 45 26C37 35 33 43 33 52L41 48C33 56 29 63 28 71L34 67C29 70 26 74 24 78C37 57 60 32 92 4Z\"/>";
    s += "<path fill=\"" + b + "\" d=\"M92 4C94 20 87 36 77 48L67 47L72 54C64 63 55 69 47 71L44 63L42 72C35 75 29 77 24 78C37 57 60 32 92 4Z\"/>";
    if (flat.isEmpty()) {
        QString barbs;
        for (double t = .3; t < .86; t += .07) {
            double u = 1 - t, x = u * u * u * 11 + 3 * u * u * t * 24 + 3 * u * t * t * 46 + t * t * t * 91,
                   y = u * u * u * 95 + 3 * u * u * t * 73 + 3 * u * t * t * 45 + t * t * t * 5, k = 1 - std::abs(t - .55) * 1.4;
            barbs += "M" + n1(x) + " " + n1(y) + "q" + n1(-3 * k) + " " + n1(-8 * k) + " " + n1(-k) + " " + n1(-15 * k) + "M" + n1(x) + " " + n1(y) +
                     "q" + n1(8 * k) + " " + n1(3 * k) + " " + n1(15 * k) + " " + n1(k);
        }
        s += "<path fill=\"none\" stroke=\"" + c3 + "\" stroke-width=\"1\" stroke-linecap=\"round\" stroke-opacity=\".5\" d=\"" + barbs + "\"/>";
    }
    s += "<path fill=\"none\" stroke=\"" + (flat.isEmpty() ? c1 : flat) + "\" stroke-width=\"1.8\" stroke-linecap=\"round\" d=\"M27 76C19 76 15 72 14 65M29 77C30 84 27 89 21 90M25 75C21 70 21 66 22 62\"/>";
    s += QString("<path fill=\"none\" ") + (flat.isEmpty() ? "stroke=\"" + c3 + "\"" : QString("stroke=\"#060c14\" stroke-opacity=\".55\"")) +
         " stroke-width=\"2.4\" stroke-linecap=\"round\" d=\"M11 95C24 73 46 45 91 5\"/>";
    return s;
}

static QImage render(const QString &viewBox, const QString &body, int w, int h) {
    QImage img(w, h, QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::transparent);
    QSvgRenderer r(QString("<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"%1\">%2</svg>").arg(viewBox, body).toUtf8());
    QPainter p(&img);
    p.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    r.render(&p, QRectF(0, 0, w, h));
    return img;
}

static QImage appIcon(const QString &id, int size) {
    QJsonObject art = data()["ART"].toObject();
    QJsonArray a = art.contains(id) ? art[id].toArray() : studyArt(id);
    if (a.isEmpty()) a = art["files"].toArray();
    QString body = QString("<defs><linearGradient id=\"g\" x1=\"0\" y1=\"0\" x2=\".35\" y2=\"1\"><stop offset=\"0\" stop-color=\"%1\"/><stop offset=\"1\" stop-color=\"%2\"/>"
                           "</linearGradient></defs><rect width=\"100\" height=\"100\" fill=\"url(#g)\"/>"
                           "<ellipse cx=\"50\" cy=\"-12\" rx=\"74\" ry=\"48\" fill=\"#ffffff\" fill-opacity=\".14\"/>%3")
                       .arg(a[0].toString(), a[1].toString(), a[2].toString());
    QImage flat = render("0 0 100 100", body, size, size), out(size, size, QImage::Format_ARGB32_Premultiplied);
    out.fill(Qt::transparent);
    // continuous-corner tile (superellipse)
    QPainterPath tile;
    for (int i = 0; i < 96; ++i) {
        double t = i / 96.0 * 2 * M_PI, c = std::cos(t), s = std::sin(t);
        QPointF at((.5 + .5 * std::copysign(std::pow(std::abs(c), .4), c)) * size, (.5 + .5 * std::copysign(std::pow(std::abs(s), .4), s)) * size);
        i ? tile.lineTo(at) : tile.moveTo(at);
    }
    tile.closeSubpath();
    QPainter p(&out);
    p.setRenderHint(QPainter::Antialiasing);
    p.fillPath(tile, QBrush(flat));
    return out;
}

static QImage coin(const QString &k, int size) {
    const char *c1 = k == "g" ? "#fff4c2" : k == "s" ? "#ffffff" : "#ffdcc0";
    const char *c2 = k == "g" ? "#f5bd2f" : k == "s" ? "#c3ccd8" : "#d98a52";
    const char *c3 = k == "g" ? "#9c6506" : k == "s" ? "#66707f" : "#7c4019";
    return render("0 0 40 40", QString("<defs><linearGradient id=\"c\" x1=\"0\" y1=\"0\" x2=\"1\" y2=\"1\"><stop offset=\"0\" stop-color=\"%1\"/><stop offset=\".5\" stop-color=\"%2\"/>"
                                       "<stop offset=\"1\" stop-color=\"%3\"/></linearGradient></defs><circle cx=\"20\" cy=\"20\" r=\"19\" fill=\"url(#c)\"/>"
                                       "<circle cx=\"20\" cy=\"20\" r=\"14\" fill=\"%2\" stroke=\"%1\"/>"
                                       "<path d=\"M28 11c-9 .5-15 6-15.5 14l3-1.5-3.5 6 1.5 1 3.5-5.5c8 .5 12-5 11-14Z\" fill=\"%1\"/>").arg(c1, c2, c3), size, size);
}

static QImage medal(const QString &metal, const QString &label, int size) {
    QJsonObject all = data()["METALS"].toObject();
    QJsonArray m = all.contains(metal) ? all[metal].toArray() : all["gold"].toArray();
    const QString m0 = m[0].toString(), m1 = m[1].toString(), m2 = m[2].toString();
    QString ticks;
    for (int i = 0; i < 72; ++i) ticks += QString("<path d=\"M100 13v6\" transform=\"rotate(%1 100 100)\"/>").arg(i * 5);
    QString body = QString("<defs><linearGradient id=\"ma\" x1=\"0\" y1=\"0\" x2=\"1\" y2=\"1\"><stop offset=\"0\" stop-color=\"%1\"/><stop offset=\".45\" stop-color=\"%2\"/>"
                           "<stop offset=\".62\" stop-color=\"%1\"/><stop offset=\"1\" stop-color=\"%3\"/></linearGradient><linearGradient id=\"mb\" x1=\"1\" y1=\"1\" x2=\"0\" y2=\"0\">"
                           "<stop offset=\"0\" stop-color=\"%2\"/><stop offset=\"1\" stop-color=\"%3\"/></linearGradient></defs>"
                           "<circle cx=\"100\" cy=\"100\" r=\"96\" fill=\"url(#ma)\"/><g stroke=\"%3\" stroke-width=\"1.4\" stroke-opacity=\".55\">").arg(m0, m1, m2) +
                   ticks + "</g><circle cx=\"100\" cy=\"100\" r=\"78\" fill=\"url(#mb)\"/><circle cx=\"100\" cy=\"100\" r=\"54\" fill=\"url(#ma)\" fill-opacity=\".96\"/>"
                   "<g transform=\"translate(58 56) scale(.84)\">" + emblem("gold", m2) + "</g>";
    QImage img = render("0 0 200 200", body, size, size);
    // the name runs along the upper curve
    QPainter p(&img);
    p.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
    p.scale(size / 200.0, size / 200.0);
    QFont f("Geist");
    f.setPixelSize(14);
    f.setWeight(QFont::Bold);
    p.setFont(f);
    p.setPen(QColor(m0));
    QFontMetricsF fm(f);
    double total = 0;
    for (QChar ch : label) total += fm.horizontalAdvance(ch) + .8;
    double angle = -M_PI / 2 - total / 2 / 66;
    for (QChar ch : label) {
        double w = fm.horizontalAdvance(ch) + .8;
        angle += w / 2 / 66;
        p.save();
        p.translate(100 + 66 * std::cos(angle), 100 + 66 * std::sin(angle));
        p.rotate(angle * 180 / M_PI + 90);
        p.drawText(QPointF(-fm.horizontalAdvance(ch) / 2, 0), ch);
        p.restore();
        angle += w / 2 / 66;
    }
    return img;
}

// A wallpaper cropped to cover the frame, with its shade and rounded corners baked in.
static QImage wall(const QString &dir, const QString &name, int w, int h, int radius, const QString &shade) {
    QImage src(dir + "/walls/" + name + ".jpg"), out(w, h, QImage::Format_ARGB32_Premultiplied);
    out.fill(Qt::transparent);
    if (src.isNull()) return out;
    QImage big = src.scaled(w, h, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
    big = big.copy((big.width() - w) / 2, (big.height() - h) / 2, w, h);
    if (!shade.isEmpty()) {
        QPainter p(&big);
        QLinearGradient g(0, 0, 0, h);
        const bool day = shade == "daylight";   // the white theme: dark only behind the greeting, lifted below
        g.setColorAt(0, day ? QColor(0, 0, 0, 87) : QColor(3, 8, 6, 140));
        g.setColorAt(day ? .3 : .36, day ? QColor(255, 255, 255, 10) : QColor(3, 8, 6, 38));
        g.setColorAt(1, day ? QColor(255, 255, 255, 31) : QColor(3, 8, 6, 102));
        p.fillRect(big.rect(), g);
    }
    QPainter p(&out);
    p.setRenderHint(QPainter::Antialiasing);
    QPainterPath frame;
    frame.addRoundedRect(QRectF(0, 0, w, h), radius, radius);
    p.fillPath(frame, QBrush(big));
    return out;
}

// image://art/<kind>/<name>[/<extra>]
QImage Art::requestImage(const QString &id, QSize *size, const QSize &requested) {
    QStringList p = QUrl::fromPercentEncoding(id.toUtf8()).split('/');
    const QString kind = p.value(0), name = p.value(1);
    int w = requested.width() > 0 ? requested.width() : 64, h = requested.height() > 0 ? requested.height() : w;
    QImage img;
    if (kind == "gl") {
        QString shape = data()["G"].toObject()[name].toString(data()["G"].toObject()["spark"].toString()), colour = "#" + p.value(2, "ffffff");
        shape.replace("currentColor", colour).replace("\"#fff\"", "\"#ffffff\"");
        img = render("0 0 24 24", "<g fill=\"" + colour + "\">" + shape + "</g>", w, w);
    } else if (kind == "app")
        img = appIcon(name, w);
    else if (kind == "emblem")
        img = render("0 0 100 100", emblem(name), w, w);
    else if (kind == "coin")
        img = coin(name, w);
    else if (kind == "medal") {
        img = medal(name, p.value(2), w);
        if (p.value(3) == "grey")  // not earned yet
            for (int y = 0; y < img.height(); ++y) {
                QRgb *line = reinterpret_cast<QRgb *>(img.scanLine(y));
                for (int x = 0; x < img.width(); ++x) { int g = qGray(line[x]); line[x] = qRgba(g, g, g, qAlpha(line[x])); }
            }
    }
    else if (kind == "wall")
        img = wall(dir, name, w, h, p.value(2).toInt(), p.value(3));
    if (size) *size = img.size();
    return img;
}
