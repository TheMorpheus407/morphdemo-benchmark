#version 130
uniform float T,A;
in vec3 P;
in vec2 S;
out vec4 C;
const vec3 blue=vec3(.10,.20,.69), ice=vec3(.60,.89,1.), acid=vec3(.93,1.,.24);

void main(){
    vec3 c;
    if(S.x<0.) {
        vec2 p=P.xy;
        c=blue*(.78+.32*p.y+.40*exp(-1.6*length(p-vec2(-.4,.3))));
        c*=1.-.65*exp(-9.*length((p-vec2(.05,-.76))*vec2(.48,2.8)));
        // Instrument paper, a small position scale and a five-letter maker's mark.
        vec2 grid=abs(fract(p*5.+.5)-.5);
        c+=vec3(.12)*float(max(grid.x,grid.y)<.019);
        vec2 g=(p-vec2(-A+.105,-.88))/.016;
        ivec2 b=ivec2(floor(g));
        if(b.x>=0 && b.x<29 && b.y>=0 && b.y<7) {
            int row=int[7](285545361,285512785,285496401,524088405,289739861,289739867,289207185)[b.y];
            if(((row>>b.x)&1)!=0)c=ice;
        }
        if(p.y<-.837 && p.y>-.847 && p.x>-.35 && p.x<A-.12) {
            float d=(p.x+.35)/(A+.23);
            c=mix(c,ice,.30+.65*float(d<T/60.));
        }
    } else {
        vec3 n=normalize(cross(dFdx(P),dFdy(P)));
        if(n.z<0.) n=-n;
        vec3 v=reflect(vec3(0,0,-1),n);
        float bar=smoothstep(.54,.67,abs(v.x*.81+v.y*.58));
        c=mix(vec3(.028,.049,.15),ice,.1+.79*bar);
        c+=.28*max(0.,n.y)+.42*pow(1.-n.z,4.);
        c*=.83+.17*S.x;
        if(fract(S.x*3.+.09)<.15)c=mix(c,acid,.65+.28*bar);
        c+=.19*exp(-9.*fract(T*2.-S.x*.36))*pow(1.-abs(S.y*2.-1.),2.);
    }
    C=vec4(c*min(1.,min(T*1.4,(60.-T)*.8)),1);
}
