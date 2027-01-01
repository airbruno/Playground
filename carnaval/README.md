# Por que o Carnaval muda de data?

Short vertical (1080x1920, 60 qps, 48 s, em loop) no estilo 3D com acabamento de pixel art, narrado. Resultado: `out/carnaval.mp4`.

```sh
./gerar.sh   # usa o motor e o montador de ../ar-condicionado
```

## O cálculo

1. Comece em 21 de março, o equinócio fixado pela Igreja.
2. Ache a primeira lua cheia eclesiástica (de tabela) a partir desse dia. Em 2027: 22 de março.
3. O domingo depois dela é a Páscoa. Em 2027: 28 de março.
4. Volte 47 dias (40 da Quaresma + 6 domingos + 1) até a terça de Carnaval. Em 2027: 9 de fevereiro.

`src/carnaval.cpp` calcula as datas com o algoritmo gregoriano de Meeus/Jones/Butcher (`pascoa`, `carnaval`). A terça sempre cai entre
3 de fevereiro e 9 de março, conferido de 1583 a 7282. De 1950 a 2149, só 2028 tem Carnaval em 29 de fevereiro.

A lua da tabela pode diferir da lua astronômica. A cena das duas luas é ilustrativa. O calendário do vídeo mostra de 31/1 a 3/4 de 2027.

A voz (`voz/carnaval.mp3`) é "Davi Menegon", da ElevenLabs; os tempos das cenas seguem o áudio.
