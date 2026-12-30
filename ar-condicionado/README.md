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
