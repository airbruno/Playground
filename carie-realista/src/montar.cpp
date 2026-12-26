// Montagem: junta as cenas com fusão, desenha título, respostas e etiquetas. montar <dir_blocos> <dir_fontes> [quadro] > rgb24 1080x1920
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>
#include <ft2build.h>
#include FT_FREETYPE_H
using std::string; using std::vector;
const int W=1080,H=1920; static vector<float> im(W*H*3); struct Cor{float r,g,b;}; const Cor BR{246,243,236},AC{255,212,150};
static void px(int x,int y,Cor c,float a){ if(a<=0||x<0||y<0||x>=W||y>=H) return; a=std::min(a,1.f); float*p=&im[(size_t(y)*W+x)*3]; p[0]+=(c.r-p[0])*a; p[1]+=(c.g-p[1])*a; p[2]+=(c.b-p[2])*a; }
struct Fonte{ FT_Face f; struct G{int w,h,l,t; float adv; vector<uint8_t> b;}; std::map<std::pair<int,unsigned>,G> c; G&g(int s,unsigned u){ auto k=std::make_pair(s,u); auto i=c.find(k); if(i!=c.end()) return i->second; FT_Set_Pixel_Sizes(f,0,s); FT_Load_Char(f,u,FT_LOAD_RENDER|FT_LOAD_NO_HINTING); auto*q=f->glyph; G o{int(q->bitmap.width),int(q->bitmap.rows),q->bitmap_left,q->bitmap_top,q->linearHoriAdvance/65536.f,{}}; for(int y=0;y<o.h;y++) o.b.insert(o.b.end(),q->bitmap.buffer+y*q->bitmap.pitch,q->bitmap.buffer+y*q->bitmap.pitch+o.w); return c[k]=o; } } FT,FM;
static vector<unsigned> utf(const string&s){ vector<unsigned> o; for(size_t i=0;i<s.size();){ unsigned char c=s[i]; int n=c<0x80?1:c<0xE0?2:c<0xF0?3:4; unsigned v=n==1?c:c&(0xFF>>(n+1)); for(int k=1;k<n;k++) v=v<<6|(s[i+k]&63); o.push_back(v); i+=n; } return o; }
static float larg(Fonte&f,int s,const string&t,float e=0){ float x=0; for(auto u:utf(t)) x+=f.g(s,u).adv+e; return x-e; }
static void texto(Fonte&f,int s,float x,float y,const string&t,Cor c,float a,int al=1,float e=0){ x-=larg(f,s,t,e)*(al==1?.5f:al==2?1:0); for(auto u:utf(t)){ auto&g=f.g(s,u); int X=int(std::lround(x))+g.l,Y=int(std::lround(y))-g.t; for(int j=0;j<g.h;j++) for(int i=0;i<g.w;i++) px(X+i,Y+j,c,a*g.b[j*g.w+i]/255.f); x+=g.adv+e; } }
static float ss(float a,float b,float t){ t=std::clamp((t-a)/(b-a),0.f,1.f); return t*t*(3-2*t); } static float jan(float t,float a,float b,float e=.3f){ return ss(a,a+e,t)*(1-ss(b-e,b,t)); }
static void linha(float ax,float ay,float bx,float by,float w,Cor c,float a){ float dx=bx-ax,dy=by-ay,l=std::max(dx*dx+dy*dy,1e-6f); for(int y=int(std::min(ay,by)-w-1);y<=std::max(ay,by)+w+1;y++) for(int x=int(std::min(ax,bx)-w-1);x<=std::max(ax,bx)+w+1;x++){ float u=std::clamp(((x-ax)*dx+(y-ay)*dy)/l,0.f,1.f); px(x,y,c,a*std::clamp(w/2+.5f-std::hypot(x-ax-u*dx,y-ay-u*dy),0.f,1.f)); } }
static void aro(float cx,float cy,float r,float w,Cor c,float a){ for(int y=int(cy-r-w-1);y<=cy+r+w+1;y++) for(int x=int(cx-r-w-1);x<=cx+r+w+1;x++) px(x,y,c,a*std::clamp(w/2+.5f-std::fabs(std::hypot(x-cx,y-cy)-r),0.f,1.f)); }
struct Leg{ float a,b; const char*t,*s; }; static const Leg TIT[]={ {.2f,2.6f,"O que é a cárie?","Uma das doenças mais comuns do mundo"},{2.85f,4.45f,"Antes do buraco","Um dente sadio"},{4.9f,8.9f,"Quem faz o ácido?","Bactéria + açúcar"},{9.4f,12.95f,"E o esmalte?","No ácido, ele se dissolve"},{13.3f,16.95f,"Por que cresce?","A dentina é mais macia"},{17.3f,20.4f,"Por que dói?","A cárie chegou perto do nervo"},{20.6f,22.8f,"E se inflamar?","Pode precisar de tratamento de canal"},{23.0f,25.1f,"Tem conserto?","O dentista remove a cárie"},{25.3f,27.3f,"E o buraco?","Resina, endurecida com luz azul"},{27.7f,29.9f,"Como evitar?","Escove com flúor e reduza o açúcar"} };
struct Eti{ float a,b; const char*c; int i; const char*t; float lx,ly; }; static const Eti ET[]={ {5.0f,6.4f,"bacterias",0,"Bactérias",.24f,.70f},{6.0f,7.3f,"bacterias",1,"Açúcar",.76f,.30f},{7.5f,8.9f,"bacterias",2,"Ácido",.78f,.80f},{9.9f,12.6f,"dente",0,"Esmalte",.22f,.70f},{14.2f,16.6f,"dente",1,"Dentina",.78f,.70f},{17.9f,20.2f,"dente",2,"Nervo",.78f,.70f},{21.0f,22.4f,"dente",3,"Cárie",.24f,.28f},{23.5f,24.8f,"dente",4,"Broca",.22f,.30f},{25.5f,26.28f,"dente",5,"Resina",.22f,.70f},{26.6f,27.2f,"dente",6,"Luz azul",.24f,.30f} };
struct Cena{ const char*n; int a,b,ini; }; static const Cena CN[]={ {"boca",0,146,0},{"bacterias",138,281,138},{"dente",273,830,273},{"boca",822,900,822} };
int main(int argc,char**v){ if(argc<3) return 1; FT_Library l; FT_Init_FreeType(&l); string D=v[1],F=v[2]; if(FT_New_Face(l,(F+"/InterDisplay-SemiBold.otf").c_str(),0,&FT.f)||FT_New_Face(l,(F+"/Inter-Medium.otf").c_str(),0,&FM.f)){ fprintf(stderr,"fonte\n"); return 1; } int so=argc>3?atoi(v[3]):-1;
  std::map<std::pair<string,int>,vector<float>> anc; vector<vector<string>> arq(4); for(auto&e:std::filesystem::directory_iterator(D)){ string n=e.path().filename(); if(e.path().extension()==".anc"){ std::ifstream f(e.path()); string s; while(std::getline(f,s)){ std::istringstream i(s); int q; i>>q; vector<float> z; float x; while(i>>x) z.push_back(x); anc[{n.substr(0,n.find('_')),q}]=z; } } else if(e.path().extension()==".mkv"&&n.find("parcial")==string::npos){ string c=n.substr(0,n.find('_')); int q=atoi(n.substr(n.find('_')+1).c_str()); for(int k=0;k<4;k++) if(c==CN[k].n&&q>=CN[k].a&&q<CN[k].b) arq[k].push_back(e.path()); } }
  FILE*p[4]={}; vector<uint8_t> A(W*H*3),B(W*H*3),o(W*H*3); auto abre=[&](int k){ std::sort(arq[k].begin(),arq[k].end()); string f=D+"/lista"+std::to_string(k)+".txt"; { std::ofstream s(f); for(auto&x:arq[k]) s<<"file '"<<std::filesystem::absolute(x).string()<<"'\n"; } p[k]=popen(("ffmpeg -v error -f concat -safe 0 -i "+f+" -vf scale=1080:1920:flags=lanczos,unsharp=5:5:0.35 -f rawvideo -pix_fmt rgb24 -").c_str(),"r"); };
  for(int q=0;q<900;q++){ float t=q/30.f; int k0=-1,k1=-1; for(int k=0;k<4;k++) if(q>=CN[k].a&&q<CN[k].b){ (k0<0?k0:k1)=k; } for(int k:{k0,k1}) if(k>=0&&!p[k]) abre(k); if(fread(A.data(),1,A.size(),p[k0])!=A.size()){ fprintf(stderr,"faltam quadros em %d\n",q); return 1; } float m=0; if(k1>=0){ if(fread(B.data(),1,B.size(),p[k1])!=B.size()) return 1; m=ss(CN[k1].a-1.f,CN[k0].b,q); } if(so>=0&&q!=so) continue;
    for(size_t i=0;i<im.size();i++) im[i]=k1>=0?std::sqrt(A[i]*float(A[i])*(1-m)+B[i]*float(B[i])*m):A[i];
    float som=0; for(auto&x:TIT) som=std::max(som,jan(t,x.a-.1f,x.b+.1f)); for(int y=0;y<620;y++){ float a=.66f*som*(1-ss(120,620,y)); for(int x=0;x<W;x++) px(x,y,{4,8,10},a); }
    for(auto&x:TIT){ float a=jan(t,x.a,x.b); if(a<=0) continue; float d=14*(1-ss(x.a,x.a+.5f,t)); for(int k=0;k<3;k++) texto(FT,84,W/2+k-1,266+d+k,x.t,{0,4,6},a*.28f); texto(FT,84,W/2,262+d,x.t,BR,a); float b=jan(t,x.a+.35f,x.b); for(int k=0;k<3;k++) texto(FT,46,W/2+k-1,342+d+k,x.s,{0,4,6},b*.3f,1,.3f); texto(FT,46,W/2,339+d,x.s,AC,b,1,.3f); }
    for(auto&x:ET){ float a=jan(t,x.a,x.b,.15f); const char*c=x.c; auto it=anc.find({c,q}); if(a<=0||it==anc.end()||it->second[x.i*3+2]<.5f) continue; float ax=it->second[x.i*3]*W+(x.i==2&&c[0]=='b'?-.21f*W:x.i==6?.25f*W:0),ay=it->second[x.i*3+1]*H+(x.i==2&&c[0]=='b'?.16f*H:x.i==6?.10f*H:0),lx=x.lx*W,ly=x.ly*H,g=ss(x.a,x.a+.28f,t); if(ax<0||ay<0||ax>W||ay>H) continue; bool cima=ly<ay; float w=larg(FM,42,x.t)+48,by=cima?ly+36:ly-36,ex=ax+(lx-ax)*g,ey=ay+(by-ay)*g; float d=std::hypot(ex-ax,ey-ay); if(d>14) linha(ax+(ex-ax)*13/d,ay+(ey-ay)*13/d,ex,ey,2.5f,BR,.85f*a); aro(ax,ay,11,2.5f,BR,a); aro(ax,ay,0,7,AC,a);
      float b=a*ss(x.a+.10f,x.a+.28f,t); for(int yy=int(ly-36);yy<=ly+36;yy++) for(int xx=int(lx-w/2-1);xx<=lx+w/2+1;xx++){ float dx=std::max(std::fabs(xx-lx)-w/2+18,0.f),dy=std::max(std::fabs(yy-ly)-18.f,0.f); px(xx,yy,{8,14,17},.72f*b*std::clamp(18.5f-std::hypot(dx,dy),0.f,1.f)); } texto(FM,42,lx,ly+15,x.t,BR,b); }
    float f=1-ss(29.6f,29.95f,t); for(size_t i=0;i<im.size();i++) o[i]=uint8_t(std::clamp(im[i]*f+.5f,0.f,255.f)); fwrite(o.data(),1,o.size(),stdout); }
  for(auto x:p) if(x) pclose(x); }
