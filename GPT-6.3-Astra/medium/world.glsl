// THE DYNAMO
layout(location=0)uniform float t;
out vec4 C;
#define S smoothstep
#define pi 3.14159265
const vec3 fire=vec3(1,.21,.038), ice=vec3(.39,.72,1);
float kick,pluck,power,form,release,unlock,birth;
mat2 rot(float a){return mat2(cos(a),sin(a),-sin(a),cos(a));}
float hash(vec3 p){
    p=fract(p*vec3(.1031,.103,.0973));
    p+=dot(p,p.yxz+33.33);
    return fract((p.x+p.y)*p.z);
}
float noise(vec3 p){
    vec3 f=fract(p);
    f=f*f*(3-2*f);
    vec3 q=floor(p);
    vec3 x=vec3(1,0,0),y=x.yxz,z=x.yzx;
    return mix(mix(mix(hash(q),hash(q+x),f.x),mix(hash(q+y),hash(q+x+y),f.x),f.y),
               mix(mix(hash(q+z),hash(q+x+z),f.x),mix(hash(q+y+z),hash(q+x+y+z),f.x),f.y),f.z);
}
float box(vec3 p,vec3 r){
    p=abs(p)-r;
    return length(max(p,0))+min(0,max(p.x,max(p.y,p.z)));
}
float rect(vec2 p,vec2 r){
    p=abs(p)-r;
    return length(max(p,0))+min(0,max(p.x,p.y));
}
vec2 polar(vec2 p,float n){
    float s=2*pi/n;
    return rot(-s*round(atan(p.y,p.x)/s))*p;
}
// Material IDs. steel, porcelain, dark iron, amber, blue, glass, copper.
vec2 d;
void add(float dist,float material){
    if(dist<d.x)d=vec2(dist,material);
}
vec3 fold(vec3 p){
    vec3 n=vec3(-.80901699,-.5,.30901699);
    p=abs(p);
    for(int i=0;i<3;i++){
        p-=2*min(0.,dot(p,n))*n;
        p.xy=abs(p.xy);
    }
    return p;
}
void armature(vec3 p){
    p.xy=rot(.075*t*unlock)*p.xy;
    p.yz=rot(mix(-.553574,.033*t+.11*sin(t*.4),unlock))*p.yz;
    p.xz=rot(.113*t*unlock)*p.xz;
    float r=length(p);
    float open=3.6*(1.-S(14.,29.,t))+.093*kick+.57*release+.11*sin(t*.45);
    if(t>=16.){
    vec3 q=fold(p);
    // One beveled petal at each of the 12 five-fold axes.
    vec3 h=q;
    h.yz=mat2(.850651,.525731,-.525731,.850651)*h.yz;
    float a=length(h.xy),z=h.z;
    float edge=q.y;
    float seam=dot(q,vec3(-.809017,-.5,.309017));
    float mount=max(a-.885,-edge);
    float cover=abs(a-.749);
    float l=z-1.42-open;
    float f=max(abs(l)-.088,.034-edge);
    f=max(f,.482-a);
    f=max(f,abs(l)+.69*(.034-edge)-.062);
    f=max(f,abs(l)+.63*(.482-a)-.065);
    f=max(f,min(.097-edge,l-.061));
    f=max(f,min(.027-h.x,l-.075));
    f=max(f,min(.011-seam,l-.081));
    f=max(f,min(.012-cover,l-.076));
    f=max(f,min(.025-abs(a-.669),l-.053));
    f=max(f,min(.112-mount,l-.06)*step(.15,edge)-1.*step(edge,.15)-.005);
    float socket=length(vec2(h.x,edge-.16));
    f=max(f,min(.045-socket,l-.05));
    f=max(f,min(.058-abs(a-.662),.073-h.x));
    add(rect(vec2(socket,l)-vec2(.021,.071),vec2(.013,.012)),0);
    add(box(vec3(h.x,a-.665,l-.066),vec3(.055,.014,.006)),4);
    add(max(max(abs(l-.085)-.007,cover-.012),edge-.41),6);
    add(max(rect(vec2(cover,l-.059),vec2(.17,.015)),max(.05-seam,.1-h.x)),0);
    vec3 ribs=vec3(h.x,a-.93,l);
    ribs.x=abs(mod(ribs.x+.032,.064)-.032);
    add(max(box(ribs,vec3(.018,.19,.076)),max(.057-edge,h.x-.26)),2);
    add(f-.009,1);
    add(max(max(abs(l+.074)-.08,.017-edge),.428-a)-.007,2);
    add(max(max(abs(l+.11)-.018,.006-edge),.54-a),3);
    vec2 g=vec2(a,l);
    add(rect(g-vec2(.445,.04),vec2(.018,.056))-.006,0);
    add(rect(g-vec2(.411,.035),vec2(.009,.025)),3);
    add(rect(g-vec2(.33,-.046),vec2(.06,.085))-.013,2);
    vec2 fan=polar(rot(.37*t)*h.xy,30);
    add(box(vec3(fan,l)-vec3(.34,0,.056),vec3(.061,.014,.025))-.004,0);
    add(rect(g-vec2(.23,0),vec2(.037,.03))-.012,6);
    add(length(vec2(a,l+.105))-.203,5);
    add(rect(vec2(a,z)-vec2(.24,1.14+.5*open),vec2(.042,.25+open*.5))-.02,2);
    add(rect(vec2(a,l)-vec2(.32,-.22),vec2(.062,.065))-.012,6);
    add(rect(vec2(a,l)-vec2(.33,-.36),vec2(.03,.025))-.01,3);
    add(max(max(abs(edge-.043)-.024,abs(l+.21)-.09),.043-seam),0);
    d.x=max(d.x,a-.43-.59*S(16.,30.,t)-.46*release);
    vec2 motor=vec2(length(q.xy),q.z);
    add(length(motor-vec2(0,1.12))-.132,0);
    add(rect(motor-vec2(.13,1.1),vec2(.036,.126))-.006,2);
    add(rect(motor-vec2(.145,1.17),vec2(.034,.012)),3);
    }
    if(t<25.){
        float R=.06+.25*birth+.55*S(1.,23.,t);
        vec3 u=p;
        u.xy=rot(t*.18)*u.xy;
        u.xz=rot(t*.31)*u.xz;
        vec3 shell=fold(u);
        R+=.28*(1.-birth);
        
        float seam=min(shell.x,shell.y);
        float stripe=dot(shell,vec3(-.809017,-.5,.309017));
        add(max(abs(r-R-.065-.097*pluck)-.028,.018+.072*(1.-birth)-min(seam,stripe)),0);
        add(max(abs(r-R-.103-.097*pluck)-.004,.074-min(seam,stripe)),6);
        for(int i=1;i<=3;i++){
            u.xz=rot(t*.04+1.)*u.xz;
            u.xy=rot(.9)*u.xy;
            float a=float(i)*(.138+.9*(1.-birth));
            add(length(vec2(length(u.xy)-R-a,u.z))-.009,i==2?4:0);
        }
    }
    add(r-(.06+.25*birth+.69*S(1.,23.,t))-.05*pluck,3);
    if(t<16.)return;
    // Nested gyroscope, unseated until the first downbeat
    for(int i=0;i<3;i++){
        float k=float(i);
        vec3 b=p;
        b.yz=rot((k*2.09+.13*t)*unlock+k*.15*release)*b.yz;
        b.xy=rot(t*(k-1.4)*.105)*b.xy;
        float R=2.19+.38*k+(1-form)*(2.1+.76*k)+.1*kick+.08*sin(.9*t+k*2)+release*1.6;
        R+=.14*exp(-3.*fract(t*.75+k/3.))*S(32.,34.,t)*(1.-release);
        if(abs(r-R)<.75){
            b.xy=polar(b.xy,24.);
            b.x-=R;
            float w=(.047+.071*form)*R;
            add(box(b,vec3(.082,w,.052))-.012,0);
            b=abs(b);
            add(box(b-vec3(.1,0,.022),vec3(.031,w,.014))-.003,6);
            add(box(b-vec3(.13,w,.027),vec3(.012,.065,.016))-.005,0);
            add(box(b-vec3(.04,w*.37,.057),vec3(.056,.026,.008)),2);
            add(box(b-vec3(.038,0,.061),vec3(.026,w,.007))-.004,4);
            add(box(b-vec3(0,w,.035),vec3(.123,.023,.047))-.007,2);
            add(box(b-vec3(.052,w,.082),vec3(.039,.015,.006)),3);
            add(box(b-vec3(0,0,.028),vec3(.143,.044,.077))-.009,1);
        }else add(abs(r-R)-.25,2);
    }
}
void tunnel(vec3 p){
    float z=round(p.z/6);
    p.z-=6*z;
    float r=length(p.xy);
    float phase=hash(vec3(z))-.5;
    p.xy=rot(.065*t+z*2.1)*p.xy;
    vec3 q=p;
    q.xy=polar(q.xy,12);
    q.x-=5.9;
    add(box(q,vec3(.32,1.43,2.88))-.05,2);
    q.y=abs(q.y);
    add(box(q-vec3(-.26,.71,0),vec3(.22,.54,2.75))-.047,0);
    add(box(q-vec3(-.46,1.1,0),vec3(.036,.024,2.7)),4);
    add(box(q-vec3(-.21,0,0),vec3(.5,.23,2.96))-.04,2);
    add(box(q-vec3(-.64,0,0),vec3(.09,.06,2.96)),3);
    add(box(q-vec3(-.26,.33,1.52),vec3(.39,.21,.76))-.028,2);
    add(box(q-vec3(-.24,.32,-1.),vec3(.34,.027,1.65)),4);
    q.z=abs(q.z);
    q.x+=.51;
    add(box(q-vec3(.03,1.3,1.67),vec3(.12,.026,1.17))-.01,6);
    add(box(q-vec3(0,1.3,1.3),vec3(.18,.084,.093))-.007,0);
    add(box(q-vec3(0,.68,2.4),vec3(.25,.65,.062))-.019,0);
    add(box(q-vec3(-.25,.68,2.4),vec3(.013,.48,.044)),3);
    add(box(q-vec3(0,.68,2.11),vec3(.22,.37,.11))-.018,1);
    add(box(q-vec3(-.2,.68,2.11),vec3(.046,.18,.049)),2);
    // The last bulkhead is an iris. The concentric races settle before
    // the counter-rotating shutter leaves lock on the last beat.
    if(z==-27.){
        float close=S(114.,119.9,t);
        vec2 a=vec2(r,p.z);
        add(rect(a-vec2(4.,0),vec2(1.38,.74))-.086,2);
        add(rect(a-vec2(4.44,.8),vec2(.21,.08))-.04,6);
        add(rect(a-vec2(3.47,.79),vec2(.04,.12)),4);
        add(rect(a-vec2(2.84,.83),vec2(.155,.14))-.012,0);
        add(rect(a-vec2(2.89,.971),vec2(.048,.011)),3);
        vec2 g=polar(rot(.52*t)*p.xy,32);
        add(box(vec3(g,p.z)-vec3(3.76,0,.91),vec3(.39,.284,.164))-.023,1);
        g.y=abs(g.y);
        add(box(vec3(g,p.z)-vec3(3.92,.17,1.08),vec3(.21,.021,.015)),2);
        add(box(vec3(g,p.z)-vec3(3.6,.19,1.08),vec3(.07,.024,.021)),6);
        add(box(vec3(g,p.z)-vec3(3.79,0,1.092),vec3(.15,.024,.017)),3);
        g=polar(rot(-.88*t)*p.xy,64.);
        add(box(vec3(g,p.z)-vec3(3.12,0,.93),vec3(.17,.072,.149)),2);
        add(box(vec3(g,p.z)-vec3(3.02,0,1.08),vec3(.082,.045,.02)),4);
        // Shutter leaves with a machined lip and luminous channels.
        float R=.054+2.5*(1.-close);
        vec2 b=polar(rot(.39*t-.28*r+close)*p.xy,12.);
        float lip=b.x-R;
        float z0=p.z-.34-.13*b.y;
        float edge=min(lip,.266*b.x-abs(b.y));
        float radial=abs(fract(r*4.)-.5);
        add(max(abs(z0)-.12,.021-edge)-.009,0);
        add(max(abs(z0+.107)-.084,.008-lip),3);
        add(max(max(abs(z0-.121)-.008,.027-edge),radial-.04),2);
        add(max(max(abs(z0-.127)-.012,.037-edge),abs(b.y)-.016),6);
        add(rect(a-vec2(R-.014,.26),vec2(.043,.16)),4);
        add(rect(a-vec2(R+.22,.54),vec2(.012,.023)),3);
        d.x=min(d.x,3.3-abs(p.z));
        return;
    }
    // Slip rings and power rails
    vec3 wheel=p;
    float gear=mod(z,4.);
    if(gear==2.){
        wheel.xy=polar(rot(t*.53)*wheel.xy,64.);
        float R=2.61+.56*sin(t*.4);
        wheel.x-=R;
        wheel.z-=1.4;
        add(box(wheel,vec3(.58,.062,.105))-.018,0);
        add(box(wheel+vec3(.56,0,0),vec3(.09,.073,.142)),4);
        add(box(wheel-vec3(.18,0,0),vec3(.25,.135,.134)),6);
        add(rect(vec2(r-R-.45,wheel.z),vec2(.09,.155)),3);
    }
    if(gear==1.){
        wheel.xy=polar(rot(-.8*t)*wheel.xy,6);
        wheel.x-=3.57;
        wheel.z-=1.76;
        add(box(wheel,vec3(1.63,.18,.11))-.024,0);
        add(box(wheel+vec3(1.32,0,0),vec3(.48,.37,.22))-.049,2);
        add(box(wheel+vec3(1.32,0,-.21),vec3(.34,.032,.029)),3);
        add(box(wheel+vec3(1.8,0,0),vec3(.05,.24,.14)),3);
        add(rect(vec2(r-2.95,wheel.z),vec2(.08,.14)),4);
    }
    p.xy=rot(phase*t*.49)*p.xy;
    p.xy=polar(p.xy,gear==3.?10.:16.);
    p.y=abs(p.y);
    float R=3.32+.81*sin(z*.7+t*.39)+.28*kick;
    add(rect(vec2(r,p.z)-vec2(R+.47,0),vec2(.41,.164))-.04,2);
    add(rect(vec2(r,p.z)-vec2(R+.26,0),vec2(.079,.21)),3);
    p.x-=R;
    add(box(p-vec3(.35,0,0),vec3(.43,.39,.33))-.035,1);
    add(box(p-vec3(.35,.34,0),vec3(.47,.032,.42))-.013,0);
    add(box(p-vec3(0,0,0),vec3(.155,.28,.385))-.026,2);
    add(box(p-vec3(-.125,0,0),vec3(.05,.21,.41)),4);
    p.z=abs(p.z);
    add(box(p-vec3(.68,0,.29),vec3(.15,.31,.16))-.014,2);
    add(box(p-vec3(.69,.17,.46),vec3(.046,.064,.039)),0);
    add(box(p-vec3(.69,.17,.51),vec3(.012,.036,.023)),4);
    add(box(p-vec3(.4,.13,.338),vec3(.16,.044,.027)),6);
    add(box(p-vec3(.4,.13,.368),vec3(.12,.026,.004)),3);
    add(box(p-vec3(.13,0,.355),vec3(.042,.18,.069)),2);
    vec3 pin=vec3(p.x-.33,p.y-.25,p.z-.331);
    add(max(length(pin.xy)-.036,abs(pin.z)-.019),0);
    // Upper-bound the step at slice boundaries.
    d.x=min(d.x,3.3-p.z);
}
vec2 map(vec3 p){
    d=vec2(20,0);
    if(t<80){
        armature(p);
        float angle=.079*t;
        p.xz=rot(.021*t)*p.xz;
        p.xy=rot(angle)*p.xy;
        p.z+=.04*t;
        vec3 h=floor(p*.62)+.5;
        float a=hash(h);
        vec3 q=p-h/.62;
        q-=.29*sin(243*a*vec3(1,.34,-.78)+t*.19);
        q.xy=rot(20*a+t*.23)*q.xy;
        q.yz=rot(10*a+t*.17)*q.yz;
        float size=.192*(1-form)+.022;
        size*=S(.87,2.4,length(h))*(.1+.9*a);
        add(box(q,size*vec3(.37,1,.63))-.013,a<.06?3:a>.37?0:2);
        d.x=min(d.x,.65);
    }else tunnel(p);
    return d;
}
float distanceTo(vec3 p){return map(p).x;}
float sq(float a){return a*a;}
vec3 env(vec3 v){
    float a=dot(v,normalize(vec3(-.65,.88,-.43)));
    vec3 c=ice*(.006+.2*sq(max(0.,v.y))+3.*pow(max(a,0.),22.))
        +fire*(.01+.9*pow(max(0.,dot(v,normalize(vec3(.8,-.4,-.6)))),8.));
    c+=ice*(4*S(.94,.97,v.y)+2*S(.04,.0,abs(v.z+.46))*S(.5,.7,-v.x));
    c+=fire*3*S(.955,.96,v.x);
    return c;
}
vec3 shade(vec3 p,vec3 v,float id,float dist){
    vec3 key=normalize(vec3(-.55,.86,.54));
    vec3 n=vec3(0);
    float e=.0006+.00028*dist;
    float ao=1.,shadow=1.,stepSize=.012;
    // Visit the tetrahedral normal, ambient occlusion and light probes
    // through one copy of the object distance function.
    for(int i=0;i<(t<80.?17:9);i++){
        vec3 h=vec3(i==0||i==3?e:-e,i==1||i==3?e:-e,i==2||i==3?e:-e);
        float a=float((i-3)*(i-3))*.018;
        vec3 shift=i<4?h:i<9?n*a:n*.005+key*stepSize;
        float probe=distanceTo(p+shift);
        if(i<4){
            n+=h*probe;
            if(i==3)n=normalize(n);
        }else if(i<9)ao-=.19*(1.-clamp(probe/a,0,1));
        else{
            shadow=min(shadow,clamp(7.*probe/stepSize,.17,1.));
            stepSize+=clamp(probe,.025,.32);
        }
    }
    vec3 r=reflect(v,n);
    float f=pow(max(0.,1.-abs(dot(v,n))),4.);
    float stain=.6*noise(p*10)+.3*noise(p*49)+.1*noise(p*200);
    vec3 c=(id==1?vec3(.77,.8,.83):id==2?vec3(.037,.05,.062):id==6?fire*.82:vec3(.23,.27,.3));
    float rough=(id==0||id==6?.09:.26)*stain;
    vec3 m=normalize(r+rough*(vec3(stain,noise(p*43),noise(p*73))-.5));
    vec3 light=vec3(.021,.035,.049)+ice*1.16*max(0.,dot(n,key))+
         fire*power*max(0.,dot(n,normalize(-p)))*3.;
    light*=.19+.81*shadow;
    vec3 spec=env(m)+pow(max(0.,dot(key,m)),90.)*4.;
    vec3 col=light*c+spec*mix(id==1?vec3(.13):.08+c,vec3(1),f);
    col*=ao*ao*(.55+.76*stain)*(.57+.43*shadow);
    if(id==3)col=fire*(.21+power*4.+3.*kick+pluck*2.);
    if(id==3&&t<80&&length(p)>3.8)col=fire*(.54+pluck*1.6);
    if(id==4)col=ice*(2.+5.*pluck+2.*kick);
    if(id==5)col=spec*.65+fire*power*(.15+1./(.025+sq(1.-abs(dot(n,v)))));
    return col;
}
// Pulses leave the armature as a succession of thin pressure fronts.
// The same energy rides into the shaft after the drop.
vec3 field(vec3 p){
    float r=length(p);
    vec3 c=vec3(0);
    if(t<80.){
        float pulse=mod(t-32.,4.);
        float front=r-(2.1+pulse*3.1);
        float mask=exp(-abs(front)*4.)*S(.55,.02,abs(p.y/r));
        c+=ice*mask*.17*S(31.5,32.5,t)*(1.-release);
        float threads=S(3.,16.,t)*(1.-S(25.,31.,t))+.7*S(64.,72.,t);
        if(threads>.001){
            vec3 q=p;
            q.xz=rot(.21*t)*q.xz;
            q.xy=rot(.05*t+.33*r)*q.xy;
            q.yz=rot(.51*t+.54*r)*q.yz;
            q.xy=polar(q.xy,7.);
            float a=length(q.yz);
            float u=.066*sin(r*7.+t*.81);
            float v=length(q.yz-vec2(u,u*.34));
            float heat=sin(r*3.+t*2.);
            c+=fire*threads*(.41+.34*heat)*(.002/(.007+v*v)+.002/(.046+a*a));
        }
    }
    return c;
}
float rail(vec3 p,float phase){
    float a=phase+.29*p.z+.56*t+.53*sin(.29*t+p.z*.17);
    vec2 k=vec2(cos(a),sin(a));
    float spread=1.16+.42*sin(t*.4+.8*phase+.21*p.z);
    return length(p.xy-k*spread);
}
vec3 acceleration(vec3 p){
    vec3 light=vec3(0);
    for(int i=0;i<3;i++){
        float f=i*2.0944;
        float d=rail(p,f);
        float z=1.-abs(2.*fract(.067*p.z+.18*t+f)-1.);
        light+=mix(ice,fire,.5-.5*cos(f))*(.00035/(.0006+d*d)+.003/(.011+d*d))*(.21+pow(z,6)*3.);
    }
    return light;
}

void main(){
    vec2 uv=(gl_FragCoord.xy-vec2(960,540))/1080.;
    float beat=fract(t);
    kick=exp(-6*beat)*(t>=32&&t<63||t>=80&&t<119?1.:0.);
    float b=mod(t,2.);
    pluck=exp(-6*(b-(b<.75?0.:b<1.5?.75:1.5)));
    form=S(10.,31.,t);
    birth=S(0.,8.,t);
    unlock=1.-S(64.,77.,t);
    release=S(63.,78.,t);
    power=.16+form*.58+.45*release+.25*kick;
    if(t>=16.&&t<=31.)kick=.58*exp(-6*mod(t,2.));
    vec3 ro,aim=vec3(0);
    float lens=1.44,roll=0,focus=6.;
    if(t<80){
        float a=t*.103;
        float radius=10.-1.8*sin(a);
        float pitch=.42*sin(.7*a);
        if(t<16){
            radius=3.41+.34*t;
            aim=vec3(-.22,.08,0)*vec3(cos(a),1,-sin(a));
            a*=.68;
            lens=2.45;
        }else if(t<32){
            radius=11.2-.15*(t-16.);
            pitch=1.08-.045*(t-16.);
            a*=-1.52;
        }else if(t<48){
            a*=1.6;
            pitch=.25*cos(t*.27);
            radius=10.6+1.6*sin(.32*t);
            if(t>=40.){
                a=t*.111+.17;
                pitch=.61*sin(t*.37);
                radius=8.2+.034*(t-40.)*(t-40.);
                aim=vec3(-1.18,0,.4)*cos(.41*(t-40.));
            }
        }else if(t<56){
            radius=6.9-.33*(t-48.);
            lens=2.1;
            aim=vec3(.43,.5,0);
        }else if(t<64){
            pitch=-1.2+.1*(t-56.);
            radius=11.2;
        }else{
            radius=12.8-3.*release-7.6*pow(S(74.,80.5,t),3.);
            a=6.6+.053*(t-64)-.99*release;
            pitch=-.03;
        }
        ro=vec3(sin(a)*cos(pitch),sin(pitch),cos(a)*cos(pitch))*radius;
        focus=radius-mix(.27,1.67,S(2.,21.,t));
        roll=.25*sin(.17*t);
    }else{
        float x=t-80.;
        float z=3.-x*3.-.032*x*x;
        z=mix(z,-153.68+.54*cos(.64*t),S(112.,119.,t));
        float glide=1.-S(108.,115.,t);
        ro=vec3(glide*vec2(sin(x*.35),cos(x*.31)*.84),z);
        aim=vec3(glide*vec2(1.1*cos(.6*x),.86*sin(x*.49)),z-7);
        roll=.26*min(37.,x)+.56*sin(x*.45);
        lens=.92+.15*sin(t*.57)+.054*kick+.18*S(113.,120.,t);
        focus=7.;
    }
    lens*=1.-.027*kick;
    vec3 w=normalize(aim-ro),u=normalize(cross(w,vec3(0,1,0)));
    vec2 xy=rot(roll)*uv;
    vec3 rd=normalize(w*lens+u*xy.x+cross(w,u)*xy.y);
    float depth=.08;
    vec2 hit=vec2(0);
    bool ok=false;
    vec3 sparks=vec3(0);
    for(int i=0;i<130;i++){
        vec3 q=ro+rd*depth;
        hit=map(q);
        if(t<80.)sparks+=field(q)*hit.x;
        if(hit.y==3.||hit.y==4.){
            float d=hit.x;
            vec3 glow=hit.y==3.?fire:ice;
            sparks+=glow*(.0028/(.0018+d*d))*max(.001,d);
        }
        if(hit.x<.0005*depth){ok=true;break;}
        depth+=hit.x*.88;
        if(depth>42.)break;
    }
    vec3 p=ro+rd*depth;
    vec3 bg=vec3(.002,.003,.006)+ice*(.022+.19*pow(max(0.,dot(rd,normalize(vec3(-.6,.6,-.7)))),5.));
    vec3 col=ok?shade(p,rd,hit.y,depth):bg;
    vec3 l=-ro;
    if(t>=80)l=vec3(-ro.xy,-24);
    float sun=max(0.,dot(normalize(l),rd));
    vec3 fog=bg+ice*.015+fire*pow(sun,t<80?19.:58.)*(t<80?.14+.48*birth:1.55+1.24*kick);
    col=mix(col,fog,1.-exp(-.002*depth*depth));
    if(t<80.){
        float ray=length(cross(rd,ro));
        float close=S(1.6,.24,ray);
        col+=fire*close*(.075+.31*pluck)*(.2+.8*birth)*(1.-form)*S(length(ro)*.76,length(ro),depth);
    }
    col+=sparks*(.55+kick*.41+.14*pluck);
    if(t>=80.){
        vec3 gas=vec3(0);
        float f=hash(gl_FragCoord.xyz);
        float far=min(20.,depth);
        for(int i=0;i<52;i++){
            float z=(float(i)+f)/52.;
            gas+=acceleration(ro+rd*z*far);
        }
        col+=gas*far*.048*S(83.,90.,t)*(1.-S(110.,117.,t));
    }
    // Out-of-focus particles in the optical path
    for(int i=0;i<8;i++){
        float z=float(i)*.65+.045;
        vec2 st=(rot(z-.11*t)*uv*z+vec2(.067*t,.043*t)+hash(vec3(i)))*3;
        float h=hash(vec3(floor(st),i));
        vec2 q=fract(st)-.5+.34*sin(vec2(7,29)*h+t*.07);
        float k=length(q)/(z+.1);
        float radius=.001+.019*h*h*h/(1.+z);
        col+=(h>.6?ice:fire)*.19*(1.-S(.56,1.,k/radius))*step(z,depth)*pow(h,3);
    }
    if(t>=80.){
        // An ion front rolls towards the lens in sync with the sequence.
        float pulse=sin(p.z*.65-t*2.);
        float heat=S(93.,97.,t)*(1.-S(108.,114.,t));
        vec3 cold=mix(col.bgr,col.brg,.12);
        col=mix(col,cold,heat*(.8+.2*pulse));
        col*=.68+.32*S(.3,.9,pulse);
    }
    C=vec4(col,clamp(abs(depth-focus)/(depth+.2)*.7,0.,1.));
}
