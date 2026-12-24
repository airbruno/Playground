// Lê os resultados do solver e escreve quadros RGB24 1920x1080 em stdout (para o ffmpeg).
// uso: render <comum.bin> <windfree.bin> <dir_fontes> [quadro_unico] > video.rgb
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>
#include <ft2build.h>
#include FT_FREETYPE_H
#include "scene.hpp"
using std::string; using std::vector; using std::min; using std::max;

const int W=1920,H=1080,FPS=30;
const float SPEEDUP=10;                 // 3 quadros/s simulados a 30 fps
const int HOLD=5*FPS;                   // pausa final
struct RGB { float r,g,b; };
static RGB hex(unsigned h){ return {float(h>>16&255),float(h>>8&255),float(h&255)}; }
static RGB mix(RGB a,RGB b,float t){ return {a.r+(b.r-a.r)*t,a.g+(b.g-a.g)*t,a.b+(b.b-a.b)*t}; }
const RGB PAGE=hex(0x0b0b0b),SURF=hex(0x191919),INK=hex(0xefefef),INK2=hex(0x9c9c9c),GRID=hex(0x303030),AXIS=hex(0x474747);
const RGB SER[2]={hex(0xc98500),hex(0x9085e9)};
const char* NAME[2]={"Ar-condicionado comum","Samsung WindFree"};
const char* SHORT[2]={"Comum","WindFree"};
static vector<RGB> img(W*H);

static void px(int x,int y,RGB c,float a){ if(a<=0||x<0||y<0||x>=W||y>=H) return; RGB&p=img[y*W+x]; p=mix(p,c,min(a,1.f)); }
template<class F> static void sdf(float x0,float y0,float x1,float y1,RGB c,float a,F f){ // f = distância com sinal, em px
  for(int y=max(0,int(y0)-2);y<=min(H-1,int(y1)+2);y++) for(int x=max(0,int(x0)-2);x<=min(W-1,int(x1)+2);x++)
    px(x,y,c,a*std::clamp(.5f-f(x+.5f,y+.5f),0.f,1.f)); }
static float dBox(float x,float y,float x0,float y0,float x1,float y1,float r){
  float dx=std::fabs(x-(x0+x1)/2)-(x1-x0)/2+r, dy=std::fabs(y-(y0+y1)/2)-(y1-y0)/2+r;
  return std::hypot(max(dx,0.f),max(dy,0.f))+min(max(dx,dy),0.f)-r; }
static float dSeg(float x,float y,float ax,float ay,float bx,float by){
  float ux=bx-ax,uy=by-ay,t=std::clamp(((x-ax)*ux+(y-ay)*uy)/max(ux*ux+uy*uy,1e-9f),0.f,1.f); return std::hypot(x-ax-t*ux,y-ay-t*uy); }
static void rrect(float x0,float y0,float x1,float y1,float r,RGB c,float a=1){ sdf(x0,y0,x1,y1,c,a,[&](float x,float y){return dBox(x,y,x0,y0,x1,y1,r);}); }
static void line(float ax,float ay,float bx,float by,float w,RGB c,float a=1){ sdf(min(ax,bx)-w,min(ay,by)-w,max(ax,bx)+w,max(ay,by)+w,c,a,[&](float x,float y){return dSeg(x,y,ax,ay,bx,by)-w/2;}); }
static void disc(float cx,float cy,float r,RGB c,float a=1){ line(cx,cy,cx,cy,2*r,c,a); }

// ---------- texto ----------
struct Font { FT_Face f; struct Gl{int w,h,l,t,adv;vector<uint8_t> b;}; std::map<std::pair<int,unsigned>,Gl> c;
  Gl& get(int sz,unsigned ch){ auto k=std::make_pair(sz,ch); auto it=c.find(k); if(it!=c.end()) return it->second;
    FT_Set_Pixel_Sizes(f,0,sz); FT_Load_Char(f,ch,FT_LOAD_RENDER|FT_LOAD_NO_HINTING); auto*g=f->glyph; Gl o{int(g->bitmap.width),int(g->bitmap.rows),g->bitmap_left,g->bitmap_top,int(g->linearHoriAdvance>>10),{}};
    for(int y=0;y<o.h;y++) o.b.insert(o.b.end(),g->bitmap.buffer+y*g->bitmap.pitch,g->bitmap.buffer+y*g->bitmap.pitch+o.w);
    return c[k]=o; } };
static Font REG,SEMI;
static vector<unsigned> utf(const string&s){ vector<unsigned> o; for(size_t i=0;i<s.size();){ unsigned char c=s[i]; int n=c<0x80?1:c<0xE0?2:c<0xF0?3:4; unsigned v=n==1?c:c&(0xFF>>(n+1)); for(int k=1;k<n;k++) v=v<<6|(s[i+k]&63); o.push_back(v); i+=n; } return o; }
static float tw(Font&f,int sz,const string&s){ float x=0; for(unsigned c:utf(s)) x+=f.get(sz,c).adv/64.f; return x; }
static void text(Font&f,int sz,float x,float y,const string&s,RGB c,int al=0,float a=1){ // al: 0 esq, 1 centro, 2 dir
  if(al) x-=tw(f,sz,s)*(al==1?.5f:1.f);
  for(unsigned u:utf(s)){ auto&g=f.get(sz,u); for(int j=0;j<g.h;j++) for(int i=0;i<g.w;i++) px(int(lround(x))+g.l+i,int(y)-g.t+j,c,a*g.b[j*g.w+i]/255.f); x+=g.adv/64.f; } }
static string num(float v,int d){ char b[32]; snprintf(b,32,"%.*f",d,v); string s=b; auto p=s.find('.'); if(p!=string::npos) s[p]=','; return s; }

// ---------- dados ----------
struct Data { FILE*f; FrameHeader h0; size_t N,rec; int nf; vector<FrameHeader> hd; vector<float> buf;
  void open(const char*p){ f=fopen(p,"rb"); if(!f||fread(&h0,sizeof h0,1,f)!=1){perror(p);exit(1);} N=size_t(h0.nx)*h0.ny; rec=sizeof(FrameHeader)+N*12;
    fseek(f,0,SEEK_END); nf=int(ftell(f)/rec); buf.resize(N*3); hd.resize(nf); for(int i=0;i<nf;i++){ fseek(f,long(i*rec),SEEK_SET); if(fread(&hd[i],sizeof h0,1,f)!=1) exit(1);} }
  void load(int i){ fseek(f,long(i*rec+sizeof(FrameHeader)),SEEK_SET); if(fread(buf.data(),4,buf.size(),f)!=buf.size()) exit(1); } };
static Data D[2]; static int nx,ny; static float h; static vector<uint8_t> sol;

const float PX[2]={24,972},PW=924,PY=152,S=PW/scene::LX,PH=scene::LY*S;
static float sx(int p,float x){return PX[p]+x*S;} static float sy(float y){return PY+PH-y*S;}
static bool inb(const scene::Box&b,float x,float y){return x>b.x0&&x<b.x1&&y>b.y0&&y<b.y1;}
static bool solidAt(float x,float y){ using namespace scene; for(auto*b:{&UNIT,&SEAT,&BACK,&SHIN,&THIGH,&TORSO,&HEAD}) if(inb(*b,x,y)) return true; return false; }

// colormaps
static RGB ramp(const vector<std::pair<float,unsigned>>&r,float v){ if(v<=r[0].first) return hex(r[0].second);
  for(size_t i=1;i<r.size();i++) if(v<=r[i].first) return mix(hex(r[i-1].second),hex(r[i].second),(v-r[i-1].first)/(r[i].first-r[i-1].first)); return hex(r.back().second); }
static const vector<std::pair<float,unsigned>> TM={{18,0x5aa2f0},{20,0x2a6cc0},{22,0x27466e},{24,0x383838},{26,0x70442c},{28,0xb4531f},{30,0xe8763a}};
static const vector<std::pair<float,unsigned>> VM={{0,0x141414},{.15f,0x16304f},{.3f,0x1757ac},{.6f,0x3987e5},{1.f,0xb7d3f6}};
static vector<RGB> lut(const vector<std::pair<float,unsigned>>&m){ vector<RGB> l(1024); float a=m[0].first,b=m.back().first; for(int i=0;i<1024;i++) l[i]=ramp(m,a+(b-a)*i/1023); return l; }

struct Part{float x,y,age,life;}; static vector<Part> P[2]; static vector<float> trail[2];
static float rnd(){ static unsigned s=12345; s^=s<<13;s^=s>>17;s^=s<<5; return float(s>>8)/16777216.f; }
static float bil(const float*q,float x,float y){ float a=std::clamp(x/h-.5f,0.f,nx-1.001f),b=std::clamp(y/h-.5f,0.f,ny-1.001f); int i=int(a),j=int(b);a-=i;b-=j; const float*p=q+j*nx+i; return (p[0]*(1-a)+p[1]*a)*(1-b)+(p[nx]*(1-a)+p[nx+1]*a)*b; }

static void spawn(Part&p,const FrameHeader&hd){ using namespace scene;
  p.age=0; p.life=1.5f+2.5f*rnd();
  if(rnd()<.10f&&hd.flow>50){ p.x=UNIT.x1+.02f; p.y= hd.flow<200? UNIT.y0+.02f+rnd()*(UNIT.y1-UNIT.y0-.04f) : UNIT.y0+rnd()*(SLOT_TOP-UNIT.y0); return; }
  do{p.x=rnd()*LX;p.y=rnd()*LY;}while(solidAt(p.x,p.y)); }
static void particles(int s,const FrameHeader&hd){
  auto&tr=trail[s]; const int w=int(PW),hh=int(PH);
  for(float&v:tr) v*=.90f;
  const float*u=&D[s].buf[D[s].N],*v=u+D[s].N;
  for(auto&p:P[s]){
    const float dt=1.f/FPS; float a=bil(u,p.x,p.y),b=bil(v,p.x,p.y),mx=p.x+a*dt/2,my=p.y+b*dt/2; a=bil(u,mx,my);b=bil(v,mx,my);
    float x=p.x+a*dt,y=p.y+b*dt,sp=std::hypot(a,b); p.age+=dt;
    if(p.age>p.life||x<=0||y<=0||x>=scene::LX||y>=scene::LY||solidAt(x,y)){spawn(p,hd);continue;}
    float fade=min(1.f,min(p.age/.3f,(p.life-p.age)/.4f)),in=fade*(.20f+.55f*min(1.f,sp/.5f));
    float ax=p.x*S,ay=PH-p.y*S,bx=x*S,by=PH-y*S;
    for(int j=max(0,int(min(ay,by))-2);j<=min(hh-1,int(max(ay,by))+2);j++) for(int i=max(0,int(min(ax,bx))-2);i<=min(w-1,int(max(ax,bx))+2);i++){
      float c=in*std::clamp(1.25f-dSeg(i+.5f,j+.5f,ax,ay,bx,by),0.f,1.f); float&t=tr[j*w+i]; t=max(t,c); }
    p.x=x;p.y=y; } }

static void field(int s,float vm){ // vm: 0 = temperatura, 1 = velocidade
  static const vector<RGB> LT=lut(TM),LV=lut(VM); const size_t N=D[s].N; vector<float> T(D[s].buf.begin(),D[s].buf.begin()+N),V(N);
  const float*u=&D[s].buf[N],*v=u+N; for(size_t i=0;i<N;i++) V[i]=std::hypot(u[i],v[i]);
  vector<uint8_t> ok(N); for(size_t i=0;i<N;i++) ok[i]=!sol[i];
  for(int it=0;it<8;it++){ auto o2=ok; auto T2=T,V2=V; for(int j=0;j<ny;j++) for(int i=0;i<nx;i++){int n=j*nx+i; if(ok[n]) continue; float a=0,b=0;int c=0; // preenche sólidos p/ interpolar
      for(int q=0;q<4;q++){int I=i+(q==0)-(q==1),J=j+(q==2)-(q==3); if(I<0||J<0||I>=nx||J>=ny||!ok[J*nx+I]) continue; a+=T[J*nx+I];b+=V[J*nx+I];c++;} if(c){T2[n]=a/c;V2[n]=b/c;o2[n]=1;}} T=T2;V=V2;ok=o2; }
  auto w4=[](float t,float*w){ w[0]=(1-t)*(1-t)*(1-t)/6; w[1]=(3*t*t*t-6*t*t+4)/6; w[2]=(-3*t*t*t+3*t*t+3*t+1)/6; w[3]=t*t*t/6; };
  const int w=int(PW),hh=int(PH); vector<float> sv(w*hh);
  #pragma omp parallel for
  for(int y=0;y<hh;y++){ float fy=(PH-y-.5f)/S/h-.5f; int j=int(std::floor(fy)); float wy[4]; w4(fy-j,wy);
    for(int x=0;x<w;x++){ float fx=(x+.5f)/S/h-.5f; int i=int(std::floor(fx)); float wx[4]; w4(fx-i,wx); float t=0,q=0;
      for(int b=0;b<4;b++){int J=std::clamp(j-1+b,0,ny-1)*nx; for(int a=0;a<4;a++){int n=J+std::clamp(i-1+a,0,nx-1); float k=wx[a]*wy[b]; t+=k*T[n]; q+=k*V[n];}}
      sv[y*w+x]=q; RGB c{0,0,0};
      if(vm<1) c=LT[std::clamp(int((t-18)/12*1023),0,1023)]; if(vm>0) c=mix(c,LV[std::clamp(int(q*1023),0,1023)],vm);
      img[(int(PY)+y)*W+int(PX[s])+x]=mix(c,{255,255,255},trail[s][y*w+x]*.8f); } }
  if(vm>0) for(int y=1;y<hh-1;y++) for(int x=1;x<w-1;x++){ // isolinha de 0,15 m/s
    float gx=(sv[y*w+x+1]-sv[y*w+x-1])/2,gy=(sv[(y+1)*w+x]-sv[(y-1)*w+x])/2,g=std::hypot(gx,gy); if(g<1e-5f) continue;
    px(int(PX[s])+x,int(PY)+y,INK,vm*.8f*std::clamp(1.2f-std::fabs(sv[y*w+x]-scene::DRAFT)/g,0.f,1.f)); } }

static void furniture(int s,const FrameHeader&hd){ using namespace scene;
  auto X=[&](float x){return sx(s,x);}; auto cap=[&](float ax,float ay,float bx,float by,float r,RGB c){line(X(ax),sy(ay),X(bx),sy(by),2*r*S,c);};
  RGB sofa=hex(0x55524d),sofa2=hex(0x6a665f),skin=hex(0xe3e1dc),body=hex(0xc3c2b7);
  rrect(X(3.62f),sy(.90f),X(3.90f),sy(.04f),14,sofa); rrect(X(2.99f),sy(.45f),X(3.80f),sy(.06f),12,sofa2);
  cap(3.08f,.06f,3.08f,.01f,.02f,sofa); cap(3.80f,.05f,3.80f,.01f,.02f,sofa);
  cap(3.52f,.60f,3.52f,.98f,.125f,body); cap(3.50f,.54f,2.94f,.54f,.085f,body); cap(2.92f,.50f,2.92f,.10f,.062f,body); cap(2.92f,.045f,2.80f,.045f,.04f,body);
  cap(3.51f,1.0f,3.50f,1.15f,.05f,skin); cap(3.50f,1.24f,3.50f,1.26f,.115f,skin); cap(3.46f,.94f,3.36f,.72f,.047f,skin); cap(3.36f,.72f,3.10f,.67f,.04f,skin);
  // aparelho
  rrect(X(0),sy(UNIT.y1),X(UNIT.x1),sy(UNIT.y0),10,hex(0xe8e8e6)); rrect(X(0),sy(UNIT.y1),X(.05f),sy(UNIT.y0),0,hex(0xe8e8e6));
  bool micro=hd.flow<200&&hd.phase==1;
  if(micro) for(int j=0;j<9;j++) for(int i=0;i<2;i++) disc(X(UNIT.x1)-5-6*i,sy(UNIT.y0)-6-5.6f*j,1.4f,hex(0x474747));
  else if(hd.flow>1){ rrect(X(.12f),sy(SLOT_TOP),X(UNIT.x1),sy(UNIT.y0),2,hex(0x303030)); line(X(.15f),sy(2.235f),X(.29f),sy(2.19f),3.5f,INK); }
  // ponto de medição
  float x0=X(PROBE.x0),x1=X(PROBE.x1),y0=sy(PROBE.y1),y1=sy(PROBE.y0); 
  for(float q=x0;q<x1;q+=9){line(q,y0,min(q+4,x1),y0,1.5f,INK,.9f);line(q,y1,min(q+4,x1),y1,1.5f,INK,.9f);} for(float q=y0;q<y1;q+=9){line(x0,q,x0,min(q+4,y1),1.5f,INK,.9f);line(x1,q,x1,min(q+4,y1),1.5f,INK,.9f);} }

static float avg(int s,float FrameHeader::*m,int fr,float win){ double q=0;int c=0; for(int i=fr;i>=0&&D[s].hd[i].t>D[s].hd[fr].t-win;i--){q+=D[s].hd[i].*m;c++;} return float(q/c); }
struct Ax{float x0,y0,x1,y1,tmax,v0,v1; float X(float t)const{return x0+(x1-x0)*t/tmax;} float Y(float v)const{return y1-(y1-y0)*(v-v0)/(v1-v0);} };
static void chart(const Ax&a,const string&title,const vector<float>&ticks,int dec,float FrameHeader::*m,int fr,float tsw,float ref,const string&refl){
  rrect(a.x0-62,a.y0-62,a.x1+104,a.y1+44,8,SURF); text(SEMI,19,a.x0-44,a.y0-30,title,INK);
  for(float v:ticks){ line(a.x0,a.Y(v),a.x1,a.Y(v),1,v==a.v0?AXIS:GRID); text(REG,15,a.x0-10,a.Y(v)+5,num(v,dec),INK2,2); }
  for(int t=0;t<=int(a.tmax);t+=120) text(REG,15,a.X(t),a.y1+24,std::to_string(t/60)+" min",INK2,1);
  if(D[0].hd[fr].t>=tsw){ line(a.X(tsw),a.y0,a.X(tsw),a.y1,1,AXIS); text(REG,14,a.X(tsw)+6,a.y0+6,"24 °C atingidos",INK2); }
  line(a.x0,a.Y(ref),a.x1,a.Y(ref),1.2f,INK2,.8f); text(REG,14,a.x0+12,a.Y(ref)+18,refl,INK2);
  float e[2]; for(int s=0;s<2;s++){ auto f=[&](int i){return std::clamp(avg(s,m,i,5),a.v0,a.v1);};
    for(int i=1;i<=fr;i++) line(a.X(D[s].hd[i-1].t),a.Y(f(i-1)),a.X(D[s].hd[i].t),a.Y(f(i)),2.4f,SER[s],.8f);
    e[s]=a.Y(f(fr)); }
  float X=a.X(D[0].hd[fr].t); for(int s=0;s<2;s++){disc(X,e[s],6.5f,SURF);disc(X,e[s],4.5f,SER[s]);}
  if(D[0].hd[fr].t>=tsw+4){ int up=e[0]<=e[1]?0:1; float l[2]={e[0],e[1]}; float gap=20-std::fabs(l[0]-l[1]); if(gap>0){l[up]-=gap/2;l[1-up]+=gap/2;}
    for(int s=0;s<2;s++) text(SEMI,15,X+13,l[s]+5,SHORT[s],INK); }
  else text(SEMI,15,X+13,e[0]+5,"Ambos",INK); }


static void frame(int fr,bool final,int last,float tsw){
  for(auto&p:img) p=PAGE;
  const float t=D[0].hd[fr].t, tv=tsw+(D[0].hd[last].t-tsw)*.5f, vm=std::clamp((t-tv)/8.f,0.f,1.f); const bool sw=t>=tsw;
  text(SEMI,34,24,50,"Como o ar circula: ar-condicionado comum × Samsung WindFree",INK);
  text(REG,20,24,82,!sw?"Etapa 1 · Resfriamento rápido: os dois aparelhos sopram pela aleta":
    vm<.5f?"Etapa 2 · Sala a 24 °C: o comum continua soprando; o WindFree fecha a aleta e solta o ar pelos microfuros":
           "Etapa 2 · Velocidade do ar: a linha branca marca 0,15 m/s, o limite do que se considera ar parado",INK2);
  char b[32]; snprintf(b,32,"%d:%02d",int(t+.01f)/60,int(t+.01f)%60); text(SEMI,34,W-24,50,b,INK,2); text(REG,16,W-24,82,"tempo na sala (min:s)",INK2,2);
  for(int s=0;s<2;s++){ auto&hd=D[s].hd[fr]; field(s,vm); furniture(s,hd);
    rrect(PX[s],118,PX[s]+16,134,4,SER[s]); text(SEMI,22,PX[s]+26,134,NAME[s],INK);
    string m= hd.t<=.4f?"ligando":(s==1&&sw)?"microfuros · "+num(hd.flow,0)+" m³/h":"aleta aberta · "+num(hd.flow,0)+" m³/h"; text(REG,18,PX[s]+PW,134,m,INK2,2);
    // rótulo da sonda
    string q=num(avg(s,&FrameHeader::probeU,fr,5),2)+" m/s"; float bx=sx(s,scene::PROBE.x1)+66,by=sy(1.66f); float w=max(tw(SEMI,24,q),tw(REG,14,"ar no rosto"))+24;
    line(sx(s,scene::PROBE.x1),sy(scene::PROBE.y1),bx,by+4,1.5f,INK,.8f); rrect(bx,by-50,bx+w,by+10,6,PAGE,.82f); text(REG,14,bx+12,by-32,"ar no rosto",INK2); text(SEMI,24,bx+12,by-4,q,INK); }
  // legenda de cores
  { float x0=W/2-190,x1=W/2+190,y=658; const auto&m=vm<.5f?TM:VM; float a=m[0].first,e=m.back().first; for(int x=int(x0);x<x1;x++) for(int j=0;j<12;j++) px(x,int(y)+j,ramp(m,a+(e-a)*(x-x0)/(x1-x0)),1);
    text(REG,16,x0-12,y+12,vm<.5f?"Temperatura   18 °C":"Velocidade   0 m/s",INK2,2); text(REG,16,x1+12,y+12,vm<.5f?"30 °C":"1 m/s",INK2);
    text(REG,15,PX[1]+PW,y+12,"Traços: ar em velocidade real · Relógio: 10× acelerado",INK2,2); }
  float tm=D[0].hd[last].t;
  chart({86,752,556,980,tm,0,1},"Velocidade do ar no rosto (m/s, média de 5 s)",{0,.2f,.4f,.6f,.8f,1},1,&FrameHeader::probeU,fr,tsw,.15f,"limite 0,15");
  chart({738,752,1206,980,tm,22,30},"Temperatura média na zona ocupada (°C)",{22,24,26,28,30},0,&FrameHeader::meanT,fr,tsw,24,"ajuste: 24");
  // tabela
  { float x0=1326,x1=W-24,y0=690; rrect(x0,y0,x1,1024,8,SURF); float c1=x1-150,c2=x1-20,win=final?120.f:5.f;
    text(SEMI,19,x0+18,y0+32,final?"Média dos 2 min finais":"Agora",INK);
    for(int s=0;s<2;s++){float X=s?c2:c1; text(SEMI,16,X,y0+32,SHORT[s],INK,2); float w=tw(SEMI,16,SHORT[s]); rrect(X-w-18,y0+20,X-w-7,y0+31,3,SER[s]);}
    struct Row{const char*n;float FrameHeader::*m;int d;float k;const char*u;} R[]={{"Ar no rosto",&FrameHeader::probeU,2,1," m/s"},{"Temperatura no rosto",&FrameHeader::probeT,1,1," °C"},{"Temperatura média",&FrameHeader::meanT,1,1," °C"},{"Zona ocupada > 0,15 m/s",&FrameHeader::draftFrac,0,100," %"},{"Vazão de ar",&FrameHeader::flow,0,1," m³/h"}};
    for(int r=0;r<5;r++){ float y=y0+84+r*54; line(x0+18,y-32,x1-18,y-32,1,GRID); text(REG,18,x0+18,y,R[r].n,INK2); for(int s=0;s<2;s++) text(SEMI,20,s?c2:c1,y,num(avg(s,R[r].m,fr,win)*R[r].k,R[r].d)+R[r].u,INK,2); } }
  text(REG,15,24,1058,"Simulação CFD 3D ilustrativa (corte no centro da sala de 5,1 × 3,5 × 2,7 m). Vazões e geometria são hipóteses típicas de 12.000 BTU/h, não dados medidos nem fornecidos pela Samsung.",INK2);
}
int main(int c,char**v){
  if(c<4){fprintf(stderr,"uso: %s <comum.bin> <windfree.bin> <dir_fontes> [quadro]\n",v[0]);return 1;}
  FT_Library ft; FT_Init_FreeType(&ft); string d=v[3]; if(FT_New_Face(ft,(d+"/Inter-Regular.otf").c_str(),0,&REG.f)||FT_New_Face(ft,(d+"/Inter-SemiBold.otf").c_str(),0,&SEMI.f)){fprintf(stderr,"fontes Inter não encontradas em %s\n",d.c_str());return 1;}
  D[0].open(v[1]);D[1].open(v[2]); nx=D[0].h0.nx;ny=D[0].h0.ny;h=scene::LX/nx; int last=min(D[0].nf,D[1].nf)-1; float tsw=1e9; for(int i=last;i>=0;i--) if(D[0].hd[i].phase==1) tsw=D[0].hd[i].t;
  sol.resize(nx*ny); for(int j=0;j<ny;j++) for(int i=0;i<nx;i++) sol[j*nx+i]=solidAt((i+.5f)*h,(j+.5f)*h);
  for(int s=0;s<2;s++){trail[s].assign(int(PW)*int(PH),0);P[s].resize(2600);for(auto&p:P[s]){spawn(p,D[s].hd[0]);p.age=rnd()*p.life;}}
  int only=c>4?atoi(v[4]):-1; vector<uint8_t> o(W*H*3);
  for(int f=only<0?0:max(0,only-60);f<=(only<0?last+HOLD:only);f++){ int fr=min(f,last); if(f<=last) for(auto&q:D) q.load(fr);
    for(int s=0;s<2;s++) particles(s,D[s].hd[fr]);
    if(only>=0&&f!=only) continue;
    frame(fr,f>=last,last,tsw); for(int i=0;i<W*H;i++){o[3*i]=uint8_t(img[i].r+.5f);o[3*i+1]=uint8_t(img[i].g+.5f);o[3*i+2]=uint8_t(img[i].b+.5f);}
    if(fwrite(o.data(),1,o.size(),stdout)!=o.size()) return 1; } }
