// Every emblem, icon, medal and wallpaper frame, drawn at the size it is shown.
#include "art.h"
#include "apps_art.hpp"
#include "packages.hpp"
#include "art_json.hpp"
#include "covers.hpp"
#include "line_icons.hpp"
#include "badge_art.hpp"
#include "profile_art.hpp"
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
    for (auto &p : scanPackages(appsRoot())) {   // a package brings its own mark
        if (QString::fromStdString(p.id) != id) continue;
        QSvgRenderer mark(QString::fromStdString(p.dir + "/icon.svg"));
        if (!mark.isValid()) break;
        QImage img = render("0 0 100 100", "<circle cx=\"50\" cy=\"50\" r=\"50\" fill=\"#ffffff\"/>", size, size);
        QPainter paint(&img);
        paint.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
        mark.render(&paint, QRectF(0, 0, size, size));
        return img;
    }
    return render("0 0 100 100", "<circle cx=\"50\" cy=\"50\" r=\"50\" fill=\"#ffffff\"/>" + appMark(id), size, size);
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
    QFont f("Roboto");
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

// Folder and file-type pictures for Files: our own drawings, on a 100-unit square.
static QImage fileIcon(const QString &kind, const QString &tint, int size) {
    if (kind == "folder") {
        const QColor c(tint.isEmpty() ? "#8ab4f8" : "#" + tint);
        return render("0 0 100 100", QString("<defs><linearGradient id=\"f\" x1=\"0\" y1=\"0\" x2=\"0\" y2=\"1\"><stop offset=\"0\" stop-color=\"%1\"/><stop offset=\"1\" stop-color=\"%2\"/></linearGradient></defs>"
            "<path d=\"M8 24a9 9 0 0 1 9-9h19c4 0 6 1 9 4l6 6h32a9 9 0 0 1 9 9v10H8Z\" fill=\"%3\"/><rect x=\"8\" y=\"32\" width=\"84\" height=\"53\" rx=\"11\" fill=\"url(#f)\"/>"
            "<path d=\"M14 39c2-3 5-4 9-4h54c4 0 7 1 9 4\" fill=\"none\" stroke=\"#ffffff\" stroke-opacity=\".35\" stroke-width=\"2.5\" stroke-linecap=\"round\"/>")
            .arg(c.lighter(108).name(), c.darker(122).name(), c.darker(150).name()), size, size);
    }
    static const QHash<QString, QPair<QString, QString>> looks = {
        {"image", {"#b06bf0", R"(<circle cx="40" cy="46" r="6" fill="#fff"/><path d="m27 74 16-19 11 12 7-7 13 14Z" fill="#fff"/>)"}},
        {"video", {"#ff8a3d", R"(<path d="M41 46v28l24-14Z" fill="#fff" stroke="#fff" stroke-width="4" stroke-linejoin="round"/>)"}},
        {"audio", {"#f0568c", R"(<path d="M43 72V46l22-5v26" fill="none" stroke="#fff" stroke-width="5" stroke-linejoin="round"/><circle cx="37" cy="72" r="7" fill="#fff"/><circle cx="59" cy="67" r="7" fill="#fff"/>)"}},
        {"pdf", {"#ea4f45", R"(<text x="50" y="68" font-family="Roboto" font-weight="bold" font-size="21" text-anchor="middle" fill="#fff">PDF</text>)"}},
        {"text", {"#4f8ef7", R"(<path d="M34 47h32M34 58h32M34 69h20" stroke="#fff" stroke-width="5.500" stroke-linecap="round"/>)"}},
        {"code", {"#6b5bd6", R"(<path d="m42 48-12 12 12 12M58 48l12 12-12 12" fill="none" stroke="#fff" stroke-width="5.500" stroke-linecap="round" stroke-linejoin="round"/>)"}},
        {"doc", {"#3a7ae0", R"(<text x="50" y="70" font-family="Roboto" font-weight="bold" font-size="30" text-anchor="middle" fill="#fff">W</text>)"}},
        {"sheet", {"#2f9e5b", R"(<path d="M32 46h36v30H32ZM32 56h36M32 66h36M46 46v30" fill="none" stroke="#fff" stroke-width="4" stroke-linejoin="round"/>)"}},
        {"slides", {"#eda52b", R"(<rect x="31" y="48" width="38" height="25" rx="4" fill="none" stroke="#fff" stroke-width="5"/>)"}},
        {"archive", {"#9b7a5a", R"(<path d="M50 30v8m0 8v8m0 8v4" stroke="#fff" stroke-width="7" stroke-dasharray="6 5"/><rect x="42" y="66" width="16" height="13" rx="4" fill="#fff"/>)"}},
        {"file", {"#8a90a2", R"(<circle cx="38" cy="62" r="4.500" fill="#fff"/><circle cx="50" cy="62" r="4.500" fill="#fff"/><circle cx="62" cy="62" r="4.500" fill="#fff"/>)"}}};
    const auto look = looks.value(kind, looks.value("file"));
    const QColor c(look.first);
    return render("0 0 100 100", QString("<defs><linearGradient id=\"p\" x1=\"0\" y1=\"0\" x2=\"0\" y2=\"1\"><stop offset=\"0\" stop-color=\"%1\"/><stop offset=\"1\" stop-color=\"%2\"/></linearGradient></defs>"
        "<path d=\"M18 17a9 9 0 0 1 9-9h33l22 22v53a9 9 0 0 1-9 9H27a9 9 0 0 1-9-9Z\" fill=\"url(#p)\"/><path d=\"M60 8v14a8 8 0 0 0 8 8h14Z\" fill=\"#fff\" fill-opacity=\".45\"/>")
        .arg(c.lighter(112).name(), c.darker(112).name()) + look.second, size, size);
}

// A cover for a curriculum or a unit: the drawing for its subject on a backdrop in the colour it is given, cut
// with rounded corners. "fade" melts the left side away, for a picture that runs to a card's edge.
static QImage cover(int hue, const QString &topic, const QString &kind, const QString &seed, int w, int h, int radius, bool fade) {
    quint32 n = 2166136261u;
    for (QChar ch : seed) n = (n ^ ch.unicode()) * 16777619u;
    const bool unit = seed != topic;
    const int shift = unit ? int(n % 5) * 14 - 28 : 0;
    const QColor top = QColor::fromHsl((hue + shift + 360) % 360, 150, 112), low = QColor::fromHsl((hue + shift + 390) % 360, 130, 70);
    // the drawing is 320 by 180; the backdrop grows to whatever shape the frame is
    double vw = 320, vh = 180;
    if (double(w) / h > vw / vh) vw = vh * w / h;
    else vh = vw * h / w;
    const double vx = fade ? 160 - vw * 0.58 : (320 - vw) / 2, vy = (180 - vh) / 2;
    QString body = QString("<defs><linearGradient id=\"c\" x1=\"0\" y1=\"0\" x2=\"1\" y2=\"1\"><stop offset=\"0\" stop-color=\"%1\"/><stop offset=\"1\" stop-color=\"%2\"/></linearGradient></defs>")
                       .arg(top.name(), low.name());
    body += covers::box(vx - 1, vy - 1, vw + 2, vh + 2, 0, "url(#c)");
    body += covers::dot(52 + int(n % 40), 4, 86, "#ffffff", .08) + covers::dot(286 - int(n % 50), 184, 108, "#000000", .12);
    body += covers::scene(topic, kind, unit ? n >> 3 : 0);
    const QImage flat = render(QString("%1 %2 %3 %4").arg(vx).arg(vy).arg(vw).arg(vh), body, w, h);

    QImage img(w, h, QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::transparent);
    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    p.setBrush(QBrush(flat));
    p.drawRoundedRect(QRectF(fade ? -radius : 0, 0, fade ? w + radius : w, h), radius, radius);
    if (fade) {
        QLinearGradient g(0, 0, w * 0.45, 0);
        g.setColorAt(0, QColor(0, 0, 0, 0));
        g.setColorAt(1, QColor(0, 0, 0, 255));
        p.setCompositionMode(QPainter::CompositionMode_DestinationIn);
        p.fillRect(QRectF(0, 0, std::ceil(w * 0.45), h), g);
    }
    return img;
}

// The same drawing as a round badge, with no rectangle anywhere: for a curriculum or a unit on its path.
static QImage badge(int hue, const QString &topic, const QString &kind, const QString &seed, int size) {
    quint32 n = 2166136261u;
    for (QChar ch : seed) n = (n ^ ch.unicode()) * 16777619u;
    const bool unit = seed != topic;
    const int shift = unit ? int(n % 5) * 14 - 28 : 0;
    const QColor top = QColor::fromHsl((hue + shift + 360) % 360, 160, 128), low = QColor::fromHsl((hue + shift + 390) % 360, 135, 68);
    QString body = QString("<defs><linearGradient id=\"b\" x1=\"0\" y1=\"0\" x2=\"1\" y2=\"1\"><stop offset=\"0\" stop-color=\"%1\"/><stop offset=\"1\" stop-color=\"%2\"/></linearGradient></defs>")
                       .arg(top.name(), low.name());
    body += covers::dot(120, 126, 112, low.darker(160).name(), .55) + "<circle cx=\"120\" cy=\"118\" r=\"112\" fill=\"url(#b)\"/>";
    body += "<circle cx=\"120\" cy=\"118\" r=\"103\" fill=\"none\" stroke=\"#ffffff\" stroke-opacity=\".22\" stroke-width=\"4\"/>";
    body += "<g transform=\"translate(120 120) scale(.8) translate(-160 -92)\">" + covers::scene(topic, kind, unit ? n >> 3 : 0) + "</g>";
    return render("0 0 240 240", body, size, size);
}

// A unit's own medal: a coloured disc with a pattern of its own; the screen writes the unit's number on it.
static QImage medal(int hue, int number, int size) {
    const int shade = (hue + number * 37) % 360;
    const QColor top = QColor::fromHsl(shade, 165, 138), low = QColor::fromHsl((shade + 30) % 360, 140, 72);
    QString body = QString("<defs><linearGradient id=\"m\" x1=\"0\" y1=\"0\" x2=\"1\" y2=\"1\"><stop offset=\"0\" stop-color=\"%1\"/><stop offset=\"1\" stop-color=\"%2\"/></linearGradient></defs>")
                       .arg(top.name(), low.name());
    body += covers::dot(120, 126, 112, low.darker(160).name(), .55) + "<circle cx=\"120\" cy=\"118\" r=\"112\" fill=\"url(#m)\"/>";
    if (number % 4 == 1)
        for (int r : {86, 60}) body += QString("<circle cx=\"120\" cy=\"118\" r=\"%1\" fill=\"none\" stroke=\"#ffffff\" stroke-opacity=\".22\" stroke-width=\"9\"/>").arg(r);
    else if (number % 4 == 2)
        for (int i = 0; i < 12; ++i) body += covers::at(120, 118, i * 30, covers::fill("M-9 -100H9L0 -72Z", "#ffffff", .3));
    else if (number % 4 == 3)
        body += covers::fill("M120 28L198 72V164L120 208 42 164V72Z", "#ffffff", .18);
    else
        for (int i = 0; i < 8; ++i) body += covers::at(120, 118, i * 45, covers::dot(0, -86, 13, "#ffffff", .3));
    return render("0 0 240 240", body, size, size);
}

// A step on a lesson path: each kind of step has its own shape, standing on a darker edge so it reads as a button.
// Polished gold, lit from the top left: the same on every wallpaper, and unlike the flat coin yellow or the orange streak.
static const char *const METAL = "<stop offset=\"0\" stop-color=\"#fff6c9\"/><stop offset=\".22\" stop-color=\"#e8bc45\"/><stop offset=\".42\" stop-color=\"#fbe9a0\"/>"
                                 "<stop offset=\".62\" stop-color=\"#c2911f\"/><stop offset=\".82\" stop-color=\"#eecb62\"/><stop offset=\"1\" stop-color=\"#9c7010\"/>";

// "gold" is -1 for a plain step, else the times a finished one was revised, 0 to 3.
static QImage stepShape(const QString &shape, const QColor &face, const QColor &edge, int gold, int w, int h) {
    QString d;
    if (shape == "video") d = "M30 10H70Q96 10 96 36V58Q96 84 70 84H30Q4 84 4 58V36Q4 10 30 10Z";                      // a screen
    else if (shape == "note") d = "M24 4H62L90 32V78Q90 92 76 92H24Q10 92 10 78V18Q10 4 24 4Z";                          // a page
    else if (shape == "check") d = "M36 10Q38 2 50 2T64 10H74Q90 10 90 26V76Q90 92 74 92H26Q10 92 10 76V26Q10 10 26 10Z"; // a clipboard
    else if (shape == "exam") d = "M50 3L90 16V48Q90 78 50 95Q10 78 10 48V16Z";                                           // a shield
    else if (shape == "audio") d = "M50 4C76 4 94 24 94 50S76 96 50 96 6 76 6 50 24 4 50 4Z";                             // a disc
    else if (shape == "trophy") d = "M50 2L62 11 77 8 83 22 96 30 91 45 97 60 84 69 80 84 65 83 50 94 35 83 20 84 16 69 3 60 9 45 4 30 17 22 23 8 38 11Z";
    else d = "M43 4Q50 0 57 4L87 21Q94 25 94 33V63Q94 71 87 75L57 92Q50 96 43 92L13 75Q6 71 6 63V33Q6 25 13 21Z";      // practice: a gem
    QString body = QString("<defs><linearGradient id=\"f\" x1=\"0\" y1=\"0\" x2=\"0\" y2=\"1\"><stop offset=\"0\" stop-color=\"%1\"/><stop offset=\"1\" stop-color=\"%2\"/></linearGradient></defs>")
                       .arg(face.lighter(112).name(), face.name());
    body += covers::dot(50, 101, 0, "#000000") + "<ellipse cx=\"50\" cy=\"102\" rx=\"40\" ry=\"6\" fill=\"#000000\" fill-opacity=\".22\"/>";
    body += "<g transform=\"translate(0 9)\">" + covers::fill(d, gold >= 0 ? QString("#80590a") : edge.name()) + "</g>";
    body += "<path d=\"" + d + "\" fill=\"url(#f)\"/>";
    if (gold >= 0) {
        body += QString("<defs><linearGradient id=\"m\" x1=\"0\" y1=\"0\" x2=\"1\" y2=\"1\">%1</linearGradient></defs>").arg(METAL);
        if (gold >= 3)
            body += "<path d=\"" + d + "\" fill=\"url(#m)\"/>";
        else if (gold > 0) {   // each revision pours in another third, from the bottom
            const double top = 1 - gold / 3.0;
            body += QString("<defs><linearGradient id=\"p\" x1=\"0\" y1=\"0\" x2=\"0\" y2=\"1\"><stop offset=\"%1\" stop-color=\"#f4d46a\" stop-opacity=\"0\"/>"
                            "<stop offset=\"%2\" stop-color=\"#f4d46a\"/><stop offset=\"1\" stop-color=\"#b98a17\"/></linearGradient></defs>")
                        .arg(top, 0, 'f', 3).arg(top + .004, 0, 'f', 3);
            body += "<path d=\"" + d + "\" fill=\"url(#p)\"/>";
        }
        // the gold rim every finished step wears
        body += "<g transform=\"translate(50 47) scale(.9) translate(-50 -47)\"><path d=\"" + d + "\" fill=\"none\" stroke=\"url(#m)\" stroke-width=\"9\" stroke-linejoin=\"round\"/></g>";
    }
    if (gold >= 3)   // a band of light across it
        body += "<path d=\"M22 46L48 17L60 17L27 55Z\" fill=\"#ffffff\" fill-opacity=\".34\"/><path d=\"M36 62L70 24L75 24L41 66Z\" fill=\"#ffffff\" fill-opacity=\".22\"/>";
    body += "<g transform=\"translate(50 47) scale(.78) translate(-50 -47)\"><path d=\"" + d + "\" fill=\"none\" stroke=\"#ffffff\" stroke-opacity=\".2\" stroke-width=\"5\" stroke-linejoin=\"round\"/></g>";
    return render("0 0 100 108", body, w, h);
}

// One bend of the winding road, from the middle of one step down to the next, "dx" to the side.
static QImage road(int dx, const QColor &face, const QColor &edge, bool walked, bool gold, int w, int h) {
    const int wide = std::abs(dx) + 40, from = dx > 0 ? 20 : 20 - dx, to = dx > 0 ? 20 + dx : 20;
    const QString d = QString("M%1 12C%1 %3 %2 %3 %2 %4").arg(from).arg(to).arg(h / 2).arg(h - 12);
    QString body = "<g transform=\"translate(0 5)\">" + covers::line(d, gold ? QString("#80590a") : edge.name(), 20) + "</g>" + covers::line(d, face.name(), 18);
    if (gold)   // a bright thread down the middle of a gold stretch
        body += "<path d=\"" + d + "\" fill=\"none\" stroke=\"#fff6c9\" stroke-width=\"6\" stroke-opacity=\".8\" stroke-linecap=\"round\"/>";
    if (walked)
        body += "<path d=\"" + d + "\" fill=\"none\" stroke=\"#ffffff\" stroke-opacity=\".55\" stroke-width=\"3\" stroke-linecap=\"round\" stroke-dasharray=\"1 4\"/>";
    return render(QString("0 0 %1 %2").arg(wide).arg(h), body, w, h);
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

// The wallpaper as seen through frosted glass: blurred once for each wallpaper, size and theme and kept, then
// each piece cuts out the part behind it.
static QImage frost(const QString &dir, const QString &name, int w, int h, const QStringList &at) {
    static QString made;
    static QImage soft;
    const int x = at.value(0).toInt(), y = at.value(1).toInt(), sw = at.value(2).toInt(), sh = at.value(3).toInt(), radius = at.value(4).toInt();
    const QString shade = at.value(5);
    const QString key = name + QString::number(sw) + "x" + QString::number(sh) + shade;
    if (key != made && sw > 0 && sh > 0) {
        const QImage full = wall(dir, name, sw, sh, 0, shade);
        QImage small = full.scaled(qMax(1, sw / 8), qMax(1, sh / 8), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        for (int pass = 0; pass < 2; ++pass)
            small = small.scaled(qMax(1, small.width() / 2), qMax(1, small.height() / 2), Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                        .scaled(small.size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        soft = small.scaled(sw, sh, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        made = key;
    }
    QImage out(w, h, QImage::Format_ARGB32_Premultiplied);
    out.fill(Qt::transparent);
    if (soft.isNull()) return out;
    QPainter p(&out);
    p.setRenderHint(QPainter::Antialiasing);
    QPainterPath frame;
    frame.addRoundedRect(QRectF(0, 0, w, h), radius, radius);
    p.setClipPath(frame);
    p.drawImage(QPoint(0, 0), soft, QRect(x, y, w, h));
    return out;
}

// A wrapped present and a lightning bolt, drawn as objects.
static QString giftArt() {
    return "<ellipse cx=\"50\" cy=\"91\" rx=\"34\" ry=\"5\" fill=\"#000000\" fill-opacity=\".22\"/>"
           "<rect x=\"20\" y=\"46\" width=\"60\" height=\"44\" rx=\"8\" fill=\"#e5484d\"/>"
           "<rect x=\"20\" y=\"46\" width=\"60\" height=\"10\" fill=\"#b92f3b\"/>"
           "<rect x=\"43\" y=\"46\" width=\"14\" height=\"44\" fill=\"#ffd166\"/>"
           "<rect x=\"13\" y=\"32\" width=\"74\" height=\"18\" rx=\"7\" fill=\"#ff6b70\"/>"
           "<rect x=\"18\" y=\"35\" width=\"24\" height=\"4\" rx=\"2\" fill=\"#ffffff\" fill-opacity=\".4\"/>"
           "<rect x=\"43\" y=\"32\" width=\"14\" height=\"18\" fill=\"#ffe08a\"/>"
           "<path d=\"M49 32 C40 30 24 28 25 18 C27 8 43 12 49 32 Z\" fill=\"#ffd166\"/>"
           "<path d=\"M51 32 C60 30 76 28 75 18 C73 8 57 12 51 32 Z\" fill=\"#ffc23d\"/>"
           "<path d=\"M44 27 C38 25 31 23 32 19 C34 15 41 19 44 27 Z\" fill=\"#c98f12\"/>"
           "<path d=\"M56 27 C62 25 69 23 68 19 C66 15 59 19 56 27 Z\" fill=\"#c98f12\"/>"
           "<circle cx=\"50\" cy=\"31\" r=\"7\" fill=\"#ffd166\"/>";
}
static QString boltArt() {
    return "<ellipse cx=\"48\" cy=\"92\" rx=\"24\" ry=\"5\" fill=\"#000000\" fill-opacity=\".22\"/>"
           "<path d=\"M57 9 L22 56 Q19 61 25 61 L44 61 L35 87 Q33 94 39 89 L79 40 Q82 35 76 35 L56 35 L66 12 Q68 5 57 9 Z\" fill=\"#0e9db0\" transform=\"translate(3 3)\"/>"
           "<path d=\"M57 9 L22 56 Q19 61 25 61 L44 61 L35 87 Q33 94 39 89 L79 40 Q82 35 76 35 L56 35 L66 12 Q68 5 57 9 Z\" fill=\"#45e0f2\"/>"
           "<path d=\"M56 14 L29 53 L44 53 Z\" fill=\"#ffffff\" fill-opacity=\".55\"/>";
}

// image://art/<kind>/<name>[/<extra>]
QImage Art::requestImage(const QString &id, QSize *size, const QSize &requested) {
    QStringList p = QUrl::fromPercentEncoding(id.toUtf8()).split('/');
    const QString kind = p.value(0), name = p.value(1);
    int w = requested.width() > 0 ? requested.width() : 64, h = requested.height() > 0 ? requested.height() : w;
    QImage img;
    if (kind == "gl" && name.endsWith("-fill") && lineIcons().contains(name.chopped(5))) {   // the same shape, solid
        const QString colour = "#" + p.value(2, "ffffff");
        QString shape = QString::fromUtf8(lineIcons().value(name.chopped(5)));
        shape.replace("currentColor", colour);
        img = render("0 0 24 24", "<g fill=\"" + colour + "\" stroke=\"" + colour + "\" stroke-width=\"1.9\" stroke-linecap=\"round\" stroke-linejoin=\"round\">" + shape + "</g>", w, w);
    } else if (kind == "gl" && lineIcons().contains(name)) {   // the rounded line set
        const QString colour = "#" + p.value(2, "ffffff");
        QString shape = QString::fromUtf8(lineIcons().value(name));
        shape.replace("currentColor", colour);
        img = render("0 0 24 24", "<g fill=\"none\" stroke=\"" + colour + "\" stroke-width=\"1.9\" stroke-linecap=\"round\" stroke-linejoin=\"round\">" + shape + "</g>", w, w);
    } else if (kind == "gl") {
        QString shape = data()["G"].toObject()[name].toString(data()["G"].toObject()["spark"].toString()), colour = "#" + p.value(2, "ffffff");
        shape.replace("currentColor", colour).replace("\"#fff\"", "\"#ffffff\"");
        img = render("0 0 24 24", "<g fill=\"" + colour + "\">" + shape + "</g>", w, w);
    } else if (kind == "sky") {   // the picture of one prayer's time of day; the dashboard shows the same files
        img = QImage(w, w, QImage::Format_ARGB32_Premultiplied);
        img.fill(Qt::transparent);
        QSvgRenderer picture(dir + "/../web/sky-" + QString(name).remove('.') + ".svg");
        QPainter painter(&img);
        painter.setRenderHint(QPainter::Antialiasing);
        picture.render(&painter, QRectF(0, 0, w, w));
    } else if (kind == "pic") {   // a drawing kept in web/, which the dashboard shows too: habits and empty places;
        // pic/<folder>/<name> is one from ui/pics. Drawn here, because Qt's picture plugin for SVG is a package of its own
        // that the installer doesn't ask for
        const auto safe = [](QString part) { return part.remove('.').remove('/'); };
        const QString file = safe(p.value(2));
        QSvgRenderer picture(file.isEmpty() ? dir + "/../web/" + safe(name) + ".svg" : dir + "/pics/" + safe(name) + "/" + file + ".svg");
        picture.setAspectRatioMode(Qt::KeepAspectRatio);
        img = QImage(w, h, QImage::Format_ARGB32_Premultiplied);
        img.fill(Qt::transparent);
        QPainter painter(&img);
        painter.setRenderHint(QPainter::Antialiasing);
        picture.render(&painter, QRectF(0, 0, w, h));
    } else if (kind == "ftype")
        img = fileIcon(name, p.value(2), w);
    else if (kind == "app")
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
    else if (kind == "cover") {
        const QStringList who = p.value(2).split('|');   // subject, app, this unit's own name
        img = cover(name.toInt(), who.value(0), who.value(1), who.value(2, who.value(0)), w, h, p.value(3, "0").toInt(), p.value(4) == "fade");
    }
    else if (kind == "badge") {
        const QStringList who = p.value(2).split('|');
        img = badge(name.toInt(), who.value(0), who.value(1), who.value(2, who.value(0)), w);
    } else if (kind == "unit")
        img = medal(name.toInt(), p.value(2).toInt(), w);
    else if (kind == "step")
        img = stepShape(name, QColor("#" + p.value(2)), QColor("#" + p.value(3)), p.value(4).startsWith("gold") ? p.value(4).mid(4).toInt() : -1, w, h);
    else if (kind == "card") {   // drawn wide, then cut to the frame asked for, corners rounded
        const QStringList &extra = p;
        const QImage wide = render("0 0 320 140", profileart::card(name), std::max(w, h * 320 / 140), std::max(h, w * 140 / 320));
        img = QImage(w, h, QImage::Format_ARGB32_Premultiplied);
        img.fill(Qt::transparent);
        QPainter p(&img);
        p.setRenderHint(QPainter::Antialiasing);
        QPainterPath round;
        const int corner = extra.value(2, "24").toInt();
        round.addRoundedRect(QRectF(0, 0, w, h), corner, corner);
        p.fillPath(round, QBrush(wide.copy((wide.width() - w) / 2, (wide.height() - h) / 2, w, h)));
    } else if (kind == "avatar") {   // avatar/<bird>/<frame>: the portrait with its frame round it
        const QString frame = p.value(2, "plain");
        img = render("0 0 100 100", "<g transform=\"translate(10 10) scale(.8)\">" + profileart::avatar(name) + "</g>" + profileart::frame(frame), w, w);
    } else if (kind == "tier") {   // tier/<material>/<small|full|locked|locked-small>/<steps>
        const QString how = p.value(2, "full");
        img = render("-6 -8 112 112", badgeart::badge(badgeart::tierOf(name), how.endsWith("small"), how.startsWith("locked"), p.value(3, "0").toInt()), w, w);
    } else if (kind == "gchest") {   // gchest/<wood|silver|gold|gem>/<closed|open|back|hoard|base|lid>
        img = render("0 0 200 200", badgeart::gameChest(badgeart::chestTier(name), p.value(2)), w, w);
    } else if (kind == "prize") {   // prize/<cup|book|gift>/<league>
        img = render("0 0 100 100", name == "book" ? badgeart::book() : name == "gift" ? badgeart::giftBox() : badgeart::cup(p.value(2).toInt()), w, w);
    } else if (kind == "rays") {
        img = render("0 0 200 200", badgeart::rays("#" + name), w, w);
    } else if (kind == "flame") {    // flame/<step>/<all|outer|inner>
        const QString part = p.value(2);
        const int step = name.toInt();
        img = render("-8 -6 116 126", step <= 0 ? badgeart::flame(0, "") : part == "inner" ? badgeart::flame(step, "inner") : part == "outer" ? badgeart::flame(step, "outer")
                     : badgeart::flame(step, "outer") + badgeart::flame(step, "inner"), w, h);
    } else if (kind == "chest")
        img = render("0 0 48 48", badgeart::chest(name), w, w);
    else if (kind == "rankmedal")
        img = render("0 0 100 100", profileart::medal(name.toInt()), w, w);
    else if (kind == "road")
        img = road(name.toInt(), QColor("#" + p.value(2)), QColor("#" + p.value(3)), p.value(4) == "walked", p.value(4) == "gold", w, h);
    else if (kind == "wall")
        img = wall(dir, name, w, h, p.value(2).toInt(), p.value(3));
    else if (kind == "frost")
        img = frost(dir, name, w, h, p.value(2).split(','));
    else if (kind == "thing")
        img = render("0 0 100 100", name == "bolt" ? boltArt() : giftArt(), w, w);
    if (size) *size = img.size();
    return img;
}
