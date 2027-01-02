#!/usr/bin/env python3
"""Minify a GLSL file and emit a C header containing it as a string literal."""
import re, sys

def minify(src):
    out_lines = []
    for line in src.splitlines():
        # strip // comments (no strings in our shaders)
        line = line.split('//', 1)[0].strip()
        if not line:
            continue
        if line.startswith('#'):
            out_lines.append('\n' + line + '\n')
        else:
            line = re.sub(r'[ \t]+', ' ', line)
            out_lines.append(line + ' ')
    s = ''.join(out_lines).strip()
    # remove spaces around punctuation safely
    s = re.sub(r' *([;,{}()\[\]=+\-*/<>]) *', r'\1', s)
    s = re.sub(r'\s+', ' ', s).strip()
    if s.startswith('#version '):
        i = s.find(' ')
        j = s.find(' ', i + 1)
        # #version <num> [profile] ends at first token that isn't version/profile
        import re as _re
        m = _re.match(r'(#version\s+\d+(?:\s+(?:compatibility|core|es))?)\s*(.*)', s)
        if m:
            s = m.group(1) + '\n' + m.group(2)
    return s.replace('\n', '\\n').replace('"', '\\"')

def main(src, dst):
    code = open(src).read()
    mini = minify(code)
    with open(dst, 'w') as f:
        f.write('static const char SHADER[] = "%s";\n' % mini)
    print(f'{src}: {len(code)} -> {len(mini)} chars')

if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2])
