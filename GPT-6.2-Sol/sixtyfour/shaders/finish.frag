in vec2 vUV;
uniform sampler2D uPicture;
out vec4 fragColor;

float stroke(vec2 p, vec2 a, vec2 b) {
    vec2 ab = b-a;
    return length(p-a-ab*clamp(dot(p-a,ab)/dot(ab,ab),0.0,1.0));
}
float shoulders(vec2 p) {
    float d = stroke(p,vec2(0,1),vec2(.60,1));
    d = min(d,stroke(p,vec2(.60,1),vec2(.77,.83)));
    d = min(d,stroke(p,vec2(.77,.83),vec2(.77,.65)));
    d = min(d,stroke(p,vec2(.77,.65),vec2(.60,.48)));
    return min(d,stroke(p,vec2(.60,.48),vec2(0,.48)));
}
float glyph(vec2 p, int letter) {
    const vec2 up = vec2(0,1), bottom = vec2(0,0), right = vec2(.77,0);
    float left = stroke(p,bottom,up);
    float column = stroke(p,right,right+up);
    if (letter == 0) {
        float d = min(left,column);
        d = min(d,stroke(p,up,vec2(.385,.48)));
        return min(d,stroke(p,vec2(.385,.48),right+up));
    }
    if (letter == 1) {
        float d = 1e2;
        const vec2 outline[8] = vec2[8](vec2(.17,0),vec2(.60,0),vec2(.77,.17),vec2(.77,.83),
                       vec2(.60,1),vec2(.17,1),vec2(0,.83),vec2(0,.17));
        for (int i = 0; i < 8; ++i) d = min(d,stroke(p,outline[i],outline[(i+1)%8]));
        return d;
    }
    if (letter <= 3) {
        float d = min(left,shoulders(p));
        if (letter == 2) d = min(d,stroke(p,vec2(.35,.48),right));
        return d;
    }
    return min(min(left,column),stroke(p,vec2(0,.52),vec2(.77,.52)));
}

vec3 film(vec3 x) {
    return clamp((x*(2.51*x+.03))/(x*(2.43*x+.59)+.14),0.0,1.0);
}

void main() {
    vec2 uv = vUV;
    vec3 raw = textureLod(uPicture,uv,0.0).rgb;
    vec3 bloom = max(textureLod(uPicture,uv,3.0).rgb - .085,0.0)*.16;
    bloom += max(textureLod(uPicture,uv,5.3).rgb - .088,0.0)*.19;
    bloom += max(textureLod(uPicture,uv,7.0).rgb - .10,0.0)*.12;
    float key = smoothstep(51.0,54.6,uTime);
    vec3 color = film((raw+bloom) * mix(1.27,.54,key));
    color = pow(color,vec3(.4545));
    vec2 dist = abs(uv-.5)*2.0;
    float falloff = .99 - .23*pow(length(dist * vec2(.74,.64)),2.3);
    color *= falloff;
    color += (hash(gl_FragCoord.xy + floor(uTime*60.0)*21.03)-.5)*.018 * (.66+.34*beat());

    float reveal = smoothstep(51.7,54.2,uTime);
    float title = smoothstep(52.0,53.4,uTime) * (1.0-smoothstep(57.45,59.5,uTime));
    if (title > 0.0) {
        vec2 q = (uv-vec2(.5,.515)) * vec2(aspect(),1.0) / .115;
        q += vec2(2.585,.5);
        float d = 1e2;
        for (int letter=0; letter<5; ++letter)
            d = min(d,glyph(q-vec2(float(letter)*1.10,0),letter));
        float visible = smoothstep(q.x*.118 + q.y*.16-.10,q.x*.118 + q.y*.16+.16,reveal);
        float ink = (1.0-smoothstep(.030,.039,d))*visible*title;
        float backlight = exp(-16.0*d) * visible * title * .060;
        color += backlight * vec3(1.0,.65,.37);
        color = mix(color,vec3(1.0,.946,.851),ink);

        float barDistance = abs(q.y+.34);
        float barEnds = abs(q.x-2.585);
        float groundLine = (1.0-smoothstep(.009,.020,barDistance))
                         * (1.0-smoothstep(.24,.31,barEnds)) * title;
        color = mix(color,vec3(.99,.60,.32),groundLine*.84);
    }
    float iris = smoothstep(0.0,1.7,uTime) * (1.0-smoothstep(57.93,60.0,uTime));
    fragColor = vec4(max(vec3(0),color)*iris,1.0);
}
