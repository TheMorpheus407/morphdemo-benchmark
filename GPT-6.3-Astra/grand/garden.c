// The island is painted once into a large transparent plate. Drawing at
// multiple scales lets the camera come close without losing the tilework.
static void tier(float x,float y,float s,int level){
    U roof=RGB(0x16232b),dark=RGB(0x241e21),red=RGB(0x9f271e);
    U warm=RGB(0xe75329),light=RGB(0xedb568);
    int top=level==4;
    float w=(139-level*9)*s,body=w*.53f,h=y+65*s;
    rect(x-body,y,x+body,h,red);
    for(int i=-3;i<3;i++){
        float width=body/3;
        float l=x+i*width;
        rect(l+1*s,y,l+width-1*s,h,roof);
        U pane=rnd()>.2f?light:RGB(0x794139);
        rect(l+3*s,y+14*s,l+width-3*s,y+41*s,pane);
        for(int k=1;k<5;k++){
            float pos=l+3*s+(width-6*s)*k/5;
            rect(pos,y+13*s,pos+s*1.5f,y+44*s,dark);
        }
        rect(l,y+27*s,l+width,y+28*s,dark);
        rect(l,y+37*s,l+width,y+39*s,red);
        rect(l,y,l+2*s,h,red);
    }
    for(int side=-1;side<=1;side+=2){
        float edge=x+side*w;
        rect(x,y-4*s,x+side*body*1.35f,y+4*s,dark);
        rect(x,y+15*s,x+side*body*1.35f,y+18*s,warm);
        rect(x,y+10*s,x+side*body*1.32f,y+12*s,red);
        for(int i=1;i<=9;i++){
            float j=x+side*body*i*.15f;
            rect(j,y+4*s,j+side*2.7f*s,y+20*s,red);
            rect(j,y+17*s,j+side*2.7f*s,y+19*s,light);
            line(point(j,y+48*s),point(j+9*s*side,y+60*s),6*s,dark);
        }
        for(int j=0;j<3;j++)
            rect(x,y+(41+j*5)*s,x+side*body*(1.09f+.12f*j),y+(44+j*5)*s,red);
        tri(point(x+side*body,y+34*s),point(edge,h+6*s),point(x,h+11*s),dark);
        float pitch=top?63:36;
        for(int i=0;i<45;i++){
            float a=(float)i/45,b=(i+1.f)/45;
            float x0=x+(edge-x)*a,x1=x+(edge-x)*b;
            float lo0=h+s*(17*powf(a,4)-10),lo1=h+s*(17*powf(b,4)-10);
            float hi0=h+s*(pitch*(1-a)*(1-a)+14*powf(a,6)+2);
            float hi1=h+s*(pitch*(1-b)*(1-b)+14*powf(b,6)+2);
            U tile=rnd()<.48f?roof:RGB(0x27323a);
            quad(point(x0,lo0),point(x0,hi0),point(x1,hi1),point(x1,lo1),tile);
            line(point(x0,hi0),point(x1,hi1),2*s,roof);
            line(point(x0,lo0),point(x1,lo1),3*s,red);
            rect(x0,lo0-4*s,x1,lo0-1*s,i%3?roof:light);
        }
        P tip=point(edge,h+15*s);
        arc(from(tip,-22*s*side,-6*s),tip,from(tip,6*s*side,14*s),4*s,0,9,roof);
        line(tip,from(tip,0,-36*s),s*1.4f,roof);
        oval(from(tip,0,-29*s),s*3.1f,s*4.6f,light);
        rect(edge-3*s,h-20*s,edge+3*s,h-16*s,red);
        if(top){
            rect(x-4*s,h+56*s,x+4*s,h+104*s,dark);
            rect(x-s,h+86*s,x+s,h+144*s,dark);
            oval(point(x,h+69*s),13*s,9*s,roof);
            for(int j=0;j<9;j++)
                oval(point(x,h+(77+j*5)*s),(10-.56f*j)*s,s*1.8f,roof);
            oval(point(x,h+126*s),4*s,6*s,light);
            line(from(tip,-6*s*side,-7*s),point(x,h+82*s),s,roof);
        }
    }
}
static void tower(float x,float y,float s){
    rect(x-66*s,y,x+66*s,y+31*s,RGB(INK));
    for(int i=0;i<6;i++)rect(x-110*s,y+i*s*5,x+110*s,y+(i+.72f)*s*5,RGB(0x333139));
    for(int i=0;i<5;i++)tier(x,y+(30+i*76)*s,s,i);
}

static void needles(P p,float size,U c){
    // Flattened clusters of seventeen distinct tufts.
    for(int i=0;i<17;i++){
        float u=randf(-1,1);
        P b=from(p,u*size,(randf(-.19f,.17f)-u*u*.24f)*size);
        float r=randf(.08f,.23f)*size;
        ellipse(b,point(r*1.46f,0),point(0,r*.62f),7,c);
        for(int k=0;k<8;k++){
            P v=add(b,polar(r*randf(.86f,1.67f),randf(-.25f,3.54f)));
            stroke(b,v,r*.35f,0,c);
        }
        if(i%3==0)stroke(from(b,-r,r*.28f),from(b,r,r*.18f),.01f,.019f*size,RGBA(0xb5b577,.47f));
    }
}
static void pineTree(P p,float h,int side,U c){
    P a=p;
    for(int i=0;i<9;i++){
        float f=i/9.f;
        P b=from(a,h*(side*(.04f+.064f*f)+randf(-.19f,.146f)),h*randf(.087f,.15f));
        float w=h*(.04f-.029f*f);
        stroke(a,b,w,w*.75f,c);
        stroke(from(a,-w*.58f,0),from(b,-w*.51f,0),.18f*w,.04f*w,RGBA(GOLD,.34f));
        oval(b,w*.85f,w*.82f,c);
        if(i>=2){
            float len=h*(.78f-.52f*f);
            if(i%2==0)len*=-.63f;
            P tip=from(b,len*side,h*randf(.01f,.18f));
            arc(b,from(tip,-len*side*.24f,-h*.19f),tip,w*.73f,w*.15f,6,c);
            needles(tip,h*randf(.14f,.29f),c);
            if(i%2==1){
                P fork=from(b,len*side*.61f,h*.12f);
                stroke(from(b,len*side*.27f,-h*.034f),fork,w*.35f,0,c);
                needles(fork,h*.136f,c);
            }
        }
        a=b;
    }
    needles(a,h*.207f,c);
}
static void crag(P p,float r,float h,U shade){
    int n=35;
    P old=p;
    float v=.0f;
    for(int i=0;i<n;i++){
        float f=2.f*i/(n-1)-1;
        v=.77f*v+randf(-.086f,.095f);
        P q=from(p,r*f,h*(1-powf(fabsf(f),1.64f))*(.91f+v));
        P floor=point(q.x-.19f*q.y,-14);
        if(i>0)quad(old,q,floor,point(old.x-.19f*old.y,-14),shade);
        if(i>0){
            stroke(old,q,1.4f,2.1f,RGBA(GOLD,.39f));
            stroke(q,tween(q,floor,randf(.2f,1.f)),r*randf(.008f,.061f),0,RGBA(0x07121b,.48f));
        }
        old=q;
    }
}
static void gate(float x,float y,float w){
    U red=RGB(0xb93119),shade=RGB(0x441d21),black=RGB(0x141c23);
    rect(x-.4f*w,y+.68f*w,x+.4f*w,y+.74f*w,shade);
    rect(x-.4f*w,y+.71f*w,x+.4f*w,y+.75f*w,red);
    for(int i=-1;i<=1;i+=2){
        P base=point(x+i*.29f*w,y),top=point(x+i*.24f*w,y+.87f*w);
        stroke(base,top,w*.041f,w*.036f,red);
        stroke(from(base,w*.027f,0),from(top,w*.024f,0),w*.014f,w*.012f,shade);
        stroke(base,tween(base,top,.16f),w*.048f,w*.044f,black);
        rect(top.x-.07f*w,top.y-.06f*w,top.x+.07f*w,top.y,shade);
    }
    rect(x-.045f*w,y+.67f*w,x+.045f*w,y+.86f*w,black);
    rect(x-.027f*w,y+.72f*w,x+.027f*w,y+.821f*w,RGB(GOLD));
    for(int i=0;i<2;i++){
        P mid=point(x,y+w*(.79f+i*.052f));
        P a=from(mid,-.54f*w,.111f*w),b=from(mid,.54f*w,.111f*w);
        arc(a,mid,b,.028f*w,.028f*w,26,i?black:red);
    }
}

static void pagoda(void){
    plate(3,4096,2048);
    for(int i=0;i<47;i++){
        float x=randf(-478,487);
        pineTree(point(x,39),randf(47,185)*(1-fabsf(x)*.00165f),i%2?1:-1,RGB(0x445352));
    }
    for(int i=0;i<40;i++){
        float x=randf(-535,540);
        crag(point(x,0),randf(34,124),randf(41,143)*(1-fabsf(x)*.0017f),RGB(0x272d31));
    }
    crag(point(0,0),275,159,RGB(0x1d2b34));
    tower(31,130,.96f);
    pineTree(point(247,62),206,1,RGB(0x0d1e26));
    pineTree(point(181,104),156,1,RGB(0x253132));
    pineTree(point(-101,101),118,-1,RGB(0x172327));
    for(int i=0;i<75;i++){
        float x=randf(-421,478),a=1-fabsf(x)*.002f;
        P p=point(x,randf(55,139)*a);
        crag(point(x,0),randf(18,96),p.y,RGB(0x162731));
        if(i%3==0)needles(p,randf(17,58),rnd()<.63f?RGB(0x1c242c):RGB(0x912921));
    }
    for(int i=0;i<70;i++){
        float x=randf(-526,525);
        oval(point(x,0),randf(12,82),randf(5,37),RGB(0x121f28));
    }
    gate(-283,18,142);
    for(int i=0;i<3300;i++){
        float x=randf(-483,478);
        P p=point(x,randf(5,90)*(1-.0019f*fabsf(x)));
        stroke(p,from(p,randf(-3,4),randf(1,11)),randf(.3f,1.7f),0,
            rnd()<.5f?RGBA(0x568078,.26f):RGBA(GOLD,.32f));
    }
    flush(3,0,327,1450,725);
    mip(3);
}
static void mapleLeaf(P p,float angle,float s,U c){
    for(int i=-3;i<=3;i++){
        float a=angle+i*.68f+randf(-.18f,.18f);
        float size=s*(1.f-.16f*abs(i));
        P u=polar(size,a),v=mul(perp(u),.16f);
        P mid=add(p,mul(u,.44f));
        quad(p,add(mid,v),add(p,u),sub(mid,v),c);
    }
    stroke(p,add(p,polar(-.41f*s,angle)),.036f*s,.019f*s,c);
}
static void branch(P root,float s,float angle,int depth){
    P a=root;
    U wood=RGB(0x171820);
    float w=s*(.008f+.015f*depth);
    for(int i=0;i<4;i++){
        angle+=randf(-.34f,.34f);
        P b=add(a,polar(s*.25f,angle));
        stroke(a,b,w,w*.79f,wood);
        if(depth>1)oval(b,w*.81f,w*.8f,wood);
        if(depth>0&&i!=0){
            float delta=randf(.48f,1.14f)*((i+depth)%2?1:-1);
            branch(b,s*randf(.52f,.83f),angle+delta,depth-1);
        }
        if(depth==0||(i==3&&depth<=2)){
            U shades[]={0x6a1721,0x911d18,0xb32315,0xc33614,0xe9520c,0xcf320f};
            for(int k=0;k<6;k++){
                float f=randf(-2,1.75f);
                P p=add(b,polar(randf(2,27),angle+f));
                line(b,p,.57f,wood);
                mapleLeaf(p,angle+f,randf(7,21),RGB(shades[(int)randf(0,6)]));
            }
        }
        stroke(from(a,0,w*.61f),from(b,0,w*.46f),w*.15f,0,RGBA(0x615044,.72));
        a=b;
        w*=.8f;
    }
}
static void branches(void){
    plate(5,3072,2048);
    branch(point(-76,431),423,.2f,4);
    branch(point(-30,491),316,-.61f,3);
    flush(5,692,269,1458,972);
    mip(5);
}
static void shore(void){
    plate(4,3072,1024);
    for(int i=0;i<215;i++){
        float x=randf(-940,921);
        float height=randf(42,114)+66*sinf(x*.0074f);
        if(height>0){
            crag(point(x,-2),randf(28,92),height,RGB(0x22343a));
            pineTree(point(x,height*.66f),randf(30,132),-1,RGB(0x172b32));
        }
    }
    flush(4,0,292,1920,640);
    mip(4);
}
static void boat(void){
    plate(6,1536,768);
    U black=RGB(0x121922);
    P stern=point(-206,37),bow=point(209,54);
    for(int i=0;i<=7;i++){
        arc(stern,point(10,-5-2*i),bow,3,2,34,i==0?RGB(GOLD):black);
    }
    rect(-141,8,133,19,black);
    for(int i=0;i<23;i++){
        float x=i*10-109;
        float y=25+35*sinf(PI*i/22);
        rect(x,16,x+11,y,black);
        rect(x,y-5,x+10,y,RGB(0x836049));
    }
    line(point(100,20),point(204,45),5,black);
    line(point(-159,30),point(-131,43),3,black);
    rect(-162,22,-157,83,black);
    line(point(-187,78),point(-148,78),4,black);
    line(point(-183,78),point(-183,63),2,black);
    oval(point(-183,57),6,9,RGB(RED));
    oval(point(-184,58),4,7,RGB(0xffc15a));
    // The boatman, straw rain cape, hat and a long oar
    tri(point(107,23),point(142,25),point(137,90),black);
    stroke(point(119,50),point(147,50),21,13,black);
    oval(point(136,93),7,8,black);
    tri(point(114,93),point(157,93),point(136,106),black);
    line(point(136,79),point(154,58),7,black);
    line(point(43,-4),point(193,87),3,black);
    flush(6,0,98,440,220);
    mip(6);
}
static void paintGarden(void){seed=147;pagoda();shore();branches();boat();}
