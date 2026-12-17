layout(binding=2)uniform sampler2D painting;
layout(binding=7)uniform sampler2D lettering;
float box(vec2 p,vec2 size){
    p=abs(p)-size;
    return length(max(p,0))+min(0,max(p.x,p.y));
}
vec3 lastMark(vec3 c,vec2 p,vec3 paper,float grain,float tooth){
    float age=S(115.,121.,t);
    vec2 d=p-vec2(.0,.072);
    float water=fbm(vec2(p.x*3.,p.y*4.)+.36*tooth);
    float wipe=S(.07,.22,age*.94-abs(p.y-.34)*.84+.37*(water-.5));
    float keep=sat(1.-S(-.32,.08,p.y)*.87);
    vec3 hand=mix(paper,c,.023+.2*keep);
    hand=mix(hand,paper*.93,.24*S(.54,.65,water));
    c=mix(c,hand,wipe);
    float scale=1.+.037*S(118.,128.,t);
    vec2 q=d/scale;
    float radius=.106;
    float sun=length(q-vec2(-.239,.0));
    float rise=S(116.,120.,t);
    c=mix(c,scarlet,(1.-S(radius*rise-.003,radius*rise+.001,sun+tooth*.003))*rise);
    c=mix(c,gold,lineArt(sun-.123,.00072)*rise*.86);
    vec3 metal=mix(vec3(.707,.431,.091),gold,.74*water+.21*grain);
    float ring=lineArt(sun-.126,.00038);
    c=mix(c,metal,ring*rise);
    // Ink the five letters left to right with a frayed leading edge.
    vec2 st=(q+vec2(.008,0))/vec2(1.34,.335)+.5;
    float alpha=S(.0,.1,1.39*S(118.15,121.22,t)-.659-p.x+.12*(water-.54));
    vec4 mark=texture(lettering,st+.0019*(vec2(grain,tooth)-.5));
    c=lay(c,mark*alpha);
    // A red artist's seal with a crane picked out in paper.
    vec2 u=(q-vec2(.61,-.063)+.002*vec2(grain,tooth))*27.;
    float stamp=box(u,vec2(.76,.959))-.1;
    float frame=abs(stamp+.178)-.035;
    float wing=abs(u.y-.49*abs(u.x)+.05)-.079;
    wing=max(wing,abs(u.x)-.56);
    float neck=abs(u.x+.15*sin(u.y*4.))-.061;
    neck=max(neck,abs(u.y)-.57);
    float seal=S(121.,121.44,t)*S(.05,-.03,stamp)*S(-.01,.04,min(frame,min(wing,neck)));
    c=mix(c,scarlet*.94,seal*(.89+.11*grain));
    return c;
}
void main(){
    season();
    vec2 uv=gl_FragCoord.xy/res;
    uv.y=1.-uv.y;
    vec2 p=(uv-.5)*aspect;
    float n=hash(floor(uv*res));
    float grain=fbm(p*472.);
    float tooth=fbm(p*94.);
    uv+=vec2(grain-.5,tooth-.5)*vec2(.003,.004);
    vec3 c=texture(painting,uv).rgb;
    vec3 paper=mix(vec3(.948,.884,.746),vec3(1.,.989,.896),.26+.54*fbm(p*3.2));
    if(t<36.)c=firstMark(c,p,paper,grain,tooth);
    if(t>115.)c=lastMark(c,p,paper,grain,tooth);
    c*=.94+.123*tooth+.18*(grain-.5)+.058*(n-.5);
    c=mix(c,cream,.041);
    c*=1.02-.11*dot(p,p);
    c*=1.-S(125.1,127.95,t);
    C=vec4(c,1);
}
