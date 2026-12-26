#version 450
// Filtro à-trous guiado por albedo, normal e distância; trabalha na luz sem o albedo.
layout(location=0) out vec4 o; layout(binding=0) uniform sampler2D C; layout(binding=1) uniform sampler2D A; layout(binding=2) uniform sampler2D N;
uniform int uPasso; uniform float uForca; uniform int uEtapa; // etapa 0: divide pelo albedo; 2: multiplica de volta
float lum(vec3 c){ return dot(c,vec3(.2126,.7152,.0722)); }
void main(){ ivec2 p=ivec2(gl_FragCoord.xy),R=textureSize(C,0)-1; vec3 c0=texelFetch(C,p,0).rgb,a0=texelFetch(A,p,0).rgb; vec4 n0=texelFetch(N,p,0);
  if(uEtapa==0){ // tira pontos claros isolados
    vec3 m=vec3(0),q=vec3(0); for(int y=-1;y<2;y++) for(int x=-1;x<2;x++) if(x!=0||y!=0){ vec3 s=texelFetch(C,clamp(p+ivec2(x,y),ivec2(0),R),0).rgb; m+=s; q=max(q,s); } m/=8.; float l=lum(c0),k=max(lum(m)*3.,.02); if(l>k&&l>lum(q)) c0*=k/l; o=vec4(c0/a0,1); return; }
  if(uEtapa==2){ o=vec4(c0*a0,1); return; }
  const float k[3]=float[3](.375,.25,.0625); vec3 s=vec3(0); float w=0.,l0=log(lum(c0)+.02);
  for(int y=-2;y<=2;y++) for(int x=-2;x<=2;x++){ ivec2 q=clamp(p+ivec2(x,y)*uPasso,ivec2(0),R); vec3 c=texelFetch(C,q,0).rgb,a=texelFetch(A,q,0).rgb; vec4 n=texelFetch(N,q,0);
    float g=k[abs(x)]*k[abs(y)]; g*=pow(max(dot(normalize(n.xyz+1e-6),normalize(n0.xyz+1e-6)),n0.w>900.?1.:0.),48.)*exp(-abs(n.w-n0.w)/(.006*n0.w*float(uPasso)+1e-4))*exp(-dot(a-a0,a-a0)*60.)*exp(-abs(log(lum(c)+.02)-l0)/uForca); s+=c*g; w+=g; }
  vec3 r=s/max(w,1e-5);
  // borda fina ou desfocada: nenhum vizinho parecido, então o ponto fica com ruído; mistura uma média 3x3 no 1º passo
  if(uPasso==1){ vec3 m=vec3(0); float v=0.; for(int y=-1;y<2;y++) for(int x=-1;x<2;x++){ float g=k[abs(x)]*k[abs(y)]; m+=min(texelFetch(C,clamp(p+ivec2(x,y),ivec2(0),R),0).rgb,vec3(8))*g; v+=g; } r=mix(m/v,r,smoothstep(.16,.38,w)); }
  o=vec4(r,1); }
