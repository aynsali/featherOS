"""Only installed programs run: what is closed, what is told, and that a failed look is not proof.
Run as root:  python3 tests/programs.py /path/to/featherd"""
import os, shutil, subprocess, sys, tempfile, time
exec(open(os.path.join(os.path.dirname(os.path.realpath(__file__)), "control.py")).read().split("start()\ntry:")[0])

# things of the child's own: a copy of a program, and a library with a system library's name
own = tempfile.mkdtemp(prefix="feather-own-")
os.chmod(own, 0o755)
shutil.copy("/bin/sleep", own + "/mine")
open(own + "/x.c", "w").write("int feather_probe(void) { return 1; }\n")
subprocess.run(["gcc", "-shared", "-fPIC", "-o", own + "/libselinux.so.1", own + "/x.c"], check=True)
for f in ("/mine", "/libselinux.so.1"):
    os.chown(own + f, KID, -1)
    os.chmod(own + f, 0o755)

def run(program, preload=None):
    e = {"PATH": "/usr/bin:/bin"}
    if preload: e["LD_PRELOAD"] = preload
    return subprocess.Popen([program, "30"], user=KID, env=e, cwd="/")

def closed(p, within=8):
    try:
        p.wait(within)
        return True
    except subprocess.TimeoutExpired:
        p.kill(); p.wait()
        return False

def told(): return " | ".join(m["text"] for m in state()["messages"])
def logged(): return " | ".join(e["text"] for e in state()["events"])

def unsure(name):
    stop()
    env.pop("FEATHER_TEST_UNSURE", None)
    if name: env["FEATHER_TEST_UNSURE"] = name
    start()

start()
try:
    check("an installed program is left alone", not closed(run("/bin/sleep")))
    p = run(own + "/mine")
    check("the child's own copy of a program is closed", closed(p))
    check("the child is told which program", "mine is not allowed" in told(), told())
    check("the log has its path, process, parent, owner and mode",
          all(x in logged() for x in (own + "/mine, process %d, started by " % p.pid, "owner uid %d, mode 0755" % KID)), logged())

    p = run("/bin/sleep", own + "/libselinux.so.1")
    check("an installed program running the child's own library is closed", closed(p))
    check("the child is told the program, not the library", "sleep is not allowed" in told() and "libselinux" not in told(), told())
    check("the log has the library's whole path and owner", "It ran %s/libselinux.so.1 (owner uid %d" % (own, KID) in logged(), logged())

    unsure("libc.so")
    check("a look that fails on a system file closes nothing", not closed(run("/bin/sleep"), 10))
    unsure("libselinux")
    p = run("/bin/sleep", own + "/libselinux.so.1")
    check("a file that can never be looked at still closes the program", closed(p, 12))
    check("and the log says why", "could not be looked at" in logged(), logged())
finally:
    stop()
    shutil.rmtree(own)
print("programs: all as expected" if not bad else "programs: %d wrong" % bad)
sys.exit(1 if bad else 0)
