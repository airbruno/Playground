#version 450
// Borrão gaussiano separável para o halo das luzes.
out vec4 o; layout(binding=0) uniform sampler2D C; uniform vec2 uRes,uDir;
void main(){ vec2 u=gl_FragCoord.xy/uRes; vec3 s=vec3(0); float w=0.; for(int i=-12;i<=12;i++){ float g=exp(-float(i*i)/50.); s+=min(texture(C,u+uDir*float(i)).rgb,vec3(20))*g; w+=g; } o=vec4(s/w,1); }
