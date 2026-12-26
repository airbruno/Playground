#!/usr/bin/env python3
# Dados da cena bacterias: relevo do esmalte, película de saliva, cocos (grade 2D) e cristais.
# buf0 itens (uvec4 compactado); buf1 células (vec2: início*64+n, topo); buf2 lista de índices; buf3 cristais (4 vec4)
# tex0 microrrelevo do esmalte sadio, tex1 do esmalte atacado (favo de prismas), tex2 ruído de cor
# tex3 (relevo, erosão, película); tex4 inclinação do relevo e colônia; tex5 inclinação da erosão e lascado; tex6 inclinação da película e ácido
# Texturas de 8 bits porque o llvmpipe filtra textura muito mais rápido do que lê SSBO.
import numpy as np
from numpy.fft import fft2,ifft2,fftfreq
rng=np.random.default_rng(11)
X0,Z0,DX,NX,NZ=-16.,-26.,.08,400,512          # deve bater com bacterias.frag
xs=X0+(np.arange(NX))*DX; zs=Z0+(np.arange(NZ))*DX; X,Z=np.meshgrid(xs,zs)
def gauss(a,s,borda=True):
    if borda: a=np.pad(a,64,mode='edge')
    fy=fftfreq(a.shape[0])[:,None]; fx=fftfreq(a.shape[1])[None]; r=np.real(ifft2(fft2(a)*np.exp(-2*(np.pi*s)**2*(fx*fx+fy*fy))))
    return r[64:-64,64:-64] if borda else r
def ruido(shape,s,sem): a=gauss(np.random.default_rng(sem).normal(size=shape),s,False); return a/a.std()
def ss(a,b,x): x=np.clip((x-a)/(b-a),0,1); return x*x*(3-2*x)
def voro(X,Z,cel,sem,jit=.42):
    r=np.random.default_rng(sem); J=r.random((64,64,2)); a=X/cel; b=Z/cel; i=np.floor(a).astype(int); j=np.floor(b).astype(int); f1=np.full(X.shape,9.); f2=f1.copy(); idc=np.zeros(X.shape)
    for dj in (-1,0,1):
        for di in (-1,0,1):
            u=i+di; v=j+dj; q=J[v%64,u%64]; px=u+.5+(v%2)*.5+(q[...,0]-.5)*2*jit; pz=v+.5+(q[...,1]-.5)*2*jit; d=np.hypot(a-px,(b-pz)); m=d<f1; f2=np.where(m,f1,np.minimum(f2,d)); f1=np.where(m,d,f1); idc=np.where(m,q[...,0],idc)
    return f1,f2,idc
sh=X.shape
# ---- relevo ----
w=ruido(sh,40,1)*.55+ruido(sh,14,2)*.16
fase=(Z*.93+X*.22+w*1.6)/2.3
s=np.sin(2*np.pi*fase); per=(.5+.5*s)**1.6                                   # periquimácias: cristas largas, sulcos suaves
T=.24*per*(.75+.25*ruido(sh,30,3))+.10*ruido(sh,26,4)+.026*ruido(sh,5,5)+.010*ruido(sh,2,6)
r=np.random.default_rng(5)                                                    # fossetas rasas
for _ in range(150):
    cx=r.uniform(X0,X0+NX*DX); cz=r.uniform(Z0,Z0+NZ*DX); R=r.uniform(.1,.3)*r.choice([1,1,1.8]); d=np.hypot(X-cx,Z-cz)/R; T-=R*.38*np.exp(-d**2.6)
xf=2.75+.75*np.sin(Z*.27+.4)+.25*np.sin(Z*.9)+.12*ruido(sh,9,8)                # fissura
df=(X-xf); lf=.55+.12*np.sin(Z*.6); T+=-1.5*np.exp(-np.abs(df/lf)**1.7)-.35*np.exp(-(df/1.9)**2)+.0*X
T-=.0065*np.clip(-Z-3,0,99)**2+.004*X**2                                      # curvatura do dente: horizonte cai
def alt(x,z):
    a=np.clip((x-X0)/DX,0,NX-1.001); b=np.clip((z-Z0)/DX,0,NZ-1.001); i=int(a); j=int(b); u=a-i; v=b-j
    return (T[j,i]*(1-u)+T[j,i+1]*u)*(1-v)+(T[j+1,i]*(1-u)+T[j+1,i+1]*u)*v
# ---- cocos ----
P=[] # x,y,z,r, pai, nasc, eixo, along, semente
def apoio(x,z,r,fora=-1):
    y=max(alt(x+a*r*.6,z+b*r*.6) for a,b in ((0,0),(1,0),(-1,0),(0,1),(0,-1)))+r*.88
    for j,q in enumerate(P):
        if j==fora: continue
        d2=(q[0]-x)**2+(q[2]-z)**2; R=(q[3]+r)*.95
        if d2<R*R*.93: y=max(y,q[1]+np.sqrt(R*R-d2))
    return y
def poe(x,z,r,pai,nasc,ex=None,y=None,al=None):
    if y is None: y=apoio(x,z,r)
    ex=np.array(ex if ex is not None else rng.normal(size=3)*[1,.4,1]); ex=ex/np.linalg.norm(ex)
    P.append([x,y,z,r,pai,nasc,ex,al or rng.uniform(1.0,1.4),rng.random()]); return len(P)-1
def cadeia(x,z,ang,n,t0,dt,curva=.25,teto=1.6):
    pai=-1; r=rng.uniform(.30,.44); k=0; da=0
    while k<n:
        rr=r*rng.uniform(.9,1.1); y=apoio(x,z,rr,pai)
        if pai>=0:                                                           # o par em divisão fica nivelado; entre pares o desnível é suave
            y0=P[pai][1]; dy=rr*(.22 if k%2 else .5); chao=alt(x,z)+rr*.8; y=max(chao,np.clip(y,y0-dy,y0+dy))
        if y-alt(x,z)>teto: break
        i=poe(x,z,rr,pai,t0+k*dt if pai>=0 else antes,(np.cos(ang),0.0,np.sin(ang)),y,rng.uniform(1.0,1.25))   # o primeiro já está lá: nada nasce sem pai
        if pai>=0:
            d=np.array(P[i][:3])-np.array(P[pai][:3]); P[i][6]=d/np.linalg.norm(d)
        pai=i; k+=1; da=da*.6+rng.normal()*curva; ang+=da; passo=rr*(1.62 if k%2 else 1.98)     # pares em divisão: mais juntos
        x+=np.cos(ang)*passo; z+=np.sin(ang)*passo
def monte(cx,cz,sx,sz,n,t0,t1,teto):
    base=len(P); sementes=5
    for k in range(n):
        r=rng.choice([rng.uniform(.25,.36),rng.uniform(.34,.47)]); C=[]
        for _ in range(9):
            if k<sementes: a=rng.uniform(0,2*np.pi); q=np.sqrt(rng.random())*.8; pai=-1; x,z=cx+np.cos(a)*q*sx,cz+np.sin(a)*q*sz
            else:                                                            # brota de um coco vizinho já existente
                pai=int(rng.integers(base,len(P))); p=P[pai]; a=rng.uniform(0,2*np.pi); q=(p[3]+r)*rng.uniform(.55,1.); x,z=p[0]+np.cos(a)*q,p[2]+np.sin(a)*q
                if ((x-cx)/sx)**2+((z-cz)/sz)**2>1.15: continue
            y=apoio(x,z,r); C.append((y-alt(x,z)+(.5*abs(y-P[pai][1]) if pai>=0 else 0),y,x,z,pai))
        if not C: continue
        _,y,x,z,pai=min(C)
        if y-alt(x,z)>teto: continue
        t=antes if pai<0 else t0+(t1-t0)*k/n; i=poe(x,z,r,pai,t,y=y)
        if rng.random()<.35:                                                 # coco em divisão
            e=P[i][6]; xx,zz=x+e[0]*r*1.15,z+e[2]*r*1.15; P[i][7]=1.05; poe(xx,zz,r*.93,i,t+.25,e,max(y+e[1]*r*.6,alt(xx,zz)+r*.8),1.05)
antes=4.0
cadeia(-5.0,3.4,-.35,6,antes,0); cadeia(-3.6,6.6,2.9,5,antes,0); cadeia(-4.4,.8,.2,6,antes,.0); cadeia(.2,2.2,-1.9,8,antes,.07)
monte(-.6,-.6,2.6,2.2,150,3.6,6.4,1.7)
monte(2.6,-2.6,1.3,2.6,75,4.0,6.5,2.1)
monte(-3.8,-3.6,1.9,1.6,75,4.3,6.6,1.7)
monte(1.6,-7.5,3,2,70,4.2,6.6,1.7)
monte(-6,-9,3,2.2,55,4.2,6.6,1.7)
monte(4.9,1.6,1.1,1.7,40,4.7,6.6,1.8)
for (x,z,a,n,t) in [(-2.6,1.9,2.6,8,4.75),(1.0,.9,.9,8,4.95),(-1.6,1.4,1.3,7,5.2),(-3.4,-1.0,2.8,10,4.9),(2.0,1.6,1.5,8,5.1),(-5.2,-2.0,1.8,9,5.0),(3.6,-5.0,.4,9,4.7),(-1.5,-4.4,-2.0,12,4.8),(.8,-4.8,-.6,10,5.0),(5.2,-3.,-.8,10,5.),(6.5,1.,1.2,8,5.),(-7.,1.5,-1.,9,5.),(-8.,-4,.5,9,4.9),(7.5,-7.,2.5,10,4.9),(2.0,4.6,.5,5,5.3)]: cadeia(x,z,a,n,t,.13)
# ---- cristais: pouso ----  x,z,meias medidas,t de pouso,t de sumir
cr=[(-1.7,1.9,(.95,.62,.70),6.02,7.45),(.75,.35,(.72,.55,.92),6.20,7.5),(-.7,-2.0,(.85,.6,.6),6.12,7.35),(-3.5,.2,(.62,.45,.5),6.32,7.3),(1.7,3.1,(.5,.36,.44),6.42,7.3),(-.3,3.9,(.30,.24,.34),6.28,7.0),(-2.9,-3.3,(.8,.6,.7),6.4,7.5),(3.6,-1.2,(.42,.34,.5),6.5,7.4)]
C=[]
for x,z,h,tl,tf in cr:
    y=alt(x,z)+.05
    for p in P:
        d=np.hypot(p[0]-x,p[2]-z)
        if p[5]<6.3 and d<max(h)*.75: y=max(y,p[1]+p[3]*.7)
    ax=rng.normal(size=3); ax/=np.linalg.norm(ax)
    C+=[x,y+h[1]*.8,z,tl, *h,tf, *ax,rng.uniform(4,7)*rng.choice([-1,1]), rng.uniform(0,6.28),rng.uniform(-.2,.2),rng.uniform(-.22,.22),rng.uniform(.10,.24)]
np.array(C,'<f4').tofile('dados/bacterias.buf3.bin')
ALVO=np.exp(-(((X+.7)/3.1)**2+((Z-4.9)/3.1)**2)**1.3)
# ---- películas ----
def pelicula(tt):
    m=np.zeros(sh); hh=np.zeros(sh)
    for p in P:
        if p[5]>tt: continue
        i0=int((p[0]-p[3]-X0)/DX); i1=int((p[0]+p[3]-X0)/DX)+2; j0=int((p[2]-p[3]-Z0)/DX); j1=int((p[2]+p[3]-Z0)/DX)+2; S=np.s_[max(j0,0):j1,max(i0,0):i1]
        d=np.hypot(X[S]-p[0],Z[S]-p[2])<p[3]; hh[S]=np.where(d,np.maximum(hh[S],p[1]-T[S]-.05*p[3]),hh[S]); m[S]=np.maximum(m[S],d)
    a=gauss(m,2.6); h=gauss(hh,2.6)/np.maximum(a,.05); g=gauss(m,7); return gauss(h*ss(.05,.7,a)*(.42+.62*ss(.2,.6,g)),1.8), g   # coco isolado: só um menisco baixo
Tb=gauss(T,9); poca=ruido(sh,16,21); F0=Tb-.085+.05*poca; F0=np.where(np.abs(df)<3,np.maximum(F0,F0*0+gauss(T,9)-.02),F0)
def sm(a,b,k): h=np.maximum(k-np.abs(a-b),0)/k; return np.maximum(a,b)+h*h*k*.25
d0,m0=pelicula(4.7); d1,m1=pelicula(9); F1=F0+.03
for x,z,h,tl,tf in cr: F1=sm(F1,T-.2+.48*np.exp(-((X-x)**2+(Z-z)**2)/(1.5*max(h))**2),.15)      # xarope onde o cristal dissolve
F0=sm(F0,T-.2+d0*.9+.16*ss(0,.12,d0),.12); F1=sm(F1,T-.2+d1*.97+.16*ss(0,.12,d1),.12); MM=-.0065*np.clip(-Z-3,0,99)**2+.004*X**2; F1=-sm(-F1,-(MM+2.0+.08*poca),.5); F0=-sm(-F0,-(MM+1.9),.5); F1=F1-.03*np.clip(1.2*ALVO,0,1)-.07*ss(5.5,7.5,Z); F0=gauss(F0,1.3); F1=gauss(F1,1.3)
# ---- erosão ----
irr=ruido(sh,12,31)*.35+ruido(sh,5,32)*.12
alvo=ALVO                    # ponto principal, à frente da colônia
em=np.clip(ss(.28,.85,np.maximum(alvo*1.15,ss(.12,.6,m1)*.75)+irr*.35),0,1)
f1,f2,idc=voro(X+.12*ruido(sh,8,41),Z+.12*ruido(sh,8,42),2.3,7); favo=ss(.05,.30,f2-f1)*(.8+.2*ss(.0,.5,f1)); g1,g2,g3=voro(X+.1*ruido(sh,6,43),Z+.1*ruido(sh,6,44),.46,9); grao=ss(.03,.4,g2-g1)*(.3+.7*g3)
cav=np.zeros(sh)
for k in range(22):
    a=r.uniform(0,6.28); q=np.sqrt(r.random()); cx,cz=-.7+np.cos(a)*q*2.3,4.8+np.sin(a)*q*2.6; R=r.uniform(.12,.34); d=np.hypot(X-cx,Z-cz)/R*(1+.22*ruido(sh,6,60+k%5)); cav=np.maximum(cav,R*.95*np.exp(-np.abs(d)**2.6))
E=em*(.06+.46*favo*(.6+.6*idc)+.13*grao*(.35+.65*favo)+.03*ruido(sh,2.2,51)+.035*ruido(sh,5,52))+cav*np.clip(alvo*1.3,0,1)+.10*alvo; E=np.maximum(E,0)
ac=np.clip(np.maximum(ss(.02,.45,m1),alvo*1.1*(.22+.6*ss(7.6,1.6,Z)+.13*ruido(sh,10,45))),0,1)   # ordem de chegada do ácido: 1 na colônia, menor longe
col=ss(.1,.6,m1)
MAC=-.0065*np.clip(-Z-3,0,99)**2+.004*X**2; H0,HA=-2.,4.2                     # altura = H0 + HA*v + curvatura analítica
cod=lambda a:(a-MAC-H0)/HA
def inc(a):                                                                  # inclinação com raiz: precisão fina perto de zero
    gz,gx=np.gradient(a,DX); f=lambda g:.5+.5*np.sign(g)*np.sqrt(np.clip(np.abs(g)/2.5,0,1)); return f(gx),f(gz)
def tex(k,*c): open(f'dados/bacterias.tex{k}.ppm','wb').write(b'P6 %d %d 255\n'%(NX,NZ)+(np.clip(np.stack(c,-1),0,1)*255+.5).astype('u1').tobytes())
print('erosão máx',E.max(),'cod',cod(T).min(),cod(F1).max())
iT,iE,i1=inc(T),inc(E),inc(F1)
tex(3,cod(T),E/1.2,cod(F1)); tex(4,*iT,col); tex(5,*iE,em); tex(6,*i1,ac)
# ---- bolhas (tipo 1, no filme) e gotas (tipo 2, sobre o esmalte) entram na mesma lista ----
def f1at(M,x,z): return M[int((z-Z0)/DX),int((x-X0)/DX)]
itens=[]; Es=gauss(E,5)                                                       # quanto o coco desce com o esmalte
for p in P:
    pp=P[p[4]] if p[4]>=0 else p; e=np.array(p[6]); itens.append([p[0],p[1],p[2],p[3], *((np.array(pp[:3])-np.array(p[:3]))*.85),p[5], *(e),p[7], p[8],0,f1at(Es,p[0],p[2]),0])
n=0; PX=np.array([p[:3] for p in P]); print('filme cobre',(F0>T).mean(),(F1>T).mean(),flush=True)
for _ in range(6000):
    if n>=190: break
    a=rng.uniform(0,6.28); q=abs(rng.normal())*1.0; k=rng.random()
    x,z=(-.7+np.cos(a)*q*2.2,3.9+np.sin(a)*q*1.6) if k<.75 else (rng.uniform(-5,5),rng.uniform(-6,3)); 
    if f1at(F1,x,z)-f1at(T,x,z)<.08: continue
    R=np.exp(rng.normal(np.log(.07),.5)); R=min(R,.17); y=f1at(F1,x,z)-R*rng.uniform(.2,1.1); itens.append([x,y,z,R,0,-R*1.5,0,rng.uniform(6.85,8.9),0,1,0,1,rng.random(),1,0,0]); n+=1
n=0
for _ in range(6000):
    if n>=70: break
    x,z=rng.uniform(-7,7),rng.uniform(-9,8.5)
    if f1at(F1,x,z)>f1at(T,x,z)-.004 or f1at(em,x,z)>.15 or ((PX[:,0]-x)**2+(PX[:,2]-z)**2).min()<.5: continue
    R=min(np.exp(rng.normal(np.log(.13),.55)),.36); itens.append([x,f1at(T,x,z)-R*.25,z,R,0,0,0,0,0,1,0,.8,rng.random(),2,0,0]); n+=1
I=np.array(itens,'<f4').reshape(-1,16); q=lambda v,a,b,n:(np.clip((v-a)/(b-a),0,1)*(2**n-1)+.5).astype('u4')
sem=(I[:,12]*31.99).astype('u4')                                               # 5 bits de semente
W=np.stack([q(I[:,0],-16,16,16)|q(I[:,2],-26,15,16)<<16, q(I[:,1],-3,3.4,10)|q(I[:,14],0,1.26,6)<<10|q(I[:,3],0,.5,8)<<16|q(I[:,7],4,9.1,8)<<24, q(I[:,4],-2,2,8)|q(I[:,5],-2,2,8)<<8|q(I[:,6],-2,2,8)<<16|q(I[:,11],.75,1.45,3)<<24|sem<<27, q(I[:,8],-1,1,10)|q(I[:,9],-1,1,10)<<10|q(I[:,10],-1,1,10)<<20|I[:,13].astype('u4')<<30],-1); W.astype('<u4').tofile('dados/bacterias.buf0.bin')
CX,CZ,CS=64,82,.5; cel=[[] for _ in range(CX*CZ)]; topo=np.full(CX*CZ,-99.)
for i,q in enumerate(I):
    R=q[3]*max(q[11],1)*1.02
    for j in range(max(0,int((min(q[2],q[2]+q[6])-R-Z0)/CS)),min(CZ,int((max(q[2],q[2]+q[6])+R-Z0)/CS)+1)):
        for k in range(max(0,int((min(q[0],q[0]+q[4])-R-X0)/CS)),min(CX,int((max(q[0],q[0]+q[4])+R-X0)/CS)+1)):
            hit=False
            for u in (0,.33,.66,1):
                x,z=q[0]+q[4]*u,q[2]+q[6]*u; dx=max(X0+k*CS-x,0,x-X0-k*CS-CS); dz=max(Z0+j*CS-z,0,z-Z0-j*CS-CS); hit|=dx*dx+dz*dz<R*R
            if hit: c=j*CX+k; cel[c].append(i); topo[c]=max(topo[c],q[1]+max(q[5],0)+R)
off=0; L=[]; A=[]
# cada célula vai do topo para baixo: o raio para quando os itens ficam abaixo dele
for c in range(CX*CZ): cel[c].sort(key=lambda i:-(I[i,1]+max(I[i,5],0)+I[i,3]*max(I[i,11],1))); A.append((off*64+len(cel[c]),topo[c])); L+=cel[c]; off+=len(cel[c])
np.array(A,'<f4').tofile('dados/bacterias.buf1.bin'); np.array(L,'<i4').tofile('dados/bacterias.buf2.bin')
print(len(P),'cocos',len(I),'itens; lista',len(L),'máx/célula',max(map(len,cel)),'relevo',T.min(),T.max(),'topo',topo.max())
# ---- texturas periódicas 1024 (8 unidades): RG inclinação, B altura ----
N=1024; q=(np.arange(N)+.5)/N*8; U,V=np.meshgrid(q,q); per=lambda s,sem: ruido((N,N),s,sem)
def grava(nome,h,esc):
    gx=(np.roll(h,-1,1)-np.roll(h,1,1))/(2*8/N); gz=(np.roll(h,-1,0)-np.roll(h,1,0))/(2*8/N); b=(h-h.min())/(h.max()-h.min()); im=np.stack([.5+gx/esc/2,.5+gz/esc/2,b],-1); print(nome,'rms',gx.std(),'corte',(abs(gx)>esc).mean())
    open('dados/'+nome,'wb').write(b'P6 %d %d 255\n'%(N,N)+(np.clip(im,0,1)*255+.5).astype('u1').tobytes())
risc=np.zeros((N,N)); 
for k in range(40):
    a=r.normal()*.5+.3; c0=r.uniform(0,8,2); L0=r.uniform(.6,3); dx=(U-c0[0]+4)%8-4; dz=(V-c0[1]+4)%8-4; al=dx*np.cos(a)+dz*np.sin(a); pe=-dx*np.sin(a)+dz*np.cos(a); risc-=.0045*r.uniform(.4,1)*np.exp(-(pe/.014)**2-(al/L0)**4)
f1,f2,_=voro(U,V,8/64,9,.4); prisma=ss(0,.5,f2-f1)
grava('bacterias.tex0.ppm',.008*per(14,71)+.0034*per(5,72)+.0011*per(2,73)+1.6*risc+.0022*prisma,1.)
f1,f2,ii=voro(U+.03*per(12,81),V+.03*per(12,82),8/16,9,.4); ff=ss(.02,.35,f2-f1); g1,g2,i2=voro(U,V,8/64,19,.45)
grava('bacterias.tex1.ppm',-.05*ff*(.4+ii)+.014*per(7,83)+.007*per(3,84)+.0035*per(1.4,85)-.012*ss(.1,.6,g2-g1)*i2,1.6)
im=np.stack([.5+.17*(per(60,91)*.7+per(20,92)*.5+per(6,93)*.3),.5+.17*(per(36,94)*.7+per(10,95)*.6),.5+.17*(per(5,96)*.7+per(2.5,97)*.6)],-1)
open('dados/bacterias.tex2.ppm','wb').write(b'P6 %d %d 255\n'%(N,N)+(np.clip(im,0,1)*255+.5).astype('u1').tobytes())
