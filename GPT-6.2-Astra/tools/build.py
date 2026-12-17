"""Compile a native show, embed its fragment shader and apply the release size."""
from pathlib import Path
import argparse
import json
import os
import shlex
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT / "build"
sys.dont_write_bytecode = True
sys.path.insert(0, str(ROOT / "src/four"))
from pack import build_outer, trim

SHOWS = {"16k": ("sixteen", 16384), "64k": ("sixtyfour", 65536)}


def include_dirs():
    # Prefer ordinary development includes, then installed Nix development outputs.
    flags = []
    for header, packages in [
        ("SDL2/SDL.h", ("sdl2-compat", "SDL2")),
        ("GL/gl.h", ("libglvnd",)),
    ]:
        paths = [Path("/usr/include") / header]
        for package in packages:
            paths.extend(sorted(Path("/nix/store").glob(f"*-{package}-*-dev/include/{header}")))
        installed = next((path for path in paths if path.is_file()), None)
        if not installed:
            raise SystemExit(f"Missing {header}. See the build command in README.md.")
        directory = installed.parent if header.startswith("SDL2/") else installed.parents[1]
        flags.extend(["-I", str(directory)])
    return flags


def compiler_env():
    tmp = BUILD / "tmp"
    tmp.mkdir(parents=True, exist_ok=True)
    return dict(os.environ, NIX_DONT_SET_RPATH="1", TMPDIR=str(tmp))


def build(size):
    name, budget = SHOWS[size]
    folder = ROOT / "src" / name
    work = BUILD / name
    work.mkdir(parents=True, exist_ok=True)
    source = (folder / "scene.frag").read_text()
    (work / "embedded.h").write_text("static const char shader_source[] =\n" +
        "\n".join(json.dumps(line) for line in source.splitlines(keepends=True)) + ";\n")
    elf = work / "untrimmed.elf"
    cc = shlex.split(os.environ.get("CC", "cc"))
    subprocess.run([*cc, "-std=gnu11", "-Os", "-fno-math-errno", "-ffunction-sections",
                    "-fdata-sections", "-fno-asynchronous-unwind-tables", "-fno-unwind-tables",
                    "-fno-stack-protector", "-fno-ident",
                    *include_dirs(), "-I", str(folder), "-I", str(work),
                    str(ROOT / "src/common/host.c"), str(folder / "music.c"),
                    "-L/run/current-system/sw/share/nix-ld/lib", "-lSDL2", "-lGL", "-lEGL", "-lm",
                    "-Wl,--dynamic-linker=/lib64/ld-linux-x86-64.so.2,--build-id=none,--gc-sections,-z,noseparate-code,-z,norelro",
                    "-s", "-o", str(elf)], check=True, env=compiler_env())
    subprocess.run(["patchelf", "--remove-rpath", elf], check=True, env=compiler_env())
    raw = trim(elf)
    if size == "16k":
        raw = build_outer(raw, work / "packed")
    print(f"{name}: {len(raw)} bytes in ELF segments, padded to {budget}")
    if len(raw) > budget:
        raise SystemExit(f"ELF exceeds {size} budget by {len(raw) - budget} bytes")
    out = ROOT / f"morphdemo-{size}"
    tmp = work / (out.name + ".tmp")
    tmp.write_bytes(raw + bytes(budget - len(raw)))
    tmp.chmod(0o755)
    tmp.replace(out)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("size", choices=SHOWS)
    build(parser.parse_args().size)
