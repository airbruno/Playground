# Apartamento inteiro: onde pôr o ventilador de chão (incluído pelo Makefile)
# make ventilador-sim   varredura (~1 h) e casos do vídeo em malha fina (~40 min)
# make ventilador       balanço de 24 h e out/ventilador_apto.mp4
CASO = dorm_janela_p_fora

build/apto: src/apto.cpp src/apto.hpp src/core.hpp
	@mkdir -p build
	$(CXX) $(CXXFLAGS) $< -o $@

build/render_apto: src/render_apto.cpp src/apto.hpp src/draw.hpp
	@mkdir -p build
	$(CXX) $(CXXFLAGS) $< -o $@ $$(pkg-config --cflags --libs freetype2)

ventilador-sim: build/apto
	bash varredura.sh build/v1 300 0.1 27 21.5 0
	T0=27 JOBS=3 bash varredura.sh build/fino 300 0.08 27 21.5 0 casos_vento.txt

ventilador: build/render_apto
	@mkdir -p out
	python3 balanco.py build/v1 27 21.5 build/rank.txt $(CASO)
	bash -o pipefail -c './build/render_apto build/fino/sem_ventilador.bin build/fino/$(CASO).bin build/rank.txt dados/textos.txt $(FONTS) | \
	ffmpeg -y -v warning -f rawvideo -pix_fmt rgb24 -s 1920x1080 -r 30 -i - \
	  -vf scale=out_color_matrix=bt709:out_range=tv -c:v libx264 -preset medium -crf 23 -pix_fmt yuv420p \
	  -colorspace bt709 -color_primaries bt709 -color_trc bt709 -movflags +faststart out/ventilador_apto.mp4'

.PHONY: ventilador ventilador-sim
