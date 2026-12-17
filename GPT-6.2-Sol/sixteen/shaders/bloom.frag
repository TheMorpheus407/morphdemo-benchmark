uniform sampler2D scene;
out vec4 color;
void main() {
    vec2 uv=gl_FragCoord.xy/res;
    vec3 sum=vec3(0);
    for(int y=-1;y<=1;y++) for(int x=-1;x<=1;x++) {
        vec3 c=texture(scene,uv+vec2(x,y)*.29/res).rgb;
        float brightest=max(c.r,max(c.g,c.b));
        sum+=c*max(0.,1.-.18/(.018+brightest));
    }
    color=vec4(sum/9.,1.);
}
