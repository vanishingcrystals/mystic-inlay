#version 120
/* The wall behind the panel. It is two photographs of the same room; which one you get depends on where you are not looking. */
uniform sampler2D uA, uB, uWave; uniform float uTime, uWrong, uDim, uBeat; uniform vec2 uCursor; uniform vec3 uTint;
varying vec2 vUv;
float h(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }
float n(vec2 p) { vec2 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f); return mix(mix(h(i), h(i + vec2(1, 0)), f.x), mix(h(i + vec2(0, 1)), h(i + vec2(1, 1)), f.x), f.y); }
void main() {
    vec2 uv = vUv; vec3 w = texture2D(uWave, uv).rgb * 2.0 - 1.0;
    uv += w.xy * 0.022; vec2 c = uv - 0.5; float br = 0.010 * uWrong * sin(uTime * 0.7); uv = 0.5 + c * (0.97 - br - 0.012 * uWrong * length(c) * sin(uTime * 0.43 + c.x * 5.0));
    uv += uWrong * 0.004 * vec2(sin(uv.y * 14.0 + uTime * 0.6), cos(uv.x * 12.0 - uTime * 0.5));
    vec3 a = texture2D(uA, uv).rgb, b = texture2D(uB, uv).rgb;
    float m = n(uv * 4.0 + 3.7) * 0.7 + n(uv * 11.0) * 0.3; float seen = smoothstep(0.10, 0.42, distance(vUv * vec2(1.9, 1.0), uCursor * vec2(1.9, 1.0)));
    float k = smoothstep(0.0, 0.18, uWrong * 1.35 - m) * mix(1.0, seen, step(uWrong, 0.93));
    vec3 col = mix(a, b, k); float v = 1.0 - 0.62 * dot(c, c) * 2.4; col *= uTint * uDim * v * (1.0 + 0.035 * uBeat); col += w.z * 0.05 * vec3(0.8, 1.0, 0.85);
    gl_FragColor = vec4(col, 1.0);
}
