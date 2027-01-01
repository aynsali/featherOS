#!/usr/bin/env python3
"""design/tokens.json -> qml/Reward.qml and web/tokens.css, after checking every colour pair can be read.

    python3 -I tools/make_tokens.py          check and write
    python3 -I tools/make_tokens.py --check  check only, and fail if a written file is out of date
"""
import json, math, os, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
T = json.load(open(os.path.join(ROOT, "design", "tokens.json")))
WALLS = {"dusk": (289, 1.0), "forest": (165, 0.7), "alpine": (255, 0.85), "meadow": (100, 0.6), "dunes": (48, 0.65)}  # as qml/Theme.qml
SURFACES = {"dark": [(0.228, 0.083), (0.303, 0.097), (0.362, 0.104)], "light": [(0.958, 0.020), (0.992, 0.006), (0.925, 0.035)]}


def oklch(L, C, H):
    h = math.radians(H)
    for _ in range(12):
        a, b = C * math.cos(h), C * math.sin(h)
        l = (L + 0.3963377774 * a + 0.2158037573 * b) ** 3
        m = (L - 0.1055613458 * a - 0.0638541728 * b) ** 3
        s = (L - 0.0894841775 * a - 1.2914855480 * b) ** 3
        rgb = (4.0767416621 * l - 3.3077115913 * m + 0.2309699292 * s,
               -1.2684380046 * l + 2.6097574011 * m - 0.3413193965 * s,
               -0.0041960863 * l - 0.7034186147 * m + 1.7076147010 * s)
        if all(-0.001 <= x <= 1.001 for x in rgb):
            break
        C *= 0.86
    return tuple(min(1.0, max(0.0, x)) for x in rgb)  # linear light


def linear(hexcolour):
    out = []
    for i in (1, 3, 5):
        v = int(hexcolour[i:i + 2], 16) / 255
        out.append(v / 12.92 if v <= 0.04045 else ((v + 0.055) / 1.055) ** 2.4)
    return tuple(out)


def luminance(c):
    return 0.2126 * c[0] + 0.7152 * c[1] + 0.0722 * c[2]


def contrast(a, b):
    x, y = sorted((luminance(a), luminance(b)), reverse=True)
    return (x + 0.05) / (y + 0.05)


def check():
    faults, worst = [], {}
    for name, m in T["meanings"].items():
        for mode in ("dark", "light"):
            c = m[mode]
            pairs = [("words on the fill", contrast(linear(c["onFill"]), linear(c["fill"])), 4.5),
                     ("words on the tinted card", contrast(linear(c["onTint"]), linear(c["tint"])), 4.5),
                     ("bar on the tinted card", contrast(linear(c["bar"]), linear(c["tint"])), 3.0)]
            for wall, (hue, rich) in WALLS.items():
                for i, (L, C) in enumerate(SURFACES[mode]):
                    surface = oklch(L, C * rich, hue)
                    pairs.append(("bar on %s surface %d" % (wall, i + 1), contrast(linear(c["bar"]), surface), 3.0))
                    edge = max(contrast(linear(c["line"]), surface), contrast(linear(c["fill"]), surface))
                    pairs.append(("button edge on %s surface %d" % (wall, i + 1), edge, 3.0))
            for base, v in T["bases"].items():
                for level in ("bg", "card", "raised"):
                    surface = linear(v[mode][level])
                    pairs.append(("bar on %s base %s" % (base, level), contrast(linear(c["bar"]), surface), 3.0))
            for what, got, need in pairs:
                key = (name, mode, what.split(" on ")[0])
                worst[key] = min(worst.get(key, 99), got)
                if got < need:
                    faults.append("%s, %s: %s is %.2f, needs %.1f" % (name, mode, what, got, need))
    for base, v in T["bases"].items():
        for mode in ("dark", "light"):
            for level in ("bg", "card", "raised"):
                for ink in ("text", "text2"):
                    got = contrast(linear(v[mode][ink]), linear(v[mode][level]))
                    worst[(base, mode, ink)] = min(worst.get((base, mode, ink), 99), got)
                    if got < 4.5:
                        faults.append("%s base, %s: %s on %s is %.2f, needs 4.5" % (base, mode, ink, level, got))
    return faults, worst


def qml():
    def obj(d):
        return "({" + ", ".join("%s: %s" % (k, json.dumps(v)) for k, v in d.items()) + "})"

    out = ["// Written by tools/make_tokens.py from design/tokens.json. Change that file, not this one.",
           "pragma Singleton", "import QtQuick", "import \".\"", "", "QtObject {",
           "    property bool calm: typeof S !== \"undefined\" && !!S && !!S.calm   // reduced motion: also the lighter set for slow laptops",
           "    readonly property bool light: Theme.light"]
    for name, m in T["meanings"].items():
        out.append("    readonly property var %s: light ? %s : %s" % (name, obj(dict(m["light"], icon=m["icon"], says=m["says"])), obj(dict(m["dark"], icon=m["icon"], says=m["says"]))))
    out.append("    readonly property var meanings: [%s]" % ", ".join('"%s"' % n for n in T["meanings"]))
    out.append("    function of(name) { return this[name] || coin }")
    out.append("    readonly property var material: %s" % obj({k: v for k, v in T["materials"].items()}))
    for group in ("shape", "size", "type", "progress", "elevation"):
        out.append("    readonly property var %s: %s" % ("text" if group == "type" else group, obj(T[group])))
    out.append("    // which surfaces learning and games use; Settings changes it")
    out.append("    property string base: typeof S !== \"undefined\" && S && S.play_theme && bases[S.play_theme] ? S.play_theme : \"%s\"" % T["base"])
    out.append("    readonly property var bases: ({%s})" % ", ".join("%s: {name: %s, says: %s, dark: %s, light: %s}" % (k, json.dumps(v["name"]), json.dumps(v["says"]), obj(v["dark"]), obj(v["light"])) for k, v in T["bases"].items()))
    out.append("    readonly property var surface: light ? bases[base].light : bases[base].dark")
    out.append("    readonly property var motion: calm ? %s : %s" % (obj(T["motion"]["reduced"]), obj(T["motion"]["full"])))
    out.append("}")
    return "\n".join(out) + "\n"


def css():
    def block(mode):
        return "".join("--rw-%s-%s:%s;" % (n, "on-fill" if k == "onFill" else "on-tint" if k == "onTint" else k, v)
                       for n, m in T["meanings"].items() for k, v in m[mode].items())

    play = lambda mode: "".join("--play-%s:%s;" % (k, v) for k, v in T["bases"][T["base"]][mode].items())
    shape = "".join("--rw-radius-%s:%dpx;" % (k, v) for k, v in T["shape"].items())
    material = "".join("--rw-%s-%s:%s;" % (n, k, v) for n, m in T["materials"].items() for k, v in m.items() if k != "says")
    motion = T["motion"]
    return ("/* Written by tools/make_tokens.py from design/tokens.json. Change that file, not this one. */\n"
            ":root{%s%s%s%s--rw-press:%dms;--rw-fill:%dms;--rw-earn:%dms}\n"
            ":root[data-theme=light]{%s%s}\n"
            "@media (prefers-reduced-motion:reduce){:root{--rw-press:%dms;--rw-fill:%dms;--rw-earn:%dms}}\n") % (
        block("dark"), play("dark"), material, shape, motion["full"]["press"], motion["full"]["fill"], motion["full"]["earn"], block("light"), play("light"),
        motion["reduced"]["press"], motion["reduced"]["fill"], motion["reduced"]["earn"])


def main():
    faults, worst = check()
    if faults:
        print("\n".join(faults[:40]))
        print("%d colour pairs cannot be read well enough." % len(faults))
        return 1
    files = {os.path.join(ROOT, "qml", "Reward.qml"): qml(), os.path.join(ROOT, "web", "tokens.css"): css()}
    only = "--check" in sys.argv
    for path, text in files.items():
        old = open(path).read() if os.path.exists(path) else ""
        if only and old != text:
            print("%s is out of date: run tools/make_tokens.py" % path)
            return 1
        if not only:
            open(path, "w").write(text)
    low = min(worst.values())
    print("Every pair passes (%d meanings, light and dark, five wallpapers). Lowest contrast %.2f." % (len(T["meanings"]), low))
    return 0


sys.exit(main())
