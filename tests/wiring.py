"""Every request a screen sends must be one the desktop passes on, and every request the dashboard
sends must be one the rules service knows. A missing name only shows as "Unknown request." to the user.
Run:  python3 tests/wiring.py"""
import glob, os, re, sys
os.chdir(os.path.dirname(os.path.dirname(os.path.realpath(__file__))))
shell, daemon = open("src/shell.cpp").read(), open("src/featherd.cpp").read()
ops = set(re.findall(r'"([a-z_]+)"', re.search(r'static const QStringList daemonOps = \{(.*?)\};', shell, re.S).group(1)))
bad = 0
for f in glob.glob("qml/*.qml") + glob.glob("apps/**/*.qml", recursive=True):
    for call in re.finditer(r'(?:Theme\.act|sh\.call)\(\s*("[^"]+"(?:\s*:\s*"[^"]+")?|[^,()]*\?\s*"[^"]+"\s*:\s*"[^"]+")', open(f).read()):
        names = call.group(1).split("?")[-1]   # in  kind === "x" ? "a" : "b"  only a and b are requests
        for name in re.findall(r'"([a-z_.]+)"', names):
            if name not in ops and not name.startswith("sys."): bad += 1; print("BAD", f, "sends", name)
exact = set(re.findall(r'op == "(sys\.[a-z_]+)"', shell))
prefixes = re.findall(r'op\.startsWith\("(sys\.[a-z_]+)"\)', shell)
for f in glob.glob("qml/*.qml") + glob.glob("apps/**/*.qml", recursive=True):
    for name in re.findall(r'"(sys\.[a-z_]+)"', open(f).read()):
        if name not in exact and not any(name.startswith(h) for h in prefixes):
            bad += 1; print("BAD", f, "sends", name)
# the dashboard's scripts share one set of names: declaring one twice stops the whole second script loading
names = {}
for f in glob.glob("web/*.js"):
    for line in open(f).read().split("\n"):
        if not re.match(r"(const|let|var|function|async function) ", line): continue
        found = re.findall(r"^(?:async )?(?:const|let|var|function) ([A-Za-z_$][\w$]*)", line)
        if line.startswith(("const ", "let ", "var ")): found += re.findall(r", ([A-Za-z_$][\w$]*) = ", line.split("=>")[0])
        for name in found: names.setdefault(name, []).append(f)
for name, files in names.items():
    if len(files) > 1: bad += 1; print("BAD", name, "is declared in", " and ".join(files))
# two screen files with one name can be mixed up by Qt (3.1.0: the Feather app stayed black)
files = {}
for f in glob.glob("qml/*.qml") + glob.glob("apps/*/*.qml") + glob.glob("apps/games/*/*.qml"):
    files.setdefault(os.path.basename(f), []).append(f)
for name, where in files.items():
    if len(where) > 1: bad += 1; print("BAD", name, "is in", " and ".join(where))
print("wiring: all as expected" if not bad else "wiring: %d wrong" % bad)
sys.exit(1 if bad else 0)
