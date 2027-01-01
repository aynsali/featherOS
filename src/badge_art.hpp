// The reward badges and the chest: Feather's own drawings in layered metal and enamel.
// Each material has its own silhouette and gains ornament as it rises, so a higher one is never the same
// badge in another colour. Drawn once into an image and cached, so it costs nothing while it is shown.
#pragma once
#include <QString>
#include <cmath>

namespace badgeart {

struct Metal { const char *hi, *base, *shade, *enamel, *rim; };
// the same values as "materials" in design/tokens.json
inline const Metal &metal(int tier) {
    static const Metal M[] = {{"#f6c99b", "#c07a43", "#6e3f1f", "#4a2413", "#f0b887"}, {"#ffffff", "#b9c4d2", "#5d6a7d", "#22304a", "#eef3fa"},
                              {"#fff3b8", "#e8b12f", "#8a5a06", "#5a1d3a", "#ffe58a"}, {"#bfe4ff", "#2f7fe0", "#0c2f74", "#071a45", "#f2cf6a"},
                              {"#d9ffe8", "#22b573", "#0a5a38", "#04301d", "#f7d978"}, {"#ffffff", "#9fe6f5", "#2b7fa6", "#0b3550", "#eafcff"},
                              {"#fff6c9", "#e0343f", "#5a0a18", "#0c1230", "#ffd24d"}};
    return M[std::max(0, std::min(6, tier))];
}
inline int tierOf(const QString &name) {
    static const char *names[] = {"bronze", "silver", "gold", "sapphire", "emerald", "diamond", "ultimate"};
    for (int i = 0; i < 7; ++i)
        if (name == names[i]) return i;
    return 0;
}

inline QString n(double v) { return QString::number(v, 'f', 2); }
inline QString path(const QString &d, const QString &fill, double opacity = 1) {
    return "<path d=\"" + d + "\" fill=\"" + fill + "\" fill-opacity=\"" + n(opacity) + "\"/>";
}
inline QString stroke(const QString &d, const QString &colour, double width, double opacity = 1) {
    return "<path d=\"" + d + "\" fill=\"none\" stroke=\"" + colour + "\" stroke-width=\"" + n(width) + "\" stroke-opacity=\"" + n(opacity) +
           "\" stroke-linejoin=\"round\" stroke-linecap=\"round\"/>";
}
inline QString scaled(const QString &body, double s, double cy = 52) {
    return "<g transform=\"translate(50 " + n(cy) + ") scale(" + n(s) + ") translate(-50 " + n(-cy) + ")\">" + body + "</g>";
}
inline QString stops(const QString &id, const char *a, const char *b, const char *c, const char *d, const char *e, double x2 = 1) {
    return "<linearGradient id=\"" + id + "\" x1=\"0\" y1=\"0\" x2=\"" + n(x2) + "\" y2=\"1\"><stop offset=\"0\" stop-color=\"" + a +
           "\"/><stop offset=\"0.3\" stop-color=\"" + b + "\"/><stop offset=\"0.5\" stop-color=\"" + c + "\"/><stop offset=\"0.72\" stop-color=\"" + d +
           "\"/><stop offset=\"1\" stop-color=\"" + e + "\"/></linearGradient>";
}
inline QString star4(double x, double y, double r, const QString &colour) {
    return path(QString("M%1 %2Q%3 %4 %5 %4Q%3 %4 %3 %6Q%3 %4 %7 %4Q%3 %4 %3 %2Z")
                    .arg(n(x), n(y - r), n(x), n(y), n(x + r), n(y + r), n(x - r)), colour);
}

// the silhouette of each material, in a 100 by 100 box
inline QString outline(int tier) {
    switch (tier) {
    case 0: {   // bronze: a struck medallion with a milled edge
        QString d;
        for (int i = 0; i < 48; ++i) {
            const double a = i * M_PI / 24, r = i % 2 ? 40.5 : 43;
            d += (i ? "L" : "M") + n(50 + r * std::sin(a)) + " " + n(52 - r * std::cos(a));
        }
        return d + "Z";
    }
    case 1: return "M50 8L84 18Q88 19 88 24V48C88 72 72 86 50 96C28 86 12 72 12 48V24Q12 19 16 18Z";   // silver: a heater shield
    case 2: return "M50 7L87 28Q89 29 89 32V70Q89 73 87 74L50 95L13 74Q11 73 11 70V32Q11 29 13 28Z";   // gold: a hexagon
    case 3: return "M50 4L72 13L91 33L85 66L50 98L15 66L9 33L28 13Z";                                 // sapphire: a cut point
    case 4: return "M50 3L63 17L83 16L84 36L97 52L84 68L83 87L63 86L50 99L37 86L17 87L16 68L3 52L16 36L17 16L37 17Z";   // emerald
    case 5: return "M27 10H73L97 37L53 96Q50 99 47 96L3 37Z";                                         // diamond: a brilliant
    default: return "M50 10L66 20L86 18L84 40L94 54L80 66L76 86L58 84L50 97L42 84L24 86L20 66L6 54L16 40L14 18L34 20Z";   // ultimate
    }
}

// what is set round the badge: nothing at first, then studs, laurel, wings, rays and a crown
inline QString setting(int tier, bool locked) {
    const Metal &m = metal(tier);
    const QString ink = locked ? "#8d89a6" : "url(#m)";
    const double op = locked ? .35 : 1;
    QString b;
    if (tier == 2)   // laurel
        for (int side : {-1, 1})
            for (int i = 0; i < 5; ++i) {
                const double a = (38 + i * 24) * M_PI / 180, x = 50 + side * 44 * std::sin(a), y = 52 + 44 * std::cos(a);
                b += "<g transform=\"translate(" + n(x) + " " + n(y) + ") rotate(" + n(side * (-(38 + i * 24) + 62)) + ")\">" +
                     path("M0 -9C6 -5 6 5 0 9C-6 5 -6 -5 0 -9Z", ink, op) + "</g>";
            }
    if (tier == 3)   // two set stones at the shoulders
        for (int side : {-1, 1})
            b += path(QString("M%1 14l6 7l-6 7l-6 -7Z").arg(50 + side * 42), ink, op);
    if (tier == 4 || tier == 6)   // wings
        for (int side : {-1, 1}) {
            QString w = "M74 40C86 30 96 26 100 14C101 30 96 36 90 40C96 40 99 37 100 33C100 46 93 52 85 53C90 55 94 54 97 51C95 62 86 68 74 66Z";
            b += side > 0 ? path(w, ink, op) : "<g transform=\"translate(100 0) scale(-1 1)\">" + path(w, ink, op) + "</g>";
        }
    if (tier >= 5 && !locked)   // rays
        for (int i = 0; i < 12; ++i)
            b += "<g transform=\"rotate(" + n(i * 30 + 15) + " 50 52)\">" + path("M48.6 3L50 -3L51.4 3Z", m.rim, .9) + "</g>";
    if (tier == 6)   // crown
        b += path("M31 16L28 0L40 8L50 -5L60 8L72 0L69 16Z", ink, op) + (locked ? QString() : path("M50 3l3 4l-3 4l-3 -4Z", "#ff5a9c"));
    return b;
}

inline QString feather(const QString &colour, const QString &quill, double opacity = 1) {
    return "<g transform=\"translate(50 51)\">" + path("M0 22C-13 7 -12 -13 4 -27C15 -14 15 8 0 22Z", colour, opacity) +
           stroke("M-1 29L2 -19", quill, 2.4, opacity) + stroke("M1 -4L-7 -12M0 7L-8 0M1 -4L8 -11M0 7L8 1", quill, 1.6, opacity * .8) + "</g>";
}

// one badge. small: the simple form for 20 to 32 pixels. steps: gems under the feather, 0 to 6
inline QString badge(int tier, bool small, bool locked, int steps = 0) {
    const Metal &m = metal(tier);
    const QString d = outline(tier);
    if (locked) {
        QString b = setting(tier, true) + path(d, "#8d89a6", .22) + stroke(d, "#8d89a6", small ? 5 : 2.4, .85);
        if (!small) b += scaled(stroke(d, "#8d89a6", 1.4, .5), .8);
        return b + feather("#8d89a6", "#8d89a6", .55);
    }
    QString defs = "<defs>" + stops("m", m.hi, m.base, m.hi, m.base, m.shade) + stops("r", m.shade, m.base, m.shade, m.base, m.hi) +
                   "<radialGradient id=\"e\" cx=\"0.42\" cy=\"0.3\" r=\"0.85\"><stop offset=\"0\" stop-color=\"" + m.base + "\"/><stop offset=\"0.55\" stop-color=\"" +
                   m.enamel + "\"/><stop offset=\"1\" stop-color=\"" + m.enamel + "\"/></radialGradient>";
    if (tier == 6)
        defs += "<linearGradient id=\"u\" x1=\"0\" y1=\"0\" x2=\"1\" y2=\"1\"><stop offset=\"0\" stop-color=\"#ffd24d\"/><stop offset=\"0.35\" stop-color=\"#ff6a4d\"/>"
                "<stop offset=\"0.65\" stop-color=\"#22b573\"/><stop offset=\"1\" stop-color=\"#22c8e8\"/></linearGradient>";
    defs += "</defs>";
    if (small) {   // rim, field and feather only, all heavy enough to read
        return defs + path(d, "url(#m)") + scaled(path(d, tier == 6 ? "url(#u)" : m.enamel), .72) + scaled(feather("url(#m)", m.enamel), 1.12, 51);
    }
    QString b = defs + setting(tier, false);
    b += "<g transform=\"translate(0 3)\">" + path(d, "#000000", .35) + "</g>";            // it stands off the page
    b += path(d, "url(#m)") + stroke(d, m.shade, 1.2);                                     // the outer metal
    b += scaled(path(d, "url(#r)"), .89) + scaled(path(d, "url(#m)"), .83);                // a ridge cut into it
    b += scaled(path(d, tier == 6 ? "url(#u)" : "url(#e)"), .76) + scaled(stroke(d, m.shade, 2), .76);   // the enamel
    b += scaled(stroke(d, m.rim, 1, .9), .69);                                             // a fine inner line
    if (tier == 3 || tier == 4 || tier == 5) {   // facets
        const QString f = tier == 5 ? "M20 37H80M35 22L27 37L50 82M65 22L73 37L50 82M27 37L43 22H57L73 37"
                                    : "M50 16L50 30M22 34L34 42M78 34L66 42M50 88L50 76M24 66L36 60M76 66L64 60";
        b += stroke(f, "#ffffff", tier == 5 ? 1.2 : 1, tier == 5 ? .55 : .3);
    }
    if (tier == 1)   // rivets
        for (int side : {-1, 1})
            b += "<circle cx=\"" + n(50 + side * 29) + "\" cy=\"29\" r=\"2.4\" fill=\"url(#m)\" stroke=\"" + m.shade + "\" stroke-width=\"0.8\"/>";
    b += "<g transform=\"translate(0 1.6)\">" + feather("#000000", "#000000", .35) + "</g>" + feather("url(#m)", m.enamel);
    for (int i = 0; i < std::min(6, steps); ++i)   // how far within this material
        b += path(QString("M%1 79l3 3.4l-3 3.4l-3 -3.4Z").arg(n(50 + (i - (std::min(6, steps) - 1) / 2.0) * 7)), m.rim);
    b += scaled(stroke("M18 40Q22 22 46 16", "#ffffff", 3, .55), .98);                      // the light on it
    if (tier >= 3) b += star4(73, 24, tier >= 5 ? 8 : 5.5, "#ffffff");
    if (tier >= 5) b += star4(26, 66, 4.5, "#ffffff");
    return b;
}

// the chest on the reward button: closed while coins wait, open as they fly out, empty otherwise
inline QString chest(const QString &state) {
    const bool open = state == "open", empty = state == "empty";
    const QString wood = empty ? "#77738c" : "#8a4b16", dark = empty ? "#4d4a60" : "#4a2508", band = empty ? "#a8a4bc" : "#ffd45e";
    QString b = "<g>";
    if (open) {
        b += path("M7 17L10 6Q11 3 15 3H37Q41 4 40 8L38 18Z", wood) + stroke("M7 17L10 6Q11 3 15 3H37Q41 4 40 8L38 18Z", dark, 2);
        b += "<circle cx=\"18\" cy=\"21\" r=\"6\" fill=\"#ffd45e\" stroke=\"#8a5a00\" stroke-width=\"1.4\"/><circle cx=\"29\" cy=\"19\" r=\"6.5\" fill=\"#ffe58a\" stroke=\"#8a5a00\" stroke-width=\"1.4\"/>"
             "<circle cx=\"36\" cy=\"23\" r=\"5\" fill=\"#ffd45e\" stroke=\"#8a5a00\" stroke-width=\"1.4\"/>";
    } else
        b += path("M6 22V17Q7 7 18 7H30Q41 7 42 17V22Z", wood) + stroke("M6 22V17Q7 7 18 7H30Q41 7 42 17V22Z", dark, 2);
    b += path("M6 22H42V39Q42 42 39 42H9Q6 42 6 39Z", wood) + stroke("M6 22H42V39Q42 42 39 42H9Q6 42 6 39Z", dark, 2);
    b += stroke("M6 24.5H42M13 24V41M35 24V41", band, 3);
    if (!open) b += stroke("M13 9V22M35 9V22", band, 3);
    b += path("M20 21H28V30Q28 32 26 32H22Q20 32 20 30Z", band) + stroke("M20 21H28V30Q28 32 26 32H22Q20 32 20 30Z", dark, 1.4) +
         "<circle cx=\"24\" cy=\"26\" r=\"1.8\" fill=\"" + dark + "\"/>";
    return b + "</g>";
}

// ---------- the game chests: wood, silver, gold and gem ----------
// Drawn in parts so that opening one is only a few pictures moving: "back" (the lid standing open), "hoard"
// (what is inside), "base" (the box) and "lid" (the closed lid). Lit from the top left, like the badges.
struct ChestLook { const char *hi, *body, *low, *bandHi, *band, *bandLow, *lining, *gem, *gemHi; };
inline const ChestLook &chestLook(int tier) {
    static const ChestLook L[] = {
        {"#d8904a", "#a85f28", "#5f2f0c", "#c3c9d4", "#7d8492", "#434956", "#3b1a06", "#ffcf5a", "#fff3c4"},   // wood and iron
        {"#6d9be0", "#2f5aa8", "#132a5c", "#ffffff", "#c2ccdb", "#66748a", "#0c1a3d", "#4fd6ff", "#e2fbff"},   // silver and blue enamel
        {"#fff0a8", "#eab333", "#94600a", "#fff6c9", "#d99a18", "#7c4f05", "#7a1130", "#ff3b62", "#ffd0d9"},   // gold and red velvet
        {"#48ead2", "#0f7f86", "#06232f", "#fff4bf", "#ffcc3d", "#a86f08", "#0a1b33", "#ff66c4", "#ffe6f6"}};  // gem and gold on deep teal
    return L[std::max(0, std::min(3, tier))];
}
inline int chestTier(const QString &name) { return name == "silver" ? 1 : name == "gold" ? 2 : name == "gem" ? 3 : 0; }
inline QString circle(double x, double y, double r, const QString &fill, double opacity = 1) {
    return "<circle cx=\"" + n(x) + "\" cy=\"" + n(y) + "\" r=\"" + n(r) + "\" fill=\"" + fill + "\" fill-opacity=\"" + n(opacity) + "\"/>";
}
inline QString gemstone(double x, double y, double r, const ChestLook &c) {   // a cut stone in a gold or iron seat
    auto at = [&](double s) {
        return QString("M%1 %2L%3 %4L%1 %5L%6 %4Z").arg(n(x), n(y - r * s), n(x + r * s * .82), n(y), n(y + r * s), n(x - r * s * .82));
    };
    return path(at(1.35), c.bandLow) + path(at(1.15), c.bandHi) + path(at(1), c.gem) +
           path(QString("M%1 %2L%3 %4L%1 %4Z").arg(n(x), n(y - r), n(x - r * .82), n(y)), c.gemHi, .75) +
           path(QString("M%1 %2L%3 %4L%1 %4Z").arg(n(x), n(y + r), n(x + r * .82), n(y)), "#000000", .2);
}
inline QString chestDefs(const ChestLook &c) {
    return QString("<defs><linearGradient id=\"body\" x1=\"0\" y1=\"0\" x2=\"0.35\" y2=\"1\"><stop offset=\"0\" stop-color=\"%1\"/><stop offset=\"0.45\" stop-color=\"%2\"/>"
                   "<stop offset=\"1\" stop-color=\"%3\"/></linearGradient><linearGradient id=\"band\" x1=\"0\" y1=\"0\" x2=\"1\" y2=\"1\"><stop offset=\"0\" stop-color=\"%4\"/>"
                   "<stop offset=\"0.45\" stop-color=\"%5\"/><stop offset=\"0.62\" stop-color=\"%4\"/><stop offset=\"1\" stop-color=\"%6\"/></linearGradient></defs>")
        .arg(c.hi, c.body, c.low, c.bandHi, c.band, c.bandLow);
}
inline QString rivets(std::initializer_list<std::pair<double, double>> at, const ChestLook &c) {
    QString b;
    for (auto &p : at) b += circle(p.first, p.second + .8, 3, c.bandLow) + circle(p.first, p.second, 2.4, c.bandHi);
    return b;
}
inline QString chestLid(int tier) {
    const ChestLook &c = chestLook(tier);
    const QString shell = "M24 100V74Q24 40 100 40T176 74V100Z";
    QString b = path(shell, "url(#body)") + stroke(shell, c.low, 3);
    if (tier == 0)
        b += stroke("M26 66Q100 46 174 66M25 84Q100 70 175 84", c.low, 2, .7) + stroke("M32 62Q100 44 150 52", c.hi, 2.5, .8);
    else
        b += stroke("M40 92V72Q42 56 74 52M160 92V72Q158 56 126 52", c.bandHi, 2.4, .85) + stroke("M58 86Q100 62 142 86", c.band, 2, .9);
    for (double x : {52.0, 136.0}) {   // the two straps over the top
        const QString strap = QString("M%1 99V%2Q%3 %4 %5 %4V99Z").arg(n(x), n(x < 100 ? 56 : 46), n(x), n(x < 100 ? 47 : 46), n(x + 12));
        const QString straight = QString("M%1 99V50Q%2 45 %3 45T%4 50V99Z").arg(n(x), n(x + 1), n(x + 6), n(x + 12));
        b += path(straight, "url(#band)") + stroke(straight, c.bandLow, 1.6);
        Q_UNUSED(strap);
    }
    b += rivets({{58, 56}, {58, 76}, {142, 56}, {142, 76}}, c);
    b += path("M20 90H180Q184 90 184 95V101Q184 106 180 106H20Q16 106 16 101V95Q16 90 20 90Z", "url(#band)") +
         stroke("M20 90H180Q184 90 184 95V101Q184 106 180 106H20Q16 106 16 101V95Q16 90 20 90Z", c.bandLow, 2);
    if (tier >= 2) b += gemstone(100, 66, tier == 3 ? 12 : 8, c);
    if (tier == 3) b += gemstone(76, 98, 5, c) + gemstone(124, 98, 5, c) + gemstone(34, 98, 4, c) + gemstone(166, 98, 4, c) + stroke("M70 74Q84 58 90 66M130 74Q116 58 110 66", c.band, 2.4);
    b += stroke("M34 66Q54 45 104 45", "#ffffff", 4, .4);
    return b;
}
inline QString chestBase(int tier) {
    const ChestLook &c = chestLook(tier);
    const QString box = "M26 104H174L168 172Q167 180 159 180H41Q33 180 32 172Z";
    QString b = path("M40 184Q100 196 160 184Q150 176 100 177T40 184Z", "#000000", .35);
    b += path(box, "url(#body)") + stroke(box, c.low, 3);
    if (tier == 0)
        b += stroke("M29 128H171M31 154H169M70 106V128M118 130V153M84 156V178", c.low, 2, .75) + stroke("M34 110H92M36 134H60", c.hi, 2.5, .7);
    else {
        const QString panel = "M70 116H130L127 168H73Z";
        b += path(panel, tier == 2 ? c.lining : c.low, tier == 1 ? .55 : .85) + stroke(panel, c.band, 2.6);
        b += stroke("M36 114H44M36 114V126M164 114H156M164 114V126M42 170H52M42 170V160M158 170H148M158 170V160", c.bandHi, 2.6, .9);
    }
    for (double x : {46.0, 142.0}) {
        const QString strap = QString("M%1 104H%2L%3 179H%4Z").arg(n(x), n(x + 12), n(x + 12), n(x));
        b += path(strap, "url(#band)") + stroke(strap, c.bandLow, 1.6);
    }
    b += rivets({{52, 114}, {52, 142}, {52, 170}, {148, 114}, {148, 142}, {148, 170}}, c);
    b += path("M28 170H172L171 178Q170 182 164 182H36Q30 182 29 178Z", "url(#band)") + stroke("M28 170H172L171 178Q170 182 164 182H36Q30 182 29 178Z", c.bandLow, 1.6);
    b += path("M22 102H178Q180 102 180 106V110Q180 114 176 114H24Q20 114 20 110V106Q20 102 22 102Z", "url(#band)") +
         stroke("M22 102H178Q180 102 180 106V110Q180 114 176 114H24Q20 114 20 110V106Q20 102 22 102Z", c.bandLow, 1.6);
    // the lock plate
    const QString lock = "M84 100H116V128Q116 140 100 146Q84 140 84 128Z";
    b += "<g transform=\"translate(0 2.5)\">" + path(lock, "#000000", .35) + "</g>" + path(lock, "url(#band)") + stroke(lock, c.bandLow, 2);
    if (tier == 0)
        b += circle(100, 117, 6, c.bandLow) + path("M97 119H103L105 132H95Z", c.bandLow);
    else
        b += gemstone(100, 121, tier == 3 ? 12 : 10, c);
    if (tier == 3) b += gemstone(64, 142, 6, c) + gemstone(136, 142, 6, c);
    b += stroke("M34 118L38 160", "#ffffff", 4, .28);
    return b;
}
inline QString chestBack(int tier) {   // the open lid, seen from inside
    const ChestLook &c = chestLook(tier);
    const QString shell = "M24 104V44Q24 14 100 14T176 44V104Z", inside = "M36 100V48Q38 26 100 26T164 48V100Z";
    QString b = path(shell, "url(#body)") + stroke(shell, c.low, 3) + path(inside, c.lining) + stroke(inside, c.band, 4);
    b += stroke("M56 96V40M100 96V30M144 96V40", "#000000", 7, .22) + stroke("M46 92V52Q52 36 88 34", "#ffffff", 3, .18);
    b += rivets({{30, 52}, {30, 80}, {170, 52}, {170, 80}, {100, 19}}, c);
    if (tier == 3) b += gemstone(100, 46, 8, c);
    return b;
}
inline QString coinAt(double x, double y, double r) {
    return circle(x, y + 1.5, r, "#8a5200") + circle(x, y, r, "#ffc83d") + circle(x, y, r * .66, "#ffe37a") +
           stroke(QString("M%1 %2A%3 %3 0 0 1 %4 %5").arg(n(x - r * .55), n(y - r * .25), n(r * .6), n(x + r * .2), n(y - r * .6)), "#fff8d8", 1.8);
}
inline QString chestHoard(int tier) {
    const ChestLook &c = chestLook(tier);
    QString b = path("M30 106Q34 84 62 88Q76 70 100 76Q126 66 140 86Q166 84 170 106Z", "#c98a10");
    for (auto &p : {std::pair<double, double>{48, 98}, {66, 92}, {84, 84}, {102, 90}, {118, 82}, {134, 92}, {152, 99}, {74, 102}, {96, 101}, {122, 100}, {58, 104}, {140, 104}})
        b += coinAt(p.first, p.second, 9.5);
    if (tier >= 1) b += gemstone(90, 74, 7, c);
    if (tier >= 2) b += gemstone(128, 74, 8, c) + gemstone(64, 82, 6, c);
    if (tier >= 3) b += gemstone(106, 66, 10, c) + star4(70, 62, 9, "#ffffff") + star4(146, 68, 7, "#ffffff");
    b += star4(52, 82, 6, "#fff6c9") + star4(116, 70, 5, "#fff6c9");
    return b;
}
inline QString gameChest(int tier, const QString &part) {
    const QString defs = chestDefs(chestLook(tier));
    if (part == "back") return defs + chestBack(tier);
    if (part == "hoard") return defs + chestHoard(tier);
    if (part == "base") return defs + chestBase(tier);
    if (part == "lid") return defs + chestLid(tier);
    if (part == "open") return defs + chestBack(tier) + chestHoard(tier) + chestBase(tier);
    return defs + chestBase(tier) + chestLid(tier);
}

// light bursting out: soft rays on a clear ground, turned slowly behind a chest or a flame
inline QString rays(const QString &colour) {
    QString b = "<defs><radialGradient id=\"r\" cx=\"100\" cy=\"100\" r=\"100\" fx=\"100\" fy=\"100\" gradientUnits=\"userSpaceOnUse\"><stop offset=\"0\" stop-color=\"" + colour + "\" stop-opacity=\"0.95\"/><stop offset=\"0.55\" stop-color=\"" + colour +
                "\" stop-opacity=\"0.35\"/><stop offset=\"1\" stop-color=\"" + colour + "\" stop-opacity=\"0\"/></radialGradient></defs>";
    for (int i = 0; i < 14; ++i)
        b += "<path transform=\"rotate(" + n(i * 360.0 / 14) + " 100 100)\" d=\"M100 100L" + (i % 2 ? "92 0L108 0" : "95 14L105 14") + "Z\" fill=\"url(#r)\"/>";
    return b + circle(100, 100, 56, "url(#r)", .8);
}

// ---------- the streak flame ----------
// step 0 is unlit; 1 to 4 are the flame at 1, 7, 30 and 100 days. "outer" and "inner" move a little apart.
inline QString flame(int step, const QString &part) {
    const QString outer = "M50 4C56 24 78 34 84 58C92 90 76 112 50 114C24 112 8 92 14 66C17 52 26 46 28 34C36 40 38 46 38 54C46 42 48 24 50 4Z";
    const QString mid = "M51 34C58 52 74 60 73 82C73 100 63 110 50 110C36 110 26 99 28 83C30 72 36 68 38 60C43 65 45 69 45 74C52 64 53 50 51 34Z";
    const QString core = "M50 70C56 80 63 85 62 96C61 104 56 108 50 108C43 108 38 103 38 95C39 87 46 82 50 70Z";
    if (step <= 0)
        return path(outer, "#6b7080", .55) + path(mid, "#8b90a0", .55) + path(core, "#b6bac6", .55);
    if (part == "inner") {
        const char *a = step >= 3 ? "#e8fbff" : "#fff7b0", *z = step >= 3 ? "#38b6ff" : "#ffc21c";
        return "<defs><linearGradient id=\"i\" x1=\"0\" y1=\"0\" x2=\"0\" y2=\"1\"><stop offset=\"0\" stop-color=\"#ffd93b\"/><stop offset=\"1\" stop-color=\"#ff9f1a\"/></linearGradient></defs>" +
               path(mid, "url(#i)") + path(core, z) + "<g transform=\"translate(50 98) scale(.55) translate(-50 -98)\">" + path(core, a) + "</g>";
    }
    QString b = "<defs><linearGradient id=\"o\" x1=\"0\" y1=\"0\" x2=\"0\" y2=\"1\"><stop offset=\"0\" stop-color=\"#ffb02e\"/><stop offset=\"0.55\" stop-color=\"#ff6a13\"/>"
                "<stop offset=\"1\" stop-color=\"#e0301e\"/></linearGradient></defs>";
    if (step >= 2)   // 7 days: two side tongues
        b += path("M20 60C6 62 2 76 8 90C2 84 -2 72 6 62C10 56 8 50 6 44C16 46 22 52 20 60Z", "#ff6a13") +
             path("M80 56C94 58 100 72 94 88C102 80 104 66 96 58C92 52 92 46 96 38C86 42 78 48 80 56Z", "#ff6a13");
    if (step >= 4)   // 100 days: a gold crown of fire behind
        b += "<g transform=\"translate(50 60) scale(1.14) translate(-50 -60)\">" + path(outer, "#ffd24d") + stroke(outer, "#9a6200", 2.2) + "</g>" +
             path("M14 22L24 34L32 14L40 30L50 0L60 30L68 14L76 34L86 22L80 46H20Z", "#ffd24d") +
             stroke("M14 22L24 34L32 14L40 30L50 0L60 30L68 14L76 34L86 22L80 46H20Z", "#9a6200", 2.6) + stroke("M22 40H78", "#9a6200", 3);
    b += path(outer, "url(#o)") + stroke(outer, step >= 4 ? "#fff3b8" : "#ffc46b", 2, .9);
    b += stroke("M30 56C22 66 19 76 22 88", "#ffffff", 4, .45);
    if (step >= 3) b += star4(84, 28, 7, "#ffffff") + star4(14, 40, 5, "#ffffff");   // 30 days: it sparkles
    if (step >= 4) b += star4(90, 98, 8, "#fff6c9") + star4(8, 104, 6, "#fff6c9");
    return b;
}

// ---------- prizes drawn like the badges ----------
// cup/<league>: ten metals, none purple; a laurel joins after the first ten leagues, stars after twenty.
inline const Metal &leagueMetal(int league) {
    static const Metal M[] = {{"#f6c99b", "#c07a43", "#6e3f1f", "#4a2413", "#f0b887"}, {"#ffffff", "#b9c4d2", "#5d6a7d", "#22304a", "#eef3fa"},
                              {"#fff3b8", "#e8b12f", "#8a5a06", "#5a1d3a", "#ffe58a"}, {"#bfe4ff", "#2f7fe0", "#0c2f74", "#071a45", "#f2cf6a"},
                              {"#d9ffe8", "#22b573", "#0a5a38", "#04301d", "#f7d978"}, {"#ffd5d5", "#e0444f", "#7a1019", "#3d060c", "#ffd24d"},
                              {"#cffaf4", "#1fb9a1", "#0a5a50", "#032b26", "#ffe58a"}, {"#ffe2b8", "#ff9a2e", "#9a4a00", "#4a2000", "#fff0c0"},
                              {"#e9f1f8", "#7f93ab", "#35465c", "#141f2d", "#ffe58a"}, {"#ffffff", "#9fe6f5", "#2b7fa6", "#0b3550", "#eafcff"}};
    return M[(league < 0 ? 0 : league) % 10];
}
inline QString cup(int league) {
    const Metal &m = leagueMetal(league);
    const QString bowl = "M28 18H72C72 42 66 58 50 62C34 58 28 42 28 18Z";
    QString b = "<defs>" + stops("m", m.hi, m.base, m.hi, m.base, m.shade) + stops("r", m.shade, m.base, m.shade, m.base, m.hi) + "</defs>";
    if (league >= 10)   // a laurel
        for (int i = 0; i < 6; ++i) {
            const double a = 0.55 + i * 0.3, x = 40 * std::sin(a), y = 46 + 34 * std::cos(a);
            for (int side : {-1, 1})
                b += "<ellipse cx=\"" + n(50 + side * x) + "\" cy=\"" + n(y) + "\" rx=\"7\" ry=\"3.4\" transform=\"rotate(" + n(side * (20 + i * 22)) + " " + n(50 + side * x) + " " + n(y) + ")\" fill=\"" + m.rim + "\"/>";
        }
    b += stroke("M30 24C14 22 12 44 34 48", m.shade, 8) + stroke("M70 24C86 22 88 44 66 48", m.shade, 8) +
         stroke("M30 24C14 22 12 44 34 48", m.base, 4.5) + stroke("M70 24C86 22 88 44 66 48", m.base, 4.5);
    b += path("M45 60H55L57 74H43Z", "url(#r)") + path("M34 74H66L70 90H30Z", m.enamel) + path("M36 72H64L65 78H35Z", "url(#m)") + path("M27 88H73V94H27Z", "url(#m)");
    b += path(bowl, "url(#m)") + stroke(bowl, m.shade, 1.8) + path("M26 14H74V20H26Z", "url(#r)") + stroke("M26 14H74V20H26Z", m.shade, 1.2);
    b += stroke("M35 24C35 40 39 50 45 55", "#ffffff", 3.6, .55);
    b += scaled(feather("#ffffff", m.base), .42, 36);
    if (league >= 20) b += star4(16, 12, 7, "#fff6c9") + star4(86, 14, 9, "#fff6c9") + star4(84, 64, 6, "#fff6c9");
    return b + star4(72, 16, 5, "#ffffff");
}
inline QString book() {
    QString b = "<defs>" + stops("g", "#d9ffe8", "#22b573", "#d9ffe8", "#22b573", "#0a5a38") + stops("o", "#fff3b8", "#e8b12f", "#fff3b8", "#e8b12f", "#8a5a06") + "</defs>";
    b += path("M6 26C22 18 38 20 50 30C62 20 78 18 94 26V84C78 77 62 79 50 88C38 79 22 77 6 84Z", "url(#g)") + stroke("M6 26C22 18 38 20 50 30C62 20 78 18 94 26V84C78 77 62 79 50 88C38 79 22 77 6 84Z", "#0a5a38", 2);
    b += path("M11 24C25 17 40 19 50 29V80C40 72 25 70 11 76Z", "#fffaf0") + path("M89 24C75 17 60 19 50 29V80C60 72 75 70 89 76Z", "#f3ead6");
    for (int i = 0; i < 4; ++i) {
        const QString y = n(36 + i * 9);
        b += stroke("M17 " + y + "C27 " + n(32 + i * 9) + " 36 " + n(33 + i * 9) + " 44 " + n(39 + i * 9), "#c9b98f", 2.4) +
             stroke("M83 " + y + "C73 " + n(32 + i * 9) + " 64 " + n(33 + i * 9) + " 56 " + n(39 + i * 9), "#c9b98f", 2.4);
    }
    b += stroke("M50 29V80", "#c9b98f", 2) + path("M64 22H74V58L69 52L64 58Z", "url(#o)") + stroke("M64 22H74V58L69 52L64 58Z", "#8a5a06", 1.2);
    return b + star4(16, 12, 6, "#ffffff") + star4(86, 8, 8, "#fff6c9") + star4(92, 62, 5, "#ffffff");
}
inline QString giftBox() {
    QString b = "<defs>" + stops("t", "#cffaf4", "#1fb9a1", "#7ee8d6", "#1fb9a1", "#0a5a50") + stops("o", "#fff3b8", "#e8b12f", "#fff3b8", "#e8b12f", "#8a5a06") + "</defs>";
    b += path("M16 46H84V90Q84 94 80 94H20Q16 94 16 90Z", "url(#t)") + stroke("M16 46H84V90Q84 94 80 94H20Q16 94 16 90Z", "#0a5a50", 2);
    b += path("M16 48H84V56H16Z", "#000000", .22) + path("M43 46H57V94H43Z", "url(#o)");
    b += path("M10 32H90V48H10Z", "url(#t)") + stroke("M10 32H90V48H10Z", "#0a5a50", 2) + path("M43 32H57V48H43Z", "url(#o)");
    b += path("M50 32C40 8 16 10 22 24C26 32 40 32 50 32Z", "url(#o)") + stroke("M50 32C40 8 16 10 22 24C26 32 40 32 50 32Z", "#8a5a06", 1.8);
    b += path("M50 32C60 8 84 10 78 24C74 32 60 32 50 32Z", "url(#o)") + stroke("M50 32C60 8 84 10 78 24C74 32 60 32 50 32Z", "#8a5a06", 1.8);
    b += circle(50, 31, 7, "url(#o)") + stroke("M22 62V84", "#ffffff", 3.4, .45);
    return b + star4(12, 16, 6, "#ffffff") + star4(88, 12, 8, "#fff6c9") + star4(92, 74, 5, "#ffffff");
}

}  // namespace badgeart
