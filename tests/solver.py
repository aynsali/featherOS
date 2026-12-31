"""Works out a puzzle's answer from what the child sees, independently of the code that made it."""
import contextlib, io, re

def solve(q, code):
    if code.startswith(("touch ", "cd ")) is False and "print(" in code:
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            exec(code, {})
        return out.getvalue().strip()
    if code.startswith("cd "):
        here = re.search(r"You are in (\S+?)\. ", q).group(1).split("/")
        for line in code.splitlines():
            step = line[3:]
            here = here[:-1] if step == ".." else here + [step]
        return "/".join(here)
    if code.startswith("touch "):
        have = set()
        for line in code.splitlines():
            cmd, *a = line.split()
            if cmd == "touch": have |= set(a)
            elif cmd == "rm": have.remove(a[0])
            elif cmd == "cp": have.add(a[1]); assert a[0] in have
            elif cmd == "mv": have.remove(a[0]); have.add(a[1])
        return " ".join(sorted(have))
    for pat, ans in ((r"makes a folder called (\w+)\.", "mkdir {0}"), (r"renames (\S+) to (\S+?)\.$", "mv {0} {1}"),
                     (r"copies (\S+) to (\S+?)\.$", "cp {0} {1}"), (r"deletes the file (\S+?)\.$", "rm {0}"),
                     (r"empty file called (\S+?)\.$", "touch {0}"), (r"moves (\S+) into the folder (\w+)\.", "mv {0} {1}")):
        m = re.search(pat, q)
        if m:
            return ans.format(*m.groups())
    raise ValueError("unknown puzzle: " + q)
