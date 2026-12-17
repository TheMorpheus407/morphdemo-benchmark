out vec3 vPosition;
void main() {
    const vec2 corners[6] = vec2[6](
        vec2(-1,-1),vec2(1,-1),vec2(-1,1),vec2(-1,1),vec2(1,-1),vec2(1,1));
    vPosition = vec3(corners[gl_VertexID].x * 214.0, -.13, corners[gl_VertexID].y * 214.0);
    gl_Position = project(vPosition);
}
