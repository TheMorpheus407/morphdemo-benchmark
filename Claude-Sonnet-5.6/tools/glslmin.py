"""Small GLSL minifier: strips comments/whitespace and renames user identifiers.

Several sources are minified together so that they share one rename table
(strings that end up in the same program must agree on names).  Identifiers
after '.' (swizzles, .length()) and all GLSL keywords/builtins are kept.
"""
import re
from collections import Counter

KEEP = set("""
void float int uint bool double vec2 vec3 vec4 ivec2 ivec3 ivec4 uvec2 uvec3 uvec4 bvec2 bvec3 bvec4 mat2 mat3 mat4
sampler2D sampler3D image2D image3D uimage2D iimage2D rgba32f rgba16f rgba8 r32ui r32f
if else for while do return break continue switch case default discard struct const in out inout uniform buffer
layout std430 std140 binding location local_size_x local_size_y local_size_z flat smooth readonly writeonly coherent
restrict volatile shared precision highp mediump lowp true false main version define ifdef ifndef endif
abs sin cos tan asin acos atan sinh cosh tanh exp log exp2 log2 pow sqrt inversesqrt sign floor ceil trunc round
roundEven fract mod modf min max clamp mix step smoothstep length distance dot cross normalize reflect refract
faceforward radians degrees any all not lessThan greaterThan lessThanEqual greaterThanEqual equal notEqual
matrixCompMult outerProduct transpose determinant inverse texture textureLod texelFetch textureSize textureGrad
imageLoad imageStore imageSize imageAtomicAdd imageAtomicMin imageAtomicMax imageAtomicExchange
atomicAdd atomicMin atomicMax atomicAnd atomicOr atomicXor atomicExchange atomicCompSwap
barrier memoryBarrier memoryBarrierShared memoryBarrierBuffer groupMemoryBarrier
dFdx dFdy fwidth floatBitsToUint floatBitsToInt uintBitsToFloat intBitsToFloat frexp ldexp isnan isinf fma
bitCount findLSB findMSB bitfieldReverse bitfieldExtract bitfieldInsert packUnorm2x16 unpackUnorm2x16
packUnorm4x8 unpackUnorm4x8 packHalf2x16 unpackHalf2x16 umulExtended imulExtended length
gl_GlobalInvocationID gl_LocalInvocationID gl_LocalInvocationIndex gl_WorkGroupID gl_NumWorkGroups
gl_FragCoord gl_FragColor gl_FragDepth gl_Position gl_VertexID gl_InstanceID gl_PointSize gl_PointCoord
""".split())

TOKEN = re.compile(
    r"(?P<ws>\s+)|(?P<lc>//[^\n]*)|(?P<bc>/\*.*?\*/)|(?P<pp>#[^\n]*)"
    r"|(?P<num>0[xX][0-9a-fA-F]+[uU]?|(?:\d+\.\d*|\.\d+|\d+)(?:[eE][+-]?\d+)?[uUfF]?)"
    r"|(?P<id>[A-Za-z_]\w*)"
    r"|(?P<op><<=|>>=|\+\+|--|\+=|-=|\*=|/=|%=|&=|\^=|\|=|<=|>=|==|!=|&&|\|\||\^\^|<<|>>|.)",
    re.S,
)


def tokenize(src):
    out = []
    for m in TOKEN.finditer(src):
        kind = m.lastgroup
        if kind in ("ws", "lc", "bc"):
            continue
        out.append((kind, m.group()))
    return out


def number(t):
    t = re.sub(r"^0+(?=\d*\.)", "", t)  # 0.5 -> .5
    if re.match(r"^\d*\.\d+$", t):
        t = t.rstrip("0") or "0."
    if t == ".":
        t = "0."
    return t


def pp_tokens(line):
    m = re.match(r"#\s*define\s+([A-Za-z_]\w*)(\()?", line)
    if m:
        name = m.group(1)
        rest = line[m.end(1):]
        return ("define", name, tokenize(rest), m.group(2) is not None)
    return ("raw", line)


def candidates():
    letters = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ"
    for c in letters:
        yield c
    for c in letters:
        for d in letters + "0123456789_":
            yield c + d


TYPES = set("void float int uint bool double vec2 vec3 vec4 ivec2 ivec3 ivec4 uvec2 uvec3 uvec4 "
            "bvec2 bvec3 bvec4 mat2 mat3 mat4".split())


def user_ident(kind, text, prev):
    return kind == "id" and prev != "." and text not in KEEP and not text.startswith("gl_")


def split_functions(ts):
    """Yield (name_index_range, is_function_body) spans: list of (start, end, is_func)."""
    spans, depth, i, start = [], 0, 0, 0
    n = len(ts)
    while i < n:
        kind, text = ts[i]
        if depth == 0 and kind == "id" and text in TYPES and i + 2 < n and ts[i + 1][0] == "id" and ts[i + 2][1] == "(":
            # a function definition or prototype: find its body
            j, d = i + 2, 0
            while j < n:
                if ts[j][1] == "(":
                    d += 1
                elif ts[j][1] == ")":
                    d -= 1
                    if d == 0:
                        break
                j += 1
            if j + 1 < n and ts[j + 1][1] == "{":
                k, d = j + 1, 0
                while k < n:
                    if ts[k][1] == "{":
                        d += 1
                    elif ts[k][1] == "}":
                        d -= 1
                        if d == 0:
                            break
                    k += 1
                if start < i + 2:
                    spans.append((start, i + 2, False))
                spans.append((i + 2, k + 1, True))
                i = start = k + 1
                continue
        if text == "{":
            depth += 1
        elif text == "}":
            depth -= 1
        i += 1
    if start < n:
        spans.append((start, n, False))
    return spans


def merge_declarations(ts):
    """`float a=1;float b;` -> `float a=1,b;` (same type, unqualified, adjacent)."""
    out = list(ts)
    i = 1
    while i + 2 < len(out):
        kind, text = out[i]
        if (text in TYPES and out[i - 1][1] in ("{", ";", "}") and out[i + 1][0] == "id"
                and out[i + 2][1] != "("):
            j, d = i + 2, 0
            while j < len(out):
                t = out[j][1]
                if t in ("(", "[", "{"):
                    d += 1
                elif t in (")", "]", "}"):
                    d -= 1
                elif t == ";" and d == 0:
                    if (j + 3 < len(out) and out[j + 1][1] == text and out[j + 2][0] == "id"
                            and out[j + 3][1] != "("):
                        out[j] = ("op", ",")
                        del out[j + 1]
                        j += 1
                        continue
                    break
                j += 1
        i += 1
    return out


def structs(toks):
    """Names of user struct types and of their members (which are never renamed)."""
    types, members = set(), set()
    for ts in toks:
        for i, (kind, text) in enumerate(ts):
            if text == "struct":
                types.add(ts[i + 1][1])
                j = i + 3
                while ts[j][1] != "}":
                    if ts[j][0] == "id" and ts[j][1] not in KEEP and ts[j + 1][1] in (",", ";", "["):
                        members.add(ts[j][1])
                    j += 1
    return types, members


def locals_of(ts):
    """Names declared inside one function (parameters included)."""
    out = set()
    i, n = 0, len(ts)
    while i < n:
        kind, text = ts[i]
        if kind == "id" and text in TYPES and i + 1 < n and ts[i + 1][0] == "id":
            out.add(ts[i + 1][1])
            # further declarators in the same statement:  float a=1., b;
            j, d = i + 2, 0
            while j < n:
                t = ts[j][1]
                if t in "([{":
                    d += 1
                elif t in ")]}":
                    d -= 1
                    if d < 0:
                        break
                elif t == ";" and d == 0:
                    break
                elif t == "," and d == 0 and j + 1 < n and ts[j + 1][0] == "id" and ts[j + 1][1] not in TYPES | KEEP:
                    out.add(ts[j + 1][1])
                j += 1
        i += 1
    return out


def minify(sources):
    toks = [tokenize(s) for s in sources]
    types, members = structs(toks)
    TYPES.update(types)
    KEEP.update(members)
    toks = [merge_declarations(ts) for ts in toks]
    macros = {}
    for ts in toks:
        for kind, text in ts:
            if kind == "pp":
                p = pp_tokens(text)
                if p[0] == "define":
                    macros[p[1]] = [t for k, t in p[2] if k == "id" and t not in KEEP]

    gcount, lcount = Counter(), Counter()
    funcs = []  # (locals, referenced globals)
    token_scope = []  # per source: list giving the function index of each token (or None)
    for ts in toks:
        scope = [None] * len(ts)
        for a, b, isf in split_functions(ts):
            if not isf:
                continue
            body = ts[a - 0:b]
            loc = locals_of(body)
            fi = len(funcs)
            funcs.append((loc, set()))
            for k in range(a, b):
                scope[k] = fi
        token_scope.append(scope)
        prev = None
        for k, (kind, text) in enumerate(ts):
            if kind == "pp":
                p = pp_tokens(text)
                if p[0] == "define":
                    gcount[p[1]] += 1
                    pv = None
                    for kk, tt in p[2]:
                        if user_ident(kk, tt, pv):
                            gcount[tt] += 1
                        pv = tt
            elif user_ident(kind, text, prev):
                fi = scope[k]
                if fi is not None and text in funcs[fi][0]:
                    lcount[text] += 1
                else:
                    gcount[text] += 1
                    if fi is not None:
                        funcs[fi][1].add(text)
                        funcs[fi][1].update(macros.get(text, ()))
            prev = text

    reserved = set(KEEP) | {"if", "in", "do"}

    def names():
        for c in candidates():
            if c not in reserved:
                yield c

    gtable = {}
    gen = names()
    spare = []
    swizzle = re.compile(r"[xyzw]{1,4}|[rgba]{1,4}|[stpq]{1,4}")
    for name, _ in sorted(gcount.items(), key=lambda kv: (-kv[1], kv[0])):
        # a macro is substituted textually, so it must not look like a swizzle
        c = None
        for i, cand in enumerate(spare):
            if name not in macros or not swizzle.fullmatch(cand):
                c = spare.pop(i)
                break
        while c is None:
            cand = next(gen)
            if name in macros and swizzle.fullmatch(cand):
                spare.append(cand)
            else:
                c = cand
        gtable[name] = c

    # macros substitute textually everywhere: no local may reuse their names
    macro_names = {gtable[m] for m in macros if m in gtable}
    ltable = {}
    for name, _ in sorted(lcount.items(), key=lambda kv: (-kv[1], kv[0])):
        banned = set(macro_names)
        for loc, refs in funcs:
            if name in loc:
                banned.update(gtable[g] for g in refs if g in gtable)
                banned.update(ltable[o] for o in loc if o in ltable)
        for c in names():
            if c not in banned:
                ltable[name] = c
                break

    def emit(ts, scope=None):
        parts = []
        prev = None
        for k, (kind, text) in enumerate(ts):
            if kind == "pp":
                p = pp_tokens(text)
                if parts and not parts[-1].endswith("\n"):
                    parts.append("\n")
                if p[0] == "define":
                    body = emit(p[2])
                    sep = "" if p[3] else " "
                    parts.append("#define " + gtable.get(p[1], p[1]) + sep + body + "\n")
                else:
                    parts.append(p[1].strip() + "\n")
                prev = "\n"
                continue
            fi = scope[k] if scope else None
            if kind == "id" and prev != "." and fi is not None and text in funcs[fi][0] and text not in KEEP:
                out = ltable[text]
            elif kind == "id" and prev != "." and text in gtable:
                out = gtable[text]
            elif kind == "num":
                out = number(text)
            else:
                out = text
            if parts:
                last = parts[-1][-1]
                if (last.isalnum() or last == "_") and (out[0].isalnum() or out[0] == "_"):
                    parts.append(" ")
                elif last in "+-" and out[0] == last:
                    parts.append(" ")
            parts.append(out)
            prev = text
        return "".join(parts)

    return [emit(ts, sc) for ts, sc in zip(toks, token_scope)]
