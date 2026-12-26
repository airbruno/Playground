// Contexto OpenGL sem janela (EGL surfaceless), shaders com #include e renderização por acúmulo de amostras.
#pragma once
#define GL_GLEXT_PROTOTYPES
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GL/gl.h>
#include <GL/glext.h>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>
#ifdef COM_OIDN
#include <OpenImageDenoise/oidn.hpp>
#endif
using std::string; using std::vector;
struct Prog { GLuint id=0; GLint u(const char*n)const{ return glGetUniformLocation(id,n); } };
struct Motor {
  int W,H; GLuint vao,fbo,tAc[3],fAc,tF[2],fF[2],tB[2],fB[2],tS,fS,tP,fP; std::map<string,Prog> pr; Prog filtro,halo,final_;
  static string ler(const string&f){ std::ifstream i(f); if(!i){ fprintf(stderr,"não achei %s\n",f.c_str()); exit(1); } string s,l; while(std::getline(i,l)){ if(l.rfind("#include \"",0)==0) s+=ler("shaders/"+l.substr(10,l.rfind('"')-10)); else s+=l+"\n"; } return s; }
  static Prog compila(const string&f){ const char*V="#version 450\nvoid main(){ vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2); gl_Position=vec4(p*2.-1.,0,1); }"; string F=ler("shaders/"+f+".frag"); Prog P; P.id=glCreateProgram();
    for(int i=0;i<2;i++){ GLuint s=glCreateShader(i?GL_FRAGMENT_SHADER:GL_VERTEX_SHADER); const char*q=i?F.c_str():V; glShaderSource(s,1,&q,0); glCompileShader(s); GLint ok; glGetShaderiv(s,GL_COMPILE_STATUS,&ok); if(!ok){ char l[8192]; glGetShaderInfoLog(s,8192,0,l); fprintf(stderr,"%s (linhas do arquivo já expandido):\n%s\n",f.c_str(),l); exit(1); } glAttachShader(P.id,s); }
    glLinkProgram(P.id); GLint ok; glGetProgramiv(P.id,GL_LINK_STATUS,&ok); if(!ok){ char l[8192]; glGetProgramInfoLog(P.id,8192,0,l); fprintf(stderr,"%s link: %s\n",f.c_str(),l); exit(1); } return P; }
  static GLuint tex(int w,int h,GLenum f,GLenum filt=GL_NEAREST){ GLuint t; glCreateTextures(GL_TEXTURE_2D,1,&t); glTextureStorage2D(t,1,f,w,h); glTextureParameteri(t,GL_TEXTURE_MIN_FILTER,filt); glTextureParameteri(t,GL_TEXTURE_MAG_FILTER,filt); glTextureParameteri(t,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE); glTextureParameteri(t,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE); return t; }
  static GLuint alvo(vector<GLuint> t){ GLuint f; glCreateFramebuffers(1,&f); vector<GLenum> b; for(size_t i=0;i<t.size();i++){ glNamedFramebufferTexture(f,GL_COLOR_ATTACHMENT0+i,t[i],0); b.push_back(GL_COLOR_ATTACHMENT0+i); } glNamedFramebufferDrawBuffers(f,b.size(),b.data()); return f; }
  Motor(int w,int h):W(w),H(h){ auto g=(PFNEGLGETPLATFORMDISPLAYEXTPROC)eglGetProcAddress("eglGetPlatformDisplayEXT"); EGLDisplay d=g(EGL_PLATFORM_SURFACELESS_MESA,EGL_DEFAULT_DISPLAY,0); if(!eglInitialize(d,0,0)){ fprintf(stderr,"sem EGL\n"); exit(1); } eglBindAPI(EGL_OPENGL_API); EGLint a[]={EGL_CONTEXT_MAJOR_VERSION,4,EGL_CONTEXT_MINOR_VERSION,5,EGL_CONTEXT_OPENGL_PROFILE_MASK,EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT,EGL_NONE}; EGLContext c=eglCreateContext(d,EGL_NO_CONFIG_KHR,EGL_NO_CONTEXT,a); if(!eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,c)){ fprintf(stderr,"sem OpenGL 4.5\n"); exit(1); }
    glCreateVertexArrays(1,&vao); glBindVertexArray(vao); for(auto&t:tAc) t=tex(W,H,GL_RGBA32F); fAc=alvo({tAc[0],tAc[1],tAc[2]}); for(int i=0;i<2;i++){ tF[i]=tex(W,H,GL_RGBA16F,GL_LINEAR); fF[i]=alvo({tF[i]}); tB[i]=tex(W/4,H/4,GL_RGBA16F,GL_LINEAR); fB[i]=alvo({tB[i]}); } tS=tex(W,H,GL_RGBA8); fS=alvo({tS}); tP=tex(16,1,GL_RGBA32F); fP=alvo({tP}); filtro=compila("filtro"); halo=compila("halo"); final_=compila("final"); glDisable(GL_DEPTH_TEST); glPixelStorei(GL_PACK_ALIGNMENT,1); glPixelStorei(GL_UNPACK_ALIGNMENT,1); }
  // Dados opcionais da cena: dados/<cena>.bufN.bin -> SSBO N; dados/<cena>.texN.ppm (sRGB cru, 8 bits) -> sampler2D binding 8+N com mipmaps.
  void usa(const string&c){ if(!pr.count(c)){ pr[c]=compila(c); } glUseProgram(pr[c].id); static string at; if(at==c) return; at=c; static std::map<string,GLuint> ca; for(int i=0;i<8;i++){ string f="dados/"+c+".buf"+std::to_string(i)+".bin"; if(!ca.count(f)){ std::ifstream s(f,std::ios::binary); GLuint b=0; if(s){ std::stringstream q; q<<s.rdbuf(); string d=q.str(); glCreateBuffers(1,&b); glNamedBufferStorage(b,d.size(),d.data(),0); } ca[f]=b; } if(ca[f]) glBindBufferBase(GL_SHADER_STORAGE_BUFFER,i,ca[f]);
      f="dados/"+c+".tex"+std::to_string(i)+".ppm"; if(!ca.count(f)){ std::ifstream s(f,std::ios::binary); GLuint t=0; if(s){ string m; int w,h,x; s>>m>>w>>h>>x; s.get(); vector<char> d(size_t(w)*h*3); s.read(d.data(),d.size()); int n=1; while((std::max(w,h)>>n)>0) n++; glCreateTextures(GL_TEXTURE_2D,1,&t); glTextureStorage2D(t,n,GL_RGB8,w,h); glTextureSubImage2D(t,0,0,0,w,h,GL_RGB,GL_UNSIGNED_BYTE,d.data()); glGenerateTextureMipmap(t); glTextureParameteri(t,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR); } ca[f]=t; } if(ca[f]) glBindTextureUnit(8+i,ca[f]); } }
  void tri(){ glDrawArrays(GL_TRIANGLES,0,3); }
  void passo(GLuint f,int w,int h){ glBindFramebuffer(GL_FRAMEBUFFER,f); glViewport(0,0,w,h); }
  // Quadro em sRGB 8 bits, linha de cima primeiro. obt = tempo de obturador aberto (s).
  void quadro(const string&cena,float t,int spp,int q,vector<uint8_t>&o,float exp_=1,float obt=1/60.f){ usa(cena); Prog P=pr[cena]; passo(fAc,W,H); glClearColor(0,0,0,0); glClear(GL_COLOR_BUFFER_BIT); glEnable(GL_BLEND); glBlendFunc(GL_CONSTANT_ALPHA,GL_ONE); glBlendColor(0,0,0,1.f/spp); glUniform2f(P.u("uRes"),W,H); glUniform1i(P.u("uModo"),0); glUniform1i(P.u("uQuadro"),q);
    for(int s=0;s<spp;s++){ glUniform1i(P.u("uAmostra"),s); glUniform1f(P.u("uT"),t+obt*((s+.5f)/spp-.5f)); tri(); glFinish(); } glDisable(GL_BLEND);
    GLuint a;
#ifdef COM_OIDN
    // Redutor de ruído de rede neural (Intel Open Image Denoise), guiado por albedo e normal
    static oidn::DeviceRef dv; static oidn::FilterRef fi; static oidn::BufferRef bc,ba,bn; static vector<float> tn; const size_t N=size_t(W)*H; if(!dv){ dv=oidn::newDevice(oidn::DeviceType::CPU); int nt=getenv("LP_NUM_THREADS")?atoi(getenv("LP_NUM_THREADS")):0; dv.set("numThreads",nt); dv.set("setAffinity",false); dv.commit(); bc=dv.newBuffer(N*16); ba=dv.newBuffer(N*16); bn=dv.newBuffer(N*16); fi=dv.newFilter("RT"); fi.setImage("color",bc,oidn::Format::Float3,W,H,0,16); fi.setImage("albedo",ba,oidn::Format::Float3,W,H,0,16); fi.setImage("normal",bn,oidn::Format::Float3,W,H,0,16); fi.setImage("output",bc,oidn::Format::Float3,W,H,0,16); fi.set("hdr",true); fi.commit(); const char*e; if(dv.getError(e)!=oidn::Error::None){ fprintf(stderr,"OIDN: %s\n",e); exit(1); } }
    glGetTextureImage(tAc[0],0,GL_RGBA,GL_FLOAT,N*16,bc.getData()); glGetTextureImage(tAc[1],0,GL_RGBA,GL_FLOAT,N*16,ba.getData()); glGetTextureImage(tAc[2],0,GL_RGBA,GL_FLOAT,N*16,bn.getData()); fi.execute(); glTextureSubImage2D(tF[0],0,0,0,W,H,GL_RGBA,GL_FLOAT,bc.getData()); a=tF[0];
#else
    glUseProgram(filtro.id); glBindTextureUnit(1,tAc[1]); glBindTextureUnit(2,tAc[2]); int d=0; auto F=[&](GLuint s,int e,int k,float fo){ passo(fF[d],W,H); glBindTextureUnit(0,s); glUniform1i(filtro.u("uEtapa"),e); glUniform1i(filtro.u("uPasso"),k); glUniform1f(filtro.u("uForca"),fo); tri(); d^=1; return tF[d^1]; }; a=F(tAc[0],0,1,1); float f0=1.6f/std::max(1.f,spp/8.f); for(int k=0;k<4;k++) a=F(a,1,1<<k,std::max(.12f,f0/(1<<k))); a=F(a,2,1,1);
#endif
    glUseProgram(halo.id); glUniform2f(halo.u("uRes"),W/4,H/4); passo(fB[0],W/4,H/4); glBindTextureUnit(0,a); glUniform2f(halo.u("uDir"),4.f/W,0); tri(); passo(fB[1],W/4,H/4); glBindTextureUnit(0,tB[0]); glUniform2f(halo.u("uDir"),0,4.f/H); tri();
    glUseProgram(final_.id); passo(fS,W,H); glBindTextureUnit(0,a); glBindTextureUnit(1,tB[1]); glUniform2f(final_.u("uRes"),W,H); glUniform1f(final_.u("uExp"),exp_); glUniform1f(final_.u("uHalo"),.07f); glUniform1f(final_.u("uGrao"),.012f); glUniform1i(final_.u("uQuadro"),q); tri();
    vector<uint8_t> b(size_t(W)*H*3); glReadPixels(0,0,W,H,GL_RGB,GL_UNSIGNED_BYTE,b.data()); o.resize(b.size()); for(int y=0;y<H;y++) std::copy_n(&b[size_t(H-1-y)*W*3],W*3,&o[size_t(y)*W*3]); }
  // Âncoras projetadas: x,y em 0..1 (topo = 0), z, visível
  vector<float> ancoras(const string&cena,float t){ usa(cena); Prog P=pr[cena]; passo(fP,16,1); glUniform2f(P.u("uRes"),W,H); glUniform1i(P.u("uModo"),1); glUniform1f(P.u("uT"),t); tri(); vector<float> v(64); glReadPixels(0,0,16,1,GL_RGBA,GL_FLOAT,v.data()); return v; }
};
