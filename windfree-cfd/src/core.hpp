// Malha, advecção TVD e solver de pressão (multigrid + gradiente conjugado).
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
using std::vector; using std::max; using std::min;
typedef vector<float> Fld;

const int G = 2;                                    // camadas fantasma
struct Grid {
  int nx, ny, nz, sx, sy, sz; size_t n; int e[3];
  vector<int> lo, hi;                               // faixa ativa em x de cada linha (j,k)
  Grid(int a=0,int b=0,int c=0):nx(a),ny(b),nz(c),sx(a+2*G),sy(b+2*G),sz(c+2*G),n(size_t(sx)*sy*sz){e[0]=1;e[1]=sx;e[2]=sx*sy; lo.assign(size_t(ny)*nz,0); hi.assign(size_t(ny)*nz,nx);}
  int id(int i,int j,int k) const { return i+G+sx*(j+G+sy*(k+G)); }
};
#define ROWS(g) _Pragma("omp parallel for schedule(static)") \
  for(int k=0;k<(g).nz;k++) for(int j=0;j<(g).ny;j++) _Pragma("GCC ivdep") for(int q_=j+(g).ny*k,r1_=(g).id((g).hi[q_],j,k),n=(g).id((g).lo[q_],j,k);n<r1_;n++)

// ---------- multigrid ----------
struct Level { Grid g; Fld c[3], idiag, x, b, r, tmp; };
struct Poisson {
  vector<Level> L; Fld r, z, p, Ap; bool dirichlet=false;
  // fixed (opcional): células com pressão imposta em x, que não são resolvidas
  void init(const Grid& g0, const Fld* open, const vector<uint8_t>* fixed=nullptr) {
    dirichlet=fixed; vector<uint8_t> fx; if(fixed) fx=*fixed;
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
        v.idiag[n]= s>1e-6f&&!(fixed&&fx[n])? 1.f/s:0.f;
      }
      if(g.nx%2||g.ny%2||g.nz%2||min(g.nx,min(g.ny,g.nz))<=4) break;
      Grid f=g; g=Grid(f.nx/2,f.ny/2,f.nz/2);
      if(fixed) { vector<uint8_t> c(g.n,0);            // grossa é fixa só se todas as finas forem
        for(int k=0;k<g.nz;k++) for(int j=0;j<g.ny;j++) for(int i=0;i<g.nx;i++) { bool a=true;
          for(int s=0;s<8;s++) a=a&&v.idiag[f.id(2*i+s%2,2*j+s/2%2,2*k+s/4)]==0.f; c[g.id(i,j,k)]=a; }
        fx.swap(c); }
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
    { float *r=l.r.data(),*b=l.b.data(),*t=l.tmp.data(); const float*d=l.idiag.data(); ROWS(g) r[n]=d[n]>0?b[n]-t[n]:0.f; }
    Level& c=L[i+1]; const int a=g.e[1],b=g.e[2];
    #pragma omp parallel for
    for(int k=0;k<c.g.nz;k++) for(int j=0;j<c.g.ny;j++) for(int q=0;q<c.g.nx;q++) {
      const float* r=&l.r[g.id(2*q,2*j,2*k)];
      c.b[c.g.id(q,j,k)]=0.25f*(r[0]+r[1]+r[a]+r[a+1]+r[b]+r[b+1]+r[a+b]+r[a+b+1])*0.5f;
    }
    vcycle(i+1);
    #pragma omp parallel for
    for(int k=0;k<g.nz;k++) for(int j=0;j<g.ny;j++) { int m=g.id(0,j,k), q=c.g.id(0,j/2,k/2);
      for(int s=g.lo[j+g.ny*k];s<g.hi[j+g.ny*k];s++) l.x[m+s]+=l.idiag[m+s]>0?c.x[q+s/2]:0.f; }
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
    float m=float(s/c); if(!dirichlet) { ROWS(g) if(l.idiag[n]>0) rhs[n]-=m; }
    apply(l,x.data(),Ap.data()); const float* dg=l.idiag.data(); { ROWS(g) r[n]=dg[n]>0?rhs[n]-Ap[n]:0.f; }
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
      { ROWS(g) { x[n]+=al*p[n]; r[n]-=dg[n]>0?al*Ap[n]:0.f; } }
    }
    return it;
  }
};

// fluxo advectivo com limitador de van Leer; a: velocidade na face entre L e R
static inline float tvd(float a,float LL,float L,float R,float RR,float lam) {
    float dq=R-L, up= a>0? L-LL:RR-R, c= a>0? L:R, sg= a>0? .5f:-.5f;
    float pr=dq*up, ph= pr>0? 2.f*pr/(dq+up):0.f;      // inclinação de van Leer
    return a*(c+sg*(1.f-std::fabs(a)*lam)*ph);
  }
