#!/usr/bin/env python3
"""mk4.py out.exe builddir objects... -- pack-options : link the 4k payload so that it ends at 0x810000, pack it, assemble the final 4096-byte ELF"""
import subprocess, sys, os
root = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); env = dict(os.environ, NIX_HARDENING_ENABLE=""); run = lambda *a: subprocess.check_call(a, env=env)
i = sys.argv.index("--"); out, bd, objs, opts = sys.argv[1], sys.argv[2], sys.argv[3:i], sys.argv[i + 1:]
def link(base):
    ld = open(root + "/src/common/payload.ld").read().replace("0x800000", hex(base)); open(bd + "/payload.ld", "w").write(ld)
    run("ld", "-z", "noexecstack", "--no-warn-rwx-segments", "-T", bd + "/payload.ld", *objs, "-o", bd + "/payload.elf"); run("objcopy", "-O", "binary", "-j", ".payload", bd + "/payload.elf", bd + "/payload.bin")
    return os.path.getsize(bd + "/payload.bin")
n = link(0x800000); m = link(0x810000 - n); assert n == m, (n, m)
run(root + "/build/pack", bd + "/payload.bin", bd, "-S", "-n", "14", *opts)
pk = os.path.getsize(bd + "/packed.bin"); r = subprocess.run(["gcc", "-c", "-Wa,-I" + bd, root + "/src/4k/stub4.S", "-o", bd + "/stub.o"], env=env, capture_output=True, text=True)
if r.returncode:  # .org moved backwards : too big.  assemble without the limit to learn by how much
    s = open(root + "/src/4k/stub4.S").read().replace(".org hdr+4096-65", ""); open(bd + "/big.S", "w").write(s); run("gcc", "-c", "-Wa,-I" + bd, bd + "/big.S", "-o", bd + "/stub.o")
    run("ld", "-Ttext=0x400000", "-e", "_start", "-T", root + "/src/common/stub.ld", bd + "/stub.o", "-o", bd + "/stub.elf"); run("objcopy", "-O", "binary", "-j", ".text", bd + "/stub.elf", bd + "/stub.bin"); z = os.path.getsize(bd + "/stub.bin"); print("*** 4k is %d bytes too big (stub+header %d, payload %d)" % (z - 4096, z - pk, pk)); sys.exit(1)
run("ld", "-Ttext=0x400000", "-e", "_start", "-T", root + "/src/common/stub.ld", bd + "/stub.o", "-o", bd + "/stub.elf"); run("objcopy", "-O", "binary", "-j", ".text", bd + "/stub.elf", bd + "/stub.bin")
d = open(bd + "/stub.bin", "rb").read(); assert len(d) == 4096, len(d)
sym = dict((l.split()[2], int(l.split()[0], 16)) for l in subprocess.check_output(["nm", bd + "/stub.elf"], env=env, text=True).splitlines() if len(l.split()) == 3)
print("4k: header+depacker %d, payload %d, free %d" % (4096 - (sym["dyn"] - sym["stream"]), pk, sym["dyn"] - sym["streamend"]))
open(out + ".tmp", "wb").write(d); os.chmod(out + ".tmp", 0o755); os.replace(out + ".tmp", out)
