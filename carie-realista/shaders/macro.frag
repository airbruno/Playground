// Causa, diagnóstico e tratamento da cárie (roteiro-tecnico.md) no estilo macro (../style-macro.md): fileira em diagonal (A), close da coroa (B) e corte (C).
#include "comum.glsl"
#include "macro_tempos.glsl"
#define QUIQUES 3
#define LIMITE 7.0
#define EPS 2e-3
#define PASSO .80
#define PASSOS 120
#define CAIXA_MIN vec3(-9,-3.6,-3.2)
#define CAIXA_MAX vec3(5,gTeto,gFrente)
const float ZC=-.28,PASSOX=2.05;
float gTeto=5.,gFrente=3.; bool gPrim=false,gFundo=false,gCorte=false;
int gS_; float gU,gUn; // // plano atual, tempo dentro dele, fração
float gW,gFi,gDq,gGel,gAdes,gFrio,gSel,gMar,gSeco,gPapel; bool gPino,gSonda,gPol,gEsp; // mancha, placa, dique, gel ácido, adesivo, frio, remoção seletiva, marcas da mordida, secagem
float gA,gE,gC,gD,gBat,gL,gR,gAc,gBa,gLuzAz; // abertura vista de cima, lesão no esmalte, na dentina, dor, batida, limpeza, resina, ácido, bactérias, luz azul
bool gBro,gSer,gEsc; vec3 gPb,gPe; vec4 gCu[4]; vec3 gPos[13]; float gVi[13];
// ---------- anatomia (mesma do dente.frag) ----------
float cusp(vec2 q,vec2 c,float h){ q-=c; return h-.72*sqrt(dot(q,q)+.018); }
float oclusal(float x,float z,float k){ vec2 q=vec2(x,z-ZC); float h=cusp(q,vec2(-.50,.40),1.36); h=smax(h,cusp(q,vec2(.47,.42),1.33),k); h=smax(h,cusp(q,vec2(-.48,-.46),1.36),k); h=smax(h,cusp(q,vec2(.46,-.44),1.34),k); return smax(h,cusp(q,vec2(.86,-.02),1.16),k); }
float perfil(float y){ return mix(.76,1.,ss(-.25,.50,y))-.20*ss(.55,1.35,y); }
float eixo(float s,float y){ float u=clamp(-y/2.1,0.,1.2); return s*(.40+.27*u-.24*u*u*u); }
float lado(vec3 p){ vec2 q=vec2(p.x/1.015,(p.z-ZC)/.95); q*=q; return (sqrt(sqrt(dot(q,q)+.0006))-perfil(p.y))*.92; }
float raizes(vec3 p){ float s=p.x<0.?-1.:1.,u=clamp((.1-p.y)/2.2,0.,1.); vec2 q=vec2(p.x-eixo(s,p.y),(p.z+.17)*.62); return smax((length(q)-mix(.37,.13,u*u*.4+u*.6))*.93,-p.y-2.08,.22); }
float dente(vec3 p){ if(p.y>1.75) return p.y-1.42; if(p.y<-.62) return raizes(p); float c=lado(p); if(c>.40&&p.y>-.1) return c; c=smax(c,(p.y-oclusal(p.x,p.z,.07))*.80,.17); if(p.y>.45) return c; c=smax(c,-(p.y+.34)+.10*cos(p.x*3.),.30); return smin(c,raizes(p)+.25*ss(.1,.45,p.y),.20); }
float juncao(vec3 p){ float e=.215*ss(-.12,.62,p.y); return smax(lado(p)+e*1.02,(p.y-oclusal(p.x,p.z,.22)+.245)*.8,.16); }
float polpa(vec3 p){ float s=p.x<0.?-1.:1.,w=1.+.16*gD+.16*gD*gBat; float d=sdElips(p-vec3(0,.09,-.12),vec3(.43*(.6+.4*w),.17*(.6+.4*w),.36)); d=smin(d,sdTubo(p,vec3(s*.29,.14,-.07),vec3(s*.36,.32,-.06),.135*w,.075*w),.15); float u=clamp(-p.y/2.1,0.,1.); return smin(d,smax((length(vec2(p.x-eixo(s,p.y),(p.z+.04)*.7))-mix(.125,.05,u)*w),max(-p.y-2.0,p.y-.1),.03),.10); }
float gengiva(vec3 p,float dt){ if(p.y>1.05) return (p.y-.62)*.74; float a=abs(p.x),i=ss(.50,1.02,a); float h=mix(-.02,.36,i*i)+.17*exp(-max(lado(p),0.)*5.5)*(1.-i*i); float f=max(p.z-.62,0.); float g=p.y-h+.62*f*f/(f+.35)-.10*cos(p.x*3.065)*ss(.55,1.2,p.z)+.05*(ruido(vec3(p.x*1.6,p.y*1.6,p.z*1.6)+3.)-.5); g=smax(g,-(dt-.012),.12); return smax(g,-p.z-1.9,.45)*.74; }
// ---------- lesão ----------
float nv(vec3 p){ return mix(.50,1.42,gR)+.03*sin(p.x*9.+gR*9.); }
float buraco(vec3 p){ if(gCorte){ if(gE<.01) return 9.; float n=ruido(p*7.)-.5; float r=sdTubo(p,vec3(0,1.12,0),vec3(.01,1.-.12*gE-.09*gE,-.04),.10*gE+.05*gC,.12*gE+.05*gC)+.05*n*gE;
    if(gC>.01){ float j=juncao(p),q=length(vec2(p.x-.01,(p.z+.08)*.95))/(.50*gC+.01),h=.18*gC*(1.-q*q),l=max(j-.012,-j-h)*.8; if(q>1.) l=max(l,(q-1.)*.4*gC); l=smin(l,sdElips(p-vec3(.01,.70-.08*gC,-.08),vec3(.27,.22,.26)*gC+.01),.10); r=smin(r,l+.07*n*gC,.07); } if(gSel>.01){ float b=sdCaixa(p-vec3(.0,1.06,-.05),vec3(.34,.42,.34)*(.4+.6*gSel),.10)+.02*n; r=smin(r,b,.08); } return r; }
  if(gA<.01) return 9.; float n=ruido(p*5.+2.)-.5,n2=ruido(p*13.)-.5; float r=sdTubo(p,vec3(-.02,1.35,.02),vec3(.02,.60,-.12),mix(.05,.33,gA)+.03*gL,mix(.02,.25,gA)+.03*gL)+(.16*n+.05*n2)*gA*(1.-.85*gL); if(gR>0.) r=smax(r,nv(p)-p.y,.05); return gR>.995?9.:r; }
float cil(vec3 p,vec3 a,vec3 b,float r,float f){ vec3 d=b-a; float l=length(d); d/=l; float h=dot(p-a,d); vec2 q=vec2(length(p-a-d*h)-r,abs(h-l*.5)-l*.5)+f; return min(max(q.x,q.y),0.)+length(max(q,0.))-f; }
vec2 mn(vec2 a,vec2 b){ return a.x<b.x?a:b; }
float poros(vec3 P,float dt){ vec3 q=P*vec3(4.6,4.2,2.2)+.7*vec3(ruido(P*3.),ruido(P*3.+4.),ruido(P*3.5+9.)); float v=voronoi(q).x; return (v-.40+.16*ruido(P*2.3+3.)+1.2*ss(.20,.06,dt))*.17; } // <0 dentro do poro
vec3 local(vec3 P,out float i){ i=clamp(round(P.x/PASSOX),-4.,2.); vec3 p=P; if(!gCorte){ p.z+=.045*P.x*P.x*step(P.x,0.)+.03*P.x*P.x*step(0.,P.x); } p.x-=i*PASSOX; if(i!=0.) p.x=-p.x; return p; }
vec2 coisas(vec3 P){ vec2 r=vec2(9,0);
  if((gBa>0.||gAc>0.)){ float b=sdCaixa(P-vec3(0,1.1,-.25),vec3(.85,.35,.75),.1); if(b>.25) r=vec2(b,20); else { if(gBa>0.) for(int i=0;i<13;i++) if(gVi[i]>.02){ float k=gVi[i]*(.055+.022*h11(float(i)*3.3)),a=float(i)*1.9; vec3 q=P-gPos[i],e=vec3(cos(a),0,sin(a))*k*.72; r=mn(r,vec2(smin(length(q-e)-k,length(q+e)-k,k*.35),20)); }
      if(gAc>0.) r=mn(r,vec2(max(P.y-mix(.70,1.13,gAc)-.012*sin(P.x*14.+uT*5.)-.012*sin(P.z*17.-uT*4.),length((P.xz-vec2(0,-.25))*vec2(1,1.02))-.74)*.8,21)); } }
  for(int i=0;i<4;i++) if(gCu[i].w>.01){ vec3 q=P-gCu[i].xyz; float s=.21*gCu[i].w,b=length(q)-s*1.8; if(b>.2){ r=mn(r,vec2(b,22)); continue; } float a=float(i)*1.7+gCu[i].y*1.5; q.xy=rot(a)*q.xy; q.yz=rot(a*.7+.5)*q.yz; r=mn(r,vec2(sdCaixa(q,vec3(s),.035)+.012*(ruido(q*24.)-.5),22)); }
  if(gBro){ vec3 p=P-gPb; p.xy=rot(.42)*p.xy; float b=length(p-vec3(0,.10,0))-.135; if(b<.05) b+=.018*sin(atan(p.z,p.x)*8.+p.y*22.+uT*70.); r=mn(r,vec2(b*.75,gPol?26:4)); r=mn(r,vec2(cil(p,vec3(0,.1,0),vec3(0,1.2,0),.06,.01),5)); float h=cil(p,vec3(0,1.0,0),vec3(0,1.75,0),.36,.09); h=smin(h,sdTubo(p,vec3(.1,1.5,0),vec3(3.6,2.7,-.2),.25,.34),.16); r=mn(r,vec2(h,6)); }
  if(gSer){ vec3 p=P-gPb; p.xy=rot(.55)*p.xy; float a=sdTubo(p,vec3(0,.04,0),vec3(0,1.1,0),.05,.10); r=mn(r,vec2(a,5)); r=mn(r,vec2(cil(p,vec3(0,1.0,0),vec3(0,4.,0),.26,.05),8)); }
  if(gLuzAz>0.){ vec3 p=P-vec3(.55,2.05,.2); p.xy=rot(.42)*p.xy; r=mn(r,vec2(cil(p,vec3(0),vec3(0,.10,0),.36,.03),15)); r=mn(r,vec2(cil(p,vec3(0,.07,0),vec3(0,3.5,0),.40,.05),8)); }
  if(gFi>0.){ float i; vec3 p=local(P,i); float alvo=gS_==1?0.:-1.; if(i==alvo){ float n=fbm(p*5.,2),m=gS_==1?length((p-vec3(0,.95,-.15))*vec3(1.,.9,1.))-.80:length(p-vec3(-.15,.35,.65))-.72; float th=.075*gFi*ss(-.02,-.34,m+1.0*(n-.45)); float f=dente(p)-th+.012+.010*(ruido(p*15.)-.5)*gFi; r=vec2(smin(f,r.x,.05),r.x<f&&int(r.y)!=20?int(r.y):20); } }
  if(gGel>0.){ float b=length(P-vec3(0,.95,-.05))-.8; if(b>.2) r=mn(r,vec2(b,28)); else { float h=buraco(P),dt=dente(P); r=mn(r,vec2(smax(smax(abs(h-.02)-.07*gGel,dt-.05*gGel+.02*(ruido(P*9.)-.5),.04),-(dt+.17),.04)*.8,28)); } }
  if(gPino){ vec3 p=P-gPb; p.xy=rot(.50)*p.xy; r=mn(r,vec2((length(p*vec3(1,.8,1))-.10+.03*(ruido(p*34.)-.5))*.7,29)); r=mn(r,vec2(sdTubo(p,vec3(0,.05,0),vec3(0,.7,0),.03,.045),25)); r=mn(r,vec2(sdTubo(p,vec3(0,.7,0),vec3(0,4.,0),.09,.12),29)); }
  if(gSonda){ vec3 p=P-gPb; p.xy=rot(.62)*p.xy; float a=min(length(p)-.062,sdTubo(p,vec3(0),vec3(.10,.75,0),.026,.045)); a=smin(a,sdTubo(p,vec3(.10,.75,0),vec3(-.15,1.6,0),.045,.075),.05); a=min(a,cil(p,vec3(-.15,1.6,0),vec3(-.2,4.5,0),.13,.03)); r=mn(r,vec2(a,5)); }
  if(gFrio>0.){ vec3 p=P-gPe; r=mn(r,vec2((length(p*vec3(1,1.1,1))-.21+.05*(ruido(p*17.)-.5)+.02*(ruido(p*41.)-.5))*.7,30)); p.xy=rot(.35)*p.xy; float a=min(sdTubo(p,vec3(-.17,.02,0),vec3(-.10,2.8,0),.035,.09),sdTubo(p,vec3(.17,.02,0),vec3(.10,2.8,0),.035,.09)); r=mn(r,vec2(a,5)); }
  if(gPapel>-1.){ vec3 p=P-vec3(0,1.36+gPapel,-.22); p.y+=.035*cos(p.x*5.); r=mn(r,vec2(sdCaixa(p,vec3(2.6,.014,.42),.01)*.8,31)); }
  if(gEsp){ vec3 p=P-gPe; p.xy=rot(.65)*p.xy; p=vec3(p.x,p.z,-p.y); p.yz=rot(.12)*p.yz; float a=cil(p,vec3(0,-.03,0),vec3(0,.05,0),.50,.02); r=mn(r,vec2(a,p.y>.035&&length(p.xz)<.45?32:5)); r=mn(r,vec2(sdTubo(p,vec3(.45,0,0),vec3(4.5,-.4,0),.06,.13),5)); }
  if(gEsc){ vec3 p=P-gPe; p.xy=rot(-.10)*p.xy; p.yz=vec2(dot(p.yz,vec2(.975,.222)),dot(p.yz,vec2(-.222,.975))); float b=sdCaixa(p-vec3(.3,.5,0),vec3(1.4,.75,.5),.1); if(b>.3) r=mn(r,vec2(b,24)); else { vec3 q=p; float sx=.17,sz=.17; vec2 id=vec2(clamp(round(q.x/sx),-4.,4.),clamp(round(q.z/sz),-1.,1.)); q.x-=id.x*sx; q.z-=id.y*sz; q.x+=.05*sin(uT*22.)*(1.-q.y)*(1.-q.y); r=mn(r,vec2((cil(q,vec3(0),vec3(0,.72,0),.074,.02)+.006*sin(atan(q.z,q.x)*9.))*.8,int(id.x+id.y+20.)%2==0?24:26)); }
    float h=sdCaixa(p-vec3(.0,.82,0),vec3(.92,.11,.33),.10); h=smin(h,sdTubo(p,vec3(.8,.84,0),vec3(4.5,1.7,.2),.13,.20),.15); r=mn(r,vec2(h,25));
    vec3 f=p; if(sdCaixa(f,vec3(1.,.22,.55),.1)<.2){ float pa=9.; for(int i=0;i<14;i++){ float a=float(i); vec3 c=vec3(.75*(h11(a*1.7)-.5),+.05+.13*h11(a*2.9),.62*(h11(a*4.1)-.3)); pa=smin(pa,length(f-c)-.06-.07*h11(a*5.3),.17); } r=mn(r,vec2(pa*.9,23)); } }
  return r; }
vec2 mapa(vec3 P){ float i; vec3 p=local(P,i); bool c=i==0.; float d=dente(p),dt=d; vec2 r;
  if(c&&p.y>.2) d=smax(d,-buraco(p),.035);
  float g=gengiva(p,dt);
  if(gCorte){ float cr=mix(.1,-.46-.10*cos(p.x*6.129),ss(.30,.62,abs(p.x))); if(dt<.3||p.z<.1){ if(p.z>-.6){ float w=polpa(p); d=smax(d,-(w-.004),.02); r=vec2(smax(d,p.z,.03),1); r=mn(r,vec2(smax(w+.012,p.z-.035,.09),10)); } else r=vec2(d,1); } else r=vec2(max(d,p.z),1);
    float b=smax(max(p.y-cr,-(dt-.05)),p.z+.01,.05); if(b<.06&&p.z>-.35) b=smax(b,-poros(P,dt),.04); r=mn(r,vec2(b*.85,13)); g=smax(max(g,cr+.015-p.y),p.z-.01,.07); r=mn(r,vec2(g,3)); }
  else { r=vec2(d,1); if(gDq>0.){ float l=max(lado(p),0.); g=smax((P.y-.12-.20*exp(-l*7.)+(1.-gDq)*1.2*0.)*.75,-(dt-.01),.03); r=mn(r,vec2(g,27)); } else r=mn(r,vec2(g,3)); }
  return mn(r,coisas(P)); }
bool opaco(int id){ return true; }
#define intersecta intersecta_
#include "marcha.glsl"
#undef intersecta
bool intersecta(vec3 o,vec3 d,float tmax,out float t,out int id){ gFundo=gPrim; gPrim=false; return intersecta_(o,d,tmax,t,id); }
// ---------- materiais ----------
vec3 r3(vec3 p){ return vec3(ruido(p),ruido(p+7.3),ruido(p+13.1))-.5; }
void podre(vec3 p,inout Mat m,float k){ vec3 q=p; q.xy=rot(.7)*q.xy; q.yz=rot(.6)*q.yz; float n=fbm(q*8.+.6*fbm(q*5.+3.,2),4),n2=fbm(q*19.+5.,3); vec3 c=mix(vec3(.035,.012,.006),vec3(.30,.105,.022),ss(.32,.62,n)); c=mix(c,vec3(.62,.30,.07),ss(.52,.72,n2)*.45); m.cor=mix(m.cor,c,k); m.rug=mix(m.rug,.30,k); m.molhado=max(m.molhado,k); m.sssD=mix(m.sssD,vec3(.05,.02,.01),k); m.n=normalize(m.n+(r3(q*13.)*.5+r3(q*31.+4.)*.25)*k); }
Mat material(vec3 P,vec3 d,int id){ Mat m=matPadrao(normalSdf(P,id==1?.004:.003)); float i; vec3 p=local(P,i); bool c=i==0.;
  if(id==1){ float dt=dente(p); bool face=gCorte&&P.z>-.035&&dt<-.004; float n=fbm(p*vec3(5,1.6,5),2); vec3 mar=mix(vec3(.72,.55,.37),vec3(.83,.755,.66),ss(-.05,.75,p.y+.2*(n-.5))); m.sss=1.; m.sssD=vec3(.13,.095,.07); m.molhado=.9; m.rug=.24;
    if(!face){ m.cor=mar*(.95+.1*n); { float vl=ss(.012,.06,abs(oclusal(p.x,p.z,.16)-oclusal(p.x,p.z,.04))); if(p.y>.55) m.cor*=mix(vec3(1),vec3(.86,.74,.58),vl*.8); } float st=ruido(vec3(atan(p.x,p.z-ZC)*11.,p.y*1.3,2)); m.n=normalize(m.n+.20*(st-.5)*vec3(m.n.z,0,-m.n.x)+r3(p*3.)*.05); if(p.y<-.1) m.cor=mix(m.cor,vec3(.74,.55,.34),.8); }
    else { float j=juncao(p),r=ss(.012,-.012,-j); float fi=ruido(vec3((p.x-.3*sign(p.x)*step(p.y,0.))*34./(1.+p.y*p.y*.2),p.y*3.,3)); vec3 dn=mix(vec3(.76,.47,.20),vec3(.86,.61,.32),n)*(.93+.14*fi); m.cor=(p.y>-.12&&j>0.)?vec3(.90,.87,.82)*(.97+.05*sin(j*60.)):dn; if(p.y<-.1) m.cor=mix(dn,vec3(.80,.60,.36),.4); m.sssD=j>0.?vec3(.12,.10,.08):vec3(.06,.035,.018); m.rug=.34; m.molhado=.55; m.n=normalize(m.n+r3(p*vec3(9,5,9))*.10); 
      if(c&&gE>0.&&p.y>.2){ float h=buraco(p); m.cor=mix(m.cor,vec3(.97,.96,.93),ss(.24*gE,.05,h)*step(0.,j)*.8); float al=ss(.26*max(gC,.3*gE),.0,h+.10*(n-.5))*mix(1.,ss(.62,.46,p.y),gSel); m.cor=mix(m.cor,vec3(.52,.22,.05),al*(j<0.?.85:.35)); podre(p,m,ss(.075,.02,h+.05*(ruido(p*13.)-.5))*gE*(1.-gSel)); if(gSel>0.) m.cor=mix(m.cor,vec3(.32,.14,.045),ss(.13,.02,h+.06*(n-.5))*ss(.62,.50,p.y)*gSel); } }
    if(c&&p.y>.2&&!face&&(gCorte?gE:gA)>.01){ float h=buraco(p); float k=dt<-.02?1.:0.; if(gCorte){ podre(p,m,k*gE*(1.-gSel)); if(gSel>0.&&k>0.) m.cor=mix(vec3(.86,.66,.40),vec3(.27,.115,.035)*(.6+.9*fbm(p*9.,3)),ss(.63,.50,p.y+.07*(fbm(p*6.,2)-.45))); } else { vec3 den=vec3(.88,.70,.45); if(dt<-.02) m.cor=mix(m.cor,den,ss(-.02,-.14,dt)); float s=(1.-gL)*gA; m.cor=mix(m.cor,vec3(.60,.33,.12),ss(.10,.0,h)*(1.-k)*s*.75); podre(p,m,k*s*ss(-.01,-.06,dt)); if(k>0.) m.cor=mix(m.cor,vec3(.56,.31,.12)*(.8+.4*fbm(p*9.,2)),gL*gA*ss(.86,.68,p.y)*.8); if(gR>0.&&k>0.&&p.y<nv(p)+.02){ m.cor=vec3(.91,.85,.76); m.molhado=1.; m.rug=.15; } } }
    if(!face&&gW>0.&&c){ float w=length((p-vec3(.0,.86,.32))*vec3(1.15,1.05,.8))+.34*(fbm(p*6.,3)-.45); float k=ss(.40,.20,w)*gW*(.80+.35*fbm(p*vec3(9,4,9)+5.,2)); m.cor*=mix(vec3(1),vec3(.86,.80,.70),gW*.8); m.cor=mix(m.cor,vec3(1.,1.,.985),k*.97); m.rug=mix(m.rug,.65,k); m.molhado*=1.-.8*k*gSeco; m.sssD=mix(m.sssD,vec3(.02),k); }
    if(gSeco>0.&&gS_==5) m.molhado*=1.-.75*gSeco;
    if(c&&gMar>0.){ float q=min(min(length(p.xz-vec2(-.42,.30+ZC)),length(p.xz-vec2(.40,.32+ZC))),min(length(p.xz-vec2(-.15,.05+ZC)),length(p.xz-vec2(.38,-.32+ZC))))+.05*(ruido(p*20.)-.5); m.cor=mix(m.cor,vec3(.02,.06,.45),ss(.11,.07,q)*gMar*step(.6,p.y)); }
    if(c&&gAdes>0.&&dt<-.02&&!face) { m.molhado=1.; m.rug=.08; m.cor*=vec3(1.02,.97,.80); }
    if(c&&gLuzAz>0.) m.emis+=vec3(.01,.07,.42)*gLuzAz*ss(.4,1.2,p.y); return m; }
  if(id==3){ float n=fbm(p*2.6,3),dt=dente(p); m.cor=mix(vec3(.66,.115,.155),vec3(.80,.23,.265),ss(.25,.75,n)); m.cor=mix(m.cor,vec3(.86,.33,.35),ss(.25,.02,dt)*.5); m.sss=1.; m.sssD=vec3(.17,.045,.035); m.rug=.36; m.molhado=1.; float mi=ss(.35,.65,ruido(P*2.1+4.)); m.n=normalize(m.n+r3(P*3.2)*.22+r3(P*26.)*.13*mi+r3(P*vec3(9,30,9))*.10*mi); if(gCorte&&P.z>-.05){ float v=ss(.80,.9,ruido(P*46.)); m.cor=mix(m.cor,vec3(.95,.62,.62),v*.6); } 
    return m; }
  if(id==10){ float n=ruido(p*6.); vec3 a=mix(vec3(.62,.10,.10),vec3(.76,.20,.18),n),b=mix(vec3(.55,.0,.018),vec3(.80,.012,.03),n); m.cor=mix(a,b,gD); float v=fbm(p*vec3(26,7,26)+3.,3); m.cor*=mix(vec3(.80,.62,.62),vec3(1.12),ss(.28,.62,v)); m.sss=1.; m.sssD=vec3(.12,.02,.015); m.molhado=1.; m.rug=.3; m.n=normalize(m.n+r3(p*8.)*.25); m.emis=gD*gBat*vec3(.30,.01,.012)*(.4+n); return m; }
  if(id==13){ float n=fbm(P*5.,3),w=poros(P,dente(p)); m.cor=mix(vec3(.80,.66,.45),vec3(.90,.80,.63),n)*mix(vec3(.72,.50,.36),vec3(1),ss(-.03,.03,min(w,P.z+.09))); m.sss=.9; m.sssD=vec3(.06,.04,.025); m.rug=.45; m.molhado=.45; m.n=normalize(m.n+r3(P*20.)*.25); return m; }
  if(id==20){ m.cor=mix(vec3(.70,.60,.22),vec3(.86,.80,.52),fbm(P*7.,2)*1.3-.1); m.sss=1.; m.sssD=vec3(.06,.05,.025); m.molhado=1.; m.rug=.25; m.n=normalize(m.n+r3(P*22.)*.16); return m; }
  if(id==27){ m.cor=vec3(.20,.17,.55); m.sss=.6; m.sssD=vec3(.05,.05,.09); m.rug=.42; m.n=normalize(m.n+r3(P*vec3(2,1,2))*.06); return m; }
  if(id==28){ m.cor=vec3(.015,.13,.78); m.sss=.8; m.sssD=vec3(.02,.05,.12); m.molhado=1.; m.rug=.1; return m; }
  if(id==29){ m.cor=vec3(.93,.55,.05); m.sss=.6; m.sssD=vec3(.04); m.rug=.4; m.molhado=.4; return m; }
  if(id==30){ float n=ruido(P*30.); m.cor=mix(vec3(.80,.90,.97),vec3(.97),n); m.sss=1.; m.sssD=vec3(.08,.09,.11); m.rug=.8; m.n=normalize(m.n+r3(P*40.)*.6); return m; }
  if(id==31){ m.cor=vec3(.04,.10,.50); m.rug=.6; m.n=normalize(m.n+r3(P*30.)*.15); return m; }
  if(id==32){ m.metal=1.; m.cor=vec3(.93); m.rug=.035; return m; }
  if(id==21){ m.trans=.62; m.ior=1.33; m.absor=vec3(.12,1.9,8.); m.cor=mix(vec3(.90,.42,.02),vec3(.97,.66,.06),ruido(P*5.+uT)); m.sss=1.; m.sssD=vec3(.14,.07,.02); m.molhado=1.; m.rug=.08; m.n=normalize(m.n+r3(P*6.+vec3(0,uT*1.5,0))*.25); return m; }
  if(id==22){ m.cor=vec3(.93,.92,.90); m.sss=1.; m.sssD=vec3(.07,.065,.06); m.rug=.35; m.molhado=.5; m.n=normalize(m.n+(h33(floor(P*38.))-.5)*.55); return m; }
  if(id==23){ m.cor=vec3(.95); m.sss=.8; m.sssD=vec3(.05); m.molhado=1.; return m; }
  if(id==24||id==26){ m.cor=id==24?vec3(.92,.92,.90):vec3(.95,.60,.04); m.rug=.4; m.sss=.6; m.sssD=vec3(.03); return m; }
  if(id==25){ m.cor=vec3(.93,.93,.92); m.rug=.2; m.molhado=.6; m.sss=.6; m.sssD=vec3(.05); return m; }
  if(id==4){ m.metal=1.; m.cor=vec3(.86,.62,.24); m.rug=.28; return m; } if(id==5){ m.metal=1.; m.cor=vec3(.80,.79,.77); m.rug=.2; return m; }
  if(id==6){ m.metal=1.; m.cor=vec3(.80,.80,.80); m.rug=.24; return m; } if(id==8){ m.cor=vec3(.90,.89,.87); m.rug=.22; m.molhado=.7; return m; }
  if(id==15){ m.cor=vec3(.2,.3,.6); m.emis=gLuzAz*vec3(.6,2.,7.); return m; } return m; }
// ---------- roteiro ----------
const vec3 FUNDO=vec3(.135,.375,.325);
float K(float a,float b){ return ss(a,b,gU); }
void cavidade(){ gA=1.; gL=1.; gTeto=4.5; } // preparo pronto, com dentina afetada no fundo
void broca(vec3 a,vec3 b,float v){ gBro=true; gPb=mix(a,b,v)+vec3(.15*sin(gU*8.),.03*sin(gU*13.),.12*cos(gU*8.))*v; }
void escova(float fim){ gTeto=4.; gEsc=true; float f=2.2*(1.-K(-.25,.2))+2.6*K(fim-.4,fim); gPe=vec3(-.20+.30*sin(gU*8.5),.74+.05*cos(gU*8.5)+f,.74+.2*f); }
void prepara(float t){ float tb=floor(t*24.+.5)/24.+2e-3; gS_=19; for(int i=0;i<20;i++) if(tb<S[i+1]){ gS_=i; break; } gU=max(t-S[gS_],0.); // o plano vem do quadro, para o borrão não atravessar o corte
  float D=S[gS_+1]-S[gS_]; gUn=clamp(gU/D,0.,1.); gCorte=gS_==4||gS_>=6&&gS_<=8||gS_==10; gPrim=true;
  gA=gE=gC=gD=gBat=gL=gR=gAc=gBa=gLuzAz=gW=gFi=gDq=gGel=gAdes=gFrio=gSel=gMar=gSeco=0.; gPapel=-9.; gBro=gSer=gEsc=gPino=gSonda=gPol=gEsp=false; gPb=gPe=vec3(0); for(int i=0;i<4;i++) gCu[i]=vec4(0); gTeto=1.5; gFrente=gCorte?.06:3.;
  if(gS_==0) gA=1.-K(.95,1.65); // o buraco volta no tempo
  if(gS_==1){ gBa=1.; gFi=mix(.55,1.,K(0.,2.4)); gAc=K(2.3,3.2); gTeto=3.5; for(int i=0;i<13;i++){ float f=float(i),a=f*2.4,r=.13+.145*sqrt(f)*.95; vec2 q=vec2(cos(a),sin(a)*.95)*r*(1.+.22*gAc); q.y+=ZC+.03; float lv=mix(.70,1.13,gAc); gPos[i]=vec3(q.x,max(oclusal(q.x,q.y,.14)+.05,lv*step(.01,gAc)-.02)+.02,q.y); gPos[i].xz+=.008*vec2(sin(uT*5.+f),cos(uT*4.3+f*2.)); gVi[i]=1.+.10*sin(uT*7.+f*1.7); } float q=K(1.35,1.85); gCu[0]=vec4(.05,mix(3.1,1.32,q)-.15*K(2.,2.6),-.15,mix(1.15,.0,K(1.95,2.75))); }
  if(gS_==2){ gW=K(.55,2.3); gSeco=1.; } if(gS_==3){ gW=mix(1.,.45,K(1.2,3.6)); escova(3.7); }
  if(gS_==4){ gE=mix(.10,1.,K(.9,2.0)); gC=K(2.1,4.0); } if(gS_>=6&&gS_<=8||gS_==10) gE=gC=1.;
  if(gS_==5){ gA=.75; gW=1.; gTeto=4.5; float v=K(1.65,1.95); if(v<.5){ gSer=true; gPb=mix(vec3(-.75,1.75,.55),vec3(-1.6,3.4,.6),v*2.)+vec3(.25*sin(gU*5.),0,.1*cos(gU*5.)); } else { gSonda=true; gPb=mix(vec3(-1.2,3.,.4),vec3(-.27+.06*sin(gU*4.),1.13,.22),K(1.8,2.15)); } gSeco=K(.35,1.5); }
  if(gS_==7){ gFrio=1.; gFrente=.55; gTeto=4.; float d=K(.15,.75),u=K(2.1,2.6); gPe=vec3(-.50,mix(3.2,1.385,d)+1.9*u,-.10); gD=.65*K(.85,1.15)*(1.-K(1.9,2.7)); gBat=pow(.5+.5*sin(gU*13.),2.); }
  if(gS_==8){ gD=K(.0,.3); gBat=pow(.5+.5*sin(gU*2.*PI*2.1-1.),3.); }
  if(gS_==9){ gA=1.; gTeto=4.5; gL=K(.6,2.1); broca(vec3(1.5,2.6,.2),vec3(0,.84,-.02),K(0.,.4)); }
  if(gS_==10){ gSel=1.; gFrente=.4; gTeto=4.5; float v=K(.8,1.25); if(v<1.){ gBro=true; gPb=vec3(.20*sin(gU*7.),.82+.08*cos(gU*7.)+3.*v,-.03); } }
  if(gS_>=11&&gS_<=14){ cavidade(); gDq=1.; }
  if(gS_==12){ gGel=K(.05,.75); gSer=true; float a=-1.2+gU*6.; gPb=vec3(.36*cos(a),1.08,-.05+.34*sin(a))+vec3(0,2.5,0)*K(.85,1.1); }
  if(gS_==13){ gAdes=1.; gPino=true; gPb=vec3(.14*sin(gU*14.),.80+.05*cos(gU*9.),.10*cos(gU*14.)); }
  if(gS_==14){ gAdes=1.; gR=K(.05,.65); float s=K(.62,.82); gSer=s<.99; gPb=mix(vec3(.05,mix(.72,1.12,gR),0.),vec3(2.4,3.4,.2),s); gLuzAz=K(.85,.95); }
  if(gS_==15){ gA=1.; gR=1.; gTeto=4.5; gPapel=mix(1.6,0.,K(0.,.3))+2.6*K(.55,.9); if(gU>.95) gPapel=-9.; gMar=step(.45,gU)*(1.-K(1.0,1.65)); if(gU>.8){ gPol=true; broca(vec3(1.5,3.,.2),vec3(0,1.04,.02),K(.85,1.2)); gPb.xz*=1.6; } }
  if(gS_==16) gFi=K(1.7,3.1); // a doença continua: placa volta no dente ao lado
  if(gS_==17) escova(D+.3);
  if(gS_==18){ gTeto=5.; for(int i=0;i<3;i++){ float f=float(i),u=max(gU-.10*f,0.); gCu[i]=vec4(vec3(-.78+.78*f,1.66-.10*abs(f-1.)+3.2*u*u,-.1),1.); } }
  if(gS_==19){ gTeto=4.; gEsp=true; gPe=mix(vec3(2.8,3.6,-.9),vec3(-.38,1.56,-1.05),K(0.,.45)); } }
Camera camera(float t){ prepara(t); vec3 al; float h,g,a,rl=0.,ab=.17;
  if(gS_==0||gS_==3||gS_>=16){ al=vec3(-.22,.66,0); h=3.75*(1.-.06*gUn); g=.66; a=.56; rl=.26; if(gS_==16){ al.x-=.55; h*=1.12; } }
  else if(gCorte){ rl=0.; if(gS_==4){ al=mix(vec3(0,.30,0),vec3(0,.62,0),K(1.7,3.6)); h=mix(3.9,2.15,K(1.7,3.8)); g=mix(.20,-.10,gUn); a=.22; ab=.09; } else if(gS_==10){ al=vec3(0,.52,0); h=2.45*(1.-.10*gUn); g=-.12; a=.24; ab=.08; } else if(gS_==8){ al=vec3(0,.0,0); h=3.5*(1.-.16*gUn); g=-.10; a=.14; ab=.09; } else { al=vec3(0,-.02,0); h=4.5*(1.-.05*gUn); g=.14; a=.14; ab=.10; } }
  else { al=vec3(0,.93,-.12); h=2.6*(1.-.06*gUn); g=-.12+.05*gUn; a=.78; rl=.14; ab=.10; if(gS_==1){ h=2.35*(1.-.06*gUn); g=.35-.12*gUn; } if(gS_==2){ h=mix(2.7,2.1,gUn); g=.25; a=.62; al.y=.85; } if(gS_==11) h=mix(4.2,3.2,ss(0.,1.,gUn)); }
  float f=24.,D=h*.5/tan(radians(f*.5)); vec3 o=al+D*vec3(sin(g)*cos(a),sin(a),cos(g)*cos(a)); vec3 w=normalize(al-o),rr=normalize(cross(w,vec3(sin(rl),cos(rl),0))),u=cross(rr,w); float foco=dot((gCorte?vec3(0,al.y,0):vec3(0,.95,gEsc?.62:.18))-o,w); o-=u*h*.085; al-=u*h*.085; return Camera(o,al,f,ab,foco,rl); }
// radiografia interproximal: soma a densidade ao longo de z, em uma placa sobre o fundo
vec3 radiografia(vec2 px){ vec2 q=(px-uRes*.5)/uRes.y; q.y-=.055; q=rot(-.035)*q; vec2 b=vec2(.235,.335); float ca=length(max(abs(q)-b+.022,0.))-.022; vec2 z=q-vec2(.008,-.014); float so=length(max(abs(z)-b+.03,0.))-.03; vec3 c=FUNDO*(1.12-.5*dot(q,q))*mix(.55,1.,ss(-.01,.045,so)); if(ca>0.) return c; if(ca>-.009) return vec3(.55,.56,.56);
  float s=0.; const int N=26; float j=rnd(); vec2 p2=vec2(q.x*5.9,q.y*5.9*(1.-.04*gUn)-.12); for(int k=0;k<N;k++){ float zz=mix(-1.25,.68,(float(k)+j)/float(N)),i; vec3 P=vec3(p2,zz),p=local(P,i); float d=dente(p); if(d<0.){ float mu=(juncao(p)>0.&&p.y>-.12)?2.5:1.25; if(polpa(p*vec3(1,1,.55))<0.) mu=.30; if(i==0.&&p.y>.2&&buraco(p*vec3(1,1,.45))<.065) mu=.10; s+=mu; } else if(p.y<-.10-.08*cos(p.x*6.1)&&d>.04) s+=.55+.9*(abs(fbm(P*vec3(5,5,2),3)-.45)*2.2); else if(gengiva(p,d)<0.) s+=.16; }
  s*=1.93/float(N); float I=1.-exp(-s*.62); I=.010+pow(I,2.6)*.80; float v=ss(gU*3.4-.35,gU*3.4-.75,.5-(q.y/b.y)*.5); return vec3(.93,.99,1.)*I*mix(.05,1.,v); }
int nLuzes(){ return gLuzAz>0.?3:2; }
Luz luz(int i){ if(i==0) return luzPara(vec3(-3.2,5.6,4.2),vec3(0,.4,0),vec2(1.5,1.2),vec3(17.5,16.6,15.4)*mix(1.,.34,gLuzAz)); if(i==1) return luzPara(vec3(4.6,4.2,-2.6),vec3(0,.5,0),vec2(1.,1.3),vec3(13,13.6,14)); return luzPara(vec3(.52,1.98,.2),vec3(.1,.9,0),vec2(.3),vec3(2.,9.,44)*gLuzAz); }
vec3 ambiente(vec3 d){ if(gFundo){ vec2 q=gl_FragCoord.xy/uRes-.5; return FUNDO*(1.12-.55*dot(q,q)+.18*q.y)*(gCorte?.86:1.); } float up=d.y*.5+.5; return mix(vec3(.24,.21,.21),vec3(.70,.72,.72),up)+vec3(1.1)*ss(.80,.95,dot(d,normalize(vec3(.55,.35,.75)))); }
vec4 ancora(int i){ return vec4(0); }
#define main principal
#include "integrador.glsl"
#undef main
void main(){ prepara(uT); if(uModo==0&&gS_==6){ gS=uint(gl_FragCoord.x)*1973u+uint(gl_FragCoord.y)*9277u+uint(uAmostra)*26699u+1u; pcg(gS); gS=pcg(gS); oCor=vec4(radiografia(gl_FragCoord.xy+rnd2()-.5),1); oAlb=vec4(1); oNorm=vec4(0,0,1,1); return; } principal(); }
