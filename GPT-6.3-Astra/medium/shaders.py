import sys
sys.path.insert(0,'common')
from shader import emit
emit('world','medium/world.glsl')
emit('finish','medium/finish.glsl')
