#!/usr/bin/env bash
# Gera out/<nome>.mp4 (1080x1920, 60 qps). Uso: ./gerar.sh [nome] [duracao] [tempos.txt] [narracao.wav]
set -euo pipefail; cd "$(dirname "$0")"; n=${1:-ar_condicionado}; d=${2:-100}; mkdir -p build out; b=build/$n
[ -n "${3:-}" ] && export TEMPOS=$3
g++ -std=c++20 -O3 -march=native -ffast-math -pthread -DDURACAO="$d" ${CPPEXTRA:-} "${FONTE:-src/main.cpp}" -o "$b"
"$b" "$b.wav" 0 0 1
ganho=$(ffmpeg -hide_banner -nostats -i "$b.wav" -af ebur128 -f null - 2>&1 | awk '/I:/{v=$2} END{printf "%.2f", -14-v}')
if [ -n "${4:-}" ]; then voz=(-i "$4"); mix="[1:a]volume=${ganho}dB,volume=-11dB,aformat=channel_layouts=stereo[m];[2:a]aresample=44100,aformat=channel_layouts=stereo,asplit[v][k];[m][k]sidechaincompress=threshold=0.03:ratio=4:attack=60:release=500[mm];[mm][v]amix=inputs=2:normalize=0:duration=first,loudnorm=I=-15:TP=-1.5:LRA=9,aresample=44100[a]"
else voz=(); mix="[1:a]volume=${ganho}dB,aresample=176400,alimiter=limit=0.6:level=false:attack=1:release=60,aresample=44100[a]"; fi
"$b" "$b.tmp.wav" | ffmpeg -v error -y -f rawvideo -pix_fmt rgb24 -s 270x480 -r 60 -i - -i "$b.wav" "${voz[@]}" \
  -filter_complex "[0:v]scale=1080:1920:flags=neighbor:out_color_matrix=bt709:out_range=tv,format=yuv420p[v0];$mix" -map "[v0]" -map "[a]" \
  -c:v libx264 -preset veryfast -crf 17 -colorspace bt709 -color_primaries bt709 -color_trc bt709 -c:a aac -b:a 224k -t "$d" -movflags +faststart "out/$n.mp4"
