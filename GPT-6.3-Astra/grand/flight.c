// The body flies along local X. The bend at the wrist and the lag of
// each flight feather carry the wing through the two halves of a stroke.
static float yaw,tilt,bank,beat,scale,flap;
static P center;
static P project(float x,float y,float z){
    float a=z*cosf(bank)-y*sinf(bank);
    float b=z*sinf(bank)+y*cosf(bank);
    return from(center, scale*(x*cosf(yaw)+a*sinf(yaw)),
                  scale*(b*cosf(tilt)+(x*sinf(yaw)-a*cosf(yaw))*sinf(tilt)));
}
static void feather(P root,P mid,P tip,float radius,U edge,U light,int n){
    // A convex vane narrows to a slightly ragged point.
    P a=root,b=root;
    for(int j=1;j<=n;j++){
        float f=(float)j/n;
        P p=bez(root,mid,tip,f);
        P d=perp(dir(tween(root,mid,f),tween(mid,tip,f)));
        float w=radius*powf(fmaxf(0,sinf(f*PI)),.58f);
        P c=add(p,mul(d,w)),e=sub(p,mul(d,w));
        quad(a,b,e,c,blend(edge,light,.41f+.56f*f));
        line(a,c,radius*.068f,edge);
        a=c;b=e;
    }
    arc(root,mid,tip,radius*.047f,0,6,edge);
    if(scale>.19f){
        for(int i=0;i<7;i++){
            float f=.48f+.044f*i;
            P p=bez(root,mid,tip,f);
            P d=dir(tween(root,mid,f),tween(mid,tip,f));
            P q=add(p,mul(add(mul(d,1.31f),perp(d)),radius*.88f*sinf(f*PI)));
            stroke(p,q,.006f*scale,0,RGBA(light,.54f));
        }
    }
}
static P wing(float u,float side,float back){
    float a=flap*cosf(beat-.12f);
    float b=flap*(cosf(beat-.92f)*1.13f-.18f);
    float c=flap*(cosf(beat-1.42f)*1.21f-.28f);
    float e=fminf(.59f,u);
    float f=fminf(.66f,fmaxf(0,u-.59f));
    float g=fmaxf(0,u-1.25f);
    float y=(sinf(a)*e+sinf(b)*f+sinf(c)*g)+.055f;
    float z=(cosf(a)*e+cosf(b)*f+cosf(c)*g)+.067f;
    float x=.23f-.23f*e+.57f*f-.97f*g-.23f*(1-cosf(beat))*(f+g);
    y+=back*.29f*sinf(beat-1.f);
    return project(x-back,y,z*side);
}
static void spread(int side){
    U rim=RGB(0x484255);
    U shade=side>0?RGB(0xa6a0a1):RGB(0x595c6a);
    U pearl=side>0?RGB(0xfff9e3):RGB(0xe4d5ba);
    U black=RGB(0x141925),slate=RGB(0x47424b);
    // Primary feathers fan from the wrist.
    for(int i=0;i<13;i++){
        float k=i/12.f,u=.83f+.48f*k;
        P base=wing(u,side,.14f);
        P mid=wing(u+.28f,side,.46f-.49f*k);
        P tip=wing(1.34f+.74f*sinf(k*2.08f),side,.68f-.87f*k);
        feather(base,mid,tip,scale*(.128f-.063f*k),shade,pearl,13);
    }
    // Black secondaries, characteristic of the red-crowned crane
    for(int i=0;i<18;i++){
        float k=i/17.f,u=1.13f-k*1.04f;
        P a=wing(u,side,.08f);
        P b=wing(u+.09f,side,.55f);
        P c=wing(u+.1f*(1.-k),side,.79f+.37f*k-.29f*k*k+.027f*sinf(k*67));
        feather(a,b,c,scale*(.099f+.051f*k),black,blend(slate,black,.36f+k*.45f),10);
    }
    // Short, overlapping coverts across the leading edge
    for(int j=0;j<3;j++){
        P prev=wing(.0f,side,-.06f),prev2=wing(.0f,side,.41f);
        for(int i=1;i<=29;i++){
            float k=i/29.f,u=k*1.36f;
            float w=.56f-.13f*j-.26f*k*k*k;
            P a=wing(u,side,-.06f);
            P b=wing(u,side,w);
            quad(prev,prev2,b,a,blend(shade,pearl,.44f+j*.15f));
            prev=a;prev2=b;
        }
        for(int i=0;i<28;i++){
            float k=i/27.f,u=k*1.31f;
            float w=.59f-.16f*j-.21f*k*k;
            P a=wing(u,side,-.05f);
            P b=wing(u+.046f,side,w*.53f);
            P c=wing(u+.01f,side,w+.077f+.019f*cosf(i*91.f));
            feather(a,b,c,scale*.075f,blend(shade,rim,.14f),pearl,8);
        }
    }
    for(int i=0;i<24;i++){
        P a=wing(i*.054f,side,-.07f),b=wing((i+1)*.054f,side,-.07f);
        line(a,b,scale*.033f,pearl);
        line(from(a,0,.013f*scale),from(b,0,.013f*scale),.007f*scale,RGB(GOLD));
    }
}
static void crane(P where,float size,float direction,float angle,float roll,float phase,float force){
    scale=size;center=where;yaw=direction;tilt=angle;bank=roll;beat=phase;flap=force;
    U black=RGB(0x101421),tan=RGB(0xd99846),white=RGB(0xfff6df),shade=RGB(0xbab5af);
    for(int i=-1;i<2;i+=2){
        float z=i*.071f;
        P a=project(-.22f,-.064f,z);
        P b=project(-.92f,-.145f+.043f*i,z);
        P c=project(-1.41f,-.176f+.077f*i,z*1.31f);
        stroke(a,b,.032f*size,.016f*size,black);
        oval(b,.027f*size,.022f*size,black);
        stroke(b,c,.017f*size,.014f*size,black);
        for(int j=-1;j<2;j++)
            stroke(c,project(-1.58f,-.176f+.077f*i+.041f*j,z*1.47f),.011f*size,0,black);
    }
    spread(-1);
    for(int i=-5;i<=5;i++){
        float z=.031f*i;
        feather(project(0,.01f,0),project(-.49f,.08f,z),project(-.88f+.51f*fabsf(z),.021f+.29f*z,z),.074f*size,shade,white,8);
    }
    P body=project(0,0,0),chest=project(.23f,.016f,0);
    P axis=add(sub(project(.52f,0,0),body),point(.03f*size,0));
    axis=tween(axis,point(.225f*size,0),1-smooth(.22f,.52f,cosf(yaw)));
    ellipse(body,axis,mul(perp(dir(point(0,0),axis)),size*.194f),32,shade);
    ellipse(from(body,0,.036f*size),mul(axis,.98f),mul(perp(dir(point(0,0),axis)),size*.166f),32,white);
    float breath=.014f*cosf(phase);
    P throat=project(.84f,.077f+breath,0);
    P head=project(1.26f,.173f+breath,0);
    P chin=project(1.08f,.106f+breath,0);
    arc(chest,project(.63f,.088f,0),throat,.112f*size,.053f*size,14,black);
    arc(throat,chin,head,.054f*size,.077f*size,12,black);
    arc(from(chest,0,.047f*size),project(.66f,.162f,0),from(throat,0,.039f*size),.075f*size,.019f*size,14,white);
    arc(from(throat,0,.039f*size),from(chin,0,.051f*size),from(head,0,.056f*size),.02f*size,.032f*size,12,white);
    oval(head,.13f*size,.097f*size,black);
    P tip=project(1.86f,.122f+breath,0);
    tri(from(head,0,.057f*size),from(head,0,-.065f*size),tip,black);
    stroke(from(head,0,.017f*size),tip,.039f*size,0,tan);
    arc(from(chin,-size*.114f,size*.054f),from(head,-size*.103f,size*.01f),
        from(head,.037f*size,.061f*size),.026f*size,.012f*size,9,white);
    oval(from(head,-.009f*size,.072f*size),.086f*size,.039f*size,RGB(0xe5290f));
    P eye=from(head,.034f*size,.014f*size);
    oval(eye,.024f*size,.024f*size,black);
    oval(eye,.014f*size,.014f*size,tan);
    oval(eye,.008f*size,.008f*size,black);
    oval(from(eye,.004f*size,.004f*size),.003f*size,.003f*size,white);
    if(yaw>.84f){
        // Back of the bird comes into view
        float fore=smooth(.84f,1.3f,yaw);
        oval(body,.199f*size,.18f*size,RGBA(shade,fore));
    }
    spread(1);
}
static void starling(P p,float r,float phase,float angle,U color){
    P u=polar(r,angle),v=perp(u);
    P front=add(p,mul(u,.49f)),tail=sub(p,mul(u,.41f));
    tri(front,add(tail,mul(v,.12f)),sub(tail,mul(v,.12f)),color);
    float flap=.66f*sinf(phase);
    for(int i=-1;i<=1;i+=2){
        P elbow=add(p,add(mul(u,i*.44f),mul(v,.26f+flap*.43f)));
        P tip=add(p,add(mul(u,i*(.86f-.2f*fabsf(flap))),mul(v,.14f+flap)));
        P down=sub(elbow,mul(v,.211f));
        tri(p,elbow,down,color);
        tri(tip,down,elbow,color);
    }
}
static P stream(float k,float b,float s){
    float a=b-64-9*k;
    float x=.31f-.178f*a;
    float y=-.074f+.49f*sinf(a*.36f)+.065f*sinf(s*.2f+a*.9f);
    P rise=point(x,y);
    float f=b*.38f-k*6.86f;
    P turn=point(.84f*cosf(f),.054f+.26f*sinf(f*2.0f));
    P a1=tween(rise,turn,smooth(69,75,b));
    float arc=1.28f*b-11.52f*k;
    float radius=.287f+.273f*k+.067f*sinf(3.f*arc+b);
    P eclipse=point(.012f+radius*1.34f*cosf(arc),.07f+radius*.75f*sinf(arc));
    P a2=tween(a1,eclipse,smooth(76,84,b));
    return tween(a2,point(-1.28f+2.56f*k,.036f+.28f*sinf(7*k+b*.97f)),smooth(87,94,b));
}
static void murmuration(float b){
    // Phase offsets along the flow create waves of individual wingbeats.
    float fall=smooth(90,95.7f,b);
    float heat=smooth(72,81,b);
    float a=fmodf(b,4);
    float pulse=expf(-4*(a-(a>=3?3:a>=1.5f?1.5f:0)));
    if(b>69&&b<94){
        float strength=smooth(69,78,b)*(1-smooth(88,94,b));
        for(int thread=0;thread<27;thread++){
            P last={0};
            float start=.08f+.043f*sinf(.54f*b+thread);
            for(int i=0;i<168;i++){
                float k=start+i*.00471f;
                float offset=thread*.037f;
                P p=stream(k,b-offset,0);
                p=from(p,.046f*sinf(13*k+thread+.16f*b),.063f*sinf(6*k+thread-.21f*b));
                float glow=sinf(PI*i/168);
                float width=.00034f+.00083f*glow;
                float alpha=strength*glow*(.21f+.13f*pulse);
                if(i){
                    line(p,last,width,RGBA(0xffcd6f,alpha));
                    if(thread%5==0)line(p,last,width*7,RGBA(0xffac48,alpha*.19f));
                }
                last=p;
            }
        }
    }
    for(int i=0;i<6500;i++){
        float k=rnd(),r=randf(-1,1),y=randf(-1,1),s=randf(-1,1);
        float offset=randf(0,TAU);
        float speed=rnd(),h=rnd(),shine=rnd();
        float life=smooth(64,65.6f,b-8*k-.74f*s);
        float form=smooth(65,69,b-7*k);
        float phase=offset+b*(5.32f+1.6f*speed);
        float dev=.071f+.037f*cosf(b+k*11);
        P p=stream(k,b,s);
        p=from(p,r*.104f+.038f*sinf(phase*.17f),dev*y+.025f*sinf(phase*.28f)+.035f*s);
        p=tween(point(.27f+s*.16f,-.076f+y*.04f),p,form);
        float w=1/(1.051f-fall*(.74f+.3f*h));
        p=mul(p,w);
        float angle=.38f*cosf(8*k-b*.7f)+.28f*y;
        float size=life*w*mix(.0021f,.013f+.006f*heat,h*h)*(1+.31f*pulse);
        size*=1.-smooth(95.2f,96.f,b);
        float shade=heat*(.32f+.68f*powf(shine,.64f));
        U pigment=blend(0x0d1520,0xffcb70,shade);
        if(shine>.952f)pigment=blend(0xcc2d16,0xffefb4,heat);
        if(p.x>1||p.x< -1||p.y<-.65f||p.y>.65f||size<.0004f)continue;
        if(shine>.85f&&b>74){
            float opacity=heat*(.11f+.13f*pulse);
            ellipse(p,point(1.33f*size,0),point(0,1.13f*size),7,RGBA(0xffad39,opacity));
            ellipse(p,point(.41f*size,0),point(0,.35f*size),6,RGBA(WHITE,opacity*3));
        }
        starling(p,size,phase,angle,pigment);
    }
}
static void drawFlock(float b){
    seed=94035;
    if(b>=64&&b<96)murmuration(b);
    if(b>=27&&b<64){
        for(int i=0;i<23;i++){
            float r=randf(.005f,.017f);
            float x=-1.42f+.068f*(b-28)+.42f*rnd();
            float y=.22f+.081f*sinf(5*x)-.25f*fabsf(rnd()-.5f)+.01f*cosf(b);
            starling(point(x,y),r,rnd()*TAU+b*(3.92f+randf(.1f,.96f)),randf(-.43f,.41f),RGB(0x222730));
        }
    }
    if(count)flush(1,0,0,16.f/9,1);
}
static void wind(float b){
    seed=39182;
    for(int i=0;i<224;i++){
        seed=87931*i+72367;
        float z=rnd(),u=rnd(),v=rnd(),phase=randf(0,TAU),spd=randf(1,1.4f);
        float a=smooth(27,36,b)*(1-smooth(60,73,b));
        float last=1.5f*smooth(92,96,b)*(1-smooth(111,118,b));
        float drive=(a>0?1:-1)*(.024f+.096f*z*z)*spd;
        float time=b*drive;
        float x=fmodf(41+u*5.2f+time,5.2f)-2.6f;
        float y=.61f-fmodf(v*1.22f+.33f*fabsf(time),1.22f);
        y+=.061f*cosf(time*7+phase)+.014f*sinf(phase+b);
        float w=(.0016f+.017f*powf(z,7))*(a+last);
        if(x>1||x< -1||w<.0002f)continue;
        U col=blend(0xa41f0e,0xf85709,v);
        if(last>.01f)col=blend(0xbf4115,0xffdc81,v);
        mapleLeaf(point(x,y),phase+b*.89f,w*(.76f+.24f*sinf(phase+2*b)),RGBA(col,.88f));
    }
}

static void company(float b){
    // A small wedge of distant birds echoes the soloist's turn.
    float turn=smooth(101,114,b);
    float age=b-103;
    for(int i=6;i>=1;i--){
        float k=(i+1)/2;
        float side=i%2?1.f:-1.f;
        float lane=side*k*(.19f-.097f*turn);
        float offset=1.27f*(1-smooth(101+k,110+k,b));
        float x=.19f+lane+side*offset+.021f*sinf(.42f*age+side*k);
        float y=.186f-k*.053f+side*.21f*(1-turn)+.011f*cosf(.83f*age+i);
        float size=.035f-.017f*turn;
        if(fabsf(x)<1.02f)
            crane(point(x,y),size,.74f+.74f*turn,.39f,.16f*sinf(k+age),age*3.1f+i*2.7f,.63f);
    }
}
static void drawForeground(float b){
    gateway(b);
    wind(b);
    seed=169;
    if(b>101&&b<121)company(b);
    if(b>=94){
        float age=b-96;
        float turn=smooth(103,117,b),recede=smooth(106,122,b);
        float phase=PI*(age*.73f+.29f*sinf(age*.54f))+.46f;
        float force=.81f-.54f*smooth(102,106,b)+.46f*smooth(108,111,b);
        float size=.232f-.195f*recede;
        float x=-.06f+.014f*age-1.6f*(1-smooth(94,97.6f,b));
        float y=-.03f+.058f*sinf(age*.47f)-.025f*cosf(phase)+.197f*recede;
        crane(point(x,y),size,.31f+.064f*sinf(age*.51f)+1.215f*turn,-.27f+.67f*turn,.17f*cosf(age*.51f),phase,force);
    }
    if(count)flush(2,0,0,16.f/9,1);
}
