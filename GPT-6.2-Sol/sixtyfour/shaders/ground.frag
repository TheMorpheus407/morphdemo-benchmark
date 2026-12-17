in vec3 vPosition;
out vec4 fragColor;

void main() {
    vec2 p = vPosition.xz;
    float form = ordered();
    float lift = emerging();
    float d = length(p * vec2(.81,1.12));
    float rough = noise(p * 2.4) * .72 + noise(p * 7.0) * .28;
    float plumes = noise(p*.19 + vec2(0,uTime*.04));
    float fissure = abs(sin(2.1*p.x + 2.0*p.y + 5.2*noise(p*.17)));
    float width = clamp(fwidth(fissure),.018,.36);
    float cracks = (1.0-smoothstep(.025,.025+width,fissure)) * pow(plumes,2.2);
    float ring = abs(fract(d * .45 + .07) - .5);
    float rings = 1.0-smoothstep(.012,.012+fwidth(d)*.42,ring);
    float fromWay = abs(abs(p.x) - 2.49);
    float way = (1.0-smoothstep(.032,.032+fwidth(p.x),fromWay)) * smoothstep(-16.0,-10.0,p.y);
    float joints = 1.0-smoothstep(.023,.023+fwidth(p.y),abs(fract(p.y*.66)-.5));
    float tiles = (1.0-smoothstep(2.16,2.38,abs(p.x))) * joints * form;
    float sweep = exp(-.31 * abs(d-(4.0+fract(uTime*.5)*25.0))) * bar();
    float returnWave = exp(-1.6*abs(p.y-19.0+fract(uTime*2.0)*26.0));
    float roads = (way * (.21 + .86*returnWave) + .025*tiles) * form;
    float radiance = cracks * (.23 + .77 * sweep) * (1.0-lift)
                  + rings * (.038 + .34*sweep) * lift * (1.0-.69*form) + roads;
    vec3 stone = mix(vec3(.009,.008,.013),vec3(.036,.025,.021),sunrise()) * (.73+.54*rough);
    float castX = abs(p.x + .022*(p.y+2.49));
    float shadow = smoothstep(2.45,3.15,castX) * (1.0-smoothstep(4.86,6.10,castX));
    shadow *= smoothstep(-2.49,.0,p.y) * (1.0-smoothstep(22.0,40.0,p.y));
    stone *= 1.0 - shadow * form * .72;
    stone += energy() * (radiance + .038 * sweep * (.3 + plumes));
    stone += .13 * gold() * sunrise() * exp(-abs(p.x)*.46 - abs(p.y+5.0)*.052) * (.35 + .65*rough);
    fragColor = vec4(aerial(stone,vPosition),1);
}
