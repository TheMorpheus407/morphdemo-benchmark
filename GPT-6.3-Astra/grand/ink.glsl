// A broad calligraphic stroke. Fibres of the brush part and leave dry
// channels. Pockets of water transport the pigment along the paper grain.
float enso(vec2 q,float begin,float duration,float offset,float width,float decay,float rough){
    float angle=mod(offset-atan(q.y,q.x),2.*pi);
    float progress=angle/(2.*pi);
    float along=S(0.,1.,(t-begin)/duration);
    float r=length(q)-.34+.023*sin(angle*1.6)+.012*cos(angle*3.1);
    float drag=noise(vec2(r*615.,angle*1.7));
    float hair=fbm(vec2(527.*r,angle*1.38));
    float paint=fbm(q*27.);
    float f=width*(1.08-progress*decay)*(.82+.21*sin(angle-.94));
    float edge=f-abs(r)+.02*(paint-.44)+rough*(hair-.54);
    float end=along-progress+.028*(drag-.5)+.07*(hair-.5);
    float alpha=S(-.012,.003,edge)*S(-.02,.0,end)*S(.0,.012,progress);
    alpha*=S(-.005,.003,.98-progress);
    return alpha*S(begin,begin+.77,t)*(.47+.5*S(.16,.62,hair));
}
float lineArt(float d,float w){return 1.-S(w,w+.0012,abs(d));}
vec3 firstMark(vec3 picture,vec2 p,vec3 paper,float grain,float tooth){
    // Pull back from the first bead. Later, the composition pivots around
    // this same bead to uncover the red sun and reflected lake.
    float turn=S(.0,24.,t);
    vec2 center=vec2(-.024,.15)*S(21.,29.,t);
    vec2 q=rot(-.47*turn)*(p-center);
    q=rot(.47*turn)*((q*(.42+.58*turn))+vec2(-.324,.102)*(1.-turn));
    vec2 flow=q*4;
    float soak=1.-exp(-.38*t);
    vec2 grainflow=vec2(fbm(flow*1.6+.1*t),fbm(flow*1.6-.071*t+18.))-.5;
    vec2 drag=vec2(fbm(flow*2.7+grainflow*3.),fbm(flow*2.3-grainflow*3.))-.5;
    vec2 bleed=drag*.044+grainflow*.084+vec2(grain,tooth)*.003-.0015;
    float fibre=fbm(76.*(q+bleed));
    float drying=S(10.,23.,t);
    vec2 wet=q+bleed*soak*(1.-.84*drying);
    float tendril=fbm((wet+grainflow*.03)*53.+2.7*drag);
    float stain=fbm(55.*(wet-.57*bleed)+tendril);
    wet+=.066*(stain-.53)*normalize(vec2(stain-.41,tendril-.48))*(1.-drying)*soak;
    float radius=length(wet);
    float depth=0.,red=0.,gild=0.,ripple=0.;
    const float notes[16]=float[16](0,3,5,6,8,11,12,14.5,16,19,21,22,24,27,28,29.5);
    for(int i=0;i<16;i++){
        float f=float(i);
        float age=t-notes[i];
        if(age<0.)break;
        float angle=2.837-f*.432;
        if(i==2)angle=3.46;
        if(i==3)angle=3.94;
        vec2 axis=vec2(cos(angle),sin(angle));
        vec2 pos=axis*(.34+.035*sin(f*1.4));
        float r=.023+.046*hash(vec2(f,91.));
        if(i==0){r=.079;pos=vec2(-.324,.102);}
        if(i==4){pos=vec2(0);r=.107;}
        float pull=1.-exp(-age*1.95);
        float swell=1.-exp(-age*.25);
        if(i<=3)r*=1.-.46*drying;
        float mark=length(wet-pos);
        float edge=(.19+.45*pull+.75*swell)-mark/r;
        float wash=(.41+.34*pull+.82*swell)-length(q+bleed*1.66-pos)/r;
        float pigment=.17*S(-.3,.15,wash)+.65*S(-.02,.05,edge)+.24*S(-.06,.4,edge);
        float fringe=(.19+.45*pull+.95*swell)-length(q+bleed*1.14-pos)/r;
        pigment+=.28*S(-.15,.2,fringe)*S(.34,.72,tendril);
        pigment+=.21*S(-.32,.11,fringe)*S(.047,.01,abs(stain-.47));
        pigment+=.09*S(-.38,.21,fringe)*fibre;
        pigment+=.28*lineArt(wash*r,.001)*swell;
        pigment*=.91+.14*fibre;
        if(i==4||i==11||i==13)red+=pigment;
        else depth+=pigment;
        float pool=length(q-pos);
        float circle=pool-.158*sqrt(age);
        ripple+=lineArt(circle,.00058)*exp(-age*.36);
        ripple+=lineArt(circle+.012,.00014)*exp(-age*.51);
        // Stray particles from the brush
        for(int k=0;k<14;k++){
            vec2 id=vec2(i,k);
            float s=hash(id+33.);
            vec2 a=rot(63.*hash(id.yx+9.))*axis;
            vec2 o=pos+a*r*(1.1+2.7*s)*(.39+.61*pull);
            float splat=length(q+bleed*.098-o);
            float size=r*(.009+.132*pow(hash(id+1.),2.));
            float alpha=S(size+.0008,size-.0008,splat)*pull;
            if(k==0||k==5||k==9)gild+=alpha;
            else depth+=alpha;
        }
    }
    vec3 coal=mix(ink,vec3(.01,.014,.025),S(.46,1.34,depth));
    vec3 c=mix(paper,coal,sat(depth));
    c=mix(c,scarlet,sat(red));
    vec2 v=q+bleed*(.048+.34*(1.-drying));
    float sweep=enso(v,6.,15.,2.85,.074,.86,.072);
    float echo=enso(v*1.18,13.,11.,-2.13,.027,.91,.032);
    float broad=enso(v*.893,14.,8.,.61,.045,.93,.051);
    float trail=enso(v*.856,14.5,9.,.43,.008,.91,.012);
    c=mix(c,ink*.6,sat(sweep+echo*.84));
    c=mix(c,vec3(.606,.061,.027),broad*.86);
    c=mix(c,ink*.7,sat(.78*sweep+.54*echo));
    c=mix(c,scarlet,S(.128,.11,length(v))*S(12.,18.,t));
    float bristle=sin(49.*radius+4.*fibre+10.*drag.x);
    c=mix(c,ink,.18*S(.09,.0,abs(bristle))*(1.-drying)*sat(depth+red));
    // Burnished arcs and broken leaf.
    vec3 metal=vec3(.837,.542,.18)+vec3(.26,.26,.23)*S(.32,.68,fibre);
    float crest=length(v);
    float circle=lineArt(crest-.207,.00074)+lineArt(crest-.217,.00018);
    float ring=lineArt(crest-.434,.001)+lineArt(crest-.44,.00016);
    c=mix(c,metal,sat(trail+gild+.76*ripple+.67*(circle+ring)*S(15.,20.,t)));
    c=mix(c,metal,.57*S(.59,.87,tooth+grain*.19)*S(.19,.42,crest)*sat(depth+echo));
    // The disk becomes the sun. Water breaks through the dried brush.
    float wake=S(23.,35.,t);
    float mask=1.38*wake-.056+(.23*fbm(5.*p+bleed*6.)-.106)+.31*bleed.x;
    float flood=mask-length(q)*(.84+.31*(tooth-.5));
    float show=S(-.061,.012,flood)*S(23.,27.,t);
    c=mix(c,ink,.5*S(.08,.001,abs(flood))*S(24.,28.,t));
    c=mix(c,picture,show);
    return c;
}
