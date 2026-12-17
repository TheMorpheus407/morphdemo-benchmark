"""Link the decoder, add one ELF64 segment, and pad to the target size."""
from pathlib import Path
from struct import pack,unpack_from
import subprocess as sp
import sys
exe, limit, dest = sys.argv[1:]
def run(*args, **kw):
    return sp.run(args, check=True, **kw)
payload=bytearray(Path(exe).read_bytes())
# Strip the unused section index while keeping all program segments.
end=0
for i in range(unpack_from('<H',payload,56)[0]):
    _,_,off,_,_,n=unpack_from('<IIQQQQ',payload,64+56*i)
    end=max(end,off+n)
del payload[end:]
payload[40:48]=bytes(8)
payload[58:64]=bytes(6)
compressed=run('.build/encode',input=payload,stdout=sp.PIPE).stdout
run('ld','-T','common/pack.ld','--defsym=size='+str(end),'.build/start.o','.build/range.o','-o',exe+'.stub')
stub=Path(exe+'.stub').read_bytes()
length=120+len(stub)+len(compressed)
elf=pack('<16sHHIQQQIHHHHHH',b'\x7fELF\2\1\1',2,62,1,0x400078,64,0,0,64,56,1,0,0,0)
elf+=pack('<II6Q',1,7,0,0x400000,0x400000,length,80<<20,4096)
print(f'{dest}: {end} -> {len(compressed)} + {120+len(stub)} loader = {length} ({int(limit)-length} spare)',flush=True)
if length > int(limit): sys.exit('Over budget')
Path(dest).write_bytes((elf+stub+compressed).ljust(int(limit),b'\0'))
Path(dest).chmod(0o755)
