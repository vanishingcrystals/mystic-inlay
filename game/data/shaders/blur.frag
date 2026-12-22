#version 120
uniform sampler2D uTex; uniform vec2 uStep; uniform float uCut; varying vec2 vUv;
vec3 t(vec2 o) { vec3 c = texture2D(uTex, vUv + o).rgb; float l = max(c.r, max(c.g, c.b)); return c * smoothstep(uCut, uCut + 0.35, l + step(uCut, 0.0)); }
void main() { vec3 c = t(vec2(0.0)) * 0.227; c += (t(uStep * 1.385) + t(-uStep * 1.385)) * 0.316; c += (t(uStep * 3.231) + t(-uStep * 3.231)) * 0.070; gl_FragColor = vec4(c, 1.0); }
