#!/usr/bin/env bash
# Gera out/raio_terra.mp4 (1080x1920, 60 qps, 58 s), narrado. Usa o motor e o montador de ../ar-condicionado.
set -euo pipefail; cd "$(dirname "$0")"; mkdir -p build out
ffmpeg -v error -y -i voz/raio.mp3 -af "adelay=300:all=1,apad=whole_dur=58" -t 58 -ar 44100 -ac 1 build/voz.wav
FONTE="$PWD/src/raio.cpp" ../ar-condicionado/gerar.sh raio_terra 58 "" "$PWD/build/voz.wav"; mv ../ar-condicionado/out/raio_terra.mp4 out/
