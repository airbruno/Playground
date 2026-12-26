// Molar inferior em corte (t 9,1 a 27,4): lesão, dor e tratamento. 1 unidade ~ 5,5 mm; plano de corte z = 0, peça em z < 0.
#include "comum.glsl"
#define QUIQUES 4
#define LIMITE 8.0
#define EPS 2e-3
const float ZC=-.28,PASSOX=2.05; // centro da coroa em z; distância entre dentes vizinhos
// ---------- estado no tempo ----------
float gSh; bool gPrim=false,gVeu=false; vec3 gVc=vec3(0),gVt=vec3(1); // casca translúcida: distância, raio de câmera, véu (cor e transmissão)
float gE,gC,gP,gR,gW,gD,gBat,gCura,gCv; bool gX,gTrat,gInst; vec3 gPb,gPs,gPl; int gQual;
vec3 k3(float t,vec4 a,vec4 b){ return mix(a.xyz,b.xyz,ss(a.w,b.w,t)); }
void prepara(float t){
  gW=ss(9.0,9.9,t); gE=ss(9.5,12.6,t); gC=ss(13.3,16.6,t); gP=ss(23.4,24.8,t); gR=ss(25.4,26.5,t); gTrat=t>23.3;
  gD=ss(16.9,18.2,t)*(1.-ss(22.8,24.6,t)); gBat=pow(.5+.5*sin(t*2.*PI*2.4),3.); gCura=ss(26.70,26.76,t); gCv=ss(23.35,23.6,t)*(1.-ss(24.7,24.95,t));
  float x=ss(20.6,21.1,t)*(1.-ss(22.2,22.7,t)); gPrim=true; gVeu=false; gX=fract(float(uAmostra)*.61803+.31)<x; gQual=0;
  if(t>22.85&&t<25.4){ gQual=1; gPb=t<23.4?k3(t,vec4(.7,3.9,.1,22.9),vec4(0,1.0,0,23.4)):t<24.85?k3(t,vec4(0,.98,0,23.4),vec4(0,.60,0,24.5)):k3(t,vec4(0,.60,0,24.85),vec4(1.,4.2,.2,25.35)); gPb.x+=.2*sin(t*9.)*gCv; gPb.z+=.03+.05*cos(t*9.)*gCv; }
  else if(t>25.0&&t<26.85){ gQual=2; gPs=t<25.4?k3(t,vec4(.9,3.8,.1,25.0),vec4(0,.62,-.05,25.4)):t<26.5?k3(t,vec4(0,.62,-.05,25.4),vec4(0,1.12,-.05,26.45)):k3(t,vec4(0,1.12,-.05,26.5),vec4(1.3,3.8,.2,26.85)); gPs.x+=.13*sin(t*10.)*ss(25.4,25.5,t)*(1.-ss(26.3,26.5,t)); }
  if(t>26.5){ gQual=gQual==2&&t<26.62?2:3; gPl=k3(t,vec4(-1.3,3.9,.1,26.5),vec4(-.02,1.52,-.05,26.72)); }
  gInst=gQual>0; }
// ---------- anatomia ----------
float cusp(vec2 q,vec2 c,float h){ q-=c; return h-.72*sqrt(dot(q,q)+.018); }
float oclusal(float x,float z,float k){ vec2 q=vec2(x,z-ZC); float h=cusp(q,vec2(-.50,.40),1.36); h=smax(h,cusp(q,vec2(.47,.42),1.33),k); h=smax(h,cusp(q,vec2(-.48,-.46),1.36),k); h=smax(h,cusp(q,vec2(.46,-.44),1.34),k); h=smax(h,cusp(q,vec2(.86,-.02),1.16),k); return h; }
float perfil(float y){ return mix(.76,1.,ss(-.25,.50,y))-.20*ss(.55,1.35,y); }
float eixo(float s,float y){ float u=clamp(-y/2.1,0.,1.2); return s*(.40+.27*u-.24*u*u*u); }
float lado(vec3 p){ vec2 q=vec2(p.x/1.015,(p.z-ZC)/.95); q*=q; return (sqrt(sqrt(dot(q,q)+.0006))-perfil(p.y))*.92; }
float raizes(vec3 p){ float s=p.x<0.?-1.:1.; float u=clamp((.1-p.y)/2.2,0.,1.); vec2 q=vec2(p.x-eixo(s,p.y),(p.z+.17)*.62); float d=(length(q)-mix(.37,.13,u*u*.4+u*.6))*.93; return smax(d,-p.y-2.08,.22); }
vec2 mn(vec2 a,vec2 b){ return a.x<b.x?a:b; }
// d < 0 dentro do dente (posição local, sem lesão)
float dente(vec3 p){ if(p.y<-.62) return raizes(p); float c=lado(p); c=smax(c,(p.y-oclusal(p.x,p.z,.05))*.80,.13); if(p.y>.45) return c; c=smax(c,-(p.y+.34)+.10*cos(p.x*3.),.30); return smin(c,raizes(p)+.25*ss(.1,.45,p.y),.20); }
// d < 0 dentro da dentina (coroa)
float juncao(vec3 p){ float e=.215*ss(-.12,.62,p.y); float a=lado(p)+e*1.02; float b=(p.y-oclusal(p.x,p.z,.22)+.245)*.8; return smax(a,b,.16); }
float polpa(vec3 p){ p.xy+=.05*(vec2(ruido(p*4.5+2.),ruido(p*4.5+11.))-.5); float s=p.x<0.?-1.:1.; float w=1.+.12*gD+.09*gD*gBat; float d=sdElips(p-vec3(0,.13,-.12),vec3(.45,.20,.36)*w); d=smin(d,sdTubo(p,vec3(s*.30,.2,-.07),vec3(s*.40,.57,-.05),.13*w,.035),.16); float u=clamp(-p.y/2.1,0.,1.); d=smin(d,smax((length(vec2(p.x-eixo(s,p.y),(p.z+.04)*.7))-mix(.115,.032,u)*w),max(-p.y-2.06,p.y-.1),.03),.10); return d; }
float gengivaH(float x,float z){ float a=abs(x); float i=ss(.55,1.02,a); return mix(.0,.40,i*i)+.10*ss(-.9,-1.3,z)*(1.-i); }
float gengiva(vec3 p,float dt){ float a=p.y-gengivaH(p.x,p.z)+.30*pow(max(0.,-p.z-1.05),2.); a=smax(a,-(dt-.012),.085); return smax(a,-p.z-1.75,.45)*.85; }
// ---------- lesão e tratamento (só no dente central) ----------
float buraco(vec3 p){ float r=9.; if(gE<.01) return r; float n=ruido(p*9.)-.5,n2=ruido(p*23.+3.)-.5; r=sdTubo(p,vec3(.0,1.08,0),vec3(.01,1.0-.14*ss(0.,.3,gE)-.11*gE,-.10),.17*pow(gE,.55)+.02*gC,.075*gE+.05*gC)+.05*n*gE; if(gC>.01) r=smin(r,sdElips(p-vec3(.01,.70-.05*gC,-.12),vec3(.40,.215,.40)*gC+.01),.07); return r+(.085*n+.045*n2)*max(gC,.35*gE); }
float preparo(vec3 p){ if(gP<.01) return 9.; p-=vec3(.01,.83+.30*(1.-gP),-.03); p.x*=1.+.25*p.y; return sdCaixa(p,vec3(.15+.215*gP,.35,.14+.17*gP),.15)+.035*(ruido(p*6.+2.)-.5)+.008*ruido(p*25.); }
float nivel(vec3 p){ return mix(.44,1.30,gR)+.035*sin(p.x*9.+gR*9.)+.03*cos(p.z*11.); }
float aberto(vec3 p){ if(abs(p.x)>.75||p.y<.25) return .1+max(abs(p.x)-.75,.25-p.y); float a=buraco(p); if(gTrat){ a=min(a*mix(1.,1.,gP)+.25*gP*gP,preparo(p)); if(gR>0.) a=smax(a,nivel(p)-p.y,.04); if(gR>.995) a=9.; } return a; }
vec3 local(vec3 p,out bool c){ float i=round(p.x/PASSOX); c=abs(i)<.5; p.x-=i*PASSOX; if(!c) p.x=-p.x; return p; }
// peça inteira sem o plano de corte; id 2 dente, 3 gengiva
float CRISTA(vec3 p){ return -.44-.10*cos(p.x*6.129)+.13*(ruido(p*4.)-.5)+.05*(ruido(p*17.)-.5); }
float poros(vec3 P,float dt,float y){ vec3 q=P*vec3(5.2,4.5,1.6)+1.1*vec3(ruido(P*4.),ruido(P*3.+4.),ruido(P*3.5+9.)); vec2 v=voronoi(q); return (v.y-v.x-.06-.22*ruido(P*2.3+3.)-1.3*ss(.20,.06,dt)-1.3*ss(-.62,-.50,y))*.13; } // >0 dentro do poro
float gDt; bool gCen; vec3 gLoc; // repassados a cena()
vec2 corpo(vec3 P){ bool c; vec3 p=local(P,c); float d=dente(p); gDt=d; gCen=c; gLoc=p; if(d>.35&&p.y>.6) return vec2(d*.9,2); float g=gengiva(p,d); if(c&&p.y>.2) d=smax(d,-aberto(p),.025); bool xc=gX&&c; vec2 r=d<g&&!xc?vec2(d,2):vec2(g,3);
  if(P.z>-.30&&r.x<.02&&P.y<.75){ if(d<g){ if(xc) return r; float w=polpa(p); if(w<.03){ r.x=max(r.x,-w); float b=.016+.035*w/.1+.022*(ruido(p*vec3(17,9,9))-.5); r=mn(r,vec2(max(w+.006,(p.z+b)*.8),10)); } } else if(p.y<-.5&&d>.06){ float w=poros(P,d,p.y); if(w>-.03&&P.z>-.16){ r=vec2(max(r.x,min(w,P.z+.10+.05*ruido(P*7.))),13); } } else if(d<.05&&p.y<-.05) r.x=max(r.x,min(min(d-.006,.045-d),P.z+.018)); }
  return r; }
// dente diafanizado: casca + polpa + cárie sólidas
vec2 cena(vec3 p,bool casca){ gSh=9.; vec2 r=corpo(p); if(!gX) return r; bool c=gCen; vec3 q=gLoc; float d=gDt; if(p.z>r.x) r=vec2(p.z,1); if(!c) return r;
  gSh=d; if(d>.12) return r;
  float o=q.y>.2?aberto(q):9.; float e=smax(d,-o,.025); gSh=e;
  float w=q.y<.8&&d<.0?polpa(q)*.85:9.; if(w<r.x) r=vec2(w,10);
  if(q.y>.25){ float k=max(max(o-.075,d+.02),-(o-.006)); if(k<r.x) r=vec2(k*.8,11); } return r; }
// ---------- instrumentos ----------
float cil(vec3 p,vec3 a,vec3 b,float r,float f){ vec3 d=b-a; float l=length(d); d/=l; float h=dot(p-a,d); vec2 q=vec2(length(p-a-d*h)-r,abs(h-l*.5)-l*.5)+f; return min(max(q.x,q.y),0.)+length(max(q,0.))-f; }
vec2 inst(vec3 P){ vec2 r=vec2(9,0);
  if(gQual==1){ vec3 p=P-gPb; float q=length(p.xz); float b=sdTubo(p,vec3(0,.10,0),vec3(0,.46,0),.105,.075); if(b<.05&&b>-.05){ b+=.012*(voronoi(p*26.+vec3(0,floor(uT*600.)*.37,0)).x-.5); } r=vec2(b*.8,4); r=mn(r,vec2(cil(p,vec3(0,.4,0),vec3(0,1.5,0),.062,.01),5)); 
    if(p.y>.9){ float h=cil(p,vec3(0,1.28,0),vec3(0,2.55,0),.62,.10); h=max(h,-cil(p,vec3(0,1.2,0),vec3(0,1.36,0),.17,.01)); h=min(h,cil(p,vec3(0,1.30,0),vec3(0,1.40,0),.30,.03)); vec3 a=vec3(.25,1.95,-.1),e=vec3(4.6,3.4,-.9); h=smin(h,sdTubo(p,a,e,.40,.52),.20); r=mn(r,vec2(h,6)); }
    if(gCv>.1){ for(int i=0;i<3;i++){ float a=2.1*float(i)+.6; vec3 s=vec3(cos(a)*.42,1.30,sin(a)*.42),e=vec3(cos(a)*.05,.12,sin(a)*.05); float j=sdTubo(p,s,e,.010,.016)-.04*(ruido(vec3(p.y*11.+uT*90.,float(i)*7.,0))-.42); r=mn(r,vec2(j*.8,9)); } } }
  if(gQual==2){ vec3 p=P-gPs; float a=min(sdTubo(p,vec3(0),vec3(.12,.55,0),.062,.062),sdTubo(p,vec3(.12,.55,0),vec3(.46,1.05,0),.062,.075)); a=max(a,-sdTubo(p,vec3(0,-.1,0),vec3(.02,.1,0),.042,.042)); r=vec2(a,5); vec3 u=normalize(vec3(.62,.78,.04)),o=vec3(.42,1.0,0); float h=min(cil(p,o,o+u*.42,.17,.05),cil(p,o+u*.36,o+u*.62,.27,.03)); h-=.012*ss(.0,.6,sin(atan(p.z,p.x-p.y*.8)*14.)); r=mn(r,vec2(h*.8,7)); r=mn(r,vec2(cil(p,o+u*.6,o+u*4.,.40,.05),8)); r=mn(r,vec2(length(p*vec3(1,1.2,1))-.075,14)); }
  if(gQual==3){ vec3 p=P-gPl; vec3 u=normalize(vec3(-.10,1,.05)); r=vec2(cil(p,vec3(0),u*.16,.50,.03),15); float g=smin(cil(p,u*.02,u*.9,.52,.03),sdTubo(p,u*.9,vec3(-.75,2.2,-.1),.50,.56),.1); g=smin(g,sdTubo(p,vec3(-.75,2.2,-.1),vec3(-3.,3.6,-.3),.56,.6),.1); g=max(g,-cil(p,-u*.1,u*.05,.47,.0)); r=mn(r,vec2(g,8)); }
  return r; }
float campo(vec3 p,int k){ if(k==1) return inst(p).x; if(k==0) return corpo(p).x; p.x-=0.; if(k==2) return polpa(p); float d=dente(p),o=p.y>.25?aberto(p):9.; if(k==4) return smax(d,-o,.025); return max(max(o-.075,d+.02),-(o-.006)); }
vec3 nrm(vec3 p,float e,int k){ vec3 n=vec3(0); for(int i=0;i<4;i++){ vec3 s=vec3(i==0||i==3?1:-1,i==1||i==3?1:-1,i==2||i==3?1:-1); s=i==0?vec3(1,-1,-1):i==1?vec3(-1,-1,1):i==2?vec3(-1,1,-1):vec3(1); n+=s*campo(p+s*e,k); } return normalize(n+1e-7); }
// gotas d'água: esferas analíticas
const int NG=22; vec4 gota(int i){ float u=uT*(2.6+h11(float(i)*3.1))+h11(float(i)*7.7),n=floor(u); u-=n; float a=6.283*h11(float(i)*1.7+n*.37),v=.5+.9*h11(float(i)*2.3+n*.71); return vec4(gPb.x+cos(a)*v*u,max(.75,gPb.y+.25)+(1.5*h11(n+float(i))+.5)*u-1.7*u*u,gPb.z+.12+sin(a)*v*u*.8,(.012+.032*pow(h11(float(i)*5.3+n),3.))*gCv); }
bool caixa(vec3 o,vec3 d,vec3 mi,vec3 ma,out float a,out float b){ vec3 i=1./d,x=(mi-o)*i,y=(ma-o)*i,l=min(x,y),h=max(x,y); a=max(max(l.x,l.y),max(l.z,0.)); b=min(h.x,min(h.y,h.z)); return b>a; }
bool caixaInst(vec3 o,vec3 d,out float a,out float b){ return gQual==1?caixa(o,d,gPb+vec3(-.75,-.1,-1.6),gPb+vec3(4.5,4.,.75),a,b):gQual==2?caixa(o,d,gPs+vec3(-.3,-.15,-.5),gPs+vec3(3.4,4.5,.65),a,b):caixa(o,d,gPl+vec3(-3.4,-.1,-1.),gPl+vec3(.65,4.,.7),a,b); }
void veu(vec3 p,vec3 d,float l){ vec3 n=nrm(p,.005,4); float c=clamp(-dot(n,d),0.,1.),f=1.-c,r=ss(.25,-.35,p.y); vec3 K=normalize(vec3(-3.1,3.7,2.5)-p),R=normalize(vec3(3.6,4.7,-4.2)-p),h=reflect(d,n); f=f*f*f;
  gVeu=true; gVt=exp(-mix(vec3(.10,.17,.32),vec3(.14,.30,.62),r)*l)*(1.-.75*f); gVc=mix(vec3(1.,.90,.70),vec3(1.,.74,.44),r)*(.042+.10*max(dot(n,K),0.)+.50*f*(.35+.65*max(n.y+.3,0.)))+vec3(1.9,1.75,1.55)*ss(.965,.985,dot(h,K))+vec3(.7,.95,1.2)*ss(.95,.985,dot(h,R)); }
bool intersecta(vec3 o,vec3 d,float tmax,out float t,out int id){ t=tmax; id=-1; float a,b;
  { float s=0.,zm=gX?.72:.0005; bool vai=true,face=false; if(!gX&&o.z>0.){ vai=d.z<0.; s=vai?-o.z/d.z:0.; face=true; }
    if(vai&&s<t&&caixa(o,d,vec3(-3.6,-5.0,-1.9),vec3(3.6,1.45,zm),a,b)){ s=max(s,a); face=(face||a>0.)&&!gX&&s>a-1e-4; b=min(b,t); int N=gX?56:48; bool pr=gX&&gPrim; float se=-1.,es=9.; for(int i=0;i<N&&s<b;i++){ vec2 q=cena(o+d*s,true); int k=int(q.y); if(pr&&se<0.){ if(gSh<2e-3) se=s; } if(q.x<3e-4*(1.+s)){ if(i==0&&face&&q.x<0.&&k!=10){ t=s; id=1; break; } if(q.x<0.||i>0||(gX&&a>0.)){ t=s; id=k; break; } q.x=1.5e-3; } if(pr&&se<0.) q.x=min(q.x,max(gSh*.9,2e-3)); s+=max(q.x*.95,6e-4); }
      if(se>0.) veu(o+d*se,d,min(t-se,1.5)); } } gPrim=false;
  if(gInst&&caixaInst(o,d,a,b)){ b=min(b,t); float s=a; for(int i=0;i<44&&s<b;i++){ vec2 q=inst(o+d*s); q.x=abs(q.x); if(q.x<3e-4*(1.+s)){ if(i>0){ t=s; id=int(q.y); break; } q.x=1e-3; } s+=max(q.x*.9,5e-4); } 
    if(gCv>.1&&caixa(o,d,vec3(gPb.x-1.5,.3,-1.2),vec3(gPb.x+1.5,2.6,1.4),a,b)&&a<t) for(int i=0;i<NG;i++){ vec4 g=gota(i); vec3 q=o-g.xyz; float B=dot(q,d),C=dot(q,q)-g.w*g.w,D=B*B-C; if(D>0.){ D=sqrt(D); float s=-B-D; if(s<1e-3) s=-B+D; if(s>1e-3&&s<t){ t=s; id=20+i; } } } }
  return id>=0; }
bool livre(vec3 o,vec3 d,float tmax){ float a,b;
  if(gX||o.z<=-1e-3||d.z<=0.){ if(caixa(o,d,vec3(-3.6,-5.0,-1.9),vec3(3.6,1.45,gX?.02:0.),a,b)){ b=min(b,tmax); float s=max(a,3e-3); for(int i=0;i<(gX?14:24)&&s<b;i++){ float q=cena(o+d*s,false).x; if(q<1e-4) return false; s+=max(q*.95,6e-3); } } }
  if(gInst&&caixaInst(o,d,a,b)){ b=min(b,tmax); float s=max(a,3e-3); for(int i=0;i<24&&s<b;i++){ vec2 q=inst(o+d*s); if(q.y==9.) q.x=max(q.x,.02); if(q.x<1e-4) return false; s+=max(q.x,4e-3); } } return true; }
// ---------- materiais ----------
float fibra(float s,float l,float f,float e){ return ruido(vec3(s*f,l*f*e,3.7)); } // ruído esticado ao longo de l
vec3 inclina(vec3 n,vec2 g){ return normalize(n-vec3(g,0)); }
float gDl; // dor só no dente central
void polpaCor(vec3 p,inout Mat m,bool face){ float s=clamp(p.x/.16,-1.,1.),cx=eixo(s,p.y); float r=p.y<.05?mix(.115,.032,clamp(-p.y/2.1,0.,1.)):.4; float ond=.03*sin(p.y*7.+s)+.012*sin(p.y*19.); float X=p.x-cx+ond; float P=p.y*.5; 
  float n=fbm(p*11.,3); vec3 c=mix(vec3(.50,.10,.08),vec3(.74,.30,.23),ss(.25,.75,n)); vec3 g=vec3(0);
  float k=p.y<.05?1.:ss(.3,.02,p.y); // feixe: fibras verticais no canal, leque na câmara
  float a=mix(X,p.x*.42,ss(-.15,.25,p.y)); a+=.05*(ruido(p*6.)-.5);
  float R1=ruido(vec3(a*15.,p.y*1.6,p.z*5.)),R2=ruido(vec3(a*24.+9.,p.y*2.1,p.z*6.)),R3=ruido(vec3(a*70.,p.y*5.,3)); float vaso=ss(.085,.045,abs(R1-.5)),vaso2=ss(.06,.02,abs(R2-.47)); float cap=ss(.05,.0,abs(ruido(p*15.+5.)-.5)); float nervo=ss(.60,.68,ruido(vec3(a*19.+4.,p.y*.9,p.z*5.+2.)));
  c*=.72+.35*R3+.25*ruido(p*55.); c=mix(c,vec3(.20,.012,.02),vaso*.85); c=mix(c,vec3(.50,.02,.02),vaso2*.85); c=mix(c,vec3(.45,.04,.04),cap*.45); c=mix(c,vec3(.74,.46,.28)*(.75+.5*R3),nervo*.75);
  c=mix(c,c*vec3(1.0,.42,.38),gDl*(.55+.45*gBat)); m.cor=c; m.rug=.38; m.molhado=1.; m.sss=.8; m.sssD=vec3(.09,.03,.02);
  float on=0.; if(gDl>0.){ for(int i=0;i<3;i++){ float y=-2.2+3.*fract(-uT*.0+uT*.55+float(i)/3.); y=.8-(y+2.2); on+=exp(-pow((p.y-y)/.16,2.)); } } 
  m.emis=gDl*(vec3(1.5,.55,.16)*nervo*on*.8*ss(.15,-.35,p.y)+vec3(.40,.03,.015)*(.12+.5*gBat)*(.5+n)+vec3(.55,.2,.06)*on*.12);
  m.n=inclina(m.n,vec2((R3-.5)*.5+(R1-.5)*sign(R1-.5)*vaso*.5+(ruido(p*30.)-.5)*.5,(ruido(p*30.+9.)-.5)*.5)); }
void carieCor(vec3 p,float dh,inout Mat m,float amt){ float n=fbm(p*vec3(15,11,15),4),n2=ruido(p*46.); float q=clamp(dh*8.+.55*(n-.5)+.30*(n2-.5),0.,1.); vec3 c=mix(vec3(.022,.010,.006),vec3(.17,.068,.024),ss(.0,.35,q)); c=mix(c,vec3(.42,.21,.075),ss(.3,1.,q)); c*=.65+.8*ruido(p*vec3(60,48,60)); c*=mix(.75,1.15,ss(-.45,-.02,p.z)); m.cor=mix(m.cor,c,amt); m.rug=mix(m.rug,.42+.3*n2,amt); m.sss*=1.-.6*amt; m.sssD=mix(m.sssD,vec3(.05,.02,.01),amt); m.molhado=max(m.molhado,amt*.75*ss(.42,.6,n)); }
// cor de dente em corte ou nas paredes da cavidade. face: normal +z
float gK,gH; // cárie pendente: peso e profundidade
void denteCor(vec3 p,bool centro,bool face,inout Mat m){ float d=dente(p),j=juncao(p); float n=fbm(p*5.,3); float pol=polpa(p); vec3 s=p;
  if(pol<.004&&p.y<.75&&!gX){ m.cor=vec3(.60,.36,.20); m.rug=.45; m.molhado=.8; m.sss=.6; m.sssD=vec3(.05,.02,.01); return; }
  bool resina=centro&&gTrat&&gR>0.&&preparo(p)<.004; float dh=centro&&p.y>.25?buraco(p):9.; float limpa=1.-gP;
  if(resina){ float g=ruido(p*70.); m.cor=vec3(.735,.615,.425)*(.93+.05*g+.08*fbm(p*6.,2)); m.cor*=1.-.07*ss(.012,.0,abs(p.y-.72-.03*sin(p.x*8.))); m.rug=mix(.22,.30,g); m.sss=.9; m.sssD=vec3(.075,.05,.03); m.molhado=.35*(1.-gCura); if(face){ float q=abs(preparo(p)); m.cor*=mix(.80,1.,ss(.0,.010,q)); } m.emis=gCura*vec3(.012,.06,.30)*exp(-max(0.,1.05-p.y)*2.2); return; }
  bool esm=j>.007*(ruido(p*34.)-.5)*2.+.010*(ruido(p*9.)-.5)+.10*(1.-ss(-.12,.25,p.y))&&p.y>-.12;
  if(esm){ float e=clamp(-d/.24,0.,1.); vec3 c=mix(vec3(.53,.555,.545),vec3(.79,.685,.49),ss(.0,.8,e))*mix(.90,1.08,n); float a=atan(p.x,p.y-.25)*1.; float hsb=sin(a*46.+3.*n+e*2.6),ret=sin(d*150.+2.*n); c*=1.+.055*hsb*ss(.10,.7,e)+.025*ret; { float tr=abs(ruido(vec3(a*7.+.4*sin(e*3.),e*.8,5.))-.5); c*=1.-.28*ss(.010,.0,tr)*ss(.85,.3,e); } c*=.95+.10*n; float pr=fibra(a+.05*sin(e*7.),d,150.,.05); c*=.965+.07*pr; m.cor=c; m.rug=.17+.12*n; m.sss=1.; m.sssD=vec3(.17,.145,.11); m.molhado=.22;
    if(face){ m.cor=mix(m.cor,vec3(.93,.88,.76),ss(.018,.0,abs(j))*.6); m.cor*=mix(vec3(.80,.83,.86),vec3(1),ss(0.,.05,-d)); m.n=inclina(m.n,vec2(pr-.5,0)*.07); }
    if(centro&&gW>0.&&gP<.99){ float w=length((p-vec3(0,.96,0))*vec3(1.,.75,1.))-(.20*gW+.12*gE); float k=ss(.05,-.06,w+.10*(n-.5))*limpa; m.cor=mix(m.cor,vec3(.93,.915,.87)*(.94+.1*ruido(p*38.)),k*.92); m.rug=mix(m.rug,.62,k); m.sssD=mix(m.sssD,vec3(.025),k); float q=ss(.085,.0,dh+.05*(n-.5))*ss(.12,.55,gE)*limpa; gH=max(dh,0.)*1.2; gK=q*mix(.55,1.,max(gC,ss(.5,1.,gE))); }
    m.emis=centro?gCura*vec3(.012,.06,.30)*exp(-max(0.,1.15-p.y)*2.4):vec3(0); return; }
  // cemento e dentina
  float raiz=ss(.15,-.25,p.y); float sx=p.x<0.?-1.:1.; float r=p.x-eixo(sx,p.y); float sA=atan(p.x,p.y+.35)+.10*sin(pol*4.); float sR=p.y*.9+.28*abs(r)+.02*(n-.5); float q=mix(sA*.62,sR,raiz); float tb=fibra(q,pol,135.,.045),tb2=fibra(q+.3,pol,70.,.05);
  vec3 c=mix(vec3(.68,.44,.21),vec3(.80,.59,.34),n); c*=.80+.26*tb+.14*tb2; c=mix(c,vec3(.72,.47,.25),ss(.11,.0,pol)*.55); c*=1.-.10*sin(pol*36.+n*4.)*ss(.05,.2,pol)*.5; m.cor=c; m.rug=.52+.12*tb; m.sss=.85; m.sssD=vec3(.055,.030,.014); m.molhado=0.;
  if(face) m.n=inclina(m.n,vec2(1.,.25)*(tb-.5)*mix(.16,.05,raiz)+vec2(0,raiz*(tb-.5)*.16)); if(p.y<-.1&&d>-.045){ m.cor=mix(m.cor,vec3(.74,.62,.43),.8); m.cor*=.9+.2*ruido(vec3(d*160.,p.y*8.,0)); }
  if(centro&&p.y>.2&&limpa>0.){ float al=max(gC,.35*ss(.6,1.,gE)); float h=dh+.07*(n-.5)+.07*(tb2-.5)+.04*(tb-.5); float halo=ss(.30*al,.08*al,h)*al; m.cor=mix(m.cor,vec3(.50,.27,.10),halo*.8*limpa); float k=ss(.13*al,.0,h)*ss(0.,.2,al)*limpa; gK=k; gH=max(dh,0.); } }
void ossoCor(vec3 p,float dt,float g,inout Mat m){ float w=poros(p,dt,p.y),n=fbm(p*5.,3),f=ruido(p*38.),z=1.-ss(-.085,-.045,p.z+.03*(f-.5)); vec3 osso=mix(vec3(.66,.47,.29),vec3(.86,.70,.50),n)*(.88+.2*f); osso=mix(osso,vec3(.60,.27,.17),.35*ss(-.02,.0,w)+.25*ss(.0,-.05,p.z)); vec3 med=mix(vec3(.30,.022,.018),vec3(.66,.27,.09),ss(.45,.75,ruido(p*8.+8.)))*(.6+.7*ruido(p*31.));
  m.cor=mix(osso,med,z); m.rug=mix(.58,.42,z); m.molhado=mix(.10,.6,z); m.sss=.8; m.sssD=mix(vec3(.045,.028,.016),vec3(.06,.016,.01),z); m.n=normalize(m.n+(vec3(f,ruido(p*38.+9.),ruido(p*15.))-.5)*mix(.30,.35,z)); }
void gengivaCor(vec3 p,float g,bool face,inout Mat m){ float n=fbm(p*3.5,3),f=ruido(p*22.); m.cor=mix(vec3(.74,.30,.26),vec3(.86,.46,.39),n); m.sss=1.; m.sssD=vec3(.15,.045,.028); m.rug=.42; m.molhado=.9;
  if(face){ float fi=ruido(vec3(p.x*9.+p.y*14.,p.y*38.-p.x*20.+4.*n,2)); m.cor=mix(vec3(.66,.22,.18),vec3(.76,.34,.27),.65*fi+.35*f); m.cor=mix(vec3(.84,.50,.43),m.cor,ss(.02,.07,-g+.02*f)); float v=length(fract(p.xy*4.2+vec2(n,f*.2))-.5); m.cor=mix(vec3(.33,.02,.03),m.cor,ss(.02+.05*n,.06+.05*n,v)); m.n=inclina(m.n,(vec2(fi,f)-.5)*.35); }
  else { float cap=ss(.05,.0,abs(ruido(p*8.+3.)-.5)); m.cor=mix(m.cor,vec3(.70,.16,.15),cap*.35); } }
Mat material_(vec3 p,vec3 d,int id){ Mat m=matPadrao(vec3(0,0,1)); bool c; vec3 q=local(p,c); gK=0.; gH=0.; gDl=c?gD:0.; int tipo=0; float dt=9.,g=-1.; bool face=id==1; vec3 pd=q; // tipo 1 dente, 2 polpa, 3 gengiva, 4 osso
  if(id>=4&&id<=8||id==9||id==14||id==15) m.n=nrm(p,.003,1); else if(id==2||id==3||id==13||(id==10&&!(gX&&c))) m.n=nrm(p,id==3||id==10?.006:.0035,0); else if(id==10) m.n=nrm(q,.005,2); else if(id==11) m.n=nrm(q,.005,3);
  bool parede=false; float o=0.;
  if(id<=3||id==13){ dt=dente(q); if(id==1){ if(dt<0.&&!(gX&&c)) tipo=1; else { float cr=CRISTA(p); g=gengiva(q,dt);
      if(q.y<cr+.35&&dt<.05){ float f=ruido(vec3(q.x*20.,q.y*70.+dt*220.,1)); m.cor=mix(vec3(.45,.11,.08),vec3(.74,.40,.28),f); m.rug=.4; m.molhado=.8; m.sss=.8; m.sssD=vec3(.06,.02,.012); m.n=inclina(m.n,vec2(0,f-.5)*.4); m.cor*=mix(.6,1.,ss(0.,.012,dt)*ss(.05,.035,dt)); return m; } tipo=q.y<cr?4:3; } }
    if(id==2){ tipo=1; parede=dt<-.012||(c&&gTrat&&q.y>.3&&gR>0.&&preparo(q)<.004); if(!parede) pd=q-m.n*.02; } if(id==3) tipo=gX&&c&&q.y<-.42?5:3; if(id==13) tipo=4; }
  if(id==10) tipo=2;
  if(tipo==1) denteCor(pd,c,face,m); if(tipo==2) polpaCor(q,m,true); if(tipo==3) gengivaCor(p,g,face,m); if(tipo==4) ossoCor(p,dt,g,m); if(tipo==5){ m.cor=vec3(.62,.40,.27)*(.8+.4*ruido(p*30.)); m.rug=.6; }
  if(id==11){ m.cor=vec3(.4,.2,.07); m.sssD=vec3(.03); gK=1.; gH=.0; } if(gK>0.) carieCor(q,gH,m,gK); if(id==11){ m.cor=mix(vec3(.10,.035,.012),vec3(.30,.12,.035),ss(.35,.65,fbm(q*9.,3)))*(.35+.4*ruido(q*40.)); m.molhado=0.; m.rug=.7; }
  if(tipo==1&&face){ vec2 u=rot(.6)*q.xy,v2=rot(-.35)*q.xy; m.n=inclina(m.n,vec2(.8,.5)*((ruido(vec3(u.x*190.,u.y*5.,1))-.5)*.05+(ruido(vec3(v2.x*150.,v2.y*4.,7))-.5)*.04)+(vec2(ruido(q*3.1),ruido(q*3.1+5.))-.5)*.05); }
  if(tipo==3&&face) m.cor*=mix(.75,1.,ss(CRISTA(p),CRISTA(p)+.05,q.y));
  if(tipo==2&&gX&&c) m.emis+=m.cor*.03;
  if(id==2){ if(parede){ float r=gTrat?60.:26.; m.n=normalize(m.n+(vec3(ruido(q*r),ruido(q*r+7.),ruido(q*r+13.))-.5)*(gTrat?.10:.75)); }
    else { float top=ss(.55,.95,q.y); m.n=normalize(m.n+(vec3(ruido(q*13.),ruido(q*13.+7.),ruido(q*13.+13.))-.5)*.16*top+(ruido(q*vec3(4,34,4))-.5)*.035); m.rug=max(.15,m.rug-.05); m.cor=mix(m.cor,mix(vec3(.80,.655,.43),vec3(.77,.72,.60),ss(.0,.75,q.y+.15*(ruido(q*3.)-.5))),.75)*(.90+.16*ruido(q*vec3(3,9,3))); m.molhado=.75; 
      float vale=ss(.012,.05,abs(oclusal(q.x,q.z,.16)-oclusal(q.x,q.z,.04))); if(q.y>.6&&!(c&&gR>.9&&preparo(q)<.02)) m.cor*=mix(vec3(1),vec3(.80,.68,.52),vale*.8); } m.molhado=max(m.molhado,gCv); return m; }
  if(id==3&&tipo==3){ vec2 v=voronoi(p*13.); m.n=normalize(m.n+(vec3(ruido(p*26.),ruido(p*26.+5.),ruido(p*26.+9.))-.5)*.22+normalize(vec3(p.x-.3,.1,p.z))*.10*ss(.35,.0,v.x)); return m; }
  if(tipo>0||id==11) return m;
  if(id>=20||id==9){ m.trans=1.; m.ior=1.33; m.rug=.03; m.absor=vec3(.05); if(id>=20) m.n=normalize(p-gota(id-20).xyz); return m; }
  vec3 z=p-(gQual==1?gPb:gQual==2?gPs:gPl);
  if(id==4){ float v=voronoi(p*30.).x; m.metal=1.; m.cor=mix(vec3(.42,.40,.37),vec3(.75,.72,.66),v); m.rug=.38; return m; }
  if(id==5){ m.metal=1.; m.cor=vec3(.72,.71,.69); m.rug=.18; if(gQual==1&&z.y>.62&&z.y<.70) m.cor=vec3(.10,.35,.75); return m; }
  if(id==6){ m.metal=1.; m.cor=vec3(.70,.705,.71); m.rug=.27+.05*ruido(vec3(z.y*90.,atan(z.z,z.x)*2.,0)); float l=ss(.012,.0,abs(z.y-2.32)); m.cor*=1.-.7*l; return m; }
  if(id==7){ m.cor=vec3(.03,.03,.034); m.rug=.32; return m; }
  if(id==8){ m.cor=gQual==3?vec3(.045,.048,.055):vec3(.035,.035,.04); m.rug=gQual==3?.42:.28; if(gQual==3) m.emis=gCura*vec3(.05,.22,1.3)*exp(-max(z.y-.03,0.)*13.); return m; }
  if(id==14){ m.cor=vec3(.84,.755,.60); m.rug=.25; m.sss=.9; m.sssD=vec3(.06,.04,.03); m.molhado=.4; return m; }
  if(id==15){ m.cor=vec3(.1,.15,.3); m.rug=.1; m.emis=gCura*vec3(.5,1.6,7.); return m; }
  return m; }
Mat material(vec3 p,vec3 d,int id){ Mat m=material_(p,d,id); if(gX&&id!=10) m.sss=0.; if(gVeu){ gVeu=false; m.cor*=gVt; m.emis=m.emis*gVt+gVc; } return m; }
// ---------- câmera, luz e fundo ----------
float K(float t,float a,float b){ return ss(a,b,t); }
Camera camera(float t){ prepara(t); float g=mix(.56,.26,K(t,9.,13.2)); g=mix(g,-.30,K(t,13.,17.2)); g=mix(g,-.44,K(t,17.,20.6)); g=mix(g,.50,K(t,20.4,22.7)); g=mix(g,.30,K(t,22.7,25.)); g=mix(g,.14,K(t,25.,27.6));
  float a=mix(.50,.38,K(t,9.,12.5)); a=mix(a,.30,K(t,13.,17.)); a=mix(a,.17,K(t,17.,20.6)); a=mix(a,.20,K(t,20.6,22.6)); a=mix(a,.34,K(t,22.6,24.)); a=mix(a,.46,K(t,25.,27.4));
  float h=mix(3.5,2.3,K(t,9.,12.8)); h=mix(h,2.55,K(t,13.,15.)); h=mix(h,2.3,K(t,14.8,17.)); h=mix(h,5.4,K(t,16.9,19.)); h=mix(h,5.9,K(t,19.,22.4)); h=mix(h,3.5,K(t,22.3,23.6)); h=mix(h,3.1,K(t,24.,27.4));
  float y=mix(.70,.80,K(t,9.,12.8)); y=mix(y,.60,K(t,13.,16.8)); y=mix(y,-.18,K(t,16.9,19.)); y=mix(y,-.25,K(t,19.,22.3)); y=mix(y,.78,K(t,22.3,23.6));
  float f=24.,D=h*.5/tan(radians(f*.5)); vec3 al=vec3(.0,y-.03*h,0); vec3 o=al+D*vec3(sin(g)*cos(a),sin(a),cos(g)*cos(a)); o+=.006*vec3(sin(t*1.3),cos(t*1.7),0); vec3 w=normalize(al-o); float ff=dot(vec3(al.x,al.y,-.02)-o,w); return Camera(o,al,f,mix(.115,.10,ss(2.5,5.,h)),ff,0.); }
int nLuzes(){ return gCura>0.?3:2; }
Luz luz(int i){ if(i==0) return luzPara(vec3(-3.1,3.7,2.5),vec3(0,.1,0),vec2(1.0,1.0),vec3(31,26.4,20.6)*mix(1.,.45,gCura)); if(i==1) return luzPara(vec3(3.6,4.7,-4.2),vec3(0,.6,-.4),vec2(1.2,.9),vec3(9,13,18.5)*mix(1.,.6,gCura)); return luzPara(gPl+vec3(0,-.02,0),gPl+vec3(.05,-1.,-.02),vec2(.42),vec3(.9,3.4,17)*gCura); }
vec3 ambiente_(vec3 d){ vec3 c=mix(vec3(.003,.009,.012),vec3(.013,.038,.044),ss(-.6,.5,d.y+.35*d.x)); return d.z>0.?mix(c,vec3(.065,.072,.085)+vec3(1.5,1.42,1.28)*ss(.34,.04,abs(d.x+.10+.55*(d.y+.25)))*ss(-.75,-.45,d.y)*ss(.35,.05,d.y),ss(0.,.6,d.z)):c; }
vec3 ambiente(vec3 d){ vec3 c=ambiente_(d); if(gVeu){ gVeu=false; c=c*gVt+gVc; } return c; }
vec4 ancora(int i){ prepara(uT); float t=uT; vec4 r=vec4(0,0,0,1); if(i==0) r.xyz=vec3(-.44,1.08,0); if(i==1) r.xyz=vec3(.56,.58,0); if(i==2) r.xyz=vec3(eixo(1.,-.8),-.8,0); if(i==3) r=vec4(.0,.62,0,t>11.&&t<24.6); if(i==4) r=vec4(gPb+vec3(0,.3,.1),t>23.1&&t<25.15); if(i==5) r=vec4(-.2,mix(.55,1.,gR),0,t>25.5); if(i==6) r=vec4(gPl+vec3(-.3,.1,.4),t>26.62); if(i>6) r.w=0.; return r; }
#include "integrador.glsl"
