in vec2 vUV;
out vec4 fragColor;

float cloudField(vec2 p) {
    float cloud = .0;
    float weight = .56;
    mat2 rotation = mat2(.8,-.6,.6,.8);
    for (int octave = 0; octave < 5; ++octave) {
        cloud += weight * noise(p);
        p = 2.07 * rotation * p + 7.3;
        weight *= .48;
    }
    return cloud;
}

void main() {
    vec2 uv = vUV * 2.0 - 1.0;
    vec3 ray = normalize(uForward + (uRight * uv.x * aspect() + uUp * uv.y) / FOCAL);
    float azimuth = atan(ray.x, -ray.z);
    float altitude = ray.y;
    float dawn = sunrise();
    float birth = emerging();
    vec3 ink = mix(vec3(.007,.003,.011), vec3(.0025,.013,.023), birth);
    ink = mix(ink,vec3(.018,.015,.031), dawn);
    vec3 color = mix(ink, air() * 1.11, exp(-5.3 * max(altitude,0.0)));
    vec3 sunRay = normalize(vec3(0,.095,-1.0));
    float solar = sqrt(max(0.0, 2.0 - 2.0 * dot(ray, sunRay)));
    float sunRadius = .113;
    float halo = exp(-5.2 * solar) * .34 + exp(-13.0 * solar) * .4;
    color += gold() * halo * dawn;
    float disk = 1.0 - smoothstep(sunRadius - .001, sunRadius + .001, solar);
    float corona = exp(-100.0 * abs(solar - sunRadius));
    float bands = .79 + .21 * smoothstep(-.7,.9,sin(altitude * 151.0 + .35 * sin(azimuth * 31.0)));
    color += dawn * gold() * (disk * (1.05 + 1.5 * bands) + corona * .27);

    vec2 cloudUV = vec2(azimuth * 5.7 - uTime * .018, altitude * 31.0);
    float cloud = cloudField(cloudUV);
    float layering = exp(-4.5 * abs(altitude - .12)) + .29 * exp(-6.0 * abs(altitude - .29));
    float veil = smoothstep(.39,.72,cloud) * layering;
    color = mix(color, air() * (.40 + cloud * .65), clamp(.72 * veil,0.0,.74));
    color += energy() * .058 * exp(-10.0*abs(altitude - .035)) * (.45 + cloud);

    vec2 starUV = vec2(azimuth,altitude) * vec2(401,355);
    vec2 starCell = floor(starUV), starLocal = fract(starUV) - .5;
    float seed = hash(starCell);
    float star = (1.0-smoothstep(.025,.23,length(starLocal))) * step(.995,seed);
    color += vec3(.51,.64,.85) * star * (.45 + .55 * sin(seed * 941.0 + uTime)) *
             smoothstep(.10,.30,altitude) * (1.0-dawn*.68);

    for (int ridge = 0; ridge < 3; ++ridge) {
        float j = float(ridge);
        float edge = (noise(vec2(azimuth * (6.8 + 3.2*j),j*9.1)) - .34) * (.077+.015*j)
                   + (noise(vec2(azimuth * 69.0,j+9.0)) - .5) * .007
                   + (noise(vec2(azimuth * 27.0,j+12.0)) - .5) * .016 - .012*j;
        float ridgeMask = 1.0 - smoothstep(edge, edge + .004, altitude);
        color = mix(color, mix(ink,air(),.64 - .13*j), ridgeMask * (.68 + .1*j));
    }
    color = mix(color, landHaze(), 1.0-smoothstep(-.036,.016,altitude));
    fragColor = vec4(color,1);
}
