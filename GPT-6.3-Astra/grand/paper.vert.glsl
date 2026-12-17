layout(location=0)in vec2 p;
layout(location=1)in vec4 ink;
layout(location=0)uniform vec4 view;
out vec4 pigment;
void main(){
    gl_Position=vec4((p-view.xy)*view.zw,0,1);
    pigment=ink.bgra;
}
