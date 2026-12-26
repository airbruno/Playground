#version 450
// Lente e filme: halo suave, vinheta, curva AgX aproximada, grão.
out vec4 o; layout(binding=0) uniform sampler2D C; layout(binding=1) uniform sampler2D B; uniform vec2 uRes; uniform float uExp,uHalo,uGrao; uniform int uQuadro;
vec3 agx(vec3 c){ const mat3 M=mat3(.842479062253094,.0423282422610123,.0423756549057051,.0784335999999992,.878468636469772,.0784336,.0792237451477643,.0791661274605434,.879142973793104); const mat3 I=mat3(1.19687900512017,-.0528968517574562,-.0529716355144438,-.0980208811401368,1.15190312990417,-.0980434501171241,-.0990297440797205,-.0989611768448433,1.15107367264116);
  c=M*max(c,vec3(1e-6)); c=clamp((log2(c)+12.47393)/(4.026069+12.47393),0.,1.); vec3 x=c,x2=x*x,x4=x2*x2; c=15.5*x4*x2-40.14*x4*x+31.96*x4-6.868*x2*x+.4298*x2+.1191*x-.00232; float l=dot(c,vec3(.2126,.7152,.0722)); c=pow(max(c,vec3(0)),vec3(1.12)); c=l+(c-l)*1.22; c=I*c; return clamp(c,0.,1.); }
float h(vec2 p){ return fract(sin(dot(p,vec2(12.9898,78.233)))*43758.5453); }
void main(){ vec2 u=gl_FragCoord.xy/uRes,q=(u-.5)*vec2(uRes.x/uRes.y,1); vec3 c=texture(C,u).rgb; c=mix(c,texture(B,u).rgb,uHalo); c*=uExp*(1.-.55*dot(q,q)); c=agx(c); c+=(h(gl_FragCoord.xy+float(uQuadro%97)*7.3)+h(gl_FragCoord.yx+float(uQuadro%89)*3.1)-1.)*uGrao; o=vec4(c,1); }
