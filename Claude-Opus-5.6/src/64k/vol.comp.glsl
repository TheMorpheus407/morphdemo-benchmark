layout(local_size_x=8,local_size_y=8,local_size_z=1) in;
void main(){
  ivec3 c=ivec3(gl_GlobalInvocationID);
  if(pass==0){ float s=0.; for(int k=LO*13;k<27-LO*13;k++){ ivec3 o=ivec3(k%3,k/3%3,k/9)-1; s+=float(imageLoad(G,c+o).x)*float(1<<(3-abs(o.x)-abs(o.y)-abs(o.z))); } s*=16777216./float(CNT)/float(64-56*LO); imageStore(QI,c,vec4(min(s*.06,1.6))); } // 1 = a closed wall of sand
  else if(pass==1){ vec3 p=(vec3(c)+.5)/128.,l=-LD*.390625; float s=0.; for(int k=1;k<40;k+=1+3*LO){ float t=.012+float(k)*.028; s+=textureLod(QT,p+l*t,1.2).x*float(1+3*LO); } imageStore(LI,c,vec4(exp(-s*.62*mix(1.,.55,max(ss(6.6,5.6,B),win(22.1,24.,B,.15)))))); }
  else if(pass>2) imageStore(QI,c,textureLod(QT,(vec3(c)+.5)/vec3(imageSize(QI)),float(pass-3))); // next coarser level
  else if(c.z==0){ float s=0.,w=0.; for(int y=-4;y<=4;y++)for(int x=-4;x<=4;x++){ ivec2 q=clamp(c.xy+ivec2(x,y),0,1023); float g=exp(-float(x*x+y*y)*mix(.14,.30,ss(23.,24.,B))); s+=g*float(D[q.x+q.y*1024]); w+=g; } 
    float h=s/w*.00042*16777216./float(CNT); h=.052*h/(h+.05)*1.5; float o=imageLoad(HI,c.xy).x; imageStore(HI,c.xy,vec4(mix(o,h,.16))); }
}
