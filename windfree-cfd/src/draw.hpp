// Primitivas de desenho 2D, texto e escalas de cor.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <map>
#include <string>
#include <vector>
#include <ft2build.h>
#include FT_FREETYPE_H
using std::string; using std::vector; using std::min; using std::max;

const int W=1920,H=1080,FPS=30;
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

// colormaps
static RGB ramp(const vector<std::pair<float,unsigned>>&r,float v){ if(v<=r[0].first) return hex(r[0].second);
  for(size_t i=1;i<r.size();i++) if(v<=r[i].first) return mix(hex(r[i-1].second),hex(r[i].second),(v-r[i-1].first)/(r[i].first-r[i-1].first)); return hex(r.back().second); }
static const vector<std::pair<float,unsigned>> TM={{18,0x5aa2f0},{20,0x2a6cc0},{22,0x27466e},{24,0x383838},{26,0x70442c},{28,0xb4531f},{30,0xe8763a}};
static const vector<std::pair<float,unsigned>> VM={{0,0x141414},{.15f,0x16304f},{.3f,0x1757ac},{.6f,0x3987e5},{1.f,0xb7d3f6}};
static vector<RGB> lut(const vector<std::pair<float,unsigned>>&m){ vector<RGB> l(1024); float a=m[0].first,b=m.back().first; for(int i=0;i<1024;i++) l[i]=ramp(m,a+(b-a)*i/1023); return l; }
