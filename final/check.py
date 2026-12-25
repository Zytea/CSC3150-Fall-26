"""Type a task's .c file, then check it.

python check.py watch       leave it running: each time a task file is saved, its check shows here
python check.py             the task file you saved last: compile it with strict flags, then run its tests
python check.py 1.2         Core 1, file 2
python check.py 8.1         More 8, file 1
python check.py core_1_concurrency/2_rwlock_writers.c
                            a task by its file (Ctrl+R in VS Code does this for the open file)
python check.py 1           every file of Core 1 (8: of More 8)
python check.py all         every folder: how many files are done, wrong, not started
python check.py new 1.2     empty that file again (new 1: all of Core 1, new all: every file)
"""
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

HERE = Path(__file__).resolve().parent
KIT = HERE / "work" / "practice"
TESTS = KIT / "tests"
START = HERE / "work" / "start"
STRICT = ["-std=gnu11", "-Wall", "-Wextra", "-Werror", "-Wno-unused-function", "-Wno-unused-parameter"]


def read(path):
    return path.read_text(encoding="utf-8-sig", errors="replace")


def squeeze(text):
    return re.sub(r"\s+", "", text)


def gcc(args, cwd):
    env = dict(os.environ, LC_ALL="C", LANG="C")
    done = subprocess.run(["gcc"] + args, cwd=cwd, capture_output=True, text=True,
                          encoding="utf-8", errors="replace", env=env)
    return done.returncode, (done.stdout + done.stderr).rstrip()


def run(exe, tmp, limit):
    """(exit code, output) of the test; (None, "") when it does not end in limit seconds"""
    out = Path(tmp, "out.txt")
    with open(out, "wb") as f:      # a file, not a pipe: a process the test started cannot hold it open
        test = subprocess.Popen([exe], cwd=KIT, stdin=subprocess.DEVNULL, stdout=f,
                                stderr=subprocess.DEVNULL)
        try:
            test.wait(timeout=limit)
        except subprocess.TimeoutExpired:
            if os.name == "nt":     # the test and every process it started
                subprocess.run(["taskkill", "/F", "/T", "/PID", str(test.pid)], capture_output=True)
            test.kill()
            test.wait()
            return None, ""
    return test.returncode, out.read_text(encoding="utf-8", errors="replace")


def unwritten(mine, stub):
    """True while a // TODO of the start file still has the start file's lines around it"""
    def spots(text):
        lines = [line.strip() for line in text.split("\n") if line.strip()]
        return {(lines[k - 1], line, lines[k + 1]) for k, line in enumerate(lines[:-1])
                if k and line.startswith("// TODO")}
    return bool(spots(mine) & spots(stub))


def check(task, asked=False, name=None):
    """(mark, text): what the compiler or the tests say about the task's .c"""
    item = task["item"]
    name = name or f"{task['dir']}/{task['file']}.c"
    mine = HERE / name
    stub = read(START / task["dir"] / (task["file"] + ".c"))
    repair = asked and "// TODO" not in stub        # a file to repair: compile it as it is
    if not mine.exists() or (squeeze(read(mine)) == squeeze(stub) and not repair):
        return "·", "not started"
    # a function you have not written yet may return nothing
    flags = STRICT + (["-Wno-return-type"] if unwritten(read(mine), stub) else [])

    # 1. your file alone, with the strict flags: gcc's own words
    code, said = gcc(flags + ["-fsyntax-only", "-I", str(TESTS / "fake"), "-I", str(TESTS), name], HERE)
    if code != 0:
        return "❌", said
    # 2. your file with its tests
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as tmp:
        shutil.copy(mine, Path(tmp, "answer.c"))
        exe = str(Path(tmp, "a.exe"))
        code, said = gcc(["-std=gnu11", "-O0", "-w", "-I", "tests/fake", "-I", "tests", "-I", tmp,
                          f"tests/{item}.c", "-o", exe], KIT)
        if code != 0:
            return "❌", said
        code, said = run(exe, tmp, task.get("limit", 20) * (1 if asked else 3))     # a folder at once: slower
    if code is None:
        return "❌", "the test does not end: a loop never stops, or a thread sleeps forever"
    if code == 0:
        return "✅", "all tests pass"
    if code == 1 and said.strip():
        return "❌", said.strip()
    return "❌", "the program crashed: a bad pointer or a bad index"


def show(task, name):
    mark, text = check(task, asked=True, name=name)
    print(f"{mark} {task['id']}  {name}\n\n{text}" if mark == "❌" else f"{mark} {task['id']}  {name}: {text}")


def watch(tasks):
    """check a task file each time it is saved"""
    def stamps():
        seen = {}
        for d in {t["dir"] for t in tasks}:
            try:
                with os.scandir(HERE / d) as files:
                    for f in files:
                        if f.name.endswith(".c") and not f.name.endswith("_sol.c"):
                            seen[f"{d}/{f.name}"] = f.stat().st_mtime_ns
            except OSError:
                pass
        return seen

    by_name = {f"{t['dir']}/{t['file']}.c": t for t in tasks}
    print("watching: each time a task file is saved, its check shows here.  Stop: Ctrl+C", flush=True)
    old = stamps()
    try:
        while True:
            time.sleep(0.4)
            new = stamps()
            saved = [name for name in new if new[name] != old.get(name) and name in by_name]
            if not saved:
                continue
            time.sleep(0.3)         # the editor finishes writing
            old = stamps()
            for name in saved:
                if sys.stdout.isatty():
                    os.system("cls" if os.name == "nt" else "clear")
                print(time.strftime("%H:%M:%S"), end="  ")
                show(by_name[name], name)
                sys.stdout.flush()
    except KeyboardInterrupt:
        print()


def main(args):
    for stream in (sys.stdout, sys.stderr):
        stream.reconfigure(encoding="utf-8")
    if os.name == "nt":             # a test that crashes never opens a dialog
        import ctypes
        ctypes.windll.kernel32.SetErrorMode(0x8003)
    if not shutil.which("gcc"):
        sys.exit("gcc is not on the PATH")
    index = json.loads(read(HERE / "work" / "index.json"))
    tasks, folders = index["tasks"], [f["dir"] for f in index["folders"]]
    by_id = {t["id"]: t for t in tasks}
    number = {f["key"]: f["dir"] for f in index["folders"]}      # "1": Core 1, "8": More 8
    if args == ["watch"]:
        return watch(tasks)
    if not args:                    # the task file saved last
        def mine_of(t):
            return HERE / t["dir"] / (t["file"] + ".c")
        for t in sorted((t for t in tasks if mine_of(t).exists()), key=lambda t: -mine_of(t).stat().st_mtime):
            if squeeze(read(mine_of(t))) != squeeze(read(START / t["dir"] / (t["file"] + ".c"))):
                args = [t["id"]]
                break
        else:
            sys.exit(__doc__)
    every = args == ["all"]
    if every or (len(args) == 1 and args[0] in number):
        mine = [t for t in tasks if every or t["dir"] == number[args[0]]]
        with ThreadPoolExecutor(os.cpu_count() or 4) as pool:
            marks = [m for m, _ in pool.map(check, mine)]
        if not every:
            for t, mark in zip(mine, marks):
                print(f"{mark}  {t['id']:<6} {t['file']}.c")
            return
        for d in folders:
            got = [m for t, m in zip(mine, marks) if t["dir"] == d]
            print(f"{d:<21} ✅ {got.count('✅'):<3} ❌ {got.count('❌'):<3} · {got.count('·')}")
        print(f"all {len(marks)} files: ✅ {marks.count('✅')}  ❌ {marks.count('❌')}  · {marks.count('·')}")
        return
    if args[0] == "new" and args[1:] and all(a == "all" or a in number or a in by_id for a in args[1:]):
        picked = []
        for a in args[1:]:              # a file, a folder, or everything
            picked += [t for t in tasks if a == "all" or t["id"] == a or t["dir"] == number.get(a)]
        for t in picked:
            shutil.copy(START / t["dir"] / (t["file"] + ".c"), HERE / t["dir"] / (t["file"] + ".c"))
            print(f"empty again: {t['dir']}/{t['file']}.c")
        return
    if len(args) == 1:
        task, name = by_id.get(args[0]), None
        if task is None and args[0].lower().endswith(".c"):       # a file: core_2_scheduling/2_tick.c, or its _sol.c
            path = Path(args[0]).resolve()
            stem = path.stem[:-4] if path.stem.endswith("_sol") else path.stem
            task = next((t for t in tasks if t["dir"] == path.parent.name and t["file"] == stem), None)
            name = f"{path.parent.name}/{path.name}"
        if task:
            return show(task, name or f"{task['dir']}/{task['file']}.c")
    sys.exit(__doc__)


if __name__ == "__main__":
    main(sys.argv[1:])
