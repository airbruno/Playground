// Vídeo da descoberta: onde pôr o ventilador para esfriar a sala.
// uso: render_apto <base.bin> <melhor.bin> <ranking.txt> <textos.txt> <dir_fontes> [quadro] > video.rgb
#include "draw.hpp"
#include "apto.hpp"
#include <fstream>
#include <sstream>
struct Clip { FILE*f; int nx,nz,nf; float h; size_t rec; AptHeader hd; vector<AptHeader> all; vector<float> b;
  void open(const char*p){ f=fopen(p,"rb"); if(!f||fread(&hd,sizeof hd,1,f)!=1){perror(p);exit(1);} nx=hd.nx;nz=hd.nz;h=apto::LX/nx; b.resize(size_t(nx)*nz*3); rec=sizeof hd+b.size()*4; fseek(f,0,SEEK_END); nf=int(ftell(f)/rec);
    for(int i=0;i<nf;i++){ AptHeader q; fseek(f,long(i*rec),SEEK_SET); if(fread(&q,sizeof q,1,f)!=1) exit(1); all.push_back(q);} }
  vector<float> get(int i){ vector<float> o(b.size()); fseek(f,long(i*rec+sizeof hd),SEEK_SET); if(fread(o.data(),4,o.size(),f)!=o.size()) exit(1); return o; }
  void lerp(float t){ int i=std::clamp(int(t),0,nf-2); float a=std::clamp(t-i,0.f,1.f); static thread_local int ci[2]={-1,-1}; (void)ci; auto p=get(i),q=get(i+1); for(size_t k=0;k<b.size();k++) b[k]=p[k]+(q[k]-p[k])*a; } };
struct Rank { bool best; float p[6]; float m24,night,mx,q; string name; };
struct Hr { float h,To,a,b; int on; };
static Clip C[2]; static vector<Rank> RK; static vector<Hr> HR; static std::map<string,string> TX;
static float rnd(){ static unsigned s=777; s^=s<<13;s^=s>>17;s^=s<<5; return float(s>>8)/16777216.f; }
const RGB WALLC=hex(0x6d6a62),FLOORC=hex(0x20201f),CLOSED=hex(0x2c2b29);
static float ease(float x){ x=std::clamp(x,0.f,1.f); return x*x*(3-2*x); }
static const RGB BASEC=SER[0],BESTC=SER[1];

const float MAPX=9.78f; // inclui a parede externa direita
struct Map { float px,py,S,z0,z1; float X(float x)const{return px+x*S;} float Y(float z)const{return py+(z-z0)*S;} int w()const{return int(MAPX*S);} int h()const{return int((z1-z0)*S);} };
// 0 parede, 1 ar interno/varanda, 2 exterior, 3 banheiro fechado
static int kind(float x,float z){ using namespace apto; int a=zone(x,.55f,z),b=zone(x,1.55f,z); if(a==EXT||b==EXT) return 2; if(a||b) return 1;
  auto in=[&](float x0,float x1,float y0,float y1){return x>mx(x0)&&x<mx(x1)&&z>mz(y0)&&z<mz(y1);}; if(in(26,147,381,628)||in(295,550,646,765)) return 3;
  return z<mz(8)||z>mz(782)||x>mx(1005)?2:0; }
static void tag(float x,float y,const string&t,int sz=15,int al=1){ float w=tw(REG,sz,t),x0=al==1?x-w/2:x; rrect(x0-6,y-sz,x0+w+6,y+6,4,PAGE,.55f); text(REG,sz,x0,y,t,INK); }
static void rooms(const Map&m){ using namespace apto; auto t=[&](float px,float py,const char*s){tag(m.X(mx(px)),m.Y(mz(py)),s,14);};
  t(690,330,"Sala"); t(910,400,"Cozinha"); t(780,50,"Varanda"); t(490,240,"Dormitório"); t(150,260,"Suíte"); t(290,585,"Closet"); t(86,520,"W.C."); t(420,715,"W.C."); t(495,600,"Corredor"); }
static void fanIcon(const Map&m,const float*p,RGB c,float a=1,float sc=1){ float x=m.X(p[0]),y=m.Y(p[1]),dx=p[3],dz=p[5],n=std::hypot(dx,dz); if(n<.2f){ disc(x,y,11*sc,c,a); disc(x,y,6*sc,PAGE,a); disc(x,y,3*sc,c,a); return; } dx/=n;dz/=n;
  float L=38*sc,ex=x+dx*L,ey=y+dz*L; line(x-dz*10*sc,y+dx*10*sc,x+dz*10*sc,y-dx*10*sc,6*sc,c,a); line(x,y,ex,ey,3.5f*sc,c,a); line(ex,ey,ex-dx*11*sc-dz*8*sc,ey-dz*11*sc+dx*8*sc,3.5f*sc,c,a); line(ex,ey,ex-dx*11*sc+dz*8*sc,ey-dz*11*sc-dx*8*sc,3.5f*sc,c,a); }
static void staticMap(const Map&m){ for(int y=0;y<m.h();y++) for(int x=0;x<m.w();x++){ int k=kind((x+.5f)/m.S,m.z0+(y+.5f)/m.S); px(int(m.px)+x,int(m.py)+y,k==0?WALLC:k==1?FLOORC:k==3?CLOSED:PAGE,1); } }

static const vector<std::pair<float,unsigned>> TC={{21.5f,0x5aa2f0},{22.5f,0x2a6cc0},{23.4f,0x27466e},{24.25f,0x383838},{25.1f,0x70442c},{26.f,0xb4531f},{27.f,0xe8763a}};
struct Part{float x,z,age,life;}; static vector<Part> PT[2]; static vector<float> TR[2];
static vector<uint8_t> KM; static Map MV[2]={{24,142,94.5f,.85f,9.25f},{972,142,94.5f,.85f,9.25f}};
static float bil(const Clip&c,int f,float x,float z){ const float*q=&c.b[size_t(f)*c.nx*c.nz]; float a=std::clamp(x/c.h-.5f,0.f,c.nx-1.001f),b=std::clamp(z/c.h-.5f,0.f,c.nz-1.001f); int i=int(a),j=int(b);a-=i;b-=j;const float*p=q+j*c.nx+i; return (p[0]*(1-a)+p[1]*a)*(1-b)+(p[c.nx]*(1-a)+p[c.nx+1]*a)*b; }
static bool wallAt(float x,float z){ return apto::zone(x,1.1f,z)==0&&apto::zone(x,1.55f,z)==0; }
static void parts(int s){ const Map&m=MV[s]; auto&c=C[s]; auto&tr=TR[s]; const int w=m.w(),h=m.h(); if(tr.empty()){ tr.assign(w*h,0); PT[s].resize(4200); for(auto&p:PT[s]) p.life=0; }
  for(float&v:tr) v*=.90f; const float dt=1.f/FPS;
  for(auto&p:PT[s]){ float x=p.x,z=p.z; bool dead=p.life<=0; float a=0,b=0; if(!dead){ a=bil(c,1,x,z);b=bil(c,2,x,z); float X=x+a*dt/2,Z=z+b*dt/2; a=bil(c,1,X,Z);b=bil(c,2,X,Z); x+=a*dt;z+=b*dt;p.age+=dt; }
    if(dead||p.age>p.life||x<.02f||x>apto::LX-.02f||z<m.z0||z>m.z1||wallAt(x,z)){ do{p.x=rnd()*apto::LX;p.z=m.z0+rnd()*(m.z1-m.z0);}while(wallAt(p.x,p.z)); p.life=1.5f+2.5f*rnd();p.age=dead?rnd()*p.life:0;continue; }
    float sp=std::hypot(a,b),in=min(1.f,min(p.age/.3f,(p.life-p.age)/.4f))*(.16f+.6f*min(1.f,sp/.8f)); float ax=m.X(p.x)-m.px,ay=m.Y(p.z)-m.py,bx=m.X(x)-m.px,by=m.Y(z)-m.py;
    for(int j=max(0,int(min(ay,by))-2);j<=min(h-1,int(max(ay,by))+2);j++) for(int i=max(0,int(min(ax,bx))-2);i<=min(w-1,int(max(ax,bx))+2);i++){ float q=in*std::clamp(1.2f-dSeg(i+.5f,j+.5f,ax,ay,bx,by),0.f,1.f); float&t=tr[j*w+i]; t=max(t,q); }
    p.x=x;p.z=z; } }
static void fieldMap(int s){ static const vector<RGB> L=lut(TC); const Map&m=MV[s]; auto&c=C[s]; const int w=m.w(),h=m.h(); const int nx=c.nx,nz=c.nz;
  if(KM.empty()){ KM.resize(w*h); for(int y=0;y<h;y++) for(int x=0;x<w;x++) KM[y*w+x]=uint8_t(kind((x+.5f)/m.S,m.z0+(y+.5f)/m.S)); }
  vector<float> T(c.b.begin(),c.b.begin()+nx*nz); vector<uint8_t> ok(nx*nz); for(int k=0;k<nz;k++) for(int i=0;i<nx;i++) ok[k*nx+i]=apto::zone((i+.5f)*c.h,1.1f,(k+.5f)*c.h)!=0;
  for(int it=0;it<3;it++){ auto o2=ok; auto T2=T; for(int k=0;k<nz;k++) for(int i=0;i<nx;i++) if(!ok[k*nx+i]){ float a=0;int n=0; for(int q=0;q<4;q++){int I=i+(q==0)-(q==1),K=k+(q==2)-(q==3); if(I<0||K<0||I>=nx||K>=nz||!ok[K*nx+I]) continue; a+=T[K*nx+I];n++;} if(n){T2[k*nx+i]=a/n;o2[k*nx+i]=1;} } T=T2;ok=o2; }
  #pragma omp parallel for
  for(int y=0;y<h;y++) for(int x=0;x<w;x++){ int k=KM[y*w+x]; RGB q; if(k==0) q=WALLC; else if(k==3) q=CLOSED; else { float X=(x+.5f)/m.S/c.h-.5f,Z=(m.z0+(y+.5f)/m.S)/c.h-.5f; X=std::clamp(X,0.f,nx-1.001f);Z=std::clamp(Z,0.f,nz-1.001f); int i=int(X),j=int(Z); float a=ease(X-i),b=ease(Z-j); a=X-i;b=Z-j; const float*p=&T[j*nx+i]; float t=(p[0]*(1-a)+p[1]*a)*(1-b)+(p[nx]*(1-a)+p[nx+1]*a)*b;
      q=L[std::clamp(int((t-21.5f)/5.5f*1023),0,1023)]; if(k==2) q=mix(q,PAGE,.45f); q=mix(q,{255,255,255},TR[s][y*w+x]*.85f); }
    img[(int(m.py)+y)*W+int(m.px)+x]=q; } }

struct Ax{float x0,y0,x1,y1,a0,a1,v0,v1; float X(float t)const{return x0+(x1-x0)*(t-a0)/(a1-a0);} float Y(float v)const{return y1-(y1-y0)*(v-v0)/(v1-v0);} };
static void head(const string&t,const string&s){ text(SEMI,36,24,54,t,INK); text(REG,21,24,90,s,INK2); }
static string C1(float v,int d=1){ return num(v,d)+" °C"; }

static void dayChart(const Ax&a,float prog,bool best){ // eixo: 0 a 24 h
  for(int v=20;v<=32;v+=2){ line(a.x0,a.Y(v),a.x1,a.Y(v),1,v==20?AXIS:GRID); text(REG,18,a.x0-12,a.Y(v)+6,std::to_string(v),INK2,2); }
  for(int t=0;t<=24;t+=3) text(REG,18,a.X(t),a.y1+30,std::to_string(t)+"h",INK2,1);
  const float now=24*prog; const RGB cool=hex(0x2a6cc0);
  for(size_t i=0;i+1<HR.size();i++) if(HR[i].h<now&&HR[i].on) { float x0=a.X(HR[i].h),x1=a.X(HR[i+1].h); for(int x=int(x0);x<int(x1);x++) for(int y=int(a.y0);y<int(a.y1);y++) px(x,y,cool,.20f); }
  float ye[3]={}; bool any=false;
  for(size_t i=0;i+1<HR.size();i++) if(HR[i].h<now){ any=true; float x0=a.X(HR[i].h),x1=a.X(HR[i+1].h);
    if((i/3)%2==0) line(x0,a.Y(HR[i].To),x1,a.Y(HR[i+1].To),2.6f,INK); line(x0,a.Y(HR[i].a),x1,a.Y(HR[i+1].a),3.2f,BASEC); if(best) line(x0,a.Y(HR[i].b),x1,a.Y(HR[i+1].b),3.2f,BESTC);
    ye[0]=a.Y(HR[i+1].To);ye[1]=a.Y(HR[i+1].a);ye[2]=a.Y(HR[i+1].b); }
  (void)any; if(prog>=1){ struct Lb{float y;string s;}; vector<Lb> l={{ye[0],"Rua"},{ye[1],"Sala sem ventilador"}}; if(best) l.push_back({ye[2],"Sala com ventilador"}); std::sort(l.begin(),l.end(),[](auto&p,auto&q){return p.y<q.y;}); for(size_t i=1;i<l.size();i++) l[i].y=max(l[i].y,l[i-1].y+24); for(auto&q:l) text(SEMI,18,a.x1+14,q.y+6,q.s,INK); } }

static void sceneA(float t){ head("Onde pôr o ventilador para deixar a sala mais fresca?",TX["a_sub"]); float p=ease(t/4.5f);
  rrect(24,120,W-24,900,10,SURF); text(SEMI,22,56,164,"Temperatura ontem, hora a hora (°C)",INK);
  text(REG,18,56,194,"Linha tracejada: rua · Linha amarela: sala só com as janelas (balanço térmico) · Faixa azul: ar da rua mais fresco que a sala",INK2);
  dayChart({110,240,1640,840,0,24,20,32},p,false); if(t>4.8f) text(SEMI,30,W/2,980,TX["a_msg"],INK,1,ease((t-4.8f)/.6f)); }

static RGB rampB(float f){ return mix(hex(0x5aa2f0),hex(0xe8763a),f); }
static void sceneB(float t){ head("Testei "+std::to_string(RK.size()-1)+" posições no apartamento inteiro",TX["b_sub"]);
  Map m{24,128,86,1.4f,9.4f}; staticMap(m); rooms(m); vector<int> o(RK.size()); for(size_t i=0;i<o.size();i++) o[i]=int(i); std::sort(o.begin(),o.end(),[](int a,int b){return RK[a].m24<RK[b].m24;});
  float lo=RK[o[0]].m24,hi=RK[o.back()].m24,base=0; for(auto&r:RK) if(r.p[0]==0) base=r.m24;
  const float x0=900,y0=128,x1b=W-100; rrect(x0,y0,W-24,y0+m.h(),10,SURF); text(SEMI,20,x0+24,y0+36,"Temperatura média da sala em 24 h",INK); text(REG,16,x0+24,y0+60,"Janelas abertas e ventilador ligado só com a rua mais fresca",INK2);
  const float v0=std::floor(lo*2-.3f)/2,v1=std::ceil(hi*2)/2,bx=x0+420,bw=x1b-bx,ry=y0+96,rh=(m.h()-140)/float(RK.size()); auto VX=[&](float v){return bx+bw*(v-v0)/(v1-v0);};
  int n=int(o.size()); const bool done=t>7.5f;
  for(float v=v0;v<=v1+.01f;v+=.5f){ line(VX(v),ry,VX(v),ry+n*rh,1,GRID); text(REG,15,VX(v),ry+n*rh+22,num(v,1)+" °C",INK2,1); } line(VX(base),ry,VX(base),ry+n*rh,1.5f,INK2);
  for(int i=0;i<n;i++){ auto&r=RK[o[i]]; float ap=ease((t-.4f-(n-1-i)*.40f)/.5f); if(ap<=0) continue; float y=ry+i*rh; const bool isB=r.p[0]==0; RGB c=rampB((r.m24-lo)/(hi-lo)); float dim=done&&r.m24>lo+.2f&&!isB?.45f:1;
    text(r.best&&done?SEMI:REG,18,bx-26,y+rh/2+6,r.name,r.best||isB?INK:INK2,2,ap); const float X=VX(r.m24),Y=y+rh/2; line(VX(base),Y,VX(base)+(X-VX(base))*ap,Y,3,c,dim*.8f*ap); disc(X,Y,8,c,dim*ap); text(SEMI,18,X+(X<VX(base)?-16:16),Y+6,num(r.m24,1),INK,X<VX(base)?2:0,ap*max(dim,.75f));
    if(!isB) fanIcon(m,r.p,c,ap*(done&&r.m24>lo+.2f?.35f:1),r.best&&done?1.5f:1);}
  if(done) text(SEMI,30,W/2,990,TX["b_msg"],INK,1,ease((t-7.5f)/.6f)); }

static void sceneC(float f,bool hold){ float ts=min(f,float(min(C[0].nf,C[1].nf)-1)); (void)hold;
  head("Por que funciona: o caminho do ar",TX["c_sub"]); char b[32]; snprintf(b,32,"%d:%02d",int(ts)/60,int(ts)%60); text(SEMI,36,W-24,54,b,INK,2); text(REG,17,W-24,88,"min:s desde abrir as janelas · 10×",INK2,2);
  for(int s=0;s<2;s++){ auto&m=MV[s]; fieldMap(s); rooms(m); if(s) for(auto&r:RK) if(r.best) fanIcon(m,r.p,BESTC,1,1.5f);
    rrect(m.px,112,m.px+16,128,4,SER[s]); text(SEMI,22,m.px+26,128,s?TX["c_nome"]:"Sem ventilador",INK); int i=std::clamp(int(ts),0,C[s].nf-1); text(SEMI,22,m.px+m.w(),128,"sala: "+C1(C[s].all[i].Tsala),INK,2); }
  float x0=W/2-210,x1=W/2+210,y=968; for(int x=int(x0);x<x1;x++) for(int j=0;j<12;j++) px(x,int(y)+j,ramp(TC,21.5f+5.5f*(x-x0)/(x1-x0)),1); text(REG,17,x0-12,y+12,"Ar a 1,1 m do chão   21,5 °C",INK2,2); text(REG,17,x1+12,y+12,"27 °C",INK2);
  text(SEMI,26,W/2,1024,TX["c_msg"],INK,1); }

static void sceneD(float t){ head("A resposta",TX["d_sub"]); Map m{24,128,86,1.4f,9.4f}; staticMap(m); rooms(m); const Rank*be=nullptr,*ba=nullptr; for(auto&r:RK){ if(r.best) be=&r; if(r.p[0]==0) ba=&r; }
  float pul=1.7f+.12f*std::sin(t*4); fanIcon(m,be->p,BESTC,1,pul); const float x0=900,x1=W-24; float y=128;
  for(int i=1;i<=3;i++){ float a=ease((t-.3f*i)/.5f); rrect(x0,y,x1,y+84,10,SURF,a); disc(x0+44,y+42,21,BESTC,a); text(SEMI,24,x0+44,y+51,std::to_string(i),PAGE,1,a); text(SEMI,22,x0+84,y+36,TX["d"+std::to_string(i)],INK,0,a); text(REG,18,x0+84,y+64,TX["d"+std::to_string(i)+"b"],INK2,0,a); y+=94; }
  float a=ease((t-1.4f)/.6f); rrect(x0,y,x1,128+m.h(),10,SURF,a); float cy=y+34; text(SEMI,20,x0+24,cy,"Sala",INK,0,a); float c1=x1-300,c2=x1-150,c3=x1-24; text(SEMI,18,c1,cy,"Sem ventilador",INK,2,a);text(SEMI,18,c2,cy,"Com",INK,2,a);text(SEMI,18,c3,cy,"Diferença",INK,2,a);
  struct Row{string n;float p,q;} R[]={{"Média em 24 h",ba->m24,be->m24},{"Média das 21h às 7h",ba->night,be->night},{"Pico do dia",ba->mx,be->mx}};
  for(auto&r:R){ cy+=40; line(x0+20,cy-26,x1-20,cy-26,1,GRID,a); text(REG,19,x0+24,cy,r.n,INK2,0,a); text(SEMI,20,c1,cy,C1(r.p),INK,2,a);text(SEMI,20,c2,cy,C1(r.q),INK,2,a);text(SEMI,20,c3,cy,(r.q<r.p?"−":"+")+C1(std::fabs(std::round(r.p*10)-std::round(r.q*10))/10),INK,2,a); }
  dayChart({x0+60,cy+36,x1-200,128.f+m.h()-44,0,24,20,32},a>=1?1:0,true);
  text(SEMI,28,W/2,990,TX["d_msg"],INK,1,a); }

int main(int c,char**v){ if(c<6){fprintf(stderr,"uso: %s <base.bin> <melhor.bin> <ranking.txt> <textos.txt> <dir_fontes> [quadro]\n",v[0]);return 1;}
  FT_Library ft; FT_Init_FreeType(&ft); string d=v[5]; if(FT_New_Face(ft,(d+"/Inter-Regular.otf").c_str(),0,&REG.f)||FT_New_Face(ft,(d+"/Inter-SemiBold.otf").c_str(),0,&SEMI.f)){fprintf(stderr,"fontes Inter não encontradas em %s\n",d.c_str());return 1;}
  C[0].open(v[1]);C[1].open(v[2]); { std::ifstream f(v[3]); string l; while(std::getline(f,l)){ std::istringstream s(l); string k; s>>k; if(k=="H"){Hr h;s>>h.h>>h.To>>h.a>>h.b>>h.on;HR.push_back(h);} else if(k=="R"){Rank r;s>>r.best;for(float&q:r.p)s>>q;s>>r.m24>>r.night>>r.mx>>r.q;std::getline(s>>std::ws,r.name);RK.push_back(r);} } }
  { std::ifstream f(v[4]); string l; while(std::getline(f,l)){ auto p=l.find('='); if(p!=string::npos) TX[l.substr(0,p)]=l.substr(p+1); } }
  const int nA=9*FPS,nB=13*FPS,nC=(min(C[0].nf,C[1].nf)-1)*3+2*FPS,nD=10*FPS,tot=nA+nB+nC+nD; int only=c>6?atoi(v[6]):-1; vector<uint8_t> o(W*H*3);
  for(int f=0;f<tot;f++){ bool draw=only<0||f==only; if(only>=0&&f>only) break; for(auto&p:img) p=PAGE; float fade=1; int k=f;
    auto fd=[&](int n){ fade=min(1.f,min((k+1)/10.f,(n-k)/10.f)); };
    if(k<nA){ fd(nA); if(draw) sceneA(k/float(FPS)); }
    else if((k-=nA)<nB){ fd(nB); if(draw) sceneB(k/float(FPS)); }
    else if((k-=nB)<nC){ fd(nC); if(only>=0&&f<only-60) continue; float t=min(k/3.f,float(min(C[0].nf,C[1].nf)-1)); for(int s=0;s<2;s++){C[s].lerp(t);parts(s);} if(draw) sceneC(t,false); }
    else { k-=nC; fade=min(1.f,(k+1)/10.f); if(draw) sceneD(k/float(FPS)); }
    if(!draw) continue; text(REG,15,24,1062,TX["rodape"],INK2);
    for(int i=0;i<W*H;i++){ RGB p=mix(PAGE,img[i],fade); o[3*i]=uint8_t(p.r+.5f);o[3*i+1]=uint8_t(p.g+.5f);o[3*i+2]=uint8_t(p.b+.5f); } if(fwrite(o.data(),1,o.size(),stdout)!=o.size()) return 1; } 
  fprintf(stderr,"quadros: %d (A %d, B %d, C %d, D %d)\n",tot,nA,nB,nC,nD); }
