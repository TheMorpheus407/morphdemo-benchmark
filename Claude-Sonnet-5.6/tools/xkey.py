#!/usr/bin/env python3
"""Test helper: press a key on the X display after a delay (XTEST).

usage: xkey.py SECONDS [KEYSYM]      (default keysym: 0xff1b = Escape)
"""
import ctypes as C
import glob
import sys
import time

def load(name):
    pkg, lib = name
    found = sorted(glob.glob(f"/nix/store/*-{pkg}-*/lib/{lib}"))
    return C.CDLL(found[0])


x11 = load(("libx11", "libX11.so.6"))
xtst = load(("libxtst", "libXtst.so.6"))
x11.XOpenDisplay.restype = C.c_void_p
x11.XKeysymToKeycode.argtypes = [C.c_void_p, C.c_ulong]
xtst.XTestFakeKeyEvent.argtypes = [C.c_void_p, C.c_uint, C.c_int, C.c_ulong]
x11.XFlush.argtypes = [C.c_void_p]
x11.XSync.argtypes = [C.c_void_p, C.c_int]

delay = float(sys.argv[1])
keysym = int(sys.argv[2], 0) if len(sys.argv) > 2 else 0xFF1B
time.sleep(delay)
dpy = x11.XOpenDisplay(None)
if not dpy:
    sys.exit("cannot open display")
code = x11.XKeysymToKeycode(dpy, keysym)
xtst.XTestFakeKeyEvent(dpy, code, 1, 0)
xtst.XTestFakeKeyEvent(dpy, code, 0, 0)
x11.XSync(dpy, 0)
print("sent keycode", code, flush=True)
