// A wide anamorphic lens, focus falloff, bloom and engraved closing logotype.
layout(location=0)uniform float t;
layout(binding=1)uniform sampler2D s;
out vec4 C;
#define S smoothstep
vec3 color(vec2 uv,float lod){return textureLod(s,uv,lod).rgb;}
float box(vec2 p,vec2 b){
    p=abs(p)-b;
    return min(max(p.x,p.y),0.)+length(max(p,0.));
}
float seg(vec2 p,vec2 a,vec2 b){
    vec2 v=b-a;
    return length(p-a-v*clamp(dot(p-a,v)/dot(v,v),0.,1.));
}
float logo(vec2 x){
    // 10-unit cap height, sheared by 0.1
    vec2 p=x;
    p.x-=p.y*.1;
    vec2 a=vec2(abs(p.x+29.),p.y);
    float d=box(a-vec2(4.5,0),vec2(.95,5));
    d=min(d,max(abs(a.y-.96*a.x-.24)-1.34,max(a.x-4.,a.y-5.)));
    d=min(d,abs(box(p+vec2(14.35,0),vec2(2.62,1.8))-2.22)-.98);
    for(int i=0;i<2;i++){
        vec2 q=p-vec2(float(i)*14,0);
        d=min(d,box(q+vec2(4.12,0),vec2(.98,5)));
        float b=abs(box(q-vec2(-.43,1.67),vec2(2.88,.655))-1.7)-.98;
        d=min(d,max(b,-q.x-4.1));
        if(i==0)d=min(d,max(seg(q,vec2(1,-.8),vec2(5,-5.7))-1.,-5.-q.y));
    }
    d=min(d,box(vec2(abs(p.x-28.28)-4.17,p.y),vec2(.97,5)));
    return min(d,box(p-vec2(28.28,0),vec2(4,.98)));
}
float flash(float time,float fall){
    return exp(-abs(t-time)*fall);
}
void main(){
    vec2 uv=gl_FragCoord.xy/vec2(1920,1080);
    vec2 p=uv-.5;
    p.x*=1.777778; p.y=-p.y;
    uv.y=1.-uv.y;
    float r=dot(p,p);
    float kick=exp(-6*fract(t))*(t>=32&&t<63||t>=80&&t<119?1.:0.);
    float end=S(119.,120.,t),mark=S(119.4,120.1,t);
    float cut=flash(16.,6.)+flash(32.,5.)+flash(40.,6.)+flash(48.,6.)+flash(56.,6.);
    float rush=flash(80.,3.)+flash(120.,3.);
    float n=fract(52.982*fract(dot(vec3(gl_FragCoord.xy,floor(t*23)),vec3(.06711,.005837,.3245))));
    // Optical distortion and the travelling light front of each flyby
    float speed=(t<80.?0.:1.-smoothstep(119.,120.,t));
    float passing=exp(-4.*abs(mod(t-83.+3.75,7.5)-3.75))*speed;
    uv+=.028*(uv-.5)*r;
    float blur=textureLod(s,uv,0).w;
    float lod=blur*(t<16.?3.45:2.6);
    vec2 slit=(uv-.5)*r*(.003+.03*(cut+passing+end+flash(80.,1.2)));
    vec3 col=vec3(color(uv-slit,lod).r,color(uv,lod).g,color(uv+slit,lod).b);
    if(t>=79.){
        vec2 stepv=(uv-.5)*(.0009+.005*passing+.001*kick+.022*end+.008*flash(80.,2.));
        for(int i=1;i<15;i++)col+=color(uv-stepv*(float(i)+n),lod);
        col/=15.;
    }
    vec3 halo=vec3(0);
    for(int i=1;i<9;i++){
        vec3 a=color(uv,i);
        halo+=max(vec3(0),a-.24)*.082;
    }
    for(int i=-18;i<=18;i++){
        vec3 a=color(uv+vec2(float(i)*.011,0),3.);
        halo+=max(vec3(0),a-1.)*.024*exp(-.12*abs(i));
    }
    col=(col+halo)*(.71+.15*kick)*(1.1-.84*r);
    col=pow(max(vec3(0),1.-exp(-col)),vec3(.54));
    vec3 amber=vec3(1,.39,.082),blue=vec3(.65,.89,1);
    // Flares on the edits and a final expansion through the shaft.
    col+=cut*blue*.32+passing*blue*.2;
    col*=1.-.84*flash(31.62,5.)-.64*flash(63.8,4.);
    col+=amber*.4*S(.2,1.6,end/(.04+r*4.))*speed;
    if(t>116.){
        float z=1.+.017*(t-120.);
        float d=logo(p*64./z);
        float sweep=exp(-abs(1.7*p.x-.81*(t-122.)+p.y)*6.);
        vec3 bg=vec3(.009,.02,.039)*(1.-r)+.064*blue*exp(-5.*r);
        col=mix(col,col*.044+bg,mark);
        col+=mark*amber*.25*exp(-abs(d)*1.6);
        float stroke=1.-S(.026,.11,d);
        vec3 type=mix(blue,vec3(1.),.67+2.*sweep);
        col=mix(col,type,stroke*mark);
        // Gauge marks, a single line of advancing light.
        vec2 q=abs(p);
        float line=box(q-vec2(.676,.0),vec2(.084,.00077));
        float label=box(q-vec2(.568,0),vec2(.0023,.011));
        float ticks=box(vec2(mod(p.x+.009,.018)-.009,p.y),vec2(.001,.0035));
        col+=mark*(1.-S(0.,.001,min(line,max(ticks,q.x-.758))))*S(.583,.594,q.x)*blue*.6;
        col+=mark*(1.-S(0.,.001,label))*amber;
        col+=mark*sweep*exp(-120.*q.y)*blue*.3;
    }
    col+=rush*vec3(1.,.84,.64)*1.4;
    col+=.036*(n-.5);
    C=vec4(col*S(0.,1.5,t)*(1.-S(125.,127.8,t))*(1.-S(.437,.439,abs(p.y))),1);
}
