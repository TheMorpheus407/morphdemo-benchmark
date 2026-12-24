#!/usr/bin/env python3
"""glslmin - small scope-aware GLSL minifier written for MorphDemo.

* strips comments/whitespace, shortens number literals
* renames every user identifier; locals of different functions share the same short names, and a
  local may reuse the name of any global that its function does not touch
* resolves  //!include file   and   //!define NAME value  (textual constant)  before minification
Conventions expected from the sources: a local never shadows a global; identifiers that must survive
are listed in //!keep a b c
"""
import re, sys, os
from collections import Counter, defaultdict

RESERVED = set("""
main attribute const uniform varying buffer shared coherent volatile restrict readonly writeonly atomic_uint layout centroid flat smooth
noperspective patch sample break continue do for while switch case default if else subroutine in out inout void true false invariant precise
discard return struct precision highp mediump lowp float double int uint bool
vec2 vec3 vec4 dvec2 dvec3 dvec4 ivec2 ivec3 ivec4 uvec2 uvec3 uvec4 bvec2 bvec3 bvec4
mat2 mat3 mat4 mat2x2 mat2x3 mat2x4 mat3x2 mat3x3 mat3x4 mat4x2 mat4x3 mat4x4
sampler1D sampler2D sampler3D samplerCube sampler2DShadow sampler2DArray sampler2DMS usampler2D isampler2D usampler3D samplerBuffer usamplerBuffer
image1D image2D image3D image2DArray uimage2D uimage3D iimage2D uimageBuffer imageBuffer
radians degrees sin cos tan asin acos atan sinh cosh tanh asinh acosh atanh pow exp log exp2 log2 sqrt inversesqrt abs sign floor trunc round
roundEven ceil fract mod modf min max clamp mix step smoothstep isnan isinf floatBitsToInt floatBitsToUint intBitsToFloat uintBitsToFloat fma
frexp ldexp packUnorm2x16 packSnorm2x16 packUnorm4x8 packSnorm4x8 unpackUnorm2x16 unpackSnorm2x16 unpackUnorm4x8 unpackSnorm4x8 packHalf2x16
unpackHalf2x16 length distance dot cross normalize faceforward reflect refract matrixCompMult outerProduct transpose determinant inverse
lessThan lessThanEqual greaterThan greaterThanEqual equal notEqual any all not uaddCarry usubBorrow umulExtended imulExtended bitfieldExtract
bitfieldInsert bitfieldReverse bitCount findLSB findMSB textureSize textureQueryLod textureQueryLevels texture textureProj textureLod
textureOffset texelFetch texelFetchOffset textureLodOffset textureGrad textureGather atomicAdd atomicMin atomicMax atomicAnd atomicOr atomicXor
atomicExchange atomicCompSwap imageSize imageLoad imageStore imageAtomicAdd imageAtomicMin imageAtomicMax imageAtomicExchange imageAtomicCompSwap
dFdx dFdy fwidth EmitVertex EndPrimitive barrier memoryBarrier memoryBarrierBuffer memoryBarrierImage memoryBarrierShared groupMemoryBarrier
index binding location std140 std430 local_size_x local_size_y local_size_z rgba32f rgba16f rg32f rg16f r32f r16f r32ui rgba8 r8 rgba16 r11f_g11f_b10f rgba8ui r16ui rg32ui rgba32ui r8ui offset points point_size
triangles triangle_strip line_strip lines max_vertices early_fragment_tests origin_upper_left
define ifdef ifndef endif undef version extension enable require core compatibility
""".split())
TOK = re.compile(r"""(?P<pp>\#[^\n]*(?:\\\n[^\n]*)*)|(?P<num>(?:\d+\.\d*|\.\d+)(?:[eE][+-]?\d+)?[fF]?|0[xX][0-9a-fA-F]+[uU]?|\d+[eE][+-]?\d+|\d+[uU]?)
|(?P<id>[A-Za-z_]\w*)|(?P<op><<=|>>=|\+\+|--|<<|>>|<=|>=|==|!=|&&|\|\||\^\^|\+=|-=|\*=|/=|%=|&=|\|=|\^=|[-+*/%<>=!&|^~?:;,.(){}\[\]])|(?P<ws>\s+)""", re.M | re.X)

def preprocess(path, seen=None):
    out = []
    for line in open(path):
        m = re.match(r"\s*//!include\s+(\S+)", line)
        out.append(preprocess(os.path.join(os.path.dirname(path), m.group(1))) if m else line)
    return "".join(out)

def num(s):
    if s[-1] in "fF" and not s.startswith("0x"): s = s[:-1]
    if re.match(r"0[xX]", s): 
        u = s[-1] in "uU"; v = int(s.rstrip("uU"), 16); d = "%d" % v; h = "0x%x" % v
        return (d if len(d) <= len(h) else h) + ("u" if u else "")
    if "." not in s and "e" not in s.lower(): return s
    m = re.match(r"(\d*)\.?(\d*)(?:[eE]([+-]?\d+))?$", s); a, b, e = m.group(1).lstrip("0"), m.group(2).rstrip("0"), int(m.group(3) or 0)
    if "." not in s:  return "%se%d" % (a or "0", e)
    if not a and not b: return "0."
    c = [a + "." + b + ("e%d" % e if e else "")]
    if e == 0 and not a and b.startswith("00"): c.append("%de-%d" % (int(b), len(b)))
    if e == 0 and a and not b and a.endswith("000"): k = len(a) - len(a.rstrip("0")); c.append("%se%d" % (a[:-k], k))
    return min(c, key=len)

def lex(src):
    pos, toks = 0, []
    while pos < len(src):
        m = TOK.match(src, pos)
        if not m: raise SystemExit("glslmin: cannot lex at: %r" % src[pos:pos + 40])
        k = m.lastgroup; v = m.group(); pos = m.end()
        if k != "ws": toks.append([k, v])
    return toks

def names():
    A = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ"
    for c in A: yield c
    for c in A:
        for d in A + "0123456789":
            if c + d not in RESERVED: yield c + d

def parse(src, keep):
    """-> token list; macros become ["def", (name, params, body)]"""
    subst = re.findall(r"//!define\s+(\w+)\s+([^\n]+)", src)
    src = re.sub(r"/\*.*?\*/", " ", src, flags=re.S); src = re.sub(r"//[^\n]*", "", src)
    for a, b in subst: src = re.sub(r"\b%s\b" % a, b.strip(), src)
    out = []
    for k, v in lex(src):
        if k == "pp":
            v = v.strip().replace("\\\n", " ")
            m = re.match(r"#\s*define\s+(\w+)(\([^)]*\))?\s*(.*)$", v, re.S)
            if m: out.append(["def", (m.group(1), lex(m.group(2) or ""), lex(m.group(3)))])
            else: out.append(["pp", re.sub(r"\s+", " ", v)])
        else: out.append([k, v])
    return out

def minify_set(srcs, keep=(), rename=True, perm=None, common=True):
    """minify several shaders together.  With common=True srcs[0] is a prefix shared by all the others."""
    keep = set(keep)
    for src in srcs:
        for m in re.finditer(r"//!keep\s+([^\n]*)", src): keep |= set(m.group(1).split())
    parts = [parse(s, keep) for s in srcs]
    fields = set(); F = Counter()
    for toks in parts: # struct fields
        i = 0
        while i < len(toks):
            if toks[i] == ["id", "struct"]:
                j = i
                while toks[j][1] != "{": j += 1
                while toks[j][1] != "}":
                    if toks[j][0] == "id" and toks[j][1] not in RESERVED and toks[j + 1][1] in (";", ",", "["): fields.add(toks[j][1])
                    j += 1
                i = j
            i += 1
    isuser = lambda s: s not in RESERVED and not s.startswith("gl_") and s not in keep
    globs = [] # depth-0 identifiers and interface block members of every part
    for toks in parts:
        glob = set(); d = p = 0; infn = False
        for i, tk in enumerate(toks):
            t, v = tk[0], tk[1]
            if t == "def": glob.add(v[0]); continue
            if t == "op":
                if v == "{":
                    if d == 0: infn = toks[i - 1][1] == ")"
                    d += 1
                elif v == "}": d -= 1
                elif v == "(": p += 1
                elif v == ")": p -= 1
            if t == "id" and isuser(v) and toks[i - 1][1] != "." and v not in fields and ((d == 0 and p == 0) or (d > 0 and not infn)): glob.add(v)
        globs.append(glob)
    if common:
        for g in globs[1:]: g -= globs[0]
    cnt = Counter(); used = []; musers = {}
    for pi, toks in enumerate(parts):
        def gkey(v): return ("G", 0, v) if common and v in globs[0] else ("G", pi, v) if v in globs[pi] else None
        d = p = 0; infn = False; fn = -1
        def visit(tk, prevv, fn):
            v = tk[1]
            if prevv == "." or not isuser(v):
                if v in fields and prevv == ".": tk[0] = "field"; F[v] += 1
                return
            k = gkey(v)
            if v in fields and k is None and d > 0 and not infn: tk[0] = "field"; F[v] += 1; return
            k = k or ("L", (pi, fn), v); tk.append(k); cnt[k] += 1
            if fn >= 0: used[fn].add(k)
        for i, tk in enumerate(toks):
            t = tk[0]
            if t == "def":
                name, params, body = tk[1]; k = gkey(name); cnt[k] += 1; used.append(set()); pv = None
                for x in params + body:
                    if x[0] == "id": visit(x, pv, len(used) - 1)
                    pv = x[1]
                musers[k] = {x[2] for x in body if len(x) > 2 and x[2][0] == "G"}; tk.append(k)
            elif t == "op":
                v = tk[1]
                if v == "{":
                    if d == 0: infn = toks[i - 1][1] == ")"
                    d += 1
                elif v == "}": d -= 1
                elif v == "(":
                    if p == 0 and d == 0: fn = len(used); used.append(set())
                    p += 1
                elif v == ")": p -= 1
                elif v == ";" and d == 0: fn = -1
            elif t == "id": visit(tk, toks[i - 1][1] if i else None, fn)
    mp = {}
    if rename:
        for u in used: # macro bodies expand inside other functions
            ch = True
            while ch:
                ch = False
                for k in list(u):
                    if k in musers and not musers[k] <= u: u |= musers[k]; ch = True
        conf = defaultdict(set); gs = [k for k in cnt if k[0] == "G"]
        for g in gs:
            for h in gs:
                if g != h and (g[1] == h[1] or (common and 0 in (g[1], h[1]))): conf[g].add(h)
        for u in used:
            for a in u: conf[a] |= u - {a}
        pool = [b for a, b in zip(range(3000), names())]
        if perm: pool = list(perm) + pool[len(perm):]
        pool = [c for c in pool if c not in keep]
        for k in sorted(cnt, key=lambda k: (-cnt[k], str(k))):
            bad = {mp[c] for c in conf[k] if c in mp}; mp[k] = next(c for c in pool if c not in bad)
    fmap = {}
    fp = [c for c in names() if len(c) == 1 and c not in "xyzwrgbastpq"]
    for i, (f, _) in enumerate(F.most_common()): fmap[f] = fp[i]
    def emit(tk):
        if len(tk) > 2: return mp.get(tk[2], tk[1])
        if tk[0] == "field": return fmap.get(tk[1], tk[1])
        if tk[0] == "num": return num(tk[1])
        return tk[1]
    def join(seq):
        s = ""
        for tk in seq:
            v = emit(tk)
            if s and v:
                a, b = s[-1], v[0]
                if (a.isalnum() or a == "_") and (b.isalnum() or b == "_"): s += " "
                elif a in "+-" and b == a: s += " "
                elif a == "." and b.isdigit() and tk[0] == "num": s += " "
                elif a.isalnum() and b == "." and tk[0] == "num": s += " "
            s += v
        return s
    outs = []
    for toks in parts:
        res = ""; run = []
        for tk in toks + [["pp", ""]]:
            if tk[0] in ("pp", "def"):
                res += join(run); run = []
                if tk[0] == "pp" and not tk[1]: break
                if res and not res.endswith("\n"): res += "\n"
                if tk[0] == "pp": res += tk[1] + "\n"
                else: name, params, body = tk[1]; res += "#define " + mp.get(tk[2], name) + join(params) + " " + join(body) + "\n"
            else: run.append(tk)
        outs.append(res.strip("\n") + ("\n" if res.rstrip("\n").split("\n")[-1].startswith("#") else ""))
    return outs

def minify(src, keep=(), rename=True, perm=None): return minify_set([src], keep, rename, perm, False)[0]

if __name__ == "__main__":
    args = [a for a in sys.argv[1:] if not a.startswith("-")]
    s = minify(preprocess(args[0]), rename="-n" not in sys.argv)
    (open(args[1], "w") if len(args) > 1 else sys.stdout).write(s)
