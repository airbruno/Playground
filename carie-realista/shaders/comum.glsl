#version 450
// Base comum: rastreamento de caminhos em fragment shader. Cada cena inclui este arquivo, define
// as funções marcadas CENA e depois inclui integrador.glsl. Unidade livre por cena.
layout(location=0) out vec4 oCor;     // radiância (sem albedo do 1º acerto em .a = 1)
layout(location=1) out vec4 oAlb;     // albedo do primeiro acerto, para o filtro
layout(location=2) out vec4 oNorm;    // normal.xyz, distância
uniform vec2 uRes; uniform float uT;  // uT já vem com a variação do obturador (borrão de movimento)
uniform int uAmostra, uQuadro, uModo; // uModo 0 = imagem, 1 = projeta âncoras das etiquetas
const float PI=3.14159265;

// ---------- aleatório ----------
uint gS; uint pcg(uint v){ v=v*747796405u+2891336453u; v=((v>>((v>>28u)+4u))^v)*277803737u; return (v>>22u)^v; }
float rnd(){ gS=pcg(gS); return float(gS)*2.3283064e-10; } vec2 rnd2(){ return vec2(rnd(),rnd()); }
float h11(float p){ p=fract(p*.1031); p*=p+33.33; p*=p+p; return fract(p); }
float h13(vec3 p){ p=fract(p*.1031); p+=dot(p,p.zyx+31.32); return fract((p.x+p.y)*p.z); }
vec3 h33(vec3 p){ p=fract(p*vec3(.1031,.1030,.0973)); p+=dot(p,p.yxz+33.33); return fract((p.xxy+p.yxx)*p.zyx); }
float ruido(vec3 x){ vec3 i=floor(x),f=fract(x); f=f*f*f*(f*(f*6.-15.)+10.); return mix(mix(mix(h13(i),h13(i+vec3(1,0,0)),f.x),mix(h13(i+vec3(0,1,0)),h13(i+vec3(1,1,0)),f.x),f.y),mix(mix(h13(i+vec3(0,0,1)),h13(i+vec3(1,0,1)),f.x),mix(h13(i+vec3(0,1,1)),h13(i+vec3(1,1,1)),f.x),f.y),f.z); }
float fbm(vec3 p,int o){ float a=.5,s=0.; for(int i=0;i<o;i++){ s+=a*ruido(p); p=p*2.03+7.1; a*=.5; } return s; }
vec2 voronoi(vec3 x){ vec3 i=floor(x),f=fract(x); float a=9.,b=9.; for(int z=-1;z<2;z++) for(int y=-1;y<2;y++) for(int k=-1;k<2;k++){ vec3 g=vec3(k,y,z),r=g+h33(i+g)-f; float d=dot(r,r); if(d<a){ b=a; a=d; } else if(d<b) b=d; } return sqrt(vec2(a,b)); } // F1,F2

// ---------- SDF ----------
float smin(float a,float b,float k){ float h=max(k-abs(a-b),0.)/k; return min(a,b)-h*h*k*.25; }
float smax(float a,float b,float k){ return -smin(-a,-b,k); }
float sdElips(vec3 p,vec3 r){ float a=length(p/r),b=length(p/(r*r)); return a*(a-1.)/max(b,1e-6); }
float sdCaixa(vec3 p,vec3 b,float r){ vec3 q=abs(p)-b+r; return length(max(q,0.))+min(max(q.x,max(q.y,q.z)),0.)-r; }
float sdTubo(vec3 p,vec3 a,vec3 b,float r1,float r2){ vec3 d=b-a; float u=clamp(dot(p-a,d)/dot(d,d),0.,1.); return length(p-a-d*u)-mix(r1,r2,u); }
mat2 rot(float a){ float c=cos(a),s=sin(a); return mat2(c,-s,s,c); }
float ss(float a,float b,float x){ return smoothstep(a,b,x); }

// ---------- material e acerto ----------
struct Mat { vec3 cor;       // albedo difuso (ou cor do metal)
  float rug, metal;          // rugosidade GGX 0.03..1; metal 0/1
  float sss; vec3 sssD;      // peso 0..1 da difusão sob a superfície; alcance médio RGB em unidades da cena
  float molhado;             // 0..1 filme de saliva: camada lisa com IOR 1.33 por cima
  float trans; vec3 absor;   // >0: vidro/água/esmalte fino que refrata (peso), com absorção por unidade
  float ior; vec3 emis; vec3 n; };
Mat matPadrao(vec3 n){ return Mat(vec3(.6),.5,0.,0.,vec3(0),0.,0.,vec3(0),1.45,vec3(0),n); }
struct Luz { vec3 c,u,v; vec3 e; }; // retângulo: centro, meias arestas; emite para cross(u,v); e = radiância
// softbox em c, virada para alvo, com meias larguras tam e radiância e
Luz luzPara(vec3 c,vec3 alvo,vec2 tam,vec3 e){ vec3 n=normalize(alvo-c),a=normalize(cross(abs(n.y)>.95?vec3(1,0,0):vec3(0,1,0),n)); return Luz(c,a*tam.x,cross(n,a)*tam.y,e); }
struct Camera { vec3 o,alvo; float fov; float abertura; float foco; float rolagem; }; // fov vertical em graus; abertura = raio da lente; foco = distância

// CENA: declarar e implementar (exatamente estas assinaturas)
bool intersecta(vec3 o,vec3 d,float tmax,out float t,out int id); // t e id do objeto
Mat  material(vec3 p,vec3 d,int id);                               // com normal já com relevo, apontando para fora
bool livre(vec3 o,vec3 d,float tmax);                              // sombra: true se não há oclusor OPACO
Camera camera(float t);
int  nLuzes(); Luz luz(int i);
vec3 ambiente(vec3 d);                                             // radiância do estúdio/fundo por direção
vec4 ancora(int i);                                                // ponto 3D da etiqueta i (w=1 visível)
