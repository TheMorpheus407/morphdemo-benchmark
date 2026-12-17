// A hand-lettered title, carved into the seventh plate. Pen pressure
// follows each curve. Short under-inked bristles fragment the contour.
static U black=RGB(0x0c1420);
static void pen(P a,P b,P c,float start,float width,float end){
    P last=a;
    float old=start;
    for(int i=1;i<=38;i++){
        float f=i/38.f;
        P p=bez(a,b,c,f);
        float w=width*4*f*(1-f)+start*(1-f)*(1-f)+end*f*f;
        P n=perp(dir(last,p));
        stroke(last,p,old,w,black);
        for(int s=-1;s<2;s+=2){
            P r=add(last,mul(n,s*old));
            P q=add(p,mul(n,s*w));
            stroke(r,q,.73f,randf(.62f,1.15f),black);
            if(rnd()<.42f)line(add(r,mul(n,1.11f*s)),add(q,mul(n,1.38f*s)),.46f,black);
        }
        old=w;
        last=p;
    }
}
static void upright(float x,float w){
    pen(point(x,65),point(x+.24f,-12),point(x-.42f,-65),w*.81f,w*.61f,w);
    for(int i=-1;i<2;i+=2){
        pen(point(x,46*i),point(x,65*i),point(x-22,65*i),w*.63f,w*.39f,.8f);
        pen(point(x,46*i),point(x,65*i),point(x+21,65*i),w*.53f,w*.4f,.9f);
    }
}
static void capitalO(float x){
    P p=point(x+63,0);
    float r=11;
    for(int i=1;i<=132;i++){
        float a=TAU*i/132;
        P q=point(x+63*cosf(a)+3*sinf(a),65*sinf(a));
        float w=2+8.83f*powf(cosf(a-.282f),2);
        stroke(p,q,r+randf(0,.086f),w+.33f,black);
        p=q;r=w;
    }
}
static void capitalR(float x,int leg){
    upright(x-41,10);
    pen(point(x-44,64),point(x+38,74),point(x+39,31),1.6f,2.24f,10.4f);
    pen(point(x+39,31),point(x+42,-7),point(x-39,-3),10.4f,1.4f,1.8f);
    if(leg){
        pen(point(x-18,-3),point(x-6,-1),point(x+20,-43),1.8f,7,10);
        pen(point(x+20,-43),point(x+41,-73),point(x+70,-62),10,3.8f,.34f);
    }
}
static void signature(void){
    seed=518;
    plate(7,4096,1024);
    upright(-425,3.7f);
    upright(-311,10);
    pen(point(-424,66),point(-398,4),point(-362,-63),8,6,3);
    pen(point(-362,-63),point(-330,16),point(-308,64),1.2f,1.8f,4);
    capitalO(-176);
    capitalR(10,1);
    capitalR(180,0);
    upright(295,10);
    upright(395,10);
    pen(point(294,3),point(357,5),point(393,4),2.6f,1,2.4f);
    flush(7,0,0,1024,256);
    mip(7);
}
