#version 120
attribute vec2 aPos; attribute vec2 aUv; attribute vec4 aCol; attribute vec4 aAux;
uniform vec4 uView; /* 2/w, -2/h, shake x, shake y */
varying vec2 vUv; varying vec4 vCol; varying vec4 vAux;
void main() { vUv = aUv; vCol = aCol; vAux = aAux; gl_Position = vec4((aPos.x + uView.z) * uView.x - 1.0, (aPos.y + uView.w) * uView.y + 1.0, 0.0, 1.0); }
