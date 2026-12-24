# make            compila, simula (demorado) e gera out/windfree_cfd.mp4
# make video      só renderiza de novo, com os dados já simulados em build/
CXX      ?= g++
CXXFLAGS ?= -O3 -march=native -ffast-math -fopenmp -Wall -Wno-misleading-indentation
FONTS    ?= /usr/share/fonts/opentype/inter
DUR      ?= 480
DX       ?= 0.04
VIDEO     = out/windfree_cfd.mp4

all: build/.sim video

build/solver: src/solver.cpp src/scene.hpp
	@mkdir -p build
	$(CXX) $(CXXFLAGS) $< -o $@

build/render: src/render.cpp src/scene.hpp
	@mkdir -p build
	$(CXX) $(CXXFLAGS) $< -o $@ $$(pkg-config --cflags --libs freetype2)

build/.sim: build/solver
	./build/solver build/comum.bin build/windfree.bin $(DUR) $(DX)
	@touch $@

video: build/render
	@mkdir -p out
	bash -o pipefail -c './build/render build/comum.bin build/windfree.bin $(FONTS) | \
	ffmpeg -y -v warning -f rawvideo -pix_fmt rgb24 -s 1920x1080 -r 30 -i - \
	  -vf scale=out_color_matrix=bt709:out_range=tv -c:v libx264 -preset slow -crf 23 -pix_fmt yuv420p \
	  -colorspace bt709 -color_primaries bt709 -color_trc bt709 -movflags +faststart $(VIDEO)'

.NOTPARALLEL:
.PHONY: all video
