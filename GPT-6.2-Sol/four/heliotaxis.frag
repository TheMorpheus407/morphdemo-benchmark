#version 430 compatibility
layout(location=0)uniform vec4 U;
float hash(float k){return fract(sin(k*127.1)*43758.5);}
float line(float d,float w){return exp2(-abs(d)/w);}

void main(){
    vec2 p=(2.*gl_FragCoord.xy-U.xy)/U.y;
    float t=U.z,b=U.w;
    float form=smoothstep(8.,24.,t),split=smoothstep(29.,36.,t);
    float end=smoothstep(45.,52.,t),hit=exp2(-10.*fract(t*2.));
    vec3 col=vec3(.012,.018,.037)*(1.+2.*exp(-dot(p,p)*2.));
    vec3 copper=vec3(1.,.44,.16),ice=vec3(.19,.78,1.);
    vec3 color=mix(copper,ice,form);
    color=mix(color,vec3(.67,.28,1.),split);
    vec3 ray=vec3(p.x*(1.-.12*split),.9*p.y-1.22,.43*p.y+2.66);
    vec2 fl=(vec2(0,-6.8)+ray.xz*(-4.55/ray.y));
    float r=length(fl),theta=atan(fl.y,fl.x);
    col+=color*(.06+.13*hit)*line(r-2.25,.045);
    col+=color*.065*line(r-2.42,.022)*step(.13,fract(theta*10.18));
    col+=ice*.04*line(fract(r*.56-t*.15)-.5,.018)*exp2(-r*.45);
    col+=color*.08*line(r-1.12,.35);
    // Intersect the camera ray with horizontal slices of the moving cage.
    for(int j=0;j<34;j++){
        float i=float(j),k=i/33.,h=2.*k-1.,r0=hash(i),r1=hash(i+23.);
        float y=h*(1.45-.94*end)+(1.-form)*(.32*sin(2.*t+i)+r0-.5);
        vec2 q=vec2(0,-6.8)+ray.xz*((y-3.03)/ray.y);
        float a=atan(q.y,q.x),rho=length(q);
        float twist=a+t*.38+4.*h*(1.-.63*split);
        float shell=sqrt(1.02-h*h)*(.72+.68*h*h)+.19;
        shell=mix(shell,1.43*sqrt(1.02-h*h)*(.51+.79*abs(sin(2.9*h))),split);
        float wanted=mix(.38+1.9*r1+.23*sin(t+i),shell,form);
        wanted=mix(wanted,1.84+.25*cos(6.*h),end);
        wanted+=.15*form*sin(5.*twist)*(.47+.53*split);
        float d=rho-wanted,mark=cos(14.*twist)+.35*sin(t*2.+i);
        float gate=smoothstep(.68-.99*form,.93-.88*form,mark);
        float spark=line(mark-.91,.12)*b;
        vec3 tint=mix(color,mix(copper,ice,.45+sin(5.*h+t*.6)*.45),form*.48);
        col+=tint*(.028*line(d,.073)+.24*line(d,.011)*gate)*(.38+.62*form)*(1.+.8*hit);
        col+=mix(tint,vec3(1),.45)*.16*line(d+.1,.013)*(spark+.2*form)*(.25+.75*form);
        col+=tint*.16*line(d+.31,.013)*form*line(sin(5.*twist),.21);
    }

    vec2 v=p*vec2(1.,1.12);
    float rr=length(v),ang=atan(v.y,v.x);
    col+=color*line(rr-1.05,.004)*(.03+.16*split)*step(.12,fract(ang*6.366));
    col+=color*.11*split*line(rr-1.094,.004)*step(.82,fract(ang*2.546));
    col*=1.-.64*end*exp(-dot(p,p)*2.);
    // Five hand-drawn glyph masks, six rows of five cells each.
    vec2 z=(p+vec2(1.035,.215))*14.;
    ivec2 g=ivec2(floor(z));
    int n=clamp(g.x/6,0,4);
    uint glyph=uint[5](599442993u,488162862u,521639217u,521714721u,589284913u)[n];
    if(g.x>=0&&g.x<29&&g.y>=0&&g.y<6&&g.x%6<5){
        float cell=float(g.x+31*g.y);
        float dotSize=.29*smoothstep(.35*hash(cell),.65+.35*hash(cell),end);
        float d=length(fract(z)-.5);
        float on=float((glyph>>uint(5*g.y+g.x%6))&1u);
        col+=mix(vec3(.33,.78,1.),vec3(1.,.91,.73),hash(cell))*on*end*
            (.9*(1.-smoothstep(dotSize-.018,dotSize+.018,d))+.55*line(d,.18)*(1.-smoothstep(.32,.49,d)));
    }
    col+=.014*hash(gl_FragCoord.x+gl_FragCoord.y*754.7+floor(t*24.));
    col*=smoothstep(0.,2.,t)*(1.-smoothstep(57.,60.,t))*exp2(-.32*dot(p,p));
    gl_FragColor=vec4(1.-exp(-2.4*col),1.);
}
