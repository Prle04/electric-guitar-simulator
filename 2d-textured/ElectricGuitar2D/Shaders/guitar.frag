#version 330 core
// Boja piksela = boja iz teksture (ako postoji) * uColor, providnost * uAlpha.
in vec2 vUV; //Interpolirana koordinata
out vec4 outColor;

uniform sampler2D uTex;
uniform int uUseTex;
uniform vec3 uColor;
uniform float uAlpha;


void main(){
  //Ako je tekstura ucitaj to, a ako ne onda je difolt
  vec4 c = (uUseTex==1) ? texture(uTex, vUV) : vec4(1.0);
  outColor = vec4(c.rgb*uColor, c.a*uAlpha);
}
