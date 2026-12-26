# make: compila e gera out/lutero_caetano.mp4
CXX      ?= g++
CXXFLAGS ?= -std=c++20 -O3 -march=native -fopenmp -Wall -Wno-misleading-indentation
FONTS    ?= /usr/share/fonts/opentype/inter

video: build/video
	@mkdir -p out
	bash -o pipefail -c './build/video $(FONTS) | ffmpeg -y -v warning -f rawvideo -pix_fmt rgb24 -s 1920x1080 -r 30 -i - \
	  -vf scale=out_color_matrix=bt709:out_range=tv -c:v libx264 -preset medium -crf 20 -pix_fmt yuv420p \
	  -colorspace bt709 -color_primaries bt709 -color_trc bt709 -movflags +faststart out/lutero_caetano.mp4'

build/video: src/main.cpp src/draw.hpp
	@mkdir -p build
	$(CXX) $(CXXFLAGS) $< -o $@ $$(pkg-config --cflags --libs freetype2)

.PHONY: video
