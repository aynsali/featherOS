"""Draws every picture of the Puzzles app as SVG and turns them into PNG.
   python3 -I tools/make_puzzle_art.py apps/games/puzzles/art design/puzzles     (needs rsvg-convert)
The child's laptop only gets the PNGs: they need no extra Qt part and cost nothing to draw."""
import math, os, random, subprocess, sys

OUT = sys.argv[1]
SRC = sys.argv[2] if len(sys.argv) > 2 else os.path.join(OUT, "source")
os.makedirs(SRC, exist_ok=True)

def grad(i, stops, x1=0, y1=0, x2=0, y2=1, kind="linear", extra=""):
    s = "".join('<stop offset="%s" stop-color="%s"%s/>' % (o, c, (' stop-opacity="%s"' % a[0]) if a else "") for o, c, *a in stops)
    if kind == "radial": return '<radialGradient id="%s" %s>%s</radialGradient>' % (i, extra, s)
    return '<linearGradient id="%s" x1="%s" y1="%s" x2="%s" y2="%s" %s>%s</linearGradient>' % (i, x1, y1, x2, y2, extra, s)
def f(v): return ("%.2f" % v).rstrip("0").rstrip(".")
def path(d, fill="none", **k): return '<path d="%s" fill="%s"%s/>' % (d, fill, "".join(' %s="%s"' % (a.replace("_", "-"), v) for a, v in k.items()))
def circle(x, y, r, fill, **k): return '<circle cx="%s" cy="%s" r="%s" fill="%s"%s/>' % (f(x), f(y), f(r), fill, "".join(' %s="%s"' % (a.replace("_", "-"), v) for a, v in k.items()))
def ellipse(x, y, rx, ry, fill, **k): return '<ellipse cx="%s" cy="%s" rx="%s" ry="%s" fill="%s"%s/>' % (f(x), f(y), f(rx), f(ry), fill, "".join(' %s="%s"' % (a.replace("_", "-"), v) for a, v in k.items()))
def group(body, t, **k): return '<g transform="%s"%s>%s</g>' % (t, "".join(' %s="%s"' % (a.replace("_", "-"), v) for a, v in k.items()), body)

# ---------- an egg: pale blue, as a hoopoe's, with a few freckles ----------
EGG = "M0 -27C11.5 -27 20 -9 20 4C20 17 11.500 25 0 25C-11.500 25 -20 17 -20 4C-20 -9 -11.500 -27 0 -27Z"
def egg_defs(p=""):
    return grad(p + "eg", [(0, "#f2fdff"), (.42, "#aee6f2"), (.8, "#5bbdd6"), (1, "#3a97b8")], kind="radial", extra='cx=".36" cy=".26" r=".86"')
FRECKLES = [(-8, -9, 1.9), (3, -15, 1.5), (9, -5, 2.1), (-12, 3, 1.6), (1, -2, 1.5), (13, 6, 1.5), (-4, 8, 2), (7, 9, 1.6), (-9, 14, 1.4)]
def egg(p="", freckles=True):
    s = path(EGG, "url(#%seg)" % p)
    if freckles: s += "".join(ellipse(x, y, r, r * .8, "#2c7f9c", fill_opacity=".55", transform="rotate(%d %s %s)" % (x * 9, x, y)) for x, y, r in FRECKLES)
    return s + path("M-12.500 -7C-11 -14 -7.500 -19.500 -3.500 -21.500", stroke="#ffffff", stroke_width="3.6", stroke_linecap="round", stroke_opacity=".85")

# ---------- a woven nest ----------
def nest_defs(p=""):
    return (grad(p + "nb", [(0, "#a86f3a"), (.55, "#7d4b24"), (1, "#4f2c14")]) + grad(p + "ni", [(0, "#2e1809"), (1, "#5d3718")]))
def nest_back(p="", w=38):
    return ellipse(0, 0, w, 10.5, "url(#%sni)" % p) + path("M%s -1C%s -12 %s -12 %s -1" % (f(-w), f(-w * .6), f(w * .6), f(w)), stroke="#8a5729", stroke_width="5", stroke_linecap="round")
def nest_front(p="", w=38, seed=5, fine=True):
    r = random.Random(seed)
    s = path("M%s -1C%s 9 %s 9 %s -1C%s 20 %s 33 0 33C%s 33 %s 20 %s -1Z" % (f(-w), f(-w * .55), f(w * .55), f(w), f(w * .98), f(w * .55), f(-w * .55), f(-w * .98), f(-w)), "url(#%snb)" % p)
    tones = ["#d9a45f", "#b67b40", "#8f5a2b", "#c68f4c", "#6d4120", "#e3b573"]
    rows = [(1.5, 1.0, 8.5), (7.5, .96, 9), (13.5, .88, 9), (19.500, .76, 8.5), (25, .58, 7)] if fine else [(3, .98, 8.5), (12, .9, 9), (21, .72, 8)]
    for n, (y, k, dip) in enumerate(rows):
        half = w * k
        for part in range(3):
            a = -half + part * half * .62 + r.uniform(-3, 2); b = min(half + r.uniform(0, 3), a + half * r.uniform(.72, .95))
            def at(x): u = x / half; return y + dip * (1 - u * u) - 2
            j = r.uniform(-1.6, 1.6)
            s += path("M%s %sQ%s %s %s %s" % (f(a), f(at(max(-half, a)) + j), f((a + b) / 2), f(at((a + b) / 2) + dip * .32 + j), f(b), f(at(min(half, b)) - j)),
                      stroke=tones[(n * 2 + part * 3 + r.randrange(2)) % 6], stroke_width="4.2" if fine else "6", stroke_linecap="round")
    return s
def twig_ends(w=38):
    return (path("M%s 3L%s -6" % (f(-w + 3), f(-w - 7)), stroke="#8f5a2b", stroke_width="3.6", stroke_linecap="round") +
            path("M%s 5L%s -3" % (f(w - 3), f(w + 7)), stroke="#b67b40", stroke_width="3.6", stroke_linecap="round") +
            path("M%s 12L%s 10" % (f(w - 6), f(w + 4)), stroke="#6d4120", stroke_width="3", stroke_linecap="round"))
def leaf(x, y, a, k=1, c="#4caf6a", d="#2c7a46"):
    return group(path("M0 0C4 -9 14 -12 24 -7C19 3 9 7 0 0Z", c) + path("M1 -.3C8 -4 15 -6 22 -6.500", stroke=d, stroke_width="1.6", stroke_linecap="round"), "translate(%s %s) rotate(%s) scale(%s)" % (x, y, a, k))

# ---------- sun and moon ----------
def sky_defs(p=""):
    return (grad(p + "su", [(0, "#fff1a8"), (.5, "#ffc93c"), (1, "#f58a1f")], kind="radial", extra='cx=".38" cy=".32" r=".8"') +
            grad(p + "ra", [(0, "#ffb02e"), (1, "#f07818")]) +
            grad(p + "mo", [(0, "#8fb6ff"), (.5, "#4a7be8"), (1, "#2a47a8")], 0, 0, 1, 1))
def sun(r=15, rays=8, p="", ray=(1.32, 1.72, 4.6), face=False):
    s = ""
    for i in range(rays):
        a = i * 2 * math.pi / rays
        s += path("M%s %sL%s %s" % (f(math.cos(a) * r * ray[0]), f(math.sin(a) * r * ray[0]), f(math.cos(a) * r * ray[1]), f(math.sin(a) * r * ray[1])), stroke="#ffae2e" if i % 2 else "#f58d20", stroke_width=ray[2], stroke_linecap="round")
    return s + circle(0, 0, r, "url(#%ssu)" % p) + path("M%s %sA%s %s 0 0 1 %s %s" % (f(-r * .62), f(-r * .2), f(r * .66), f(r * .66), f(-r * .1), f(-r * .66)), stroke="#ffffff", stroke_opacity=".8", stroke_width=f(r * .17), stroke_linecap="round")
def crescent(R=38, r=29, dx=15, dy=-7):
    """A moon: the circle R with the circle r, moved by dx and dy, taken out of it."""
    d = math.hypot(dx, dy); a = (R * R - r * r + d * d) / (2 * d); h = math.sqrt(R * R - a * a)
    ux, uy = dx / d, dy / d
    x1, y1, x2, y2 = a * ux - h * uy, a * uy + h * ux, a * ux + h * uy, a * uy - h * ux
    return "M%s %sA%s %s 0 1 1 %s %sA%s %s 0 %d 0 %s %sZ" % (f(x1), f(y1), R, R, f(x2), f(y2), r, r, 1 if a < d else 0, f(x1), f(y1))
def star(x, y, r, fill="#ffffff", **k):
    return path("M%s %sQ%s %s %s %sQ%s %s %s %sQ%s %s %s %sQ%s %s %s %sZ" % tuple(f(v) for v in (x, y - r, x + r * .18, y - r * .18, x + r, y, x + r * .18, y + r * .18, x, y + r, x - r * .18, y + r * .18, x - r, y, x - r * .18, y - r * .18, x, y - r)), fill, **k)

# ---------- the hoopoe from above, flying up ----------
def bird_defs(p=""):
    return (grad(p + "bo", [(0, "#ffb46b"), (.6, "#f08a3c"), (1, "#c9602a")]) + grad(p + "wi", [(0, "#3a4658"), (1, "#1c2430")]))
WING = "M3 -7C12 -19 27 -26 42 -22C46 -21 46.500 -17 44 -14.500C45 -12 43.500 -8.500 40.500 -7.500C40.500 -4.500 38 -1.500 34.500 -1.200C33.500 2 30.500 4.200 27 3.800C25 7 21.500 8.500 18 7.300C14 10 8 10 3 8Z"
def wing(p, spread=1.0, side=1, bars=True):
    """One wing from the shoulder out, with two white bands and feather ends. spread < 1: raised, for the beat."""
    s = path(WING, "url(#%swi)" % p)
    if bars:
        s += path("M31.500 -23.300C34.500 -16 32.500 -7 26.500 3.900", stroke="#ffffff", stroke_width="5", stroke_linecap="butt")
        s += path("M19.500 -19.300C22.500 -12 20.500 -2 14.500 8.700", stroke="#ffffff", stroke_width="5", stroke_linecap="butt")
    s += path("M2 -8C7 -14 11 -16.500 14.500 -17.600C15.500 -10 11 -2 3 5Z", "#e27d36")
    return group(s, "scale(%s 1)" % f(side * spread))
def bird(p="", spread=1.0, bars=True):
    tail = (path("M-4 10L-11 32C-6 35.500 6 35.500 11 32L4 10Z", "#232c39") +
            path("M-8.600 24.500L-10.100 29.200C-5 32 5 32 10.100 29.200L8.600 24.500C4 26.500 -4 26.500 -8.600 24.500Z", "#ffffff"))
    # the crown: five feathers lying back from the forehead, each with a dark end
    crest = ""
    for turn, length in ((-46, 13), (46, 13), (-24, 15.5), (24, 15.5), (0, 17)):
        crest += group(path("M0 0C2.600 3 2.900 %s 0 %sC-2.900 %s -2.600 3 0 0Z" % (f(length * .7), f(length), f(length * .7)), "#ffd09a", stroke="#d9702c", stroke_width=".7") +
                       path("M-1.800 %sC-1.300 %s -.6 %s 0 %sC.6 %s 1.300 %s 1.800 %sZ" % tuple(f(length * v) for v in (.8, .9, .97, 1, .97, .9, .8)), "#232c39", stroke="#232c39", stroke_width=".8", stroke_linejoin="round"),
                       "translate(0 -15) rotate(%d)" % turn)
    body = path("M0 -24C5.500 -24 8 -17 8 -8C8 4 5.500 14 0 17C-5.500 14 -8 4 -8 -8C-8 -17 -5.500 -24 0 -24Z", "url(#%sbo)" % p)
    beak = path("M-2.200 -23L0 -38L2.200 -23Z", "#2b3442")
    eyes = circle(-4.3, -17.5, 1.6, "#1c2430") + circle(4.3, -17.5, 1.6, "#1c2430")
    return tail + wing(p, spread, 1, bars) + wing(p, spread, -1, bars) + beak + body + crest + eyes

def save(name, w, h, defs, body, sizes, keep=True):
    svg = '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 %s %s"><defs>%s</defs>%s</svg>' % (w, h, defs, body)
    file = os.path.join(SRC, name + ".svg")
    open(file, "w").write(svg)
    for px in sizes:
        out = os.path.join(OUT, name + ("-%d" % px if len(sizes) > 1 else "") + ".png")
        subprocess.run(["rsvg-convert", "-w", str(px), file, "-o", out], check=True)

# ---------- the three logos ----------
save("logo-nests", 100, 100, egg_defs() + nest_defs(),
     group(nest_back("", 37), "translate(50 55)") + group(egg(), "translate(50 41) rotate(7) scale(1.14)") + group(twig_ends(37) + nest_front("", 37), "translate(50 56)") +
     leaf(22, 74, 150, .8) + leaf(24, 78, 105, .62, "#6cc784", "#2c7a46"), [512])
save("logo-daynight", 100, 100, sky_defs(),
     group(path(crescent(38, 30, 20, -11), "url(#mo)") + circle(-25, 4, 4.4, "#2f52b8", fill_opacity=".45") + circle(-15, 21, 5.8, "#2f52b8", fill_opacity=".45") + circle(5, 29, 3.4, "#2f52b8", fill_opacity=".45") +
           path("M-31 -6A32 32 0 0 1 -15 -28", stroke="#ffffff", stroke_opacity=".5", stroke_width="4", stroke_linecap="round"), "translate(46 53)") +
     group(sun(16, 8, "", (1.4, 1.74, 5)), "translate(65 41)"), [512])
RIB = "M21 82C43 92 60 79 48 64C37 51 17 50 24 33C27 24 38 21 50 27"
save("logo-flight", 100, 100, bird_defs() + grad("ri", [(0, "#4fdcab"), (1, "#119a76")], 0, 1, 1, 0),
     path(RIB, stroke="url(#ri)", stroke_width="11", stroke_linecap="round", stroke_linejoin="round") +
     circle(21, 81, 10.5, "#0b6b54") + circle(21, 81, 4.6, "#ffffff") +
     group(bird("", 1.0), "translate(62 42) rotate(48) scale(.76)"), [512])

# ---------- pieces on the boards (100 x 100, shown at about 60 to 150 px) ----------
PX = [176]
def nested(what, front=""):   # something sitting in the nest of a square
    return (ellipse(50, 84, 33, 6, "#1a0f06", fill_opacity=".22") + group(nest_back("", 36), "translate(50 60)") + what +
            group(nest_front("", 36, 9, False), "translate(50 60)") + front)
save("egg", 100, 100, egg_defs() + nest_defs(), nested(group(egg(), "translate(50 43) rotate(5) scale(1.22)")), PX)
CRACK = "M-19.500 -2L-12 -7L-7 1L-1 -7L5 2L11 -5L19.500 1"
save("egg-cracked", 100, 100, egg_defs() + nest_defs(), nested(group(egg("", False) + path(CRACK, stroke="#155a73", stroke_width="3.4", stroke_linejoin="round", stroke_linecap="round") +
     path("M-7 1L-10 7M5 2L8 9M-1 -7L1 -13", stroke="#155a73", stroke_width="2.4", stroke_linecap="round"), "translate(50 43) rotate(5) scale(1.22)")), PX)
def chick():
    crest = "".join(group(path("M0 2C3.500 -3 3.600 -11 0 -17C-3.600 -11 -3.500 -3 0 2Z", "#ffb569", stroke="#c9602a", stroke_width=".8") + path("M-2 -12.500L0 -17.500L2 -12.500Z", "#232c39", stroke="#232c39", stroke_width="1", stroke_linejoin="round"),
                          "translate(%s -17) rotate(%d)" % (x, a)) for x, a in ((-5, -34), (5, 34), (-2.500, -14), (2.500, 14), (0, 0)))
    return (crest + circle(0, -3, 17.5, "url(#bo)") + ellipse(0, 4, 10.500, 7, "#ffd7ab") +
            circle(-7, -5, 3.300, "#1c2430") + circle(7, -5, 3.300, "#1c2430") + circle(-5.900, -6.200, 1.1, "#ffffff") + circle(8.100, -6.200, 1.1, "#ffffff") +
            path("M-3.400 -.5L0 9.500L3.400 -.5Q0 -2.600 -3.400 -.5Z", "#37414f") + circle(-11.500, 2, 2.400, "#f2703d", fill_opacity=".55") + circle(11.500, 2, 2.400, "#f2703d", fill_opacity=".55"))
SHELL = "M-20 1L-13 -5L-7 2L-1 -5L6 2L12 -4L20 1C20 15 11.500 24 0 24C-11.500 24 -20 15 -20 1Z"
save("chick", 100, 100, egg_defs() + nest_defs() + bird_defs(), nested(group(chick(), "translate(50 38) scale(1.12)") + group(path(SHELL, "url(#eg)"), "translate(50 46) scale(1.18)")), PX)
save("twigs", 100, 100, "", group(path("M-21 -17Q-2 -3 21 19", stroke="#4a3018", stroke_width="7.5", stroke_linecap="round") + path("M-20 -17.600Q-2 -4 20.300 17.800", stroke="#8a5c33", stroke_width="3.4", stroke_linecap="round") +
     path("M20 -19Q3 0 -19 19", stroke="#4a3018", stroke_width="7.5", stroke_linecap="round") + path("M19.300 -18.500Q2 0 -18.300 18", stroke="#a87443", stroke_width="3.4", stroke_linecap="round") +
     path("M11 -9L18 -7", stroke="#4a3018", stroke_width="4.5", stroke_linecap="round"), "translate(50 50) scale(.95)"), PX)
save("sun", 100, 100, sky_defs(), group(sun(18.500, 8, "", (1.42, 1.8, 6.4)), "translate(50 50)"), PX)
for name, top, low in (("day", "#4fb0f2", "#a3dcfa"), ("night", "#141d4d", "#33469a")):   # ready made: a gradient with round corners is not smoothed without OpenGL
    save("tile-" + name, 100, 100, grad("g", [(0, top), (1, low)]), '<rect width="100" height="100" rx="20" fill="url(#g)"/>', PX)
save("moon", 100, 100, grad("cm", [(0, "#fffbe3"), (.6, "#ffe49a"), (1, "#f0bd58")], 0, 0, 1, 1),
     group(path(crescent(29, 23.500, 15, -9), "url(#cm)") + circle(-17, 6, 3.200, "#e0aa4a", fill_opacity=".55") + circle(-8, 18, 4, "#e0aa4a", fill_opacity=".55"), "translate(46 54) rotate(-6)") + star(68, 34, 10.500, "#ffffff"), PX)
save("bird-1", 100, 100, bird_defs(), group(bird("", 1), "translate(50 52)"), PX)
save("bird-2", 100, 100, bird_defs(), group(bird("", .74), "translate(50 52)"), PX)
save("bird-3", 100, 100, bird_defs(), group(bird("", .5), "translate(50 52)"), PX)
PUFFS = [(9, 17, 6.5), (20, 14, 8.5), (34, 11.500, 10.500), (50, 13.500, 9.500), (66, 11, 10.800), (81, 14, 8.500), (91, 17, 6.200)]
def cloudbar(w, h, along):
    """A rain cloud lying on the edge between two squares: the line cannot pass there."""
    s = ""
    for dx, dy, c, grow in ((0, 1.6, "#2c3b52", 1.8), (0, 0, "#9fb2c9", 0), (-.4, -1.8, "#dbe5f0", -1.6), (-.8, -3.2, "#ffffff", -4.2)):
        for x, y, r in PUFFS:
            if r + grow <= 0: continue
            px, py = (x, y) if along else (y * 1.02, x)
            s += circle(px + dx, py + dy, r + grow, c)
        if grow > -2: s += ('<rect x="%s" y="%s" width="%s" height="%s" rx="6" fill="%s"/>' % (f(7 - grow), f(13 + dy), f(86 + 2 * grow), f(10 + grow), c)) if along else \
                           ('<rect x="%s" y="%s" width="%s" height="%s" rx="6" fill="%s"/>' % (f(9), f(7 - grow + dy), f(11 + grow), f(86 + 2 * grow), c))
    return s
save("cloud-h", 100, 30, "", cloudbar(100, 30, True), [176])
def puff(y, k, flip):
    """One small cloud; three of them stand in a row between two squares side by side."""
    parts = [(-9, 1.5, 5.6), (-1.5, -3.5, 7.6), (7.5, 0, 6.4)]
    s = ""
    for dy, c, grow in ((1.5, "#2c3b52", 1.6), (0, "#9fb2c9", 0), (-1.6, "#dbe5f0", -1.2), (-3, "#ffffff", -3)):
        for x, py, r in parts:
            s += circle(x * flip, py + dy, r + grow, c)
        if grow > -2: s += '<rect x="%s" y="%s" width="%s" height="%s" rx="4.500" fill="%s"/>' % (f(-14.500 - grow), f(-1 + dy), f(29 + 2 * grow), f(8.500 + grow), c)
    return group(s, "translate(19 %s) scale(%s)" % (y, k))
save("cloud-v", 38, 100, "", puff(17, 1, 1) + puff(50, 1.12, -1) + puff(83, 1, 1), [76])
save("lamp", 100, 100, grad("gl", [(0, "#fff6c4"), (.55, "#ffd34d"), (1, "#f5a524")], kind="radial", extra='cx=".4" cy=".34" r=".75"'),
     path("M50 8C29 8 15 23 15 42C15 55 22 62 29 70C32 74 33 77 33 81L67 81C67 77 68 74 71 70C78 62 85 55 85 42C85 23 71 8 50 8Z", "url(#gl)") +
     path("M38 48L45 56L50 47L55 56L62 48M45 56L46 80M55 56L54 80", stroke="#c97a12", stroke_width="4", stroke_linecap="round", stroke_linejoin="round") +
     path("M27 38C28 28 35 21 44 19", stroke="#ffffff", stroke_width="6", stroke_linecap="round", stroke_opacity=".9") +
     '<rect x="33" y="80" width="34" height="8" rx="4" fill="#6b7a90"/><rect x="36" y="89" width="28" height="7" rx="3.500" fill="#47546a"/>', [96])
def isle(seed):
    r = random.Random(seed); pts = [(math.cos(i * math.pi / 4) * (40 + r.uniform(-5, 4)), math.sin(i * math.pi / 4) * (37 + r.uniform(-5, 4))) for i in range(8)]
    def blob(k):
        q = [(50 + x * k, 51 + y * k) for x, y in pts]; m = [((q[i][0] + q[(i + 1) % 8][0]) / 2, (q[i][1] + q[(i + 1) % 8][1]) / 2) for i in range(8)]
        return "M%s %s" % (f(m[-1][0]), f(m[-1][1])) + "".join("Q%s %s %s %s" % (f(q[i][0]), f(q[i][1]), f(m[i][0]), f(m[i][1])) for i in range(8)) + "Z"
    return path(blob(1.17), "#ffffff", fill_opacity=".3") + path(blob(1.03), "#f3d79a") + path(blob(.84), "#5cc274") + path(blob(.8), "#6ed088", transform="translate(-1.500 -2.500)", fill_opacity=".55")
for k in (1, 2, 3): save("isle-%d" % k, 100, 100, "", isle(k * 7), PX)

# ---------- the large pictures of the list (330 x 200) ----------
def soft(c1, c2, a=".14"):   # the two large quiet circles that Feather's covers have
    return circle(60, 20, 120, "#ffffff", fill_opacity=a) + circle(300, 190, 110, c2, fill_opacity=".22")
def tile(x, y, s, c, a, inner=""):
    return group('<rect x="%s" y="%s" width="%s" height="%s" rx="%s" fill="#000000" fill-opacity=".16"/>' % (f(-s / 2), f(-s / 2 + 3), s, s, f(s * .24)) +
                 '<rect x="%s" y="%s" width="%s" height="%s" rx="%s" fill="%s"/>' % (f(-s / 2), f(-s / 2), s, s, f(s * .24), c) +
                 '<rect x="%s" y="%s" width="%s" height="%s" rx="%s" fill="#ffffff" fill-opacity=".22"/>' % (f(-s / 2 + 3), f(-s / 2 + 3), s - 6, f(s * .3), f(s * .16)) + inner, "translate(%s %s) rotate(%s)" % (x, y, a))
def frame(body, defs, name):
    save(name, 330, 200, defs + '<clipPath id="round"><rect width="330" height="200" rx="21"/></clipPath>', '<g clip-path="url(#round)">' + body + "</g>", [840])
branch = (path("M-10 176C50 158 90 168 150 160C210 152 260 168 345 140L345 158C270 184 214 168 152 178C96 187 50 176 -10 196Z", "url(#br)") +
          path("M238 160C256 150 268 134 276 116", stroke="#5b3417", stroke_width="7", stroke_linecap="round") + path("M70 169C58 160 46 146 42 132", stroke="#6b3f1e", stroke_width="6", stroke_linecap="round"))
frame('<rect width="330" height="200" fill="url(#bg)"/>' + soft("", "#7a2f10") +
      tile(58, 66, 40, "#8fd08a", -12, group(path("M-8 -7L8 8M8 -7L-8 8", stroke="#5b3a1e", stroke_width="4.500", stroke_linecap="round"), "")) +
      tile(272, 60, 44, "#7cc4ee", 10) + tile(104, 30, 26, "#f5a3a3", 14) + tile(226, 26, 22, "#ffe08a", -16) +
      branch + group(leaf(0, 0, -120, 1.1) + leaf(0, 0, -60, 1, "#6cc784"), "translate(276 118)") + leaf(42, 134, -130, 1, "#6cc784") + leaf(43, 132, -62, 1.1) + leaf(118, 164, 120, .9) + leaf(222, 162, 60, .9, "#6cc784") +
      ellipse(165, 166, 66, 9, "#2a1206", fill_opacity=".3") +
      group(nest_back("", 38), "translate(165 112) scale(1.62)") + group(egg(), "translate(165 84) rotate(7) scale(1.86)") + group(twig_ends(38) + nest_front("", 38), "translate(165 113) scale(1.62)"),
      egg_defs() + nest_defs() + grad("bg", [(0, "#ffc765"), (1, "#d9722e")], 0, 0, 1, 1) + grad("br", [(0, "#7d4b24"), (1, "#4a2912")]), "scene-nests")
stars = "".join(circle(x, y, r, "#ffffff", fill_opacity=o) for x, y, r, o in ((205, 34, 1.6, .9), (236, 70, 1.2, .7), (300, 30, 1.7, .9), (312, 84, 1.3, .7), (218, 108, 1.2, .6), (280, 128, 1.4, .7), (190, 74, 1.1, .6), (262, 22, 1.2, .7)))
def cloud(x, y, k, o=1, c="#ffffff"):
    return group(circle(-20, 2, 11, c) + circle(-4, -5, 15, c) + circle(14, 0, 12, c) + '<rect x="-31" y="1" width="57" height="12.500" rx="6.200" fill="%s"/>' % c, "translate(%s %s) scale(%s)" % (x, y, k), opacity=o)
frame('<rect width="330" height="200" fill="url(#day)"/>' + circle(60, 20, 120, "#ffffff", fill_opacity=".16") +
      path("M186 -5C150 40 196 90 160 205L335 205L335 -5Z", "url(#ngt)") + stars + star(296, 58, 8) + star(212, 52, 5.500) +
      cloud(52, 138, .9, .95) + cloud(142, 44, .55, .8) + cloud(262, 146, .9, .35, "#8fa6e8") +
      path("M-5 205L-5 176C40 156 96 160 165 178L165 205Z", "#3f9d6a") + path("M160 205C164 190 166 184 165 178C220 160 280 158 335 178L335 205Z", "#16204a") +
      group(sun(25, 12, "", (1.34, 1.66, 6)), "translate(92 84)") +
      group(path(crescent(36, 29, 18, -10), "url(#cm)") + circle(-22, 5, 4, "#e0aa4a", fill_opacity=".5") + circle(-12, 20, 5.400, "#e0aa4a", fill_opacity=".5"), "translate(244 94)") +
      group(circle(0, 0, 15, "#ffffff") + path("M-5.500 -5.500L5.500 5.500M5.500 -5.500L-5.500 5.500", stroke="#223066", stroke_width="4", stroke_linecap="round"), "translate(171 100)"),
      sky_defs() + grad("day", [(0, "#4aa8f0"), (1, "#a8e0fb")]) + grad("ngt", [(0, "#131c4b"), (1, "#2c3f8c")]) + grad("cm", [(0, "#fffbe3"), (.6, "#ffe49a"), (1, "#f0bd58")], 0, 0, 1, 1), "scene-daynight")
def island(x, y, k, a, n=""):
    return group(path("M-34 4C-38 -16 -16 -26 4 -23C26 -20 40 -6 34 10C28 25 4 26 -12 22C-26 19 -32 14 -34 4Z", "#ffffff", fill_opacity=".28", transform="scale(1.17)") + path("M-34 4C-38 -16 -16 -26 4 -23C26 -20 40 -6 34 10C28 25 4 26 -12 22C-26 19 -32 14 -34 4Z", "#f6dca0") +
                 path("M-25 2C-27 -11 -10 -18 5 -15.500C20 -13 29 -3 24 7C19 17 3 17 -8 14.500C-18 12 -24 9 -25 2Z", "#5cc274") + path("M-15 -2C-12 -10 2 -11 9 -7", stroke="#8fe0a0", stroke_width="4", stroke_linecap="round"), "translate(%s %s) rotate(%s) scale(%s)" % (x, y, a, k))
def stop(x, y, n, r=13):
    glyph = {1: "M-3 -3.500L1 -6.500L1 6.500", 2: "M-4 -3.400C-3.500 -7.600 4 -7.600 4 -3C4 0 -1 2.500 -4.200 6.300L4.500 6.300", 3: "M-4 -5.500C-1 -7.800 4 -6.600 3.800 -3.400C3.600 -1 1 -.3 -.8 -.3C1.500 -.3 4.500 .6 4.400 3.400C4.200 7 -1.500 7.600 -4.500 5"}[n]
    return circle(x, y + 2, r, "#000000", fill_opacity=".2") + circle(x, y, r, "#10312f") + group(path(glyph, stroke="#ffffff", stroke_width="2.8", stroke_linecap="round", stroke_linejoin="round"), "translate(%s %s)" % (x, y))
way = "M52 148C96 176 138 158 130 120C122 84 92 62 128 44C164 28 190 70 214 92"
waves = "".join(path("M%s %sq6 -5 12 0t12 0" % (x, y), stroke="#ffffff", stroke_opacity=".4", stroke_width="2.600", stroke_linecap="round") for x, y in ((186, 30), (28, 60), (172, 150), (286, 74), (96, 186), (210, 176), (58, 100)))
frame('<rect width="330" height="200" fill="url(#sea)"/>' + soft("", "#05434a") + waves + island(52, 150, .95, 8) + island(126, 48, .82, -14) + island(284, 158, 1.05, 20) +
      path(way, stroke="#0b5f5c", stroke_opacity=".35", stroke_width="15", stroke_linecap="round", transform="translate(0 4)") + path(way, stroke="#ffffff", stroke_width="13", stroke_linecap="round") + path(way, stroke="url(#tr)", stroke_width="7", stroke_linecap="round") +
      path("M240 116C256 130 268 140 282 152", stroke="#ffffff", stroke_width="4.500", stroke_linecap="round", stroke_dasharray="1 11") +
      stop(52, 148, 1) + stop(126, 46, 2) + stop(286, 158, 3) + group(bird("", 1), "translate(226 112) rotate(128) scale(1.28)", opacity=".16", style="filter:brightness(0)") + group(bird("", 1), "translate(218 96) rotate(128) scale(1.32)"),
      bird_defs() + grad("sea", [(0, "#3fd0c0"), (1, "#0f8f97")], 0, 0, 1, 1) + grad("tr", [(0, "#ffd25e"), (1, "#ff9a3d")], 0, 1, 1, 0), "scene-flight")

# ---------- the end screen: a star for XP, a stopwatch ----------
def spark(r1, r2, n=5, turn=-90):
    return "M" + "L".join("%s %s" % (f(math.cos(math.radians(turn + i * 180 / n)) * (r1 if i % 2 == 0 else r2)), f(math.sin(math.radians(turn + i * 180 / n)) * (r1 if i % 2 == 0 else r2))) for i in range(2 * n)) + "Z"
facets = "".join(path("M0 0L%s %sL%s %sZ" % tuple(f(v) for v in (math.cos(math.radians(-90 + i * 72)) * 38, math.sin(math.radians(-90 + i * 72)) * 38, math.cos(math.radians(-54 + i * 72)) * 19.5, math.sin(math.radians(-54 + i * 72)) * 19.5)), "#0b4fa8", fill_opacity=".28") for i in range(5))
save("star", 100, 100, grad("st", [(0, "#a9d4ff"), (.5, "#4da3ff"), (1, "#1d6fd6")], 0, 0, 1, 1),
     group(path(spark(38, 19.5), "#0f4c9c", stroke="#0f4c9c", stroke_width="13", stroke_linejoin="round", transform="translate(0 3)") + path(spark(38, 19.5), "url(#st)", stroke="url(#st)", stroke_width="11", stroke_linejoin="round") + facets +
           path("M-27 -7L-9 -10", stroke="#ffffff", stroke_width="5", stroke_linecap="round", stroke_opacity=".85"), "translate(50 53)"), [128])
save("watch", 100, 100, grad("wr", [(0, "#5fe3cf"), (1, "#128a77")], 0, 0, 1, 1) + grad("wf", [(0, "#ffffff"), (1, "#d3ebe6")]),
     '<rect x="42" y="5" width="16" height="12" rx="4" fill="#0c6456"/><rect x="45" y="14" width="10" height="10" fill="#0c6456"/>' + group('<rect x="-6" y="-4" width="12" height="9" rx="3.500" fill="#0c6456"/>', "translate(78 25) rotate(42)") +
     circle(50, 58, 38, "#0c6456") + circle(50, 56, 37, "url(#wr)") + circle(50, 56, 27.5, "url(#wf)") + path("M50 56L50 33A23 23 0 0 1 69.900 67.500Z", "#2fc7b0", fill_opacity=".45") +
     "".join(path("M50 33.500L50 37.500", stroke="#0c6456", stroke_width="2.600", stroke_linecap="round", transform="rotate(%d 50 56)" % (a * 30)) for a in range(12)) +
     path("M50 56L50 40M50 56L62 63", stroke="#163a35", stroke_width="4.500", stroke_linecap="round") + circle(50, 56, 4, "#163a35"), [128])
rays = "".join(path("M150 150L%s %sL%s %sZ" % tuple(f(v) for v in (150 + 148 * math.cos(math.radians(a - 6)), 150 + 148 * math.sin(math.radians(a - 6)), 150 + 148 * math.cos(math.radians(a + 6)), 150 + 148 * math.sin(math.radians(a + 6)))), "url(#ry)") for a in range(0, 360, 30))
save("rays", 300, 300, grad("ry", [(0, "#ffcf4d", .0), (.35, "#ffcf4d", .55), (1, "#ffcf4d", 0)], kind="radial", extra='gradientUnits="userSpaceOnUse" cx="150" cy="150" r="148"'), rays, [480])
