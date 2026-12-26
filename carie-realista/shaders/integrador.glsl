// ---------- integrador: luz direta de área + reflexo + difusão sob a pele + refração ----------
#ifndef QUIQUES
#define QUIQUES 4
#endif
#ifndef LIMITE
#define LIMITE 12.0
#endif
void base(vec3 n,out vec3 a,out vec3 b){ float s=n.z>=0.?1.:-1.,k=-1./(s+n.z),q=n.x*n.y*k; a=vec3(1.+s*n.x*n.x*k,s*q,-s*n.x); b=vec3(q,s+n.y*n.y*k,-n.y); }
vec3 cosHemi(vec3 n){ vec2 r=rnd2(); float f=2.*PI*r.x,q=sqrt(r.y); vec3 a,b; base(n,a,b); return normalize(a*cos(f)*q+b*sin(f)*q+n*sqrt(max(0.,1.-r.y))); }
float fresnel(float c,float ior){ float f=(ior-1.)/(ior+1.); f*=f; return f+(1.-f)*pow(clamp(1.-c,0.,1.),5.); }
float ggxD(float nh,float a){ float q=nh*nh*(a*a-1.)+1.; return a*a/(PI*q*q); }
float ggxV(float nl,float nv,float a){ float k=a*.5; return .25/((nl*(1.-k)+k)*(nv*(1.-k)+k)); }
vec3 ggxH(vec3 n,float a){ vec2 r=rnd2(); float c=sqrt((1.-r.x)/(1.+(a*a-1.)*r.x)),s=sqrt(max(0.,1.-c*c)),f=2.*PI*r.y; vec3 x,y; base(n,x,y); return normalize(x*cos(f)*s+y*sin(f)*s+n*c); }
// uma luz sorteada; devolve irradiância difusa em dif e especular em esp
void direta(vec3 p,vec3 n,vec3 v,float rug,float rugM,float molh,vec3 f0,out vec3 dif,out vec3 esp){ dif=esp=vec3(0); int N=nLuzes(); if(N==0) return; int i=min(int(rnd()*float(N)),N-1); Luz L=luz(i); vec2 r=rnd2()*2.-1.; vec3 q=L.c+L.u*r.x+L.v*r.y,l=q-p; float d2=dot(l,l),d=sqrt(d2); l/=d; vec3 c=cross(L.u,L.v); float ar=4.*length(c),cl=-dot(normalize(c),l),nl=dot(n,l); if(cl<=0.||nl<=0.) return; if(!livre(p,l,d*.999)) return;
  vec3 E=L.e*(ar*cl/d2*float(N)); dif=E*nl/PI; vec3 h=normalize(l+v); float nh=max(dot(n,h),0.),nv=max(dot(n,v),1e-3),vh=max(dot(v,h),0.),a=max(rug*rug,.0016); esp=E*nl*ggxD(nh,a)*ggxV(nl,nv,a)*(f0+(1.-f0)*pow(1.-vh,5.));
  if(molh>0.){ float am=max(rugM*rugM,.0016); esp+=E*nl*molh*ggxD(nh,am)*ggxV(nl,nv,am)*fresnel(vh,1.33); } }
bool luzVisivel(vec3 o,vec3 d,float t,out vec3 e){ e=vec3(0); bool k=false; for(int i=0;i<nLuzes();i++){ Luz L=luz(i); vec3 n=normalize(cross(L.u,L.v)); float c=dot(n,d); if(c>=-1e-4) continue; float q=dot(L.c-o,n)/c; if(q<1e-3||q>t) continue; vec3 r=o+d*q-L.c; if(abs(dot(r,L.u))<dot(L.u,L.u)&&abs(dot(r,L.v))<dot(L.v,L.v)){ e=L.e; t=q; k=true; } } return k; }
void raioCamera(Camera C,vec2 px,out vec3 o,out vec3 d){ vec3 w=normalize(C.alvo-C.o),r=normalize(cross(w,vec3(sin(C.rolagem),cos(C.rolagem),0))),u=cross(r,w); vec2 q=(2.*px-uRes)/uRes.y*tan(radians(C.fov)*.5); d=normalize(w+r*q.x+u*q.y); o=C.o; if(C.abertura>0.){ vec3 f=o+d*(C.foco/dot(d,w)); vec2 s=rnd2(); float a=2.*PI*s.x,k=sqrt(s.y)*C.abertura; o+=r*cos(a)*k+u*sin(a)*k; d=normalize(f-o); } }
#ifndef EPS
#define EPS 1e-3
#endif
vec3 traca(vec3 o,vec3 d){ vec3 L=vec3(0),T=vec3(1); bool espec=true,difuso=false,guia=true; vec3 meio=vec3(0);
  for(int b=0;b<QUIQUES;b++){ float t; int id; bool ok=intersecta(o,d,1e3,t,id); vec3 e; 
    if(espec&&luzVisivel(o,d,ok?t:1e3,e)){ if(b==0) e=min(e,vec3(4)); L+=T*min(e,vec3(difuso?.6:LIMITE)); if(b==0){ oAlb=vec4(1); oNorm=vec4(0,0,0,1e3); } return L; }
    if(!ok){ vec3 a=ambiente(d); if(b==0){ oAlb=vec4(1); oNorm=vec4(0,0,0,1e3); } L+=T*a; return L; }
    vec3 p=o+d*t; Mat m=material(p,d,id); T*=exp(-meio*t); vec3 n=m.n,v=-d; bool dentro=dot(d,n)>0.&&m.trans>0.; if(dot(n,v)<0.&&m.trans<=0.) n=normalize(n+v*(.02-dot(n,v)));
    if(b==0) oNorm=vec4(n,t); if(guia&&espec&&!difuso){ oAlb=vec4(m.trans>.5?vec3(1):max(m.cor,vec3(.02)),1); if(m.trans<=.5) guia=false; }
    L+=T*m.emis; float nv=max(abs(dot(n,v)),1e-3);
    if(m.trans>0.&&rnd()<m.trans){ vec3 nn=dentro?-n:n; vec3 h=ggxH(nn,max(m.rug*m.rug,1e-3)); if(dot(h,v)<=0.) h=nn; float eta=dentro?m.ior:1./m.ior; vec3 q=refract(d,h,eta); float F=dot(q,q)<.5?1.:fresnel(abs(dot(h,v)),m.ior);
      if(rnd()<F){ d=reflect(d,h); o=p+nn*EPS; } else { d=normalize(q); o=p-nn*EPS; meio=dentro?vec3(0):m.absor; } espec=true; continue; }
    vec3 f0=mix(vec3(.04),m.cor,m.metal),dif,esp; vec3 po=p+n*EPS*2.;
    direta(po,n,v,m.rug,.09,m.molhado,f0,dif,esp); L+=T*min(esp,vec3(difuso?1.:LIMITE));
    float Fm=m.molhado*fresnel(nv,1.33),Fe=m.metal>.5?1.:clamp(max(f0.x,max(f0.y,f0.z))+(1.-m.rug)*pow(1.-nv,5.),0.,1.),ps=m.metal>.5?1.:clamp(Fm+Fe,.04,.9);
    if(rnd()<ps){ bool cam=m.molhado>0.&&rnd()<Fm/max(Fm+Fe,1e-4)&&m.metal<.5; float a=cam?.09*.09:max(m.rug*m.rug,.0016); vec3 h=ggxH(n,a),r=reflect(d,h); if(dot(r,n)<=0.) return L; T*=(m.metal>.5?f0+(1.-f0)*pow(1.-nv,5.):vec3((Fm+Fe)/ps)); d=r; o=po; espec=a<.02; continue; }
    T/=1.-ps; T*=1.-min(Fm+Fe,.95);
    if(m.metal>.5) return L;
    // difusão sob a superfície: sorteia canal e raio (perfil de Burley), reentra por sonda na direção da normal
    if(m.sss>0.&&rnd()<m.sss){ int c=min(int(rnd()*3.),2); vec3 D=max(m.sssD,vec3(1e-5)); float s=D[c],u=rnd(),r=(u<.25?-s*log(max(1.-u*4.,1e-4)):-3.*s*log(max(1.-(u-.25)/.75,1e-4))); r=min(r,s*9.); float f=2.*PI*rnd(); vec3 x,y; base(n,x,y); vec3 q=p+(x*cos(f)+y*sin(f))*r; float hq=max(r,s)+EPS*4.; float t2; int i2;
      vec3 R=exp(-r/D)/(8.*PI*D)+exp(-r/(3.*D))/(8.*PI*D); vec3 pdf=R; float w=(pdf.x+pdf.y+pdf.z)/3.; vec3 k=R/max(w,1e-9); 
      if(r>EPS*2.&&intersecta(q+n*hq,-n,2.*hq,t2,i2)){ vec3 p2=q+n*(hq-t2); Mat m2=material(p2,-n,i2); if(m2.sss>0.){ p=p2; if(dot(m2.n,n)>.0) n=m2.n; T*=min(k,vec3(3)); } }
      vec3 d2,e2; direta(p+n*EPS*2.,n,n,1.,1.,0.,vec3(0),d2,e2); L+=T*m.cor*d2; }
    else L+=T*m.cor*dif;
    T*=m.cor; d=cosHemi(n); o=p+n*EPS*2.; espec=false; difuso=true; meio=vec3(0);
    if(b>1){ float q=max(T.x,max(T.y,T.z)); if(q<.05) return L; }
  } return L; }
void main(){ ivec2 px=ivec2(gl_FragCoord.xy); 
  if(uModo==1){ vec4 a=ancora(px.x); Camera C=camera(uT); vec3 w=normalize(C.alvo-C.o),r=normalize(cross(w,vec3(sin(C.rolagem),cos(C.rolagem),0))),u=cross(r,w),q=a.xyz-C.o; float z=dot(q,w),k=1./(tan(radians(C.fov)*.5)*z); oCor=vec4(.5+.5*dot(q,r)*k*uRes.y/uRes.x,.5-.5*dot(q,u)*k,z,a.w); return; }
  gS=uint(px.x)*1973u+uint(px.y)*9277u+uint(uAmostra)*26699u+uint(uQuadro)*7919u+1u; pcg(gS); gS=pcg(gS);
  vec3 o,d; raioCamera(camera(uT),gl_FragCoord.xy+rnd2()-.5,o,d); oAlb=vec4(1); oNorm=vec4(0); vec3 c=traca(o,d); if(any(isnan(c))||any(isinf(c))) c=vec3(0); 
  oCor=vec4(min(c,vec3(LIMITE*2.)),1); }
