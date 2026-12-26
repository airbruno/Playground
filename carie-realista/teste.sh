#!/usr/bin/env bash
# Quadro de teste em PNG: ./teste.sh <cena> <t> <saida.png> [larg=360] [alt=640] [amostras=16]
set -euo pipefail; cd "$(dirname "$0")"; [ build/quadro -nt src/motor.hpp ] || { ./compilar.sh quadro quadro.$$ && mv build/quadro.$$ build/quadro; }
p=$(mktemp build/XXXXXX.ppm); LP_NUM_THREADS=${NT:-1} build/quadro "$1" "$2" "${4:-360}" "${5:-640}" "${6:-16}" "$p"; ffmpeg -v error -y -i "$p" "$3"; mv "$p" build/ultimo.ppm
