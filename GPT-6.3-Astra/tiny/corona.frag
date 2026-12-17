#version 430
layout(location=0) uniform float b;
out vec4 O;
mat2 R(float a) { return mat2(cos(a),-sin(a),sin(a),cos(a)); }
// Five analytic glyphs, one origin per cell. Y increases downward in the pbuffer.
float letter(vec2 p,float i) {
    vec2 q=abs(p);
    float v=max(abs(p.x+.42),q.y-.5);
    float w=max(abs(q.x-.42),q.y-.5);
    if(i==-2.)return min(w,max(abs(p.y+q.x*1.35-.067)*.6,q.x-.42));
    if(i==-1.)return abs(length(p)-.5);
    if(i==2.)return min(w,max(q.y,q.x-.42));
    v=min(v,max(-.42-p.x,abs(length(vec2(max(0.,p.x-.13),p.y+.24))-.26)));
    if(i==0.)v=min(v,max(abs(p.y-p.x-.08)*.71,abs(p.y-.26)-.24));
    return v;
}
void main() {
    vec2 v=gl_FragCoord.xy,u=(v-.5*RES)/RES.y,V=u;
    // b runs from 0 to 128. A, B and C lock the cloud into a braid,
    // a vortex, then a rosette. D contracts the iris to reveal the title.
    float h=fract(52.982*fract(dot(v,vec2(.06711,.00583))+b)),
          l=length(u), A=smoothstep(15.,32.,b), B=smoothstep(54.,64.,b),
          C=smoothstep(76.,96.,b), D=smoothstep(114.,120.,b),
          a=exp(-5*fract(b))*smoothstep(0.,.07,fract(b))*A*(1-D), g=exp(-.4*mod(b,8.)),
          t=b*.24,z=-2+h*.016;
    float Y=smoothstep(42.,64.,b)*(1-smoothstep(88.,96.,b));
    float zoom=mix(2.96+sin(t)*.42,1.32,Y)*(1-.05*a+3.1*D*D*D*D);
    zoom*=1.-.52*smoothstep(98.,113.,b);
    u*=zoom;
    u*=R(.1*t);
    vec3 L=vec3(0);
    float J=smoothstep(0.,19.,b);
    vec3 blue=vec3(.006,.16,1), amber=vec3(1,.52,.095);
    vec3 primary=mix(mix(blue,vec3(1,.052,.025),A),mix(vec3(.01,.13,.98),amber,C),B);
    vec3 secondary=mix(mix(vec3(.03,1,.65),amber,A),mix(vec3(.97,.06,.23),vec3(.12,.77,1),C),B);
    for(int i=0;i<270;i++){
        vec3 p=vec3(u*(1+z*.26),z);
        p.yz*=R(sin(t*.4)*1.1*(1-C)*(1-Y));
        p.xz*=R(cos(t*.55)*1.4*(1-C)*(1-Y));
        p.xy*=R(Y*(z+(t-17)*.7));
        p.z+=Y*.44*sin(t);
        p.xy+=Y*(1-B)*vec2(.65,.12);
        float w=atan(p.y,p.x);
        for(int j=0;j<3;j++){p.xy=abs(p.xy+4.*(1-C))-4.*(1-C);p.xy*=R(-.7854*C/exp2(float(j)));}
        p.yz*=R((t-21)*.5*C);
        // Eight octaves of turbulent displacement. Gradually let the
        // torus and the folded distance field dominate the same volume.
        vec3 q=p;
        float k=3;
        for(int j=0;j<8;j++){
            q+=sin(q.yzx*k+t)*(1.33-.31*J)/k;
            k*=1.83;
        }
        p=mix(p,q,1-A*.9-B*.1);
        vec2 x=vec2(length(p.xy)-.83,p.z);
        x*=R(t+w*3);
        x=abs(x)-vec2(.22,.09);
        x*=R(t*2+w*11);
        float d=length(abs(x)-vec2(.06,.027))-.012;
        d=mix(length(q)-.82,d-.16*(1-A),A);
        // Collapse the axial repetition as we pull back from the vortex.
        q=p;
        q.xy=abs(q.xy)*R(-.7854*B*Y);
        q.z=mix(abs(q.z),abs(mod(z+t*.61,1.4)-.7),Y*B);
        k=1;
        for(int j=0;j<5;j++){
            q=abs(q)*2.24-vec3(1,.4+.06*Y,.32+.1*Y);
            q.xy*=R(.84*sin(t*.4)+.47*Y);
            q.yz*=R(.95*cos(t*.27)+.48*Y);
            k*=2.24;
        }
        q=abs(q)-.26;
        float fractal=length(max(q,0.))-.09;
        d=mix(d,fractal/k-.15*(1-B),B);
        // Integrate light around the isosurfaces. A narrow-band component
        // supplies the filaments and a wider kernel supplies their glow.
        float shade=.5+.5*sin(p.z*3+length(p)*6+sin(w)*3*(1-B)+t+z*2);
        vec3 c=mix(primary,secondary,shade*shade);
        float m=.000001/(d*d+.000001);
        float e=max(0.,cos(length(p)*13-3*t+p.z*6+sin(w*2)*4*(1-B)));
        float G=pow(e,8.);
        L+=(c*((1.-.96*Y)*.0000019/(d*d+.00012)+(m*.3+m*m*(.25+4.*G)))+.14*m*m*G)*exp(-z*.64);
        z+=max(.002,abs(d)*.32);
        if(z>2)break;
    }
    L*=(.26+.74*J)*(1.+a+.45*g)/(2.3-.47*A+5.*A*(1-A)+10.*B+14.*Y);
    L+=(primary+.08)*.14*exp(-5*l);
    float fire=(.23+g+.47*a)*smoothstep(20.,32.,b)*(1-Y);
    L+=(secondary+.15)*fire*(.0012/(l*l+.0003)+.00003/(V.y*V.y+.03*V.x*V.x+.00005));
    // drifting stardust
    vec3 orbits=vec3(0);
    for(int j=0;j<20;j++){
        float f=float(j), d=fract(f*.31-t*.047-.31*B), z=.3+d*4;
        vec2 p=V*R(t*.043+f)*z*4+f*72;
        float n=fract(sin(dot(floor(p),vec2(34.56,27.23)))*9321);
        float r=length(fract(p)-.5);
        orbits+=pow(n,22.)*(mix(primary,secondary,n)+.18)
          *sin(3.14*d)*(.00011/(r*r+.000024)+.00013/(r*r+.02));
    }
    // Harmonic rings. The long wave launches on each chord change.
    float phase=atan(V.y,V.x)+t*.13;
    for(int j=0;j<4;j++){
        float f=float(j), pulse=fract(b*.125+f*.25);
        float wave=l-.72*pulse;
        float c=sin(phase*(8.+f*8.)+l*8.-t);
        float ring=wave-(.08*(1.-A)+.012+.027*Y)*c;
        float dust=pow(.5+.5*cos(64.*phase+f*7.),6.);
        L+=(mix(secondary,primary,dust)+.05)*smoothstep(0.,.1,pulse)*(1.-pulse)
        *(.2+.8*A)*(.4+a+g)*(.000005/(ring*ring+.00008)+.00003*dust/(wave*wave+.00008));
    }
    L*=1.-D*D;
    L+=orbits*(.84+.5*g+.3*a);
    float T=smoothstep(116.,121.,b);
    vec2 labelPoint=(V+vec2(0.,sin(V.x*31.+b*4.)*(1.-T)*.126))*8.;
    float d=9.;
    for(float i=-2.;i<=2.;i++)
        d=min(d,letter(labelPoint-vec2(i*(2.-.42*T),0.),i));
    vec3 shine=mix(amber,secondary,.5+.48*sin(V.x*5.-t));
    L+=T*T*T*(shine+.35)*(.0028/(d*d+.00021)+.002/(d*d+.017));
    L+=shine*.00036*D*(1.-T)/(V.y*V.y+V.x*V.x*.003+.00003);
    L*=smoothstep(0.,3.,b);
    O=vec4((pow(1-exp(-L),vec3(.62))+(h-.5)*.032)*(1.-smoothstep(124.,128.,b)),1);
}
