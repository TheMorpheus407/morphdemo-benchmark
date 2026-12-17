#version 130
// dots.vert -- the oscillator field of "MORPH / SYNCHRONY" (16k production).
//
// 5184 point sprites generated from gl_VertexID alone (no vertex buffers):
//   - every dot starts at a random position with its own private rhythm
//   - as the order parameter rises the dots settle onto a grid and their
//     phases lock onto a common radial wave (Kuramoto style synchronisation)
//   - at the climax 2125 dots fly into a 5x5 dot matrix per lit cell of the
//     word MORPH, the rest stays behind as a dim background lattice
uniform vec4 U[2];   // U[0] = width, height, time, order
                    // U[1] = kick, snare, beat phase, form
out vec3 vcol;
const float NX = 96.0, NY = 54.0;
// 5x7 dot matrix font, one 7 bit column per entry (bit 0 = bottom row)
const int FONT[25] = int[25](127,48,16,48,127, 62,65,65,65,62, 127,76,72,74,49, 127,72,72,72,48, 127,8,8,8,127);
float h1(float p){ p = fract(p*0.1031); p *= p+33.33; p *= p+p; return fract(p); }
void main(){
  float id = float(gl_VertexID);
  float sid = mod(id*317.0, 5184.0);      // scrambled slot: the letter dots
                                          // come from the whole field
  vec2 home = (vec2(mod(sid,NX), floor(sid/NX)) + 0.5)/vec2(NX,NY) - 0.5;
  home.x *= U[0].x/U[0].y;
  float a = h1(id*1.37+0.11), b2 = h1(id*2.11+0.23);
  vec2 pos = home + (vec2(a,b2)-0.5)*1.5*(1.0-smoothstep(0.0,0.85,U[0].w));
  // local synchronisation: a few nuclei lock first, the rest follows
  float dn = 1e9;
  for (int k = 0; k < 5; k++) {
    vec2 c = (vec2(h1(float(k)*17.0+3.0), h1(float(k)*17.0+9.0)) - 0.5)*vec2(1.15,0.62);
    dn = min(dn, length(home-c));
  }
  float c = clamp(U[0].w*2.4 - dn*1.3, 0.0, 1.0);
  c = c*c*(3.0-2.0*c);
  float phr = a*6.2832 + (0.4+1.6*b2)*U[0].z*3.4558;   // private rhythm
  float phg = U[1].z*6.2832 - length(home)*12.566;     // common rhythm
  float b = 0.5 + 0.5*cos(mix(phr,phg,c));
  b = mix(b,b*b*b,0.6);
  // the word: 2125 dots fly into the 5x5 matrix of the 85 lit font cells
  float m = 0.0;
  if (id < 2125.0) {
    int ci = int(mod(id,85.0)), sl = int(id/85.0), li = 0, cx = 0, rw = 0, n = 0;
    for (int i = 0; i < 175; i++) {
      int l = i/35, x = i%35/7, y = i%7;
      if (((FONT[l*5+x] >> y) & 1) == 1) { if (n == ci) { li = l; cx = x; rw = y; break; } n++; }
    }
    vec2 sub = (vec2(mod(float(sl),5.0), floor(float(sl)/5.0)) + 0.5)/5.0;
    vec2 u = (vec2(6.0*float(li)+float(cx)+sub.x, 1.0+float(rw)+sub.y)/vec2(31.0,9.0) - 0.5)*vec2(1.52,0.441);
    float dl = h1(id*3.3+0.9)*0.55;
    m = smoothstep(dl, dl+0.42, U[1].w);
    pos = mix(pos, u, m);
  }
  float dim = id < 2125.0 ? 1.0 : 1.0 - 0.82*smoothstep(0.0,0.6,U[1].w);
  gl_PointSize = mix(5.0,17.0,b)*mix(1.0,0.62,m)*U[0].y/1080.0;
  gl_Position = vec4(pos.x*U[0].y/U[0].x*2.0, pos.y*2.0, 0.0, 1.0);
  vec3 warm = mix(vec3(0.50,0.13,0.02), vec3(1.0,0.60,0.20), b);
  vec3 gold = mix(vec3(1.0,0.28,0.03), vec3(1.0,0.52,0.11), 0.30+0.70*b);
  vcol = mix(warm*(0.18+1.25*b)*dim, gold*1.35, m)*(1.0+0.9*U[1].x+0.8*U[1].y*step(0.82,b2));
}
