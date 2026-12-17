#version 130
/* Imago. Analytic projections of spun silk, a split chrysalis, and two
   overlapping pairs of scale-covered wings. Coordinates are in half-heights. */
uniform float t;
uniform vec2 res;
const float PI=3.141592654, TAU=6.283185307;
const vec3 aqua=vec3(.38,.89,.88), gold=vec3(.98,.65,.30);
float px;
float sat(float x){return clamp(x,0.,1.);}
float sq(float x){return x*x;}
float hash(vec2 p){
    vec3 a=fract(vec3(p.xyx)*vec3(.1031,.1030,.0973));
    a+=dot(a,a.yzx+33.33);
    return fract((a.x+a.y)*a.z);
}
float noise2(vec2 p){
    vec2 i=floor(p), f=fract(p); f=f*f*(3.-2.*f);
    return mix(mix(hash(i),hash(i+vec2(1,0)),f.x),mix(hash(i+vec2(0,1)),hash(i+1.),f.x),f.y);
}
mat2 rot(float a){float c=cos(a),s=sin(a);return mat2(c,s,-s,c);}
float mask(float s){return 1.-smoothstep(-px*.65,px*.65,s);}
float seg(vec2 p,vec2 a,vec2 b){vec2 v=b-a;return length(p-a-v*sat(dot(p-a,v)/dot(v,v)));}
float ell(vec2 p,vec2 r){return (length(p/r)-1.)*min(r.x,r.y);}
float gaussian(float x){return exp(-x*x);}
float swell(float a,float b,float x){return smoothstep(a,b,x);}
float beat(float subdivision){return exp(-fract(t*subdivision)*6.5);}
vec3 backplane(vec2 p){
    float cloud=noise2(p*2.+vec2(.013*t,.014*t))*.52+noise2(p*5.-.008*t)*.30+noise2(p*13.+.011*t)*.18;
    vec3 col=mix(vec3(.011,.016,.033),vec3(.047,.111,.157),cloud*.63);
    float depth=exp(-dot((p-vec2(.09,.10))*vec2(.77,1.22),(p-vec2(.09,.10))*vec2(.77,1.22)));
    col+=vec3(.025,.085,.096)*depth*(.60+cloud);
    float light=gaussian((p.x+.31+.47*p.y)*1.85)*sat(.56+.44*p.y);
    col+=vec3(.039,.091,.104)*light*(.23+.77*cloud);
    col+=vec3(.055,.019,.025)*gaussian((p.x-1.04-p.y*.24)*1.6);
    return col;
}
/* Floating pollen in several focal planes. A finite footprint in each grid
   cell keeps the field independent of the display's pixel density. */
vec3 motes(vec2 p,float scale,float seed,float blur){
    p=(p+vec2(.008*t+sin(.07*t+seed)*.029,.006*t))*scale;
    vec2 id=floor(p),q=fract(p)-.5;
    float r=hash(id+seed);
    vec2 center=.7*(vec2(hash(id+3.+seed),hash(id+.1+seed))-.5);
    float d=length(q-center),radius=mix(.005,.038,r)*blur;
    float core=1.-smoothstep(radius*.3,radius+px*scale,d);
    float halo=gaussian(d/(radius*2.8));
    float brightness=sq(r)*(.72+.28*sin(t*.8+r*43.));
    return mix(aqua,gold,hash(id+seed+7.))*(core*.38+halo*.08)*brightness;
}
float capsuleRadius(float y){
    float h=clamp((y+.63)/1.24,0.,1.);
    return .333*pow(max(.00001,sin(PI*h)),.70)*(.79+.27*h)
           * (1.+.023*sin(32.*h)+.016*sin(51.*h));
}
vec3 cocoon(vec3 col,vec2 p,float wind,float splitting){
    float side=sign(p.x);
    p.x-=side*(.41*splitting+splitting*.10*p.y);
    p=rot(side*.26*splitting)*p;
    p.y+=splitting*.12;
    float fracture=.007*sin(p.y*33.)+.004*sin(p.y*71.);
    if(splitting>0. && p.x*side<fracture*side*splitting) return col;
    float rad=capsuleRadius(p.y);
    float bodyAlpha=swell(9.,22.,t)*(1.-swell(35.,42.,t));
    if(abs(p.y)<.63 && abs(p.x)<rad+px){
        float nx=clamp(p.x/max(rad,.001),-1.,1.);
        float nz=sqrt(max(0.,1.-nx*nx));
        float ang=atan(nx,max(.001,nz)), y=p.y;
        float n=noise2(vec2(ang*15.,y*43.))*.55+noise2(vec2(ang*27.,y*79.))*.32;
        float bands=sin(y*63.+7.*sin(2.*y)+2.1*cos(ang*2.));
        float flute=abs(sin(ang*10.+2.*sin(y*4.1+ang)));
        float rib=smoothstep(.89,.995,bands)*(.17+.83*nz);
        float cell=.4+.6*flute;
        float diffuse=sat(dot(vec3(nx,.27,nz),normalize(vec3(-.60,.65,.55))));
        vec3 shell=mix(vec3(.051,.045,.054),vec3(.31,.188,.104),diffuse*cell);
        shell*=.48+.67*n+.30*cell;
        shell+=gold*(rib*.54+gaussian((nx+.62+.12*sin(y*7.))*11.)*.24*cell);
        shell+=aqua*(pow(1.-nz,2.5)*.52+gaussian((nx-.47+.08*sin(y*7.))*13.)*.25)*cell;
        float crack=abs(p.x+.012*sin(y*32.)+.013*sin(y*11.));
        shell+=gold*exp(-crack*100.)*swell(28.,35.,t)*(.46+.37*beat(1.5));
        col=mix(col,shell,bodyAlpha*mask(abs(p.x)-rad));
    }
    /* Longitude on a tapered surface projects to a sine in x. The same
       strands begin as unconstrained splines in the first movement. */
    if(t<43. && abs(p.y)<1.62 && (wind<.95 || abs(p.x)<rad+.17)){
        vec3 silk=vec3(0);
        // The first movement strikes glass on eighths 0, 5, then 3.
        // A pulse runs down one family of fibres with each new attack.
        float stepInBar=mod(t*3.,8.);
        float onset=0.;
        if(t>=8. && stepInBar>=3.) onset=3.;
        if(t>=2.66667 && stepInBar>=5.) onset=5.;
        if(t>=16.) onset=floor(stepInBar*.5)*2.;
        if(t>=21.3333) onset=floor(stepInBar);
        float age=(stepInBar-onset)/3.;
        float struck=exp(-age*2.4);
        float active=floor(t*.375)*2.+onset;
        for(int i=0;i<42;i++) {
            float k=float(i),v=fract(k*.618034+.24);
            float strand=swell(k*.12-.8,k*.12+1.0,t);
            float endy=1.64-wind*(1.005+.035*v);
            float endFade=1.-smoothstep(endy*.82,endy,abs(p.y));
            if(endFade<.001) continue;
            float ang=k*2.39996+t*(.19+.018*sin(k)) + p.y*(3.0+7.*v) + .24*sin(p.y*6.+k*.6);
            float freeX=.45*sin(k*5.353)+.24*sin(p.y*(2.2+v)+k*.38+t*.31)
                       +.13*sin(p.y*7.+k*.87-t*.27);
            freeX+=.035*sin(13.*p.y+k+t*.4)+.05*p.y;
            float boundX=rad*sin(ang)*(1.02+.065*v);
            float center=mix(freeX,boundX,wind);
            float delta=abs(p.x-center);
            float z=cos(ang);
            float facing=mix(.16,1.,smoothstep(-.62,.72,z));
            float thickness=mix(.00075,.00165,v)*(1.+.25*(1.-wind));
            float line=1.-smoothstep(thickness*.35,thickness+px*1.1,delta);
            float glint=pow(.5+.5*sin(p.y*(9.+7.*v)-t*1.6+k*.82),12.);
            vec3 hue=mix(mix(vec3(.22,.39,.48),aqua,.48+.43*v),gold,smoothstep(.45,.95,v));
            float travel=gaussian((p.y+.67-age*1.48-.19*sin(k))*8.)*struck;
            float pick=.5+.5*cos(k*.91-active*2.3);
            float intensity=(.20+.31*v+.80*glint+1.4*travel*pick)*facing*endFade*strand;
            silk+=hue*(line+exp(-delta*160.)*.105)*intensity;
        }
        col+=silk*(1.-swell(34.6,41.3,t))*.82;
    }
    return col;
}

/* Distances to the two primary wing membranes. The leading edge rises
   smoothly to an acute apex. The scalloped hindwing grows two long tails. */
float fore(vec2 p,out vec2 uv){
    float x=(p.x-.013)/1.19,u=clamp(x,0.,1.), arc=max(0.,sin(PI*u));
    float notches=(.012+.006*sin(26.*u))*sin(64.*u)*swell(.42,.86,u);
    float high=.087+.525*u+.128*arc+.040*pow(arc,.48);
    float low=.087+.525*u-.446*pow(arc,.80)+notches;
    uv=vec2(u,(p.y-low)/max(.01,high-low));
    return max(max(low-p.y,p.y-high),max(-x,x-1.)*.91);
}
float hind(vec2 p,out vec2 uv){
    float x=(p.x-.004)/.885,u=clamp(x,0.,1.), arc=max(0.,sin(PI*u));
    float high=-.049+.077*u+.29*pow(arc,.84);
    float low=-.049+.077*u-.426*pow(arc,.70)-.023*sin(44.*u)*arc;
    uv=vec2(u,(p.y-low)/max(.01,high-low));
    return max(max(low-p.y,p.y-high),max(-x,x-1.)*.68);
}
float tail(vec2 p){
    float u=sat((-p.y-.26)/.53);
    float cx=.587+.064*u+.041*sin(PI*u);
    float width=mix(.079,.0026,u)+.024*sin(PI*u*2.)*(1.-u);
    return max(max(-.79-p.y,p.y+.25),abs(p.x-cx)-width);
}
/* The ocelli have a dark vitreous centre, two pigmented rings and a
   crescent of pale scales. Offset pupils give each spot a direction. */
vec3 eyespot(vec3 base,vec2 q,float sheen,float pebble){
    q=rot(-.23)*q;
    float a=atan(q.y,q.x);
    float r=length(q)*(1.+.032*sin(5.*a)+.021*sin(9.*a+.3));
    vec3 rim=mix(vec3(.16,.109,.058),vec3(.83,.52,.20),.48+.48*cos(a-.8));
    vec3 c=mix(base,vec3(.021,.047,.060),1.-smoothstep(.98,1.16,r));
    c=mix(c,rim,1.-smoothstep(.84,.92,r));
    c=mix(c,mix(vec3(.109,.270,.258),vec3(.22,.75,.68),sheen),1.-smoothstep(.72,.78,r));
    c=mix(c,vec3(.016,.027,.057),1.-smoothstep(.59,.67,length(q-vec2(-.035,.015))));
    float l=length((q-vec2(-.13,.11))*vec2(.88,1.35));
    float crescent=(1.-smoothstep(.41,.46,l))*smoothstep(.30,.36,length(q-vec2(.07,-.11)));
    c=mix(c,mix(vec3(.60,.72,.60),vec3(1.,.88,.62),sheen),crescent);
    return c*(.82+.25*pebble);
}
vec3 wingPaint(vec2 p,vec2 uv,float d,bool upper,float lighting,float side){
    float u=uv.x,v=uv.y;
    float bend=sin(9.*u-2.*v)*.033+.013*sin(17.*u+2.*v);
    float arc=length((p-vec2(-.12,upper?.10:.02))*vec2(1.,upper?1.03:1.32));
    float angle=atan(p.y-(upper?.086:-.025),p.x+.012);
    float marbling=noise2(p*19.)*.48+noise2(p*47.+2.9)*.30+noise2(p*96.)*.22;
    /* Overlapping scales run in staggered rows and catch light on the lip. */
    vec2 s=rot(upper?-.42:.39)*p*vec2(107.,153.);
    s+=vec2(.75*sin(9.*p.y+3.*p.x),.90*sin(6.*p.x-4.*p.y));
    float row=floor(s.y), cy=fract(s.y);
    float sx=s.x+.5*mod(row,2.);
    float cx=fract(sx)-.5;
    float cap=.97-.74*cx*cx-.018*cos(31.*cx);
    float lip=cap-cy;
    if(lip<0.){
        row+=1.;
        sx=s.x+.5*mod(row,2.);
        cx=fract(sx)-.5;
        cy-=1.;
        lip=1.;
    }
    float rnd=hash(vec2(floor(sx),row));
    float keel=.5+.5*cos(37.*cx+.86*cy+.8*rnd);
    float scales=gaussian(lip*9.)*.56+.21*rnd+.16*cy+.13*keel;
    float sheen=.5+.5*sin(8.*arc+lighting*2.+.78*sin(angle*4.)+marbling*.55);
    vec3 base=mix(vec3(.026,.097,.139),vec3(.132,.520,.498),.20+.80*sheen);
    if(!upper) base=mix(vec3(.037,.062,.137),vec3(.124,.417,.445),.21+.78*sheen);
    float plume=.5+.5*sin(10.*arc+2.2*sin(angle*2.)+2.*marbling);
    base+=vec3(.045,.100,.075)*plume;
    /* An undulating bronze sash crosses the wings, followed by charcoal,
       malachite, and a narrow run of pale marginal lunules. */
    float band=u-(upper?.65:.73)-bend+.12*(v-.5);
    float inner=gaussian((band+.10)*14.);
    base=mix(base,vec3(.039,.071,.101),inner*.86);
    float copper=gaussian(band*(upper?17.:19.));
    base=mix(base,mix(vec3(.32,.225,.101),vec3(.75,.53,.230),plume),copper*.94);
    float edging=gaussian((band-.063)*50.);
    base=mix(base,vec3(.61,.70,.44),edging*.65);
    float outer=swell(.79,1.,u);
    base=mix(base,vec3(.15,.127,.196)+.06*sheen,outer*.74);
    /* Veins radiating from the wing's fulcrum split nearer its edge. */
    float theta=angle+.055*sin(5.*arc+angle*3.)+.013*sin(12.*arc);
    float v1=abs(sin(theta*(upper?15.:13.)+arc*1.1));
    float v2=abs(sin(theta*(upper?28.:25.)-3.*arc+sin(arc*6.)));
    float primary=gaussian(v1*9.*max(.32,arc));
    float branch=gaussian(v2*16.)*swell(.27,.51,u);
    base*=1.-.58*primary-.19*branch;
    base+=vec3(.20,.26,.18)*gaussian((v1-.10)*15.)*.49;
    float striae=.5+.5*sin(theta*119.+5.*arc+marbling*1.5);
    base*=.83+.12*striae+.12*marbling;
    float border=exp(min(0.,d)*45.);
    base=mix(base,vec3(.048,.059,.094),.79*border);
    base+=vec3(.68,.52,.29)*gaussian((d+.0095)*174.)*(.56+.35*sin(27.*arc));
    float moons=gaussian((d+.035)*66.)*smoothstep(.18,.85,sin(theta*51.+arc*5.))*swell(.38,.72,u);
    base+=vec3(.42,.60,.51)*moons*.76;
    vec2 spot=upper?(p-vec2(.785,.288))/vec2(.112,.091):(p-vec2(.459,-.204))/vec2(.155,.147);
    base=eyespot(base,spot,sheen,rnd);
    base*=.73+.30*marbling+.19*rnd+.28*scales;
    base+=mix(aqua,vec3(.83,.65,.48),sheen)*scales*(.058+.068*sheen);
    float reflection=gaussian((u-(.37+.24*sin(.64*t+side*.47))+.13*v)*8.);
    base+=vec3(.065,.19,.16)*reflection*(.27+.73*scales);
    float sweep=gaussian((arc-fract(t*.375)*1.65)*8.);
    base+=vec3(.095,.17,.11)*sweep*(primary*.62+scales*.32);
    return base;
}
vec3 wings(vec3 col,vec2 p,float openness,float exposure){
    float side=p.x<0.?-1.:1.;
    float flap=sin((t-34.66667)*2.35619+sin(.27*t)*.24+side*.057);
    float span=.04+.96*openness;
    span*=1.-.113*(.5+.5*flap)*openness;
    vec2 w=vec2(abs(p.x)/span,p.y);
    w.y-=(1.-span)*.35*pow(w.x,1.35);
    w.y-=.023*sin(w.x*4.2+t*.8)*w.x;
    if(w.x>1.23 || abs(w.y)>.87) return col;
    vec2 hu,fu;
    float h=hind(w,hu), f=fore(w,fu), tailD=tail(w);
    float light=.73*flap+.55*sin(.31*t)+.15*side;
    if(tailD<px){
        vec3 tailCol=mix(vec3(.042,.096,.13),vec3(.18,.50,.46),.50+.5*cos(w.x*84.+w.y*4.));
        tailCol*=.70+.43*noise2(vec2(w.x*377.,w.y*119.));
        tailCol+=gold*gaussian((tailD+.009)*155.)*.59;
        col=mix(col,tailCol,mask(tailD)*exposure);
    }
    if(h<px){
        vec3 c=wingPaint(w,hu,h,false,light,side);
        c*=.84+.16*swell(.0,.28,abs(f));
        col=mix(col,c,mask(h)*exposure);
    }
    if(f<px){
        vec3 c=wingPaint(w,fu,f,true,light,side);
        float baseShade=swell(.00,.29,w.x);
        c*=.56+.44*baseShade;
        col=mix(col,c,mask(f)*exposure);
    }
    return col;
}
vec3 insect(vec3 col,vec2 p,float open,float visible){
    col=wings(col,p,open,visible);
    vec2 q=vec2(abs(p.x),p.y);
    /* Feathery, double-combed antennae. Individual barbules grow on a
       curved spine and taper to its tip. */
    if(q.y>.155 && q.y<.54){
        float u=sat((q.y-.155)/.38);
        float x=.019+.247*pow(u,1.22)+.035*sin(PI*u);
        float e=q.x-x, width=.048*pow(max(0.,sin(PI*u)),.75);
        float phase=(u-abs(e)*2.9)*22.;
        float tine=max(abs(e)-width,abs(fract(phase)-.5)*.014-.0012);
        float stem=max(abs(e)-.0023,u-.997);
        vec3 antenna=mix(vec3(.35,.388,.30),vec3(.85,.79,.53),u);
        col=mix(col,antenna,mask(min(stem,tine))*visible*(.82+.18*sin(u*13.)));
    }
    if(q.x<.14 && q.y<.22 && q.y>-.44) {
        float abdomen=ell(p-vec2(0,-.132),vec2(.044,.215));
        float thorax=ell(p-vec2(0,.052),vec2(.064,.111));
        float head=ell(p-vec2(0,.155),vec2(.043,.055));
        float fuzz=.0024*(noise2(p*368.)-.5);
        float silhouette=min(min(abdomen,thorax),head)+fuzz;
        if(silhouette<px){
            float rib=.5+.5*cos((p.y+.12)*163.+3.*sq(q.x/.05));
            float nap=noise2(vec2(p.x*680.,p.y*106.+abs(p.x)*150.));
            float rounded=sat(1.-abs(p.x+.011)/.066);
            vec3 c=mix(vec3(.074,.055,.061),vec3(.46,.32,.167),rounded)*(.65+.52*nap);
            if(abdomen<thorax) c*=.50+.58*pow(rib,.42);
            else c+=vec3(.23,.20,.12)*nap*nap;
            float collar=gaussian((p.y-.119+.18*q.x)*139.);
            c+=gold*(collar*.50+gaussian((p.x+.033)*125.)*.15);
            c+=aqua*gaussian((p.x-.046)*184.)*.46;
            float eye=ell(q-vec2(.033,.164),vec2(.016,.021));
            c=mix(c,vec3(.018,.039,.061)+.14*nap,mask(eye));
            c+=aqua*exp(-length(q-vec2(.036,.171))*410.)*.60;
            col=mix(col,c,mask(silhouette)*visible);
        }
    }
    return col;
}
vec3 flakes(vec3 col,vec2 p){
    float life=t-34.4;
    if(life<0. || life>13.) return col;
    for(int i=0;i<27;i++){
        float k=float(i),r=hash(vec2(k,19.));
        float age=max(0.,life-r*2.);
        float dir=hash(vec2(k,.1))*TAU;
        float dist=(.07+.11*r)*age;
        vec2 at=vec2(sin(dir)*(.20+dist),cos(dir)*(.45+dist*.41)-age*age*.0025);
        vec2 q=rot(k+age*(r-.47)*1.9)*(p-at);
        float l=.005+.018*r;
        float d=(abs(q.x)*1.9+abs(q.y))-l;
        float shine=.5+.5*sin(age*2.2+k);
        col+=mix(gold,aqua,r)*mask(d)*(.09+.52*shine)*sat(age*2.)*(1.-swell(4.,11.,age));
    }
    return col;
}

/* Letterpress display capitals drawn for the titles. The broad vertical pen,
   hairlines and bracketed feet are all parts of the outlines. */
float linePen(vec2 p,vec2 a,vec2 b,float r){return seg(p,a,b)-r;}
float stem(vec2 p,float x,float y0,float y1,bool feet){
    float d=seg(p,vec2(x,y0+.02),vec2(x,y1-.02))-.044;
    if(feet){
        d=min(d,seg(p,vec2(x-.099,y0+.012),vec2(x+.096,y0+.012))-.012);
        d=min(d,seg(p,vec2(x-.094,y1-.012),vec2(x+.096,y1-.012))-.012);
    }
    return d;
}
float oval(vec2 p,vec2 r){
    float len=length(p/r);
    float vertical=abs(p.x/r.x)/max(.08,len);
    return abs(len-1.)*mix(r.y,r.x,vertical)-mix(.015,.048,vertical);
}
float bowl(vec2 p,float bottom,float top){
    float ym=(top+bottom)*.5,ry=(top-bottom)*.5;
    float a=max(oval(p-vec2(.332,ym),vec2(.26,ry)),.33-p.x);
    a=min(a,seg(p,vec2(.115,top),vec2(.335,top))-.015);
    return min(a,seg(p,vec2(.115,bottom),vec2(.335,bottom))-.015);
}
float glyph(vec2 p,int c){
    float d=2.;
    if(c==0){ /* A */
        d=min(linePen(p,vec2(.020,.016),vec2(.342,.987),.018),linePen(p,vec2(.337,.963),vec2(.651,.024),.044));
        d=min(d,linePen(p,vec2(.144,.365),vec2(.456,.365),.018));
        d=min(d,linePen(p,vec2(-.037,.012),vec2(.10,.012),.012));
        d=min(d,linePen(p,vec2(.535,.012),vec2(.734,.012),.012));
    } else if(c==2 || c==6 || c==14){
        d=oval(p-vec2(.34,.50),vec2(.293,.486));
        if(c!=14) d=max(d,min(.26-abs(p.y-.51),p.x-.47));
        if(c==6) {
            d=min(d,linePen(p,vec2(.52,.45),vec2(.70,.45),.015));
            d=min(d,linePen(p,vec2(.608,.44),vec2(.608,.14),.037));
        }
    } else if(c==4 || c==5 || c==11){
        d=stem(p,.10,0.,1.,true);
        if(c!=11) {
            d=min(d,linePen(p,vec2(.10,.980),vec2(.595,.980),.018));
            d=min(d,linePen(p,vec2(.595,.981),vec2(.625,.845),.014));
            d=min(d,linePen(p,vec2(.10,.51),vec2(.49,.51),.016));
            d=min(d,linePen(p,vec2(.49,.437),vec2(.49,.588),.012));
        }
        if(c!=5){
            d=min(d,linePen(p,vec2(.10,.016),vec2(.591,.016),.016));
            d=min(d,linePen(p,vec2(.592,.015),vec2(.634,.154),.015));
        }
    } else if(c==7){
        d=min(stem(p,.10,0.,1.,true),stem(p,.61,0.,1.,true));
        d=min(d,linePen(p,vec2(.09,.51),vec2(.62,.51),.015));
    } else if(c==8) {
        d=stem(p,.10,0.,1.,true);
    } else if(c==12 || c==13){
        d=linePen(p,vec2(.074,.012),vec2(.074,.980),.017);
        d=min(d,linePen(p,vec2(-.012,.012),vec2(.158,.012),.012));
        d=min(d,linePen(p,vec2(-.015,.984),vec2(.105,.984),.012));
        if(c==12){
            d=min(d,linePen(p,vec2(.087,.969),vec2(.350,.201),.042));
            d=min(d,linePen(p,vec2(.348,.160),vec2(.628,.979),.017));
            d=min(d,stem(p,.65,0.,1.,true));
        } else {
            d=min(d,linePen(p,vec2(.088,.970),vec2(.604,.041),.042));
            d=min(d,linePen(p,vec2(.628,.015),vec2(.628,.985),.017));
            d=min(d,linePen(p,vec2(.552,.985),vec2(.712,.985),.012));
        }
    } else if(c==15 || c==17){
        d=min(stem(p,.10,0.,1.,true),bowl(p,.474,.984));
        if(c==17){
            d=min(d,linePen(p,vec2(.323,.472),vec2(.607,.038),.043));
            d=min(d,linePen(p,vec2(.599,.041),vec2(.697,.007),.022));
        }
    } else if(c==18){
        float u=oval(p-vec2(.336,.757),vec2(.246,.228));
        float l=oval(p-vec2(.326,.269),vec2(.276,.246));
        d=min(max(u,min(p.x-.32,.789-p.y)),max(l,min(.34-p.x,p.y-.25)));
        d=min(d,linePen(p,vec2(.232,.560),vec2(.447,.484),.036));
    } else if(c==19 || c==24){
        d=stem(p,.325,0.,c==24?.48:1.,true);
        if(c==19){
            d=min(d,linePen(p,vec2(.026,.981),vec2(.630,.981),.019));
            d=min(d,linePen(p,vec2(.023,.98),vec2(.006,.84),.014));
            d=min(d,linePen(p,vec2(.633,.98),vec2(.652,.84),.014));
        } else {
            d=min(d,linePen(p,vec2(.045,.975),vec2(.324,.485),.044));
            d=min(d,linePen(p,vec2(.323,.476),vec2(.623,.982),.018));
        }
    } else if(c==21) {
        d=min(linePen(p,vec2(.040,.976),vec2(.340,.020),.044),linePen(p,vec2(.34,.012),vec2(.65,.98),.018));
    }
    return d;
}
float width(int c){ if(c==8) return .28; if(c==12) return .81;return .72; }
const int title[5]=int[5](12,14,17,15,7);
const int filament[8]=int[8](5,8,11,0,12,4,13,19);
const int chrysalis[9]=int[9](2,7,17,24,18,0,11,8,18);
const int imago[5]=int[5](8,12,0,6,14);
float lettering(vec2 p,int label,float size,float tracking){
    p/=size;
    if(p.y<-.09 || p.y>1.09 || p.x<-.15) return 0.;
    float d=2.,advance=0.;
    for(int i=0;i<9;i++){
        int c=0;
        if(label==0){ if(i>=5) break; c=title[i]; }
        else if(label==1){if(i>=8) break; c=filament[i]; }
        else if(label==2){c=chrysalis[i];}
        else {if(i>=5) break; c=imago[i];}
        float dx=p.x-advance;
        if(dx>=-.15 && dx<width(c)+.12) d=min(d,glyph(vec2(dx,p.y),c));
        advance+=width(c)+tracking;
    }
    return 1.-smoothstep(-.55*px/size,.65*px/size,d);
}
/* Five-column caption alphabet, each pair of integers packs seven rows. */
const ivec2 captionGlyph[21]=ivec2[21](ivec2(0,0),ivec2(0,4096),ivec2(133153,16904),ivec2(1033774,17969),ivec2(541199,15888),ivec2(575038,31281),ivec2(999967,32272),ivec2(999967,16912),ivec2(639503,14897),ivec2(1033777,17969),ivec2(135310,14468),ivec2(807505,18004),ivec2(541200,32272),ivec2(714545,18035),ivec2(575022,14897),ivec2(1001022,16912),ivec2(1001022,18004),ivec2(475663,30753),ivec2(135327,4228),ivec2(575025,14897),ivec2(575025,4433));
const int caption0[19]=int[19](3,0,13,14,4,18,19,16,13,6,0,7,14,16,0,17,10,12,11);
const int caption1[6]=int[6](7,10,8,1,0,10);
const int caption2[7]=int[7](7,10,8,1,0,10,10);
const int caption3[8]=int[8](7,10,8,1,0,10,10,10);
const int caption4[13]=int[13](15,12,3,18,6,0,0,2,0,0,20,10,10);
float caption(vec2 p,int which,float height){
    height=max(height,px*8.);
    vec2 uv=vec2(p.x,height-p.y)/(height/7.);
    if(uv.y<0. || uv.y>=7. || uv.x<0.) return 0.;
    int letter=int(floor(uv.x/7.5)),code;
    if(which==0){if(letter>=19)return 0.;code=caption0[letter];}
    else if(which==1){if(letter>=6)return 0.;code=caption1[letter];}
    else if(which==2){if(letter>=7)return 0.;code=caption2[letter];}
    else if(which==3){if(letter>=8)return 0.;code=caption3[letter];}
    else {if(letter>=13)return 0.;code=caption4[letter];}
    float cell=mod(uv.x,7.5);
    if(cell>=5.)return 0.;
    int row=int(uv.y);
    ivec2 bits=captionGlyph[code];
    int packed=row<4 ? bits.x:bits.y;
    int bit=(packed >> (5*(row%4)+4-int(cell))) & 1;
    return float(bit);
}
vec3 plate(vec3 col,vec2 p,float aspect){
    float left=-aspect+.116;
    vec3 cream=vec3(.89,.887,.78);
    float titleInk=lettering(p-vec2(left,.780),0,.107,.061);
    col=mix(col,cream,titleInk*.96);
    float subtitle=caption(p-vec2(left,.734),0,.021);
    col=mix(col,mix(aqua,cream,.72),subtitle*.87);
    int chapter=t<16.?1:(t<35.?2:3);
    float cut=chapter==1?1.-swell(14.,16.,t):chapter==2?swell(16.,18.,t)*(1.-swell(33.,35.,t)):swell(35.,37.,t);
    float fig=caption(p-vec2(left,-.792),chapter,.020);
    col=mix(col,gold,fig*.92*cut);
    float name=lettering(p-vec2(left,-.901),chapter,.076,.061);
    col=mix(col,cream,name*.94*cut);
    float plateWidth=max(.020,px*8.)*13.6;
    float plateNumber=caption(p-vec2(aspect-.116-plateWidth,-.882),4,.020);
    col=mix(col,cream,plateNumber*.76);
    /* A small engraved rule at the upper right holds three flying scales. */
    vec2 q=p-vec2(aspect-.140,.845);
    float line=mask(seg(q,vec2(-.218,0.),vec2(-.082,0.))-.00072)*.45;
    col=mix(col,cream,line);
    for(int i=0;i<3;++i){
        vec2 v=q-vec2(-.054+.026*float(i),0.);
        float diamond=abs(v.x)+abs(v.y)*.74;
        float d=(i+1)==chapter?diamond-.0065:abs(diamond-.0065)-.001;
        col=mix(col,(i+1)==chapter?gold:cream,mask(d)*.85);
    }
    return col;
}
void main(){
    px=2./res.y;
    float aspect=res.x/res.y;
    vec2 p=(gl_FragCoord.xy*2.-res)/res.y;
    float wind=swell(6.2,22.2,t), split=swell(34.1,42.2,t);
    float flare=gaussian((t-35.4)*.88);
    float macro=swell(43.5,50.,t)*(1.-swell(52.,58.5,t));
    float scale=.89+.15*swell(12.,24.,t)+.105*swell(36.,44.,t)+1.41*macro;
    vec2 center=vec2(.035*sin(.27*t)+.082*(1.-wind),.010+.030*sin(t*.30));
    vec2 q=(p-center)/scale;
    q+=vec2(.687,.230)*macro;
    float twist=.095*sin(t*.29)*wind+1.27*(1.-wind)-.145*macro;
    q=rot(twist)*q;
    vec3 col=backplane(p);
    col+=motes(p,6.8,3.1,2.3)*.39+motes(p,15.,7.7,.83)*.67;
    float halo=exp(-dot(q*vec2(1.8,1.26),q*vec2(1.8,1.26)));
    vec3 aureole=mix(vec3(.008,.081,.073),vec3(.133,.079,.036),swell(17.,28.,t));
    col+=aureole*halo*(.70+.07*beat(.375)+flare*2.1);
    col+=vec3(.17,.115,.051)*exp(-length(q-vec2(.02,.08))*4.)*flare;
    float open=swell(34.4,42.5,t);
    if(t>33.6) col=insect(col,q/(.64+.36*open),open,swell(33.6,36.7,t));
    if(t<42.7) col=cocoon(col,q,wind,split);
    col=flakes(col,q);
    col+=motes(p+vec2(.11,0.),3.2,19.1,2.5)*.19;
    col*=1.-.21*smoothstep(.6,1.70,length(p*vec2(.85,.85)));
    col*=1.-.23*smoothstep(.69,1.,abs(p.y));
    float grain=hash(gl_FragCoord.xy+floor(t*18.)*.73)-.5;
    col+=grain*(.012+.008*dot(col,vec3(.25,.5,.25)));
    col=plate(col,p,aspect);
    col*=swell(0.,1.8,t)*(1.-swell(60.5,63.97,t));
    gl_FragColor=vec4(clamp(col,0.,1.),1.);
}
