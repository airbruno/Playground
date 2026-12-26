#!/usr/bin/env python3
"""Gera dados/boca.bufN.bin: boca humana sintética como volume esparso de distância (1 unidade = 1 cm).
Pele e lábios partem da malha base e dos alvos do MakeHuman (CC0, makehumancommunity.org): pessoa que não existe.
Dentes, gengiva, língua, palato e cárie são modelados aqui. Uso: python3 -I gerar_boca.py <pasta com base.obj, targets.npz>"""
import sys, os, time, multiprocessing as mp
os.environ['OPENBLAS_NUM_THREADS']='1'
import numpy as np
from scipy.spatial import cKDTree
from scipy import ndimage as nd
AQ=os.path.dirname(os.path.abspath(__file__)); MH=sys.argv[1]; SAIDA=os.environ.get('SAIDA',AQ+'/dados'); T0=time.time()
def log(*a): print(f"{time.time()-T0:6.1f}s",*a,flush=True)
ss=lambda a,b,x:(lambda u:u*u*(3-2*u))(np.clip((x-a)/(b-a),0,1))
def smin(a,b,k): h=np.maximum(k-np.abs(a-b),0)/k; return np.minimum(a,b)-h*h*k*.25
def smax(a,b,k): return -smin(-a,-b,k)
# ---------- 1. malha do rosto ----------
ALVOS={'targets/macrodetails/caucasian-female-young':.55,'targets/macrodetails/caucasian-male-young':.45,
 'targets/expression/units/caucasian/mouth-open':1.3,'targets/expression/units/caucasian/mouth-elevation':.95,
 'targets/expression/units/caucasian/mouth-depression':.6,'targets/expression/units/caucasian/mouth-eversion':.35,
 'targets/mouth/mouth-scale-horiz-incr':.45,
 'targets/mouth/mouth-lowerlip-volume-incr':.6,'targets/mouth/mouth-upperlip-volume-incr':.7,'targets/mouth/mouth-upperlip-height-incr':.35,'targets/mouth/mouth-lowerlip-height-incr':.4}
def malha():
    V=[];F=[];g=''
    for l in open(MH+'/a8c42_base.obj'):
        s=l.split()
        if not s: continue
        if s[0]=='v': V.append([float(a) for a in s[1:4]])
        elif s[0]=='g': g=s[1]
        elif s[0]=='f' and g=='body': F.append([int(a.split('/')[0])-1 for a in s[1:]])
    V=np.array(V); F=np.array(F); q=np.load(MH+'/x/targets.npz'); R=V.copy()
    for k,w in ALVOS.items(): V[q[k+'.index']]+=w*1e-3*q[k+'.vector']
    c=R[F].mean(1); f=(np.abs(c[:,0])<.95)&(c[:,1]>5.2)&(c[:,1]<8.0)&(c[:,2]>-.2); return V*10,R*10,F[f]
def catmull(V,F,A):
    """uma subdivisão de Catmull-Clark; A = atributos por vértice (interpolados)"""
    X=np.c_[V,A]; n=len(X); E=np.sort(np.stack([F,np.roll(F,-1,1)],2).reshape(-1,2),1); U,inv,ct=np.unique(E,axis=0,return_inverse=True,return_counts=True); inv=inv.reshape(-1); m=len(U)
    fp=X[F].mean(1); fi=np.repeat(np.arange(len(F)),4); s=np.zeros((m,X.shape[1])); np.add.at(s,inv,fp[fi]); mid=X[U].mean(1); ep=np.where(ct[:,None]==2,(2*mid+s)/4,mid)
    val=np.zeros(n); np.add.at(val,F.reshape(-1),1); Q=np.zeros_like(X); np.add.at(Q,F.reshape(-1),fp[fi]); ne=np.zeros(n); Rm=np.zeros_like(X); np.add.at(ne,U.reshape(-1),1); np.add.at(Rm,U.reshape(-1),np.repeat(mid,2,0))
    v=np.maximum(val,1)[:,None]; vp=(Q/v+2*Rm/np.maximum(ne,1)[:,None]+(v-3)*X)/v; b=np.zeros(n,bool); b[U[ct==1].reshape(-1)]=1; Bm=np.zeros_like(X); bn=np.zeros(n); be=ct==1; np.add.at(Bm,U[be].reshape(-1),np.repeat(mid[be],2,0)); np.add.at(bn,U[be].reshape(-1),1); vp[b]=(X[b]+Bm[b]/np.maximum(bn[b],1)[:,None])/2; vp[val==0]=X[val==0]
    e=(n+m+np.arange(len(F))); ei=n+inv.reshape(len(F),4); nf=np.stack([np.stack([F[:,i],ei[:,i],e,ei[:,i-1]],1) for i in range(4)],1).reshape(-1,4); Y=np.r_[vp,ep,fp]; return Y[:,:3],nf,Y[:,3:]
def normais(V,F):
    n=np.cross(V[F[:,2]]-V[F[:,0]],V[F[:,3]]-V[F[:,1]]); N=np.zeros_like(V); 
    for i in range(4): np.add.at(N,F[:,i],n)
    return N/np.maximum(np.linalg.norm(N,axis=1),1e-12)[:,None]

# ---------- 2. dentes, gengiva, língua (campos implícitos em coordenadas de mundo, cm; origem na boca) ----------
ORIG=np.array([0,66.,12.]); rg=np.random.default_rng(7); TAB=rg.random((32,32,32)).astype(np.float32)
def ruido(P,f):
    X=(P*f+90.37).T; i=np.floor(X); u=X-i; return nd.map_coordinates(TAB,(i+u*u*u*(u*(u*6-15)+10))%32,order=1,mode='grid-wrap')*2-1
def fbm(P,f,o=3): return sum(ruido(P+i*3.1,f*2.1**i)*.55**i for i in range(o))
class Arco:
    # quadro local: x, h (para fora da gengiva, rumo à face oclusal), d (profundidade a partir dos incisivos)
    def __init__(s,sup,org,inc,W,D,p,tipos,larg,alt,esp):
        s.sup=sup; s.o=np.array(org); c,e=np.cos(inc),np.sin(inc); up=np.array([0,c,e]); fr=np.array([0,-e,c]); s.h=-up if sup else up; s.f=fr
        x=np.linspace(-W*1.02,W*1.02,6001); y=D*(np.abs(x)/W)**p; L=np.r_[0,np.cumsum(np.hypot(np.diff(x),np.diff(y)))]; L-=L[3000]; s.cx,s.cy,s.cL=x,y,L; s.k=cKDTree(np.c_[x,y]); tx=np.gradient(x,L); ty=np.gradient(y,L); s.tx,s.ty=tx,ty
        s.d=[]
        for lado in(-1,1):
            q=0
            for i,(t,w,a,e) in enumerate(zip(tipos,larg,alt,esp)):
                r=rg.normal(size=6); m=(q+w*.478)*lado; q+=w*.956; j=np.searchsorted(L,m); j=min(j,6000); s.d.append(dict(t=t,s=m,w=w*(1+.015*r[0]),H=a*(1+.025*r[1]),e=e,c=np.array([x[j],y[j]]),t2=np.array([tx[j],ty[j]]),rot=.055*r[2],off=.018*r[3],inc=.03*r[4],dh=.022*r[5],lado=lado,i=i))
    def local(s,P): q=P-s.o; return q[:,0],q@s.h,-(q@s.f)
    def dente(s,k,P):
        """pseudo-distância da coroa k; também devolve coordenadas (m,b,h) do dente"""
        D=s.d[k]; x,h,d=s.local(P); u=np.stack([x,d],1)-D['c']; t=D['t2']; n=np.array([t[1],-t[0]]); c,e=np.cos(D['rot']),np.sin(D['rot']); a=u@t; b=u@n-D['off']; m=(a*c+b*e)*D['lado']; b=-a*e+b*c; H=D['H']; h=h+H-D['dh']; b=b-(h-H*.5)*D['inc']; w=D['w']*(1.085 if D['t'] in 'IK' else 1.03); E=D['e']; v=np.clip(h/H,-1,1.3); T=D['t']
        if T in'IK':
            lob=ss(.15,.6,v)*(1-ss(.85,1.05,v)); rm=w/2*np.where(v>0,.74+.26*ss(0,.72,v)-.02*ss(.8,1,v),.74+.25*np.minimum(v,0)); fr=E*(.46+.10*np.sin(np.clip(v,0,1)*2.6)-.20*np.clip(v,0,2)**2)+lob*.016*np.cos(np.clip(m/rm,-1,1)*5.6)+.006*ruido(P,4.); li=-E*(.50*(1-ss(.05,.8,v))-.10*np.exp(-((v-.18)/.13)**2)*-1+(.0 if T=='I' else .10)*(1-v))-.055+E*.12*ss(.3,1.,v)
            ce=(fr+li)/2; rb=np.maximum((fr-li)/2,.05); N=2.5; q=(np.abs(m/rm)**N+np.abs((b-ce)/rb)**N+1e-9)**(1/N); f=(q-1)*np.minimum(rm,rb*1.6)
            top=H-(.05*np.abs(m/rm)**4+.012*np.cos(m/w*18) if T=='I' else .24*np.sqrt((m/rm)**2+.02)*(1+.25*np.sign(m)*(m/rm)))
            return smax(f,h-top,.055 if T=='I' else .12),m,b,h
        rm=w/2*np.where(v>0,.82+.18*np.sin(np.clip(v/.62,0,1)*1.57)-.10*ss(.65,1.1,v),.82+.2*np.minimum(v,0)); rb=E/2*np.where(v>0,.86+.14*np.sin(np.clip(v/.4,0,1)*1.57)-.24*ss(.42,1.08,v),.86+.2*np.minimum(v,0)); N=3. if T=='M' else 2.4
        ang=np.arctan2(b/rb,m/rm); sul=.035*np.cos(ang*4+.4)*ss(.2,.9,v) if T=='M' else 0
        f=((np.abs(m/rm)**N+np.abs(b/rb)**N+1e-9)**(1/N)-1-sul)*np.minimum(rm,rb)
        if T=='M': C=[(-.27,.25,.0),(.05,.27,-.01),(.33,.17,-.05),(-.24,-.26,.03),(.20,-.26,.01)] if not s.sup else [(-.24,.25,.01),(.22,.24,-.02),(-.2,-.24,.02),(.27,-.25,-.06)]
        else: C=[(0,.25,.02),(-.06,-.24,-.07)]+([(.17,-.22,-.1)] if D['i']==4 and not s.sup else [])
        W=np.stack([ruido(P+k*5.3,5.),ruido(P+9+k*5.3,5.)],1)*.028+np.stack([ruido(P+k*2.3,16.),ruido(P+4,16.)],1)*.009; mw,bw=m+W[:,0],b+W[:,1]; oc=np.full(len(P),-9.)
        for cm,cb,dz in C:
            du,dv=mw-cm*w,bw-cb*E; r=np.sqrt(du*du+dv*dv+.006); g=np.arctan2(dv,du); oc=smax(oc,H+.07+dz-.66*r-.022*np.abs(np.sin(g*2.5+cm*9))*np.minimum(r/.2,1),.016)
        oc=np.maximum(oc,H-.30+.10*(np.abs(m/rm)**4)); return smax(f,(h-oc)*.8,.085),m,b,h
    def arq(s,P):
        x,h,d=s.local(P); _,j=s.k.query(np.c_[x,d],workers=1); L=s.cL[j]; b=(x-s.cx[j])*s.ty[j]-(d-s.cy[j])*s.tx[j]; return L,b,h
    def gengiva(s,P):
        L,b,h=s.arq(P); S=np.array([D['s'] for D in s.d]); o=np.argsort(S); S=S[o]; W=np.array([s.d[i]['w'] for i in o]); H=np.array([s.d[i]['H']-s.d[i]['dh'] for i in o]); E=np.array([s.d[i]['e'] for i in o]); TI=np.array([s.d[i]['t'] in 'IK' for i in o])
        k=np.clip(np.searchsorted((S[1:]+S[:-1])/2,L),0,len(S)-1); q=np.clip(np.abs(L-S[k])/(W[k]/2),0,1.0); Hs=np.interp(L,S,H); Es=np.interp(L,np.linspace(-6,6,481),nd.gaussian_filter1d(np.interp(np.linspace(-6,6,481),S,E),9)); ti=np.interp(L,S,TI*1.)
        pap=(.33*ti+.24*(1-ti))*q**2.6*(1-.35*ss(.0,.28,-b)); hm=-Hs+.03+pap*Hs/.95+.018*ruido(np.c_[L,b*.2,L*0],3.); g=np.maximum(hm-h,0)
        T=Es*(.47-.13*q**2*(1-ss(0,.7,g)))+.035+.13*ss(0,.35,g)+.22*ss(.3,1.3,g)-.035*q**2*ss(.05,.3,g)*(1-ss(.5,1.,g)); T=T-.10*q**3*ti
        lim=np.maximum(np.abs(L)-(np.abs(S).max()+W.max()*.75),0); return smax(smax(np.abs(b)-T,h-hm,.10),-h-2.3,.2)+lim
G2=20*np.pi/180
INF=Arco(False,(0,-1.18,-.50),G2,2.32,4.35,2.35,'IIKPPMM',(.55,.60,.70,.71,.73,1.12,1.06),(.88,.90,.98,.84,.80,.74,.70),(.60,.63,.74,.78,.84,1.04,1.0))
SUP=Arco(True,(0,1.04,2.10),-.07,2.62,4.5,2.4,'IIKPPMM',(.87,.68,.78,.71,.68,1.02,.96),(1.04,.92,1.02,.86,.80,.76,.72),(.70,.64,.80,.90,.90,1.10,1.08))
ALVO=12 # 1º molar inferior do lado +x
def lingua(P):
    x,h,d=INF.local(P); z=d-.50; w=1.62*np.sqrt(np.clip(1-((np.clip(z,0,2.0)-2.0)/2.0)**2,.0,1))**.65+.02; w=np.maximum(w,.95); q=np.clip(np.abs(x+.05*np.sin(z*2.))/w,0,3)
    top=-.36+.40*ss(-.1,2.2,z)+.26*ss(1.6,4.2,z)-1.3*ss(4.4,6.5,z)-.50*q**2.4-.085*np.exp(-(x/.12)**2)*ss(.3,1.4,z)*(1-ss(3.4,4.6,z))+.035*fbm(P,1.6,2)+.03*np.exp(-((np.abs(x)-.55)/.35)**2)
    f=smax((q-1)*np.maximum(w,.2)*.8,h-top,.42); return smax(smax(f,-z-.02,.3),-h-2.6,.3)
def garganta(P):
    x,y,z=P.T; arc=1.15-1.5*np.abs(x/1.75)**2.4-.10*np.exp(-(x/.5)**2)+.05*fbm(P,1.5,2); veu=smax(np.abs(z+5.0+.35*np.abs(x)-.25*(y-1))-.20,arc-y,.22)
    a=np.array([0,1.2,-4.95]); b=np.array([.03,.25,-4.75]); t=np.clip((P-a)@(b-a)/((b-a)@(b-a)),0,1); u=np.linalg.norm(P-a-t[:,None]*(b-a),axis=1)-(.17+.05*t); return smin(veu,u,.22)
def carie(P):
    _,m,b,h=INF.dente(ALVO,P); H=INF.d[ALVO]['H']; r=np.sqrt(((m+.02)/1.30)**2+((b-.01)/1.0)**2+((h-H+.10)/1.05)**2); return r+.040*fbm(P,5.,2)+.016*fbm(P+7,19.,2)
# ---------- 3. volume esparso ----------
V,R,F=malha(); A=R.copy()
for _ in range(3): V,F,A=catmull(V,F,A)
V=V-ORIG; xr,yr,zr=A.T; blo=(np.abs(yr-66.06)<1.05)&(np.abs(xr)<2.80)&(zr<15.3-.19*xr**2); ar=np.r_[F[:,:2],F[:,1:3],F[:,2:],F[:,[3,0]]]; ar=ar[~(blo[ar].any(1))]
from scipy.sparse import coo_matrix; from scipy.sparse.csgraph import connected_components
_,comp=connected_components(coo_matrix((np.ones(len(ar)),(ar[:,0],ar[:,1])),shape=(len(V),)*2),directed=False); ul=np.unique(F); nariz=ul[np.argmax(zr[ul])]; FORA=comp==comp[nariz]; q=~FORA&(np.abs(V[:,0])>2.1); V[q,0]=np.sign(V[q,0])*(2.1+(np.abs(V[q,0])-2.1)*.42)
N=normais(V,F); uso=np.unique(F); V,N,A,FORA=V[uso],N[uso],A[uso],FORA[uso]; log('pele',FORA.mean())
# mais amostras não são necessárias: distância pelo plano tangente das 4 vizinhas
xr,yr,zr=A.T; ax=np.abs(xr); fo=ss(-.10,.10,zr-(15.3-.19*xr**2)); e=np.sqrt(np.clip(1-(xr/2.68)**2,0,1)); hu=(.90+.10*np.exp(-((ax-.45)/.28)**2)-.05*np.exp(-(xr/.2)**2))*e**1.4; hl=.93*e**1.4; dy=yr-66.06; bo=np.where(dy>0,hu-dy,hl+dy)
ver=ss(-.09,.09,bo); CLS=np.where(FORA,np.where(ax<2.70,ver,0)*.25,.45); arv=cKDTree(V); log('malha',len(V))
VF,NF=V[FORA],N[FORA]; arf=cKDTree(VF)
def carne(P):
    d,i=arv.query(P,k=6,workers=1); w=1/(d**2+1e-5); w/=w.sum(1)[:,None]; pl=np.einsum('ijk,ijk->ij',P[:,None]-V[i],N[i]); s=(pl*w).sum(1); lon=d[:,0]; t=ss(.05,.16,lon); r=s*(1-t)+np.sign(s)*lon*t; f=np.zeros(len(P)); d2,j=arf.query(P,k=3,workers=1); f=np.einsum('ijk,ijk->ij',P[:,None]-VF[j],NF[j]).mean(1); f=np.where(d2[:,0]>.12,np.sign(f)*d2[:,0],f); return r,(CLS[i]*w).sum(1),f
def campo(P,hi=False):
    """distâncias por tijolo: P (n,9,9,9,3)"""
    sh=P.shape[:4]; Q=P.reshape(-1,3); e=np.linalg.norm(P[0,1,0,0]-P[0,0,0,0])
    def norm(f):
        f=f.reshape(sh); g=np.sqrt(sum(np.gradient(f,e,axis=a)**2 for a in(1,2,3))); return (f/np.clip(g,.35,6)).reshape(-1)
    T=np.full(len(Q),9.,)
    for a in(INF,SUP):
        x,h,d=a.local(Q)
        for k,D in enumerate(a.d):
            p=(np.abs(x-D['c'][0])<1.1)&(np.abs(d-D['c'][1])<1.1)&(h>-1.75)&(h<.5); p=p.reshape(sh).any((1,2,3)); 
            if p.any(): p=np.repeat(p,729); f=np.full(len(Q),9.); f[p]=a.dente(k,Q[p])[0]; T=np.minimum(T,norm(np.minimum(f,3)))
    g=np.minimum(norm(np.minimum(INF.gengiva(Q),3)),norm(np.minimum(SUP.gengiva(Q),3))); c,cl,cf=carne(Q); cf=np.where(cf>.7,-cf,cf); c0=c; g=smax(g,np.where(c0>0,-9,cf)+.10,.08); l=norm(np.minimum(lingua(Q),3)); v=norm(np.minimum(garganta(Q),3))
    for a in(INF,SUP): # abre espaço em volta das arcadas
        L,b,h=a.arq(Q); po=ss(1.2,2.6,np.abs(L)); lim=np.maximum(np.abs(L)-5.2,0); c=smax(c,-(smax(smax(np.abs(b+1.25)-1.94,-h-1.32,.25),h-1.0,.4)+lim),.22)
    c=smin(c,smax(c0,np.abs(cf)-(.27+.13*ss(1.4,2.4,np.abs(Q[:,0]))),.12),.12); S=smin(c,g,.16); wg=ss(-.06,.06,c-g); cls=cl*(1-wg)+.62*wg; wv=ss(-.05,.05,S-v); S=smin(S,v,.15); cls=cls*(1-wv)+.8*wv; wl=ss(-.02,.02,S-l); S=smin(S,l,.10); cls=cls*(1-wl)+wl
    return T,S,cls
def _lote(a): return LOTE(a)
def grade(mn,n,cel,hi):
    B=cel*8; I=np.stack(np.meshgrid(*[np.arange(k) for k in n],indexing='ij'),-1).reshape(-1,3); off=np.stack(np.meshgrid(*[np.arange(9)]*3,indexing='ij'),-1)*cel
    # candidatos: avaliação grossa nos vértices de meia célula
    gr=np.stack(np.meshgrid(*[np.arange(9)]*3,indexing='ij'),-1)*(B/8*1.); cand=np.zeros(len(I),bool); sup=[]; sai=[]; ids=[]
    c=mn+(I+.5)*B; passo=400
    if 1:
        # descarte rápido com pontos centrais, em blocos falsos de 9^3 (grade grossa)
        nn=[(k+8)//8 for k in n]; J=np.stack(np.meshgrid(*[np.arange(k) for k in nn],indexing='ij'),-1).reshape(-1,3); offc=np.stack(np.meshgrid(*[np.arange(9)]*3,indexing='ij'),-1)*B; P=mn+B*.5+J[:,None,None,None]*8*B+offc[None]; T,S,_=campo(P); D=np.minimum(T,S); idx=(J[:,None,None,None]*8+np.stack(np.meshgrid(*[np.arange(9)]*3,indexing='ij'),-1)[None]).reshape(-1,3); ok=(idx<np.array(n)).all(1); full=np.full(n,9.); full[tuple(idx[ok].T)]=D[ok]; sg=full<0; st=nd.generate_binary_structure(3,1); tr_=(nd.binary_dilation(sg,st)&~sg)|(sg&~nd.binary_erosion(sg,st,border_value=1)); cand=((np.abs(full)<B*(2. if hi else 1.15))|tr_).reshape(-1)
        if hi: cand|=carie(c)<.40 # o fundo da cárie fica longe da superfície sadia
    ii=np.nonzero(cand)[0]; log('candidatos',len(ii),'de',len(I)); D=[]; W=[]
    def lote(a):
        P=mn+I[ii[a:a+passo]][:,None,None,None]*B+off[None]; T,S,cl=campo(P,hi); d=np.minimum(T,S).reshape(-1,729); k=(np.abs(d).min(1)<cel*2.2)|((d.min(1)<0)&(d.max(1)>0)); 
        if hi: k|=(carie(P.reshape(-1,3)).reshape(-1,729).min(1)<.31)&(d.min(1)<0)
        sep=(T-S).reshape(-1,729)[k]; d=d[k]; cl=cl.reshape(-1,729)[k]; P=P.reshape(-1,729,3)[k]; su=P[np.abs(d)<cel*.75].astype(np.float32); idk=ii[a:a+passo][k]
        w=np.round((np.clip(d/.6,-1,1)*.5+.5)*65535).astype(np.uint32).reshape(-1,9,9,9); w=(w[...,:8]|(w[...,1:]<<16)).reshape(-1,648)
        if hi: cv=carie(P.reshape(-1,3)).reshape(-1,729); o=np.round(np.clip(sep/.2+.5,0,1)*63).astype(np.uint32)|(np.round(np.clip(cv/.5,0,1)*1023).astype(np.uint32)<<6)
        else: o=np.round(np.clip(sep/.2+.5,0,1)*255).astype(np.uint32)|(np.round(np.clip(cl,0,1)*255).astype(np.uint32)<<8)
        o=np.c_[o,o[:,:1]]; w=np.c_[w,o[:,0::2]|(o[:,1::2]<<16)]
        return w,su,idk
    global LOTE; LOTE=lote
    with mp.get_context('fork').Pool(4) as pool: res=pool.map(_lote,range(0,len(ii),passo),chunksize=1)
    W,sup,ids=zip(*res)
    W=np.concatenate(W); ids=np.concatenate(ids); sup=np.concatenate(sup); log('tijolos',len(W),W.nbytes/1e6,'MB'); return W,ids,sup,c
CEL=.032*float(os.environ.get('GROSSO','1.3')); mn=np.array([-6.3,-9.2,-9.2]); n=tuple(int(np.ceil(k/CEL/8)) for k in(12.6,15.3,14.5)); SO_MOLAR=os.environ.get('SO_MOLAR') # reaproveita o volume geral e refaz só o molar
if SO_MOLAR: I0=np.fromfile(SAIDA+'/boca.buf1.bin',np.uint32)[:np.prod(n)]; W0=np.fromfile(SAIDA+'/boca.buf0.bin',np.uint32).reshape(-1,1013)[:((I0>>31)>0).sum()]
else: W0,i0,s0,c0=grade(mn,n,CEL,False)
def completa(W,I):
    """acha tijolos que faltam: vizinhos ausentes de uma face por onde a superfície atravessa"""
    I=I.reshape(n[2],n[1],n[0]).copy(); off=np.stack(np.meshgrid(*[np.arange(9)]*3,indexing='ij'),-1)*CEL
    for volta in range(5):
        z,y,x=np.nonzero(I>>31); o=np.argsort(I[z,y,x]&0x7fffffff); c=np.stack([x,y,z],1)[o]; w=W[:,:648].reshape(-1,9,9,8); D=np.concatenate([w&0xffff,w[...,7:]>>16],3).astype(np.int32)-32768; falta=set()
        for e in range(3):
            for l in(0,8):
                f=D.take(l,axis=1+e).reshape(len(D),-1); v=c[np.abs(f).min(1)<CEL*1.2*32768/.6 if volta==0 else (f.min(1)<0)&(f.max(1)>0)].copy(); v[:,e]+=1 if l else -1; v=v[((v>=0)&(v<np.array(n))).all(1)]; v=v[(I[v[:,2],v[:,1],v[:,0]]>>31)==0]; falta|=set(map(tuple,v))
        log('faltavam',len(falta))
        if not falta: break
        v=np.array(sorted(falta)); T,S,cl=campo(mn+v[:,None,None,None]*8*CEL+off[None]); d=np.minimum(T,S); q=np.round((np.clip(d/.6,-1,1)*.5+.5)*65535).astype(np.uint32).reshape(-1,9,9,9); q=(q[...,:8]|(q[...,1:]<<16)).reshape(-1,648)
        o=(np.round(np.clip((T-S)/.2+.5,0,1)*255).astype(np.uint32)|(np.round(np.clip(cl,0,1)*255).astype(np.uint32)<<8)).reshape(-1,729); o=np.c_[o,o[:,:1]]; I[v[:,2],v[:,1],v[:,0]]=0x80000000|(np.arange(len(v),dtype=np.uint32)+len(W)); W=np.r_[W,np.c_[q,o[:,0::2]|(o[:,1::2]<<16)]]
    return W,I.reshape(-1)
Ma=INF.d[ALVO]; cm=INF.o+INF.h*(-.38)-INF.f*Ma['c'][1]+np.array([Ma['c'][0],0,0]); c2=.0085; n2=(20,20,20); m2=cm-np.array(n2)*c2*4; W1,i1,s1,c1=grade(m2,n2,c2,True)
def indice(n,ids,c,B,base,tr):
    d=tr.query(c,workers=1)[0]-.015; f=np.clip(d,0,4); I=np.round(f/4*65535).astype(np.uint32); I[ids]=0x80000000|(np.arange(len(ids),dtype=np.uint32)+base); return I.reshape(n).transpose(2,1,0).reshape(-1)
# distâncias grossas sem sinal; o sinal só importa perto da superfície
if not SO_MOLAR: I0=indice(n,i0,c0,CEL*8,0,cKDTree(s0))
W0,I0=completa(W0,I0); I1=indice(n2,i1,c1,c2*8,len(W0),cKDTree(s1))
os.makedirs(AQ+'/dados',exist_ok=True); np.r_[W0,W1].astype(np.uint32).tofile(SAIDA+'/boca.buf0.bin'); np.r_[I0,I1].astype(np.uint32).tofile(SAIDA+'/boca.buf1.bin')
q=[]
for a in(INF,SUP):
    for D in a.d: p=a.o+np.array([D['c'][0],0,0])-a.f*D['c'][1]-a.h*D['H']*.5; q.append([*p,D['w']])
np.array(q,np.float32).tofile(SAIDA+'/boca.buf2.bin')
v3=lambda v:'vec3(%.5f,%.5f,%.5f)'%tuple(v); n_=np.array([Ma['t2'][1],-Ma['t2'][0]])
print(f"""#define G0_MIN {v3(mn)}\n#define G0_N ivec3{n}\n#define G0_C {CEL}\n#define G1_MIN {v3(m2)}\n#define G1_N ivec3{n2}\n#define G1_C {c2}\n#define G1_I {len(I0)}
#define MOLAR {v3(cm+INF.h*.30)}\n#define MOLAR_H {v3(INF.h)}\n#define MOLAR_F {v3(INF.f)}\n#define MOLAR_T {v3(np.array([Ma['t2'][0],0,0])-INF.f*Ma['t2'][1])}""",file=open(SAIDA+'/boca_dados.glsl' if os.environ.get('SAIDA') else AQ+'/shaders/boca_dados.glsl','w')); log('fim')
