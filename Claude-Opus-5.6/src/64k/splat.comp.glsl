layout(local_size_x=512) in;
void main(){
  uint i=gl_GlobalInvocationID.x; if(i>=CNT) return; rs=i*7919u+977u; R(); float a0=R(),a1=R(),a2=R(),a3=R(); vec3 rn=sph();
  vec4 P0=P[i]; vec3 p=P0.xyz; vec2 uv=p.xz*.5+.5; bool on=all(lessThan(abs(p.xz),vec2(1))); float h=on&&p.y<.05?textureLod(HM,uv,0.).x:0.,top=1.; // the fetch is expensive : only near the plate
  if(p.y<h*a0){ top=a0; p.y=h*a0; }
  if(pass==0){ vec3 l=lpos(p); ivec2 sc=ivec2(floor(l.xy*float(SM))); uint sz=uint(clamp(l.z,0.,1.)*4294967000.); if(imageLoad(S,sc).x>sz) imageAtomicMin(S,sc,sz); imageAtomicAdd(G,ivec3(floor(vox(p)*256.)),1u);
    if(P0.y<.004&&on) atomicAdd(D[int(uv.x*1024.)+int(uv.y*1024.)*1024],1u); return; }
  rs=i*1973u+uint(FR)*9277u; R(); Cam c=cam(T); float gr=.00092*sqrt(16777216./float(CNT))*(.7+.6*a2)*(1.-.4*float(LO));
  float dust=max(ss(6.6,5.6,B),.4*win(22.1,24.,B,.15))*ss(.03,.10,p.y);
  for(int mir=0;mir<2;mir++){
    vec3 w=p; if(mir==1){ if(B<5.||((i^uint(FR))&1u)>0u) break; w.y=-w.y-.0004; } // reflection : half the grains per frame, double weight
    vec3 d=w-c.ro; float z=dot(d,c.fw); if(z<.03) continue;
    if(mir==1){ vec3 q=c.ro+d*(c.ro.y/(c.ro.y-w.y)); if(any(greaterThan(abs(q.xz),vec2(1)))) continue; }
    float an=R()*TAU,sf=c.zm*HF/z; vec2 lens=vec2(cos(an),sin(an))*sqrt(R())*c.ap*(z/c.fd-1.);
    vec2 px=.5*vec2(W,Hh)+(vec2(dot(d,c.ri),dot(d,c.up))+lens)*sf; float rp=gr*sf; int k=int(min(rp+.35,7.)); if(rp<1.2){ px+=vec2(R(),R())-.5; k=0; }
    ivec2 c0=ivec2(floor(px)); if(any(lessThan(c0,ivec2(-k)))||c0.x>=W+k||c0.y>=Hh+k) continue;
    vec3 v=-d/length(d),col=vec3(0),n,alb; float wt=min(rp*rp*3.14*float(1+mir),1.),lit=0.,ao=1.;
    if(pass==2){
      uint zz=c0.x>=0&&c0.y>=0&&c0.x<W&&c0.y<Hh?imageLoad(Z,c0).x:0u; float zf=float(zz)*1e-8; if(k==0&&dust<=0.&&z>zf*1.001+gr*3.) continue;
      if(P0.w>=4.) col=vec3(P0.w-4.)*vec3(.80,.90,1.1)*.55;
      else {
        vec3 g=vox(p); vec2 e=vec2(.0065,0);
        n=vec3(textureLod(QT,g-e.xyy,1.).x-textureLod(QT,g+e.xyy,1.).x,textureLod(QT,g-e.yxy,1.).x-textureLod(QT,g+e.yxy,1.).x,textureLod(QT,g-e.yyx,1.).x-textureLod(QT,g+e.yyx,1.).x); n=normalize(n+1e-5);
        if(p.y<h+.012&&h>.0005){ e=vec2(.0018,0); n=normalize(vec3(textureLod(HM,uv-e,0.).x-textureLod(HM,uv+e,0.).x,.0072,textureLod(HM,uv-e.yx,0.).x-textureLod(HM,uv+e.yx,0.).x)); }
        n=normalize(n*(1.-.7*dust)+rn*.55); if(mir==1) v.y=-v.y;
        vec3 l=lpos(p+n*.002); for(int j=0;j<5;j++){ vec2 o=(vec2(R(),R())-.5)*.0030; lit+=float(l.z<float(imageLoad(S,ivec2((l.xy+o)*float(SM))).x)*2.3283e-10+.0011); } lit*=.2;
        float tr=textureLod(LT,g+(n-LD)*.012*(1.-dust),0.).x; lit=mix(lit*min(tr*2.2,1.),tr,dust);
        ao=exp(-textureLod(QT,g+n*.022,2.).x*.10-textureLod(QT,g+n*.06,3.5).x*.22-textureLod(QT,g+n*.13,4.7).x*.45)*mix(.35,1.,top);
        float warm=ss(5.,9.,B); alb=mix(mix(vec3(.62,.64,.68),vec3(.80,.50,.21),warm),mix(vec3(.85,.87,.9),vec3(.97,.80,.54),warm),a1); if(a3>.94) alb=mix(vec3(.3),vec3(.22,.10,.05),warm);
        vec3 key=mix(vec3(.9,1.05,1.3),vec3(1.,.80,.55),warm)*(2.7-1.1*win(5.4,7.6,B,.6)-.3*ss(23.5,25.,B)),amb=mix(vec3(.10,.13,.18),vec3(.07,.12,.24),warm)*1.0;
        float dif=max(dot(n,-LD)*.92+.08,0.); dif=mix(dif,.13+1.3*pow(max(dot(v,LD),0.),3.),dust*.85); // forward scattering in dust
        vec3 hv=normalize(v-LD); float sp=pow(max(dot(normalize(rn+n*.6),hv),0.),240.)*70.*step(.75,a2);
        col=alb*P0.w*(key*lit*dif+amb*ao*(.65+.35*n.y)+vec3(.20,.11,.05)*warm*ao*max(-n.y+.3,0.)*.5)+sp*lit*key*.5
          +alb*vec3(.16,.42,1.)*warm*(1.-dust)*ao*pow(max(1.-abs(dot(n,v)),0.),2.)*max(dot(n,normalize(vec3(-LD.x,-.35,-LD.z)*-1.)),0.)*mix(1.6,3.2,win(14.,24.,B,.2)); // cool rim from the far side
      }
      if(dust>0.){ float s=0.; for(int j=0;j<8;j++) s+=textureLod(QT,vox(mix(p,c.ro,(float(j)+R())/8.)),2.).x; wt*=mix(1.,exp(-s*z*.045),dust); }
      if(mir==1){ float f=.045+.75*pow(1.-max(v.y,0.),4.); col*=f; }
    }
    for(int y=-k;y<=k;y++)for(int x=-k;x<=k;x++){
      ivec2 q=c0+ivec2(x,y); vec2 o=vec2(q)+.5-px; float r2=k==0?0.:dot(o,o)/(rp*rp); if(r2>1.||q.x<0||q.y<0||q.x>=W||q.y>=Hh) continue; 
      float zq=z-gr*sqrt(1.-r2); uint zi=uint(zq*1e8);
      if(pass==1){ if(imageLoad(Z,q).x>zi) imageAtomicMin(Z,q,zi); continue; } // the read avoids most of the contention
      if(k>0&&dust<=0.&&zi>imageLoad(Z,q).x+uint((gr*1.2+z*.0006)*1e8)) continue;
      vec3 cc=col; if(k>0&&P0.w<4.){ vec3 gn=normalize((c.ri*o.x+c.up*o.y)/rp-c.fw*sqrt(1.-r2)); if(mir==1)gn.y=-gn.y; cc*=.35+1.1*max(dot(gn,-LD),0.)+.25*max(gn.y,0.); }
      uvec3 u=uvec3(min(cc*wt,vec3(200))*2048.); uint b=uint(q.x+q.y*W)*4u; atomicAdd(A[b],u.x); atomicAdd(A[b+1u],u.y); atomicAdd(A[b+2u],u.z); atomicAdd(A[b+3u],uint(wt*2048.));
    }
  }
}
