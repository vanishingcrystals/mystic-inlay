#version 120
/* The Well remembers its last frame: turned, swallowed a little, and cooled toward the web's colour. */
uniform sampler2D uTex; uniform float uZoom, uRot, uFade, uTime; uniform vec2 uCentre; uniform vec3 uTint; varying vec2 vUv;
void main() { vec2 p = vUv - uCentre; p.x *= 1.7778; float r = length(p); float a = uRot * (1.0 + 0.5 * sin(uTime * 0.31)) + 0.006 * sin(r * 16.0 - uTime * 1.3); p = mat2(cos(a), -sin(a), sin(a), cos(a)) * p * uZoom; p.x /= 1.7778;
    vec2 q = p + uCentre; vec2 o = p * 0.004; vec3 c = vec3(texture2D(uTex, q + o).r, texture2D(uTex, q).g, texture2D(uTex, q - o).b); c = mix(c.gbr, c, 0.965); c = max(vec3(0.0), c * uFade * uTint - 0.0045); gl_FragColor = vec4(c, 1.0); }
