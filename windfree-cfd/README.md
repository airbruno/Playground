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

## Onde pôr o ventilador de chão (apartamento inteiro)

Vídeo: `out/ventilador_apto.mp4`. Resposta: no dormitório, a 1,2 m da janela, alinhado com a folha aberta,
inclinado cerca de 45° para cima e soprando para fora, só enquanto a rua estiver mais fresca que a sala.

```sh
make ventilador-sim   # 15 posições + sem ventilador, e casos do vídeo em malha fina (cerca de 1h40)
make ventilador       # balanço de 24 h e vídeo (cerca de 1 min)
python3 sensibilidade.py build/v1
```

| Média da sala (24 h / 21h às 7h) | Sem ventilador | Varanda, para a sala | Dormitório, para fora |
|---|---|---|---|
| Malha de 10 cm, sem vento | 25,7 / 23,8 °C | 24,6 / 22,9 °C | 24,7 / 22,6 °C |
| Malha de 8 cm, sem vento | 26,0 / 24,2 °C | 24,7 / 23,1 °C | 24,8 / 22,7 °C |
| Vento de +0,5 Pa | 25,5 / 23,6 °C | 24,6 / 22,9 °C | 24,6 / 22,5 °C |
| Vento de −0,5 Pa | 26,0 / 24,2 °C | 24,8 / 23,2 °C | 24,8 / 22,7 °C |

- O CFD (`src/apto.cpp`) dá a vazão de ar externo e a troca com as paredes de cada posição;
  `balanco.py` usa esses valores em um balanço de 24 h com o clima horário de `dados/`.
- Em 24 h as duas melhores posições empatam; a ordem muda com a hipótese de convecção nas paredes.
- Hipóteses: ventilador de 40 cm, 5 m/s e 70 W; portas internas abertas; uma folha aberta por janela;
  banheiros fechados; ar-condicionado desligado. Massa térmica, sol e ganhos internos são estimados.
- A orientação do prédio é desconhecida. O clima vem de um ponto de grade do Open-Meteo, não de uma estação local.
- Sem validação experimental.

### Menor temperatura na suíte

Melhor posição: porta da suíte fechada, janelas do quarto e do closet abertas, ventilador em um banco (centro a 1,1 m do chão),
a 0,8 m da janela do quarto, inclinado cerca de 35° para cima e soprando para fora.
Média do quarto até 1,8 m, paredes a 27 °C e rua a 21,5 °C, com cama e duas pessoas (110 W):

| | Malha 10 cm | Malha 8 cm | Vento +0,5 Pa | Vento −0,5 Pa |
|---|---|---|---|---|
| Janela do quarto, para fora, porta fechada | 22,5 °C | 22,6 °C | 22,5 °C | 22,5 °C |
| Closet, para fora, porta fechada | 22,6 °C | 23,1 °C | 22,6 °C | 22,7 °C |
| Fundo da sala, para a varanda, porta aberta | 23,1 °C | 23,3 °C | 23,2 °C | 22,7 °C |
| Sem ventilador, porta fechada | 24,5 °C | 24,4 °C | 23,3 °C | 23,5 °C |

Casos em `casos_suite.txt`, `casos_suite_fora.txt` e `casos_suite_conf.txt`; rode com `SUITE=aberta` ou `SUITE=fechada` antes de `bash varredura.sh`.
