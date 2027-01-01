// What the child's profile is made of: card backgrounds, bird portraits, the frames round them and the rank medals.
// Feather's own drawings, built from a few shapes so they cost next to nothing to draw.
#pragma once
#include "covers.hpp"
#include <QMap>
#include <cmath>

namespace profileart {
using covers::box;
using covers::dot;
using covers::fill;
using covers::line;
using covers::star;

inline QString grad(const QString &id, const QString &a, const QString &b, bool down = false) {
    return "<defs><linearGradient id=\"" + id + "\" x1=\"0\" y1=\"0\" x2=\"" + (down ? "0" : "1") + "\" y2=\"1\"><stop offset=\"0\" stop-color=\"" + a +
           "\"/><stop offset=\"1\" stop-color=\"" + b + "\"/></linearGradient></defs>";
}

// ---------- the card behind a profile: 320 x 140 ----------
inline QString card(const QString &id) {
    static const QMap<QString, QStringList> looks = {
        {"dawn", {"#3b4fa8", "#e58aa0", "hills"}}, {"meadow", {"#1f6f5c", "#8fd08a", "hills"}}, {"river", {"#14508c", "#48c0d8", "waves"}},
        {"canopy", {"#143f2c", "#3f9a5a", "leaves"}}, {"dusk", {"#2b1d63", "#c05a9a", "peaks"}}, {"storm", {"#1d2740", "#5a6f9c", "waves"}},
        {"aurora", {"#06283d", "#1f8f7f", "ribbons"}}, {"summit", {"#2a4a7f", "#a9c4e8", "peaks"}}, {"nebula", {"#190a3a", "#8a3fb8", "stars"}},
        {"comet", {"#0a1030", "#2f55b0", "stars"}}, {"sunforge", {"#7a1f16", "#f2a03d", "rays"}}, {"wings", {"#123a63", "#4aa3c9", "feathers"}},
        {"ember", {"#2a0f12", "#c4472f", "feathers"}}, {"crown", {"#3a2400", "#c9962a", "rays"}}};
    const QStringList look = looks.value(id, looks.value("dawn"));
    const QString kind = look[2];
    QString b = grad("c", look[0], look[1]) + box(0, 0, 320, 140, 0, "url(#c)");
    if (kind == "hills")
        b += dot(252, 46, 24, "#ffe7b0", .85) + fill("M0 108C50 72 96 80 140 104S240 84 320 96V140H0Z", "#000000", .18) + fill("M0 122C70 98 120 118 180 116S270 104 320 118V140H0Z", "#000000", .26);
    else if (kind == "waves")
        for (int i = 0; i < 4; ++i)
            b += line(QString("M-10 %1Q35 %2 80 %1T170 %1T260 %1T350 %1").arg(72 + i * 20).arg(58 + i * 20), "#ffffff", 3).replace("fill=\"none\"", "fill=\"none\" stroke-opacity=\"" + QString::number(.32 - i * .05) + "\"");
    else if (kind == "leaves")
        for (int i = 0; i < 11; ++i)
            b += covers::at(150 + (i * 67) % 180, 10 + (i * 41) % 120, i * 37, fill("M0 -16C11 -8 11 8 0 16C-11 8 -11 -8 0 -16Z", "#c9f2a8", .22 + (i % 3) * .08) + line("M0 -14V14", "#1e5b3a", 1.2));
    else if (kind == "peaks")
        b += dot(70, 40, 16, "#ffffff", .5) + fill("M96 140L190 42L238 96L262 70L320 140Z", "#000000", .24) + fill("M190 42L210 64L198 62L190 72L180 60L172 62Z", "#ffffff", .75);
    else if (kind == "ribbons")
        for (int i = 0; i < 3; ++i)
            b += fill(QString("M%1 0C%2 50 %3 70 %4 140H%5C%6 80 %7 40 %8 0Z").arg(120 + i * 62).arg(95 + i * 62).arg(175 + i * 62).arg(140 + i * 62)
                          .arg(168 + i * 62).arg(202 + i * 62).arg(125 + i * 62).arg(148 + i * 62), i == 1 ? "#b08cff" : "#7dffc8", .28);
    else if (kind == "stars") {
        for (int i = 0; i < 16; ++i) b += star(20 + (i * 83) % 296, 8 + (i * 47) % 124, 2.5 + (i % 4) * 1.6, "#ffffff");
        if (id == "comet") b += fill("M178 96L292 26L300 34Z", "#bfe0ff", .55) + dot(297, 29, 8, "#ffffff");
    } else if (kind == "rays") {
        for (int i = 0; i < 9; ++i) b += covers::at(262, 70, i * 40, fill("M-5 0L0 -130L5 0Z", "#fff2c4", .16));
        b += dot(262, 70, 30, "#ffe29a", .9);
        if (id == "crown") b += fill("M246 82L243 56L253 66L262 50L271 66L281 56L278 82Z", "#6b4700") ;
    } else
        for (int i = 0; i < 6; ++i)
            b += covers::at(170 + i * 26, 118 - i * 14, 40 - i * 6, fill("M0 0C-6 -22 2 -46 18 -58C24 -36 18 -12 0 0Z", "#ffffff", .14 + i * .045) + line("M0 2L14 -46", "#ffffff", 1));
    return b;
}

// ---------- a bird's head: 100 x 100 ----------
inline QString avatar(const QString &id) {
    struct Bird { const char *back, *head, *face, *beak; int crest; };
    static const QMap<QString, Bird> birds = {
        {"robin", {"#cfe8ff", "#8a6a55", "#e86a3c", "#f2b63d", 0}}, {"owl", {"#3b3566", "#a9805a", "#f1dcc0", "#e8a33a", 1}},
        {"penguin", {"#bfe6f2", "#27313f", "#ffffff", "#f29a2e", 0}}, {"parrot", {"#d8f3d0", "#2fa35a", "#ffd94a", "#3b3b46", 2}},
        {"duck", {"#cdeefc", "#f7c93c", "#ffe27a", "#f0782f", 0}}, {"toucan", {"#ffe2c2", "#1e1e28", "#fff4d8", "#f2a01f", 0}},
        {"flamingo", {"#d7ecff", "#f07fa6", "#ffc4d6", "#44333a", 0}}, {"peacock", {"#d9f7ee", "#1f6fb0", "#7fd8d0", "#c9a35a", 3}},
        {"eagle", {"#c9dcf4", "#f4f0e6", "#ffffff", "#f2b02e", 0}}, {"phoenix", {"#3a1020", "#e0481f", "#ffb23e", "#ffd86b", 2}}};
    const Bird &bird = *birds.constFind(birds.contains(id) ? id : "robin");
    QString b = dot(50, 50, 50, bird.back);
    if (bird.crest == 1) b += fill("M24 40L22 14L44 28Z", bird.head) + fill("M76 40L78 14L56 28Z", bird.head);
    if (bird.crest == 2)
        for (int i = 0; i < 3; ++i) b += covers::at(50, 34, -28 + i * 28, fill("M0 0C-9 -10 -6 -24 0 -30C6 -24 9 -10 0 0Z", i == 1 ? bird.face : bird.head));
    if (bird.crest == 3)
        for (int i = 0; i < 5; ++i) b += covers::at(50, 42, -56 + i * 28, line("M0 0V-28", bird.head, 2) + dot(0, -30, 5, "#2fbf9a") + dot(0, -30, 2.4, "#1c3f8f"));
    b += fill("M20 100C20 78 28 68 36 63H64C72 68 80 78 80 100C62 104 38 104 20 100Z", bird.head);
    b += dot(50, 52, 28, bird.head);
    b += fill("M50 38C62 34 74 42 72 56C68 70 58 74 50 74C42 74 32 70 28 56C26 42 38 34 50 38Z", bird.face);
    for (int side : {-1, 1}) b += dot(50 + side * 11, 49, 6.2, "#ffffff") + dot(50 + side * 10.2, 50, 3.9, "#1d1b22") + dot(50 + side * 9, 48.4, 1.3, "#ffffff");
    if (id == "toucan") b += fill("M44 58C58 52 86 56 90 72C80 66 62 72 50 70C45 68 42 62 44 58Z", bird.beak) + fill("M80 62C86 64 90 68 90 72C85 69 81 68 78 68Z", "#d8402c");
    else b += fill("M42 60Q50 55 58 60Q55 68 50 72Q45 68 42 60Z", bird.beak);
    return b;
}

// ---------- the frame round it: 100 x 100, the portrait sits inside at 80 ----------
inline QString frame(const QString &id) {
    auto ring = [](const QString &colour, double width, double r = 44) {
        return QString("<circle cx=\"50\" cy=\"50\" r=\"%1\" fill=\"none\" stroke=\"%2\" stroke-width=\"%3\"/>").arg(r).arg(colour).arg(width);
    };
    auto around = [](int n, double r, const QString &piece) {
        QString out;
        for (int i = 0; i < n; ++i) {
            const double a = i * 2 * 3.14159265 / n;
            out += covers::at(50 + r * std::sin(a), 50 - r * std::cos(a), i * 360.0 / n, piece);
        }
        return out;
    };
    if (id == "twig") return ring("#a5774a", 4) + around(7, 44, fill("M0 0C3 -5 8 -5 10 -2C6 1 3 1 0 0Z", "#6fbf6a"));
    if (id == "ring") return ring("#5fc4f0", 6) + ring("#ffffff", 1.6);
    if (id == "leaf") return ring("#2f7a4a", 3) + around(16, 44.5, fill("M-6 0C-3 -5 4 -5 6 0C4 4 -3 4 -6 0Z", "#57b56a"));
    if (id == "laurel") return ring("#c79a34", 2) + around(22, 45, fill("M-5 2C-2 -5 4 -6 7 -3C4 2 -1 3 -5 2Z", "#e8c15a"));
    if (id == "wing") {
        QString out = ring("#7aa7ff", 4);
        for (int side : {-1, 1})
            for (int i = 0; i < 4; ++i)
                out += covers::at(50 + side * 43, 46 + i * 9, side * (58 + i * 14), fill("M0 4C-5 -4 -3 -14 0 -18C4 -12 5 -3 0 4Z", i % 2 ? "#cfe0ff" : "#ffffff"));
        return out;
    }
    if (id == "halo") return ring("#ffe9a3", 3) + ring("#ffd24d", 1.4, 48) + around(12, 48, dot(0, 0, 1.8, "#fff6cf"));
    if (id == "gold") return ring("#9c7010", 8) + ring("#f2d16a", 5) + ring("#fff6c9", 1.2, 46);
    if (id == "crown") return ring("#9c7010", 7) + ring("#f2d16a", 4) + around(8, 45, fill("M-3 0L0 -5L3 0L0 3Z", "#ff5a7a")) + fill("M36 12L34 1L43 6L50 -1L57 6L66 1L64 12Z", "#f2c94c");
    return ring("#ffffff", 3).replace("stroke-width", "stroke-opacity=\".35\" stroke-width");
}

// ---------- the medal for a rank: a new shape and colour every six, one more feather each step ----------
inline QString medal(int rank) {
    static const char *COLOURS[][2] = {{"#5fd0b0", "#1c7a68"}, {"#68b7f5", "#2257a8"}, {"#a993f5", "#523aa8"}, {"#f58ab0", "#a02a62"},
                                       {"#f5b25c", "#a4541a"}, {"#f7dc78", "#a27708"}, {"#7ee8e0", "#3a2a8f"}};
    const int group = std::min(6, std::max(0, rank) / 6), step = std::max(0, rank) % 6 + 1;
    QString shape;
    if (group == 0) shape = "M50 6A44 44 0 1 1 49.9 6Z";
    else if (group == 1) shape = "M50 4L90 18V52Q86 80 50 96Q14 80 10 52V18Z";
    else if (group == 2) shape = "M50 3L91 26V74L50 97L9 74V26Z";
    else if (group == 3) shape = "M50 3L63 17L82 16L84 35L97 50L84 65L82 84L63 83L50 97L37 83L18 84L16 65L3 50L16 35L18 16L37 17Z";
    else if (group == 4) shape = "M8 30L28 40L50 8L72 40L92 30L84 80Q68 96 50 96T16 80Z";
    else shape = "M50 2L60 20L80 10L78 32L98 40L82 54L94 74L72 74L68 96L50 82L32 96L28 74L6 74L18 54L2 40L22 32L20 10L40 20Z";
    QString b = grad("m", COLOURS[group][0], COLOURS[group][1], true) + fill(shape, "url(#m)");
    b += "<g transform=\"translate(50 50) scale(.78) translate(-50 -50)\"><path d=\"" + shape + "\" fill=\"none\" stroke=\"#ffffff\" stroke-opacity=\".45\" stroke-width=\"4\" stroke-linejoin=\"round\"/></g>";
    b += covers::at(50, 46, 24, fill("M0 24C-13 6 -11 -16 3 -28C14 -16 15 6 0 24Z", "#ffffff", .96) + line("M0 30L2 -20", COLOURS[group][1], 2.4) +
                                    line("M1 -4L-6 -12M1 8L-7 0M1 -4L8 -11M1 8L9 1", COLOURS[group][1], 1.8));
    for (int i = 0; i < step; ++i) b += dot(50 + (i - (step - 1) / 2.0) * 9, 78, 3.2, "#ffffff", .95);
    return b;
}
}  // namespace profileart
