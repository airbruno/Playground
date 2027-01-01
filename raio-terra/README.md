# Como mediram o raio da Terra pela primeira vez?

Short vertical (1080x1920, 60 qps, 58 s, em loop) no estilo 3D com acabamento de pixel art, narrado. Resultado: `out/raio_terra.mp4`.

```sh
./gerar.sh   # usa o motor e o montador de ../ar-condicionado
```

## O cálculo de Eratóstenes (cerca de 240 a.C.)

1. Em Siena (hoje Assuã), ao meio-dia do solstício de junho, o Sol iluminava o fundo de um poço: ângulo zero.
2. Na mesma hora, em Alexandria, uma haste fazia sombra com ângulo de 1/50 de volta, 7,2° em unidades de hoje. É o mesmo ângulo que separa as duas cidades no centro da Terra.
3. Distância entre as cidades: 5.000 estádios. Volta da Terra: 5.000 x 50 = 250.000 estádios.
4. Raio: 250.000 / (2 x pi) = 39.789 estádios.

## O que é incerto

- O tamanho do estádio é debatido. Com 157,5 m, o raio dá 6.267 km; com 185 m, 7.361 km. O raio médio atual é 6.371 km.
- O relato é o de Cleomedes, com 250.000 estádios. Outros autores antigos citam 252.000.
- Houve estimativas anteriores (Aristóteles cita 400.000 estádios), mas não se sabe como foram feitas. Por isso o vídeo diz "a primeira
  medição com método conhecido".
- As fontes antigas falam da volta da Terra. O passo até o raio é a mesma conta, feita aqui.

- Simplificações do método: Siena fica a uns 0,4° do trópico daquela época (o Sol passava quase a pino) e 3° a leste de Alexandria, não no
  mesmo meridiano. Calculado para 240 a.C., o Sol em Alexandria ficava a 7,5° da vertical, perto dos 7,2° do relato.
- Há propostas de estádio fora da faixa do vídeo, de 160 a 210 m ([Wikipedia](https://en.wikipedia.org/wiki/Eratosthenes)); 185 m é o ático.

A haste, a sombra, a curva do chão e a fatia do disco usam o ângulo verdadeiro de 7,2°. A figura de Eratóstenes é simbólica, sem rosto.
A voz (`voz/raio.mp3`) é "Davi Menegon", da ElevenLabs; os tempos das cenas seguem o áudio.
