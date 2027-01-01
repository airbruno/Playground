#!/usr/bin/env bash
# Gera out/carnaval.mp4 (1080x1920, 60 qps, 48 s), narrado. Usa o motor e o montador de ../ar-condicionado.
set -euo pipefail; cd "$(dirname "$0")"; mkdir -p build out
ffmpeg -v error -y -i voz/carnaval.mp3 -af "adelay=300:all=1,apad=whole_dur=48" -t 48 -ar 44100 -ac 1 build/voz.wav
FONTE="$PWD/src/carnaval.cpp" ../ar-condicionado/gerar.sh carnaval 48 "" "$PWD/build/voz.wav"; mv ../ar-condicionado/out/carnaval.mp4 out/
