out vec3 light;
out float elongate;
void main() {
    float i=float(gl_VertexID)+.33;
    float h=hash(i),j=hash(i+77.31),k=hash(i+.393),l=hash(i+4.11);
    float f=calibrate(),s=seal();
    float speed=.3+.6*h;
    float u=i*.381966+t*speed;
    float z=j*2.-1.;
    float rad=sqrt(1.-z*z);
    vec3 stray=vec3(rad*cos(u)*4.8,rad*sin(u)*2.55,2.5*z)*( .15+.87*k);
    stray.xy=turn(.48)*stray.xy;
    stray.xy+=.25*vec2(cos(t*.57+j*36.),sin(t*.72+l*41.));
    float lag=pow(j,2.);
    float close=smoothstep(.08+lag*.43,.65+lag*.34,gather());
    float u2=u+sin(u*2.37+j)*.27*(1.-f);
    vec3 catchpoint=fold(u2,l*2.-1.,floor(3.*k));
    catchpoint*=1.006+.09*(1.-f)*h;
    catchpoint.z+=.02+sin(u2*4.+l*18.)*.13*(1.-f);
    if(j<.16) {
        float ring=mix(.32,.44,h);
        ring+=.13*gather()*(1.-f);
        float coreA=u2*(1.+floor(k*3.));
        vec3 core=vec3(ring*cos(coreA),ring*sin(coreA),.48*sin(u2*2.+j*7.)*(1.-f));
        core.xy*=.21+.85*k;
        core.yz=turn(.75*(1.-f)+k*(1.-f))*core.yz;
        core.xy+=.035*vec2(sin(t*.4+l*31.),cos(t*.5+h*51.));
        catchpoint=mix(core,catchpoint,smoothstep(.041,.17,j));
    }
    vec3 p=aim(mix(stray,catchpoint,close));
    gl_Position=camera(p);
    float pulse=.75+.25*sin(t*(.7+k)+h*248.);
    float current=pow(.5+.5*cos(u2*3.-t*5.0+l*4.),5.);
    float energy=.27+.85*pow(l,5.)+.64*current*key;
    float glint=step(.972,h)*(.5+.6*beat);
    float pointScale=res.y/720.;
    gl_PointSize=pointScale*(1.25+2.8*pow(h,4.)+3.6*glint)*
        (5.3/gl_Position.w)*mix(1.,.77,s);
    vec3 ice=vec3(.117,.54,.85),copper=vec3(.93,.39,.14),white=vec3(.62,.81,.83);
    float hot=smoothstep(.49,.98,sin(u2*2.+t*.34)*.70+j*.54);
    light=mix(mix(ice,copper,hot),white,f*.79)*(.25+.75*pulse)*energy;
    light*=mix(.69,1.,close)*(1.-s*.55)+crescendo*.55;
    light+=glint*vec3(.19,.36,.42);
    elongate=(1.-close)*( .19+.57*j);
}
