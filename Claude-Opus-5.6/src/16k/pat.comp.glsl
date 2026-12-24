layout(local_size_x=8,local_size_y=8) in;
layout(binding=0,rgba16f) uniform image2D I0; layout(binding=1,r32f) uniform image2D I1;
//!include pattern.glsl
void main(){ ivec2 c=ivec2(gl_GlobalInvocationID.xy); vec2 p=(vec2(c)+.5)/1024.-1.; int id; 
  vec4 v=B<18.2?rose(p,id):word(p,id); if(length(p)>.9885) { id=2046; v.w=0.; }
  imageStore(I0,c,v); imageStore(I1,c,vec4(id)); if(v.w>.002) bb[2048+id]=floatBitsToInt(vec4(v.xyz,1)); if(v.w>0.||id==2047){ atomicMin(bb[id].x,c.x); atomicMin(bb[id].y,c.y); atomicMax(bb[id].z,c.x); atomicMax(bb[id].w,c.y); } }
