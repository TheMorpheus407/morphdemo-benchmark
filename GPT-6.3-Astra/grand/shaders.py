import sys
sys.path.insert(0,'common')
from shader import emit
emit('artistVS','grand/paper.vert.glsl')
emit('artistFS','grand/paper.frag.glsl')
for name in ['mountains','lake','printBlock']:
    emit(name,'grand/paint.glsl','grand/ink.glsl' if name=='printBlock' else '', 'grand/'+name+'.glsl')
