#!/usr/bin/env bash
# Refaz o som dos vídeos de cárie com a narração. Uso: ./gerar_carie.sh macro|realista (rode antes: python carie.py ...)
set -euo pipefail; cd "$(dirname "$0")"; S=$PWD; mkdir -p out
if [ "$1" = macro ]; then cd ../carie-realista; LEG="$S/build/carie_macro.leg" VOZ="$S/build/carie_macro.wav" python3 montar_macro.py build/tec_final "$S/out/carie_macro.mp4"
else ffmpeg -v error -y -i ../carie-realista/out/carie_realista.mp4 -i build/carie_realista.wav -filter_complex "[0:a]volume=-9dB,aresample=48000,aformat=channel_layouts=stereo[m];[1:a]aresample=48000,aformat=channel_layouts=stereo,asplit[v][k];[m][k]sidechaincompress=threshold=0.03:ratio=4:attack=60:release=400[mm];[mm][v]amix=inputs=2:normalize=0:duration=first,loudnorm=I=-14:TP=-1.5:LRA=7,aresample=48000[a]" -map 0:v -map "[a]" -c:v copy -c:a aac -b:a 192k -t 30 -movflags +faststart out/carie_realista.mp4; fi
