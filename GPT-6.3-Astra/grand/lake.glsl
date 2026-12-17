layout(binding=1)uniform sampler2D view;
layout(binding=5)uniform sampler2D maple;
layout(binding=6)uniform sampler2D skiff;
void main(){
    season();
    vec2 p=(gl_FragCoord.xy/res-.5)*aspect;
    float h=water-p.y;
    if(h>0.){
        float y=h+.025;
        vec2 uv=vec2(p.x,y)*vec2(8.,131.);
        float nx=fbm(uv+vec2(.38*t,-.58*t));
        float n=fbm(uv*vec2(2.,2.7)-t*.55+nx);
        p.y=water+h*.77+.83*y*(nx-.5)+.31*y*(n-.5);
        p.x+=.12*y*(n-.5);
        vec3 c=texture(view,p/aspect+.5).rgb;
        c=mix(c,mix(vec3(.247,.469,.487),ink,night),.28+.61*h);
        c+=cream*(.11+.34*S(.7,.82,n))*S(.46,.79,nx);
        float gleam=abs(p.x-sun.x)+.31*(.5-n);
        c+=gold*S(.177,.024,gleam)*S(.51,.68,nx);
        C=vec4(c,1);
    }else C=texture(view,p/aspect+.5);
    vec2 orig=(gl_FragCoord.xy/res-.5)*aspect;
    vec2 b=orig-vec2(-.37+.018*age,water-.059-.033*sin(.062*age));
    b.y+=.0015*sin(t*1.3);
    float size=.212+.0013*age;
    float side=b.y;
    if(t>28.&&t<71.){
        // Drum strikes send narrow rings through the reflection.
        float a=mod(t,2.);
        for(int i=0;i<4;i++){
            float delay=a+2.*i;
            float radius=.106*sqrt(delay);
            vec2 q=vec2(b.x-.01+delay*.018,(b.y+.003)*6.);
            float edge=length(q)-radius;
            float echo=exp(-.56*delay)*S(.0,.08,delay);
            float wave=exp(-220.*abs(edge))+.43*exp(-208.*abs(edge+.014));
            C.rgb=mix(C.rgb,cream,.86*echo*wave*(1.-bridge));
        }
    }
    if(side<0.)b=vec2(b.x,-b.y+.036*fbm(119.*b+t*.2));
    vec4 cutout=texture(skiff,b/vec2(size,size*.5)+vec2(.5,.05));
    C.rgb=lay(C.rgb,cutout*(1.-bridge)*(side>0.?1.:.42));
    vec2 u=(orig+vec2(.94+.009*age,-.043+.0015*age));
    u+=vec2(.009,.013)*sin(2.4*u.x+4.*u.y+.44*t)*u.x;
    vec4 leaves=texture(maple,u*vec2(1.,1.5));
    C.rgb=lay(C.rgb,leaves*(1.-bridge));
}
