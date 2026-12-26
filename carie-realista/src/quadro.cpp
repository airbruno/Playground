// Um quadro de teste: quadro <cena> <t> <larg> <alt> <amostras> <saida.ppm> [exposição]
#include "motor.hpp"
#include <chrono>
int main(int c,char**v){ if(c<7){ fprintf(stderr,"uso: quadro <cena> <t> <larg> <alt> <amostras> <saida.ppm> [exp]\n"); return 1; } int W=atoi(v[3]),H=atoi(v[4]); Motor m(W,H); vector<uint8_t> o; auto z=std::chrono::steady_clock::now(); m.quadro(v[1],atof(v[2]),atoi(v[5]),int(atof(v[2])*30),o,c>7?atof(v[7]):1); fprintf(stderr,"%s t=%s %.1f s\n",v[1],v[2],std::chrono::duration<double>(std::chrono::steady_clock::now()-z).count()); FILE*f=fopen(v[6],"wb"); fprintf(f,"P6 %d %d 255\n",W,H); fwrite(o.data(),1,o.size(),f); fclose(f); }
