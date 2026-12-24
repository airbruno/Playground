# CFD: ar-condicionado comum × Samsung WindFree

Simulação 3D em C++ do ar de uma suíte com duas pessoas na cama, renderizada em C++ e codificada com ffmpeg.
Resultado: [`out/suite_cfd.mp4`](out/suite_cfd.mp4) (1080p, 41 s), com vista lateral e vista de cima de cada aparelho.

## Roteiro

1. **Resfriamento rápido:** os dois aparelhos sopram 540 m³/h pela aleta até o quarto chegar a 24 °C.
2. **Manutenção:** o comum segue com 360 m³/h pela aleta. O WindFree fecha a aleta e solta
   150 m³/h pelos microfuros. Na metade desta etapa, as cores passam de temperatura para velocidade.

## Resultado (média dos 2 min finais)

| | Comum | WindFree |
|---|---|---|
| Ar no rosto, lado do aparelho | 0,12 m/s | 0,10 m/s |
| Ar no rosto, lado da janela | 0,21 m/s | 0,10 m/s |
| Temperatura nos rostos | 24,4 °C | 24,2 °C |
| Ar sobre a cama acima de 0,15 m/s | 44 % | 6 % |
| Temperatura do quarto | 23,9 °C | 23,9 °C |

## Geometria

Medida em escala na planta (sem cotas), usando a janela de 1,41 m como referência:

- quarto de 3,28 × 2,48 m, mais passagem e closet (o banheiro fica fora, com a porta fechada);
- aparelho na parede do banheiro, a 0,28 m da parede lateral, soprando para a janela.

Hipóteses: pé-direito de 2,56 m, base do aparelho a 2,04 m, cama de 1,40 × 1,88 m com a cabeceira
entre as duas tomadas baixas. Tudo fica em `src/scene.hpp`.

## Como rodar

Requer g++ com OpenMP, make, pkg-config, FreeType, ffmpeg com libx264 e a fonte Inter (`FONTS=<pasta>` se estiver em outro lugar).

```sh
make          # simula e gera o vídeo (cerca de 40 min em 4 núcleos)
make video    # só renderiza de novo (cerca de 1 min)
```

## Modelo

- Navier-Stokes incompressível com empuxo de Boussinesq e LES de Smagorinsky.
- Malha MAC de 4 cm (152 × 64 × 96) cobrindo a suíte inteira.
- Advecção TVD de van Leer; pressão por gradiente conjugado com multigrid.
- Termostato pela temperatura média do quarto (y < 1,8 m), igual nos dois casos.
- Cargas: 55 W por pessoa dormindo e paredes com U = 0,6 W/m²K contra 32 °C externos.
- O balanço de energia acumulado fecha em menos de 0,1 %.

## Limitações

- Vazões e inclinação da aleta (18°) são hipóteses típicas de 9.000 BTU/h, não medições nem dados da Samsung.
  O resultado do aparelho comum depende bastante delas.
- Os microfuros são uma entrada de ar uniforme no painel, não furos individuais.
- Sem umidade, radiação, cortina ou inércia térmica dos móveis; o quarto esfria mais rápido que um real.
- Não houve estudo de independência de malha nem validação experimental.

`out/windfree_cfd.mp4` é a versão anterior, em uma sala com sofá; o código dela está no commit `7118422`.
