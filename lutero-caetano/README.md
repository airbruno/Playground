# Fé e obras: Lutero e Caetano

Animação de 1min44 (1080p, legendas em português, sem áudio) sobre o debate da justificação.
`make` compila (g++, FreeType, ffmpeg, fonte Inter) e gera `out/lutero_caetano.mp4` em cerca de 2 min.
`./build/video <pasta_da_fonte> <quadro>` escreve um só quadro em rgb24.

O texto resume argumentos, não cita literalmente. A árvore é imagem de Lutero (1520). Caetano fala de cabeça e
membros (1532); a videira aparece no Concílio de Trento (sessão VI, cap. 16, 1547).

## Versão narrada

`out/lutero_caetano_narrado.mp4` (1min50) usa a voz `pt_BR-cadu-medium` do Piper, que roda offline, sem conta nem chave.
O modelo foi treinado com dados CC0 e está em `rhasspy/piper-voices`, no Hugging Face (`.onnx` e `.onnx.json`).

```sh
pip install piper-tts numpy
make narrado VOZ=/caminho/pt_BR-cadu-medium.onnx
```

`narrar.py` lê as legendas do próprio programa, gera a fala e ajusta o tempo de cada cena a ela.
