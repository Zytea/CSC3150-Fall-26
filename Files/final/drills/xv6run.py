#!/usr/bin/env python3
"""Boot xv6 with `make qemu`, run each shell command in turn, echo the console, then stop QEMU.

usage (from an xv6 tree): python3 xv6run.py cmd1 cmd2 ...
"""
import os
import select
import subprocess
import sys
import time

BOOT_TIMEOUT = 300   # build + boot
CMD_TIMEOUT = 1200   # bigfile writes 131,338 blocks: slow under QEMU


def main():
    proc = subprocess.Popen(["make", "qemu", "CPUS=1"], stdin=subprocess.PIPE,
                            stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    seen = b""

    def wait_for(marker, timeout):
        nonlocal seen
        end = time.time() + timeout
        while time.time() < end:
            ready, _, _ = select.select([proc.stdout], [], [], 0.5)
            if not ready:
                continue
            chunk = os.read(proc.stdout.fileno(), 4096)
            if not chunk:
                return False
            sys.stdout.write(chunk.decode(errors="replace"))
            sys.stdout.flush()
            seen += chunk
            if marker in seen:
                return True
        return False

    ok = wait_for(b"$ ", BOOT_TIMEOUT)
    for cmd in sys.argv[1:]:
        if not ok:
            break
        seen = b""
        proc.stdin.write(cmd.encode() + b"\n")
        proc.stdin.flush()
        ok = wait_for(b"\n$ ", CMD_TIMEOUT)
    try:
        proc.stdin.write(b"\x01x")  # Ctrl-A x: quit QEMU
        proc.stdin.flush()
        proc.wait(timeout=10)
    except Exception:
        proc.kill()
    print("\n[xv6run] " + ("finished" if ok else "timed out or QEMU stopped early"))


if __name__ == "__main__":
    main()
