// CFD do apartamento inteiro com janelas abertas e um ventilador de chão.
// Paredes a temperatura fixa Tw (massa térmica quente) e ar externo a To; mede a
// vazão efetiva de ar externo que chega à sala, usada no balanço de 24 h (balanco.py).
// uso: apto <saida.bin|-> <nome> <dur_s> <dx> <Tw> <To> <vento_Pa> [x z y dirx diry dirz]
//   vento_Pa: pressão na fachada da varanda menos a dos fundos
// variáveis: T0 = temperatura interna inicial; SUITE=aberta|fechada = estado da porta da suíte, e inclui a
//   cama de casal com duas pessoas (110 W). Tquarto = média do quarto da suíte até 1,8 m; Tcama/Ucama = sobre a cama
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include "core.hpp"
#include "apto.hpp"
using namespace apto;
const float RHOCP=1.17f*1006.f, RHO=1.08f, GBETA=9.81f/298.f, NU=1.6e-5f, CS=.14f, PRT=.6f, CF=.006f; // ar a 925 hPa
const float FAN_R=.20f, FAN_L=.20f, FAN_U=5.0f, FAN_W=70.f;   // 40 cm, ~2.300 m3/h, potência elétrica
int main(int argc,char**argv) {
  if(argc!=8&&argc!=14) { fprintf(stderr,"uso: %s <saida|-> <nome> <dur> <dx> <Tw> <To> <vento_Pa> [x z y dx dy dz]\n",argv[0]); return 1; }
  FILE* out=strcmp(argv[1],"-")?fopen(argv[1],"wb"):nullptr; const std::string name=argv[2];
  const double dur=atof(argv[3]); const float h=float(atof(argv[4])),Tw=float(atof(argv[5])),To=float(atof(argv[6])),dP=float(atof(argv[7]));
  const char* e0=getenv("T0"); const float Ti=e0?float(atof(e0)):.5f*(Tw+To);   // T0: temperatura inicial interna
  const char* es=getenv("SUITE"); const bool cama=es!=nullptr, fechada=es&&!strcmp(es,"fechada");
  const float BX0=mx(26),BX1=BX0+1.88f,BZ1=mz(362)-.84f,BZ0=BZ1-1.40f,BY=.56f,QZ=mz(362);   // cama como em scene.hpp
  auto sobre=[&](const float* c,float y1){ return c[0]>BX0&&c[0]<BX1&&c[2]>BZ0&&c[2]<BZ1&&c[1]>BY&&c[1]<y1; }; vector<int> gente;
  const bool fan=argc==14; float F[6]={}; if(fan) { for(int i=0;i<6;i++) F[i]=float(atof(argv[8+i])); float m=std::sqrt(F[3]*F[3]+F[4]*F[4]+F[5]*F[5]); for(int i=3;i<6;i++) F[i]/=m; }
  auto up=[&](float L){ return (int(std::ceil(L/h-1e-3f))+7)/8*8; };
  Grid g(up(LX),up(LY),up(LZ)); const size_t N=g.n; Fld zero(N,0.f);
  Fld u[3]={zero,zero,zero},un[3]={zero,zero,zero},open[3]={zero,zero,zero},drag[3]={zero,zero,zero},T(N,Ti),Tn(N,Ti),p=zero,rhs=zero,nut=zero,wallN=zero;
  vector<uint8_t> zn(N,0),amb(N,0),ambF(N,0); vector<int> fc; vector<float> fcw;
  auto P3=[&](int i,int j,int k,float* c){ c[0]=(i+.5f)*h;c[1]=(j+.5f)*h;c[2]=(k+.5f)*h; };
  for(int k=0;k<g.nz;k++) for(int j=0;j<g.ny;j++) { int a=g.nx,b=0; for(int i=0;i<g.nx;i++) { float c[3]; P3(i,j,k,c); int n=g.id(i,j,k); zn[n]=uint8_t(zone(c[0],c[1],c[2]));
      if(cama&&c[0]>BX0&&c[0]<BX1&&c[2]>BZ0&&c[2]<BZ1&&c[1]<BY) zn[n]=0;
      if(fechada&&zn[n]==VAO&&c[0]>mx(419)&&c[0]<mx(436)&&c[2]>mz(465)&&c[2]<mz(547)) zn[n]=0;
      if(cama&&sobre(c,.80f)) gente.push_back(n);
      if(zn[n]==EXT) { ambF[n]=front(c[2]); amb[n]=ambF[n]||back(c[0],c[2]); T[n]=Tn[n]=To; } if(zn[n]) { a=min(a,i); b=i+1; }
      if(fan&&zn[n]) { float d[3]={c[0]-F[0],c[1]-F[2],c[2]-F[1]},s=d[0]*F[3]+d[1]*F[4]+d[2]*F[5],r2=d[0]*d[0]+d[1]*d[1]+d[2]*d[2]-s*s; if(std::fabs(s)<FAN_L/2+1e-4f&&r2<FAN_R*FAN_R*1.05f) fc.push_back(n); } }
    g.lo[j+g.ny*k]=min(a,b); g.hi[j+g.ny*k]=b; }
  if(fan&&fc.size()<8) { fprintf(stderr,"%s: ventilador dentro de parede\n",name.c_str()); return 1; }
  for(int d=0;d<3;d++) for(int k=0;k<g.nz;k++) for(int j=0;j<g.ny;j++) for(int i=0;i<g.nx;i++) { int n=g.id(i,j,k),m=n-g.e[d]; open[d][n]= zn[n]&&zn[m]&&!(amb[n]&&amb[m]); }
  for(int d=0;d<3;d++) for(int k=0;k<g.nz;k++) for(int j=0;j<g.ny;j++) for(int i=0;i<g.nx;i++) { int n=g.id(i,j,k); if(!open[d][n]) continue;
    for(int a=0;a<3;a++) if(a!=d) for(int s=-1;s<=1;s+=2) if(!zn[n+s*g.e[a]]) drag[d][n]++; }
  size_t act=0; for(int k=0;k<g.nz;k++) for(int j=0;j<g.ny;j++) for(int i=0;i<g.nx;i++) { int n=g.id(i,j,k); if(!zn[n]||amb[n]) continue; act++;
    if(zn[n]!=EXT&&zn[n]!=VAR) for(int d=0;d<3;d++) wallN[n]+=float(!zn[n+g.e[d]])+float(!zn[n-g.e[d]]); }   // troca de calor com a massa interna
  Poisson P; P.init(g,open,&amb);
  const float fanVol=fc.size()*h*h*h; float force=fan?.5f*FAN_U*FAN_U/FAN_L:0, fanUm=0;
  double t=0; const int ey=g.e[1],ez=g.e[2]; double flux=0,sala=0,hbal=0;
  // médias no terço final
  double at=0,aT=0,aT18=0,aA=0,aU=0,aF=0,aH=0,aFan=0,aIn=0,aQ=0,aB=0,aBU=0; long steps=0,its=0;
  long fr=0; float Um=0;
  auto cellU=[&](int n,int d){ return .5f*(u[d][n]+u[d][n+g.e[d]]); };
  while(t<dur-1e-4) {
    float um=0;
    #pragma omp parallel for reduction(max:um)
    for(int k=0;k<g.nz;k++) for(int j=0;j<g.ny;j++) for(int n=g.id(g.lo[j+g.ny*k],j,k),e=g.id(g.hi[j+g.ny*k],j,k);n<e;n++)
      um=max(um,max(std::fabs(u[0][n]),std::fabs(u[0][n+1]))+max(std::fabs(u[1][n]),std::fabs(u[1][n+ey]))+max(std::fabs(u[2][n]),std::fabs(u[2][n+ez])));
    float dt=min(.05f,.75f*h/max(um,.3f)); if(t<2&&fan) dt=min(dt,.01f); dt=min(dt,float(dur-t)+1e-5f); const float lam=dt/h;
    { const float *U=u[0].data(),*V=u[1].data(),*W=u[2].data(); const float ih=1/h,q=.25f/h,cs=(CS*h)*(CS*h);
      ROWS(g) { float ux=(U[n+1]-U[n])*ih,vy=(V[n+ey]-V[n])*ih,wz=(W[n+ez]-W[n])*ih;
        float a=(U[n+ey]+U[n+ey+1]-U[n-ey]-U[n-ey+1])*q+(V[n+1]+V[n+1+ey]-V[n-1]-V[n-1+ey])*q, b=(U[n+ez]+U[n+ez+1]-U[n-ez]-U[n-ez+1])*q+(W[n+1]+W[n+1+ez]-W[n-1]-W[n-1+ez])*q, c=(V[n+ez]+V[n+ez+ey]-V[n-ez]-V[n-ez+ey])*q+(W[n+ey]+W[n+ey+ez]-W[n-ey]-W[n-ey+ez])*q;
        nut[n]=cs*std::sqrt(2*(ux*ux+vy*vy+wz*wz)+a*a+b*b+c*c); } }
    for(int c=-1;c<3;c++) { const Fld& Q=c<0?T:u[c]; Fld& Qn=c<0?Tn:un[c]; const float* q=Q.data(); float* o=Qn.data(); const float *U=u[0].data(),*V=u[1].data(),*W=u[2].data(),*nt=nut.data(); const int s=c<0?0:g.e[c];
      const float *o0=open[0].data(),*o1=open[1].data(),*o2=open[2].data(),*op=c<0?nullptr:open[c].data(),*dr=c<0?nullptr:drag[c].data(); const float kd=dt/(h*h);
      #define AV(f,m) (.5f*(f[m]+f[(m)-s]))
      #define FL(a,m,e) tvd(a,q[(m)-2*(e)],q[(m)-(e)],q[m],q[(m)+(e)],lam)
      ROWS(g) { float a0=AV(U,n),a1=AV(U,n+1),b0=AV(V,n),b1=AV(V,n+ey),c0=AV(W,n),c1=AV(W,n+ez);
        float f=FL(a1,n+1,1)-FL(a0,n,1)+FL(b1,n+ey,ey)-FL(b0,n,ey)+FL(c1,n+ez,ez)-FL(c0,n,ez); o[n]=q[n]-lam*(f-q[n]*(a1-a0+b1-b0+c1-c0)); }
      if(c<0) { ROWS(g) { auto K=[&](int m,int e){ return NU/.71f+.5f*(nt[m]+nt[m-e])/PRT; };
          o[n]+=kd*(o0[n]*K(n,1)*(q[n-1]-q[n])+o0[n+1]*K(n+1,1)*(q[n+1]-q[n])+o1[n]*K(n,ey)*(q[n-ey]-q[n])+o1[n+ey]*K(n+ey,ey)*(q[n+ey]-q[n])+o2[n]*K(n,ez)*(q[n-ez]-q[n])+o2[n+ez]*K(n+ez,ez)*(q[n+ez]-q[n])); } }
      else { const int e=g.e[c]; ROWS(g) { float nu=min(NU+.5f*(nt[n]+nt[n-e]),.15f/kd); auto D=[&](int m){ return op[m]*(q[m]-q[n]); };
          o[n]=(o[n]+kd*nu*(D(n-1)+D(n+1)+D(n-ey)+D(n+ey)+D(n-ez)+D(n+ez)))/(1+dt*CF*dr[n]*std::fabs(q[n])/h); } } }
    // paredes: convecção natural + forçada; ventilador: calor do motor
    double fl=0,flS=0; const float A=h*h,V3=h*h*h;
    #pragma omp parallel for reduction(+:fl,flS)
    for(int k=0;k<g.nz;k++) for(int j=0;j<g.ny;j++) for(int n=g.id(g.lo[j+g.ny*k],j,k),e=g.id(g.hi[j+g.ny*k],j,k);n<e;n++) if(wallN[n]>0) {
      float a=cellU(n,0),b=cellU(n,1),c=cellU(n,2),dT=Tw-T[n],hc=max(1.6f*std::cbrt(std::fabs(dT)+1e-6f),5.f*std::pow(a*a+b*b+c*c+1e-8f,.4f));
      float q=hc*wallN[n]*A*dT; Tn[n]+=dt*q/(RHOCP*V3); fl+=q; if(zn[n]==SALA||zn[n]==COZ) flS+=q; }
    if(fan) for(int n:fc) Tn[n]+=dt*FAN_W/(RHOCP*fanVol);
    for(int n:gente) Tn[n]+=dt*110.f/(RHOCP*float(gente.size())*V3);
    { ROWS(g) un[1][n]+=dt*GBETA*(.5f*(T[n]+T[n-ey])-To); }
    if(fan) for(int d=0;d<3;d++) { const float a=dt*force*F[d==0?3:d==1?4:5]*.5f; for(int n:fc) { un[d][n]+=a*open[d][n]; un[d][n+g.e[d]]+=a*open[d][n+g.e[d]]; } }
    std::swap(T,Tn); for(int d=0;d<3;d++) { std::swap(u[d],un[d]); ROWS(g) u[d][n]*=open[d][n]; }
    const float pw=lam*dP/RHO; { ROWS(g) if(amb[n]) { T[n]=To; p[n]=ambF[n]?pw:0.f; } }
    { const float*U=u[0].data(),*V=u[1].data(),*W=u[2].data(); ROWS(g) rhs[n]=-(U[n+1]-U[n]+V[n+ey]-V[n]+W[n+ez]-W[n]); }
    its+=P.solve(p,rhs,3e-3f*min(2.f,max(um,.3f)));
    for(int d=0;d<3;d++) { const int e=g.e[d]; ROWS(g) u[d][n]-=open[d][n]*(p[n]-p[n-e]); }
    if(fan) { double s=0; for(int n:fc) s+=cellU(n,0)*F[3]+cellU(n,1)*F[4]+cellU(n,2)*F[5]; fanUm=float(s/fc.size()); force=std::clamp(force+(FAN_U-fanUm)*4.f*dt*20.f,0.f,400.f); }
    t+=dt; steps++;
    const bool frame=t>=fr-1e-4; const bool avg=t>dur*2/3;
    if((steps%10==0&&avg)||frame) {
      double sQ=0,sB=0,sBU=0; long cq=0,cb=0; double sT=0,sT18=0,sA=0,sU=0,he=0,qi=0; long c=0,c18=0,ca=0;
      #pragma omp parallel for reduction(+:sQ,sB,sBU,cq,cb,sT,sT18,sA,sU,he,qi,c,c18,ca)
      for(int k=0;k<g.nz;k++) for(int j=0;j<g.ny;j++) for(int n=g.id(g.lo[j+g.ny*k],j,k),e=g.id(g.hi[j+g.ny*k],j,k);n<e;n++) {
        int z=zn[n]; if(!z) continue; if(z==SALA) { sT+=T[n];c++; if((j+.5f)*h<1.8f) { sT18+=T[n];c18++; sU+=std::sqrt(cellU(n,0)*cellU(n,0)+cellU(n,1)*cellU(n,1)+cellU(n,2)*cellU(n,2)); } }
        if(z!=EXT&&z!=VAR) { sA+=T[n];ca++; }
        if(z==SUITE&&(k+.5f)*h<QZ&&(j+.5f)*h<1.8f) { sQ+=T[n];cq++; int i=n-g.id(0,j,k); float c[3]; P3(i,j,k,c);
          if(sobre(c,1.2f)) { sB+=T[n];cb++; sBU+=std::sqrt(cellU(n,0)*cellU(n,0)+cellU(n,1)*cellU(n,1)+cellU(n,2)*cellU(n,2)); } }
        for(int d=0;d<3;d++) if(open[d][n]&&(amb[n]!=amb[n-g.e[d]])) { float a=u[d][n]*(amb[n]?1.f:-1.f)*A; if(a>0) he+=a*RHOCP*(.5f*(T[n]+T[n-g.e[d]])*2-To-To); else qi-=a; } }
      Um=float(sU/c18); double dTs=sT/c-To; float Qe=float(flS/(RHOCP*max(dTs,.02)));
      if(avg&&steps%10==0) { at++; aT+=sT/c;aT18+=sT18/c18;aA+=sA/ca;aU+=Um;aF+=fl;aH+=he;aFan+=fanUm;aIn+=flS; aQ+=sQ/cq;aB+=sB/cb;aBU+=sBU/cb; (void)qi; }
      if(frame&&getenv("LOG")&&fr%20==0) fprintf(stderr,"%s t %.0f quarto %.2f cama %.2f\n",name.c_str(),t,sQ/cq,sB/cb);
      if(frame) { fr++; if(!std::isfinite(sT)) { fprintf(stderr,"%s divergiu\n",name.c_str()); return 2; }
        if(out) { AptHeader H{g.nx,g.nz,float(t),float(sT/c),float(sT18/c18),float(sA/ca),To,Um,fanUm*float(M_PI)*FAN_R*FAN_R*3600,Qe,float(fl)}; fwrite(&H,sizeof H,1,out);
          vector<float> o; int j=int(1.1f/h); for(int d:{-1,0,2}) for(int k=0;k<g.nz;k++) for(int i=0;i<g.nx;i++) { int n=g.id(i,j,k); o.push_back(d<0?T[n]:cellU(n,d)); } fwrite(o.data(),4,o.size(),out); } } }
  }
  (void)flux;(void)sala;(void)hbal;
  const double Ts=aT/at,Qe=aIn/at/(RHOCP*(Ts-To));
  printf("%s Tsala %.3f Tsala18 %.3f Tapt %.3f U %.3f calorPar %.0f calorSai %.0f calorSala %.0f Qef_m3h %.0f fanU %.2f celulas %zu passos %ld it %.2f Tquarto %.3f Tcama %.3f Ucama %.3f\n",name.c_str(),Ts,aT18/at,aA/at,aU/at,aF/at,aH/at,aIn/at,Qe*3600,aFan/at,act,steps,double(its)/steps,aQ/at,aB/at,aBU/at);
  if(out) fclose(out);
}
