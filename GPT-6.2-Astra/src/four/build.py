"""Build the graphics/synth ELF, compress it, link the freestanding outer ELF."""
import json
import os
import re
import subprocess
import sys
from pathlib import Path

sys.dont_write_bytecode = True
from pack import trim, build_outer

src = Path(__file__).resolve().parent
root = src.parent.parent
work = root / '.build/four'
work.mkdir(parents=True, exist_ok=True)
os.environ['TMPDIR'] = str(work)
os.chdir(work)


def run(*args):
    subprocess.run(args, check=True)


def shader(path):
    source = re.sub(r'//[^\n]*', '', path.read_text())
    head, source = source.split('\n', 1)
    keywords = re.findall(r'\b[a-zA-Z_]\w*\b', source)
    user = set(re.findall(r'\b(?:float|int|vec[23]|ivec2|mat2)\s+(\w+)', source))
    # More than one variable can be declared after a type.
    user.update('band corner'.split())
    user -= {'T','A','P','S'}
    available = (v for v in 'abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ' if v not in keywords)
    rename = {k:v for k,v in zip(sorted((k for k in user if len(k)>1),key=lambda k:(-keywords.count(k),k)),available)}
    source = re.sub(r'\b\w+\b',lambda m:rename.get(m[0],m[0]),source)
    source = re.sub(r'\s+', ' ', source)
    source = re.sub(r'\s*([+*/=()<>,;:?{}\[\]|&%-])\s*', r'\1', source)
    return head+'\n'+source.strip()


Path('shaders.h').write_text(''.join(f'static const char {ext}[] = {json.dumps(shader(src/("sculpture."+ext)))};\n' for ext in ('vert','frag')))
flags = ['-Oz','-nostdlib','-fno-pie','-fno-plt','-fno-stack-protector','-fno-asynchronous-unwind-tables','-fno-ident','-ffreestanding','-ffast-math','-fcf-protection=none']
run('gcc', *flags,'-I.', '-c', src/'demo.c','-o','demo.o')
libs = os.environ.get('NIX_LD_LIBRARY_PATH','/run/current-system/sw/share/nix-ld/lib').split(':')[0]
run('ld','-s','--build-id=none','-T',src/'inner.ld','-z','noseparate-code','-z','max-page-size=0x1000','--allow-shlib-undefined','--hash-style=gnu','--dynamic-linker','/lib64/ld-linux-x86-64.so.2','-L'+libs,'-o','inner','demo.o','-l:libSDL2-2.0.so.0','-l:libGL.so.1','-l:libm.so.6','-l:libc.so.6')
inner = trim('inner')
body = build_outer(inner,work)
print(f'4K native image {len(inner)}, compressed {Path("payload").stat().st_size}, executable {len(body)} bytes.',flush=True)
if len(body) > 4096:
    raise SystemExit(f'{len(body)-4096} bytes over budget')
path=root/'morphdemo-4k'
path.write_bytes(body.ljust(4096,b'\0'))
path.chmod(0o755)
