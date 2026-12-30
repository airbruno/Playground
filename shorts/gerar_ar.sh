#!/usr/bin/env bash
# Gera um dos dois Shorts do ar-condicionado. Uso: ./gerar_ar.sh 1|2 (rode antes: python ar.py 1|2)
set -euo pipefail; cd "$(dirname "$0")"; S=$PWD; p=$1; n=ar_parte${p}; mkdir -p out
PARTE=$p ../ar-condicionado/gerar.sh "$n" "$(cat build/ar$p.dur)" "$S/build/ar$p.tempos" "$S/build/ar$p.wav"; mv "../ar-condicionado/out/$n.mp4" out/
