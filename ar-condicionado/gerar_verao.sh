#!/usr/bin/env bash
# Gera um Short de verão narrado. Uso: ./gerar_verao.sh 1|2|3 -> out/verao_{ventilador,dezessete,conta}.mp4
set -euo pipefail; cd "$(dirname "$0")"; v=$1; n=(x ventilador dezessete conta); n=${n[$v]}; mkdir -p build out
ffmpeg -v error -y -i "voz/verao_$n.mp3" -af "adelay=300:all=1,apad=whole_dur=36" -t 36 -ar 44100 -ac 1 "build/voz_$n.wav"
FONTE=src/verao.cpp CPPEXTRA="-DVIDEO=$v" ./gerar.sh "verao_$n" 36 "" "build/voz_$n.wav"
