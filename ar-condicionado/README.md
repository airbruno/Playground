# Qual ar-condicionado comprar?

Vídeo vertical (1080x1920, 60 qps) no estilo 3D com acabamento de pixel art: motor (convencional, inverter, dual
inverter) e formato (janela, portátil, split, multi-split, cassete), com a situação em que cada um vale a pena.

```sh
./gerar.sh                                   # out/ar_condicionado.mp4, sem narração (1min40)
pip install piper-tts numpy
python narrar.py pt_BR-cadu-medium.onnx      # voz livre do Piper, offline
./gerar.sh ar_condicionado_narrado $(cat build/duracao.txt) build/tempos.txt build/narracao.wav
```

A variável `PARTE=1` ou `2` gera só o motor ou só o formato; os Shorts prontos estão em `../shorts`.

O roteiro fica em `src/main.cpp` (`INI`, `RS`, `PG`, `TB`) e as falas em `narrar.py`, que estica cada trecho para caber.

- 66 e 42 kWh/mês: médias de modelos de 12.000 BTU publicadas pelo Canaltech com base na etiqueta do Inmetro (65,5 e 41,7).
- O gráfico de temperatura é um modelo simples, só para ilustrar o comportamento de cada motor.
- Menor vibração do dual inverter é informação do fabricante (LG), sem teste independente encontrado.

## Shorts de verão (36 s cada, em loop)

```sh
./gerar_verao.sh 3   # out/verao_conta.mp4: quanto custa dormir com o ar ligado
./gerar_verao.sh 1   # out/verao_ventilador.mp4: ventilador soprando para fora, à noite
./gerar_verao.sh 2   # out/verao_dezessete.mp4: pôr no 17 gela mais rápido?
```

Código em `src/verao.cpp`, com as peças de `src/pecas.hpp`. As falas (`voz/verao_*.mp3`) são da ElevenLabs, voz "Davi Menegon";
os tempos das cenas seguem o áudio, então trocar uma fala exige ajustar os tempos.

- **Conta:** 65,5 e 41,7 kWh/mês (Canaltech) divididos por 2.080 h/ano, base da etiqueta do Inmetro, dão 0,38 e 0,24 kWh por hora.
  Com 8 h por noite, 30 noites e R$ 1 por kWh: R$ 91 e R$ 58 por mês. Supor que a média do Canaltech usa essa base é uma hipótese.
- **Ventilador:** 23,8 e 22,6 °C são a média da sala das 21h às 7h na simulação de `../windfree-cfd`, de um apartamento só.
- **Dezessete:** as curvas de temperatura e as barras de gasto são ilustrativas, sem unidade.
