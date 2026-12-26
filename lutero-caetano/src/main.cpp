// Animação "Fé e obras: Lutero e Caetano". Escreve rgb24 em stdout. uso: video <dir_fontes> [quadro|-1] [tempos.txt]
// video --textos lista "cena fala inicio fim texto"; narrar.py usa isso para gerar o áudio e tempos.txt.
#include "draw.hpp"
struct P{float x,y;};
const RGB PAP=hex(0xf3e8d2),PAP2=hex(0xe7d8ba),TIN=hex(0x2b2118),TIN2=hex(0x75654f),AZ=hex(0x2f567a),VM_=hex(0xa33327),VD=hex(0x5d7d3b),VD2=hex(0x7f9d4f),MAD=hex(0x6b4a2f),OURO=hex(0xd9a02e),UVA=hex(0x6d3f86),PELE=hex(0xd8ab84);
static Font BOLD;
static float ss(float a,float b,float t){ t=std::clamp((t-a)/(b-a),0.f,1.f); return t*t*(3-2*t); }
static float rnd(int i){ float s=std::sin(i*127.1f+11.7f)*43758.547f; return s-std::floor(s); }
static vector<P> smooth(const vector<P>&p,bool closed,int m=10){ vector<P> o; int n=int(p.size()),e=closed?n:n-1;
  auto at=[&](int i){ return closed?p[(i%n+n)%n]:p[std::clamp(i,0,n-1)]; };
  for(int i=0;i<e;i++) for(int k=0;k<m;k++){ float t=float(k)/m,t2=t*t,t3=t2*t; P a=at(i-1),b=at(i),c=at(i+1),d=at(i+2);
    auto f=[&](float A,float B,float C,float D){ return .5f*(2*B+(C-A)*t+(2*A-5*B+4*C-D)*t2+(3*B-A-3*C+D)*t3); }; o.push_back({f(a.x,b.x,c.x,d.x),f(a.y,b.y,c.y,d.y)}); }
  if(!closed) o.push_back(p.back()); return o; }
static void poly(const vector<P>&p,RGB c,float a=1){ float y0=1e9,y1=-1e9; for(auto&q:p){ y0=min(y0,q.y); y1=max(y1,q.y); } int n=int(p.size());
  #pragma omp parallel for schedule(dynamic,16)
  for(int y=max(0,int(y0));y<=min(H-1,int(y1));y++){ float cov[W+2]={}; bool any=false; for(int s=0;s<4;s++){ float Y=y+(s+.5f)/4; float xs[64]; int m=0;
      for(int i=0;i<n;i++){ P u=p[i],v=p[(i+1)%n]; if((u.y<=Y)!=(v.y<=Y)&&m<64) xs[m++]=u.x+(Y-u.y)/(v.y-u.y)*(v.x-u.x); }
      std::sort(xs,xs+m); for(int i=0;i+1<m;i+=2){ float l=std::clamp(xs[i],0.f,float(W)),r=std::clamp(xs[i+1],0.f,float(W)); any=true; for(int x=int(l);x<=int(r)&&x<W;x++) cov[x]+=max(0.f,min(r,x+1.f)-max(l,float(x)))/4; } }
    if(any) for(int x=0;x<W;x++) if(cov[x]>0) px(x,y,c,a*cov[x]); } }
static void ell(float cx,float cy,float rx,float ry,RGB c,float a=1,float rot=0){ vector<P> p; float C=std::cos(rot),S=std::sin(rot); for(int i=0;i<40;i++){ float t=i*6.2831853f/40,x=rx*std::cos(t),y=ry*std::sin(t); p.push_back({cx+x*C-y*S,cy+x*S+y*C}); } poly(p,c,a); }
static void stroke(const vector<P>&p,float w0,float w1,RGB c,float g=1,float a=1){ int n=int(p.size()); float m=g*(n-1); for(int i=0;i<n-1&&i<m;i++){ float f=min(1.f,m-i),t=float(i)/(n-1); P b{p[i].x+(p[i+1].x-p[i].x)*f,p[i].y+(p[i+1].y-p[i].y)*f}; line(p[i].x,p[i].y,b.x,b.y,w0+(w1-w0)*t,c,a); } }
static vector<string> wrap(Font&f,int sz,const string&s,float w){ vector<string> o; string cur; size_t i=0; while(i<s.size()){ size_t j=s.find(' ',i); if(j==string::npos) j=s.size(); string t=cur.empty()?s.substr(i,j-i):cur+" "+s.substr(i,j-i); if(!cur.empty()&&tw(f,sz,t)>w){ o.push_back(cur); t=s.substr(i,j-i); } cur=t; i=j+1; } if(!cur.empty()) o.push_back(cur); return o; }
static void para(Font&f,int sz,float x,float y,const string&s,RGB c,float w,int al=0,float a=1){ for(auto&l:wrap(f,sz,s,w)){ text(f,sz,x,y,l,c,al,a); y+=sz*1.35f; } }

// Personagens sem rosto, mesma altura. d = +1 olha para a direita. gesto 0..1 levanta o braço.
static void pessoa(float x,float y,float s,int d,bool card,float g,float a=1,float t=0){
  auto X=[&](float u){ return x+d*u*s; }; auto Y=[&](float v){ return y+(v+(v<-200?2*std::sin(t*1.6f+(card?1:0)):0))*s; }; auto B=[&](vector<P> p,RGB c){ for(auto&q:p) q={X(q.x),Y(q.y)}; poly(smooth(p,true),c,a); };
  const RGB roupa=card?VM_:hex(0x37302b),som=mix(roupa,TIN,.35f),luz=mix(roupa,PAP,.13f);
  B({{-112,0},{-108,-170},{-88,-330},{-62,-405},{0,-425},{58,-402},{84,-330},{104,-170},{116,0}},roupa);
  B({{-112,0},{-108,-170},{-88,-330},{-62,-400},{-38,-330},{-46,-170},{-40,0}},som);
  if(card){ B({{-84,-300},{-72,-398},{0,-428},{68,-396},{86,-300},{40,-262},{0,-254},{-44,-262}},luz); line(X(22),Y(-385),X(26),Y(-270),4*s,OURO,a); line(X(26),Y(-262),X(26),Y(-228),7*s,OURO,a); line(X(15),Y(-250),X(37),Y(-250),7*s,OURO,a); }
  else { line(X(-70),Y(-215),X(86),Y(-215),9*s,hex(0x8a6f4c),a); line(X(52),Y(-213),X(58),Y(-120),6*s,hex(0x8a6f4c),a); B({{-66,-395},{-58,-452},{-20,-440},{30,-418},{62,-392},{20,-372},{-30,-372}},luz); }
  rrect(min(X(-20),X(22)),Y(-450),max(X(-20),X(22)),Y(-405),8*s,mix(PELE,TIN,.15f),a);
  ell(X(4),Y(-490),44*s,54*s,PELE,a); ell(X(48),Y(-484),8*s,12*s,PELE,a);
  if(card){ B({{-44,-478},{-46,-520},{-20,-546},{24,-548},{46,-522},{40,-514},{0,-520},{-26,-500},{-32,-470}},hex(0x8c8379)); ell(X(4),Y(-528),104*s,15*s,VM_,a); B({{-46,-528},{-40,-574},{0,-590},{44,-574},{52,-528}},VM_); line(X(-44),Y(-536),X(50),Y(-536),6*s,som,a);
    line(X(-88),Y(-526),X(-92),Y(-420),4*s,VM_,a); disc(X(-92),Y(-414),9*s,VM_,a); }
  else { B({{-42,-466},{-50,-502},{-40,-530},{0,-541},{40,-530},{49,-508},{20,-510},{-14,-500},{-24,-466}},hex(0x4a3524)); ell(X(0),Y(-538),29*s,10*s,PELE,a); }
  P o{X(46),Y(-368)},c{X(96+14*g),Y(-300-10*g)},m{X(120+50*g),Y(-262-(120+8*std::sin(t*2))*g)}; line(o.x,o.y,c.x,c.y,46*s,luz,a); line(c.x,c.y,m.x,m.y,38*s,luz,a); float L=std::hypot(m.x-c.x,m.y-c.y); P u{(m.x-c.x)/L,(m.y-c.y)/L}; disc(m.x+u.x*20*s,m.y+u.y*20*s,15*s,PELE,a); if(g>.5f) line(m.x+u.x*26*s,m.y+u.y*26*s,m.x+u.x*50*s,m.y+u.y*50*s,9*s,PELE,a); }
static void cruz(float x,float y,float s,RGB c,float a=1){ line(x,y-s,x,y+s,s*.26f,c,a); line(x-s*.6f,y-s*.35f,x+s*.6f,y-s*.35f,s*.26f,c,a); }
static void folha(float x,float y,float r,float an,RGB c,float a=1){ ell(x+std::cos(an)*r*.8f,y+std::sin(an)*r*.8f,r,r*.5f,c,a,an); }

static void chao(float y){ poly({{0,y},{float(W),y},{float(W),850},{0,850}},PAP2); line(0,y,W,y,3,mix(PAP2,TIN,.25f)); }
static void rotulo(float x,float y,const string&s,RGB c,float a){ float w=tw(SEMI,30,s); rrect(x-w/2-20,y-34,x+w/2+20,y+16,12,c,a); text(SEMI,30,x,y,s,PAP,1,a); }

// ---------- cenas ----------
struct Fala{ float t; const char* s; };
struct Cena{ float dur;  const char* titulo; const char* nota; vector<Fala> f; std::function<void(float)> des; };
static void arvore(float x,float y,float an,float L,float w,int n,int id,float g,vector<P>&pt){ float k=std::clamp(g,0.f,1.f); if(k<=0) return; float x1=x+std::cos(an)*L*k,y1=y+std::sin(an)*L*k; line(x,y,x1,y1,w*(.3f+.7f*k),MAD); if(n==0||g<1){ if(n<=1) pt.push_back({x1,y1}); return; }
  for(int i=0;i<(n>3?3:2);i++){ float da=(n>3?(i-1)*.62f:(i-.5f)*.95f)+(rnd(id*7+i)-.5f)*.25f; arvore(x1,y1,an+da,L*(.70f+.1f*rnd(id*3+i)),w*.66f,n-1,id*3+i+1,(g-1)*1.02f,pt); } }

static void cena1(float t){ chao(720);
  // janela gótica com a silhueta da cidade
  { vector<P> j; for(int i=0;i<=20;i++){ float a=3.14159f*(1+i/20.f); j.push_back({960+150*std::cos(a),330+150*std::sin(a)}); } j.push_back({1110,600}); j.push_back({810,600}); poly(j,hex(0xbcd3da));
    RGB c=hex(0x7f9aa3); poly({{815,600},{815,520},{850,490},{885,520},{885,470},{905,470},{905,410},{922,370},{939,410},{939,470},{970,470},{970,530},{1010,495},{1050,530},{1050,450},{1066,415},{1082,450},{1082,520},{1105,520},{1105,600}},c);
    for(int i=0;i<=20;i++) if(i){ float a=3.14159f*(1+(i-1)/20.f),b=3.14159f*(1+i/20.f); line(960+150*std::cos(a),330+150*std::sin(a),960+150*std::cos(b),330+150*std::sin(b),14,MAD); }
    line(810,330,810,600,14,MAD); line(1110,330,1110,600,14,MAD); line(796,600,1124,600,20,MAD); line(960,180,960,600,8,MAD); line(810,400,1110,400,8,MAD); }
  float e=1-ss(0,1.6f,t); pessoa(480-300*e,790,1.0f,1,false,ss(4.5f,5.3f,t)*(1-ss(8.5f,9.3f,t)),1,t); pessoa(1440+300*e,790,1.0f,-1,true,ss(9.6f,10.4f,t)*(1-ss(14,15,t)),1,t);
  poly({{790,640},{1130,640},{1160,668},{760,668}},hex(0x8a6340)); poly({{760,668},{1160,668},{1160,690},{760,690}},MAD); line(800,690,790,800,22,MAD); line(1120,690,1130,800,22,MAD);
  float L=ss(9.6f,10.4f,t); poly({{900,636},{958,626},{958,650},{892,658}},PAP); poly({{962,626},{1020,636},{1028,658},{962,650}},PAP); line(960,626,960,652,3,TIN2); (void)L;
  float a=ss(1.2f,2,t); rotulo(480,150,"Martinho Lutero, frade",AZ,a); rotulo(1440,150,"Tomás Caetano, cardeal",VM_,a); }
static void cena2(float t){ chao(740); vector<P> pt; float g=ss(0,1,t)*.4f+max(0.f,t-.4f)*1.35f; 
  { float r=ss(.2f,2,t); for(int s=-1;s<=1;s+=2) for(int k=0;k<3;k++) stroke(smooth({{960.f+s*8,742},{960.f+s*(50+34*k),765.f+10*k},{960.f+s*(90+75*k),790.f+14*k}},false),20-4*k,3,mix(MAD,OURO,.25f),r); }
  arvore(960,748,-1.5708f,165,46,5,1,g,pt); float f=ss(3,6,t);
  for(size_t i=0;i<pt.size();i++) for(int k=0;k<6;k++){ float an=rnd(int(i)*9+k)*6.28f; folha(pt[i].x,pt[i].y,26*f*(.7f+.5f*rnd(int(i)*5+k)),an+.05f*std::sin(t*1.5f+i),k%2?VD:VD2); }
  int n=0; for(size_t i=3;i<pt.size()&&n<13;i+=max<size_t>(1,pt.size()/13),n++){ float a=ss(8.4f+n*.22f,8.9f+n*.22f,t); if(a>0){ disc(pt[i].x,pt[i].y+16,19*a,hex(0xc8392b)); disc(pt[i].x-6,pt[i].y+10,5*a,hex(0xe98b78)); line(pt[i].x,pt[i].y,pt[i].x+3,pt[i].y-8,3,MAD,a); } }
  rotulo(1400,812,"raiz: a fé na promessa de Cristo",AZ,ss(1.5f,2.3f,t)); float b=ss(11.8f,12.5f,t); rotulo(1500,300,"frutos: as boas obras",hex(0xb23427),b);
  pessoa(300,800,.85f,1,false,ss(1,2,t),ss(0,.6f,t),t); }
static void cacho(float x,float y,float a){ int id=0; for(int r=0;r<5;r++) for(int i=0;i<5-r;i++,id++){ float b=ss(id*.05f,.3f+id*.05f,a); float X=x+(i-(4-r)/2.f)*23,Y=y+r*20; disc(X,Y,13*b,UVA); disc(X-4,Y-4,4*b,hex(0xa67dbb)); } }
static void cena3(float t){ chao(740);
  line(560,250,560,745,14,hex(0xa58a63)); line(1740,250,1740,745,14,hex(0xa58a63)); line(560,300,1740,300,5,hex(0xa58a63)); line(560,470,1740,470,5,hex(0xa58a63));
  auto tr=smooth({{690,748},{705,640},{672,540},{700,430},{690,330}},false,14); auto r1=smooth({{696,400},{800,330},{960,318},{1130,290},{1300,312},{1480,290},{1680,310}},false,14), r2=smooth({{680,560},{800,490},{980,486},{1160,462},{1340,482},{1500,462},{1690,478}},false,14);
  float g=ss(.2f,2.2f,t),h=ss(1.6f,4.4f,t); stroke(tr,58,40,MAD,g); stroke(r1,26,8,MAD,h); stroke(r2,26,8,MAD,h);
  int q=0; for(auto*r:{&r1,&r2}) for(size_t i=10;i<r->size();i+=6,q++){ float a=ss(2.4f+i*.025f,3.2f+i*.025f,t); auto p=(*r)[i]; float an=(q%2?-1.f:1.f)*1.2f+.05f*std::sin(t+q); for(int k=-1;k<=1;k++) folha(p.x,p.y,25*a,an+k*.65f,q%3?VD:VD2); }
  if(t>5){ float a=ss(5,6,t); for(auto*r:{&r1,&r2}) for(int k=0;k<16;k++){ float u=std::fmod(k/16.f+t*.11f,1.f); float s=u*(tr.size()*.55f+r->size()); size_t i=size_t(s),nt=size_t(tr.size()*(r==&r1?.72f:.42f)); P p=i<nt?tr[i]:(*r)[min(r->size()-1,i-nt)]; disc(p.x,p.y,7,OURO,a*(1-ss(.92f,1,u))); } }
  int c=0; for(float x:{900.f,1130.f,1370.f,1590.f}) for(int j=0;j<2;j++,c++) cacho(x+(j?-40:0),(j?510:340),t-9.2f-c*.22f);
  rotulo(690,828,"videira: Cristo",VM_,ss(1.4f,2.2f,t)); rotulo(1130,828,"seiva: a graça",hex(0x9a6c12),ss(5.2f,6,t)); rotulo(1560,828,"uvas: as obras",UVA,ss(10.5f,11.3f,t));
  pessoa(270,800,.85f,1,true,ss(1,2,t),ss(0,.6f,t),t); }
static void cena4(float t){ chao(740); pessoa(290,800,1.0f,1,true,ss(.3f,1.2f,t),1,t); const char* A[3]={"Ter certeza do perdão não basta","O perdão não vem sem o amor a Deus","Perdoado, o fiel ainda repara o mal"}; const char* B[3]={"É preciso arrepender-se de verdade.","Os dois chegam juntos, não um depois do outro.","É a chamada satisfação: orar, jejuar, ajudar o próximo."};
  for(int i=0;i<3;i++){ float a=ss(.8f+i*4.6f,1.6f+i*4.6f,t),y=170+i*190,x=620+60*(1-a); rrect(x,y,x+1160,y+160,18,hex(0xfbf4e4),a); rrect(x,y,x+12,y+160,6,VM_,a); float cx=x+100,cy=y+80;
    if(i==0){ line(cx-34,cy+4,cx-10,cy+30,12,VM_,a*.45f); line(cx-10,cy+30,cx+38,cy-32,12,VM_,a*.45f); line(cx-44,cy-38,cx+44,cy+38,9,TIN,a); }
    if(i==1){ for(int s=-1;s<=1;s+=2){ vector<P> p; for(int k=0;k<40;k++){ float u=k*6.2832f/40; p.push_back({cx+s*19+1.7f*16*std::pow(std::sin(u),3.f),cy-1.7f*(13*std::cos(u)-5*std::cos(2*u)-2*std::cos(3*u)-std::cos(4*u))}); } poly(p,s<0?VM_:OURO,a*.85f); } }
    if(i==2){ line(cx-40,cy+38,cx+18,cy-20,13,MAD,a); line(cx-4,cy-42,cx+42,cy+4,28,hex(0x6d6a66),a); }
    text(BOLD,40,x+200,y+70,A[i],TIN,0,a); text(REG,30,x+200,y+118,B[i],TIN2,0,a); } }
static void cena5(float t){ chao(740); pessoa(270,800,1.0f,1,false,ss(.3f,1.2f,t),1,t);
  float a=ss(.8f,1.8f,t); for(int i=0;i<16;i++){ float u=i*6.2832f/16+t*.08f; line(700+115*std::cos(u),400+115*std::sin(u),700+(140+8*std::sin(t*2+i))*std::cos(u),400+(140+8*std::sin(t*2+i))*std::sin(u),6,OURO,a); } disc(700,400,100,hex(0xfbf0cf),a); cruz(700,405,58,TIN,a); rotulo(700,640,"a fé olha para Cristo",AZ,a);
  // escada que nunca termina
  float b=ss(5,6,t); int n=int(std::clamp((t-5)*2.6f,0.f,12.f)); for(int i=0;i<12;i++){ float c=std::clamp((t-5)*2.6f-i,0.f,1.f); if(c<=0) continue; float x=1000+i*70,y=735-i*42; poly({{x,y-42*c},{x+70,y-42*c},{x+70,738},{x,738}},mix(hex(0xc9b48c),PAP,i/12.f),.95f); line(x,y-42*c,x+70,y-42*c,4,TIN2); }
  if(b>0){ float s=std::clamp((t-5.6f)*1.3f,0.f,8.f); int i=int(s); float f=s-i,x=1035+(i+f)*70,y=693-(i+ss(.2f,.8f,f))*42; float w=std::sin(t*9)*(s<8?1:0); line(x,y-44,x-13*w,y,11,TIN,b); line(x,y-44,x+13*w,y,11,TIN,b); line(x,y-88,x,y-44,24,TIN,b); disc(x,y-116,16,TIN,b); line(x,y-84,x+24,y-58,8,TIN,b); }
  float q=ss(9.2f,10,t); para(BOLD,52,1290,215,"“Já fiz o bastante?”",AZ,700,1,q); (void)n; }
static void cena6(float t){ chao(740); pessoa(330,800,.95f,1,false,ss(1,2,t)*.35f,1,t); pessoa(1590,800,.95f,-1,true,ss(1,2,t)*.35f,1,t);
  float a=ss(.4f,1.4f,t); rrect(634,176,1294,704,10,mix(PAP2,TIN,.3f),a*.6f); rrect(626,166,1286,694,10,hex(0xfdf8ec),a); text(BOLD,46,956,240,"1999",TIN,1,a); text(SEMI,28,956,284,"Declaração Conjunta sobre a Justificação",TIN2,1,a); line(696,312,1216,312,3,PAP2,a);
  float b=ss(6,7,t); para(REG,34,956,372,"Só pela graça, na fé em Cristo e não por mérito nosso, somos aceitos por Deus, que nos chama às boas obras.",TIN,540,1,b);
  auto sig=[&](float x,RGB c,float t0){ float g=ss(t0,t0+1.4f,t); vector<P> p; for(int i=0;i<9;i++) p.push_back({x+i*24.f,628+(i%2?-20.f:12.f)*(1-.06f*i)}); if(g>0) stroke(smooth(p,false),5,3,c,g); line(x-8,656,x+205,656,2,TIN2,a); }; sig(690,AZ,2.2f); sig(1024,VM_,3.2f);
  float c=ss(12,13,t); if(c>0){ disc(1286,176,50,OURO,c); text(BOLD,64,1286,199,"?",TIN,1,c); } }

// Relógio da narração -> relógio original da animação, linear entre os inícios das falas.
struct Tempo{ vector<float> n,o; float operator()(float t)const{ for(size_t i=1;i<n.size();i++) if(t<=n[i]||i+1==n.size()) return o[i-1]+(t-n[i-1])*(o[i]-o[i-1])/(n[i]-n[i-1]); return t; } };
int main(int argc,char**argv){ if(argc<2) return 1; FT_Library l; FT_Init_FreeType(&l); string d=argv[1]; const bool textos=d=="--textos"; auto ld=[&](Font&f,const char*n){ if(FT_New_Face(l,(d+"/"+n).c_str(),0,&f.f)){ fprintf(stderr,"fonte %s não encontrada\n",n); exit(1);} }; if(!textos){ ld(REG,"Inter-Regular.otf"); ld(SEMI,"Inter-SemiBold.otf"); ld(BOLD,"InterDisplay-Bold.otf"); }
  vector<Cena> C={
   {20,"Fé e obras: Lutero e Caetano","Encenação simbólica, sem retratos reais",{{.8f,"Augsburgo, outubro de 1518. O frade Lutero fica diante do cardeal Caetano."},{5,"Discutem as indulgências e o papel da fé no sacramento."},{9.8f,"Em 1532, Caetano volta ao debate com um livro sobre a fé e as obras."},{14.6f,"Para os dois, tudo começa na graça de Deus. A briga é sobre o que vem depois."}},cena1},
   {16.5f,"A árvore de Lutero","Lutero usa a imagem em “A Liberdade do Cristão” (1520), a partir de Mateus 7,18",{{.4f,"Para Lutero, a pessoa é perdoada só pela fé, ao confiar na promessa de Cristo."},{5.2f,"É como uma árvore que já está viva."},{8.2f,"As maçãs vêm depois. Mostram que ela vive, mas não lhe dão vida."},{12.6f,"As maçãs são as boas obras."}},cena2},
   {19,"A videira do lado católico","Caetano fala de cabeça e membros (1532). O Concílio de Trento acrescenta a videira (1547), de João 15",{{.4f,"Para Caetano, o fiel perdoado é membro vivo de Cristo, que é a cabeça."},{5,"É como o ramo ligado à videira. A seiva é a graça."},{9.2f,"O ramo dá uvas de verdade, e elas contam no caminho para a vida eterna."},{14.4f,"Esse mérito existe, mas só porque vem de Cristo."}},cena3},
   {16,"As objeções de Caetano","Resumo de argumentos do cardeal contra os luteranos",{{.4f,"Primeiro: sentir-se perdoado não é o mesmo que ser perdoado."},{5.2f,"Segundo: não há perdão sem amor a Deus."},{9.8f,"Terceiro: depois do perdão, ainda é preciso reparar o mal feito."}},cena4},
   {14.5f,"A resposta luterana","Resumo da posição luterana",{{.4f,"A fé não confia em si mesma. Ela confia em Cristo."},{5,"Se as obras merecessem o céu, sobraria sempre uma dúvida:"},{9.2f,"“Já fiz o bastante?” Essa dúvida nunca teria fim."}},cena5},
   {18,"E hoje?","Trecho resumido da Declaração Conjunta sobre a Doutrina da Justificação, parágrafo 15",{{.4f,"Em 31 de outubro de 1999, de novo em Augsburgo, católicos e luteranos assinam um acordo."},{6,"Eles declaram um consenso básico sobre como Deus perdoa."},{11.6f,"Mas cada lado ainda explica o mérito das obras do seu jeito."}},cena6}};
  if(textos){ for(size_t i=0;i<C.size();i++) for(size_t k=0;k<C[i].f.size();k++) printf("%zu %zu %g %g %s\n",i,k,C[i].f[k].t,k+1<C[i].f.size()?C[i].f[k+1].t:C[i].dur,C[i].f[k].s); return 0; }
  vector<Tempo> TT(C.size()); for(size_t i=0;i<C.size();i++) TT[i]={{0,C[i].dur},{0,C[i].dur}};
  if(argc>3){ FILE*f=fopen(argv[3],"r"); if(!f){ fprintf(stderr,"sem %s\n",argv[3]); return 1; } // por cena: duração e início de cada fala
    for(size_t i=0;i<C.size();i++){ auto&c=C[i]; float du,x; if(fscanf(f,"%f",&du)!=1) return 1; TT[i]={{0},{0}}; for(auto&q:c.f){ if(fscanf(f,"%f",&x)!=1) return 1; TT[i].n.push_back(x); TT[i].o.push_back(q.t); q.t=x; } TT[i].n.push_back(du); TT[i].o.push_back(c.dur); c.dur=du; } fclose(f); }
  int tot=0; for(auto&c:C) tot+=int(c.dur*FPS+.5f); int only=argc>2?atoi(argv[2]):-1; fprintf(stderr,"quadros: %d (%.1f s)\n",tot,tot/30.f); vector<uint8_t> o(W*H*3); int fr=0;
  for(size_t ci=0;ci<C.size();ci++){ auto&c=C[ci]; int n=int(c.dur*FPS+.5f); for(int i=0;i<n;i++,fr++){ if(only>=0&&fr!=only) continue; float t=i/float(FPS); for(auto&p:img) p=PAP; c.des(TT[ci](t));
      poly({{0,850},{float(W),850},{float(W),float(H)},{0,float(H)}},TIN); 
      text(BOLD,54,60,84,c.titulo,TIN); 
      for(size_t k=0;k<c.f.size();k++){ float e=k+1<c.f.size()?c.f[k+1].t:c.dur+1; float a=ss(c.f[k].t,c.f[k].t+.35f,t)*(1-ss(e-.3f,e,t)); if(a>0){ auto L=wrap(SEMI,44,c.f[k].s,1500); float y=L.size()>1?920:948; for(auto&s:L){ text(SEMI,44,960,y,s,PAP,1,a); y+=58; } } }
      text(REG,24,60,1056,c.nota,hex(0xb5a88f)); for(size_t k=0;k<C.size();k++) disc(1740+k*24.f,1048,k==ci?7:4,k==ci?OURO:hex(0x8b7d66));
      float f=min(ss(0,.4f,t),ci+1==C.size()?1-ss(c.dur-1,c.dur-.1f,t):1-ss(c.dur-.35f,c.dur,t)); RGB bg=ci+1==C.size()&&t>1?TIN:PAP; 
      for(int q=0;q<W*H;q++){ RGB v=f<1?mix(q/W>=850&&bg.r>200?TIN:bg,img[q],f):img[q]; o[q*3]=uint8_t(v.r+.5f); o[q*3+1]=uint8_t(v.g+.5f); o[q*3+2]=uint8_t(v.b+.5f); }
      fwrite(o.data(),1,o.size(),stdout); } } }
