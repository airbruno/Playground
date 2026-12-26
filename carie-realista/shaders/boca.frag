// Boca humana sintética em close clínico (1 unidade = 1 cm). Volume esparso gerado por gerar_boca.py;
// a pele parte da malha base CC0 do MakeHuman (pessoa que não existe).
#include "comum.glsl"
#include "boca_dados.glsl"
layout(std430,binding=0) readonly buffer B0{ uint W[]; };
layout(std430,binding=1) readonly buffer B1{ uint I[]; };
layout(std430,binding=2) readonly buffer B2{ vec4 DT[]; }; // centro e largura de cada dente
#define CAIXA_MIN vec3(-6.2,-9.1,-9.1)
#define CAIXA_MAX vec3(6.2,6.1,12.)
#define PASSO .95
int gNQ=3; // dentro da boca a 3a rebatida vira probabilidade; a luz que falta entra como emissão fraca
#define QUIQUES gNQ
#define EPS 1.5e-3
// ---------- tempo ----------
float carie(){ return uT>20.?0.:.25*(1.-ss(2.75,3.75,uT)); }       // raio da cavidade
float resina(){ return uT>20.?1.:0.; }
float sai(){ return uT>20.?1.:ss(2.65,3.55,uT); }                   // instrumentos fora
// ---------- volume ----------
float gR,gB,gSai,gCar,gD; vec3 gPo,gEc; // por quadro, calculados em camera()
vec3 vivo(vec3 p){ p.y-=.014*gR*ss(.6,-1.6,p.y)*ss(-6.,0.,p.z); vec3 q=(p-vec3(-.1,-1.,-2.6))/vec3(1.3,1.,2.2); float k=max(1.-dot(q,q)*.45,0.); p.y-=.03*gB*k*k; return p; }
int onde(vec3 p,out bool hi,out bool tj,out ivec3 i,out vec3 f,out float dc){ float me=.59-abs(dot(p-MOLAR,MOLAR_T)); hi=me>0.&&all(greaterThan(p,G1_MIN+.01))&&all(lessThan(p,G1_MIN+vec3(G1_N)*G1_C*8.-.01));
  vec3 mn=hi?G1_MIN:G0_MIN; float B=(hi?G1_C:G0_C)*8.; ivec3 n=hi?G1_N:G0_N; vec3 q=(p-mn)/B; ivec3 c=clamp(ivec3(q),ivec3(0),n-1); uint k=I[(hi?G1_I:0)+c.x+n.x*(c.y+n.y*c.z)]; tj=(k&0x80000000u)!=0u;
  f=q-vec3(c); dc=max(float(k&0xffffu)*(4./65535.)-length(f-.5)*B,hi?.017:.05); if(hi){ vec3 w=min(p-mn,mn+vec3(n)*B-p); dc=min(dc,min(min(w.x,me),min(w.y,w.z))+.012); } f=clamp(f*8.,0.,7.9999); i=ivec3(f); f-=vec3(i); return tj?int(k&0x7fffffffu)*1013:0; }
float volume(vec3 p,out bool hi){ bool tj; ivec3 i; vec3 f; float dc; int b=onde(p,hi,tj,i,f,dc)+i.x*72+i.y*8+i.z; uvec4 u=uvec4(W[b],W[b+8],W[b+72],W[b+80]); vec4 d=mix(vec4(u&0xffffu),vec4(u>>16),f.z); vec2 e=mix(d.xz,d.yw,f.y); return tj?mix(e.x,e.y,f.x)*(1.2/65535.)-.6:dc; }
uint meia(int b,int l){ return (W[b+648+(l>>1)]>>((l&1)<<4))&0xffffu; }
void materia(vec3 p,out float sep,out float aux,out bool hi){ bool tj; ivec3 i; vec3 f; float dc; int b=onde(p,hi,tj,i,f,dc),l=i.x*81+i.y*9+i.z; if(!tj){ sep=.1; aux=.5; return; }
  uvec4 u=uvec4(meia(b,l),meia(b,l+1),meia(b,l+9),meia(b,l+10)),v=uvec4(meia(b,l+81),meia(b,l+82),meia(b,l+90),meia(b,l+91)); vec4 pa=vec4((1.-f.y)*(1.-f.z),(1.-f.y)*f.z,f.y*(1.-f.z),f.y*f.z),pb=pa*f.x; pa*=1.-f.x; uint ms=hi?63u:255u; int sh=hi?6:8;
  sep=(dot(vec4(u&ms),pa)+dot(vec4(v&ms),pb))*(.2/float(ms))-.1; aux=(dot(vec4(u>>sh),pa)+dot(vec4(v>>sh),pb))*(hi?.5/1023.:1./255.); }
// ---------- instrumentos ----------
const vec3 PONTA=MOLAR+vec3(-.02,-.10,.03), EC=vec3(-1.40,.25,-.6);
float sonda(vec3 p){ p-=gPo; const vec3 b=vec3(-.12,.26,.16),c=vec3(-.42,.46,.85),e=vec3(-1.95,.30,3.6),g=vec3(-1.5,-6.2,12.); return min(min(sdTubo(p,vec3(0),b,.006,.018),sdTubo(p,b,c,.018,.030)),min(sdTubo(p,c,e,.030,.050),sdTubo(p,e,g,.075,.17))); }
const vec3 EN=normalize(vec3(.77,-.13,.62)),EB=vec3(-.50,-.60,.62),EW=-normalize(EB-EN*dot(EB,EN)),EH=cross(EW,EN);
vec2 espelho(vec3 p){ p-=gEc; vec3 q=vec3(dot(p,EH),dot(p,EN),dot(p,EW)); float r=length(q.xz)-1.05; vec2 e=vec2(r,abs(q.y)-.045); float d=length(max(e,0.))+min(max(e.x,e.y),0.)-.03,l=length(vec2(r,q.y))-.085; const vec3 a=-EW*1.15+vec3(.25,-.10,1.30); float c=min(min(d,l),min(sdTubo(p,-EW*1.05,a,.06,.10),sdTubo(p,a,a+vec3(-3.0,-4.6,9.),.11,.28))); return vec2(c,d<l&&q.y>0.?4.:3.); }
float molde(vec3 p){ vec3 q=p-MOLAR; float m=dot(q,MOLAR_T),h=dot(q,MOLAR_H),b=dot(q,cross(MOLAR_T,MOLAR_H)); q=vec3(m/1.3,b,(h+.02)/1.05); return length(q)+.018*sin(m*17.+b*9.+1.)+.014*sin(b*27.-m*13.+h*11.); }
vec3 gUlt; vec2 mapa(vec3 p){ gUlt=p; vec3 v=vivo(p),q=clamp(v,G0_MIN+.02,G0_MIN+vec3(G0_N)*G0_C*8.-.02); float o=length(v-q); bool hi; float d=volume(q,hi); if(o>0.) d=max(o,d*.5)+.02; if(hi) d=smax(d,gCar-molde(v),.02); vec2 r=vec2(d,1.); if(gSai<1.){ float k=sonda(p); if(k<r.x) r=vec2(k,3.); vec2 e=espelho(p); if(e.x<r.x) r=e; } return r; }
// ---------- marcha própria: raio da câmera com mais passos, secundários e sombras com caixa justa e tolerância maior ----------
bool gCam=true;
bool caixa(vec3 o,vec3 d,float zmax,out float a,out float b){ vec3 i=1./d,x=(CAIXA_MIN-o)*i,y=(vec3(CAIXA_MAX.xy,zmax)-o)*i,l=min(x,y),h=max(x,y); a=max(max(l.x,l.y),max(l.z,0.)); b=min(h.x,min(h.y,h.z)); return b>a; }
bool intersecta(vec3 o,vec3 d,float tmax,out float t,out int id){ float a,b; t=tmax; id=-1; bool cam=gCam; gCam=false; if(!caixa(o,d,gSai<1.?12.:4.9,a,b)) return false; b=min(b,tmax); t=a+(cam?0.:1e-3); int N=cam?190:70; float tol=cam?1.5e-4:9e-4,mi=cam?6e-4:3e-3; for(int i=0;i<N&&t<b;i++){ vec2 q=mapa(o+d*t); if(q.x<tol*(1.+t)){ t+=1.3*min(q.x,0.); id=int(q.y+.5); return true; } t+=max(q.x*PASSO,mi); } if(t<b&&cam){ id=int(mapa(o+d*t).y+.5); return true; } return false; }
bool livre(vec3 o,vec3 d,float tmax){ float a,b; if(!caixa(o,d,4.9,a,b)) return true; b=min(b,tmax); float t=max(a,4e-3); for(int i=0;i<44&&t<b;i++){ float q=mapa(o+d*t).x; if(q<1e-4) return false; t+=max(q,5e-3); } return true; }
vec3 normalSdf(vec3 p,float e){ vec2 k=vec2(1,-1); return normalize(k.xyy*mapa(p+k.xyy*e).x+k.yyx*mapa(p+k.yyx*e).x+k.yxy*mapa(p+k.yxy*e).x+k.xxx*mapa(p+k.xxx*e).x); }
// ---------- ruído com gradiente ----------
vec4 ruidoG(vec3 x){ vec3 i=floor(x),f=fract(x),u=f*f*(3.-2.*f),du=6.*f*(1.-f); float a=h13(i),b=h13(i+vec3(1,0,0)),c=h13(i+vec3(0,1,0)),d=h13(i+vec3(1,1,0)),e=h13(i+vec3(0,0,1)),g=h13(i+vec3(1,0,1)),h=h13(i+vec3(0,1,1)),l=h13(i+vec3(1,1,1)); float k1=b-a,k2=c-a,k3=e-a,k4=a-b-c+d,k5=a-c-e+h,k6=a-b-e+g,k7=-a+b+c-d+e-g-h+l; return vec4(du*vec3(k1+k4*u.y+k6*u.z+k7*u.y*u.z,k2+k5*u.z+k4*u.x+k7*u.z*u.x,k3+k6*u.x+k5*u.y+k7*u.x*u.y),a+k1*u.x+k2*u.y+k3*u.z+k4*u.x*u.y+k5*u.y*u.z+k6*u.z*u.x+k7*u.x*u.y*u.z); }
vec4 celula(vec3 x){ vec3 i=floor(x),f=fract(x),m=vec3(9); float a=9.; for(int z=-1;z<2;z++) for(int y=-1;y<2;y++) for(int k=-1;k<2;k++){ vec3 g=vec3(k,y,z),r=g+h33(i+g)*.8+.1-f; float d=dot(r,r); if(d<a){ a=d; m=r; } } return vec4(m,sqrt(a)); }
vec3 vira(vec3 n,vec3 g){ return normalize(n-(g-n*dot(g,n))); } // inclina a normal pelo gradiente do relevo
Mat material(vec3 p,vec3 d,int id){
  if(id>=3){ Mat m=matPadrao(normalSdf(p,2e-3)); m.metal=1.; m.cor=id==4?vec3(.93,.94,.95):vec3(.80,.79,.77); m.rug=id==4?.03:.22+.14*ruido(p*vec3(9,9,3)); return m; }
  vec3 q=vivo(p); float sep,aux; bool hi; materia(q,sep,aux,hi); id=sep<0.?1:2; Mat m=matPadrao(normalSdf(p,hi?.012:.036)); vec3 n=m.n; float conc=clamp(1.-mapa(p+n*.09).x/.09,0.,1.);
  float mac=ss(4.2,1.5,gD); vec4 cel=celula(q*(id==1?70.:mix(15.,27.,ss(.88,.95,hi?0.:aux)))); float g0=ruido(q*1.7),g1=ruido(q*6.+3.); vec4 r1=ruidoG(q*(hi?60.:24.));
  if(gNQ==2) m.emis=vec3(.036,.022,.017)*ss(3.,1.,abs(q.z+2.)*.5);
  if(id==1){ // ---- dente
    int k=0; float md=9.; for(int j=0;j<28;j++){ float l=length(q-DT[j].xyz)/DT[j].w; if(l<md){ md=l; k=j; } } float v=h11(float(k)*3.7+1.); bool sup=k>=14; vec3 up=sup?vec3(0,-.998,.07):MOLAR_H; float alt=dot(q-DT[k].xyz,up); int tp=k%7; bool ant=tp<3; // alt: -0.45 colo .. 0.45 borda
    vec3 c=mix(vec3(.70,.55,.35),vec3(.81,.735,.60),ss(-.52,.12,alt)); float bd=ss(.27,.50,alt+.07*(g1-.5))*(ant?1.:0.); c=mix(c,vec3(.50,.54,.57),bd*.8); c*=mix(vec3(1.02,1.01,1.),vec3(.90,.81,.65),v*.7+(tp==2?.40:0.)); float tr=ruido(vec3(q.x*7.+.5*g1,q.y*.55,float(k)*7.+q.z*2.)); c*=1.-(ant?.16:.0)*ss(.022,.0,abs(tr-.5))*ss(.3,.6,g0+.2*v); c*=1.+(ant?.05:0.)*(ruido(vec3(q.x*16.,q.y*1.2,float(k)))-.5); c*=.93+.10*g0+.06*g1; c=mix(c,vec3(.92,.89,.82),.35*ss(.62,.8,ruido(q*vec3(3.,7.,3.)+40.)));
    float su=ss(.30,.85,conc)*(.35+.9*g1); c=mix(c,vec3(.60,.43,.24),su*(hi?.12:.18));
    m.cor=c; m.rug=.20+.18*g1; m.sss=.8; m.sssD=vec3(.080,.065,.048); m.molhado=1.;
    vec4 f1=ruidoG(q*(hi?17.:8.)); float pk=dot(q,up)*(hi?170.:95.)+g1*7.+g0*9.; vec3 lin=up*cos(pk)*(hi?.0:.020)*ss(.42,.1,abs(alt)); m.n=vira(n,lin+(r1.xyz-0.)*(hi?.085:.026)+f1.xyz*(hi?.10:.045));
    m.molhado=mix(1.,.95*ss(.45,.60,f1.w*.6+g1*.5),mac); if(hi){ vec4 mi=ruidoG(q*140.); bool hh; float d0=volume(q,hh); // d0 < 0: parede escavada abaixo do dente sadio
      m.cor*=1.03-.15*ss(.45,.8,r1.w)*g1-.05*ss(.45,.85,mi.w); m.cor=mix(m.cor,vec3(.90,.88,.84),.35*ss(.6,.85,f1.w)); m.n=vira(m.n,mi.xyz*.05);
      // macro: periquimácias, riscos finos e poços do esmalte
      float pq=dot(q,MOLAR_H)*430.+dot(q,MOLAR_T)*95.+7.*f1.w+3.*r1.w; vec3 e1=normalize(MOLAR_T+.5*MOLAR_H),e2=normalize(MOLAR_F-.7*MOLAR_T); vec4 k1=ruidoG(q*22.+e1*dot(q,e1)*420.),k2=ruidoG(q*19.+e2*dot(q,e2)*330.+5.); float ri=max(ss(.80,.92,k1.w),ss(.82,.93,k2.w)),po=ss(.12+.22*r1.w,.04,cel.w)*ss(.45,.70,f1.w);
      m.cor=mix(m.cor,m.cor*vec3(1.09,1.03,.93),mac*.8); m.cor*=1.+mac*(.065*cos(pq)*ss(.3,.7,g1*.5+f1.w*.5)+.10*ri-.13*po+.18*(f1.w-.5)+.20*(mi.w-.5)); m.n=vira(m.n,mac*(normalize(MOLAR_H*430.+MOLAR_T*95.)*sin(pq)*-.10*ss(.3,.7,g1*.5+f1.w*.5)+e1*k1.x*.10+e2*k2.x*.10-cel.xyz*1.2*po+mi.xyz*.24+f1.xyz*.10)); m.rug=mix(m.rug,.22+.22*r1.w,mac); float S=gCar,pr=S-mix(aux,molde(q),.6); // cárie: parede escura e irregular, halo castanho no esmalte
      if(S>.01){ float hal=ss(-.10,-.0,pr+.06*(g1-.5)),bur=max(ss(-.012,.010,pr),ss(-.002,-.014,d0)); vec3 esc=mix(vec3(.060,.026,.011),vec3(.012,.007,.005),ss(.30,.65,.5*ruido(q*38.)+.5*r1.w)); m.cor=mix(m.cor,vec3(.42,.24,.10),hal*.7); m.cor=mix(m.cor,esc,bur); m.emis*=1.-bur; m.sss*=1.-bur*.8; m.rug=mix(m.rug,.7,bur); m.molhado=mix(m.molhado,.15,bur); m.n=vira(m.n,(r1.xyz*.75+mi.xyz*.35+f1.xyz*.40)*bur); }
      float rs=resina()*ss(.262,.250,aux); m.cor=mix(m.cor,vec3(.93,.88,.77),rs*.6); m.cor*=1.-.12*resina()*ss(.012,.0,abs(aux-.256)); m.rug=mix(m.rug,.19,rs); m.n=normalize(mix(m.n,n,rs*.7)); }
    return m; }
  if(hi) aux=.62; aux=mix(aux,1.,ss(-1.10,-1.30,q.z)*ss(-2.6,-2.3,q.z)*ss(1.25,1.0,abs(q.x))*ss(.6,.2,q.y)); if(q.z>.2||abs(q.x)>4.6||q.y<-3.4||(q.z>-1.2&&q.y<-1.9)) aux*=1.-ss(1.05,1.15,length((q.xy-vec2(0,.08))/vec2(2.5,2.65))); // ---- partes moles; fora do contorno dos lábios é sempre pele
  float lab=ss(.05,.24,aux+.10*(g1-.5)+.07*(ruido(q*14.)-.5)),muc=ss(.29,.42,aux),gen=ss(.50,.58,aux),gar=ss(.68,.76,aux),lin=ss(.88,.95,aux),pel=1.-lab;
  vec4 r2=ruidoG(q*vec3(11,15,11)); float poro=ss(.36,.05,cel.w)*(.35+.9*g0);
  vec3 pele=mix(vec3(.69,.43,.315),vec3(.77,.53,.41),g0*.7+.3*g1); pele=mix(pele,vec3(.66,.31,.24),.42*ss(.45,.75,ruido(q*.9+5.))+.30*ss(.0,.07,aux)); pele*=1.-.38*poro; pele=mix(pele,vec3(.60,.25,.19),.38*ss(1.55,1.0,length((q.xy-vec2(0,.08))/vec2(2.5,2.65)))*step(-1.5,q.z)); pele*=.86+.16*r2.w+.12*ruido(q*3.3+11.); pele=mix(pele,pele*vec3(1.04,.88,.82),.45*ss(.45,.7,ruido(q*2.1+17.))); pele=mix(pele,vec3(.42,.22,.14),.16*ss(.80,.95,ruido(q*7.+20.)));
  // lábio: sulcos em torno da abertura
  vec2 cc=q.xy-vec2(0,.1); float an=atan(cc.x,cc.y)*2.,ra=length(cc); vec3 te=normalize(vec3(cc.y,-cc.x,0)); vec4 s1=ruidoG(vec3(an*8.+.9*g1+.8*g0,ra*1.1,2.)),s2=ruidoG(vec3(an*19.+1.5*g1,ra*2.4,7.)); float so=ss(.07,.13,aux)*(1.-ss(.36,.46,aux)),sulco=ss(.42,.12,s1.w)*.75+ss(.40,.10,s2.w)*.5;
  vec3 labio=mix(vec3(.47,.165,.15),vec3(.62,.27,.235),g1*.6+.4*g0); labio*=1.-.42*sulco*so; labio=mix(labio,vec3(.76,.50,.44),.25*ss(.6,.8,s2.w)*g0);
  vec3 muco=mix(vec3(.58,.19,.165),vec3(.70,.30,.26),g0),geng=mix(vec3(.68,.29,.26),vec3(.79,.44,.38),ss(.3,.8,g1*.6+g0*.5)),garg=vec3(.55,.17,.14)*(.8+.4*g0),ling=mix(vec3(.60,.26,.24),vec3(.76,.51,.45),ss(.35,.8,g0*.5+.35*g1+.16*ss(.5,.1,cel.w)*(.3+r1.w))*ss(1.5,.3,abs(q.x))); geng=mix(geng,vec3(.62,.19,.17),ss(.06,.0,sep)*.45); geng*=1.-.12*ss(.45,.1,cel.w); float vs=ruidoG(q*vec3(3,2,3)+ruido(q*3.)*1.5).w; muco=mix(muco,vec3(.48,.10,.11),ss(.022,.0,abs(vs-.5))*.35*ss(.4,.6,g0));
  m.cor=mix(mix(mix(mix(mix(pele,labio,lab),muco,muc),geng,gen),garg,gar),ling,lin); m.cor*=1.-.30*conc*conc; m.cor*=1.-.20*lin*exp(-pow((q.x-.04*sin(q.z*2.))/.10,2.))*ss(-1.5,-2.2,q.z); m.cor*=mix(1.,.32,ss(-2.8,-5.2,q.z)*muc);
  vec3 Dp=vec3(.10,.040,.020),Dl=vec3(.13,.040,.022),Dg=vec3(.14,.045,.030); m.sssD=mix(mix(Dp,Dl,lab),Dg,muc); m.sss=1.;
  float agua=mix(.06+.38*ss(.45,.75,ruido(q*vec3(1.1,1.4,1.1)+31.)+.25*(r2.w-.5)),.95*ss(.30,.55,ruido(q*vec3(2.2,1.6,2.2)+9.)+.3*muc),lab); m.molhado=mix(agua,1.,muc); m.rug=mix(mix(.40+.16*g1,.34+.14*g1,lab),.32,muc);
  vec3 rel=-cel.xyz*1.5*poro*pel+(r1.xyz*.20+r2.xyz*.20)*pel; rel+=te*(s1.x*.42+s2.x*.34)*so*(.5+g0)+r2.xyz*.06*lab;
  rel+=ruidoG(q*mix(9.,6.,lin)).xyz*mix(.10,.16,lin)*muc; rel+=(cel.xyz*1.3*ss(.0,.45,cel.w))*lin*(.55+.7*g0); rel+=(r1.xyz*.05-cel.xyz*.2*ss(.5,.0,cel.w))*gen;
  m.n=vira(n,rel); float rz=1.-abs(dot(n,d)); m.cor+=vec3(.30,.24,.19)*pow(rz,5.)*pel*(.6+.8*r1.w); // penugem na borda
  return m; }
// ---------- câmera ----------
vec3 gO;
Camera camera(float t){ gCam=true; gR=sin(t*1.7); gB=sin(t*2.9+1.); gSai=sai(); gCar=carie(); gPo=PONTA+vec3(1.,-7.,11.)*gSai+vec3(-1.5,2.5,3.)*ss(0.,.25,gSai)*(1.-gSai)+vec3(.012*sin(t*5.),.02*max(0.,sin(t*3.2)),0); gEc=EC+vec3(-5.,-3.,12.)*gSai+vec3(0,.02*sin(t*1.3),0);
  vec3 m=MOLAR,c0=vec3(-2.6,3.1,20.5),dir=normalize(c0-m),al; float D0=length(c0-m),D,s;
  if(t<20.){ D=mix(D0,10.5,ss(-.5,2.9,t)); s=ss(2.4,4.6,t); D*=pow(1.05/D,s); al=mix(vec3(.12,-.35,1.),mix(vec3(.12,-.35,1.),m,.72),ss(0.,2.7,t)); al=mix(al,m,ss(2.4,3.6,t)); }
  else { s=1.-ss(27.3,29.7,t); D=D0*1.02*pow(4.2/D0,s); al=mix(vec3(.12,-.35,1.),m,ss(.15,.8,s)); }
  vec3 o=m+dir*D+MOLAR_H*.45*D*ss(5.,1.,D); o.xy+=(.02*sin(t*1.3)+.012*sin(t*2.9))*D*.035*vec2(1,.7); gO=o; gD=D; gNQ=rnd()<ss(9.,5.,D)?2:3; return Camera(o,al,27.,D*mix(.009,.0045,ss(4.,18.,D)),length(o-mix(vec3(.4,-.4,-.6),m,ss(19.,12.,D))),0.); }
int nLuzes(){ return 3; }
float perto(){ return ss(7.5,1.8,gD); } // dentro da boca as luzes acompanham a câmera, como num macro com braços de flash
Luz luz(int i){ float k=perto(); if(i==0) return luzPara(vec3(-15.,14.,15.),vec3(0,0,0),vec2(3.2,2.6),vec3(112,98,82)); if(i==1) return luzPara(gO+gD*mix(vec3(-.05,-.035,.0),vec3(-.52,.02,-.30),k),MOLAR,mix(vec2(.075,.06),vec2(.17,.13),k)*gD,mix(vec3(84,78,69),mix(vec3(64,58,49),vec3(76,72,64),ss(2.6,1.2,gD)),k)); return k<.5?luzPara(vec3(14.,4.,-1.),vec3(1,0,1.5),vec2(3,5.),vec3(9,10,11)):luzPara(MOLAR-reflect(normalize(gO-MOLAR),MOLAR_H)*gD*.85,MOLAR,vec2(.20,.07)*gD,vec3(16,17,18)*(k*2.-1.)); }
vec3 ambiente(vec3 d){ if(gUlt.z<-.5&&abs(gUlt.x)<5.2&&abs(gUlt.y)<3.5) return vec3(.02,.006,.005); return mix(vec3(.012,.022,.027),vec3(.20,.205,.21),ss(-.1,.9,d.z+.3*d.y)); }
vec4 ancora(int i){ return vec4(MOLAR,i==0?1.:0.); }
#include "integrador.glsl"
