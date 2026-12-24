#!/usr/bin/env python3
"""verify.py [escape|trace|run]... - checks the three final executables on the current X display (all checks by default).
  static : exact size, ELF header, needed libraries       escape : a real X11 Escape key press ends the program with exit code 0
  trace  : strace - no exec, no network, no reads of anything but system files      run : plays from start to end within 50..70 s"""
import ctypes as C, glob, os, re, struct, subprocess, sys, time
from concurrent.futures import ThreadPoolExecutor
root = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); os.chdir(root)
SIZE = {"morphdemo-64k": 65536, "morphdemo-16k": 16384, "morphdemo-4k": 4096}; bad = []
def report(ok, what, info=""): print("%-4s %s %s" % ("ok" if ok else "FAIL", what, info), flush=True); ok or bad.append(what)
def static():
    for n, z in SIZE.items():
        d = open(n, "rb").read(); report(len(d) == z, n, "%d bytes" % len(d))
        ty, mach = struct.unpack("<HH", d[16:20]); report(d[:4] == b"\x7fELF" and d[4] == 2 and mach == 62 and os.access(n, os.X_OK), n, "native x86-64 ELF executable")
        report(d.count(b".so") == 3 and b"libSDL2-2.0.so.0\0" in d and b"libGL.so.1\0" in d and b"/lib64/ld-linux-x86-64.so.2\0" in d, n, "links libSDL2-2.0.so.0 and libGL.so.1 only")
XTST = glob.glob("/run/current-system/sw/share/nix-ld/lib/libXtst.so.6") + glob.glob("/nix/store/*-libxtst-*/lib/libXtst.so.6") # only for injecting a key press
def key_escape():
    x = C.CDLL("/run/current-system/sw/share/nix-ld/lib/libX11.so.6"); t = C.CDLL(XTST[0]); x.XOpenDisplay.restype = C.c_void_p; d = C.c_void_p(x.XOpenDisplay(None)); k = x.XKeysymToKeycode(d, C.c_ulong(0xFF1B))
    for down in (1, 0): t.XTestFakeKeyEvent(d, k, down, C.c_ulong(0)); x.XFlush(d); time.sleep(.08)
    x.XCloseDisplay(d)
def escape():
    if not XTST: return print("skip escape : libXtst not found on this system")
    for n in SIZE:
        t = time.time(); p = subprocess.Popen(["./" + n]); time.sleep(9); alive = p.poll() is None; key_escape(); k = time.time()
        try: rc = p.wait(10)
        except subprocess.TimeoutExpired: p.kill(); rc = "still running"
        report(alive and rc == 0, n, "Escape after %.0f s: exit code %s, %.2f s after the key" % (k - t, rc, time.time() - k))
def trace():
    def one(n):
        log = "build/%s.strace" % n; subprocess.run(["timeout", "-s", "KILL", "12", "strace", "-f", "-o", log, "-e", "trace=openat,open,execve,execveat,fork,vfork,clone,clone3,connect,socket,memfd_create", "./" + n]); s = open(log).read()
        ex = re.findall(r"exec\w*\(\"([^\"]*)", s); inet = re.findall(r"connect\([^\n]*AF_INET[^\n]*", s); files = set(re.findall(r"open(?:at)?\((?:AT_FDCWD, )?\"([^\"]+)\"[^\n]*= \d", s))
        odd = [f for f in files if not re.match(r"/(nix|proc|sys|dev|etc|run|lib64|usr|tmp|var)\b", f) and "/.cache/" not in f and "/.config/" not in f and "/.Xauthority" not in f and "/.nv" not in f and "mesa_shader_cache" not in f]
        forks = [l for l in s.splitlines() if re.search(r"\b(v?fork)\(|clone3?\(", l) and "CLONE_THREAD" not in l]
        return n, ex, inet, odd, forks, len(files)
    with ThreadPoolExecutor(3) as e:
        for n, ex, inet, odd, forks, nf in e.map(one, SIZE):
            report(len(ex) == 1, n, "no other program is executed"); report(not forks, n, "no child processes %s" % forks[:1]); report(not inet, n, "no network connections"); report(not odd, n, "opens only system libraries, drivers and caches (%d files) %s" % (nf, odd[:3]))
def run():
    def one(n): t = time.time(); r = subprocess.run(["timeout", "100", "./" + n]).returncode; return n, r, time.time() - t
    with ThreadPoolExecutor(3) as e:
        for n, r, t in e.map(one, SIZE): report(r == 0 and 50 <= t <= 70, n, "complete run: %.1f s, exit code %d" % (t, r))
static(); [globals()[f]() for f in (sys.argv[1:] or ["escape", "trace", "run"]) if f != "static"]
print("\nall checks passed" if not bad else "\nFAILED: %d" % len(bad)); sys.exit(bool(bad))
