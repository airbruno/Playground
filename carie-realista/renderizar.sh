#!/usr/bin/env bash
# Render em blocos, retomável: ./renderizar.sh [larg=720] [alt=1280] [amostras=10]. Blocos prontos não são refeitos.
# A cena "macro" é a versão no estilo style-macro.md. CENAS="dente boca" limita as cenas; DIR=pasta muda o destino; JOBS e BLOCO mudam a divisão.
set -euo pipefail; cd "$(dirname "$0")"; export L=${1:-720} A=${2:-1280} S=${3:-10} D=${DIR:-build/blocos_${1:-720}_${3:-10}}; mkdir -p "$D"
./compilar.sh render
bloco(){ f=$D/$1_$(printf %04d "$2"); [ -s "$f.mkv" ] && return 0; LP_NUM_THREADS=1 build/render "$1" "$2" "$3" "$L" "$A" "$S" "$f.anc" | ffmpeg -v error -y -f rawvideo -pix_fmt rgb24 -s "${L}x$A" -r ${FPS:-30} -i - -c:v libx264rgb -preset veryfast -crf 6 -threads 1 "$f.parcial.mkv" && mv "$f.parcial.mkv" "$f.mkv" && echo "$(date +%T) $f"; }; export -f bloco
# cena, primeiro e último quadro; 8 quadros a mais no fim de cada cena para a fusão
{ while read -r c a b; do [[ -z ${CENAS:-} && $c != macro || " ${CENAS:-} " == *" $c "* ]] || continue; for ((q=a;q<b;q+=${BLOCO:-12})); do e=$((q+${BLOCO:-12})); echo "$c $q $((e<b?e:b))"; done; done <<X
boca 0 146
bacterias 138 281
dente 273 830
boca 822 900
macro 0 1270
X
} | xargs -P "${JOBS:-4}" -L1 bash -c 'set -o pipefail; bloco "$@"' _
