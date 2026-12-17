
uniform sampler2D scene;
out vec4 color;
void main() {
    vec2 uv=gl_FragCoord.xy/res;
    vec3 glow=texture(scene,uv).rgb*.28;
    vec2 basis=vec2(res.y/res.x,1.);
    for(int i=0;i<8;i++) {
        vec2 direction=vec2(cos(float(i)*tau/8.),sin(float(i)*tau/8.))*basis;
        glow+=texture(scene,uv+direction*.005).rgb*.056;
        glow+=texture(scene,uv+direction*.018).rgb*.030;
        glow+=texture(scene,uv+direction*.039).rgb*.012;
    }
    color=vec4(glow,1.);
}
