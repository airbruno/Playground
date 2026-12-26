#!/usr/bin/env bash
# Compila src/<nome>.cpp em build/<nome>. Baixa o Open Image Denoise (Apache 2.0) na 1ª vez; SEM_OIDN=1 usa o filtro próprio em GLSL.
set -euo pipefail; cd "$(dirname "$0")"; O=build/oidn; X=()
if [ -z "${SEM_OIDN:-}" ]; then
  [ -d $O/lib ] || { mkdir -p $O; curl -sfL https://github.com/RenderKit/oidn/releases/download/v2.3.3/oidn-2.3.3.x86_64.linux.tar.gz | tar xz -C $O --strip-components=1; }
  X=(-DCOM_OIDN -I$O/include -L$O/lib "-Wl,-rpath,$PWD/$O/lib" -lOpenImageDenoise)
fi
g++ -std=c++20 -O2 "src/$1.cpp" -o "build/${2:-$1}" "${X[@]}" -lEGL -lGL
