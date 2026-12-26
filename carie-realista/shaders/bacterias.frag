#include "comum.glsl"
// Macro do esmalte com saliva, colônia de S. mutans, açúcar e ácido. 1 unidade ~ 1 coco. Dados: gerar_bacterias.py
// Tudo com intersecção própria: relevo e película em grade de alturas, cocos em grade 2D, cristais por planos.
#define QUIQUES (gNX>0?4:3)   // cristais pedem mais refrações
#define EPS 4e-3
#define LIMITE 5.0
layout(std430,binding=0) readonly buffer B0{ uvec4 gC[]; };  // cocos, bolhas e gotas, compactados
layout(std430,binding=1) readonly buffer B1{ vec2 gCel[]; };
layout(std430,binding=2) readonly buffer B2{ int gLis[]; };
layout(std430,binding=3) readonly buffer B3{ vec4 gX[]; };   // cristais
layout(binding=8) uniform sampler2D tMicro; layout(binding=9) uniform sampler2D tAtaque; layout(binding=10) uniform sampler2D tCor;
layout(binding=11) uniform sampler2D tH; layout(binding=12) uniform sampler2D tI1; layout(binding=13) uniform sampler2D tI2; layout(binding=14) uniform sampler2D tI3;
const vec2 G0=vec2(-16,-26); const float GD=.08; const ivec2 CN=ivec2(64,82); const float CS=.5; const int NX=8;
const float YTOPO=2.75,HA=4.2;
// estado do instante, preenchido por camera()
float gTopo,gE,gF,gAc,gNivel; bool gEsp=false; vec3 gNa=vec3(0),gDa=vec3(0); int gN=0; /* segmentos do caminho */ int gNX,gL=0; /* gL: quantas sombras já traçou; depois da 1ª difusão o alcance cai */ vec3 xP[NX]; mat3 xR[NX]; vec3 xH[NX]; float xB[NX],xRaio[NX]; int gItem=-1; vec3 gNc; 
vec2 uvG(vec2 q){ return clamp(((q-G0)/GD+.5)/vec2(400,512),vec2(.002),vec2(.998)); }
float macro(vec2 q){ float z=max(-q.y-3.,0.); return -.0065*z*z+.004*q.x*q.x; }
// (esmalte, película): a película sobe com a colônia, limitada por um nível que cresce
vec2 alturas(vec2 q){ vec3 a=textureLod(tH,uvG(q),0.).rgb; float e=a.g*1.2*gE; return vec2(a.r*HA-e,smin(a.b*HA,2.+gNivel,.2)-min(e,.6)*.64)-2.+macro(q); }
// leitura sorteada: um texel no lugar de quatro, com média correta entre amostras
vec3 sorteia(sampler2D s,ivec2 g){ return texelFetch(s,g,0).rgb; }
ivec2 celG(vec2 q){ return clamp(ivec2(floor((q-G0)/GD+rnd2())),ivec2(0),ivec2(399,511)); }
ivec2 cel1k(vec2 u){ return ivec2(floor(u*1024.))&1023; }
float relevo(vec2 q){ vec2 a=texelFetch(tH,celG(q),0).rg; return a.x*HA-2.-a.y*1.2*gE+macro(q); }
vec2 dec(vec2 a){ a=a*2.-1.; return a*abs(a)*2.5; }
void prepara(float t){ gNX=t>5.5&&t<7.5?NX:0; gE=ss(6.9,8.7,t); gF=ss(4.7,6.6,t); gNivel=mix(-.02,2.3,gF); gAc=ss(6.7,8.1,t);
  for(int i=0;i<NX;i++){ vec4 a=gX[i*4],b=gX[i*4+1],c=gX[i*4+2],e=gX[i*4+3]; float s=a.w-t,f=0.,w; vec3 p=a.xyz;
    if(s>0.) { f=5.5*s+13.*s*s; w=c.w*s; } else { float u=-s; f=.22*abs(sin(u*11.))*exp(-u*8.); w=-.16*sin(u*13.)*exp(-u*7.)*sign(c.w); }
    float dis=ss(a.w+.15,b.w,t); p.y+=f; p.xz+=s>0.?c.xz*s*1.3:vec2(0); float k=1.-dis; p.y-=b.y*.8*(1.-pow(max(k,0.),.6));
    vec3 x=c.xyz; float co=cos(w),si=sin(w),oc=1.-co; mat3 Q=mat3(co+x.x*x.x*oc,x.y*x.x*oc+x.z*si,x.z*x.x*oc-x.y*si, x.x*x.y*oc-x.z*si,co+x.y*x.y*oc,x.z*x.y*oc+x.x*si, x.x*x.z*oc+x.y*si,x.y*x.z*oc-x.x*si,co+x.z*x.z*oc);
    float cy=cos(e.x),sy=sin(e.x); mat3 Y=mat3(cy,0,-sy,0,1,0,sy,0,cy); float cx=cos(e.y),sx=sin(e.y); mat3 T=mat3(1,0,0,0,cx,sx,0,-sx,cx); float cz=cos(e.z),sz=sin(e.z); mat3 Z=mat3(cz,sz,0,-sz,cz,0,0,0,1);
    xR[i]=Q*Y*T*Z; xP[i]=p; xH[i]=b.xyz*pow(max(k,1e-4),.55); xB[i]=e.w+dis*.5; xRaio[i]=(t<5.5||k<.004)?0.:length(xH[i])*1.12; } }
// cristal convexo: faces oblíquas (monoclínico) e chanfros
bool cristal(int i,vec3 o,vec3 d,float tmax,out float t,out vec3 n){ t=tmax; vec3 r=o-xP[i]; float b=dot(r,d),c=dot(r,r)-xRaio[i]*xRaio[i]; if(xRaio[i]<=0.||b*b<c||(b>0.&&c>0.)) return false;
  vec3 O=r*xR[i],D=d*xR[i],h=xH[i]; float te=-1e9,ts=1e9,t2=-1e9; vec3 ne=vec3(0),ns=vec3(0),n2=vec3(0); float q=1.-xB[i];
  vec3 P[7]=vec3[7](vec3(1,.0,.23),vec3(0,1,0),vec3(0,0,1),vec3(.75,0,-.66),vec3(.707,.707,0),vec3(0,.72,.69),vec3(.6,-.8,0)); float H[7]=float[7](h.x,h.y,h.z,(.75*h.x+.66*h.z)*q,(.707*(h.x+h.y))*(q+.06),(.72*h.y+.69*h.z)*q,(.6*h.x+.8*h.y)*(q+.03));
  for(int k=0;k<7;k++){ float a=dot(P[k],O),g=dot(P[k],D); g=abs(g)<1e-6?1e-6:g; float s=sign(g),u=(-s*H[k]-a)/g,v=(s*H[k]-a)/g; if(u>te){ t2=te; n2=ne; te=u; ne=-s*P[k]; } else if(u>t2){ t2=u; n2=-s*P[k]; } if(v<ts){ ts=v; ns=s*P[k]; } }
  if(te>ts) return false; if(te>1e-3){ t=te; n=ne+n2*.8*ss(.055,0.,te-t2); } else { t=ts; n=ns; } if(t<1e-3||t>=tmax) return false; n=normalize(xR[i]*n); return true; }
// item i da lista: esferoide alongado no eixo; nasce saindo do coco-pai. Devolve distância (ou -1)
void le(int i,out vec3 p,out float r,out vec4 ax,out int tp,out float sem){ uvec4 w=gC[i]; vec3 of=(vec3(w.z&255u,(w.z>>8)&255u,(w.z>>16)&255u)/255.*4.-2.); float nas=4.+float(w.y>>24)*.02,g=ss(0.,.6,uT-nas); tp=int(w.w>>30); sem=float(w.z>>27)/31.;
  p=vec3(float(w.x&65535u)*(32./65535.)-16.,float(w.y&1023u)*(6.4/1023.)-3.,float(w.x>>16)*(41./65535.)-26.); r=float((w.y>>16)&255u)*(.5/255.); ax=vec4(vec3(w.w&1023u,(w.w>>10)&1023u,(w.w>>20)&1023u)*(2./1023.)-1.,.75+float((w.z>>24)&7u)*(.7/7.));
  if(tp==3) ax.w=5.+(ax.w-.75)*50.; gTopo=p.y+max(of.y,0.)+r*max(ax.w,1.)*1.065; float v=(uT-nas)/(.35+sem*.9); p+=of*(1.-g); r*=g<=0.?0.:tp==1?g*(1.-ss(.9,1.,v)):mix(.12,1.,sqrt(g)); p.y-=float((w.y>>10)&63u)*.02*gE; }
float item(int i,vec3 o,vec3 d,float baixo,out bool fim){ vec3 p; float r,sem; vec4 c; int tp; le(i,p,r,c,tp,sem); if(gL==0&&tp==0){ float f=rnd(); r*=1.+.065*f*f*f; } fim=gTopo<baixo-.03; vec3 q=o-p; float k=1./c.w-1.; vec3 O=q+c.xyz*(dot(q,c.xyz)*k),D=d+c.xyz*(dot(d,c.xyz)*k); float A=dot(D,D),B=dot(O,D),C=dot(O,O)-r*r,h=B*B-A*C; if(h<0.||r<=0.) return -1.; h=sqrt(h); float t=(-B-h)/A; return t<1e-3?(-B+h)/A:t; }
vec3 normalItem(int i,vec3 x){ vec3 p; float r,sem; vec4 c; int tp; le(i,p,r,c,tp,sem); vec3 q=x-p; float k=1./c.w-1.; vec3 N=q+c.xyz*(dot(q,c.xyz)*k); return normalize(N+c.xyz*(dot(N,c.xyz)*k)); }
int tipo(int i){ return int(gC[i].w>>30); }
bool cocos(vec3 o,vec3 d,float tmax,bool sombra,out float t,out int it){ t=tmax; it=-1; vec3 inv=1./(abs(d.y)<1e-6?vec3(d.x,1e-6,d.z):d); inv.xz=1./mix(d.xz,vec2(1e-6),lessThan(abs(d.xz),vec2(1e-6)));
  float a=0.,b=tmax; vec2 l=(G0-o.xz)*inv.xz,h=(G0+vec2(CN)*CS-o.xz)*inv.xz; a=max(a,max(min(l.x,h.x),min(l.y,h.y))); b=min(b,min(max(l.x,h.x),max(l.y,h.y))); float y1=(YTOPO-o.y)*inv.y; if(d.y<0.) a=max(a,y1); else b=min(b,y1); if(a>=b) return false;
  vec2 p=(o.xz+d.xz*(a+1e-4)-G0)/CS; ivec2 c=clamp(ivec2(floor(p)),ivec2(0),CN-1),s=ivec2(d.x>0.?1:-1,d.z>0.?1:-1); vec2 dt=abs(inv.xz)*CS,tn=((vec2(c)+vec2(greaterThan(d.xz,vec2(0))))*CS+G0-o.xz)*inv.xz; float t0=a,yb=0.; int k=0,f=0; bool nova=true;
  for(int g=0;g<(sombra?(gL>2?6:28):(gL>0?14:80));g++){
    if(nova){ vec2 e=gCel[c.y*CN.x+c.x]; float t1=min(tn.x,tn.y); int m=int(e.x); f=0; k=m/64; yb=min(o.y+d.y*t0,o.y+d.y*min(t1,b)); if(yb<e.y) f=k+m%64; nova=false; }
    if(k<f){ int i=gLis[k++]; bool fim; float u=item(i,o,d,yb,fim); if(fim) k=f; if(u>1e-3&&u<t){ if(!sombra){ t=u; it=i; } else if(tipo(i)==0){ it=i; break; } } }
    if(k>=f){ float t1=min(tn.x,tn.y); if(t1>=min(t,b)) break; t0=t1; if(tn.x<tn.y){ tn.x+=dt.x; c.x+=s.x; } else { tn.y+=dt.y; c.y+=s.y; } if(any(lessThan(c,ivec2(0)))||any(greaterThanEqual(c,CN))) break; nova=true; } }
  return it>=0; }
// relevo: passo seguro pela inclinação máxima; devolve 0 esmalte, 1 película
int campo(vec3 o,vec3 d,float tmax,out float t){ t=2e-3; if(d.y<0.) t=max(t,(2.1-o.y)/d.y); float L=length(d.xz),s=0.; int r=-1; if(d.y>0.) tmax=min(tmax,(2.1-o.y)/d.y);
  for(int i=0;i<(gL>0?9:60)&&t<tmax;i++){ vec3 p=o+d*t; vec2 h=alturas(p.xz); float a=p.y-h.x,w=p.y-h.y; if(i==0) s=w>=0.?1.:-1.; float lim=1e-3+3e-4*t; if(a<lim){ r=0; break; } w*=s; if(w<lim&&i>0){ r=1; break; } t+=max(min(a/max(L-d.y,.15),max(w,0.)/max(L*.8-s*d.y,.15)),2e-3+3e-4*t); }
  return r; }
bool relevoSombra(vec3 o,vec3 d,float tmax){ if(d.y>0.) tmax=min(tmax,(.5-o.y)/d.y); float t=.02; bool r=false; for(int i=0;i<(gL>2?4:12)&&t<tmax;i++){ vec3 p=o+d*t; float a=p.y-relevo(p.xz); if(a<-.012){ r=true; break; } t+=max(a*.9,.05); } return r; }
bool intersecta(vec3 o,vec3 d,float tmax,out float t,out int id){ if(tmax>500.){ gN++; gEsp=dot(d,reflect(gDa,gNa))>.94; } id=-1; t=tmax; float u; int c=campo(o,d,tmax,u); if(c>=0&&u<t){ t=u; id=c; } vec3 n; int k; if(cocos(o,d,t,false,u,k)){ t=u; gItem=k; gNc=normalItem(k,o+d*u); id=2+tipo(k); }
  for(int i=0;i<gNX;i++) if(cristal(i,o,d,t,u,n)){ t=u; id=6; gItem=i; gNc=n; } return id>=0; }
bool livre(vec3 o,vec3 d,float tmax){ gL++; float u; int k; vec3 n; if(relevoSombra(o,d,tmax)) return false; if(cocos(o,d,tmax,true,u,k)) return false; for(int i=0;i<gNX;i++) if(cristal(i,o,d,tmax,u,n)&&rnd()<.35) return false; return true; }
Mat material(vec3 p,vec3 d,int id){ Mat m=matPadrao(vec3(0,1,0)); ivec2 g=celG(p.xz); vec3 h=texelFetch(tH,g,0).rgb,i1=texelFetch(tI1,g,0).rgb,i2=texelFetch(tI2,g,0).rgb,i3=texelFetch(tI3,g,0).rgb,k=texelFetch(tCor,cel1k(p.xz/19.),0).rgb;
  float ero=h.g*1.2; vec2 gE2=dec(i2.rg)*gE; vec2 inc=id==0?dec(i1.rg)-gE2:dec(i3.rg)*ss(.1,-.1,h.b*HA-2.-gNivel)-(ero*gE<.6?.64:0.)*gE2; vec3 n=normalize(vec3(-inc.x,1,-inc.y)); float ac=ss(1.-gAc,1.3-gAc,i3.b+.02)*(.6+.8*k.r)*step(.001,gAc);
  if(id==0){ float at=clamp(i2.b*gE*1.25,0.,1.),cv=clamp(ero-.35,0.,1.)*1.6*gE; vec3 a=texelFetch(tMicro,cel1k(p.xz/8.),0).rgb,q=texelFetch(tAtaque,cel1k(p.xz/8.),0).rgb; vec2 s=(a.rg-.5)*3.2*(1.-at)+(q.rg-.5)*2.6*at; m.n=normalize(n-vec3(s.x,0,s.y)*n.y);
    vec3 sadio=mix(vec3(.80,.70,.53),vec3(.87,.80,.68),k.r)*mix(.80,1.06,k.g)*mix(vec3(.60,.52,.42),vec3(1.05),ss(.44,.66,h.r*1.2))*mix(.55,1.18,a.b)*clamp(1.-inc.y*.45,.6,1.1); vec3 giz=mix(vec3(.84,.81,.74),vec3(.95,.94,.90),q.b)*mix(.55,1.05,ss(.25,.75,q.b)); giz=mix(giz,vec3(.60,.53,.42),clamp(cv*(1.2-q.b),0.,.85));
    m.cor=mix(sadio*vec3(.80,.82,.86),giz,at)*mix(vec3(1),vec3(1.,.86,.52),clamp(ac*.6*ss(.05,.45,ero*gE+.12),0.,.8)); m.rug=mix(mix(.30,.5,k.b),.9,at); m.sss=mix(.6,.35,at); m.sssD=mix(vec3(.17,.12,.07),vec3(.07,.05,.03),at); m.molhado=mix(1.,.4,at); }
  else if(id==1){ float col=i1.b*gF; m.n=n; m.ior=1.34; m.rug=mix(.03,.10,col);  m.absor=mix(vec3(.05,.045,.10),vec3(.07,.20,.95),ac); m.trans=1.-.07*col; m.cor=mix(vec3(.80,.78,.60),vec3(.82,.73,.50),ac); m.sss=1.; m.sssD=vec3(.25,.22,.15); }
  else if(id==2){ vec3 c,l; float r0,se; vec4 ax; int tp; le(gItem,c,r0,ax,tp,se); l=p-c; vec3 q=texelFetch(tCor,cel1k(l.xy*.19+l.zx*.13+se*7.),0).rgb,r=texelFetch(tCor,cel1k((l.xz+l.yy*vec2(.7,-.6))*.33+se*5.),0).rgb,z=texelFetch(tCor,cel1k((l.xy+l.zz*vec2(.6,-.8))*.42+se*3.),0).rgb;
    float s2=fract(se*7.3),eixo=dot(l,ax.xyz)/(r0*ax.w),anel=ax.w>1.12?exp(-eixo*eixo*95.)*.75:0.,caps=ss(1.008,1.04,length(l-ax.xyz*dot(l,ax.xyz)*(1.-1./ax.w))/r0);
    vec3 N=normalize(gNc+(vec3(r.r,q.b,r.g)-.5)*vec3(.42)+(vec3(q.r,r.r,q.g)-.5)*.5-ax.xyz*sign(eixo)*anel*.55); float fr=1.-abs(dot(N,d)); if(dot(d,gNc)<0.) N=normalize(N-d*max(.3-dot(N,-d),0.)); m.n=N;
    vec3 tom=mix(vec3(.57,.56,.24),vec3(.83,.79,.52),clamp(se*.95-.05+(q.r-.5)*1.2,0.,1.)); float den=ss(.35,.75,z.r*.6+q.g*.4)*(1.-fr);   // miolo mais denso, borda clara
    m.cor=tom*mix(vec3(1.05),vec3(.70,.62,.44),den*.75)*mix(1.,.72,anel)*mix(.82,1.08,z.b); m.cor=mix(m.cor,vec3(.86,.84,.68),caps*.8);
    m.rug=mix(.24,.44,s2)+(z.b-.5)*.12+caps*.25; m.sss=1.; m.sssD=vec3(.30,.24,.12); m.molhado=mix(.55,1.,s2)*(1.-.6*caps); m.trans=clamp(.20+.75*fr*fr+caps*.35,0.,.80); m.ior=1.06; m.absor=mix(vec3(.26,.40,.80),vec3(.05),caps); }
  else if(id==5){ m.n=gNc; m.cor=vec3(.93,.92,.85); m.trans=.72; m.ior=1.08; m.rug=.28; m.sss=0.; m.molhado=.7; m.absor=vec3(.2); }
  else if(id==3){ m.n=gNc; m.trans=.8; m.ior=1.13; m.rug=.03; m.cor=vec3(.9,.84,.7); m.emis=vec3(.03,.028,.024); }
  else if(id==4){ m.n=gNc; m.trans=1.; m.ior=1.33; m.rug=.03; m.absor=vec3(.02); }
  else { vec3 l=(p-xP[gItem])*xR[gItem]; vec3 q=texelFetch(tMicro,cel1k((l.xy+l.zz*vec2(.7,.4))/7.),0).rgb; m.n=normalize(gNc+xR[gItem]*vec3(q.r-.5,q.g-.5,0)*.35); m.trans=.985; m.cor=vec3(.95); m.sss=0.; m.ior=1.4; m.rug=.03+.10*q.b*q.b; m.absor=vec3(.01,.012,.02); }
  if(gN>=QUIQUES&&m.trans>0.){ m.trans=0.; m.sss=0.; m.rug=.6; m.emis=m.cor*.10; if(id==1){ m.cor=mix(vec3(.62,.54,.40),vec3(.62,.53,.33),ac); m.emis=m.cor*.16; } }   // último segmento: vira difuso para o caminho não morrer no preto
  gNa=m.n; gDa=d; return m; }
Camera camera(float t){ prepara(uT); float a=ss(4.3,6.0,t),b=ss(7.0,9.5,t); vec3 al=mix(mix(vec3(-3.3,.0,4.2),vec3(-.4,.35,.5),a),vec3(-.7,-.3,4.0),b); float dist=mix(mix(9.,19.5,a),8.4,b),az=mix(-.42,.16,ss(4.,9.6,t)),el=mix(mix(.62,.60,a),.80,b); vec3 o=al+dist*vec3(sin(az)*cos(el),sin(el),cos(az)*cos(el)); o+=.03*vec3(sin(t*1.7),sin(t*2.3+1.),0); return Camera(o,al,33.,mix(mix(.12,.15,a),.075,b),dist*mix(.985,1.,b),0.); }
int nLuzes(){ return 2; }
Luz luz(int i){ return i==0?luzPara(vec3(-13,7.6,-4),vec3(-.5,0,1),vec2(2.3,1.5),vec3(205,172,132)):luzPara(vec3(11,5.5,-12),vec3(0,.5,0),vec2(3.2,1.2),vec3(72,100,128)); }
// janela: reflexo do softbox de trás, visto só por raios especulares (gEsp), quebra-se no relevo molhado
vec3 ambiente(vec3 d){ vec3 c=mix(vec3(.010,.030,.032),vec3(.035,.085,.090),ss(-.3,.35,d.y)); vec2 j=abs(vec2(d.x+.12,d.y-.72)); float w=ss(.30,.25,j.x)*ss(.15,.12,j.y)*step(d.z,0.); return c+vec3(.06,.066,.075)*ss(.35,1.,dot(d,normalize(vec3(-.1,.9,.45))))+(gEsp&&gN>1?vec3(17.,16.2,15.)*w:vec3(0)); }
vec4 ancora(int i){ prepara(uT); // no modo âncora camera() só roda depois
  if(i==0){ vec3 c; float r,se; vec4 ax; int tp; le(16,c,r,ax,tp,se); return vec4(c+vec3(0,r*.5,0),uT<8.2?1.:0.); } // índice de um coco sempre à vista
  if(i==1) return vec4(xP[0],uT>5.75&&xRaio[0]>.45?1.:0.);
  if(i==2){ vec2 q=mix(vec2(-.5,1.9),vec2(-.7,4.1),ss(7.3,8.9,uT)); return vec4(q.x,alturas(q).y,q.y,uT>6.9?1.:0.); } return vec4(0); }
#include "integrador.glsl"
