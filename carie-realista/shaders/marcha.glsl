// Intersecção por marcha de esferas para cenas em SDF. A cena define antes: vec2 mapa(vec3 p) -> (distância, id)
// e, se quiser, LIMITES (caixa que contém tudo) e PASSO (0..1).
#ifndef PASSO
#define PASSO .85
#endif
#ifndef PASSOS
#define PASSOS 110
#endif
#ifndef CAIXA_MIN
#define CAIXA_MIN vec3(-20)
#define CAIXA_MAX vec3(20)
#endif
bool caixa(vec3 o,vec3 d,out float a,out float b){ vec3 i=1./d,x=(CAIXA_MIN-o)*i,y=(CAIXA_MAX-o)*i,l=min(x,y),h=max(x,y); a=max(max(l.x,l.y),max(l.z,0.)); b=min(h.x,min(h.y,h.z)); return b>a; }
bool intersecta(vec3 o,vec3 d,float tmax,out float t,out int id){ float a,b; t=tmax; id=-1; if(!caixa(o,d,a,b)) return false; b=min(b,tmax); float s=sign(mapa(o+d*(a+1e-4)).x); t=a; for(int i=0;i<PASSOS&&t<b;i++){ vec2 q=mapa(o+d*t); float r=q.x*s; if(r<2e-4*(1.+t)){ if(i>0||r<=0.){ id=int(q.y+.5); return true; } r=1e-3; } t+=max(r*PASSO,2e-4); } return false; }
bool livre(vec3 o,vec3 d,float tmax){ float a,b; if(!caixa(o,d,a,b)) return true; b=min(b,tmax); float t=max(a,2e-3); for(int i=0;i<64&&t<b;i++){ vec2 q=mapa(o+d*t); if(q.x<1e-4) return opaco(int(q.y+.5))==false; t+=max(q.x*PASSO,2e-3); } return true; }
vec3 normalSdf(vec3 p,float e){ vec2 k=vec2(1,-1); return normalize(k.xyy*mapa(p+k.xyy*e).x+k.yyx*mapa(p+k.yyx*e).x+k.yxy*mapa(p+k.yxy*e).x+k.xxx*mapa(p+k.xxx*e).x); }
