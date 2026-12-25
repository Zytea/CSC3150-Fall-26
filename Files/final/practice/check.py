"""Check your answers.

python final/practice/check.py              how far you are
python final/practice/check.py 3            question 3, round 1 (fill the blanks)
python final/practice/check.py 3 2          question 3, round 2 (write from the hints)
python final/practice/check.py new 2 3      empty questions 2 and 3 again, both rounds
"""
import os
import re
import shutil
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

HERE = Path(__file__).resolve().parent
TESTS = HERE / "tests"
QUESTIONS = sorted((TESTS / "questions").glob("*.c"))
BLANK = "____"


# ---- the three versions of a question ----
# In tests/questions, «...» is a blank and the code between //{ and //} is the answer.

def read(path):
    return path.read_text(encoding="utf-8-sig", errors="replace")


def answer_lines(master):
    lines = [l for l in master.split("\n") if l not in ("//{", "//}")]
    return [l.replace("«", "").replace("»", "") for l in lines]


def round1(master):
    lines = [l for l in master.split("\n") if l not in ("//{", "//}")]
    return "\n".join(re.sub("«[^»]*»", BLANK, l) for l in lines)


def round2(master):
    out, inside = [], False
    for l in master.split("\n"):
        if l == "//{":
            inside = True
        elif l == "//}":
            inside = False
            while out[-1] == "":
                out.pop()
            out.append("")
        elif not inside:
            out.append(l)
        elif re.match(r"\s*//    ", l):      # a hint goes on
            out.pop()
            out += [l, ""]
        elif re.match(r"\s*// \d", l):       # a new hint
            out += [l, ""]
    return re.sub(r"\n{3,}", "\n\n", "\n".join(out))


def write_out(question):
    master = read(question)
    texts = {"round1": round1(master), "round2": round2(master),
             "answers": "\n".join(answer_lines(master))}
    for folder, text in texts.items():
        (HERE / folder).mkdir(exist_ok=True)
        (HERE / folder / question.name).write_text(text, encoding="utf-8", newline="\n")


# ---- compile and run ----

SLIPS = [("around assignment used as truth value", "= sets a value, == compares"),
         ("around comparison in operand of '&'", "== is done before &: write (a & b) == 0"),
         ("around comparison in operand of '|'", "== is done before |: use brackets")]


def run(question, code):
    """None if all tests pass, else the first problem."""
    env = dict(os.environ, LC_ALL="C", LANG="C")
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as tmp:
        Path(tmp, "answer.c").write_text(code, encoding="utf-8", newline="\n")
        exe = str(Path(tmp, "a.exe"))
        gcc = subprocess.run(
            ["gcc", "-std=gnu11", "-O0", "-Wparentheses",
             "-Werror=implicit-function-declaration", "-Werror=int-conversion",
             "-Werror=incompatible-pointer-types", "-Werror=return-type",
             "-I", str(TESTS / "fake"), "-I", str(TESTS),
             "-I", tmp, str(TESTS / question.name), "-o", exe],
            capture_output=True, text=True, encoding="utf-8", errors="replace", env=env)
        if gcc.returncode != 0:
            found = re.search(r"answer\.c:(\d+):\d+: error: (.*?)(?: \[-W.*)?$", gcc.stderr, re.M)
            if found:
                text = f"line {found[1]} does not compile: {found[2]}"
                if "incompatible" in text or "without a cast" in text:
                    text += "\n(a missing &, one & too many, or a missing cast?)"
                return text
            return "does not compile: " + gcc.stderr.strip()[:300]
        slips = [text for sign, text in SLIPS if sign in gcc.stderr]
        hint = "".join(f"\n({s})" for s in slips)
        try:
            test = subprocess.run([exe], capture_output=True, text=True, timeout=5)
        except subprocess.TimeoutExpired:
            return "a loop never ends" + hint
        if test.returncode == 0:
            return None
        if test.returncode == 1:
            return test.stdout.strip() + hint
        return "the program crashes: a bad pointer or index" + hint


def run_all(jobs):
    with ThreadPoolExecutor(os.cpu_count() or 4) as pool:
        return list(pool.map(lambda job: run(*job), jobs))


# ---- round 1: every blank on its own ----

def squeeze(text):
    return re.sub(r"\s+", "", text)


def pattern(line):
    parts = re.split("«[^»]*»", line)
    parts = [r"\s*".join(re.escape(word) for word in part.split()) for part in parts]
    return re.compile(r"\s*" + r"\s*(.*?)\s*".join(parts) + r"\s*(?://.*)?$")


def find_blanks(master, text):
    """(line number in the file, blanks' answers, the user's texts or None) per line with blanks"""
    lines = [l for l in master.split("\n") if l not in ("//{", "//}")]
    mine = text.split("\n")
    shift, found = 0, []
    for i, line in enumerate(lines):
        if "«" not in line:
            continue
        pat, want = pattern(line), re.findall("«([^»]*)»", line)
        for j in [i + shift] + [i + shift + d for k in range(1, 8) for d in (k, -k)]:
            hit = pat.match(mine[j]) if 0 <= j < len(mine) else None
            if hit and (not found or j > found[-1][1]):
                shift = j - i
                found.append((i, j, want, [g.strip() for g in hit.groups()]))
                break
        else:
            found.append((i, i + shift, want, None))
    return found


def check_round1(question):
    master, path = read(question), HERE / "round1" / question.name
    text = read(path)
    right_code = answer_lines(master)
    marked = [l for l in master.split("\n") if l not in ("//{", "//}")]
    rows = find_blanks(master, text)
    print(f"Question {int(question.name[:2])}, round 1: round1/{question.name}\n")

    # the same text as the answer is right, anything else is compiled and tested
    jobs, where = [], []
    for n, (i, j, want, got) in enumerate(rows):
        if got is None or any(g == "" or "__" in g for g in got):
            continue
        if [squeeze(g) for g in got] != [squeeze(w) for w in want]:
            code = list(right_code)
            code[i] = text.split("\n")[j]
            jobs.append((question, "\n".join(code)))
            where.append(n)
    problems = dict(zip(where, run_all(jobs)))

    # a condition can be right in another order over two lines: then the whole file passes
    if any(problems.values()) and all(r[3] and not any(g == "" or "__" in g for g in r[3]) for r in rows):
        if run(question, text) is None:
            problems = {}

    left = right = total = 0
    for n, (i, j, want, got) in enumerate(rows):
        total += len(want)
        if got is None:
            left += len(want)
            print(f"  ❔ {j + 1:3}  a given part of this line was changed. It was:  {round1(marked[i]).strip()}")
            continue
        line = text.split("\n")[j].strip()
        missing = sum(g == "" or "__" in g for g in got)
        if missing:
            left += missing
            print(f"  ⬜ {j + 1:3}  {line}")
            if missing < len(got):           # some blanks of this line are filled: judge them alone
                right += sum(squeeze(g) == squeeze(w) for g, w in zip(got, want))
        elif problems.get(n):
            print(f"  ❌ {j + 1:3}  {line}")
            for part in problems[n].replace(f"line {i + 1} does not", "does not").split("\n"):
                print(f"           {part}")
        else:
            right += len(want)
            print(f"  ✅ {j + 1:3}  {line}")

    print(f"\n{right} of {total} right" + (f", {left} left" if left else ""))
    if right == total:
        problem = run(question, text)
        if problem:
            print(f"❌ but the file does not work: {problem}")
        else:
            print(f"Done. Next half-day: round2/{question.name}")


def check_round2(question):
    print(f"Question {int(question.name[:2])}, round 2: round2/{question.name}\n")
    problem = run(question, read(HERE / "round2" / question.name))
    if problem:
        print("  ❌ " + problem.replace("\n", "\n     "))
        print(f"\nStuck? answers/{question.name}")
    else:
        print("  ✅ all tests pass")


# ---- how far you are ----

def overview():
    jobs, marks = [], {}
    for q in QUESTIONS:
        master = read(q)
        for folder, empty in (("round1", round1(master)), ("round2", round2(master))):
            text = read(HERE / folder / q.name)
            left = text.count(BLANK)
            if squeeze(text) == squeeze(empty):
                marks[q, folder] = "·"
            elif left:
                marks[q, folder] = f"{left} left"
            else:
                jobs.append((q, folder, text))
    results = run_all([(q, text) for q, _, text in jobs])
    for (q, folder, _), problem in zip(jobs, results):
        marks[q, folder] = "❌" if problem else "✅"
    print("question        round 1   round 2")
    for q in QUESTIONS:
        print(f"{q.stem:<15} {marks[q, 'round1']:<9} {marks[q, 'round2']}")


def main(args):
    for stream in (sys.stdout, sys.stderr):
        stream.reconfigure(encoding="utf-8")
    if not shutil.which("gcc"):
        sys.exit("gcc is not on the PATH")
    if not args:
        return overview()
    questions = {q.name[:2].lstrip("0"): q for q in QUESTIONS}
    picked = [questions[a] for a in args if a in questions]
    if "new" in args and len(picked) == len(args) - 1 > 0:
        for question in picked:
            write_out(question)
            print(f"empty again: round1/{question.name}, round2/{question.name}")
    elif args[0] in questions and args[1:] in ([], ["1"]):
        check_round1(picked[0])
    elif args[0] in questions and args[1:] == ["2"]:
        check_round2(picked[0])
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main(sys.argv[1:])
