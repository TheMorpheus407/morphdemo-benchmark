# GLSL source is packed into string literals at build time.
from pathlib import Path
import re, json
def emit(name,*parts):
    src='\n'.join(Path(s).read_text() if s.endswith('.glsl') else s for s in parts)
    src=re.sub(r'//[^\n]*|/\*.*?\*/','',src,flags=re.S)
    # Keep directives on separate lines and discard redundant whitespace.
    lines=[]
    for line in src.splitlines():
        if line.strip().startswith('#'):
            lines.append('\n'+line.strip()+'\n')
        else:
            lines.append(line+' ')
    src=''.join(lines)
    src=re.sub(r'[ \t]+',' ',src)
    src=re.sub(r' *([(){}=,*/:;\[\]<>!&|?]) *',r'\1',src)
    print('static const char '+name+'[]='+json.dumps('#version 450\n'+src.strip()+'\n')+';')
