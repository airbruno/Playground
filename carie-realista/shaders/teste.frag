#include "comum.glsl"
bool opaco(int id){ return id!=2; }
#define CAIXA_MIN vec3(-4,-1.1,-4)
#define CAIXA_MAX vec3(4,2,4)
vec2 mapa(vec3 p){ vec2 r=vec2(p.y+1.,0); float a=length(p-vec3(-1.05,0,0))-1.; if(a<r.x) r=vec2(a,1); a=length(p-vec3(1.05,0,0))-1.; if(a<r.x) r=vec2(a,2); a=length(p-vec3(0,-.6,1.2))-.4; if(a<r.x) r=vec2(a,3); return r; }
#include "marcha.glsl"
Mat material(vec3 p,vec3 d,int id){ Mat m=matPadrao(normalSdf(p,1e-3)); if(id==1){ m.cor=vec3(.80,.45,.36); m.rug=.45; m.sss=1.; m.sssD=vec3(.16,.05,.025); m.molhado=1.; } if(id==2){ m.trans=1.; m.rug=.03; m.ior=1.4; m.absor=vec3(.1,.3,.5); } if(id==3){ m.metal=1.; m.cor=vec3(.9); m.rug=.2; } return m; }
Camera camera(float t){ return Camera(vec3(0,.8,6),vec3(0,-.1,0),45.,.04,5.,0.); }
int nLuzes(){ return 2; } Luz luz(int i){ return i==0?luzPara(vec3(-3,4,3),vec3(0),vec2(1.1),vec3(30,27,24)):luzPara(vec3(4,2,-3),vec3(0),vec2(1.2,1),vec3(12,16,24)); }
vec3 ambiente(vec3 d){ return vec3(.05,.06,.08); }
vec4 ancora(int i){ return vec4(-1.05,1,0,1); }
#include "integrador.glsl"
