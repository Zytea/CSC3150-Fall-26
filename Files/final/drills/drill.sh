#!/usr/bin/env bash
# CSC 3150 lab-exam drills. Run inside WSL:
#   bash drill.sh new N      fresh copy of assignment N in ~/drill/hwN, its TODO files reset to the starter
#   bash drill.sh test N     build the copy and run assignment N's own tests
#   bash drill.sh answer N   your copy vs your submitted solution, as a diff
# N = 1 (concurrency), 2 (MLFQ policy), 3 (mprotect + stack), 4 (large files + symlinks)
set -euo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -c safe.directory='*' -C "$HERE" rev-parse --show-toplevel)"
cmd="${1:-}"
n="${2:-}"
DEST="$HOME/drill/hw$n"
git_() { git -c safe.directory='*' -C "$REPO" "$@"; }

case "$n" in
  1) START=237886c   ROOT=hw/hw1                        ITEMS=(solution tests)
     FILES=(solution/include/sync_utils.h solution/src/readers_writers.c
            solution/src/rwlock_monitor.c solution/src/sync_utils.c) ;;
  2) START=b33ca11   ROOT=hw/hw2                        ITEMS=(xv6 check.py run.py)
     FILES=(xv6/kernel/policy.c) ;;
  3) START=c57061e~1 ROOT=hw/hw3/xv6-labs-2026          ITEMS=(.)
     FILES=(kernel/defs.h kernel/exec.c kernel/memlayout.h kernel/proc.c
            kernel/syscall.c kernel/sysproc.c kernel/vm.c user/stackguard.c) ;;
  4) START=fdd51be   ROOT=hw/hw4/A4-FileSys-template2026 ITEMS=(.)
     FILES=(kernel/file.h kernel/fs.c kernel/fs.h kernel/sysfile.c) ;;
  *) echo "usage: bash drill.sh new|test|answer 1|2|3|4"; exit 1 ;;
esac

case "$cmd" in
  new)
    rm -rf "$DEST"
    mkdir -p "$DEST"
    for it in "${ITEMS[@]}"; do
      # no build outputs: a stale binary built from the solution would pass the tests
      rsync -a --include='*.c' --include='*.h' --include='*.S' \
        --exclude='*.o' --exclude='*.d' --exclude='*.asm' --exclude='*.sym' \
        --exclude='fs.img' --exclude='kernel/kernel' --exclude='user/_*' --exclude='mkfs/mkfs' \
        --exclude='test_*' --exclude='conference_sim' --exclude='tests-out' \
        --exclude='.git*' --exclude='__pycache__' \
        "$REPO/$ROOT/$it" "$DEST/"
    done
    for f in "${FILES[@]}"; do
      git_ show "$START:$ROOT/$f" > "$DEST/$f"
    done
    echo "Fresh drill in $DEST. Files to complete (find the TODOs):"
    printf '  %s\n' "${FILES[@]}"
    echo "Then: bash \"$HERE/drill.sh\" test $n"
    ;;
  test)
    [ -d "$DEST" ] || { echo "no drill yet: bash drill.sh new $n"; exit 1; }
    case "$n" in
      1) cd "$DEST/tests"
         # ThreadSanitizer needs ASLR off
         setarch "$(uname -m)" -R ./run_tests.sh -d tests -c ;;
      2) cd "$DEST" && python3 check.py ;;
      3) cd "$DEST" && make -s clean >/dev/null && python3 "$HERE/xv6run.py" mprotecttest stacktest ;;
      4) cd "$DEST" && make -s clean >/dev/null && python3 "$HERE/xv6run.py" symlinktest bigfile ;;
    esac
    ;;
  answer)
    for f in "${FILES[@]}"; do
      diff -u --label "your drill: $f" --label "submitted: $f" \
        "$DEST/$f" "$REPO/$ROOT/$f" || true
    done
    ;;
  *) echo "usage: bash drill.sh new|test|answer 1|2|3|4"; exit 1 ;;
esac
