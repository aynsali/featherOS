// Cover pictures for curriculums and their units. Feather's own drawings: the title decides the subject, and the
// unit's name decides how the pieces are laid out, so the same name always draws the same picture.
#pragma once
#include <QString>
#include <QStringList>

namespace covers {

inline QString at(double x, double y, double turn, const QString &body, double size = 1) {
    return QString("<g transform=\"translate(%1 %2) rotate(%3) scale(%4)\">%5</g>").arg(x).arg(y).arg(turn).arg(size).arg(body);
}
inline QString soft(double x, double y, double rx) {   // the shadow an object throws
    return QString("<ellipse cx=\"%1\" cy=\"%2\" rx=\"%3\" ry=\"%4\" fill=\"#000000\" fill-opacity=\".22\"/>").arg(x).arg(y).arg(rx).arg(rx / 6);
}
inline QString line(const QString &d, const QString &colour, double width) {
    return "<path d=\"" + d + "\" fill=\"none\" stroke=\"" + colour + "\" stroke-width=\"" + QString::number(width) + "\" stroke-linecap=\"round\" stroke-linejoin=\"round\"/>";
}
inline QString fill(const QString &d, const QString &colour, double opacity = 1) {
    return "<path d=\"" + d + "\" fill=\"" + colour + "\" fill-opacity=\"" + QString::number(opacity) + "\"/>";
}
inline QString dot(double x, double y, double r, const QString &colour, double opacity = 1) {
    return QString("<circle cx=\"%1\" cy=\"%2\" r=\"%3\" fill=\"%4\" fill-opacity=\"%5\"/>").arg(x).arg(y).arg(r).arg(colour).arg(opacity);
}
inline QString box(double x, double y, double w, double h, double r, const QString &colour, double opacity = 1) {
    return QString("<rect x=\"%1\" y=\"%2\" width=\"%3\" height=\"%4\" rx=\"%5\" fill=\"%6\" fill-opacity=\"%7\"/>").arg(x).arg(y).arg(w).arg(h).arg(r).arg(colour).arg(opacity);
}
inline QString star(double x, double y, double r, const QString &colour) {
    return at(x, y, 0, fill("M0 -10L2.6 -2.6 10 0 2.6 2.6 0 10 -2.6 2.6 -10 0 -2.6 -2.6Z", colour), r / 10);
}

// ---------- the pieces ----------
inline QString maths(bool other) {
    QString s = soft(160, 158, 92);
    s += at(112, 98, -8, fill("M0 -52Q6 -62 12 -52L58 34Q62 44 52 44H-40Q-50 44 -46 34Z", "#ffc94d") + fill("M6 -24L26 18H-14Z", "#e59a1f", .85));
    s += dot(196, 78, 36, "#ff7a86") + dot(184, 66, 10, "#ffffff", .35) + line("M196 42V78H232", "#c94b63", 6);
    s += at(204, 132, 12, box(-28, -28, 56, 56, 12, "#4fd1c5") + box(-28, -28, 56, 14, 7, "#ffffff", .25));
    s += at(63, 52, 0, dot(0, 0, 19, "#ffffff") + line("M-9 0H9M0 -9V9", "#4a2fb8", 5));
    s += at(264, 66, other ? 10 : -6, dot(0, 0, 17, "#ffffff") + line("M-8 -4H8M-8 5H8", "#4a2fb8", 4.5));
    s += at(150, 34, 0, dot(0, 0, 13, "#fff3d6") + line("M-6 0H6", "#4a2fb8", 3.5) + dot(0, -6, 2, "#4a2fb8") + dot(0, 6, 2, "#4a2fb8"));
    return s;
}
inline QString science(bool other) {
    QString s = soft(132, 160, 60) + soft(226, 150, 36);
    s += fill("M112 26H152V36H146V76L182 140Q190 158 170 158H94Q74 158 82 140L118 76V36H112Z", "#ffffff", .92);
    s += fill("M104 104H160L176 134Q184 150 168 150H96Q80 150 88 134Z", other ? "#ff7a86" : "#4fd1c5");
    s += dot(118, 124, 7, "#ffffff", .7) + dot(142, 136, 4.500, "#ffffff", .7) + dot(134, 114, 3.500, "#ffffff", .7);
    s += dot(132, 16, 6, "#ffffff", .5) + dot(150, 8, 4, "#ffffff", .35);
    s += at(222, 70, 0, "<g fill=\"none\" stroke=\"#ffffff\" stroke-opacity=\".85\" stroke-width=\"3.500\"><ellipse rx=\"38\" ry=\"14\"/>"
                        "<ellipse rx=\"38\" ry=\"14\" transform=\"rotate(60)\"/><ellipse rx=\"38\" ry=\"14\" transform=\"rotate(120)\"/></g>" + dot(0, 0, 10, "#ffc94d"));
    s += at(232, 130, 16, fill("M0 22C-26 14 -28 -18 -16 -30C14 -30 30 -12 22 8C18 18 10 22 0 22Z", "#7ee787") + line("M0 30Q-2 4 -12 -18", "#2f8f4e", 3.500));
    return s;
}
inline QString geography(bool other) {
    QString s = soft(150, 164, 62);
    s += dot(148, 88, 66, "#6fc3ff") + dot(126, 66, 22, "#ffffff", .2);
    s += fill("M106 62Q124 38 152 42Q160 56 142 62Q152 76 134 82Q112 84 106 62Z", "#7ee787");
    s += fill("M160 88Q190 74 206 94Q206 118 186 130Q170 130 176 112Q156 104 160 88Z", "#7ee787");
    s += fill("M100 104Q124 100 126 120Q122 140 112 142Q96 128 100 104Z", "#7ee787");
    s += line("M84 118Q150 150 222 60", "#ffffff", 3) + line("M148 22V154", "#ffffff", 1.500);
    s += at(222, 58, other ? -10 : 8, fill("M0 30C-12 12 -20 2 -20 -10A20 20 0 0 1 20 -10C20 2 12 12 0 30Z", "#ff6f7d") + dot(0, -10, 8, "#ffffff"));
    s += at(62, 46, -20, box(-18, -12, 36, 24, 4, "#fff3d6") + line("M-12 4L-4 -4 4 3 12 -5", "#c9822a", 2.500));
    return s;
}
inline QString writing(bool other) {
    QString s = soft(150, 158, 96);
    s += fill("M60 52Q104 36 148 56V152Q104 134 60 148Z", "#ffffff") + fill("M236 52Q192 36 148 56V152Q192 134 236 148Z", "#fff3d6");
    s += line("M76 74Q104 66 132 76M76 92Q104 84 132 94M76 110Q96 104 116 108", "#8a7bd0", 4);
    s += line("M164 76Q192 66 220 74M164 94Q192 84 220 92", "#c9a25e", 4) + line("M148 56V152", "#c9b6e8", 2.500);
    s += at(216, 92, other ? 28 : 42, box(-9, -58, 18, 92, 4, "#ffc94d") + box(-9, -68, 18, 14, 7, "#ff7a86") + fill("M-9 34H9L0 54Z", "#fff3d6") + fill("M-3.500 46H3.500L0 54Z", "#2a1f55"));
    s += star(54, 34, 11, "#ffc94d") + star(258, 34, 7, "#ffffff");
    return s;
}
inline QString talk(bool other) {
    QString s = soft(150, 158, 92);
    s += at(122, 74, -4, fill("M-62 -36Q-62 -48 -50 -48H50Q62 -48 62 -36V16Q62 28 50 28H-22L-44 48V28H-50Q-62 28 -62 16Z", "#ffffff") + line("M-38 -22H36M-38 -4H18", "#6a55c8", 7));
    s += at(202, 112, 5, fill("M-48 -30Q-48 -40 -38 -40H38Q48 -40 48 -30V12Q48 22 38 22H34V40L14 22H-38Q-48 22 -48 12Z", other ? "#4fd1c5" : "#ffc94d") + dot(-18, -9, 6, "#2a1f55") + dot(0, -9, 6, "#2a1f55") + dot(18, -9, 6, "#2a1f55"));
    s += star(246, 40, 10, "#ffffff") + dot(52, 134, 7, "#ff7a86");
    return s;
}
inline QString history(bool other) {
    QString s = soft(160, 162, 98) + dot(232, 46, 22, "#ffc94d");
    s += fill("M160 24L246 70H74Z", "#fff3d6") + dot(160, 54, 9, other ? "#4fd1c5" : "#ff7a86") + box(80, 70, 160, 12, 3, "#ffffff");
    for (int x : {92, 128, 174, 210}) s += box(x, 84, 18, 58, 5, "#ffffff", .95) + box(x + 11, 84, 5, 58, 2, "#000000", .1);
    s += box(78, 142, 164, 10, 3, "#fff3d6") + box(66, 152, 188, 10, 3, "#ffffff");
    return s;
}
inline QString computing(bool other) {
    QString s = soft(160, 160, 100);
    s += box(62, 30, 196, 124, 16, "#1f1747") + box(62, 30, 196, 26, 13, "#ffffff", .14) + dot(80, 43, 4.500, "#ff7a86") + dot(94, 43, 4.500, "#ffc94d") + dot(108, 43, 4.500, "#7ee787");
    s += line("M106 80L86 101 106 122M214 80L234 101 214 122", "#4fd1c5", 8) + line("M172 74L148 128", "#ffc94d", 8);
    s += at(248, 140, other ? -12 : 12, dot(0, 0, 24, "#b99bff") + line("M-8 -10L12 0 -8 10Z", "#ffffff", 5));
    return s;
}
inline QString art(bool other) {
    QString s = soft(148, 160, 88);
    s += fill("M146 30C198 30 236 58 236 94C236 116 220 120 200 116C184 113 176 124 184 136C192 150 176 160 148 158C96 154 62 126 62 94C62 58 98 30 146 30Z", "#fff3d6");
    s += dot(102, 82, 13, "#ff7a86") + dot(136, 58, 13, "#ffc94d") + dot(180, 62, 13, "#4fd1c5") + dot(208, 88, 11, "#6fb7ff") + dot(108, 122, 13, "#b99bff") + dot(160, 134, 10, "#000000", .18);
    s += at(232, 92, other ? 20 : 38, box(-7, -66, 14, 82, 7, "#c9822a") + box(-8, 12, 16, 12, 2, "#e8e8f0") + fill("M-8 24H8Q12 46 0 58Q-12 46 -8 24Z", "#ff7a86"));
    return s;
}
inline QString typing(bool other) {
    QString s = soft(160, 160, 116) + box(44, 60, 232, 96, 18, "#1f1747", .85);
    for (int row = 0; row < 3; ++row)
        for (int k = 0; k < 8 - row; ++k) {
            const bool lit = (row == 1 && k == (other ? 4 : 2)) || (row == 0 && k == 5);
            const double x = 56 + k * 26.500 + row * 13, y = 70 + row * 26;
            s += box(x, y + 3, 22, 20, 6, "#000000", .3) + box(x, y, 22, 20, 6, lit ? "#ffc94d" : "#ffffff", lit ? 1 : .92);
        }
    s += box(108, 148, 104, 6, 3, "#ffffff", .7);
    s += at(128, 34, -8, box(-19, -19, 38, 38, 10, "#ff7a86") + line("M-8 8L0 -9 8 8M-5 2H5", "#ffffff", 4));
    s += at(196, 30, 10, box(-17, -17, 34, 34, 9, "#4fd1c5") + line("M-6 -8V8M-6 -8H1Q8 -8 8 -4T1 0H-6M1 0Q9 0 9 4T1 8H-6", "#ffffff", 3.500));
    return s;
}
inline QString routine(bool other) {
    QString s = soft(148, 160, 84);
    s += box(74, 36, 148, 120, 16, "#ffffff") + box(74, 36, 148, 32, 16, other ? "#4fd1c5" : "#ff7a86") + box(74, 52, 148, 16, 0, other ? "#4fd1c5" : "#ff7a86");
    s += box(98, 26, 9, 24, 4.500, "#2a1f55") + box(190, 26, 9, 24, 4.500, "#2a1f55");
    for (int row = 0; row < 3; ++row)
        for (int k = 0; k < 4; ++k) {
            const double x = 92 + k * 31, y = 80 + row * 24;
            s += box(x, y, 20, 18, 5, "#e6e0fa");
            if (row * 4 + k < 7) s += line(QString("M%1 %2l4 4 8 -9").arg(x + 4).arg(y + 9), "#2f9e63", 3.500);
        }
    s += at(236, 128, 0, dot(0, 0, 28, "#ffc94d") + dot(0, 0, 14, "#fff3d6")) + star(56, 48, 11, "#ffc94d");
    return s;
}
inline QString lantern(bool other) {
    QString s = soft(136, 164, 40) + soft(216, 158, 50);
    s += fill("M236 30A36 36 0 1 0 262 86A29 29 0 1 1 236 30Z", "#ffe29a") + star(204, 34, 8, "#ffffff") + star(268, 118, 6, "#ffffff") + star(64, 40, 7, "#ffffff");
    s += line("M128 8V30", "#ffe29a", 3) + fill("M104 50Q128 26 152 50L144 58H112Z", "#ffc94d") + box(108, 56, 40, 8, 3, "#e59a1f");
    s += fill("M108 64H148Q166 96 146 132H110Q90 96 108 64Z", "#fff3d6", .95) + fill("M128 80Q142 100 128 116Q114 100 128 80Z", "#ffab40") + line("M118 66Q106 98 118 130M138 66Q150 98 138 130", "#e59a1f", 2.500);
    s += box(108, 132, 40, 8, 3, "#e59a1f") + fill("M112 140H144L150 156H106Z", "#ffc94d");
    s += at(212, 130, other ? -6 : 4, fill("M-40 -14Q-20 -24 0 -12Q20 -24 40 -14V16Q20 8 0 20Q-20 8 -40 16Z", "#ffffff") + line("M0 -12V20", "#c9b6e8", 2) + line("M-16 22L14 40M16 22L-14 40", "#c9822a", 5));
    return s;
}
inline QString pattern(bool other) {
    const QString eight = "M0 -40L11 -28H28V-11L40 0 28 11V28H11L0 40 -11 28H-28V11L-40 0 -28 -11V-28H-11Z";
    QString s = soft(160, 162, 90);
    s += at(160, 92, 0, fill(eight, "#ffc94d") + at(0, 0, 0, fill(eight, "#fff3d6"), .66) + at(0, 0, 22.500, fill(eight, "#4fd1c5"), .36), 1.500);
    s += at(76, 60, other ? 20 : 0, fill(eight, "#ffffff", .8), .48) + at(250, 122, 14, fill(eight, "#ffffff", .7), .56) + at(250, 44, 0, fill(eight, "#ffe29a", .9), .3);
    return s;
}
inline QString idea(bool other) {
    QString s = soft(160, 162, 54);
    s += fill("M160 24C192 24 214 47 214 76C214 96 202 106 194 116Q188 124 188 132H132Q132 124 126 116C118 106 106 96 106 76C106 47 128 24 160 24Z", "#ffe29a");
    s += dot(140, 60, 14, "#ffffff", .5) + line("M146 130L142 88 160 104 178 88 174 130", "#e59a1f", 5) + box(134, 134, 52, 10, 5, "#ffffff") + box(140, 147, 40, 9, 4.500, "#e8e8f0");
    s += line("M84 76H66M236 76H254M98 30L86 18M222 30L234 18", "#ffffff", 5) + star(248, 130, other ? 13 : 9, "#4fd1c5") + star(70, 130, 8, "#ff7a86");
    return s;
}
inline QString books(bool other) {
    QString s = soft(160, 164, 104);
    s += box(76, 128, 168, 30, 7, "#4fd1c5") + box(92, 134, 140, 18, 3, "#ffffff", .85) + box(92, 98, 146, 30, 7, "#ff7a86") + box(108, 104, 118, 18, 3, "#ffffff", .85);
    s += at(152, 80, other ? 3 : -4, box(-64, -16, 128, 32, 7, "#ffc94d") + box(-48, -10, 100, 20, 3, "#ffffff", .85));
    s += at(206, 40, 12, dot(0, 0, 22, "#ff7a86") + line("M0 -22Q2 -34 12 -36", "#2a1f55", 4) + fill("M4 -30Q18 -36 22 -24Q10 -20 4 -30Z", "#7ee787"));
    s += star(84, 52, 11, "#ffffff") + star(118, 34, 7, "#ffc94d");
    return s;
}
inline QString rocket(bool other) {
    QString s = star(72, 42, 9, "#ffffff") + star(250, 70, 7, "#ffffff") + star(232, 144, 11, "#ffc94d") + dot(92, 130, 4, "#ffffff", .6) + dot(212, 30, 3, "#ffffff", .7);
    s += at(160, 90, other ? -35 : 35, fill("M-26 16Q-46 30 -44 54L-22 38ZM26 16Q46 30 44 54L22 38Z", "#ff7a86") + fill("M0 -70C28 -46 32 0 22 42H-22C-32 0 -28 -46 0 -70Z", "#ffffff")
                                  + dot(0, -18, 14, "#6fb7ff") + dot(0, -18, 7, "#ffffff", .5) + fill("M-14 44H14L8 58H-8Z", "#c9c4e4") + fill("M-10 60Q0 92 10 60Q0 68 -10 60Z", "#ffc94d"));
    return s;
}
inline QString coins(bool other) {
    QString s = soft(120, 160, 50) + soft(206, 160, 58);
    for (int k = 0; k < (other ? 5 : 4); ++k) s += box(88, 140 - k * 17, 66, 15, 7, "#ffc94d") + box(96, 143 - k * 17, 34, 4, 2, "#ffffff", .5);
    s += box(166, 112, 22, 48, 6, "#4fd1c5") + box(196, 88, 22, 72, 6, "#ffffff") + box(226, 56, 22, 104, 6, "#7ee787") + line("M160 80L196 56 212 66 246 30M232 30H246V44", "#ffffff", 5);
    return s;
}

// which drawing suits a title; "other" picks a second colouring of the same subject for its units
// ---------- the school subjects, one picture each ----------
inline QString word(double x, double y, int size, const QString &colour, const QString &text) {
    return QString("<text x=\"%1\" y=\"%2\" font-family=\"Noto Sans Bengali, Roboto\" font-size=\"%3\" font-weight=\"bold\" text-anchor=\"middle\" fill=\"%4\">%5</text>").arg(x).arg(y).arg(size).arg(colour, text);
}
inline QString physics(bool) {
    QString s = soft(160, 162, 80);
    s += "<g transform=\"translate(160 86)\" fill=\"none\" stroke=\"#ffffff\" stroke-opacity=\".9\" stroke-width=\"4\"><ellipse rx=\"74\" ry=\"27\"/>"
         "<ellipse rx=\"74\" ry=\"27\" transform=\"rotate(60)\"/><ellipse rx=\"74\" ry=\"27\" transform=\"rotate(120)\"/></g>";
    s += dot(160, 86, 19, "#ffc94d") + dot(154, 80, 6, "#ffffff", .5) + dot(234, 86, 8, "#4fd1c5") + dot(123, 150, 8, "#ff7a86") + dot(123, 22, 8, "#7ee787");
    s += star(58, 44, 10, "#ffffff") + star(270, 128, 7, "#ffc94d");
    return s;
}
inline QString chemistry(bool) {
    QString s = soft(120, 162, 56) + soft(226, 158, 34);
    s += fill("M100 34H140V44H134V80L168 138Q176 156 156 156H84Q64 156 72 138L106 80V44H100Z", "#ffffff", .93);
    s += fill("M92 108H148L162 134Q170 148 154 148H86Q70 148 78 134Z", "#b58bff");
    s += dot(106, 126, 7, "#ffffff", .7) + dot(130, 138, 4.5, "#ffffff", .7) + dot(120, 22, 6, "#ffffff", .5) + dot(138, 12, 4, "#ffffff", .35);
    s += line("M226 40L254 56V88L226 104L198 88V56Z", "#ffffff", 4) + line("M226 104V134", "#ffffff", 4) + line("M254 56L278 42", "#ffffff", 4);
    s += dot(226, 40, 10, "#4fd1c5") + dot(254, 88, 10, "#ffc94d") + dot(198, 56, 10, "#ff7a86") + dot(226, 138, 12, "#7ee787") + dot(281, 40, 8, "#ffffff");
    return s;
}
inline QString biology(bool) {
    QString s = soft(120, 162, 62) + soft(228, 152, 40);
    s += at(116, 90, 18, fill("M0 62C-56 34 -60 -40 -30 -68C34 -70 64 -26 46 22C36 48 20 56 0 62Z", "#7ee787") + line("M0 76Q-4 6 -26 -46M-5 34L22 6M-10 6L-34 -10M-15 -20L4 -40", "#2f8f4e", 4.5));
    s += dot(230, 92, 46, "#ffffff", .9) + dot(230, 92, 38, "#ffd6dd") + dot(240, 82, 15, "#c94b63") + dot(236, 78, 5, "#ffffff", .5);
    s += dot(214, 108, 6, "#4fd1c5") + dot(250, 112, 4.5, "#4fd1c5") + dot(208, 78, 4, "#ffc94d");
    s += line("M44 28Q62 40 44 52Q26 64 44 76M62 28Q44 40 62 52Q80 64 62 76M46 34H60M46 58H60M46 70H60", "#ffffff", 3.5);
    return s;
}
inline QString curves(bool) {
    QString s = soft(166, 164, 90);
    s += box(70, 22, 184, 130, 16, "#ffffff", .94);
    s += line("M92 34V140M82 116H240", "#9aa4c4", 3);
    s += line("M94 134C120 130 132 44 160 48S190 126 232 108", "#e4572e", 6) + line("M94 116L232 46", "#2f7fe0", 4);
    s += dot(160, 48, 6, "#e4572e") + dot(232, 46, 6, "#2f7fe0");
    s += at(52, 62, -8, dot(0, 0, 25, "#ffc94d") + line("M9 -12H-8L4 0L-8 12H9", "#3d2800", 4.5));
    s += at(272, 120, 10, dot(0, 0, 23, "#4fd1c5") + line("M-13 -5H13M-6 -5V12M6 -5Q5 12 11 11", "#0b3a35", 4));
    return s;
}
inline QString bangla(bool second) {
    QString s = soft(150, 158, 96);
    s += fill("M60 52Q104 36 148 56V152Q104 134 60 148Z", "#ffffff") + fill("M236 52Q192 36 148 56V152Q192 134 236 148Z", "#fff3d6");
    s += line("M148 56V152", "#c9b6e8", 2.5);
    if (!second) {
        s += word(104, 118, 54, "#d2445a", QString::fromUtf8("অ")) + line("M168 82Q192 74 218 80M168 100Q192 92 218 98M168 118Q188 112 206 116", "#c9a25e", 4);
        s += star(54, 34, 11, "#ffc94d") + star(258, 34, 7, "#ffffff");
    } else {
        s += word(104, 116, 50, "#2f6fd0", QString::fromUtf8("ক")) + word(190, 112, 42, "#d2445a", QString::fromUtf8("খ"));
        s += at(248, 90, 40, box(-9, -58, 18, 92, 4, "#ffc94d") + box(-9, -68, 18, 14, 7, "#ff7a86") + fill("M-9 34H9L0 54Z", "#fff3d6") + fill("M-3.5 46H3.5L0 54Z", "#2a1f55"));
    }
    return s;
}
inline QString grammar(bool) {
    QString s = soft(160, 162, 100);
    s += at(104, 92, -9, box(-42, -48, 84, 96, 14, "#ffffff") + word(0, 18, 52, "#2f6fd0", "Aa"));
    s += at(202, 82, 8, box(-38, -40, 76, 80, 14, "#ffc94d") + line("M-20 -16H20M-20 2H20M-20 20H6", "#7a4d00", 6));
    s += at(252, 134, 0, dot(0, 0, 21, "#4fd1c5") + line("M-9 0L-3 7L10 -7", "#08342f", 5));
    s += star(54, 40, 10, "#ffffff") + star(266, 34, 8, "#ffc94d");
    return s;
}
inline QString sport(bool) {
    QString s = soft(150, 164, 88);
    s += line("M40 138Q160 70 280 120M40 158Q160 90 280 140", "#ffffff", 5);
    s += dot(132, 84, 46, "#ffffff") + fill("M132 66L150 79L143 100H121L114 79Z", "#2a1f55");
    s += line("M132 66V40M150 79L174 70M143 100L158 122M121 100L106 122M114 79L90 70", "#2a1f55", 4);
    s += at(226, 62, 14, box(-22, -13, 44, 26, 13, "#ffc94d") + dot(0, 0, 7, "#7a4d00"));
    return s;
}
inline QString career(bool) {
    QString s = soft(132, 160, 72) + soft(232, 150, 34);
    s += line("M108 58V48Q108 40 116 40H148Q156 40 156 48V58", "#ffffff", 7);
    s += box(68, 58, 128, 92, 16, "#ffc94d") + box(68, 58, 128, 34, 16, "#e59a1f") + box(120, 84, 24, 18, 5, "#fff3d6");
    s += dot(236, 86, 40, "#ffffff") + dot(236, 86, 31, "#2f6fd0") + fill("M250 72L240 90L232 82Z", "#ff6f7d") + fill("M222 100L232 82L240 90Z", "#ffffff") + dot(236, 86, 4, "#2a1f55");
    return s;
}

inline QString scene(const QString &title, const QString &kind, quint32 n) {
    const QString t = title.toLower();
    auto has = [&](const char *words) {
        for (const QString &w : QString(words).split(' '))
            if (t.contains(w)) return true;
        return false;
    };
    const bool other = n & 1;
    if (t.startsWith("physical education")) return sport(other);
    if (t.startsWith("career")) return career(other);
    if (t.startsWith("bangladesh")) return geography(other);
    if (t.startsWith("bangla 1")) return bangla(false);
    if (t.startsWith("bangla 2")) return bangla(true);
    if (t.startsWith("english 2")) return grammar(other);
    if (t.startsWith("higher math")) return curves(other);
    if (t == "physics") return physics(other);
    if (t == "chemistry") return chemistry(other);
    if (t == "biology") return biology(other);
    if (t == "ict" || t.startsWith("information and")) return computing(other);
    if (has("quran qur' deen islam prayer salah salat dua seerah hadith fiqh aqee akhlaq tajweed")) return lantern(other);
    if (has("math number algebra geometry fraction calcul arithmetic counting")) return maths(other);
    if (has("scien physic chemi biolog plant nature lab")) return science(other);
    if (has("geograph map world earth countr")) return geography(other);
    if (has("histor civic social")) return history(other);
    if (has("typ keyboard")) return typing(other);
    if (has("comput code coding programm web software tech")) return computing(other);
    if (has("arabic bangla speak language conversation spanish french urdu hindi")) return talk(other);
    if (has("english writ grammar read literature spell vocab story")) return writing(other);
    if (has("draw art paint design craft")) return art(other);
    if (has("habit daily routine health manner sport fitness")) return routine(other);
    if (has("money econom business account finance")) return coins(other);
    if (kind == "ilm") return pattern(other);
    switch (qHash(t, 7u) % 3) {
    case 0: return books(other);
    case 1: return idea(other);
    default: return rocket(other);
    }
}
}
