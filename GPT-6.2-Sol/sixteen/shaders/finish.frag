uniform sampler2D scene, bloom;
out vec4 color;

float stroke(vec2 p,vec2 a,vec2 b) {
    vec2 q=p-a,d=b-a;
    return length(q-d*clamp(dot(q,d)/dot(d,d),0.,1.));
}
float glyph(int i,vec2 p) {
    float left=stroke(p,vec2(.08,0),vec2(.08,1));
    float right=stroke(p,vec2(.72,0),vec2(.72,1));
    float middle=stroke(p,vec2(.08,.5),vec2(.72,.5));
    float low=stroke(p,vec2(.08,0),vec2(.72,0));
    float high=stroke(p,vec2(.08,1),vec2(.72,1));
    if(i==0) {
        vec2 dip=vec2(.4,.52);
        float rise=stroke(p,vec2(.08,1),dip);
        float fall=stroke(p,vec2(.72,1),dip);
        return min(min(left,right),min(rise,fall));
    }
    if(i==1 || i==8) {
        vec2 q=abs(p-vec2(.40,.50))-vec2(.143,.313);
        float d=abs(length(max(q,0.))+min(max(q.x,q.y),0.)-.187);
        if(i==8 && p.x>.41 && p.y>.49 && p.y<.70) d=4.;
        if(i==8) d=min(d,stroke(p,vec2(.41,.49),vec2(.725,.49)));
        return d;
    }
    if(i==2 || i==3) {
        float bowl=abs(length(vec2(max(p.x-.446,0.),p.y-.761))-.239);
        if(p.x<.08) bowl=4.;
        float d=min(left,bowl);
        if(i==2) d=min(d,stroke(p,vec2(.355,.507),vec2(.75,0)));
        return d;
    }
    if(i==4) return min(min(left,right),middle);
    if(i==5) return min(min(left,high),min(low,middle));
    if(i==6) return min(left,low);
    if(i==7) return stroke(p,vec2(.4,0),vec2(.4,1));
    return min(stroke(p,vec2(.056,0),vec2(.4,1)),
          min(stroke(p,vec2(.744,0),vec2(.4,1)),
              stroke(p,vec2(.189,.389),vec2(.611,.389))));
}
float type(vec2 p) {
    float appear=smoothstep(50.6,53.2,t);
    if(appear<.0001) return 0.;
    vec2 q=p;
    q.x=q.x/.305+2.40;
    q.y=(q.y+.585)/.213;
    int i=int(floor(q.x));
    float coverage=0.;
    if(i>=0 && i<5 && q.y>-.12 && q.y<1.12) {
        q.x=fract(q.x)-.10;
        float d=glyph(i,q);
        float stager=smoothstep(50.3+float(i)*.23,51.8+float(i)*.23,t);
        coverage=(1.-smoothstep(.028,.040,d))*stager;
    }
    q=vec2(p.x/.084+4.50,(p.y+.742)/.044);
    i=int(floor(q.x));
    if(i>=0 && i<9 && q.y>-.16 && q.y<1.16) {
        const int word[9]=int[](4,5,6,7,1,8,2,9,0);
        q.x=fract(q.x)-.10;
        coverage=max(coverage,.65*(1.-smoothstep(.033,.083,glyph(word[i],q)))
                          *smoothstep(52.,54.,t));
    }
    float serif=(1.-smoothstep(.001,.0035,abs(p.y+.719)))*
        smoothstep(.430,.47,abs(p.x))*(1.-smoothstep(.636,.719,abs(p.x)));
    return appear*max(coverage,serif*.42);
}
void main() {
    vec2 uv=gl_FragCoord.xy/res,p=pixel();
    vec3 sceneColor=texture(scene,uv).rgb;
    vec3 glow=texture(bloom,uv).rgb;
    float spike=.017+.022*crescendo;
    vec3 flare=texture(bloom,uv-vec2(spike,0)).rgb+texture(bloom,uv+vec2(spike,0)).rgb;
    sceneColor+=glow*(1.13+.37*beat+.25*crescendo)+flare*vec3(.032,.041,.052);
    sceneColor*=1.-.43*smoothstep(.50,1.95,length(p*vec2(.8,.94)));
    vec3 film=pow(1.-exp(-1.20*sceneColor),vec3(.47));
    film=mix(film,vec3(.89,.966,.96),type(p)*.94);
    float noise=hash(gl_FragCoord.xy+floor(t*24.))-.5;
    film+=noise*.023;
    float shutter=smoothstep(0.,.64,t)*(1.-smoothstep(57.35,60.0,t));
    color=vec4(max(vec3(0),film*shutter),1.);
}
