// Feather's mouse pointer: a dark arrow with a white edge and a soft shadow, drawn here and written as an
// X cursor theme in the child's ~/.icons. Every shape is drawn on a 32 by 32 grid, in four sizes.
#pragma once
#include <QDir>
#include <QFile>
#include <QImage>
#include <QPainter>
#include <QSvgRenderer>
#include <QtEndian>
#include <unistd.h>

namespace pointer {

struct Shape {
    const char *name;
    int x, y;                 // the point that clicks, on the 32 grid
    int frames;               // more than one: it turns
    QByteArray body;          // {T} is replaced by the turn of the frame
    QList<const char *> also; // other names programs ask for
};

// a part that is dark inside with a white edge round it: the edge is drawn first, wider
inline QByteArray solid(const QByteArray &d) {
    return "<path d='" + d + "' fill='#1b1d22' stroke='#ffffff' stroke-width='3.4' stroke-linejoin='round' stroke-linecap='round'/>"
           "<path d='" + d + "' fill='#1b1d22'/>";
}
inline QByteArray line(const QByteArray &d, int width = 3) {
    return "<path d='" + d + "' fill='none' stroke='#ffffff' stroke-width='" + QByteArray::number(width + 3) + "' stroke-linecap='round' stroke-linejoin='round'/>"
           "<path d='" + d + "' fill='none' stroke='#1b1d22' stroke-width='" + QByteArray::number(width) + "' stroke-linecap='round' stroke-linejoin='round'/>";
}
inline QByteArray turned(int degrees, const QByteArray &body) {
    return "<g transform='rotate(" + QByteArray::number(degrees) + " 16 16)'>" + body + "</g>";
}
inline QByteArray ring(int cx, int cy, int r, int width) {
    const QByteArray at = QByteArray::number(cx) + "' cy='" + QByteArray::number(cy) + "' r='" + QByteArray::number(r);
    const double round = 6.2832 * r;
    return "<circle cx='" + at + "' fill='none' stroke='#ffffff' stroke-width='" + QByteArray::number(width + 3) + "'/>"
           "<circle cx='" + at + "' fill='none' stroke='#5b6270' stroke-width='" + QByteArray::number(width) + "'/>"
           "<circle cx='" + at + "' fill='none' stroke='#8ab4ff' stroke-width='" + QByteArray::number(width) + "' stroke-linecap='round' stroke-dasharray='"
           + QByteArray::number(round * 0.3) + " " + QByteArray::number(round) + "' transform='rotate({T} " + QByteArray::number(cx) + " " + QByteArray::number(cy) + ")'/>";
}

// a small round sign at the arrow's foot, with a white mark in it
inline QByteArray sign(const QByteArray &mark) {
    return solid("M23 16.500 a6.500 6.500 0 1 0 .01 0 Z") + "<path d='" + mark + "' fill='none' stroke='#ffffff' stroke-width='1.800' stroke-linecap='round' stroke-linejoin='round'/>";
}

// Programs ask for a shape by several names, some of them long codes from older toolkits. Every name missed
// shows the system's old pointer instead.
inline QList<Shape> shapes() {
    const QByteArray arrow = "M7 4.5 L7 24.5 Q7 26.6 8.7 25.4 L13.2 21.3 L22.6 20.4 Q24.9 20 23.3 18.4 L9 4 Q7 2.6 7 4.5 Z";
    const QByteArray hand = "M12 5.5 a2.2 2.2 0 0 1 4.4 0 V14 l1.4 .2 v-1.2 a2 2 0 0 1 4 0 v2 l.8 .1 a1.9 1.9 0 0 1 3.6 .8 V22 c0 4.4-3 7-7.2 7 h-2.6 c-2.4 0-4-1-5.5-3.2 L6.6 19.6 a2.1 2.1 0 0 1 3.4-2.5 L12 19.200 Z";
    const QByteArray open = "M9 13 V10 a2 2 0 0 1 4 0 V8 a2 2 0 0 1 4 0 v1 a2 2 0 0 1 4 0 v2.5 a2 2 0 0 1 4 0 V21 c0 5-3.4 8-8 8 c-3.4 0-5.4-1.4-7-4.2 l-3.4-6 a2 2 0 0 1 3.3-2.2 L11 18.5 Z";
    const QByteArray shut = "M9 16 v-1.500 a2 2 0 0 1 4 0 V13 a2 2 0 0 1 4 0 v.5 a2 2 0 0 1 4 0 v1 a2 2 0 0 1 4 0 V21 c0 5-3.4 8-8 8 c-4.6 0-8-3-8-8 Z";
    const QByteArray both = "M3.5 16 L9.5 10 V13.8 H22.5 V10 L28.5 16 L22.5 22 V18.2 H9.5 V22 Z";
    const QByteArray move = "M16 2.500 L21 8 H17.8 V14.2 H24 V11 L29.5 16 L24 21 V17.8 H17.8 V24 H21 L16 29.5 L11 24 H14.2 V17.8 H8 V21 L2.5 16 L8 11 V14.2 H14.2 V8 H11 Z";
    return {
        {"left_ptr", 7, 4, 1, solid(arrow), {"default", "arrow", "top_left_arrow", "context-menu", "X_cursor"}},
        {"question_arrow", 7, 4, 1, solid(arrow) + sign("M21 21.500 a2 2 0 1 1 2.6 1.900 q-.6 .3-.6 1.100 M23 27.300 v.01"),
         {"help", "whats_this", "left_ptr_help", "dnd-ask", "d9ce0ab605698f320427677b458ad60b", "5c6cd98b3f3ebcb1f9c7f1c204630408"}},
        {"copy", 7, 4, 1, solid(arrow) + sign("M23 19.800 V26.200 M19.800 23 H26.200"),
         {"dnd-copy", "1081e37283d90000800003c07f3ef6bf", "6407b0e94181790501fd1e2e0a0a3b4f", "b66166c04f8c3109214a4fbd64a50fc8"}},
        {"alias", 7, 4, 1, solid(arrow) + sign("M20.500 25.500 L25.500 20.500 M21.500 20.500 H25.500 V24.500"),
         {"link", "dnd-link", "3085a0e285430894940527032f8b26df", "640fb0e74195791501fd1ed57b41487f", "a2a266d0498c3104214a47bd64ab0fc8"}},
        {"up_arrow", 16, 3, 1, solid("M16 3 L23 12.500 H18.500 V28 H13.500 V12.500 H9 Z"), {"center_ptr", "sb_up_arrow"}},
        {"hand2", 14, 4, 1, solid(hand), {"pointer", "hand1", "hand", "pointing_hand", "9d800788f1b08800ae810202380a0822", "e29285e634086352946a0e7090d73106"}},
        {"xterm", 16, 16, 1, line("M11 5 Q16 5 16 9 V23 Q16 27 11 27 M21 5 Q16 5 16 9 M16 23 Q16 27 21 27", 2), {"text", "ibeam", "vertical-text"}},
        {"watch", 16, 16, 12, ring(16, 16, 10, 4), {"wait"}},
        {"left_ptr_watch", 7, 4, 12, solid(arrow) + ring(23, 24, 5, 3), {"progress", "half-busy", "3ecb610c1bf2410f44200f48c40d3599", "00000000000000020006000e7e9ffc3f", "08e8e1c95fe2fc01f976f1e063a24ccd"}},
        {"sb_h_double_arrow", 16, 16, 1, solid(both), {"ew-resize", "col-resize", "h_double_arrow", "left_side", "right_side", "e-resize", "w-resize", "size_hor", "split_h"}},
        {"sb_v_double_arrow", 16, 16, 1, turned(90, solid(both)), {"ns-resize", "row-resize", "v_double_arrow", "top_side", "bottom_side", "n-resize", "s-resize", "size_ver", "split_v"}},
        {"top_left_corner", 16, 16, 1, turned(45, solid(both)), {"nw-resize", "bottom_right_corner", "se-resize", "nwse-resize", "size_fdiag"}},
        {"top_right_corner", 16, 16, 1, turned(-45, solid(both)), {"ne-resize", "bottom_left_corner", "sw-resize", "nesw-resize", "size_bdiag"}},
        {"fleur", 16, 16, 1, solid(move), {"move", "all-scroll", "size_all", "4498f0e0c1937ffe01fd06f973665830", "9081237383d90e509aa00f00170e968f"}},
        {"crosshair", 16, 16, 1, line("M16 5 V27 M5 16 H27", 2), {"cross", "tcross", "cross_reverse", "diamond_cross", "cell", "plus", "zoom-in", "zoom-out", "color-picker"}},
        {"crossed_circle", 16, 16, 1, line("M16 6 a10 10 0 1 0 .01 0 Z M9 9 L23 23"), {"not-allowed", "forbidden", "no-drop", "circle"}},
        {"openhand", 16, 14, 1, solid(open), {"grab"}},
        {"closedhand", 16, 16, 1, solid(shut), {"grabbing", "dnd-move", "dnd-none", "fcf21c00b30f7e3f83fe0dfd12e71cff"}},
    };
}

// one picture, `size` pixels square, as an X cursor image chunk
inline QByteArray chunk(const Shape &s, int size, int frame) {
    QByteArray body = s.body;
    body.replace("{T}", QByteArray::number(frame * 360 / s.frames));
    QByteArray shadow = body;
    for (const char *colour : {"#1b1d22", "#ffffff", "#5b6270", "#8ab4ff"}) shadow.replace(colour, "#000000");
    QImage img(size, size, QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::transparent);
    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing);
    const double unit = size / 32.0;
    auto draw = [&](const QByteArray &what, double dx, double dy, double strength) {
        QSvgRenderer r(QByteArray("<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 32 32'>" + what + "</svg>"));
        p.setOpacity(strength);
        r.render(&p, QRectF(dx * unit, dy * unit, size, size));
    };
    draw(shadow, 0.5, 1.6, 0.16);
    draw(shadow, 0.2, 0.8, 0.14);
    draw(body, 0, 0, 1);
    p.end();
    QByteArray out;
    auto put = [&out](quint32 v) { v = qToLittleEndian(v); out.append(reinterpret_cast<const char *>(&v), 4); };
    for (quint32 v : {36u, 0xfffd0002u, quint32(size), 1u, quint32(size), quint32(size), quint32(s.x * unit), quint32(s.y * unit), s.frames > 1 ? 70u : 0u}) put(v);
    for (int y = 0; y < size; ++y)
        for (int x = 0; x < size; ++x) put(reinterpret_cast<const quint32 *>(img.constScanLine(y))[x]);
    return out;
}

inline QByteArray file(const Shape &s) {
    QList<QPair<int, QByteArray>> images;
    for (int size : {24, 32, 48, 64})
        for (int f = 0; f < s.frames; ++f) images << qMakePair(size, chunk(s, size, f));
    QByteArray out;
    auto put = [&out](quint32 v) { v = qToLittleEndian(v); out.append(reinterpret_cast<const char *>(&v), 4); };
    out.append("Xcur", 4);
    put(16);
    put(0x10000);
    put(images.size());
    quint32 at = 16 + 12 * images.size();
    for (const auto &i : images) {
        put(0xfffd0002);
        put(i.first);
        put(at);
        at += i.second.size();
    }
    for (const auto &i : images) out += i.second;
    return out;
}

// writes the theme into home/.icons; returns false if it could not
inline bool write(const QString &home) {
    const QString theme = home + "/.icons/FeatherPointer", dir = theme + "/cursors";
    if (!QDir().mkpath(dir)) return false;
    QFile index(theme + "/index.theme");
    if (!index.open(QIODevice::WriteOnly)) return false;
    index.write("[Icon Theme]\nName=FeatherPointer\nComment=The Feather mouse pointer\n");
    // programs that are told of no theme look for one called "default"
    if (!QDir().mkpath(home + "/.icons/default")) return false;
    QFile fallback(home + "/.icons/default/index.theme");
    if (!fallback.open(QIODevice::WriteOnly)) return false;
    fallback.write("[Icon Theme]\nInherits=FeatherPointer\n");
    for (const Shape &s : shapes()) {
        const QString path = dir + "/" + s.name;
        QFile::remove(path);
        QFile f(path);
        if (!f.open(QIODevice::WriteOnly)) return false;
        f.write(file(s));
        for (const char *other : s.also) {
            const QByteArray link = QFile::encodeName(dir + "/" + other);
            ::unlink(link.constData());
            if (::symlink(s.name, link.constData()) != 0) return false;
        }
    }
    return true;
}

// the size the child chose in Settings
inline int size(const QString &home) {
    QFile f(home + "/.config/feather/pointer-size");
    const int n = f.open(QIODevice::ReadOnly) ? f.readAll().trimmed().toInt() : 0;
    return n == 32 || n == 48 ? n : 24;
}
inline void setSize(const QString &home, int n) {
    QDir().mkpath(home + "/.config/feather");
    QFile f(home + "/.config/feather/pointer-size");
    if (f.open(QIODevice::WriteOnly)) f.write(QByteArray::number(n) + "\n");
}
}
