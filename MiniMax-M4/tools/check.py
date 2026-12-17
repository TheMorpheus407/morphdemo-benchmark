#!/usr/bin/env python3
"""tools/check.py -- verify the three MorphDemo executables.

    check.py [--no-run] [--no-escape]

Static checks (always):
  * the three files exist and are exactly 65,536 / 16,384 / 4,096 bytes;
  * each is a 64 bit x86-64 ELF executable with the nix-ld interpreter;
  * every DT_NEEDED entry is one of the runtime libraries that
    ENVIRONMENT.json lists for this machine (libz and friends are rejected);
  * nothing is imported that could open a socket, so the production cannot
    reach the network.

Dynamic checks (unless disabled):
  * each executable runs to its automatic end, exits with status 0 and takes
    between 50 and 70 seconds;
  * each executable terminates cleanly when Escape is delivered to its window.
"""
import os
import re
import struct
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BINS = [("morphdemo-64k", 65536), ("morphdemo-16k", 16384), ("morphdemo-4k", 4096)]
INTERP = "/lib64/ld-linux-x86-64.so.2"

# the runtime libraries ENVIRONMENT.json lists for this machine
ALLOWED = {
    "libSDL2-2.0.so.0", "libSDL3.so.0", "libglfw.so.3",
    "libGL.so.1", "libGLX.so.0", "libEGL.so.1", "libOpenGL.so.0",
    "libX11.so.6", "libxcb.so.1", "libXrandr.so.2", "libwayland-client.so.0",
    "libasound.so.2", "libpulse.so.0", "libpulse-simple.so.0", "libpipewire-0.3.so.0",
    "libcuda.so.1", "libvulkan.so.1",
    "libc.so.6", "libm.so.6", "ld-linux-x86-64.so.2",
}
# symbols that would let the production reach the network or spawn a helper
FORBIDDEN_SYMS = {
    "socket", "socketpair", "connect", "bind", "listen", "accept",
    "getaddrinfo", "gethostbyname", "gethostbyaddr", "inet_addr",
    "system", "popen", "execl", "execle", "execlp", "execv", "execve", "execvp",
    "posix_spawn", "fork", "vfork", "dlopen", "fopen", "open", "open64",
    "creat", "mmap",
}

fails = []


def check(ok, what):
    print("  %-4s %s" % ("ok" if ok else "FAIL", what))
    if not ok:
        fails.append(what)
    return ok


def readelf(path, *args):
    return subprocess.run(["readelf", *args, path], check=True,
                          capture_output=True, text=True).stdout


def static_checks(name, want):
    path = os.path.join(ROOT, name)
    print("%s" % name)
    if not check(os.path.isfile(path), "exists"):
        return
    size = os.path.getsize(path)
    check(size == want, "size is exactly %d bytes (got %d)" % (want, size))

    with open(path, "rb") as f:
        head = f.read(64)
    check(head[:4] == b"\x7fELF", "ELF magic")
    check(head[4] == 2 and head[5] == 1, "64 bit little endian")
    e_type, e_machine = struct.unpack_from("<HH", head, 16)
    check(e_type in (2, 3), "ELF type is EXEC or DYN (got %d)" % e_type)
    check(e_machine == 62, "machine is x86-64 (got %d)" % e_machine)

    out = readelf(path, "-lW")
    m = re.search(r"\[Requesting program interpreter: (\S+)\]", out)
    check(bool(m) and m.group(1) == INTERP, "interpreter is %s" % INTERP)

    out = readelf(path, "-dW")
    needed = re.findall(r"\(NEEDED\)\s+Shared library: \[(\S+)\]", out)
    check(bool(needed), "has DT_NEEDED entries (%s)" % ", ".join(needed))
    bad = [n for n in needed if n not in ALLOWED]
    check(not bad, "only allowed runtime libraries%s" %
          ("" if not bad else " (rejected: %s)" % ", ".join(bad)))

    out = readelf(path, "--dyn-syms")
    syms = set(re.findall(r"\s(\w+)@", out)) | set(re.findall(r"\s(\w+)\s*$", out, re.M))
    bad = sorted(s for s in syms if s in FORBIDDEN_SYMS)
    check(not bad, "imports nothing that opens files, sockets or processes%s" %
          ("" if not bad else " (rejected: %s)" % ", ".join(bad)))


def run_full(name):
    path = os.path.join(ROOT, name)
    print("%s: automatic termination" % name)
    t0 = time.time()
    try:
        p = subprocess.run([path], timeout=120, capture_output=True)
        rc = p.returncode
    except subprocess.TimeoutExpired:
        check(False, "finished within 120 s")
        return
    dt = time.time() - t0
    check(rc == 0, "exit status 0 (got %d)" % rc)
    check(50.0 <= dt <= 70.0, "runtime %.1f s is within 50..70 s" % dt)


def run_escape(name):
    path = os.path.join(ROOT, name)
    xkey = os.path.join(ROOT, "build", "xkey")
    print("%s: Escape" % name)
    if not os.path.isfile(xkey):
        check(False, "build/xkey exists (run 'make tools')")
        return
    t0 = time.time()
    p = subprocess.Popen([path], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    time.sleep(4.0)
    sent = subprocess.run([xkey, "Escape", "MORPH"], capture_output=True, text=True)
    try:
        rc = p.wait(timeout=20)
    except subprocess.TimeoutExpired:
        p.kill()
        check(False, "terminated within 20 s of Escape")
        return
    dt = time.time() - t0
    check(sent.returncode == 0, "Escape was delivered to the window")
    check(rc == 0, "exit status 0 after Escape (got %d)" % rc)
    check(dt < 20.0, "terminated %.1f s after start" % dt)


def main() -> int:
    args = set(sys.argv[1:])
    print("=== static ===")
    for name, want in BINS:
        static_checks(name, want)
    if "--no-run" not in args:
        if not os.environ.get("DISPLAY"):
            print("=== dynamic ===")
            print("  skip no DISPLAY in the environment")
        else:
            print("=== dynamic ===")
            for name, _ in BINS:
                run_full(name)
            if "--no-escape" not in args:
                for name, _ in BINS:
                    run_escape(name)
    print()
    if fails:
        print("check: %d FAILED" % len(fails))
        for f in fails:
            print("  - %s" % f)
        return 1
    print("check: all good")
    return 0


if __name__ == "__main__":
    sys.exit(main())
