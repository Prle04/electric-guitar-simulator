#version 330 core
// Svi materijali gitare u jednom shaderu; uMat bira granu (vidi enum Material u Renderer.h).
in vec2 vPos;
out vec4 outColor;
uniform int uMat;
uniform vec3 uColor;
uniform float uAlpha;
uniform vec2 uLC, uLS, uAxis;
uniform vec4 uP;
uniform float uMirror, uPx;
uniform vec2 uRes;
uniform vec2 uOutline[160];
uniform int uOutlineN;

const vec3 LIGHT=vec3(-0.42,0.55,0.72);


//Za nepravilnosti drveta
float hash(vec2 p){
    vec3 p3=fract(vec3(p.xyx)*0.1031);
    p3+=dot(p3,p3.yzx+33.33);
    return fract((p3.x+p3.y)*p3.z);
}

//Povezuje hash i pravi glatkocu
float vnoise(vec2 p){ 
    vec2 i=floor(p), f=fract(p);
    vec2 u=f*f*(3.0-2.0*f);
    return mix(mix(hash(i),hash(i+vec2(1,0)),u.x), mix(hash(i+vec2(0,1)),hash(i+vec2(1,1)),u.x), u.y);
}

//Kombinacija prethodnog
float fbm(vec2 p){ 
    float s=0.0,a=0.5; 
    for(int i=0;i<5;i++){ 
        s+=a*vnoise(p);
        p=p*2.03+vec2(1.7,9.2);
        a*=0.5;
    } 
    return s;
}

//Racuna polozaj fragmenta
vec2 localP(){ 
    vec2 d=vPos-uLC;
    return vec2(dot(d,uAxis), dot(d,vec2(-uAxis.y,uAxis.x)))/uLS;
}


//Pretvara normalu iz lokalnog u koordinatni sistem gitare
vec3 toWorldN(vec3 n){ 
    return vec3(n.x*uAxis + n.y*vec2(-uAxis.y,uAxis.x), n.z);
}

//Prilagodjava za mirror
vec3 toScreenN(vec3 n){ 
    return normalize(vec3(n.x*uMirror, n.y, n.z));
}

//Simulira trodimenzionalnost
vec3 pnormal(vec2 l, float mode){
  if(mode<0.5)
    return normalize(vec3(0.0, l.y*0.18, 1.0));
  if(mode<1.5){ 
    vec2 e=sign(l)*smoothstep(0.72,1.0,abs(l));
    return normalize(vec3(e*0.9 + vec2(0.0,l.y*0.18), 1.0)); 
  }

  if(mode<2.5){ 
    float r2=dot(l,l);
    return normalize(vec3(l*0.9, sqrt(max(1.0-r2,0.0))+0.15));
  }

  return normalize(vec3(l.x, 0.0, sqrt(max(1.0-l.x*l.x,0.0))+0.05));
}


//Simulira odsjaje
vec3 env(vec3 n){
  float t=n.y*0.9-n.x*0.35;
  vec3 c=mix(vec3(0.09,0.095,0.105), vec3(0.46,0.48,0.51), smoothstep(-0.55,-0.05,t));
  c=mix(c, vec3(0.80,0.82,0.85), smoothstep(-0.02,0.28,t));
  c=mix(c, vec3(1.0), smoothstep(0.42,0.62,t));
  return c;
}

//Za senke
float edgeDist(vec2 p, out vec2 g, out bool inside){
  float d=1e9; g=vec2(0.0,1.0); inside=false; int N=uOutlineN; vec2 sg=vec2(0.0);
  for(int i=0;i<160;i++){
    if(i>=N) 
        break;
    vec2 a=uOutline[i];
    vec2 b=uOutline[(i+1)%N];
    if(((a.y>p.y)!=(b.y>p.y)) && (p.x<(b.x-a.x)*(p.y-a.y)/(b.y-a.y)+a.x))
        inside=!inside;
    if(i==N-1)
        break; 

    vec2 pa=p-a, ba=b-a;
    float h=clamp(dot(pa,ba)/dot(ba,ba),0.0,1.0);
    vec2 q=pa-ba*h; float l=length(q);
    if(l<d){
        d=l; g=q/max(l,1e-5);
    }

    sg+=q/max(l,1e-5)*exp(-l*4.0);
  }

  if(dot(sg,sg)>1e-30)
    g=normalize(sg);
  return d;
}


//Racuna zaobljenost
float carve(float d){
    return 0.62*smoothstep(0.2,3.8,d) - 0.045*exp(-pow((d-0.62)/0.3,2.0)); 
}

//Generise kompletan izgled gornje povrsine gitare
vec4 bodyTop(){
  vec3 L=normalize(LIGHT), H=normalize(L+vec3(0,0,1));
  vec2 g;
  bool ins;
  float d=edgeDist(vPos,g,ins);
  float bw=0.11;
  if(d<bw){
    float k=d/bw;
    vec3 bs=toScreenN(normalize(vec3(-g*(1.0-k)*1.6,1.0)));
    vec3 c=vec3(0.93,0.87,0.71)*(0.42+0.68*max(dot(bs,L),0.0));
    c+=pow(max(dot(bs,H),0.0),40.0)*0.3;
    c*=mix(0.5,1.0,smoothstep(0.0,0.03,d));
    c*=mix(1.0,0.72,smoothstep(0.8,1.0,k));
    return vec4(c,1.0);
  }

  float dh=(carve(d+0.03)-carve(d-0.03))/0.06;
  vec3 ns=toScreenN(normalize(vec3(-g*dh*1.4,1.0)));
  float diff=max(dot(ns,L),0.0);
  float e=d-bw;
  float t=e+(fbm(vPos*0.32)-0.5)*0.7;
  vec3 c=vec3(0.15,0.025,0.02);
  c=mix(c,vec3(0.42,0.07,0.035),smoothstep(0.0,0.4,t));
  c=mix(c,vec3(0.70,0.22,0.06),smoothstep(0.3,1.1,t));
  c=mix(c,vec3(0.87,0.47,0.14),smoothstep(0.9,2.0,t));
  c=mix(c,vec3(0.96,0.70,0.32),smoothstep(1.9,3.8,t));
  vec2 q=vec2(vPos.x, abs(vPos.y));
  vec2 wq=vec2(fbm(q*vec2(0.35,0.5)), fbm(q*vec2(0.35,0.5)+5.2));
  float ph=q.x*8.0+5.0*wq.x+1.8*sin(q.y*0.9+wq.y*3.0);
  float f1=0.5+0.5*sin(ph);
  float f2=0.5+0.5*sin(ph*2.1+3.0*wq.y);
  float amp=0.35+0.65*smoothstep(0.25,0.75,fbm(vec2(q.x*0.2+3.0,q.y*0.6)));
  c*=1.0+smoothstep(0.3,2.2,e)*amp*((f1*0.65+f2*0.35)-0.5)*0.32;
  c*=1.0-0.05*vnoise(vec2(vPos.x*0.5, vPos.y*24.0));
  c*=0.62+0.48*diff;
  float spec=pow(max(dot(ns,H),0.0),90.0)*0.4;
  float sheen=0.035*exp(-pow((vPos.y-2.6-0.12*vPos.x)/1.7,2.0));
  c+=vec3(1.0,0.93,0.82)*(spec+sheen);
  return vec4(c,1.0);
}



//Na osnovu uMat gleda kako ce sve izgledati
void main(){
  vec3 L=normalize(LIGHT), H=normalize(L+vec3(0,0,1));
  if(uMat==0){
    vec2 uv=gl_FragCoord.xy/uRes;
    vec2 c=uv-vec2(0.5,0.56);
    c.x*=uRes.x/uRes.y;
    float v=exp(-dot(c,c)*1.5);
    vec3 col=mix(vec3(0.05,0.052,0.06), vec3(0.19,0.195,0.21), v);
    col+=(hash(gl_FragCoord.xy)-0.5)*0.012;
    outColor=vec4(col,1.0);
    return;
  }
  if(uMat==1){
    vec2 g;
    bool ins;
    float d=edgeDist(vPos-uP.xy,g,ins);
    float a=ins?1.0:1.0-smoothstep(0.0,uP.z,d);
    outColor=vec4(0.0,0.0,0.0,a*a*uAlpha);
    return;
  }
  if(uMat==2){ 
    vec2 p=(localP()*uLS);
    vec2 q=abs(p)-uLS+uP.x;
    float sd=length(max(q,0.0))+min(max(q.x,q.y),0.0)-uP.x;
    float a=1.0-smoothstep(-uP.y*0.5,uP.y,sd);
    outColor=vec4(0.0,0.0,0.0,a*a*uAlpha);
    return;
  }
  if(uMat==3){ 
    outColor=bodyTop();
    return;
  }

  if(uMat==4){ 
    vec2 l=localP();
    vec3 ns=toScreenN(toWorldN(pnormal(l,uP.x)));
    vec3 c=uColor*(0.58+0.48*max(dot(ns,L),0.0));
    c+=pow(max(dot(ns,H),0.0),50.0)*0.22;
    if(uP.y>0.5)
        c*=0.98+0.03*vnoise(vPos*vec2(3.0,14.0));
    outColor=vec4(c,uAlpha);
    return;
  }

  if(uMat==5) { 
    vec2 l=localP();
    vec3 ns=toScreenN(toWorldN(pnormal(l,uP.x)));
    vec3 c=env(ns);
    if(uP.x<1.5)
        c*=0.93+0.1*vnoise(vec2(l.x*3.0,l.y*80.0));
    c*=uColor;
    if(uP.y>0.5 && uP.y<1.5){ 
        float slot=step(abs(l.y),0.14)*step(abs(l.x),0.72);
        c*=1.0-0.65*slot;
    }

    if(uP.y>1.5){ 
        c*=mix(0.18,1.0,smoothstep(0.34,0.46,length(l))); 
    }

    outColor=vec4(c,uAlpha);
    return;
  }

  if(uMat==6){
    float hw=uP.y+(uP.x-vPos.x)*uP.z;
    float t=clamp(vPos.y/hw,-1.0,1.0);
    float g1=fbm(vec2(vPos.x*0.22, vPos.y*7.0));
    float g2=vnoise(vec2(vPos.x*0.05, vPos.y*2.2));
    vec3 c=mix(vec3(0.12,0.06,0.035), vec3(0.30,0.16,0.09), g1);
    c*=0.75+0.45*g2;
    c*=1.0-0.15*vnoise(vec2(vPos.x*1.5, vPos.y*60.0));
    vec3 ns=toScreenN(normalize(vec3(0.0,t*0.35,1.0)));
    c*=0.62+0.52*max(dot(ns,L),0.0);
    outColor=vec4(c,1.0);
    return;
  }
  if(uMat==7){
    float s=fbm(vPos*vec2(4.0,10.0)+uLC*3.0);
    vec3 c=vec3(0.90,0.89,0.86)*(0.80+0.32*s);
    c+=0.07*vec3(sin(s*14.0),sin(s*14.0+2.1),sin(s*14.0+4.2));
    outColor=vec4(c,1.0); return;
  }
  if(uMat==8){
    vec2 l=localP();
    vec3 ns=toScreenN(toWorldN(pnormal(l,uP.x)));
    vec3 c=uColor*(0.7+0.3*max(dot(ns,L),0.0));
    c+=vec3(exp(-pow((l.y-0.38)/0.22,2.0))*smoothstep(-1.0,0.2,l.x)*0.08)+0.03*(l.y+1.0);
    c+=pow(max(dot(ns,H),0.0),60.0)*0.3;
    c+=0.22*smoothstep(0.78,1.0,env(ns).r)*smoothstep(0.05,0.3,length(ns.xy));
    outColor=vec4(c,1.0); 
    return;
  }
  if(uMat==9){ 
    vec2 l=localP(); float r=length(l);
    if(r>1.0) discard;
    float a=atan(l.y,l.x)-uP.y;
    vec3 c;

    if(r>0.66){
      float k=(r-0.66)/0.34;
      vec3 ns=toScreenN(toWorldN(normalize(vec3(normalize(l)*k*0.9,1.0))));
      float ridge=0.5+0.5*cos(a*40.0);
      c=vec3(0.70,0.44,0.11)*(0.5+0.6*max(dot(ns,L),0.0))*(0.72+0.38*ridge);
      c+=pow(max(dot(ns,H),0.0),30.0)*0.35;
      c*=1.0-0.55*smoothstep(0.88,1.0,r);
    } else {
      vec3 ns=toScreenN(toWorldN(normalize(vec3(l*0.35,1.0))));
      c=vec3(1.0,0.80,0.42)*env(ns);
      c*=1.0-0.3*smoothstep(0.60,0.66,r);
      float ptr=step(abs(sin(a)*r),0.03)*step(0.0,cos(a))*step(0.36,r)*step(r,0.56);
      c*=1.0-0.45*ptr;
    }
    outColor=vec4(c,1.0);
    return;
  }
  if(uMat==10){ 
    vec2 l=localP();
    float h=sqrt(max(1.0-l.y*l.y,0.0));
    vec3 ns=toScreenN(toWorldN(normalize(vec3(0.0,l.y,h+0.05))));
    vec3 c=uColor*env(ns);
    if(uP.x>0.5){ 
        float along=l.x*uLS.x;
        float vis=smoothstep(2.0,4.0,uP.y/uPx);
        c*=1.0-0.35*vis*(0.5+0.5*sin(along*6.2831/uP.y));
    }
    outColor=vec4(c,uAlpha); 
    return;
  }

  if(uMat==11){ 
    outColor=vec4(uColor,uAlpha);
    return;
  }

  outColor=vec4(1.0,0.0,1.0,1.0);
}
