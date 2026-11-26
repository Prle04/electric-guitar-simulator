#version 330 core


layout(location=0) in vec2 aPos;

uniform vec2 uCenter;
uniform float uScale, uAspect, uMirror, uAngle, uZoom;
uniform vec2 uPan;
uniform int uRaw;

out vec2 vPos;
void main(){
  vPos=aPos;

  if(uRaw==1) { 
	gl_Position=vec4(aPos,0.0,1.0);
	return; 
  }

  vec2 p=aPos-uCenter; 
  p.x*=uMirror;
  float c=cos(uAngle), s=sin(uAngle);
  p=vec2(c*p.x-s*p.y, s*p.x+c*p.y);
  p=p*uScale*uZoom+uPan;
  gl_Position=vec4(p.x/uAspect,p.y,0.0,1.0);
}
