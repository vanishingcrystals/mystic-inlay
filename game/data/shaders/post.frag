#version 120
uniform sampler2D uTex, uBloom; uniform float uTime, uDread, uAb, uFlash, uGamma, uDark, uGrain, uBloomK; uniform vec3 uFlashCol; varying vec2 vUv;
float h(vec2 p) { return fract(sin(dot(p, vec2(12.9898, 78.233)) + uTime * 7.31) * 43758.5453); }
void main() { vec2 c = vUv - 0.5; float r2 = dot(c, c); vec2 uv = vUv + c * r2 * 0.045 * uDread; uv.x += uDread * 0.0012 * sin(uv.y * 230.0 + uTime * 2.0) * step(0.985, sin(uTime * 0.37 + uv.y * 2.1)); vec2 o = c * (0.0006 + 0.0065 * uAb) * (0.3 + 3.0 * r2);
    vec3 k = vec3(texture2D(uTex, uv + o).r, texture2D(uTex, uv).g, texture2D(uTex, uv - o).b); k += texture2D(uBloom, uv).rgb * uBloomK; float g = dot(k, vec3(0.3, 0.55, 0.15)); k = mix(k, vec3(g) * vec3(0.90, 1.0, 0.92), 0.30 * uDread);
    k *= 1.0 - (0.35 + 1.1 * uDread) * r2; k = mix(k, uFlashCol, uFlash); k += (h(vUv * vec2(931.0, 547.0)) - 0.5) * uGrain; k *= 1.0 - uDark; gl_FragColor = vec4(pow(max(k, 0.0), vec3(1.0 / uGamma)), 1.0); }
