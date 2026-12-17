layout(binding=3)uniform sampler2D island;
layout(binding=4)uniform sampler2D distant;
layout(binding=5)uniform sampler2D maple;
layout(binding=6)uniform sampler2D skiff;

// Clouds are low ribbons of ink over a split fountain sky gradient.
vec3 sky(vec2 p){
    float h=p.y-water;
    float m=S(.04,.89,h);
    vec3 lo=mix(vec3(1.,.945,.794),vec3(.986,.402,.19),dawn);
    vec3 hi=mix(vec3(.47,.697,.72),vec3(.204,.327,.489),dawn);
    lo=mix(lo,vec3(.486,.277,.295),night);
    hi=mix(hi,vec3(.031,.07,.155),night);
    vec3 paper=mix(lo,hi,m);
    vec2 q=(p+vec2(.004*t+.048*travel,0))*vec2(1.7,8.);
    float clouds=fbm(q+fbm(q*1.6));
    float glow=length(p-sun);
    float radius=.114+.067*high+.017*S(28.,45.,t)+.083*bridge-.038*dawn+.004*pulse(t);
    float n=fbm(55.*p);
    float halo=radius/(glow+.001);
    paper+=vec3(.19,.168,.085)*min(1.6,halo)*(.45+dawn+.16*pulse(t));
    paper=mix(paper,cream,.28*S(.51,.81,clouds)*(1.-night));
    // Hollow golden orbit around the sun
    float line=abs(glow-radius*1.17);
    paper=mix(paper,vec3(1,.808,.444),.88*(1.-S(.00032,.00145,line))*(.4+.6*n));
    if(night>.0){
        vec2 gal=p+.003*t;
        float dust=fbm(gal*3.+vec2(0,fbm(gal*4.)*2.7));
        paper+=high*vec3(.17,.14,.08)*S(.36,.86,dust);
        vec2 st=(p+vec2(.004,.001)*t)*90.;
        float star=S(.93,1.,hash(floor(st)))*S(.168,.001,length(fract(st)-.5));
        paper+=star*cream*night*(.66+.3*cos(t*1.3+st.y));
    }
    vec3 pigment=mix(vec3(.99,.158,.067),vec3(.949,.369,.084),sat(.64-3.*(p.y-sun.y)));
    pigment=mix(pigment,vec3(1.15,.975,.635),dawn);
    pigment=mix(pigment,vec3(1.09,.651,.233),night);
    pigment*=.959+.079*n;
    float wet=glow-radius+.0019*(n-.5);
    paper=mix(paper,pigment,1.-S(-.001,.001,wet));
    float shadow=length((p-sun)+vec2(.037,-.031)*(.6+night*.53));
    paper=mix(paper,hi*.77,night*S(.45,.94,night)*(1.-S(.0,.001,shadow-radius*.94)));
    paper+=night*gold*(.12*exp(-abs(wet)*34.)+.023/(abs(wet)+.1))*S(-.02,.1,p.x-sun.x+.062);
    // Combed edge of a bank of cloud
    float haze=fbm((p+vec2(.003*t+.075*travel,0))*vec2(2.4,28.)+11.);
    float edge=haze+.3*clouds+.1*n;
    vec3 lit=mix(cream,vec3(.963,.556,.321),dawn);
    lit=mix(lit,vec3(.813,.533,.419),night);
    paper=mix(paper,lit,S(.79,.84,edge)*(.55+.16*n)*(.99-.84*night));
    paper=mix(paper,vec3(1.,.808,.525),.47*S(.017,.0,abs(edge-.815))*(1.-.72*night));
    return paper;
}
float cliff(float x,float seed){
    return fbm(vec2(1.4*x,seed))+.19*fbm(vec2(10*x,seed+21.));
}
vec3 terrain(vec3 col,vec2 p){
    vec3 rock=mix(vec3(.09,.212,.267),vec3(.204,.15,.237),dawn);
    vec3 mist=mix(cream,vec3(1,.686,.41),dawn);
    mist=mix(mist,vec3(.262,.302,.476),night);
    rock=mix(rock,vec3(.017,.032,.087),night);
    vec2 uv=vec2(p.x,p.y-water);
    float fleck=fbm(uv*vec2(66,31));
    float blotch=fbm(uv*vec2(10,4));
    float h=uv.y;
    float wisp=fbm(uv*vec2(3.2,36)+vec2(-t*.047,0));
    // A snow line pulled into the grooves of the cone.
    float x=uv.x+.39+.12*travel;
    float xx=abs(x/zoom);
    float summit=.512*zoom;
    float ridge=cliff(x*5.,19.);
    float slope=1.16*pow(max(0.,xx-.037),.84);
    float height=summit*exp(-slope*1.61)+.023*(ridge-.57);
    float edge=h-height;
    if(edge<.002){
        float r=x/(summit-h+.065);
        float vein=fbm(vec2(29.*r,5.*h)+blotch);
        float shade=fbm(vec2(7.*r,2.*h));
        float dry=vein*.42+fleck*.2+shade*.38;
        float lit=S(-.25,.84,r+.15*dry);
        float snow=S(.706,.727,h/summit+.59*(dry-.48)+.14*(lit-.5));
        vec3 face=mix(rock,vec3(.37,.516,.608),sat(.69*lit+.8*(dry-.45)));
        face=mix(face,mix(vec3(.657,.729,.77),cream,lit),snow);
        face*=.72+.48*dry;
        float fade=.18+.67*S(.43,.11,h+.128*(wisp-.5));
        col=mix(col,mix(face,mist,fade),1.-S(-.001,.001,edge));
    }
    // Successive dry brush ridges cut through pockets of flat mist.
    for(int i=0;i<6;i++){
        float j=float(i);
        float f=j/5.;
        float u=p.x+travel*(.26+1.63*f);
        float v=u*(2.+j*.22)+11.*j;
        float rid=cliff(v,.11+j*1.61);
        float hill=.184-.054*j+.063*cos(u*5.+j*3.1);
        hill+=.072*sin(u*6.-j*2.7);
        float side=S(.12,.9,abs(u-.1+.22*sin(j)));
        float top=zoom*(hill+.22*(rid-.6)+side*(.12+.05*j)*sin(2.4*j+1.4)*(1.-.53*dawn));
        top+=.006*(fleck-.5);
        float dh=top-h;
        if(dh>-.002){
            float brush=fbm(vec2(v*7.+1.8*blotch,h*7.));
            float shading=.7*brush+.3*fleck;
            float fog=S(.25,.025,h+.20*(wisp-.5));
            float tint=.79-.156*j+.26*(shading-.5)+.1*(blotch-.4);
            tint+=.61*fog*(1.-tint)*(1.-.49*f);
            vec3 c=mix(rock,mist,sat(tint));
            c*=.93+.15*fleck-.07*exp(-90.*abs(dh));
            col=mix(col,c,S(-.001,.001,dh));
        }
    }
    return mix(col,mist,.44*S(.11,.0,h+.075*(wisp-.5)));
}
void main(){
    season();
    vec2 p=(gl_FragCoord.xy/res-.5)*aspect;
    vec3 col=sky(p);
    col=terrain(col,p);
    float cut=S(47.,49.,t)*(1.-S(62.,65.,t));
    float size=.88+.012*age+.52*cut;
    float x=.535-.008*age+.085*cut+.18*bridge;
    vec2 patchUV=vec2(p.x-x,p.y-water);
    vec2 q=patchUV/vec2(size,size*.5)+vec2(.5,.049);
    vec4 plate=texture(island,q);
    vec4 trees=texture(distant,vec2(p.x+travel+.87,p.y-water)*vec2(.91,2.73)+vec2(.5,.044));
    trees*=1.-S(-.48,-.32,p.x+travel+.92*(p.y-water));
    vec3 grove=lay(col,trees);
    col=mix(col,grove,.68*(1.-bridge));
    col=lay(col,plate*(1.-S(.91,1.,bridge)));
    col=mix(col,vec3(.277,.284,.386),night*.22*S(.31,.1,p.y-water));
    C=vec4(col,1);
}
