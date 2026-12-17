out vec4 color;

float smoke(vec2 p) {
    vec2 i=floor(p),f=fract(p);
    f=f*f*(3.-2.*f);
    return mix(mix(hash(i),hash(i+vec2(1,0)),f.x),
               mix(hash(i+vec2(0,1)),hash(i+1.),f.x),f.y);
}
float wire(float x,float width) {
    return 1.-smoothstep(width,width+2.1/res.y,abs(x));
}
float sparks(vec2 p,float scale,float id) {
    vec2 n=p*scale;
    vec2 grid=floor(n);
    float h=hash(grid+id);
    vec2 f=fract(n)-vec2(.16+.68*h,.13+.74*hash(grid+h));
    return exp(-dot(f,f)*(100.+190.*h))*
        (smoothstep(.72,.99,h)+pow(h,5.)*.15)*
        (.36+.64*pow(.5+.5*sin(h*573.+t*(.4+h)*2.),2.));
}
void main() {
    vec2 uv=pixel(),p=uv-center();
    float radius=length(p),angle=atan(p.y,p.x);
    float g=gather(),s=seal(),f=calibrate(),unit=2./res.y;
    float bands=smoke(p*2.3+vec2(.12*t,0));
    float nebula=smoke(vec2(p.x*.88,p.y*2.8)+vec2(-t*.082,t*.06)+bands*.75);
    nebula*=(1.-smoothstep(.08,1.48,abs(p.y+.28*p.x)));
    float hole=(.28+.72*smoothstep(.10,.92,radius));
    vec3 low=vec3(.005,.008,.021)+vec3(.008,.026,.047)*nebula*hole;
    low+=vec3(.047,.014,.007)*pow(nebula,4.)*(1.-s*.75);
    low*=exp(-.69*dot(uv*vec2(.65,1.),uv*vec2(.65,1.)));
    float drift=1.-.81*g+.23*f;
    low+=vec3(.27,.42,.56)*drift*sparks(uv+vec2(t*.002,.006*t),92.,3.);
    low+=vec3(.41,.23,.11)*drift*sparks(uv+vec2(-.005*t,.004*t),67.,5.);
    low+=vec3(.042,.11,.20)*drift*sparks(uv,154.,16.);

    p/=mix(1.,.75,s);
    vec2 wobble=p*vec2(1.,1.+(1.-f)*.14*sin(t*.21));
    float orbit=length(wobble);
    float measure=fract((angle+.3)*24./tau);
    float tick=wire((measure-.5)*radius*.26,.002);
    float teletick=wire((fract((angle+.3)*120./tau)-.5)*radius*.052,.0001);
    float modulated=length(p)-(sin(angle*8.+t*.29)+cos(angle*5.-t*.22))*.025*(1.-f);
    float echo1=modulated-.81;
    float echo2=modulated-.916;
    float instrument=wire(echo1,.0011)*.49+wire(echo2,.001)*.27+
        teletick*(step(.834,orbit)-step(.847,orbit))*.37+
        tick*(step(.861,orbit)-step(.91,orbit))*.66;
    instrument+=.42*wire(orbit-.965,.001)*smoothstep(.25,.45,sin(angle*4.));
    instrument+=.24*wire(orbit-1.003,.001)*smoothstep(-.2,.5,cos(angle*8.+t*.2));
    instrument+=.17*wire(orbit-.757,.0008)*smoothstep(.2,.52,cos(angle*12.+t*.36));
    float sweep=pow(max(0.,cos(angle-t*.29)+.0),68.);
    float chase=exp(-abs(echo1)*85.)*sweep*.74;
    float scan=wire(abs(orbit-.885)-.036,.0008)*pow(max(0.,cos(angle+t*.12)),24.);
    vec3 gauge=mix(vec3(.045,.15,.24),vec3(.20,.28,.30),f);
    low+=(instrument*(.23+.77*s)+chase+scan*.24)*gauge*g*(.80+.2*key);

    float partial=sin(angle*3.4+.9*t)*sin(angle*4.-t*.63);
    float tremor=sin(angle*17.+t*2.3)*.009*(1.-g)+sin(angle*4.-t*.7)*.023;
    float seedRadius=.14+.24*g+.018*beat;
    float filament=wire(radius-seedRadius+tremor,.0012)*smoothstep(-.10,.54,partial);
    float ember=exp(-12.*abs(radius-seedRadius+tremor))*smoothstep(.66,.95,partial);
    low+=vec3(.17,.59,.74)*(filament*.63+ember*.06)*smoothstep(1.8,5.4,t)*(1.-f);
    low+=vec3(.32,.11,.026)*exp(-length(p*vec2(2.4,3.4))*3.6)*(key*.55+beat*.64)
         *smoothstep(4.,8.,t)*(1.-.80*f);
    low+=vec3(.036,.11,.129)*exp(-1.9*radius)*crescendo;
    float crosshair=wire(p.x,.0003)*wire(abs(p.y)-.029,.015)+
                    wire(p.y,.0003)*wire(abs(p.x)-.029,.015);
    low+=g*.09*crosshair*vec3(.71,.87,.94)*(.25+.75*s);

    
    float impulse=t-42.;
    if(impulse>0. && impulse<1.75) {
        float wave=(radius-.43-impulse*.83)/(.006+.028*impulse);
        float chatter=.66+.34*cos(angle*48.+impulse*8.);
        float shock=exp(-wave*wave)*exp(-3.2*impulse)*chatter*min(1.,impulse*34.);
        low+=vec3(.72,.43,.18)*shock;
    }
    float inlay=1.-smoothstep(.24,.85,radius);
    low+=vec3(.25,.104,.032)*inlay*inlay*crescendo*.28;
    low+=vec3(.011,.015,.019)*wire(abs(uv.y)-.914,unit*.12)
        *(1.-smoothstep(1.43,1.62,abs(uv.x)))*s;
    color=vec4(low,1);
}
