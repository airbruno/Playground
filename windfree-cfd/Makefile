# make            compila, simula (demorado) e gera out/suite_cfd.mp4
# make video      só renderiza de novo, com os dados já simulados em build/
CXX      ?= g++
CXXFLAGS ?= -std=c++20 -O3 -march=native -ffast-math -fno-finite-math-only -fopenmp -Wall -Wno-misleading-indentation
FONTS    ?= /usr/share/fonts/opentype/inter
DUR      ?= 360
DX       ?= 0.04
VIDEO     = out/suite_cfd.mp4

all: build/.sim video

build/solver: src/solver.cpp src/scene.hpp src/core.hpp
	@mkdir -p build
	$(CXX) $(CXXFLAGS) $< -o $@

build/render: src/render.cpp src/scene.hpp src/draw.hpp
	@mkdir -p build
	$(CXX) $(CXXFLAGS) $< -o $@ $$(pkg-config --cflags --libs freetype2)

build/.sim: build/solver
	./build/solver build/suite_comum.bin build/suite_windfree.bin $(DUR) $(DX)
	@touch $@

video: build/render
	@mkdir -p out
	bash -o pipefail -c './build/render build/suite_comum.bin build/suite_windfree.bin $(FONTS) | \
	ffmpeg -y -v warning -f rawvideo -pix_fmt rgb24 -s 1920x1080 -r 30 -i - \
	  -vf scale=out_color_matrix=bt709:out_range=tv -c:v libx264 -preset slow -crf 23 -pix_fmt yuv420p \
	  -colorspace bt709 -color_primaries bt709 -color_trc bt709 -movflags +faststart $(VIDEO)'

include ventilador.mk

.NOTPARALLEL:
.PHONY: all video
