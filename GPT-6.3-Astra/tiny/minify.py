"""Collapse comments and redundant whitespace. RES expands at C compile time."""
import json
import re
source = open('corona.frag').read().replace('RES', 'vec2(SIZES)')
version, body = source.split('\n', 1)
body = re.sub(r'//.*', '', body)
body = re.sub(r'\s+', ' ', body).strip()
body = re.sub(r'\s*([^a-zA-Z0-9 _.])\s*', r'\1', body)
print(json.dumps(version+'\n'+body).replace('SIZES', '" SIZES "'))
