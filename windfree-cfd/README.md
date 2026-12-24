# CFD: ar-condicionado comum × Samsung WindFree

Simulação 3D em C++ do ar de uma sala, renderizada em C++ e codificada com ffmpeg.
Resultado: [`out/windfree_cfd.mp4`](out/windfree_cfd.mp4) (1080p, 53 s).

## Roteiro

1. **Resfriamento rápido:** os dois aparelhos sopram 600 m³/h pela aleta até a zona ocupada chegar a 24 °C.
2. **Manutenção:** o comum segue com 400 m³/h pela aleta. O WindFree fecha a aleta e solta
   150 m³/h pelo painel de microfuros. Na metade desta etapa, as cores passam de temperatura para velocidade.

## Resultado (média dos 2 min finais)

| | Comum | WindFree |
|---|---|---|
| Velocidade do ar no rosto | 0,43 m/s | 0,06 m/s |
| Temperatura no rosto | 23,4 °C | 24,2 °C |
| Temperatura média da zona ocupada | 23,9 °C | 24,0 °C |
| Zona ocupada acima de 0,15 m/s | 38 % | 7 % |
| Ar a 1,1 m menos ar a 0,1 m do piso | −0,6 °C | +0,9 °C |

O WindFree não elimina o movimento do ar: o ar frio desce perto do aparelho e se espalha pelo piso.

## Como rodar

Requer g++ com OpenMP, make, pkg-config, FreeType, ffmpeg com libx264 e a fonte Inter (`FONTS=<pasta>` se estiver em outro lugar).

```sh
make          # simula e gera o vídeo (cerca de 35 min em 4 núcleos)
make video    # só renderiza de novo (cerca de 1,5 min)
```

## Modelo

- Navier-Stokes incompressível com empuxo de Boussinesq e LES de Smagorinsky.
- Malha MAC de 128 × 68 × 44 células de 4 cm (meia sala, com simetria no plano central).
- Advecção TVD de van Leer; pressão por gradiente conjugado com multigrid.
- Termostato pela temperatura média da zona ocupada (y < 1,8 m), igual nos dois casos.
- Cargas: 75 W da pessoa e paredes com U = 0,6 W/m²K contra 32 °C externos.

## Limitações

- Vazões, inclinação da aleta (18°, na direção do sofá) e geometria são **hipóteses** típicas de 12.000 BTU/h,
  não medições nem dados da Samsung. Direcionar a aleta para longe da pessoa reduziria a diferença.
- Os microfuros são uma entrada de ar uniforme no painel (cerca de 0,15 m/s), não furos individuais.
- Sem umidade, radiação ou inércia térmica dos móveis; por isso a sala esfria mais rápido que uma real.
- Não houve estudo de independência de malha nem validação experimental. O balanço de energia
  acumulado fecha em cerca de 2 % (comum) e 4 % (WindFree) ao fim dos 8 min.
