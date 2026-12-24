// Solver CFD 3D: Navier-Stokes incompressível + Boussinesq + LES (Smagorinsky).
// Volumes finitos em malha deslocada (MAC), advecção TVD (van Leer),
// projeção de pressão por gradiente conjugado pré-condicionado com multigrid.
// Resolve a suíte inteira (quarto, passagem e closet).
//
// uso: solver <comum.bin> <windfree.bin> [duracao_s=360] [dx=0.04]
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <omp.h>
#include <thread>
#include <vector>
#include "scene.hpp"
using std::vector; using std::max; using std::min;
typedef vector<float> Fld;

// ---------- física ----------
const float RHOCP = 1.19f*1006.f, GBETA = 9.81f/298.f, NU = 1.55e-5f, CS = 0.12f, PRT = 0.6f;
const float T0 = 30.f, TEXT = 32.f, UWALL = 0.6f;   // °C, °C, W/m²K
const float TSET = 24.f, TSUP_MIN = 9.f, QMAX = 2640.f; // termostato, °C, W
const float PERSON_W = 55.f, CF = 0.006f;           // calor sensível por pessoa dormindo, atrito de parede
const float FLOW_HI = 540.f, FLOW_KEEP = 360.f, FLOW_WF = 150.f; // m³/h
const float LOUVER = 18.f*float(M_PI)/180.f;        // inclinação da aleta

const int G = 2;                                    // camadas fantasma
struct Grid {
  int nx, ny, nz, sx, sy, sz; size_t n; int e[3];
  vector<int> lo, hi;                               // faixa ativa em x de cada linha (j,k)
  Grid(int a=0,int b=0,int c=0):nx(a),ny(b),nz(c),sx(a+2*G),sy(b+2*G),sz(c+2*G),n(size_t(sx)*sy*sz){e[0]=1;e[1]=sx;e[2]=sx*sy; lo.assign(size_t(ny)*nz,0); hi.assign(size_t(ny)*nz,nx);}
  int id(int i,int j,int k) const { return i+G+sx*(j+G+sy*(k+G)); }
};
#define ROWS(g) _Pragma("omp parallel for schedule(static)") \
  for(int k=0;k<(g).nz;k++) for(int j=0;j<(g).ny;j++) for(int q_=j+(g).ny*k,r1_=(g).id((g).hi[q_],j,k),n=(g).id((g).lo[q_],j,k);n<r1_;n++)

// ---------- multigrid ----------
struct Level { Grid g; Fld c[3], idiag, x, b, r, tmp; };
struct Poisson {
  vector<Level> L; Fld r, z, p, Ap;
  void init(const Grid& g0, const Fld* open) {
    Grid g=g0;
    for(int l=0;;l++) {
      L.emplace_back(); Level& v=L.back(); v.g=g;
      for(int d=0;d<3;d++) v.c[d].assign(g.n,0.f);
      if(l==0) for(int d=0;d<3;d++) v.c[d]=open[d];
      else {
        Level& f=L[l-1];
        // coeficiente grosso = média das 4 faces finas, com escala 1/4 de (2h)²
        for(int d=0;d<3;d++) for(int k=0;k<g.nz;k++) for(int j=0;j<g.ny;j++) for(int i=0;i<g.nx;i++) {
          int m=f.g.id(2*i,2*j,2*k), a=f.g.e[(d+1)%3], b=f.g.e[(d+2)%3];
          v.c[d][g.id(i,j,k)]=(f.c[d][m]+f.c[d][m+a]+f.c[d][m+b]+f.c[d][m+a+b])*0.25f*0.25f;
        }
      }
      v.idiag.assign(g.n,0.f); v.x=v.b=v.r=v.tmp=v.idiag;
      ROWS(g) {
        float s=0; for(int d=0;d<3;d++) s+=v.c[d][n]+v.c[d][n+g.e[d]];
        v.idiag[n]= s>1e-6f? 1.f/s:0.f;
      }
      if(g.nx%2||g.ny%2||g.nz%2||min(g.nx,min(g.ny,g.nz))<=4) break;
      Grid f=g; g=Grid(f.nx/2,f.ny/2,f.nz/2);
      for(int k=0;k<g.nz;k++) for(int j=0;j<g.ny;j++) { int a=g.nx,b=0;
        for(int s=0;s<4;s++){int m=2*j+s%2+f.ny*(2*k+s/2); if(f.lo[m]<f.hi[m]){a=min(a,f.lo[m]/2);b=max(b,(f.hi[m]+1)/2);}}
        g.lo[j+g.ny*k]=min(a,b); g.hi[j+g.ny*k]=b; }
    }
    r.assign(g0.n,0.f); z=p=Ap=r;
  }
  // y = A x, A = -laplaciano (positivo semidefinido)
  static void apply(const Level& l,const float* __restrict x,float* __restrict y) {
    const Grid& g=l.g; const int a=g.e[1],b=g.e[2];
    const float *cx=l.c[0].data(),*cy=l.c[1].data(),*cz=l.c[2].data();
    ROWS(g) y[n]=cx[n]*(x[n]-x[n-1])+cx[n+1]*(x[n]-x[n+1])+cy[n]*(x[n]-x[n-a])+cy[n+a]*(x[n]-x[n+a])
                +cz[n]*(x[n]-x[n-b])+cz[n+b]*(x[n]-x[n+b]);
  }
  static void smooth(Level& l,int it) {               // Jacobi amortecido (simétrico)
    static const float w=0.85f;
    for(int s=0;s<it;s++) {
      apply(l,l.x.data(),l.tmp.data());
      float *x=l.x.data(),*b=l.b.data(),*t=l.tmp.data(),*d=l.idiag.data();
      ROWS(l.g) x[n]+=w*d[n]*(b[n]-t[n]);
    }
  }
  void vcycle(size_t i) {
    Level& l=L[i]; const Grid& g=l.g;
    { float *x=l.x.data(),*b=l.b.data(),*d=l.idiag.data(); ROWS(g) x[n]=0.85f*d[n]*b[n]; }
    if(i+1==L.size()) { smooth(l,40); return; }
    smooth(l,1);
    apply(l,l.x.data(),l.tmp.data());
    { float *r=l.r.data(),*b=l.b.data(),*t=l.tmp.data(); ROWS(g) r[n]=b[n]-t[n]; }
    Level& c=L[i+1]; const int a=g.e[1],b=g.e[2];
    #pragma omp parallel for
    for(int k=0;k<c.g.nz;k++) for(int j=0;j<c.g.ny;j++) for(int q=0;q<c.g.nx;q++) {
      const float* r=&l.r[g.id(2*q,2*j,2*k)];
      c.b[c.g.id(q,j,k)]=0.25f*(r[0]+r[1]+r[a]+r[a+1]+r[b]+r[b+1]+r[a+b]+r[a+b+1])*0.5f;
    }
    vcycle(i+1);
    #pragma omp parallel for
    for(int k=0;k<g.nz;k++) for(int j=0;j<g.ny;j++) { int m=g.id(0,j,k), q=c.g.id(0,j/2,k/2);
      for(int s=g.lo[j+g.ny*k];s<g.hi[j+g.ny*k];s++) l.x[m+s]+=c.x[q+s/2]*1.0f; }
    smooth(l,2);
  }
  static double dot(const Grid& g,const Fld& a,const Fld& b) {
    double s=0; const float*x=a.data(),*y=b.data();
    #pragma omp parallel for reduction(+:s)
    for(int k=0;k<g.nz;k++) for(int j=0;j<g.ny;j++) { float q=0; int m=g.id(0,j,k); for(int i=0;i<g.nx;i++) q+=x[m+i]*y[m+i]; s+=q; }
    return s;
  }
  int solve(Fld& x,Fld& rhs,float tolMax) {           // tolMax: resíduo máximo absoluto
    Level& l=L[0]; const Grid& g=l.g;
    double s=0,c=0;                                   // compatibilidade (Neumann puro)
    for(int k=0;k<g.nz;k++) for(int j=0;j<g.ny;j++) for(int i=0;i<g.nx;i++){int n=g.id(i,j,k); if(l.idiag[n]>0){s+=rhs[n];c++;} else rhs[n]=0;}
    float m=float(s/c); { ROWS(g) if(l.idiag[n]>0) rhs[n]-=m; }
    apply(l,x.data(),Ap.data()); { ROWS(g) r[n]=rhs[n]-Ap[n]; }
    double rz=0; int it=0;
    for(;it<30;it++) {
      float mx=0;
      #pragma omp parallel for reduction(max:mx)
      for(int k=0;k<g.nz;k++) for(int j=0;j<g.ny;j++){int q=g.id(0,j,k); for(int i=0;i<g.nx;i++) mx=max(mx,std::fabs(r[q+i]));}
      if(mx<tolMax) break;
      { ROWS(g) l.b[n]=r[n]; }
      vcycle(0); std::swap(z,l.x);
      double rn=dot(g,r,z); float beta= it? float(rn/rz):0.f; rz=rn;
      { ROWS(g) p[n]=z[n]+beta*p[n]; }
      apply(l,p.data(),Ap.data());
      float al=float(rz/dot(g,p,Ap));
      { ROWS(g) { x[n]+=al*p[n]; r[n]-=al*Ap[n]; } }
    }
    return it;
  }
};

// ---------- simulação ----------
struct Sim {
  bool wf; float h; Grid g; Fld u[3], un[3], T, Tn, p, rhs, nut, open[3], fix[3], drag[3], wallA, heat;
  vector<uint8_t> solid; vector<int> unitCells, slotF, panelF, intakeF, slotV;
  Poisson P; double t=0; int phase=0; float tSwitch=0, flow=0, flowSlot=0, flowPanel=0, Tsup=T0, power=0, integ=0, Tin=T0;
  int its=0; double eIn=0; int i0,nrx,nrz;

  float X(int i) const { return scene::CL_X+(i+.5f)*h; }
  bool in(const scene::Box& b,int i,int j,int k) const { return scene::in(b,X(i),(j+.5f)*h,(k+.5f)*h); }
  Sim(bool w,float dx):wf(w),h(dx) {
    using namespace scene;
    auto up=[&](float L){ return (int(lround(L/h))+7)/8*8; };  // múltiplo de 8 para o multigrid
    g=Grid(up(RX-CL_X),up(LY),up(CL_Z)); i0=int(lround(-CL_X/h)); nrx=int(lround(RX/h)); nrz=int(lround(RZ/h));
    Fld zero(g.n,0.f);
    for(int d=0;d<3;d++) u[d]=un[d]=open[d]=fix[d]=drag[d]=zero;
    T.assign(g.n,T0); Tn=T; p=rhs=nut=wallA=heat=zero;
    solid.assign(g.n,1); vector<uint8_t> wal(g.n,1);
    vector<uint8_t> person(g.n,0);
    for(int k=0;k<g.nz;k++) for(int j=0;j<g.ny;j++) for(int i=0;i<g.nx;i++) {
      int n=g.id(i,j,k); bool un_=in(UNIT,i,j,k);
      float x=X(i),y=(j+.5f)*h,z=(k+.5f)*h;
      person[n]=scene::person(x,y,z); solid[n]=scene::solid(x,y,z); wal[n]=wall(x,y,z);
      if(un_) unitCells.push_back(n);
    }
    for(int k=0;k<g.nz;k++) for(int j=0;j<g.ny;j++) { int a=g.nx,b=0;
      for(int i=0;i<g.nx;i++) if(!solid[g.id(i,j,k)]) { a=min(a,i); b=i+1; }
      g.lo[j+g.ny*k]=min(a,b); g.hi[j+g.ny*k]=b; }
    for(int d=0;d<3;d++) for(int k=0;k<=g.nz;k++) for(int j=0;j<=g.ny;j++) for(int i=0;i<=g.nx;i++) {
      int n=g.id(i,j,k); open[d][n]= (!solid[n]&&!solid[n-g.e[d]])?1.f:0.f; }
    int np=0;
    for(int k=0;k<g.nz;k++) for(int j=0;j<g.ny;j++) for(int i=0;i<g.nx;i++) {
      int n=g.id(i,j,k); if(solid[n]) continue;
      for(int d=0;d<3;d++) wallA[n]+=float(wal[n+g.e[d]]+wal[n-g.e[d]]);
      for(int d=0;d<3;d++) np+=person[n+g.e[d]]+person[n-g.e[d]];
      if(in(UNIT,i-1,j,k)&&!in(UNIT,i,j,k)) {
        if((j+.5f)*h<SLOT_TOP) { slotF.push_back(n); slotV.push_back(n); } 
        panelF.push_back(n);
      }
      if(j>0&&in(UNIT,i,j-1,k)) intakeF.push_back(n);
    }
    for(int k=0;k<g.nz;k++) for(int j=0;j<g.ny;j++) for(int i=0;i<g.nx;i++) {
      int n=g.id(i,j,k); if(solid[n]) continue;
      for(int d=0;d<3;d++) heat[n]+=(person[n+g.e[d]]+person[n-g.e[d]])*(PERSON_W*2)/np/(RHOCP*h*h*h);
    }
    // atrito nas faces tangenciais a sólidos
    for(int d=0;d<3;d++) for(int k=0;k<g.nz;k++) for(int j=0;j<g.ny;j++) for(int i=0;i<g.nx;i++) {
      int n=g.id(i,j,k); if(!open[d][n]) continue;
      for(int a=0;a<3;a++) if(a!=d) for(int s=-1;s<=1;s+=2) {
        if(!open[d][n+s*g.e[a]]) drag[d][n]+=1.f;
      }
    }
    if(slotF.empty()||panelF.size()<=slotF.size()||std::fabs(nrx*h-RX)>1e-3f||std::fabs(nrz*h-RZ)>1e-3f||std::fabs(i0*h+CL_X)>1e-3f) {
      fprintf(stderr,"dx=%.3f não representa a geometria; use 0.04 ou 0.02\n",h); exit(1); }
    P.init(g,open);
    unsigned rng=7; for(int n=0;n<int(g.n);n++) if(solid[n]) T[n]=TSET; Tn=T;
    for(auto& x:T) { rng=rng*1664525u+1013904223u; x+=1e-2f*(float(rng>>16)/65536.f-.5f); } // semente de turbulência
    printf("malha %dx%dx%d = %zu células, %zu níveis MG\n",g.nx,g.ny,g.nz,size_t(g.nx)*g.ny*g.nz,P.L.size());
  }
  // Calor (J): armazenado no ar, e trocado com paredes + pessoa
  double heatStored() const { double s=0; for(int k=0;k<g.nz;k++) for(int j=0;j<g.ny;j++) for(int i=0;i<g.nx;i++){int n=g.id(i,j,k); if(!solid[n]) s+=T[n]-T0;} return s*RHOCP*h*h*h; }
  double heatIn() const { double s=0;
    #pragma omp parallel for reduction(+:s)
    for(int k=0;k<g.nz;k++) for(int j=0;j<g.ny;j++) for(int i=0;i<g.nx;i++){int n=g.id(i,j,k); s+=UWALL*h*h*wallA[n]*(TEXT-T[n])+heat[n]*RHOCP*h*h*h;} return s; }
  float occMean() const {                             // média do quarto até 1,8 m
    double s=0;int c=0; int jm=int(1.8f/h);
    #pragma omp parallel for reduction(+:s,c)
    for(int k=0;k<nrz;k++) for(int j=0;j<jm;j++) for(int i=i0;i<i0+nrx;i++){int n=g.id(i,j,k); if(!solid[n]){s+=T[n];c++;}}
    return float(s/c);
  }
  void hvac(float dt) {
    double s=0; const int ey=g.e[1];                  // retorno: temperatura na face, como na advecção
    for(int n:intakeF) { float a=fix[1][n]; s+= a<0? tvd(a,T[n-2*ey],T[n-ey],T[n],T[n+ey],dt/h)/a : T[n]; }
    Tin=float(s/intakeF.size());
    float Tm=occMean();
    if(phase==0&&Tm<=TSET) { phase=1; tSwitch=float(t); integ=300.f; printf("t=%.1fs: setpoint atingido, entra em manutenção\n",t); }
    float ramp=min(1.f,float(t)/2.f), q;
    if(phase==0) { flowSlot=FLOW_HI*ramp; flowPanel=0; q=QMAX; }
    else {
      float b=min(1.f,(float(t)-tSwitch)/4.f), e=Tm-TSET;
      integ=std::clamp(integ+e*8.f*dt,0.f,1500.f);
      q=std::clamp(integ+600.f*e,0.f,QMAX);
      if(wf) { flowSlot=FLOW_HI*(1-b); flowPanel=FLOW_WF*b; }
      else   { flowSlot=FLOW_HI+(FLOW_KEEP-FLOW_HI)*b; flowPanel=0; }
    }
    flow=flowSlot+flowPanel;
    float mcp=max(flow,1.f)/3600.f*RHOCP;
    Tsup=max(min(TSUP_MIN,Tin),Tin-q/mcp); power=(Tin-Tsup)*mcp;
    for(int n:unitCells) T[n]=Tsup;
    const float A=h*h, cs=1.f/3600.f;
    for(int n:panelF) fix[0][n]=flowPanel*cs/(panelF.size()*A);
    for(int n:slotF)  fix[0][n]+=flowSlot*cs/(slotF.size()*A);
    for(int n:intakeF) fix[1][n]=-flow*cs/(intakeF.size()*A);
  }
  void applyFixed() { for(int d=0;d<3;d++){ float*q=u[d].data(),*o=open[d].data(),*f=fix[d].data(); ROWS(g) q[n]=o[n]*q[n]+(1.f-o[n])*f[n]; } }

  static inline float tvd(float a,float LL,float L,float R,float RR,float lam) {
    float dq=R-L, up= a>0? L-LL:RR-R, c= a>0? L:R, sg= a>0? .5f:-.5f;
    float pr=dq*up, ph= pr>0? 2.f*pr/(dq+up):0.f;      // inclinação de van Leer
    return a*(c+sg*(1.f-std::fabs(a)*lam)*ph);
  }
  void advect(const Fld& Q,Fld& Qn,int c,float dt) {  // c=-1: escalar
    const float lam=dt/h; const float* q=Q.data(); float* o=Qn.data();
    const float *U=u[0].data(),*V=u[1].data(),*W=u[2].data(); const int s=c<0?0:g.e[c], ey=g.e[1], ez=g.e[2];
    ROWS(g) {
      #define AV(F,m) (.5f*(F[m]+F[(m)-s]))
      #define FL(a,m,e) tvd(a,q[(m)-2*(e)],q[(m)-(e)],q[m],q[(m)+(e)],lam)
      float a0=AV(U,n),a1=AV(U,n+1),b0=AV(V,n),b1=AV(V,n+ey),c0=AV(W,n),c1=AV(W,n+ez);
      float f=FL(a1,n+1,1)-FL(a0,n,1)+FL(b1,n+ey,ey)-FL(b0,n,ey)+FL(c1,n+ez,ez)-FL(c0,n,ez);
      o[n]=q[n]-lam*(f-q[n]*(a1-a0+b1-b0+c1-c0));
    }
  }
  void eddy() {
    const float *U=u[0].data(),*V=u[1].data(),*W=u[2].data(); const int y=g.e[1],z=g.e[2]; const float ih=1/h,ihh=.25f/h,cs=(CS*h)*(CS*h);
    ROWS(g) {
      float ux=(U[n+1]-U[n])*ih, vy=(V[n+y]-V[n])*ih, wz=(W[n+z]-W[n])*ih;
      float uy=(U[n+y]+U[n+y+1]-U[n-y]-U[n-y+1])*ihh, uz=(U[n+z]+U[n+z+1]-U[n-z]-U[n-z+1])*ihh;
      float vx=(V[n+1]+V[n+1+y]-V[n-1]-V[n-1+y])*ihh, vz=(V[n+z]+V[n+z+y]-V[n-z]-V[n-z+y])*ihh;
      float wx=(W[n+1]+W[n+1+z]-W[n-1]-W[n-1+z])*ihh, wy=(W[n+y]+W[n+y+z]-W[n-y]-W[n-y+z])*ihh;
      float S2=2*(ux*ux+vy*vy+wz*wz)+(uy+vx)*(uy+vx)+(uz+wx)*(uz+wx)+(vz+wy)*(vz+wy);
      nut[n]=cs*std::sqrt(S2);
    }
  }
  float step(float dtMax) {
    float um=0;
    #pragma omp parallel for reduction(max:um)
    for(int k=0;k<g.nz;k++) for(int j=0;j<g.ny;j++) for(int i=0;i<g.nx;i++){int n=g.id(i,j,k);
      um=max(um,max(std::fabs(u[0][n]),std::fabs(u[0][n+1]))+max(std::fabs(u[1][n]),std::fabs(u[1][n+g.e[1]]))+max(std::fabs(u[2][n]),std::fabs(u[2][n+g.e[2]])));}
    float dt=min(dtMax,min(0.04f,0.6f*h/max(um,0.05f)));
    if(t<3) dt=min(dt,0.6f*h/3.5f);
    hvac(dt); eIn+=dt*(heatIn()-power); applyFixed(); eddy();
    for(int d=0;d<3;d++) advect(u[d],un[d],d,dt);
    advect(T,Tn,-1,dt);
    // difusão, atrito e empuxo
    const float kd=dt/(h*h); const float* nt=nut.data();
    for(int d=0;d<3;d++) { const float*q=u[d].data(),*o=open[d].data(),*dr=drag[d].data(); float*r=un[d].data(); const int ed=g.e[d];
      ROWS(g) { float s=0,nu=NU+.5f*(nt[n]+nt[n-ed]);
        for(int a=0;a<3;a++){int e=g.e[a]; s+=o[n+e]*(q[n+e]-q[n])+o[n-e]*(q[n-e]-q[n]);}
        r[n]=(r[n]+kd*min(nu,.15f/kd)*s)/(1.f+dt*CF*dr[n]*std::fabs(q[n])/h); } }
    { const float*q=T.data(); float*r=Tn.data(); const float kw=UWALL*dt/(RHOCP*h);
      ROWS(g) { float s=0; for(int a=0;a<3;a++){int e=g.e[a];
          s+=open[a][n]*(NU/.71f+.5f*(nt[n]+nt[n-e])/PRT)*(q[n-e]-q[n])+open[a][n+e]*(NU/.71f+.5f*(nt[n]+nt[n+e])/PRT)*(q[n+e]-q[n]);}
        r[n]+=kd*s+dt*heat[n]+kw*wallA[n]*(TEXT-q[n]); } }
    const float Tr=Tin; { const int y=g.e[1]; ROWS(g) un[1][n]+=dt*GBETA*(.5f*(T[n]+T[n-y])-Tr); }
    std::swap(T,Tn); for(int d=0;d<3;d++) std::swap(u[d],un[d]);
    { const uint8_t*so=solid.data(); float*q=T.data(); ROWS(g) q[n]=so[n]?TSET:q[n]; }
    for(int n:unitCells) T[n]=Tsup;
    // a aleta impõe a direção do jato nas primeiras células
    float vs=-fix[0][slotF[0]]*std::tan(LOUVER);
    if(flowSlot>1) for(int n:slotV) for(int s=0;s<2;s++) u[1][n+s]=vs;
    applyFixed();
    { const float*U=u[0].data(),*V=u[1].data(),*W=u[2].data(); const int y=g.e[1],z=g.e[2];
      ROWS(g) rhs[n]=-(U[n+1]-U[n]+V[n+y]-V[n]+W[n+z]-W[n]); }
    its+=P.solve(p,rhs,1e-3f*min(1.f,max(um,.1f)));
    for(int d=0;d<3;d++){ float*q=u[d].data(); const float*o=open[d].data(),*pp=p.data(); int e=g.e[d]; ROWS(g) q[n]-=o[n]*(pp[n]-pp[n-e]); }
    t+=dt; return dt;
  }
  float speed(int n) const { float a=.5f*(u[0][n]+u[0][n+1]),b=.5f*(u[1][n]+u[1][n+g.e[1]]),c=.5f*(u[2][n]+u[2][n+g.e[2]]); return std::sqrt(a*a+b*b+c*c); }
  void write(FILE* f,bool log=true) {
    using namespace scene;
    FrameHeader H{}; H.nx=nrx;H.ny=g.ny;H.nz=nrz;H.phase=phase;H.t=float(t);H.flow=flow;H.supplyT=Tsup;H.power=power;
    double fu[2]={},fT[2]={}; long fc[2]={},bc=0,bd=0;
    for(int k=0;k<nrz;k++) for(int j=0;j<g.ny;j++) for(int i=i0;i<i0+nrx;i++){int n=g.id(i,j,k); if(solid[n]) continue;
      for(int q=0;q<2;q++) if(in(PROBE(q),i,j,k)){fu[q]+=speed(n);fT[q]+=T[n];fc[q]++;}
      if(in(OVERBED,i,j,k)){bc++;bd+=speed(n)>DRAFT;} }
    for(int q=0;q<2;q++){H.faceU[q]=float(fu[q]/fc[q]);H.faceT[q]=float(fT[q]/fc[q]);}
    H.faceMean=.5f*(H.faceU[0]+H.faceU[1]); H.bedDraft=float(bd)/bc; H.meanT=occMean();
    fwrite(&H,sizeof H,1,f);
    const int ks=int(SIDE_Z/h), jp=int(PLAN_Y/h); vector<float> o; o.reserve(size_t(nrx)*(g.ny+nrz)*3);
    auto put=[&](int c,int n){ o.push_back(c==0?T[n]:.5f*(u[c-1][n]+u[c-1][n+g.e[c-1]])); };
    for(int c:{0,1,2}) for(int j=0;j<g.ny;j++) for(int i=0;i<nrx;i++) put(c,g.id(i0+i,j,ks));
    for(int c:{0,1,3}) for(int k=0;k<nrz;k++) for(int i=0;i<nrx;i++) put(c,g.id(i0+i,jp,k));
    fwrite(o.data(),4,o.size(),f);
    long fr=lround(t*3);
    if(log&&fr%30==0) { printf("%s t=%5.1f fase%d Tm=%.2f Tin=%.2f Tsup=%.1f Q=%4.0fW V=%3.0f | rosto %.3f / %.3f m/s, %.1f / %.1f C | cama>0,15 %.0f%% | energia %.1f/%.1f kJ | it %d\n",wf?"WF":"AC",t,phase,H.meanT,Tin,Tsup,power,flow,H.faceU[0],H.faceU[1],H.faceT[0],H.faceT[1],100*H.bedDraft,heatStored()/1e3,eIn/1e3,its); its=0; fflush(stdout); }
  }
};
// Avança o quadro fr (3 quadros por segundo simulado) e grava; aborta se divergir.
static void advance(Sim& s,long fr,FILE* f) {
  double target=fr/3.0;
  while(s.t<target-1e-5) s.step(float(target-s.t));
  if(!std::isfinite(s.occMean())) { fprintf(stderr,"divergiu em t=%f\n",s.t); exit(2); }
  s.write(f);
}
int main(int argc,char**argv) {
  if(argc<3) { fprintf(stderr,"uso: %s <comum.bin> <windfree.bin> [duracao_s] [dx]\n",argv[0]); return 1; }
  double dur=argc>3?atof(argv[3]):360; float dx=argc>4?float(atof(argv[4])):0.04f;
  FILE* f[2]; for(int i=0;i<2;i++) if(!(f[i]=fopen(argv[i+1],"wb"))) { perror(argv[i+1]); return 1; }
  const long last=lround(dur*3); long fr=0;
  // O resfriamento rápido é o mesmo nos dois aparelhos: resolve uma vez e grava em ambos.
  Sim a(false,dx);
  for(;fr<=last&&a.phase==0;fr++) { advance(a,fr,f[0]); a.write(f[1],false); }
  Sim b=a; b.wf=true;
  const int nt=max(1,omp_get_max_threads()/2);
  std::atomic<int> done{0};                           // quem sobrar usa todos os núcleos
  auto rest=[&](Sim& s,FILE* o){ for(long i=fr;i<=last;i++) { omp_set_num_threads(done?2*nt:nt); advance(s,i,o); } done++; };
  std::thread th(rest,std::ref(b),f[1]); rest(a,f[0]); th.join();
  for(FILE* o:f) fclose(o);
}
