#version 450 compatibility
out vec4 O;layout(location=0)uniform vec4 U;uniform sampler2D A;
#define S smoothstep
#define V vec3
#define W vec2
#define F float
#define L length
#define X mix
#define M min
#define K max
#define E exp
#define Q sin
#define N normalize
F t,k;vec4 h;
F H(W p){return fract(Q(dot(p,W(12.,78.)))*43758.);}
mat2 R(F a){return mat2(cos(a+vec4(0,11,33,0)));}
F G(W p,W a,W b){p-=a;b-=a;return L(p-b*clamp(dot(p,b)/dot(b,b),0.,1.));}
F P(int m){return 2765.*exp2(F(m-69)/12.);}
const int T[14]=int[](6,1555,4902,9760,24678,26238,32389,34180,33915,31587,29568,49350,57574,50147);

W map(V p){
    V q=mod(p+V(0,0,t*3.)+2.,4.)-2.+Q(p*6.+t*8.)*.2*h.x;
    for(int i=0;i<3;i++)q=abs(q)-.55,q.xy*=R(.4*h.y+.7*h.z+F(i)*.2);
    W r=W(K(M(L(q.xy),M(L(q.yz),L(q.xz)))-.15,1.6+.3*k+h.z*5.+h.w*19.-L(p.xy)),L(abs(q.xy)-.15)<.08?2:1);
    if(h.z+h.w>.01){
        F fl=p.y+1.55;if(h.w>.05&&fl<r.x)r=W(fl,4);
        V m=p;m.y+=Q(m.x*2.+t*3.)*(1.-S(26.,31.,t));
        W s=m.xy*4.4+W(14,3),o=abs(s-W(8,3))-W(1.5,2.5);F d=abs(L(K(o,0.))+M(K(o.x,o.y),0.)-.5);
        for(int i=0;i<14;i++){int v=T[i];W a=W(v>>11&31,v>>8&7),b=W(v>>3&31,v&7);d=M(d,G(s,a,b));if(i>3&&i<10)d=M(d,G(s-W(6,0),a,b));}
        F dm=L(K(W((d-.45)/4.4,abs(m.z)-.2),0.))-.03;if(dm<r.x)r=W(dm,3);
        V u=p-V(0,0,.6);u.xy*=R(t*.4);u.yz*=R(.35-.25*h.w);
        F dr=M(L(W(L(u.xy)-3.2,u.z)),L(W(L(u.xz)-4.4,u.y)))-.04;if(dr<r.x)r=W(dr,2);
    }
    return r;
}

void main(){
    W fc=gl_FragCoord.xy;
    if(U.x<0.){
        F i=fc.y*2048.+fc.x;t=i/48e3;F b=t*1.967,bf=fract(b),sf=fract(b*4.),bt=bf*.508,e6=E(-sf*6.);
        int bi=int(b),si=int(b*4.),r=int(t>44.5),rn=36-int[](0,4,2,5)[bi>>3&3]*(1-r);
        F wb=S(13.,14.,t)*(1.-S(47.,50.,t)),w2=S(18.,20.,t),n=H(W(i,2))-.5;
        F kk=Q(280.*bt-E(-bt*30.)*25.)*E(-bt*9.)*.6+Q(P(rn+((si&3)==2?12:0))*t)*.3+n*(E(-sf*25.)*.18+F(bi&1)*E(-bt*14.)*.25)*w2;
        F ns=n*(.28+E(-sf*30.)*.25)*(1.-S(11.,16.,t))+Q(P(rn)*t)*.24*S(1.,7.,t);
        F aq=P(60+int[](0,3,7,14)[si+bi/4&3]+r);
        W pd=Q(aq*t+2.*e6*Q(aq*3.*t))*e6*W(.17,.1)*w2;
        for(int v=0;v<3;v++){F w=P(rn+12+v*7);pd+=W(Q(w*t),Q(w*1.006*t))*.14*S(26.,31.,t);}
        O=vec4(tanh((W(kk*wb+ns)+pd)*M(t,1.)*(1.-S(55.,58.,t)))*.88,0,1);return;
    }
    t=U.x;W u=(fc-.5*U.yz)/U.z;F a=S(11.,16.,t),b=S(26.,31.,t),c=S(42.,47.,t);h=vec4(1.-a,a*(1.-b),b*(1.-c),c);
    k=E(-fract(t*1.967)*6.)*S(13.,14.,t)*(1.-S(47.,50.,t));
    V ro=V(Q(t*.4)*(.7+.4*h.w),.3*h.w,-4.-4.*h.z-5.5*h.w),rd=N(V(u,1.45)),ld=N(V(.5,.7,-.6));
    rd.xy*=R(Q(t*.3)*.2*h.y);
    V c1=X(V(.06,.85,1),V(1,.68,.22),h.z+h.w),col=V(0);F at=1.;
    for(int b2=0;b2<2;b2++){
        V bg=.01+c1*pow(K(rd.z,0.),16.)*.3;
        F d=0.,gl=0.,mt=0.;V p=ro;W z=W(0);
        for(int i=0;i<72&&d<34.;i++){p=ro+rd*d;z=map(p);gl+=.003/(.04+abs(z.x)*14.)*step(1.5,z.y);if(z.x<.003){mt=z.y;break;}d+=z.x*.86;}
        V sc=bg;
        if(mt>.5){
            V e=V(.004,0,0),n=N(V(map(p+e).x,map(p+e.yxy).x,map(p+e.yyx).x)-z.x);
            F df=K(dot(n,ld),0.),fr=pow(1.+dot(n,rd),4.);
            if(mt>3.5){col+=at*c1*K(Q(L(p.xz)*4.-t*3.),0.)*.05;ro=p+n*.02;rd=reflect(rd,n);at*=.65;continue;}
            sc=X(mt==2.?c1*(1.5+2.*k):(mt==3.?V(.95,.65,.18):V(.04,.05,.08))*(.2+df)+pow(K(dot(n,N(ld-rd)),0.),48.)+c1*fr,bg,1.-E(-d*d*.003));
        }
        col+=at*(sc+c1*M(gl*(.14+.1*k),.55));break;
    }
    int j=int(t*48e3+u.x*420.);
    col+=c1*(pow(H(fc+t),5.)+E(-abs(u.y-texelFetch(A,ivec2(j&2047,j>>11),0).x*.3)*60.))*h.x;
    O=vec4(pow(1.-E(-col*(1.-dot(u,u)*.3)*1.7),V(.45))*M(t,1.)*(1.-S(55.,58.,t)),1);
}
