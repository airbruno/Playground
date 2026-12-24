#!/bin/bash
# Roda todos os casos de casos.txt: varredura.sh <dir_saida> [dur] [dx] [Tw] [To] [vento_Pa] [arquivo_casos]
D=${1:?dir}; mkdir -p "$D"
grep -v '^#' "${7:-casos.txt}" | grep . | OMP_NUM_THREADS=${THREADS:-1} xargs -P ${JOBS:-4} -L1 bash -c \
  'n=$1; shift; ./build/apto "'"$D"'/$n.bin" $n '"${2:-300} ${3:-0.1} ${4:-27} ${5:-21.5} ${6:-0}"' "$@" > "'"$D"'/$n.txt"' _
