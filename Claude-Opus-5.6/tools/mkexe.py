#!/usr/bin/env python3
"""mkexe.py payload.bin out.exe size builddir [pack options] - pack, assemble the stub, pad to the exact size"""
import subprocess, sys, os
payload, out, size, bd = sys.argv[1], sys.argv[2], int(sys.argv[3]), sys.argv[4]; root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
env = dict(os.environ, NIX_HARDENING_ENABLE="")
subprocess.check_call([root + "/build/pack", payload, bd] + sys.argv[5:])
subprocess.check_call(["gcc", "-c", "-I", bd, "-Wa,-I" + bd, "-Wa,--defsym,FILESIZE=%d" % size, root + "/src/common/stub.S", "-o", bd + "/stub.o"], env=env)
subprocess.check_call(["ld", "-Ttext=0x400000", "-e", "_start", "-z", "noexecstack", "-T", root + "/src/common/stub.ld", bd + "/stub.o", "-o", bd + "/stub.elf"], env=env)
subprocess.check_call(["objcopy", "-O", "binary", "-j", ".text", bd + "/stub.elf", bd + "/stub.bin"], env=env)
d = open(bd + "/stub.bin", "rb").read(); pk = os.path.getsize(bd + "/packed.bin")
print("%s: header+depacker %d, packed payload %d, total %d of %d (%d free)" % (os.path.basename(out), len(d) - pk, pk, len(d), size, size - len(d)))
if len(d) > size: print("*** TOO BIG by %d bytes" % (len(d) - size)); size = len(d); 
tmp = out + ".tmp"; open(tmp, "wb").write(d + bytes(size - len(d))); os.chmod(tmp, 0o755); os.replace(tmp, out)
