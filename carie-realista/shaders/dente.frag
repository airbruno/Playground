// Molar inferior em corte (t 9,1 a 27,4): lesão, dor e tratamento. 1 unidade ~ 5,5 mm; plano de corte z = 0, peça em z < 0.
#include "comum.glsl"
#define QUIQUES 4
#define LIMITE 8.0
#define EPS 2e-3
const vec3 LUZ1=vec3(-2.75,3.45,2.0); // softbox principal
const float ZC=-.28,PASSOX=2.05; // centro da coroa em z; distância entre dentes vizinhos
// ---------- estado no tempo ----------
float gSh; bool gPrim=false,gVeu=false; vec3 gVA=vec3(0),gVc=vec3(0),gVt=vec3(1); // casca translúcida: distância, raio de câmera, véu (cor e transmissão)
float gDir,gEsq,gLD,gLE; float gE,gC,gP,gR,gW,gD,gBat,gCura,gCv,gFy,gHx,gLim; bool gX,gTrat,gInst,gBro,gSer,gLam; vec3 gPb,gPs,gPl;
vec3 k3(float t,vec4 a,vec4 b){ return mix(a.xyz,b.xyz,ss(a.w,b.w,t)); }
void prepara(float t){
  gW=ss(9.0,9.9,t); gE=ss(9.5,12.6,t); gC=ss(13.3,16.6,t); gTrat=t>23.3; gP=ss(23.4,24.8,t); gR=ss(25.4,26.15,t);
  gFy=mix(1.04,.56,ss(23.4,24.35,t)); gDir=mix(.115,.40,ss(23.65,24.15,t)); gEsq=mix(.115,.40,ss(24.2,24.7,t)); gHx=.5*(gDir+gEsq); gLD=ss(23.85,24.2,t); gLE=ss(24.4,24.74,t); gLim=gLE; // piso e meia largura do preparo acompanham a broca
  gD=ss(16.9,18.2,t)*(1.-ss(22.8,24.6,t)); gBat=pow(.5+.5*sin(t*2.*PI*2.4),3.); gCura=ss(26.63,26.68,t)*(1.-ss(27.16,27.21,t)); gCv=ss(23.35,23.6,t)*(1.-ss(24.7,24.95,t));
  float x=ss(20.5,21.2,t)*(1.-ss(22.1,22.75,t)); gPrim=true; gVeu=false; gX=fract(float(uAmostra)*.61803+.31+fract(52.9829189*fract(dot(floor(gl_FragCoord.xy),vec2(.06711056,.00583715)))))<x; gBro=gSer=gLam=false;
  // a broca sobe primeiro e depois sai pela esquerda
  if(t>22.85&&t<25.36){ gBro=true; gPb=t<23.4?k3(t,vec4(.7,3.9,.1,22.9),vec4(0,1.04,.03,23.4)):t<24.8?vec3(0,gFy+.005,.03):vec3(-2.2*ss(24.98,25.36,t),.565+2.9*ss(24.8,25.35,t),.03+.12*ss(24.8,25.2,t)); float v=1.-ss(24.72,24.86,t); gPb.x+=((gDir-.115)*(1.-ss(24.12,24.36,t))-(gEsq-.115))*v; gPb.z+=.04*cos(t*9.)*gCv*v; }
  if(t>25.0&&t<26.52){ gSer=true; gPs=t<25.4?k3(t,vec4(2.3,3.7,.1,25.0),vec4(0,.66,-.05,25.4)):t<26.15?k3(t,vec4(0,.66,-.05,25.4),vec4(0,1.13,-.05,26.12)):k3(t,vec4(0,1.13,-.05,26.15),vec4(2.4,4.1,.2,26.5)); gPs.x+=.13*sin((t-25.4)*11.)*ss(25.4,25.5,t)*(1.-ss(25.95,26.15,t)); }
  if(t>26.2){ gLam=true; gPl=t<27.2?k3(t,vec4(-1.9,4.1,.1,26.2),vec4(-.02,1.52,-.05,26.6)):k3(t,vec4(-.02,1.52,-.05,27.2),vec4(-2.5,4.2,.1,27.55)); }
  gInst=gBro||gSer||gLam; }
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
float polpa(vec3 p){ p.xy+=.04*(vec2(ruido(p*4.5+2.),ruido(p*4.5+11.))-.5); float s=p.x<0.?-1.:1.; float w=1.+.10*gD+.17*gD*gBat; float d=sdElips(p-vec3(0,.09,-.12),vec3(.43*(.6+.4*w),.17*(.7+.3*w),.36)); d=smin(d,sdTubo(p,vec3(s*.29,.14,-.07),vec3(s*.36,.305,-.06),.125*(.6+.4*w),.062),.15); float u=clamp(-p.y/2.1,0.,1.); d=smin(d,smax((length(vec2(p.x-eixo(s,p.y),(p.z+.04)*.7))-mix(.112,.032,u)*w),max(-p.y-2.06,p.y-.1),.03),.10); return d; }
float gengivaH(float x,float z){ float a=abs(x); float i=ss(.55,1.02,a); return mix(.0,.40,i*i)+.10*ss(-.9,-1.3,z)*(1.-i); }
float gengiva(vec3 p,float dt){ float a=p.y-gengivaH(p.x,p.z)+.30*pow(max(0.,-p.z-1.05),2.); a=smax(a,-(dt-.012),.085); return smax(a,-p.z-1.75,.45)*.85; }
// ---------- lesão e tratamento (só no dente central) ----------
float buraco(vec3 p){ float r=9.; if(gE<.01) return r; float n=ruido(p*9.)-.5,n2=ruido(p*23.+3.)-.5,e=sqrt(gE); r=sdTubo(p,vec3(.0,1.10,0),vec3(.01,1.0-.10*e-.09*gE,-.06),.058*e+.012*gC,.10*gE+.035*gC)+(.035*n+.02*n2)*gE;
  if(gC>.01){ float j=juncao(p),q=length(vec2(p.x-.01,(p.z+.08)*.95))/(.41*gC+.01),h=.135*gC*(1.-q*q); float l=max(j-.012,-j-h)*.8; if(q>1.) l=max(l,(q-1.)*.4*gC); l=smin(l,sdElips(p-vec3(.01,.735-.02*gC,-.08),vec3(.22,.145,.24)*gC+.01),.06); r=smin(r,l+(.05*n+.035*n2)*gC,.05); } return r; }
float preparo(vec3 p){ if(gP<.002) return 9.; p-=vec3(.5*(gDir-gEsq),(gFy+1.42)*.5,-.03); float hz=mix(.14,.32,gLim); p.x*=1.+.22*p.y; return sdCaixa(p,vec3(gHx,(1.42-gFy)*.5,hz),min(.12,gHx-.005))+.018*(ruido(p*6.+2.)-.5)+.006*ruido(p*25.); }
float nivel(vec3 p){ return mix(.50,1.34,gR)+.03*sin(p.x*9.+gR*9.)+.025*cos(p.z*11.); }
float limL(vec3 p){ float x=p.x+.16*(ruido(p*7.+5.)-.5)+.09*(ruido(p*19.)-.5)-.35*(p.y-.75); return max(gLE,gLD*ss(-.05-gEsq,.17-gEsq,x)); }
float aberto(vec3 p){ if(abs(p.x)>.75||p.y<.25) return .1+max(abs(p.x)-.75,.25-p.y); float a=buraco(p); if(gTrat){ float lm=limL(p); a=min(a+.3*lm*lm,preparo(p)); if(gR>0.) a=smax(a,nivel(p)-p.y,.04); if(gR>.995) a=9.; } return a; }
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
  if(q.y>.25){ float k=smax(max(o-.055,d+.02),.50-q.y,.10); if(k<r.x) r=vec2(k*.8,11); } return r; }
// ---------- instrumentos ----------
float cil(vec3 p,vec3 a,vec3 b,float r,float f){ vec3 d=b-a; float l=length(d); d/=l; float h=dot(p-a,d); vec2 q=vec2(length(p-a-d*h)-r,abs(h-l*.5)-l*.5)+f; return min(max(q.x,q.y),0.)+length(max(q,0.))-f; }
vec2 inst(vec3 P){ vec2 r=vec2(9,0);
  if(gBro){ vec3 p=P-gPb; float q=length(p.xz); float b=sdTubo(p,vec3(0,.10,0),vec3(0,.46,0),.105,.075); if(b<.05&&b>-.05){ b+=.012*(voronoi(p*26.+vec3(0,floor(uT*600.)*.37,0)).x-.5); } r=vec2(b*.8,4); r=mn(r,vec2(cil(p,vec3(0,.4,0),vec3(0,1.5,0),.062,.01),5)); 
    if(p.y>.9){ float h=cil(p,vec3(0,1.28,0),vec3(0,2.55,0),.62,.10); h=max(h,-cil(p,vec3(0,1.2,0),vec3(0,1.36,0),.17,.01)); h=min(h,cil(p,vec3(0,1.30,0),vec3(0,1.40,0),.30,.03)); vec3 a=vec3(.25,1.95,-.1),e=vec3(4.6,3.4,-.9); h=smin(h,sdTubo(p,a,e,.40,.52),.20); r=mn(r,vec2(h,6)); }
    }
  if(gSer){ vec3 p=P-gPs; float a=min(sdTubo(p,vec3(0),vec3(.12,.55,0),.062,.062),sdTubo(p,vec3(.12,.55,0),vec3(.46,1.05,0),.062,.075)); a=max(a,-sdTubo(p,vec3(0,-.1,0),vec3(.02,.1,0),.042,.042)); r=mn(r,vec2(a,5)); vec3 u=normalize(vec3(.62,.78,.04)),o=vec3(.42,1.0,0); float h=min(cil(p,o,o+u*.42,.17,.05),cil(p,o+u*.36,o+u*.62,.27,.03)); h-=.012*ss(.0,.6,sin(atan(p.z,p.x-p.y*.8)*14.)); r=mn(r,vec2(h*.8,7)); r=mn(r,vec2(cil(p,o+u*.6,o+u*4.,.40,.05),8)); r=mn(r,vec2(length(p*vec3(1,1.2,1))-.075,14)); }
  if(gLam){ vec3 p=P-gPl; vec3 u=normalize(vec3(-.10,1,.05)); r=mn(r,vec2(cil(p,vec3(0),u*.16,.50,.03),15)); float g=smin(cil(p,u*.02,u*.9,.52,.03),sdTubo(p,u*.9,vec3(-.75,2.2,-.1),.50,.56),.1); g=smin(g,sdTubo(p,vec3(-.75,2.2,-.1),vec3(-3.,3.6,-.3),.56,.6),.1); g=max(g,-cil(p,-u*.1,u*.05,.47,.0)); r=mn(r,vec2(g,16)); }
  return r; }
float campo(vec3 p,int k){ if(k==1) return inst(p).x; if(k==0) return corpo(p).x; p.x-=0.; if(k==2) return polpa(p); float d=dente(p),o=p.y>.25?aberto(p):9.; if(k==4) return smax(d,-o,.025); return smax(max(o-.055,d+.02),.50-p.y,.10); }
vec3 nrm(vec3 p,float e,int k){ vec3 n=vec3(0); for(int i=0;i<4;i++){ vec3 s=vec3(i==0||i==3?1:-1,i==1||i==3?1:-1,i==2||i==3?1:-1); s=i==0?vec3(1,-1,-1):i==1?vec3(-1,-1,1):i==2?vec3(-1,1,-1):vec3(1); n+=s*campo(p+s*e,k); } return normalize(n+1e-7); }
// água: jatos, gotas em voo e névoa somados ao raio da câmera (sem geometria, sem ruído)
float raioSeg(vec3 o,vec3 d,vec3 a,vec3 b,float t,out float u){ vec3 e=b-a,w=o-a; float k=dot(d,e),E=dot(e,e),f=dot(d,w),g=dot(e,w); u=clamp((g-k*f)/max(E-k*k,1e-6),0.,1.); float s=dot(a+e*u-o,d); return s>t?9.:length(a+e*u-o-d*s); }
void borrifo(vec3 o,vec3 d,float t){ vec3 c=vec3(0); float u; if(length(cross(gPb+vec3(0,.6,0)-o,d))>1.7) return;
  for(int i=0;i<3;i++){ float a=2.1*float(i)+.45; vec3 A=gPb+vec3(cos(a)*.40,1.30,sin(a)*.40),B=gPb+vec3(cos(a)*.04,.16,sin(a)*.04+.06); float l=raioSeg(o,d,A,B,t,u),w=mix(.0065,.017,u*u),n=ruido(vec3(u*13.-uT*60.,float(i)*7.,2)); c+=vec3(.60,.68,.74)*(.55*exp(-l*l/(w*w))+.10*exp(-l*l/(w*w*14.)))*(.45+.75*n)*mix(1.,.55,u); }
  for(int i=0;i<16;i++){ float f=float(i),q=uT*(2.6+h11(f*3.1))+h11(f*7.7),n=floor(q); q-=n; float a=6.283*h11(f*1.7+n*.37),v=.5+1.1*h11(f*2.3+n*.71),y=.7+1.6*h11(n+f); vec3 V=vec3(cos(a)*v,y-3.4*q,sin(a)*v*.8),P=vec3(gPb.x,max(.95,gPb.y+.2),gPb.z+.10)+vec3(V.x*q,y*q-1.7*q*q,V.z*q); float w=.004+.008*pow(h11(f*5.3+n),2.); float l=raioSeg(o,d,P-V*.022,P+V*.022,t,u); c+=vec3(.75,.84,.90)*.75*exp(-l*l/(w*w))*(1.-q)*ss(.0,.08,q); }
  vec3 M=gPb+vec3(0,.28,.08); float s=dot(M-o,d); vec3 q=o+d*s-M; q.y*=.75; float m=exp(-dot(q,q)/.075)+.35*exp(-dot(q,q)/.35); c+=vec3(.115,.128,.138)*m*(.45+1.1*fbm((o+d*s)*4.5+vec3(0,-uT*5.,uT*2.),2));
  gVeu=true; gVt=vec3(1.-.12*m*gCv); gVc=c*gCv; gVA=gVc; }
bool caixa(vec3 o,vec3 d,vec3 mi,vec3 ma,out float a,out float b){ vec3 i=1./d,x=(mi-o)*i,y=(ma-o)*i,l=min(x,y),h=max(x,y); a=max(max(l.x,l.y),max(l.z,0.)); b=min(h.x,min(h.y,h.z)); return b>a; }
bool caixaInst(vec3 o,vec3 d,out float a,out float b){ vec3 mi=vec3(99),ma=vec3(-99); if(gBro){ mi=gPb+vec3(-.75,-.1,-1.6); ma=gPb+vec3(4.5,4.,.75); } if(gSer){ mi=min(mi,gPs+vec3(-.3,-.15,-.5)); ma=max(ma,gPs+vec3(3.4,4.5,.65)); } if(gLam){ mi=min(mi,gPl+vec3(-3.4,-.1,-1.)); ma=max(ma,gPl+vec3(.65,4.,.7)); } return caixa(o,d,mi,ma,a,b); }
void veu(vec3 p,vec3 d,float l){ vec3 n=nrm(p,.005,4); float c=clamp(-dot(n,d),0.,1.),f=1.-c,r=ss(.10,-.35,p.y); vec3 K=normalize(LUZ1-p),R=normalize(vec3(3.6,4.7,-4.2)-p),h=reflect(d,n); f=f*f*f;
  float D=0.,mj=9.; for(int i=0;i<8;i++){ vec3 q=p+d*l*(float(i)+.5)/8.; float j=q.y<-.1?dente(q)+.03:juncao(q); mj=min(mj,j); D+=ss(.012,-.03,j); } D*=l/8.; mj=(mj+.004)/.016; // trecho dentro da dentina
  float lb=max(dot(n,K),0.); gVeu=true; gVt=exp(-(vec3(.16,.20,.28)*(l-D)+vec3(.20,.46,.95)*D))*(1.-.6*f);
  float es=1.-exp(-l*.85); gVc=vec3(1.,.87,.64)*((.085+.12*lb)*es+.36*f*(.35+.65*max(n.y+.3,0.)))*mix(1.,.6,r)+vec3(1.,.62,.26)*(1.-exp(-D*1.3))*(.10+.15*lb)+vec3(1.,.86,.62)*.075*exp(-mj*mj)*ss(-.1,.2,p.y)+vec3(1.,.93,.84)*(.42*ss(.90,.995,dot(h,K))+.05*ss(.6,1.,dot(h,K)))+vec3(.7,.9,1.1)*.22*ss(.90,.99,dot(h,R)); gVA=gVc; }
bool intersecta(vec3 o,vec3 d,float tmax,out float t,out int id){ t=tmax; id=-1; float a,b; bool pc=gPrim;
  { float s=0.,zm=gX?.72:.0005; bool vai=true,face=false; if(!gX&&o.z>0.){ vai=d.z<0.; s=vai?-o.z/d.z:0.; face=true; }
    if(vai&&s<t&&caixa(o,d,vec3(-3.6,-5.0,-1.9),vec3(3.6,1.45,zm),a,b)){ s=max(s,a); face=(face||a>0.)&&!gX&&s>a-1e-4; b=min(b,t); int N=gX?72:48; float dx=abs(d.x)<1e-6?1e-6:d.x,c1=(PASSOX*.5-o.x)/dx,c2=(-PASSOX*.5-o.x)/dx; bool pr=gX&&gPrim; float se=-1.,es=9.; for(int i=0;i<N&&s<b;i++){ vec2 q=cena(o+d*s,true); int k=int(q.y); if(pr&&se<0.){ if(gSh<1e-3) se=s; } if(q.x<3e-4*(1.+s)){ if(i==0&&face&&q.x<0.&&k!=10){ t=s; id=1; break; } if(q.x<0.||i>0||(gX&&a>0.)){ t=s; id=k; break; } q.x=1.5e-3; } if(pr&&se<0.) q.x=min(q.x,max(gSh*.9,1e-3)); float sn=s+max(q.x*.95,pr&&se>0.?4e-3:6e-4); if(gX){ if(s<c1) sn=min(sn,c1+1e-3); if(s<c2) sn=min(sn,c2+1e-3); } s=sn; if(gX&&i==N-1&&q.x<.03&&s<b){ t=s; id=k; } }
      if(se>0.) veu(o+d*se,d,min(t-se,1.5)); } } gPrim=false;
  if(gInst&&caixaInst(o,d,a,b)){ b=min(b,t); float s=a; for(int i=0;i<44&&s<b;i++){ vec2 q=inst(o+d*s); q.x=abs(q.x); if(q.x<3e-4*(1.+s)){ if(i>0){ t=s; id=int(q.y); break; } q.x=1e-3; } s+=max(q.x*.9,5e-4); } 
    }
  if(pc&&gCv>.02) borrifo(o,d,t);
  return id>=0; }
bool livre(vec3 o,vec3 d,float tmax){ float a,b;
  if(gX||o.z<=-1e-3||d.z<=0.){ if(caixa(o,d,vec3(-3.6,-5.0,-1.9),vec3(3.6,1.45,gX?.02:0.),a,b)){ b=min(b,tmax); float s=max(a,3e-3); for(int i=0;i<(gX?16:24)&&s<b;i++){ float q=cena(o+d*s,false).x; if(q<1e-4) return false; s+=max(q*.95,6e-3); } } }
  if(gInst&&caixaInst(o,d,a,b)){ b=min(b,tmax); float s=max(a,3e-3); for(int i=0;i<24&&s<b;i++){ vec2 q=inst(o+d*s); if(q.x<1e-4) return false; s+=max(q.x,4e-3); } } return true; }
// ---------- materiais ----------
float fibra(float s,float l,float f,float e){ return ruido(vec3(s*f,l*f*e,3.7)); } // ruído esticado ao longo de l
vec3 inclina(vec3 n,vec2 g){ return normalize(n-vec3(g,0)); }
float gDl; // dor só no dente central
void polpaCor(vec3 p,inout Mat m,bool face){ float s=p.x<0.?-1.:1.,cz=ss(.05,-.25,p.y),X=p.x-eixo(s,p.y); vec3 q=vec3(p.x,p.y<0.?p.y*.38:p.y,p.z*.7); vec3 w=q+.10*vec3(ruido(p*5.),ruido(p*5.+7.),0);
  float n=fbm(p*6.,3),R3=ruido(vec3(X*60.,p.y*6.,3)),v1=abs(ruido(w*5.2+1.3)-.5),v2=abs(ruido(w*10.5+4.)-.5),mk=ss(.42,.62,ruido(w*3.1+9.)); float vaso=ss(.034,.014,v1),vaso2=ss(.042,.012,v2)*mix(.35,1.,mk);
  float nx=(X-.018*sin(p.y*5.+s)-.010*sin(p.y*13.))/mix(.020,.010,clamp(-p.y/2.,0.,1.)); float nervo=exp(-nx*nx)*ss(.12,-.15,p.y);
  vec3 c=mix(vec3(.42,.07,.058),vec3(.66,.21,.16),ss(.25,.75,n)); c*=.80+.12*R3*cz+.16*ruido(p*42.)+.14*fbm(w*7.+2.,3); { float v3=abs(ruido(w*19.+8.)-.5); c=mix(c,vec3(.50,.04,.035),ss(.05,.01,v3)*.55); float v4=abs(ruido(w*34.+3.)-.5); c=mix(c,vec3(.46,.035,.03),ss(.07,.0,v4)*.28); float fi=ruido(vec3(X*95.+3.*n,p.y*9.,p.z*20.)),fh=ruido(vec3(w.x*62.+9.*fbm(p*4.+6.,2),w.y*12.+4.*ruido(p*8.),p.z*20.)); c*=mix(.93,.88,cz)+mix(.14,.24,cz)*mix(fh,fi,cz); c=mix(c,vec3(.80,.52,.42),mix(.08,.16,cz)*ss(.62,.85,mix(fh,fi,cz))); } c=mix(c,vec3(.27,.018,.025),vaso*.75); c=mix(c,vec3(.56,.035,.03),vaso2*.7); c=mix(c,vec3(.72,.47,.31),nervo*.6);
  c=mix(c,c*vec3(1.0,.42,.38),gDl*(.45+.55*gBat)); m.cor=c; m.rug=.40; m.molhado=.55; m.sss=.8; m.sssD=vec3(.09,.03,.02);
  float on=0.; if(gDl>0.) for(int i=0;i<3;i++){ float y=.8-3.*fract(uT*.55+float(i)/3.); float k=(p.y-y)/.24; on+=exp(-k*k); }
  m.emis=gDl*(vec3(1.,.70,.42)*nervo*on*.42+vec3(.62,.045,.022)*(.08+.50*gBat)*(.5+n)+vec3(.42,.18,.08)*on*.13*ss(.35,0.,p.y));
  m.n=inclina(m.n,(vec2(ruido(p*13.),ruido(p*13.+9.))-.5)*.42+(vec2(ruido(p*32.),ruido(p*32.+9.))-.5)*.14); }
void carieCor(vec3 p,float dh,inout Mat m,float amt){ float n=fbm(p*vec3(15,11,15),4),n2=ruido(p*46.); float q=clamp(dh*8.+.55*(n-.5)+.30*(n2-.5),0.,1.); vec3 c=mix(vec3(.022,.010,.006),vec3(.17,.068,.024),ss(.0,.35,q)); c=mix(c,vec3(.42,.21,.075),ss(.3,1.,q)); c*=.65+.8*ruido(p*vec3(60,48,60)); c*=mix(.75,1.15,ss(-.45,-.02,p.z)); m.cor=mix(m.cor,c,amt); m.rug=mix(m.rug,.42+.3*n2,amt); m.sss*=1.-.6*amt; m.sssD=mix(m.sssD,vec3(.05,.02,.01),amt); m.molhado=max(m.molhado,amt*.75*ss(.42,.6,n)); }
// cor de dente em corte ou nas paredes da cavidade. face: normal +z
// riscos finos de polimento (cor e brilho); >0 claro
float riscos(vec2 p){ vec2 a=rot(.62)*p,b=rot(-.38)*p,c=rot(1.35)*p; float s=ss(.80,.93,ruido(vec3(a.x*230.,a.y*3.5,1)))-.8*ss(.82,.94,ruido(vec3(b.x*260.,b.y*4.5,7)))+.7*ss(.84,.95,ruido(vec3(c.x*200.,c.y*3.,4))); return s*ss(.30,.65,ruido(vec3(p*2.6,3))); }
float gK,gH; // cárie pendente: peso e profundidade
void denteCor(vec3 p,bool centro,bool face,inout Mat m){ float d=dente(p),j=juncao(p); float n=fbm(p*5.,3); float pol=polpa(p); vec3 s=p;
  if(pol<.004&&p.y<.75&&!(gX&&centro)){ m.cor=vec3(.60,.36,.20); m.rug=.45; m.molhado=.8; m.sss=.6; m.sssD=vec3(.05,.02,.01); return; }
  float pr=centro&&gTrat&&p.y>.2?preparo(p):9.; bool resina=gR>0.&&pr<.004&&p.y<nivel(p)+.012; float dh=centro&&p.y>.25?buraco(p):9.; float limpa=(1.-limL(p))*ss(-.004,.045,pr);
  if(resina){ float g=ruido(p*120.),y=p.y+.10*p.x*p.x+.030*sin(p.x*7.+1.)+.02*(n-.5),l1=ss(.70,.725,y),l2=ss(.90,.925,y); m.cor=mix(vec3(.745,.600,.390),vec3(.735,.625,.445),l1); m.cor=mix(m.cor,vec3(.700,.640,.515),l2); m.cor*=.95+.035*g+.06*fbm(p*7.,3)+.03*ruido(p*vec3(14,90,14));
    float li=ss(.007,.0,abs(y-.712))+ss(.007,.0,abs(y-.912)); m.cor*=1.-.05*li; m.rug=.24+.12*ruido(p*6.)+.05*g; m.sss=.95; m.sssD=mix(vec3(.095,.065,.040),vec3(.14,.115,.085),l2); m.molhado=.30*(1.-gCura);
    if(face){ float q=abs(pr); m.cor*=mix(vec3(.86,.80,.70),vec3(1),ss(.0,.007,q)); m.cor*=1.+.035*ss(.022,.010,q); } m.emis=gCura*vec3(.012,.06,.30)*exp(-max(0.,1.05-p.y)*2.2); return; }
  bool esm=j>.007*(ruido(p*34.)-.5)*2.+.010*(ruido(p*9.)-.5)+.10*(1.-ss(-.12,.25,p.y))&&p.y>-.12;
  if(esm){ float e=clamp(-d/.24,0.,1.); vec3 c=mix(vec3(.53,.555,.545),vec3(.79,.685,.49),ss(.0,.8,e))*mix(.90,1.08,n); float a=atan(p.x,p.y-.25)*1.; float hsb=sin(a*46.+3.*n+e*2.6),ret=sin(d*150.+2.*n); float hs=.5+.5*sin(a*58.+4.*n+2.2*sin(e*2.4)+1.5*ruido(p*9.)); c*=1.+(.030*hsb+.075*(hs*hs-.35))*ss(.12,.55,e)*(.5+n)+.030*ret*(.4+ruido(p*7.)); { float tr=abs(ruido(vec3(a*7.+.4*sin(e*3.),e*.8,5.))-.5); c*=1.-.28*ss(.010,.0,tr)*ss(.85,.3,e); } c*=.95+.10*n; float pf=fibra(a+.05*sin(e*7.),d,150.,.05); c*=.945+.11*pf+.045*(ruido(p*160.)-.5); m.cor=c; m.rug=.15+.16*n+.05*pf; m.sss=1.; m.sssD=vec3(.17,.145,.11); m.molhado=.22;
    if(face){ m.cor=mix(m.cor,vec3(.93,.88,.76),ss(.018,.0,abs(j))*.6); m.cor*=mix(vec3(.80,.83,.86),vec3(1),ss(0.,.05,-d)); m.n=inclina(m.n,vec2(pf-.5,0)*.07); }
    if(centro&&gW>0.&&gLim<.99){ float w=length((p-vec3(0,.96,0))*vec3(1.,.75,1.))-(.20*gW+.12*gE); float k=ss(.05,-.06,w+.10*(n-.5))*limpa; m.cor=mix(m.cor,vec3(.93,.915,.87)*(.94+.1*ruido(p*38.)),k*.92); m.rug=mix(m.rug,.62,k); m.sssD=mix(m.sssD,vec3(.025),k); float q=ss(.060,.0,dh+.04*(n-.5))*ss(.12,.55,gE)*limpa; gH=max(dh,0.)*1.2; gK=q*mix(.55,1.,max(gC,ss(.5,1.,gE))); }
    m.emis=centro?gCura*vec3(.012,.06,.30)*exp(-max(0.,1.15-p.y)*2.4):vec3(0); return; }
  // cemento e dentina
  float raiz=ss(.15,-.25,p.y); float sx=p.x<0.?-1.:1.; float r=p.x-eixo(sx,p.y); float sA=atan(p.x,p.y+.35)+.10*sin(pol*4.); float sR=p.y*.9+.28*abs(r)+.02*(n-.5); float q=mix(sA*.62,sR,raiz); float tb=fibra(q,pol,135.,.045),tb2=fibra(q+.3,pol,70.,.05);
  vec3 c=mix(vec3(.68,.44,.21),vec3(.80,.59,.34),n); c*=.875+.15*tb+.10*tb2+.05*(ruido(p*150.)-.5); { float li=mix(j,d*1.1,raiz),w=li*88.+5.*n+1.5*ruido(p*6.); c*=1.+.022*sin(w)*(.3+n)+.030*sin(li*27.+4.*n)-.05*ss(.90,1.,sin(li*19.+3.*n+1.))*n; c*=mix(vec3(.96,.93,.88),vec3(1.03,1.02,1.),fbm(p*2.6+4.,3)*1.6-.3); } c=mix(c,vec3(.72,.47,.25),ss(.11,.0,pol)*.55); c*=1.-.022*sin(pol*36.+n*4.)*ss(.05,.2,pol); m.cor=c; m.rug=.50+.14*tb+.12*n; m.sss=.85; m.sssD=vec3(.055,.030,.014); m.molhado=0.;
  if(face) m.n=inclina(m.n,vec2(1.,.25)*(tb-.5)*mix(.08,.03,raiz)+vec2(0,raiz*(tb-.5)*.08)); if(p.y<-.1&&d>-.045){ m.cor=mix(m.cor,vec3(.74,.62,.43),.8); m.cor*=.9+.2*ruido(vec3(d*160.,p.y*8.,0)); }
  if(centro&&p.y>.2&&limpa>0.){ float al=max(gC,.35*ss(.6,1.,gE)); float h=dh+.07*(n-.5)+.07*(tb2-.5)+.04*(tb-.5); float halo=ss(.30*al,.08*al,h)*al; m.cor=mix(m.cor,vec3(.50,.27,.10),halo*.8*limpa); float k=ss(.13*al,.0,h)*ss(0.,.2,al)*limpa; gK=k; gH=max(dh,0.); } }
void ossoCor(vec3 p,float dt,float g,inout Mat m){ float w=poros(p,dt,p.y),n=fbm(p*5.,3),f=ruido(p*38.),z=1.-ss(-.085,-.045,p.z+.03*(f-.5)); vec3 osso=mix(vec3(.66,.47,.29),vec3(.86,.70,.50),n)*(.88+.2*f); osso=mix(osso,vec3(.60,.27,.17),.35*ss(-.02,.0,w)+.25*ss(.0,-.05,p.z)); vec3 med=mix(vec3(.30,.022,.018),vec3(.66,.27,.09),ss(.45,.75,ruido(p*8.+8.)))*(.6+.7*ruido(p*31.));
  m.cor=mix(osso,med,z); m.rug=mix(.58,.42,z); m.molhado=mix(.10,.6,z); m.sss=.8; m.sssD=mix(vec3(.045,.028,.016),vec3(.06,.016,.01),z); m.n=normalize(m.n+(vec3(f,ruido(p*38.+9.),ruido(p*15.))-.5)*mix(.30,.35,z)); }
void gengivaCor(vec3 p,float g,bool face,inout Mat m){ float n=fbm(p*3.5,3),f=ruido(p*22.); m.cor=mix(vec3(.74,.30,.26),vec3(.86,.46,.39),n); m.sss=1.; m.sssD=vec3(.15,.045,.028); m.rug=.42; m.molhado=.9;
  if(face){ float fi=ruido(vec3(p.x*9.+p.y*14.,p.y*38.-p.x*20.+4.*n,2)); m.cor=mix(vec3(.66,.22,.18),vec3(.76,.34,.27),.65*fi+.35*f); m.cor=mix(vec3(.84,.50,.43),m.cor,ss(.02,.07,-g+.02*f)); float v=length(fract(p.xy*4.2+vec2(n,f*.2))-.5); m.cor=mix(vec3(.33,.02,.03),m.cor,ss(.02+.05*n,.06+.05*n,v)); m.n=inclina(m.n,(vec2(fi,f)-.5)*.35+(vec2(ruido(p*13.+3.),ruido(p*13.+8.))-.5)*.50); m.rug=.36; }
  else { float cap=ss(.05,.0,abs(ruido(p*8.+3.)-.5)); m.cor=mix(m.cor,vec3(.70,.16,.15),cap*.35); } }
Mat material_(vec3 p,vec3 d,int id){ Mat m=matPadrao(vec3(0,0,1)); bool c; vec3 q=local(p,c); gK=0.; gH=0.; gDl=c?gD:0.; int tipo=0; float dt=9.,g=-1.; bool face=id==1; vec3 pd=q; // tipo 1 dente, 2 polpa, 3 gengiva, 4 osso
  if(id>=4&&id<=8||id>=14) m.n=nrm(p,.003,1); else if(id==2||id==3||id==13||(id==10&&!(gX&&c))) m.n=nrm(p,id==3||id==10?.006:.0035,0); else if(id==10) m.n=nrm(q,.005,2); else if(id==11) m.n=nrm(q,.005,3);
  bool parede=false; float o=0.;
  if(id<=3||id==13){ dt=dente(q); if(id==1){ if(dt<0.&&!(gX&&c)) tipo=q.y<.6&&polpa(q)<0.?2:1; else { float cr=CRISTA(p); g=gengiva(q,dt);
      if(q.y<cr+.35&&dt<.05){ float f=ruido(vec3(q.x*20.,q.y*70.+dt*220.,1)); m.cor=mix(vec3(.45,.11,.08),vec3(.74,.40,.28),f); m.rug=.4; m.molhado=.8; m.sss=.8; m.sssD=vec3(.06,.02,.012); m.n=inclina(m.n,vec2(0,f-.5)*.4); m.cor*=mix(.6,1.,ss(0.,.012,dt)*ss(.05,.035,dt)); return m; } tipo=q.y<cr?4:3; } }
    if(id==2){ tipo=1; parede=dt<-.012||(c&&gTrat&&q.y>.3&&gR>0.&&preparo(q)<.004&&q.y<nivel(q)+.012); if(!parede) pd=q-m.n*.02; } if(id==3) tipo=gX&&c&&q.y<-.42?5:3; if(id==13) tipo=4; }
  if(id==10) tipo=2;
  if(tipo==1) denteCor(pd,c,face,m); if(tipo==2) polpaCor(q,m,true); if(tipo==3) gengivaCor(p,g,face,m); if(tipo==4) ossoCor(p,dt,g,m); if(tipo==5){ m.cor=vec3(.62,.40,.27)*(.8+.4*ruido(p*30.)); m.rug=.6; }
  if(id==11){ m.cor=vec3(.4,.2,.07); m.sssD=vec3(.03); gK=1.; gH=.035; } if(gK>0.) carieCor(q,gH,m,gK); if(id==11){ m.cor=mix(vec3(.030,.012,.006),vec3(.125,.050,.018),ss(.35,.7,fbm(q*8.,3)))*(.45+.25*ruido(q*34.)); m.molhado=0.; m.rug=.85; }
  if(tipo==1&&face){ float rs=riscos(q.xy); m.cor*=1.+.085*rs; m.n=inclina(m.n,vec2(.7,.5)*rs*.10); m.rug=clamp(m.rug+.26*(ruido(q*5.+3.)-.5)+.10*abs(rs),.12,.8); if(c&&gCv>0.) m.molhado=max(m.molhado,gCv*.8*ss(.16,.02,min(buraco(q),preparo(q)))); vec2 u=rot(.6)*q.xy,v2=rot(-.35)*q.xy; m.n=inclina(m.n,vec2(.8,.5)*((ruido(vec3(u.x*190.,u.y*5.,1))-.5)*.05+(ruido(vec3(v2.x*150.,v2.y*4.,7))-.5)*.04)+(vec2(ruido(q*3.1),ruido(q*3.1+5.))-.5)*.05); }
  if(tipo==3&&face) m.cor*=mix(.75,1.,ss(CRISTA(p),CRISTA(p)+.05,q.y));
  if(tipo==2&&gX&&c) m.emis+=m.cor*.03;
  if(id==2){ if(parede){ float r=gTrat?60.:26.; m.n=normalize(m.n+(vec3(ruido(q*r),ruido(q*r+7.),ruido(q*r+13.))-.5)*(gTrat?.10:.75)); }
    else { float top=ss(.55,.95,q.y); m.n=normalize(m.n+(vec3(ruido(q*13.),ruido(q*13.+7.),ruido(q*13.+13.))-.5)*.16*top+(ruido(q*vec3(4,34,4))-.5)*.035); m.rug=max(.15,m.rug-.05); m.cor=mix(m.cor,mix(vec3(.80,.655,.43),vec3(.77,.72,.60),ss(.0,.75,q.y+.15*(ruido(q*3.)-.5))),c?.75:.96)*(.90+.16*ruido(q*vec3(3,9,3))); m.molhado=.75; 
      float vale=ss(.012,.05,abs(oclusal(q.x,q.z,.16)-oclusal(q.x,q.z,.04))); if(q.y>.6&&!(c&&gR>.9&&preparo(q)<.02)) m.cor*=mix(vec3(1),vec3(.80,.68,.52),vale*.8); } m.molhado=max(m.molhado,gCv); return m; }
  if(id==3&&tipo==3){ vec2 v=voronoi(p*13.); m.n=normalize(m.n+(vec3(ruido(p*26.),ruido(p*26.+5.),ruido(p*26.+9.))-.5)*.22+normalize(vec3(p.x-.3,.1,p.z))*.10*ss(.35,.0,v.x)); return m; }
  if(tipo>0||id==11) return m;
    vec3 z=p-(id>=15?gPl:gBro&&(!gSer||p.x-gPb.x<-.2||id==4||id==6||abs(p.x-gPb.x)<.1)?gPb:gPs);
  if(id==4){ float v=voronoi(p*30.).x; m.metal=1.; m.cor=mix(vec3(.42,.40,.37),vec3(.75,.72,.66),v); m.rug=.38; return m; }
  if(id==5){ m.metal=1.; m.cor=vec3(.72,.71,.69); m.rug=.18; if(gBro&&z.y>.62&&z.y<.70) m.cor=vec3(.10,.35,.75); return m; }
  if(id==6){ m.metal=1.; m.cor=vec3(.70,.705,.71); m.rug=.27+.05*ruido(vec3(z.y*90.,atan(z.z,z.x)*2.,0)); float l=ss(.012,.0,abs(z.y-2.32)); m.cor*=1.-.7*l; return m; }
  if(id==7){ m.cor=vec3(.03,.03,.034); m.rug=.32; return m; }
  if(id==8){ m.cor=vec3(.035,.035,.04); m.rug=.28; return m; }
  if(id==16){ m.cor=vec3(.045,.048,.055); m.rug=.42; m.emis=gCura*vec3(.05,.22,1.3)*exp(-max(z.y-.03,0.)*13.); return m; }
  if(id==14){ m.cor=vec3(.84,.755,.60); m.rug=.25; m.sss=.9; m.sssD=vec3(.06,.04,.03); m.molhado=.4; return m; }
  if(id==15){ m.cor=vec3(.1,.15,.3); m.rug=.1; m.emis=gCura*vec3(.5,1.6,7.); return m; }
  return m; }
Mat material(vec3 p,vec3 d,int id){ Mat m=material_(p,d,id); if(id<4||id==10||id==13){ float q=dot(p.xy-vec2(-.5,.9),vec2(.50,-.62)); m.cor*=mix(1.05,.50,ss(.0,2.3,q)); } if(gX&&id!=10) m.sss=0.; if(gVeu){ gVeu=false; m.cor*=gVt; m.emis=m.emis*gVt+gVc; } return m; }
// ---------- câmera, luz e fundo ----------
float K(float t,float a,float b){ return ss(a,b,t); }
Camera camera(float t){ prepara(t); float g=mix(.56,.26,K(t,9.,13.2)); g=mix(g,-.30,K(t,13.,17.2)); g=mix(g,-.44,K(t,17.,20.6)); g=mix(g,.50,K(t,20.4,22.7)); g=mix(g,.30,K(t,22.7,25.)); g=mix(g,.14,K(t,25.,27.6));
  float a=mix(.50,.38,K(t,9.,12.5)); a=mix(a,.30,K(t,13.,17.)); a=mix(a,.17,K(t,17.,20.6)); a=mix(a,.20,K(t,20.6,22.6)); a=mix(a,.34,K(t,22.6,24.)); a=mix(a,.46,K(t,25.,27.4));
  float h=mix(3.5,2.3,K(t,9.,12.8)); h=mix(h,2.55,K(t,13.,15.)); h=mix(h,2.3,K(t,14.8,17.)); h=mix(h,6.15,K(t,16.7,18.5)); h=mix(h,6.45,K(t,18.5,22.4)); h=mix(h,3.5,K(t,22.3,23.6)); h=mix(h,3.1,K(t,24.,27.4));
  float y=mix(.70,.80,K(t,9.,12.8)); y=mix(y,.60,K(t,13.,16.8)); y=mix(y,-.42,K(t,16.7,18.5)); y=mix(y,-.45,K(t,19.,22.3)); y=mix(y,.78,K(t,22.3,23.6));
  float f=24.,D=h*.5/tan(radians(f*.5)); vec3 al=vec3(.0,y-.03*h,0); vec3 o=al+D*vec3(sin(g)*cos(a),sin(a),cos(g)*cos(a)); o+=.006*vec3(sin(t*1.3),cos(t*1.7),0); vec3 w=normalize(al-o); float ff=dot(vec3(al.x,al.y,-.02)-o,w); return Camera(o,al,f,mix(.115,.10,ss(2.5,5.,h)),ff,0.); }
int nLuzes(){ return gCura>0.?3:2; }
Luz luz(int i){ if(i==0) return luzPara(LUZ1,vec3(0,.3,0),vec2(.95,.95),vec3(26.5,22.4,17.2)*mix(1.,.45,gCura)); if(i==1) return luzPara(vec3(3.6,4.7,-4.2),vec3(0,.6,-.4),vec2(1.2,.9),vec3(9,13,18.5)*mix(1.,.6,gCura)); return luzPara(gPl+vec3(0,-.02,0),gPl+vec3(.05,-1.,-.02),vec2(.42),vec3(.9,3.4,17)*gCura); }
vec3 ambiente_(vec3 d){ vec3 c=mix(vec3(.003,.009,.012),vec3(.013,.038,.044),ss(-.6,.5,d.y+.35*d.x)); return d.z>0.?mix(c,vec3(.065,.072,.085)+vec3(1.5,1.42,1.28)*ss(.34,.04,abs(d.x+.10+.55*(d.y+.25)))*ss(-.75,-.45,d.y)*ss(.35,.05,d.y),ss(0.,.6,d.z)):c; }
vec3 ambiente(vec3 d){ vec3 c=ambiente_(d); if(gVeu){ gVeu=false; c=c*gVt+gVc; } return c; }
vec4 ancora(int i){ prepara(uT); float t=uT; vec4 r=vec4(0,0,0,1); if(i==0) r.xyz=vec3(-.44,1.08,0); if(i==1) r.xyz=vec3(.56,.58,0); if(i==2) r.xyz=vec3(eixo(1.,-.8),-.8,0); if(i==3) r=vec4(.0,.62,0,t>11.&&t<24.6); if(i==4) r=vec4(gPb+vec3(0,.3,.1),t>23.1&&t<25.15); if(i==5) r=vec4(-.2,mix(.55,1.,gR),0,t>25.45&&t<26.3); if(i==6) r=vec4(gPl+vec3(-.3,.1,.4),t>26.62&&t<27.2); if(i>6) r.w=0.; return r; }
// o véu soma luz sem albedo; entra no albedo do filtro para não riscar os contornos
#define main principal
#include "integrador.glsl"
#undef main
void main(){ gVA=vec3(0); principal(); if(uModo==0) oAlb.rgb+=gVA*1.3; }
