"""Updates from a public repository with nothing to set up: the address that comes with the code, no token, GitHub's
limit, each kind of failure in one line, and the parent changing the address. A stand-in plays GitHub; nothing is
compiled (updater.py does that).  Run as root:  python3 tests/updates_public.py /path/to/featherd"""
import hashlib, http.server, io, json, os, shutil, sys, tarfile, tempfile, threading, time
exec(open(os.path.join(os.path.dirname(os.path.realpath(__file__)), "control.py")).read().split("start()\ntry:")[0])

ETC, VAR, WORK = home + "/etc", home + "/var", home + "/var/update"
SHARE, CODE = home + "/share", home + "/code"
TOKEN = "github_pat_TESTONLY_0123456789abcdef"
os.makedirs(SHARE); os.makedirs(CODE + "/src")
open(SHARE + "/VERSION", "w").write("3.0.0\n")
open(CODE + "/VERSION", "w").write("3.9.0\n")
open(CODE + "/src/main.cpp", "w").write("int main() {}\n")
open(CODE + "/CHANGES.md", "w").write("## 3.9.0\n\n- Something new.\n")
buf = io.BytesIO()
with tarfile.open(fileobj=buf, mode="w:gz") as t: t.add(CODE, arcname="someone-feather-abc")
TAR, SHA = buf.getvalue(), hashlib.sha1(buf.getvalue()).hexdigest()
seen = []          # (path, Authorization, If-None-Match)
net = {"limit": False}


class GitHub(http.server.BaseHTTPRequestHandler):
    def log_message(self, *a): pass

    def send(self, code, body=b"", headers={}):
        self.send_response(code)
        for k, v in headers.items(): self.send_header(k, v)
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self):
        auth, etag = self.headers.get("Authorization"), self.headers.get("If-None-Match")
        seen.append((self.path, auth, etag))
        if net["limit"]:
            return self.send(403, b'{"message":"API rate limit exceeded"}', {"X-RateLimit-Remaining": "0", "X-RateLimit-Reset": str(int(time.time()) + 900)})
        if auth and auth != "Bearer " + TOKEN: return self.send(401, b"{}")
        parts = self.path.split("/")
        name = "/".join(parts[2:4])
        if name not in ("someone/open", "someone/closed", "someone/empty") or (name == "someone/closed" and not auth):
            return self.send(404, b'{"message":"Not Found"}')
        if name == "someone/empty": return self.send(409, b'{"message":"Git Repository is empty."}')
        if parts[4] == "commits":
            if parts[5] not in ("HEAD", "main"): return self.send(422, b'{"message":"No commit found"}')
            if etag == '"e-' + SHA + '"': return self.send(304, headers={"ETag": etag})
            return self.send(200, json.dumps({"sha": SHA, "commit": {"verification": {"verified": False}}}).encode(), {"ETag": '"e-' + SHA + '"'})
        if parts[4] == "tarball" and parts[5] == SHA: return self.send(200, TAR)
        self.send(404, b"{}")


server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), GitHub)
threading.Thread(target=server.serve_forever, daemon=True).start()
uenv = dict(os.environ, FEATHER_TEST="1", FEATHER_ETC=ETC, FEATHER_VAR=VAR, FEATHER_RUN=home + "/run", FEATHER_SHARE=SHARE,
            FEATHER_APPDIRS=home + "/appdirs", FEATHER_UPDATE_API="http://127.0.0.1:%d" % server.server_port)
UPDATER = [sys.executable, "-I", ROOT + "/tools/feather-update"]


def updater(*what):
    r = subprocess.run(UPDATER + list(what), env=uenv, capture_output=True, text=True, timeout=300)
    s = {}
    try: s = json.load(open(WORK + "/status.json"))
    except (OSError, ValueError): pass
    s["out"], s["code"] = r.stdout + r.stderr, r.returncode
    return s
def address(): return json.load(open(ETC + "/update.json"))
def package(repo):
    p = home + "/package.json"
    json.dump({"repo": repo, "branch": "", "signed": False}, open(p, "w"))
    return p
def point(repo, branch=""):
    json.dump({"repo": repo, "branch": branch, "signed": False}, open(ETC + "/update.json", "w"))
    shutil.rmtree(WORK, ignore_errors=True)
    seen.clear()


try:
    # ---- what install.sh does with the address in the package ----
    r = updater("adopt", package(""))
    check("a package with no address leaves none", r["code"] == 0 and address()["repo"] == "", (r["out"], address()))
    r = updater("check")
    check("and a check says in one line that there is none", r["code"] == 1 and "No address" in r.get("error", ""), r.get("error"))
    updater("adopt", package("someone/open"))
    check("a later package fills in an empty address", address()["repo"] == "someone/open", address())
    updater("adopt", package("someone/else"))
    check("but never replaces one already set", address()["repo"] == "someone/open", address())
    updater("adopt", package("not an address; rm -rf /"))
    check("an address that is none is not taken", address()["repo"] == "someone/open", address())

    # ---- public, with no setup and no token ----
    os.remove(ETC + "/update.json")
    updater("adopt", package("someone/open"))
    r = updater("check")
    check("a fresh install checks and downloads with no setup", r["code"] == 0 and r["ready"] and r["available"] == "3.9.0" and os.path.isfile(WORK + "/source/VERSION"), r)
    check("without any Authorization header", seen and all(a is None for _, a, _ in seen), seen)
    seen.clear()
    r = updater("check")
    check("asking again says which answer it has, and gets nothing new", r["ready"] and seen == [("/repos/someone/open/commits/HEAD", None, '"e-%s"' % SHA)], seen)

    # ---- GitHub's limit ----
    net["limit"] = True
    r = updater("check")
    check("over the limit is not an error", r["code"] == 0 and r["state"] == "idle" and "busy" in r["waiting"] and not r["error"] and r["ready"], r)
    seen.clear()
    r = updater("check")
    check("and GitHub is not asked again before the time it gave", not seen and "busy" in r["waiting"], (seen, r["waiting"]))
    net["limit"] = False
    shutil.rmtree(WORK)
    check("afterwards it works again", updater("check")["ready"])

    # ---- one line for each failure ----
    point("someone/nothing")
    r = updater("check")
    check("a wrong address", "no public repository" in r.get("error", "") and "private" in r["error"], r.get("error"))
    point("someone/open", "nope")
    r = updater("check")
    check("a wrong branch", "branch" in r.get("error", ""), r.get("error"))
    point("someone/empty")
    r = updater("check")
    check("an empty repository", "empty" in r.get("error", ""), r.get("error"))
    point("someone/closed")
    r = updater("check")
    check("a private repository with no token", "private" in r.get("error", "") and "token" in r["error"], r.get("error"))
    json.dump({"repo": "someone/open", "branch": "", "signed": False}, open(ETC + "/update.json", "w"))
    shutil.rmtree(WORK)
    r = subprocess.run(UPDATER + ["check"], env=dict(uenv, FEATHER_UPDATE_API="http://127.0.0.1:1"), capture_output=True, text=True)
    check("no internet", "online" in json.load(open(WORK + "/status.json"))["error"], r.stdout)

    # ---- a private repository still works with a token ----
    open(ETC + "/update-token", "w").write(TOKEN + "\n")
    point("someone/closed")
    r = updater("check")
    check("private with a token", r["ready"] and r["available"] == "3.9.0" and any(a == "Bearer " + TOKEN for _, a, _ in seen), r)
    open(ETC + "/update-token", "w").write("github_pat_TESTONLY_expired_000000000000\n")
    point("someone/open")
    r = updater("check")
    check("an old token does not stop a public one", r.get("ready") is True, r.get("error"))
    point("someone/closed")
    r = updater("check")
    check("but is named where the token is needed", "token" in r.get("error", "") and "accept" in r["error"], r.get("error"))
    os.remove(ETC + "/update-token")

    # ---- the parent changes the address from the dashboard ----
    json.dump({"repo": "", "branch": "", "signed": False}, open(ETC + "/update.json", "w"))
    shutil.rmtree(WORK, ignore_errors=True)
    start()
    u = web("overview")["data"]["update"]
    check("the dashboard says there is no address", u["configured"] is False and u["repo"] == "", u)
    check("a check is refused in one line", not web("update_check")["ok"])
    r = web("update_address", {"repo": "someone/open", "password": "wrong"})
    check("changing it needs the parent password", not r["ok"] and address()["repo"] == "", r)
    r = web("update_address", {"repo": "https://github.com/someone/open.git", "password": "a-long-password"})
    u = web("overview")["data"]["update"]
    check("with it, a link or owner/name is taken", r["ok"] and u["repo"] == "someone/open" and u["configured"], (r, u))
    check("and the change is logged", any("someone/open" in e["text"] for e in state()["events"]), state()["events"][:3])
    r = web("update_address", {"repo": "someone/open/../../x", "password": "a-long-password"})
    check("nonsense is refused", not r["ok"] and address()["repo"] == "someone/open", r)
    check("the child cannot change it", not kid("update_address", {"repo": "someone/else", "password": "a-long-password"})["ok"])
    stop()
finally:
    if proc and proc.poll() is None: stop()
    server.shutdown()
print("updates_public: all as expected" if not bad else "updates_public: %d wrong" % bad)
sys.exit(1 if bad else 0)
