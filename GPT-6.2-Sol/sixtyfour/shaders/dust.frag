in vec3 vColor;
in float vShape;
out vec4 fragColor;
void main() {
    vec2 p = gl_PointCoord * 2.0 - 1.0;
    p.x /= vShape;
    float intense = max(0.0,1.0-dot(p,p));
    fragColor = vec4(vColor * intense*intense, 0.0);
}
