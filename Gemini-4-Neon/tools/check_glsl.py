#!/usr/bin/env python3
"""Compile-check GLSL shaders on the real OpenGL 4.5 RTX 5090 driver."""
import ctypes
import os
import sys

def check_shaders(items: list[tuple[str, str]]) -> int:
    # Ensure nix-ld libs are visible when invoked under Nix python
    sdl = ctypes.CDLL("/run/current-system/sw/share/nix-ld/lib/libSDL2-2.0.so.0")
    sdl.SDL_CreateWindow.argtypes = [ctypes.c_char_p, ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.c_uint32]
    sdl.SDL_CreateWindow.restype = ctypes.c_void_p
    sdl.SDL_GL_CreateContext.argtypes = [ctypes.c_void_p]
    sdl.SDL_GL_CreateContext.restype = ctypes.c_void_p
    sdl.SDL_GL_GetProcAddress.argtypes = [ctypes.c_char_p]
    sdl.SDL_GL_GetProcAddress.restype = ctypes.c_void_p
    sdl.SDL_GL_DeleteContext.argtypes = [ctypes.c_void_p]
    sdl.SDL_DestroyWindow.argtypes = [ctypes.c_void_p]

    if sdl.SDL_Init(0x20) != 0:
        print("SDL_Init failed", file=sys.stderr)
        return 1
    sdl.SDL_GL_SetAttribute(17, 4)
    sdl.SDL_GL_SetAttribute(18, 5)
    sdl.SDL_GL_SetAttribute(21, 1)
    win = sdl.SDL_CreateWindow(b"check", 0, 0, 64, 64, 0x2 | 0x8)
    ctx = sdl.SDL_GL_CreateContext(win)

    glCreateShader = ctypes.CFUNCTYPE(ctypes.c_uint, ctypes.c_uint)(sdl.SDL_GL_GetProcAddress(b"glCreateShader"))
    glShaderSource = ctypes.CFUNCTYPE(None, ctypes.c_uint, ctypes.c_int, ctypes.POINTER(ctypes.c_char_p), ctypes.c_void_p)(sdl.SDL_GL_GetProcAddress(b"glShaderSource"))
    glCompileShader = ctypes.CFUNCTYPE(None, ctypes.c_uint)(sdl.SDL_GL_GetProcAddress(b"glCompileShader"))
    glGetShaderiv = ctypes.CFUNCTYPE(None, ctypes.c_uint, ctypes.c_uint, ctypes.POINTER(ctypes.c_int))(sdl.SDL_GL_GetProcAddress(b"glGetShaderiv"))
    glGetShaderInfoLog = ctypes.CFUNCTYPE(None, ctypes.c_uint, ctypes.c_int, ctypes.POINTER(ctypes.c_int), ctypes.c_char_p)(sdl.SDL_GL_GetProcAddress(b"glGetShaderInfoLog"))

    types = {"vert": 0x8B31, "frag": 0x8B30, "comp": 0x91B9}
    ok_all = True
    for stype, path in items:
        with open(path, "rb") as f:
            src = f.read()
        sh = glCreateShader(types[stype])
        c_src = ctypes.c_char_p(src)
        glShaderSource(sh, 1, ctypes.byref(c_src), None)
        glCompileShader(sh)
        st = ctypes.c_int(0)
        glGetShaderiv(sh, 0x8B81, ctypes.byref(st))
        log = ctypes.create_string_buffer(4096)
        ll = ctypes.c_int(0)
        glGetShaderInfoLog(sh, 4096, ctypes.byref(ll), log)
        msg = log.value.decode("utf-8", "replace").strip()
        if st.value != 1:
            print(f"FAIL [{stype}] {path}:\n{msg}", file=sys.stderr)
            ok_all = False
        else:
            print(f"OK   [{stype}] {path}" + (f" (log: {msg})" if msg else ""))

    sdl.SDL_GL_DeleteContext(ctx)
    sdl.SDL_DestroyWindow(win)
    sdl.SDL_Quit()
    return 0 if ok_all else 1


if __name__ == "__main__":
    args = sys.argv[1:]
    if not args or len(args) % 2 != 0:
        print(f"Usage: {sys.argv[0]} vert a.vert frag b.frag [comp c.comp ...]")
        sys.exit(2)
    sys.exit(check_shaders(list(zip(args[0::2], args[1::2]))))
