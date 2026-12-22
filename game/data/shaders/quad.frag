#version 120
/* One shader draws everything on the desk. aux.x = mode (+16 = additive light). */
uniform sampler2D uTex, uMat, uFont; uniform float uTime;
varying vec2 vUv; varying vec4 vCol; varying vec4 vAux;
vec3 matcap(float m, vec2 n) { return texture2D(uMat, vec2((m + 0.5 + 0.46 * clamp(n.x, -1.0, 1.0)) / 8.0, 0.5 - 0.46 * clamp(n.y, -1.0, 1.0))).rgb; }
void main() {
    float mode = vAux.x, add = 0.0; if (mode > 15.5) { mode -= 16.0; add = 1.0; }
    vec4 c;
    if (mode < 0.5) { c = texture2D(uTex, vUv) * vec4(vCol.rgb * vCol.a, vCol.a); }
    else if (mode < 1.5) { c = vec4(vCol.rgb * vCol.a, vCol.a); }
    else if (mode < 2.5) { float d = texture2D(uFont, vUv).r, w = max(fwidth(d) * 0.75, 0.004); float a = smoothstep(0.5 - vAux.y - w, 0.5 - vAux.y + w, d) * vCol.a; c = vec4(vCol.rgb * a, a); }
    else if (mode < 3.5) { /* cut stone: surface facet, and the same light again seen through the body */
        vec2 n = vAux.zw; vec3 s = matcap(vAux.y, n); vec3 r = matcap(vAux.y, vec2(-n.x * 0.55 + (vUv.x - 0.5) * 0.9, -n.y * 0.55 + (vUv.y - 0.5) * 0.9));
        float g = dot(s, vec3(0.33)); vec3 k = s * 0.82 + r * 0.34 * (1.0 - g); float l = dot(n, vec2(-0.55, 0.83)); k *= 1.0 + 1.15 * l; k += max(l - 0.10, 0.0) * 0.42 * vec3(1.0, 0.98, 0.90); c = vec4(k * vCol.rgb * 1.42 * vCol.a, vCol.a); }
    else if (mode < 4.5) { float a = max(0.0, 1.0 - length(vUv)); a *= a * vCol.a; c = vec4(vCol.rgb * a, a); }
    else if (mode < 5.5) { /* soft ring */ float d = abs(length(vUv) - 0.8) / max(vAux.y, 0.01); float a = max(0.0, 1.0 - d) * vCol.a; c = vec4(vCol.rgb * a, a); }
    else { /* spiral of the marked stones */ vec2 p = vUv; float r = length(p), t = atan(p.y, p.x); float s = sin(t * 1.0 + r * 11.0 - uTime * 6.0); vec3 k = mix(vec3(0.95, 0.30, 0.05), vec3(1.0, 0.86, 0.35), smoothstep(-0.25, 0.25, s)); float a = smoothstep(1.0, 0.86, r) * vCol.a; c = vec4(mix(vec3(0.25, 0.02, 0.0), k, smoothstep(0.98, 0.84, r)) * a, a); }
    gl_FragColor = vec4(c.rgb, c.a * (1.0 - add));
}
