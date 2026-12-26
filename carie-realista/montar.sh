#!/usr/bin/env bash
# Montagem final: ./montar.sh <dir_blocos> [saida.mp4]
set -euo pipefail; cd "$(dirname "$0")"; F=${FONTES:-/usr/share/fonts/opentype/inter}
g++ -std=c++20 -O3 src/montar.cpp -o build/montar $(pkg-config --cflags --libs freetype2)
[ -s build/som.wav ] || python3 som.py build/som.wav
build/montar "$1" "$F" | ffmpeg -v error -y -f rawvideo -pix_fmt rgb24 -s 1080x1920 -r 30 -i - -i build/som.wav -vf scale=out_color_matrix=bt709:out_range=tv -c:v libx264 -preset medium -crf 18 -pix_fmt yuv420p \
  -colorspace bt709 -color_primaries bt709 -color_trc bt709 -c:a aac -b:a 224k -shortest -movflags +faststart "${2:-out/carie_realista.mp4}"
