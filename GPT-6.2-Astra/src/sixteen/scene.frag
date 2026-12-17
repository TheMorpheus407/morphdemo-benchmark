#version 130
uniform float t;
uniform vec2 res;

const float PI=3.14159265;
const float TAU=6.2831853;
float px;
float hash(vec2 p){
    vec3 q=fract(vec3(p.xyx)*vec3(.1031,.11369,.13787));
    q+=dot(q,q.yzx+19.19);
    return fract((q.x+q.y)*q.z);
}
mat2 rot(float a){
    float s=sin(a),c=cos(a);
    return mat2(c,s,-s,c);
}
float cover(float d){return 1.-smoothstep(-px*.55,px*.55,d);}
float seg(vec2 p,vec2 a,vec2 b){
    vec2 v=b-a;
    return length(p-a-v*clamp(dot(p-a,v)/dot(v,v),0.,1.));
}
float box(vec2 p,vec2 b){
    vec2 q=abs(p)-b;
    return length(max(q,0.))+min(max(q.x,q.y),0.);
}

// A narrow engraved capital alphabet. The circular shoulders of P and R
// recur in the compass geometry of the instrument.
float letter(vec2 p,int g){
    vec2 A=vec2(0,0),B=vec2(0,1),C=vec2(.60,1),D=vec2(.60,0);
    vec2 E=vec2(0,.49),F=vec2(.60,.49);
    float l=seg(p,A,B),r=seg(p,C,D),m=seg(p,E,F);
    float top=seg(p,B,C),bot=seg(p,A,D),d=3.;
    if(g==0) d=min(min(l,r),min(seg(p,B,vec2(.30,.44)),seg(p,C,vec2(.30,.44)))); // M
    if(g==1 || g==11){ // O, D
        vec2 q=abs(p-vec2(.30,.5))-vec2(.044,.244);
        d=abs(length(max(q,0.))+min(max(q.x,q.y),0.)-.256);
        if(g==11){
            d=min(l,max(d,.24-p.x));
            d=min(d,min(seg(p,A,vec2(.31,0)),seg(p,B,vec2(.31,1))));
        }
    }
    if(g==2 || g==3){ // R, P
        d=min(l,min(seg(p,B,vec2(.34,1)),seg(p,E,vec2(.34,.49))));
        d=min(d,max(abs(length(p-vec2(.34,.745))-.255),.34-p.x));
        if(g==2)d=min(d,seg(p,vec2(.27,.49),D));
    }
    if(g==4)d=min(min(l,r),m); // H
    if(g==5 || g==7)d=min(top,min(l,seg(p,E,vec2(.46,.49)))); // F E
    if(g==7)d=min(d,bot);
    if(g==6)d=min(seg(p,vec2(.3,0),vec2(.3,1)),min(seg(p,vec2(.13,0),vec2(.47,0)),seg(p,vec2(.13,1),vec2(.47,1))));
    if(g==8)d=min(l,bot); // L
    if(g==9){ // S
        float a=length(p-vec2(.30,.754))-.25,b=length(p-vec2(.30,.246))-.25;
        d=min(max(abs(a),min(p.x-.30,.82-p.y)),max(abs(b),min(.30-p.x,p.y-.17)));
        d=min(d,seg(p,vec2(.21,.52),vec2(.39,.48)));
    }
    if(g==10)d=min(l,min(r,seg(p,B,D))); // N
    if(g==12)d=min(seg(p,B,D),seg(p,A,C)); // X
    if(g==13){
        d=min(seg(p,B,vec2(0,.30)),seg(p,C,vec2(.60,.30)));
        d=min(d,max(abs(length(p-vec2(.30,.30))-.30),p.y-.30));
    }
    return d;
}
const int mast[10]=int[10](5,6,7,8,11,-1,3,2,7,9);
const int name[5]=int[5](0,1,2,3,4);
const int labels[12]=int[12](11,13,9,-1,5,8,13,12,5,1,2,0);
float word(vec2 p,float size,int w,int phase){
    p/=size;
    if(p.y<-.12||p.y>1.12||p.x<-.12)return 0.;
    int i=int(floor((p.x+.12)/.85));
    if(i<0 || i>=(w==0?11:w==1?5:4))return 0.;
    int g=w==0?mast[min(9,i)]:w==1?name[i]:labels[4*phase+i];
    if(w==2 && phase==0 && i==3){ // T
        vec2 k=p-vec2(.85*float(i),0);
        return cover((min(seg(k,vec2(0,1),vec2(.60,1)),seg(k,vec2(.30,1),vec2(.30,0)))-.061)*size);
    }
    if(g<0)return 0.;
    return cover((letter(p-vec2(.85*float(i),0),g)-(w==1?.072:.06))*size);
}
float flecks(vec2 p,float order,float pulse){
    vec2 q=p*70.;
    vec2 id=floor(q),f=fract(q)-.5;
    float k=hash(id);
    f-=.57*(vec2(hash(id+61.),hash(id-91.))-.5);
    vec2 c=p-vec2(.03,.005);
    float ang=atan(c.y,c.x)+1.57+.39*sin(c.y*8.+t*.28);
    f=rot(-mix(k*TAU+t*(k-.5)*2.,ang,order))*f;
    float d=seg(f,vec2(-.25*k,0),vec2(.28*k,0));
    float ring=sin(length(c)*27.+sin(ang*2.+t*.13)*1.4-t*.23);
    float threshold=mix(.53,.84,order)+.15*order*ring;
    return smoothstep(threshold,threshold+.065,k)*cover(d/70.-(.00038+.00048*k))*(.46+.3*pulse);
}
void main(){
    px=1./res.y;
    vec2 p=(gl_FragCoord.xy-.5*res)/res.y;
    float edge=res.x/res.y*.5;
    float beat=t*32./15.;
    float pulse=exp(-fract(beat)*6.);
    float align=smoothstep(3.,16.,t);
    float cast=smoothstep(7.5,20.,t);
    float snareTravel=mod(beat+1.,2.);
    float percussion=smoothstep(11.2,11.4,t)*(1.-smoothstep(55.9,56.25,t));
    float resolve=smoothstep(37.5,47.,t);
    float title=smoothstep(45.9,48.8,t);
    float dark=smoothstep(21.6,22.65,t)*(1.-smoothstep(37.1,38.1,t));
    float grain=hash(floor(gl_FragCoord.xy));
    vec3 stock=mix(vec3(.928,.904,.833),vec3(.104,.135,.141),dark);
    vec3 ink=mix(vec3(.111,.137,.138),vec3(.87,.88,.76),dark);
    vec3 cinnabar=mix(vec3(.84,.224,.11),vec3(.98,.405,.20),dark);
    vec3 color=stock;
    vec2 center=vec2(.018+.295*title,.005);
    vec2 s=p-center;
    float shadow=exp(-dot((s-vec2(.02,-.335))*vec2(3.5,20.),(s-vec2(.02,-.335))*vec2(3.5,20.)));
    color=mix(color,ink,shadow*.13*cast*(1.-dark));
    float bits=flecks(s,align,pulse)*(1.-.82*smoothstep(9.,20.,t))*(1.-resolve);
    color=mix(color,mix(ink,cinnabar,.16),bits);

    // Thin printed annuli represent flux surfaces. Their painter order
    // follows the physical stack, preserving both the aperture and overlaps.
    float spin=.26*t+.19*sin(t*.57);
    float expansion=.5+.5*cos((t-28.)*.63);
    float unbind=dark*(.16+.70*expansion);
    float viewTilt=mix(.32+.17*sin(.17*t),.13+.20*(1.-expansion),dark);
    float lean=-.16+.10*cos(.11*t)+.77*dark;
    s=rot(lean)*s;
    float breathing=.008*pulse*cast+.009*sin(beat*PI*.25);
    for(int i=0;i<43;i++){
        float u=float(i)/42., h=u*2.-1., k=float(i);
        float seed=hash(vec2(k,5.));
        float loose=1.-align;
        vec2 jitter=vec2(sin(k*6.41+t*(.31+.30*seed)),cos(k*2.13+t*.37));
        float bundle=floor(k/7.);
        float axis=mix(h,(bundle*7.+2.5)/21.-1.,dark*.81);
        float twist=spin*.44+h*(1.4+.52*cos(t*.23));
        vec2 slide=vec2(.047*sin(3.3*h+spin*.55),.012*cos(4.*h-spin*.7));
        vec2 origin=vec2(0.,axis*(.21+.128*unbind)) + slide + loose*.38*jitter;
        origin.x+=unbind*.17*sin(axis*3.7+spin);
        vec2 q=s-origin;
        float b=viewTilt*(1.-loose*.3)+loose*.19*seed;
        float rad=.278+.063*cos(PI*h)+.034*sin(h*5.8+spin*.45)+breathing;
        rad+=resolve*.044*cos(h*TAU);
        rad*=mix(.13+.53*seed,1.,align);
        if(abs(q.y)>rad*b*1.29+.008 || abs(q.x)>rad*1.29+.008)continue;
        vec2 plane=vec2(q.x,q.y/b);
        float a=atan(plane.y,plane.x);
        float lobes=1.+.105*cos(3.*a-twist*2.)+.07*sin(2.*a+twist+h);
        float rho=length(plane)/lobes;
        float hole=rad*(.52+.16*cos(h*2.-spin*.40)+.14*unbind);
        float mid=(rho-hole)/(rad-hole);
        float d=max(rho-rad,hole-rho)*b;
        // The first metal fragments grow circumferentially and close.
        float join=smoothstep(seed*3.,seed*3.+10.,t);
        float gap=cos(a+4.*seed+spin*(seed-.5))-mix(-.992,1.06,join);
        d=max(d,gap*rad*.18);
        if(d>.005)continue;
        vec3 face=mix(ink,stock,.10+.13*(.5+.5*cos(a-1.2)));
        float index=k+.9*sin(t*.49);
        float group=smoothstep(.42,.58,sin(k*.29+h+t*.16));
        face=mix(face,cinnabar,.73*group);
        // Engraved parallel grooves and a wet ink glint on the near lip.
        float grooves=abs(fract(mid*7.+.12*sin(3.*a+twist))-.5);
        float groove=(1.-smoothstep(.04,.16,grooves))*.34;
        face=mix(face,stock,groove*(.38+.62*max(0.,-sin(a))));
        float rim=1.-smoothstep(.0003,.0015,abs(d+.0005));
        float shine=.35+.40*(.5+.5*cos(a+.53));
        face=mix(face,mix(stock,cinnabar,.12),rim*shine);
        if(dark>.01){
            float band=.5+.5*sin(index*.36+t*.44);
            vec3 copper=mix(vec3(.36,.15,.095),vec3(.96,.47,.235),band);
            vec3 night=mix(copper,vec3(.81,.85,.73),smoothstep(.80,1.,band));
            night*=.58+.42*(.5+.5*cos(a+twist));
            night=mix(night,stock,groove*.85);
            night=mix(night,vec3(.99,.79,.51),rim*.8);
            face=mix(face,night,dark);
        }
        // Each backbeat sends a reflection from the lowest sheet to its rim.
        float flash=exp(-17.*abs(u-2.4*snareTravel))*(1.-smoothstep(.16,.56,snareTravel));
        face=mix(face,mix(stock,cinnabar,.22),flash*.34*percussion);
        color=mix(color,face,cover(d));
    }

    // Letterpress furniture, with a changing plate count cut into the slug.
    float left=-edge+.047,right=edge-.047;
    float hdr=word(p-vec2(left,.425),.031,0,0);
    color=mix(color,ink,hdr);
    int ph=t<15.?0:t<37.5?1:2;
    float cap=word(p-vec2(left+.058,-.448),.022,2,ph);
    color=mix(color,ink,cap);
    vec2 tag=p-vec2(left+.020,-.438);
    color=mix(color,cinnabar,cover(box(tag,vec2(.021,.013))));
    for(int j=0;j<3;j++){
        if(j<=ph) color=mix(color,stock,cover(box(tag-vec2((float(j)-.5*float(ph))*.008,0),vec2(.00125,.007))));
    }
    float mark=length(p-vec2(right-.018,.440));
    color=mix(color,cinnabar,cover(mark-.012));
    color=mix(color,stock,cover(abs(mark-.0059)-.0011));
    vec2 under=p-vec2(right-.050,-.437);
    color=mix(color,ink,.69*cover(box(under,vec2(.051,.00045))));
    color=mix(color,cinnabar,cover(box(under-vec2(-.05+.10*clamp(t/60.,0.,1.),0),vec2(.002,.006))));
    float titleInk=word(p-vec2(left,-.053+.018*(1.-title)),.137,1,0);
    color=mix(color,ink,titleInk*title);
    // Fine stock texture, faint impression mottling, and a final press lift.
    float fiber=hash(floor(vec2(gl_FragCoord.x*.115,gl_FragCoord.y*.57)))-.5;
    color+=(grain-.5)*.046+fiber*.013;
    color*=1.-.032*dot(p,p);
    color=mix(color,stock,smoothstep(58.1,60.,t));
    gl_FragColor=vec4(color,1.);
}
