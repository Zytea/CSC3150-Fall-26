# CSC 3150 Final: Lab Exam

## 1. Format

- **When**: Monday 21 Dec, **08:30–10:30**, in a computer lab.
- **Rules**: closed book, no cheat sheet, no devices.
- **Questions**: "primarily coding questions" (course email).
- **Scope**: all lecture and project material, except the Modern Computer Systems series.
- **Relayed by classmates**, not official text:
    - difficulty **between Project 2 and Project 3**
    - the compile commands are given
    - the tests run locally, as often as you like

## 2. Layout

```text
final/
  00_core/                  17 pages: Typora
    00_0_map.md             4 areas, the spines,
                            the 8 edge questions
    00_1_ .. 00_7_          Core 1 to 7
    00_more_08_ .. 16_      More 8 to 16
  core_1_concurrency/       Core 1's code: VS Code
    1_buffer_monitor.c      a file you type
    1_buffer_monitor_sol.c  its solution
  core_2_ .. core_7_        Core 2 to 7, the same
  more_08_ .. more_16_      More 8 to 16, the same
  check.py
  work/                     tests, nothing to read
```

| Do | In a terminal opened in `final/` |
|---|---|
| check the file you are on | **Ctrl+R** in VS Code, or `python check.py` (the file saved last) |
| check a file by number | `python check.py 1.2`: Core 1, file 2<br>`python check.py 8.1`: More 8, file 1 |
| check a folder | `python check.py 1`, `python check.py 8` |
| see all progress | `python check.py all` |
| empty a file again | `python check.py new 1.2` |
| empty a folder, or all 36 files | `python check.py new 1`, `python check.py new all` |

- ✅ all tests pass, ❌ gcc's or the test's own message, · not started.

## 3. Pace

| Order | What | How |
|---|---|---|
| 1 | Core 0, the map | read: the spines, the 8 edge questions |
| 2 | Core 1 to Core 7 | read a page, then type its files until ✅: 12 files in all |
| 3 | the same 12 files again | `python check.py new 1` empties Core 1's files<br>then from memory: spine first, then the edge cases |
| 4 | More 8 to More 12: the project functions with another rule, 13 files | read the page |
| 5 | More 13 to More 16: lecture mechanisms as code, 11 files | read the page |
| 6 | a More page that did not stick | type its files |

## 4. Code

| Slip | ❌ | ✅ |
|---|---|---|
| cast | `pagetable = PTE2PA(*pte);` | `pagetable = (pagetable_t)PTE2PA(*pte);` |
| dereference | `if (pte & PTE_V)` with `pte_t *pte` | `if (*pte & PTE_V)` |
| `->` or `.` | `s.level`, `entry[i]->level` | `s->level` (pointer), `entry[i].level` (element) |
| precedence | `if (*pte & PTE_V == 0)` | `if ((*pte & PTE_V) == 0)` |
| macro | `va / 4096 * 4096` | `PGROUNDDOWN(va)`, with its header included |
| member without its instance | `count++;` | `q->count++;` |
| semicolon | `struct job { int a; }` | `struct job { int a; };` |

## 5. Strategy

1. **Read every question first**. Start with the one closest to a page you know.
2. Before typing: find the function to fill, read the structs in its header.
3. **One function at a time**: type its **spine**, compile, fix the **first** error only, compile again.
4. Run the given test. For a failing test, ask the **8 edge questions** about its input, add the check, run again.
5. **A file that compiles** and passes some tests beats one that does not compile.
6. Last 10 minutes: every file compiles, debug prints removed.
