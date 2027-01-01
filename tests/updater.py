"""The updater, end to end: a stand-in for GitHub, real compiles, and the real service and dashboard.
Run as root:  python3 tests/updater.py          (needs what compiling Feather needs; takes several minutes)
Everything lives in a temporary folder. The switches the updater reads only under FEATHER_TEST point it there."""
import hashlib, http.server, importlib.machinery, importlib.util, io, json, os, pwd, shutil, signal, socket, subprocess, sys
import tarfile, tempfile, threading, time

ROOT = os.path.dirname(os.path.dirname(os.path.realpath(__file__)))
KID = pwd.getpwnam(os.environ.get("KID", "kid")).pw_uid
home = tempfile.mkdtemp(prefix="feather-updater-")
os.chmod(home, 0o755)
for d in ("etc", "var", "run", "power/AC", "repo"): os.makedirs(home + "/" + d)
for name, text in (("type", "Mains"), ("online", "1")):
    open(home + "/power/AC/" + name, "w").write(text)
TOKEN = "github_pat_TESTONLY_0123456789abcdef"
SHARE, REPO, WORK = home + "/share", home + "/repo/feather", home + "/var/update"
bad = 0


def check(name, ok, detail=""):
    global bad
    bad += not ok
    print("%-4s %s%s" % ("ok" if ok else "FAIL", name, "" if ok else "  -> " + str(detail)[:600]), flush=True)


def free_port():
    with socket.socket() as s:
        s.bind(("127.0.0.1", 0))
        return s.getsockname()[1]


API_PORT, FILE_PORT, WEB_PORT = free_port(), free_port(), free_port()
net = {"down": False, "leaked": False, "sha": ""}


def commit():
    """What `git push` does, as far as the updater can tell."""
    buf = io.BytesIO()
    with tarfile.open(fileobj=buf, mode="w:gz") as t:
        t.add(REPO, arcname="me-feather-abc123")
    net["tar"] = buf.getvalue()
    net["sha"] = hashlib.sha1(net["tar"]).hexdigest()


class GitHub(http.server.BaseHTTPRequestHandler):
    def log_message(self, *a): pass

    def send(self, code, body=b"", headers={}):
        self.send_response(code)
        for k, v in headers.items(): self.send_header(k, v)
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self):
        if net["down"]: return self.send(503)
        if self.server.server_port == FILE_PORT:  # the other host the code is served from
            net["leaked"] = net["leaked"] or bool(self.headers.get("Authorization"))
            return self.send(200, net["tar"])
        if self.headers.get("Authorization") != "Bearer " + TOKEN: return self.send(401, b"{}")
        if self.path == "/repos/me/feather/commits/HEAD":
            return self.send(200, json.dumps({"sha": net["sha"], "commit": {"verification": {"verified": False}}}).encode())
        if self.path == "/repos/me/feather/tarball/" + net["sha"]:
            return self.send(302, b"", {"Location": "http://127.0.0.1:%d/code" % FILE_PORT})
        self.send(404, b"{}")


for port in (API_PORT, FILE_PORT):
    srv = http.server.ThreadingHTTPServer(("127.0.0.1", port), GitHub)
    threading.Thread(target=srv.serve_forever, daemon=True).start()

# the repository, and what is installed now
shutil.copytree(ROOT, REPO, ignore=shutil.ignore_patterns("bin", "build", "__pycache__", "dist"))


def set_version(path, v):
    if path.endswith("VERSION"):
        open(path, "w").write(v + "\n")
    else:
        a = json.load(open(path))
        a["version"] = v
        json.dump(a, open(path, "w"), indent=1)


os.makedirs(SHARE + "/bin")
for part in ("qml", "data", "ui", "web", "config", "tools", "apps"):
    shutil.copytree(ROOT + "/" + part, SHARE + "/" + part, ignore=shutil.ignore_patterns("__pycache__", "dist"))
for p in ("featherd", "feather-web", "feather-shell", "feather-ctl", "feather-browser"):
    shutil.copy(ROOT + "/bin/" + p, SHARE + "/bin/" + p)
set_version(SHARE + "/VERSION", "3.1.0")
set_version(REPO + "/VERSION", "3.1.0")
subprocess.run(["chmod", "-R", "a+rX", SHARE], check=True)

json.dump({"child": pwd.getpwuid(KID).pw_name, "web_user": "nobody"}, open(home + "/etc/config.json", "w"))
salt = os.urandom(16)
json.dump({"salt": salt.hex(), "key": hashlib.scrypt(b"a-long-password", salt=salt, n=2**14, r=8, p=1, dklen=32).hex()},
          open(home + "/etc/parent.json", "w"))
open(home + "/etc/update-token", "w").write(TOKEN + "\n")
json.dump({"repo": "me/feather", "branch": "", "signed": False}, open(home + "/etc/update.json", "w"))
open(home + "/dpkg", "w").write('#!/bin/sh\nshift\nfor d in "$@"; do basename "$d" >> %s/installed; done\n' % home)
open(home + "/restart", "w").write("""#!/bin/sh
pkill -f '^%(s)s/bin/(featherd|feather-web)$'; sleep 0.5; rm -f %(h)s/run/featherd.sock
setsid %(s)s/bin/featherd >>%(h)s/daemon.log 2>&1 </dev/null &
sleep 0.5
setsid setpriv --reuid=nobody --regid=nogroup --clear-groups %(s)s/bin/feather-web >>%(h)s/web.log 2>&1 </dev/null &
""" % {"s": SHARE, "h": home})
os.chmod(home + "/dpkg", 0o755)
os.chmod(home + "/restart", 0o755)

env = dict(os.environ, FEATHER_TEST="1", FEATHER_ETC=home + "/etc", FEATHER_VAR=home + "/var", FEATHER_RUN=home + "/run",
           FEATHER_SHARE=SHARE, FEATHER_CACHE=home + "/cache", FEATHER_SBINDIR=home + "/sbin", FEATHER_BINDIR=home + "/binx",
           FEATHER_XSESSION=home + "/xsession", FEATHER_APPDIRS=home + "/appdirs", FEATHER_MEDIA=home + "/classes",
           FEATHER_SPOOL=home + "/spool", FEATHER_WEB=SHARE + "/web", FEATHER_MONITOR="0", FEATHER_PORT=str(WEB_PORT),
           FEATHER_UPDATE_API="http://127.0.0.1:%d" % API_PORT, FEATHER_RESTART=home + "/restart", FEATHER_DPKG=home + "/dpkg",
           FEATHER_POWER=home + "/power", FEATHER_QUIET_STEP="1", FEATHER_BUILD_STEP="1",
           FEATHER_SHELL=os.readlink("/proc/self/exe"))  # this script stands in for the desktop
UPDATER = [sys.executable, "-I", SHARE + "/tools/feather-update"]


def run(what):
    started = time.time()
    r = subprocess.run(UPDATER + [what], env=env, capture_output=True, text=True, timeout=3000)
    s = json.load(open(WORK + "/status.json"))
    s["out"], s["code"], s["took"] = r.stdout + r.stderr, r.returncode, time.time() - started
    return s


def version(): return open(SHARE + "/VERSION").read().strip()


def build_log():
    try: return open(WORK + "/build.log", errors="replace").read()
    except OSError: return ""


def answers():
    try:
        with socket.socket(socket.AF_UNIX) as c:
            c.connect(home + "/run/featherd.sock")
            c.sendall(b'{"op":"health"}\n')
            return json.loads(c.makefile().readline())["data"]
    except (OSError, ValueError, KeyError):
        return None


def status():
    """The updater's status file. beat() takes the child's identity for a moment, for the whole process."""
    for _ in range(50):
        try:
            return json.load(open(WORK + "/status.json"))
        except PermissionError:
            time.sleep(0.02)
    return json.load(open(WORK + "/status.json"))


def beat(**extra):
    """A heartbeat from the desktop: this script, as the child."""
    with socket.socket(socket.AF_UNIX) as c:
        os.seteuid(KID)
        try: c.connect(home + "/run/featherd.sock")
        finally: os.seteuid(0)
        c.sendall(json.dumps({"op": "heartbeat", "args": extra}).encode() + b"\n")
        return json.loads(c.makefile().readline())


def peak_memory(stop, seen):
    """The most memory the compiler's processes hold at once, in MB."""
    while not stop.is_set():
        total = 0
        for pid in os.listdir("/proc"):
            if not pid.isdigit(): continue
            try:
                if open("/proc/%s/comm" % pid).read().strip() in ("cc1plus", "ld", "cmake", "make", "moc", "rcc", "as"):
                    total += int([x for x in open("/proc/%s/status" % pid) if x.startswith("VmRSS")][0].split()[1])
            except (OSError, IndexError, ValueError):
                pass
        seen[0] = max(seen[0], total // 1024)
        time.sleep(0.2)


try:
    subprocess.run([home + "/restart"], env=env, check=True)
    time.sleep(1.5)
    check("the service and dashboard of the installed version are running", answers() is not None, open(home + "/daemon.log").read())

    # ---------- nothing new ----------
    commit()
    s = run("check")
    check("the same version number is nothing new", s["state"] == "idle" and not s["ready"] and s["code"] == 0, s)
    check("the token is not sent to the other host", not net["leaked"])

    # ---------- an app alone ----------
    set_version(REPO + "/apps/english/app.json", "1.0.1")
    open(REPO + "/CHANGES.md", "w").write("## Now\nNew English words.\n\n## Before\nOld things.\n")
    commit()
    s = run("check")
    check("a higher app number is found, and only that app", s["ready"] and [p["id"] for p in s["parts"]] == ["english"], s)
    check("what is new comes from the top of CHANGES.md", s["notes"] == "Now\nNew English words.", s["notes"])
    s = run("install")
    check("an app-only update installs without compiling", s["state"] == "done" and build_log() == "" and version() == "3.1.0"
          and json.load(open(SHARE + "/apps/english/app.json"))["version"] == "1.0.1", s)
    check("its package carries the app's own number", "feather-app-english_1.0.1_all.deb" in open(home + "/installed").read(),
          open(home + "/installed").read())

    # ---------- Feather itself: a change to the programs, so it compiles ----------
    main = REPO + "/src/ctl.cpp" if os.path.exists(REPO + "/src/ctl.cpp") else REPO + "/src/common.hpp"
    open(main, "a").write("\n// a change for this test\n")
    set_version(REPO + "/VERSION", "3.1.1")
    commit()
    s = run("check")
    check("a higher VERSION is found", s["ready"] and s["available"] == "3.1.1", s)

    # on battery: the build waits, and goes on when the charger is back
    open(home + "/power/AC/online", "w").write("0")
    p = subprocess.Popen(UPDATER + ["install"], env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    time.sleep(8)
    mid = status()
    done_before = [f for _, _, fs in os.walk(home + "/cache") for f in fs if f.endswith(".o")]
    check("on battery the build waits and says why", mid["state"] == "waiting" and "charger" in mid["waiting"] and not done_before,
          (mid, done_before))
    check("the old version keeps running meanwhile", answers() == {"version": "3.1.0", "busy": False, "idle": True}, answers())
    open(home + "/power/AC/online", "w").write("1")

    # power cut in the middle of the build
    time.sleep(40)
    mid = status()
    check("it shows how far the build is", mid["state"] == "building" and mid["progress"] >= 0, mid)
    subprocess.run(["pkill", "-9", "-f", home + "/cache"])
    p.send_signal(signal.SIGKILL)
    p.wait()
    time.sleep(1)
    subprocess.run(["pkill", "-9", "-f", home + "/cache"])
    check("after a power cut the old version is still there", version() == "3.1.0" and answers() is not None)

    # a lesson is on while it builds: pause; a window stays open: wait before switching over
    stop, peak = threading.Event(), [0]
    threading.Thread(target=peak_memory, args=(stop, peak), daemon=True).start()
    lesson = {"on": False, "open": True}
    def desktop():
        while not stop.is_set():
            try: beat(busy=lesson["on"], open=lesson["open"], app="Files")
            except (OSError, ValueError): pass
            time.sleep(2)
    threading.Thread(target=desktop, daemon=True).start()
    p = subprocess.Popen(UPDATER + ["install"], env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    started = time.time()
    waited = None
    while p.poll() is None and time.time() - started < 2400:
        now = status()
        if now["state"] == "waiting" and "quiet" in now["waiting"]:
            waited = now
            break
        time.sleep(2)
    built_in = time.time() - started
    check("built, it waits for a quiet moment while a window is open", waited is not None and version() == "3.1.0",
          (status(), build_log()[-800:]))
    time.sleep(4)
    check("and is still waiting", p.poll() is None and version() == "3.1.0")
    lesson["open"] = False
    out = p.communicate(timeout=600)[0]
    stop.set()
    s = status()
    check("nothing open: it switches over to the new version", s["state"] == "done" and version() == "3.1.1", (s, out))
    check("the new service and dashboard answer", (answers() or {}).get("version") == "3.1.1", answers())
    check("the version before is kept", open(SHARE + ".previous/VERSION").read().strip() == "3.1.0")
    print("MEASURE continued build after the power cut: %d s, compiler memory peak %d MB" % (built_in, peak[0]))

    # ---------- a broken push ----------
    good = open(main).read()
    open(main, "a").write("\nthis is not C++\n")
    set_version(REPO + "/VERSION", "3.1.2")
    commit()
    run("check")
    s = run("install")
    check("code that does not compile leaves the working version", s["state"] == "failed" and version() == "3.1.1"
          and (answers() or {}).get("version") == "3.1.1", s)
    check("and says why in words", "Building the new version failed" in s["error"] and "error" in s["error"].lower(), s["error"])
    check("that push is not tried again by itself", net["sha"] in s["bad"], s["bad"])
    open(main, "w").write(good)

    qml = REPO + "/qml/Desktop.qml"
    fine = open(qml).read()
    open(qml, "a").write("\nnot qml at all {\n")
    set_version(REPO + "/VERSION", "3.1.3")
    commit()
    run("check")
    s = run("install")
    check("screens that do not load fail the test, and the old version stays", s["state"] == "failed" and version() == "3.1.1"
          and "screens" in s["error"], s)
    check("only the screens changed, so little was compiled", s["took"] < 600, s["took"])
    open(qml, "w").write(fine)

    daemon = REPO + "/src/featherd.cpp"
    whole = open(daemon).read()
    at = whole.index("int main(")
    at = whole.index("{", at) + 1
    open(daemon, "w").write(whole[:at] + "\n    if (argc == 1) return 3;\n" + whole[at:])
    set_version(REPO + "/VERSION", "3.1.4")
    commit()
    run("check")
    s = run("install")
    check("a version whose service does not start is put back", s["state"] == "rolled_back" and version() == "3.1.1", s)
    check("and the old one answers again", (answers() or {}).get("version") == "3.1.1", answers())
    open(daemon, "w").write(whole)

    # ---------- ready-made programs in the repository ----------
    set_version(REPO + "/VERSION", "3.1.5")
    os.makedirs(REPO + "/bin")
    for p_ in ("featherd", "feather-web", "feather-shell", "feather-ctl", "feather-browser"):
        shutil.copy(SHARE + "/bin/" + p_, REPO + "/bin/" + p_)
    stamp = subprocess.run(UPDATER[:2] + [ROOT + "/tools/feather-update", "stamp", REPO], capture_output=True, text=True, check=True).stdout
    open(REPO + "/bin/SOURCES.sha256", "w").write(stamp)
    commit()
    run("check")
    before = len(build_log())
    s = run("install")
    check("programs that match the source are installed without compiling", s["state"] == "done" and version() == "3.1.5"
          and len(build_log()) == before, (s, before, len(build_log())))
    open(main, "a").write("\n// changed after the programs were built\n")
    set_version(REPO + "/VERSION", "3.1.6")
    commit()
    run("check")
    s = run("install")
    check("programs older than the source are not used", s["state"] == "done" and version() == "3.1.6" and len(build_log()) != before, s)

    # ---------- going back ----------
    s = run("rollback")
    check("the parent can go back one version", s["state"] == "done" and version() == "3.1.5", s)
    run("check")
    s = status()
    check("and the one gone back from is left alone by itself", net["sha"] in s["bad"], s["bad"])

    # ---------- the network goes ----------
    net["down"] = True
    s = run("check")
    check("GitHub out of reach is an error, and nothing changes", s["state"] == "failed" and version() == "3.1.5", s)
    net["down"] = False
    s = run("check")
    check("and the next check works", s["state"] == "idle" and not s["error"], s)
    check("the token was never sent to the other host", not net["leaked"])
finally:
    subprocess.run(["pkill", "-f", "^%s/bin/" % SHARE])
    if bad or os.environ.get("KEEP"):
        print("kept:", home)
    else:
        shutil.rmtree(home, ignore_errors=True)
print("all as expected" if not bad else "%d FAILED" % bad)
sys.exit(1 if bad else 0)
