const int spokes=132, rows=8;
const vec2 quad[6]=vec2[](vec2(-1,-1), vec2(1,-1), vec2(1,1),
                          vec2(-1,-1), vec2(1,1), vec2(-1,1));
out vec3 world;
out vec2 panel;
flat out vec3 pigment;
flat out float salt;
out float weave;
void main() {
    int number=gl_VertexID/6;
    float i=float(number%spokes),j=float(number/spokes%rows),k=float(number/(spokes*rows));
    float h=hash(float(number)+.618);
    vec2 corner=quad[gl_VertexID%6];
    float a=(i+.5)*tau/float(spokes);
    float drift=hash(float(number)+13.);
    float alignment=smoothstep(.11+.50*drift,.67+.31*drift,gather());
    float arrive=smoothstep(.014+.40*h,.23+.57*h,gather());
    if(arrive<.001) {
        gl_Position=vec4(3,3,3,1);
        return;
    }
    float gap=mix(.77,.962,calibrate());
    corner*=gap*(.17+.83*arrive);
    float u=a+corner.x*tau/(2.*float(spokes));
    float v=(j+.5+corner.y*.5)*2./float(rows)-1.;
    vec3 object=fold(u,v,k);
    float ph=a*7.+t*1.89+drift*3.;
    vec3 loose=vec3(cos(a*3.+h*5.),sin(a*4.+h*7.),sin(ph))*
        (.34+.71*drift)*(1.-alignment);
    loose.xy+=vec2(cos(ph),sin(ph*.74))*.18*(1.-alignment);
    world=aim(object+loose);
    gl_Position=camera(world);
    panel=quad[gl_VertexID%6];
    weave=u*4.-v*2.+k;
    salt=h;
    vec3 blue=vec3(.029,.154,.235),amber=vec3(.28,.11,.048);
    float bandColor=smoothstep(-.22,.86,sin(a*3.0+.9*k-t*.23));
    float edge=pow(abs((j+.5)*2./float(rows)-1.),5.);
    vec3 opal=mix(vec3(.062,.13,.18),vec3(.32,.38,.34),edge*.6+h*.18);
    pigment=mix(mix(blue,amber,bandColor*.88),opal,calibrate());
    pigment*=.58+.42*arrive;
}
