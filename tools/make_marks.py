#!/usr/bin/env python3
"""Feather's app icons: our own drawings. One bold rounded shape that fills most of a white circle, soft
gradients within one colour family, and a light second layer for depth. Writes src/apps_art.hpp and the
icon.svg of each packaged app."""
import math, os

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def grad(i, top, bottom, x1=0, y1=0, x2=0, y2=1):
    return '<linearGradient id="%s" x1="%s" y1="%s" x2="%s" y2="%s"><stop offset="0" stop-color="%s"/><stop offset="1" stop-color="%s"/></linearGradient>' % (i, x1, y1, x2, y2, top, bottom)


def defs(*g):
    return "<defs>" + "".join(g) + "</defs>"


def gear(cx, cy, outer, inner, teeth=8, turn=0):
    """A soft gear: rounded teeth joined by curves."""
    pts = []
    step = 2 * math.pi / teeth

    def at(r, a):
        return "%.1f %.1f" % (cx + r * math.cos(a), cy + r * math.sin(a))

    d = "M" + at(inner, turn - step * 0.32)
    for k in range(teeth):
        a = turn + k * step
        d += "C" + at(inner + (outer - inner) * 0.55, a - step * 0.27) + " " + at(outer, a - step * 0.27) + " " + at(outer, a - step * 0.14)
        d += "Q" + at(outer * 1.02, a) + " " + at(outer, a + step * 0.14)
        d += "C" + at(outer, a + step * 0.27) + " " + at(inner + (outer - inner) * 0.55, a + step * 0.27) + " " + at(inner, a + step * 0.32)
        d += "Q" + at(inner * 0.95, a + step * 0.5) + " " + at(inner, a + step * 0.68)
    return d + "Z"


M = {}
M["settings"] = defs(grad("a", "#a9bddf", "#43577f"), grad("b", "#6d88bb", "#31456d")) + \
    '<path d="%s" fill="url(#a)"/><circle cx="50" cy="50" r="17.5" fill="url(#b)"/><circle cx="50" cy="50" r="11" fill="#eef3ff"/>' % gear(50, 50, 36, 28, 8, -math.pi / 2)
M["files"] = defs(grad("a", "#3b82f6", "#1a56c4"), grad("b", "#8fc0ff", "#4a8ff7")) + \
    '<path d="M16 32a8 8 0 0 1 8-8h15c3 0 5 1 7 3l5 5h25a8 8 0 0 1 8 8v12H16Z" fill="url(#a)"/><rect x="16" y="39" width="68" height="39" rx="10" fill="url(#b)"/><rect x="29" y="62" width="28" height="7" rx="3.5" fill="#ffffff" opacity=".92"/>'
M["browser"] = defs(grad("a", "#6fd3ff", "#1668e3", 0, 0, 1, 1)) + \
    '<circle cx="50" cy="50" r="35" fill="url(#a)"/><g fill="none" stroke="#ffffff" stroke-width="5" stroke-linecap="round"><ellipse cx="50" cy="50" rx="15" ry="33" opacity=".95"/><path d="M19 39h62M19 61h62" opacity=".95"/></g><circle cx="50" cy="50" r="33" fill="none" stroke="#ffffff" stroke-width="4" opacity=".55"/>'
M["academic"] = defs(grad("a", "#5b7be8", "#2b3f9e"), grad("b", "#a9bcff", "#6f88e8")) + \
    '<path d="M27 47v20c0 7 10 13 23 13s23-6 23-13V47L50 59Z" fill="url(#b)"/><path d="M46 20c3-1.300 5-1.300 8 0l32 15c3 1.400 3 4.600 0 6L54 56c-3 1.300-5 1.300-8 0L14 41c-3-1.400-3-4.600 0-6Z" fill="url(#a)"/><path d="M77 43v20" stroke="#ffb020" stroke-width="6" stroke-linecap="round"/><circle cx="77" cy="68" r="6.500" fill="#ffc648"/>'
M["ilm"] = defs(grad("a", "#2fc4a8", "#0a7462"), grad("b", "#ffe38a", "#ffb52e")) + \
    '<circle cx="50" cy="18" r="6" fill="none" stroke="#0a7462" stroke-width="4.5"/><path d="M39 22h22c6 4 10 8 12 13H27c2-5 6-9 12-13Z" fill="#0a7462"/><rect x="27" y="33" width="46" height="39" rx="14" fill="url(#a)"/><path d="M50 39c9 10 12 16 6 23-3 3.500-9 3.500-12 0-6-7-3-13 6-23Z" fill="url(#b)"/><rect x="33" y="74" width="34" height="10" rx="5" fill="#0a7462"/>'
M["build"] = defs(grad("a", "#9a6cff", "#5b2fc9"), grad("b", "#ffc24d", "#ef8a10"), grad("c", "#4fe0cd", "#10998a")) + \
    '<rect x="17" y="51" width="32" height="32" rx="10" fill="url(#a)"/><rect x="51" y="51" width="32" height="32" rx="10" fill="url(#b)"/><rect x="34" y="17" width="32" height="32" rx="10" fill="url(#c)"/><rect x="42" y="25" width="16" height="6" rx="3" fill="#ffffff" opacity=".55"/><rect x="25" y="59" width="16" height="6" rx="3" fill="#ffffff" opacity=".45"/><rect x="59" y="59" width="16" height="6" rx="3" fill="#ffffff" opacity=".5"/>'
M["quran"] = defs(grad("a", "#2cb67d", "#0c6644"), grad("b", "#d9a15a", "#8f5a24")) + \
    '<path d="m28 62 42 22M72 62 30 84" stroke="url(#b)" stroke-width="9" stroke-linecap="round"/><path d="M50 30c-10-9-24-10-36-7v39c12-3 26-1 36 7 10-8 24-10 36-7V23c-12-3-26-2-36 7Z" fill="url(#a)"/><path d="M50 33v32" stroke="#ffffff" stroke-width="4" stroke-linecap="round"/><path d="M23 36c7-1 14 0 19 3M23 49c7-1 14 0 19 3M77 36c-7-1-14 0-19 3M77 49c-7-1-14 0-19 3" fill="none" stroke="#c8f4df" stroke-width="4" stroke-linecap="round"/>'
M["code"] = defs(grad("a", "#7d5cf0", "#3b2496")) + \
    '<rect x="16" y="20" width="68" height="60" rx="18" fill="url(#a)"/><g fill="none" stroke-width="7.500" stroke-linecap="round" stroke-linejoin="round"><path d="M37 39 26 50l11 11M63 39l11 11-11 11" stroke="#ffffff"/><path d="M55 34 45 66" stroke="#ffb84d"/></g>'
M["notes"] = defs(grad("a", "#ffe27a", "#ffb81f"), grad("b", "#ff8a4c", "#d6491a")) + \
    '<path d="M20 26a9 9 0 0 1 9-9h42a9 9 0 0 1 9 9v34L60 83H29a9 9 0 0 1-9-9Z" fill="url(#a)"/><path d="M80 60 60 83V69a9 9 0 0 1 9-9Z" fill="#e8950a"/><path d="M32 34h35M32 47h35M32 60h18" stroke="#8a5a00" stroke-width="6" stroke-linecap="round"/><path d="m52 70 3-11 22-23a5.5 5.5 0 0 1 8 8L63 67Z" fill="url(#b)" opacity=".0"/>'
M["terminal"] = defs(grad("a", "#4a5266", "#161a24")) + \
    '<rect x="15" y="21" width="70" height="58" rx="16" fill="url(#a)"/><path d="m29 38 13 12-13 12" fill="none" stroke="#63f0a8" stroke-width="7.500" stroke-linecap="round" stroke-linejoin="round"/><path d="M50 63h21" stroke="#ffffff" stroke-width="7.500" stroke-linecap="round"/>'
M["arena"] = defs(grad("a", "#ff6a55", "#b3231f"), grad("b", "#ffe38a", "#ffb52e")) + \
    '<path d="M50 14 80 26c2 1 3 2 3 4v18c0 19-13 32-33 39-20-7-33-20-33-39V30c0-2 1-3 3-4Z" fill="url(#a)"/><path d="M57 27 34 55h13l-4 20 24-31H53Z" fill="url(#b)"/>'
M["audio"] = defs(grad("a", "#ff8a65", "#e0366f"), grad("b", "#ffb38a", "#ff6f61")) + \
    '<path d="M22 58v-9a28 28 0 0 1 56 0v9" fill="none" stroke="url(#a)" stroke-width="9" stroke-linecap="round"/><rect x="16" y="50" width="22" height="32" rx="11" fill="url(#a)"/><rect x="62" y="50" width="22" height="32" rx="11" fill="url(#a)"/><rect x="28" y="54" width="8" height="24" rx="4" fill="url(#b)"/><rect x="64" y="54" width="8" height="24" rx="4" fill="url(#b)"/>'
M["parent"] = defs(grad("a", "#3fb095", "#1d6b57"), grad("b", "#ffbd59", "#ea7d12")) + \
    '<circle cx="39" cy="31" r="14" fill="url(#a)"/><path d="M14 80c0-20 10-31 25-31s25 11 25 31c0 2-1 3-3 3H17c-2 0-3-1-3-3Z" fill="url(#a)"/><circle cx="67" cy="46" r="11" fill="url(#b)"/><path d="M47 80c0-15 8-22 20-22s20 7 20 22c0 2-1 3-3 3H50c-2 0-3-1-3-3Z" fill="url(#b)"/>'
M["screentime"] = defs(grad("a", "#59d6e8", "#127e9c"), grad("b", "#ffd166", "#f29120")) + \
    '<path d="M29 25c0 18 15 17 15 25S29 57 29 75h42c0-18-15-17-15-25s15-7 15-25Z" fill="url(#a)" opacity=".42"/><path d="M36 74c1-10 9-13 14-18 5 5 13 8 14 18ZM37 36h26c-3 7-10 9-13 13-3-4-10-6-13-13Z" fill="url(#b)"/><path d="M24 20h52M24 80h52" stroke="url(#a)" stroke-width="10" stroke-linecap="round"/><path d="M24 20h52M24 80h52" stroke="#127e9c" stroke-width="9" stroke-linecap="round"/>'
M["games"] = defs(grad("a", "#57d16b", "#1d7f3c")) + \
    '<path d="M32 28h36c14 0 20 15 21 32 1 11-4 18-12 17-8-1-10-12-18-12H41c-8 0-10 11-18 12-8 1-13-6-12-17 1-17 7-32 21-32Z" fill="url(#a)"/><path d="M33 40v18M24 49h18" stroke="#ffffff" stroke-width="7" stroke-linecap="round"/><circle cx="63" cy="55" r="6" fill="#ffd45e"/><circle cx="74" cy="42" r="6" fill="#ffffff"/>'
M["rewards"] = '<defs><linearGradient id="a" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="#4a3aa8"/><stop offset="1" stop-color="#1b1446"/></linearGradient><linearGradient id="b" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="#fff3bf"/><stop offset=".45" stop-color="#f2c94c"/><stop offset="1" stop-color="#b5801a"/></linearGradient></defs><circle cx="50" cy="50" r="50" fill="url(#a)"/><circle cx="50" cy="50" r="44" fill="none" stroke="#f2c94c" stroke-opacity=".55" stroke-width="2.5"/><path fill="url(#b)" d="M76 18C58 19 42 28 34 41C28 51 27 61 30 68L37 60C36 68 37 70 37 70C43 72 52 69 58 62L50 61C60 58 66 52 69 45L61 45C71 39 76 30 76 18Z"/><path fill="none" stroke="#7a560c" stroke-width="2.4" stroke-linecap="round" d="M27 80C37 62 52 44 70 26"/><path fill="#fff6cf" d="M24 26l2.6 7 7 2.600-7 2.600-2.600 7-2.600-7-7-2.600 7-2.600Z"/>'
M["videos"] = defs(grad("a", "#8f7cf5", "#4a37ad")) + \
    '<rect x="17" y="40" width="66" height="42" rx="12" fill="url(#a)"/><path d="m16 27 62-13 4 16-62 13Z" fill="#a797ff"/><path d="m30 25 11 13M50 21l11 13" stroke="#ffffff" stroke-width="6"/><path d="M43 49v24l21-12Z" fill="#ffffff"/>'
M["learn"] = defs(grad("a", "#5b93f0", "#1f4fb0"), grad("b", "#a9c8ff", "#6f9ff0")) + \
    '<path d="M50 30c-10-9-24-10-35-7v52c11-3 25-1 35 7Z" fill="url(#a)"/><path d="M50 30c10-9 24-10 35-7v52c-11-3-25-1-35 7Z" fill="url(#b)"/>'
M["program"] = defs(grad("a", "#6aa5ff", "#2b66d9"), grad("b", "#ff8073", "#dd3b35"), grad("c", "#ffc755", "#ee8d0c"), grad("d", "#55c96b", "#1f8a3c")) + \
    '<rect x="21" y="21" width="27" height="27" rx="9" fill="url(#a)"/><circle cx="65.500" cy="34.500" r="13.500" fill="url(#b)"/><circle cx="34.500" cy="65.500" r="13.500" fill="url(#c)"/><rect x="52" y="52" width="27" height="27" rx="9" fill="url(#d)"/>'

PACKAGES = {
    "apps/english/icon.svg": defs(grad("a", "#f4719a", "#c0285c")) +
        '<path d="M14 30a13 13 0 0 1 13-13h46a13 13 0 0 1 13 13v27a13 13 0 0 1-13 13H50L30 86V70h-3a13 13 0 0 1-13-13Z" fill="url(#a)"/><path d="M30 57 42 29h7l12 28h-8l-2-5.500H39.500L37.500 57Zm11.500-11.500h7.500L45.500 36Z" fill="#ffffff"/><path d="M65 37h11M65 49h11" stroke="#ffd4e0" stroke-width="5.500" stroke-linecap="round"/>',
    "apps/arabic/icon.svg": defs(grad("a", "#35b98c", "#0f6b4c")) +
        '<rect x="15" y="15" width="70" height="70" rx="22" fill="url(#a)"/><path d="M64 34c-7-9-24-8-25 3-1 9 10 11 23 9-15 3-30 11-30 24 0 10 11 13 22 13 6 0 12-1 16-4" transform="translate(0 -7)" fill="none" stroke="#ffffff" stroke-width="8" stroke-linecap="round" stroke-linejoin="round"/>',
    "apps/typing/icon.svg": defs(grad("a", "#7288e8", "#31449e")) +
        '<rect x="11" y="24" width="78" height="54" rx="15" fill="url(#a)"/><g fill="#ffffff"><rect x="21" y="34" width="11" height="10" rx="3"/><rect x="37" y="34" width="11" height="10" rx="3"/><rect x="53" y="34" width="11" height="10" rx="3"/><rect x="69" y="34" width="10" height="10" rx="3"/><rect x="28" y="49" width="11" height="10" rx="3"/><rect x="44" y="49" width="11" height="10" rx="3"/><rect x="60" y="49" width="11" height="10" rx="3"/></g><rect x="29" y="64" width="42" height="7" rx="3.500" fill="#ffd166"/>',
    "apps/games/puzzles/icon.svg": defs(grad("a", "#ffc15c", "#e8861a"), grad("b", "#7aa8ff", "#3a6ad6"), grad("c", "#4fd0a3", "#178a68"), grad("d", "#de8ae6", "#9c3fb0")) +
        '<rect x="16" y="16" width="32" height="32" rx="10" fill="url(#a)"/><rect x="52" y="16" width="32" height="32" rx="10" fill="url(#b)"/><rect x="16" y="52" width="32" height="32" rx="10" fill="url(#c)"/><rect x="52" y="52" width="32" height="32" rx="10" fill="url(#d)"/><circle cx="32" cy="32" r="8" fill="#ffffff"/><path d="m60 32 6 6 11-12" fill="none" stroke="#ffffff" stroke-width="6" stroke-linecap="round" stroke-linejoin="round"/><path d="M24 74l8-12 8 12Z" fill="#ffffff"/><circle cx="68" cy="68" r="8" fill="none" stroke="#ffffff" stroke-width="5.500"/>',
}
# the notes pencil sits over the page
M["notes"] = M["notes"].replace(' opacity=".0"', '')

out = ["// Made by tools/make_marks.py: Feather's own app icons, drawn on a 100-unit square inside a white circle.",
       "#pragma once", "#include <QString>", "", "static QString appMark(const QString &id) {"]
for k, v in M.items():
    if k != "program":
        out.append('    if (id == "%s") return R"SVG(%s)SVG";' % (k, v))
out += ['    // any other program', '    return R"SVG(%s)SVG";' % M["program"], "}"]
open(ROOT + "/src/apps_art.hpp", "w").write("\n".join(out) + "\n")
for path, body in PACKAGES.items():
    open(ROOT + "/" + path, "w").write('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 100 100">%s</svg>\n' % body)

# the same icons for the parent dashboard, each drawn as its own picture so their gradients never mix
import json
web = dict(M)
web.update({p.split("/")[-2]: b for p, b in PACKAGES.items()})
open(ROOT + "/web/marks.js", "w").write("// Made by tools/make_marks.py: the laptop's own app icons.\nconst APP_MARKS = " + json.dumps(web, separators=(",", ":")) + ";\n")

# a sheet to look at: python3 tools/make_marks.py sheet.svg
import sys
if len(sys.argv) > 1:
    items = [(k, v) for k, v in M.items()] + [(p.split("/")[-2], b) for p, b in PACKAGES.items()]
    cols = 8
    rows = (len(items) + cols - 1) // cols
    s = ['<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d"><rect width="100%%" height="100%%" fill="#1a1140"/>' % (cols * 130, rows * 205)]
    for i, (k, v) in enumerate(items):
        x, y = (i % cols) * 130, (i // cols) * 205
        for n in "abcd":
            v = v.replace('id="%s"' % n, 'id="%s%d"' % (n, i)).replace("url(#%s)" % n, "url(#%s%d)" % (n, i))
        s.append('<g transform="translate(%d %d)"><circle cx="50" cy="50" r="50" fill="#fff"/>%s</g>' % (x + 15, y + 10, v))
        s.append('<g transform="translate(%d %d) scale(.44)"><circle cx="50" cy="50" r="50" fill="#fff"/>%s</g>' % (x + 43, y + 120, v))
        s.append('<text x="%d" y="%d" fill="#cfc5f5" font-size="13" text-anchor="middle" font-family="sans-serif">%s</text>' % (x + 65, y + 185, k))
    open(sys.argv[1], "w").write("".join(s) + "</svg>")
