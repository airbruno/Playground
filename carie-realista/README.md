# O que é a cárie? (versão realista)

Vídeo vertical de 30 s (1080x1920, 30 q/s, legendas em português) que mostra como a cárie surge e como é tratada.
Resultado: `out/carie_realista.mp4`.

- **Imagem:** rastreamento de caminhos em fragment shaders, OpenGL 4.5 sem janela (EGL), com luz de área, saliva, difusão sob a superfície, refração e profundidade de campo. Funciona sem placa de vídeo (Mesa llvmpipe).
- **Cenas:** `shaders/boca.frag` (boca humana), `shaders/bacterias.frag` (colônia, açúcar e ácido), `shaders/dente.frag` (molar em corte, dor e tratamento).
- **Ruído:** Intel Open Image Denoise 2.3.3, baixado na primeira compilação. `SEM_OIDN=1` usa o filtro GLSL próprio.
- **Som:** `som.py`, trilha e efeitos sintetizados.
- **Montagem:** `src/montar.cpp`, com fusões, títulos e etiquetas presas aos pontos 3D.

## Gerar de novo
```
python3 gerar_bacterias.py
python3 -I gerar_boca.py <pasta com a8c42_base.obj e x/targets.npz>
./renderizar.sh 720 1280 9        # retomável; horas em 4 núcleos sem GPU
./montar.sh build/blocos_720_9
./teste.sh dente 19 build/x.png   # um quadro só
```
`base.obj` vem do repositório makehumancommunity/makehuman e `targets.npz` do pacote `makehuman` do PyPI (dados CC0).

## Limites
- A pessoa é fictícia: a pele e os lábios partem da malha CC0 do MakeHuman; dentes, gengiva e língua são procedurais.
- É uma ilustração educativa, não um exame. Tempo e escala foram comprimidos: a cárie real leva meses ou anos, e os cristais de açúcar são muito maiores que uma bactéria.
- O ácido real é incolor; o tom amarelado é um recurso didático.

## Versão macro, roteiro técnico (`out/carie_macro.mp4`)

Causa, diagnóstico e tratamento em 55 s, narrados, no estilo de [`style-macro.md`](../style-macro.md). O conteúdo segue [`roteiro-tecnico.md`](roteiro-tecnico.md), com as fontes.

```
python narrar_macro.py <voz.onnx>                                            # voz, legendas e tempo dos planos
CENAS=macro FPS=24 DIR=build/tec_final BLOCO=10 ./renderizar.sh 648 1152 5     # ~2h30 em 4 núcleos, retomável
python3 montar_macro.py build/tec_final                                      # efeitos, legendas e vídeo final
```

- Cena: `shaders/macro.frag`, 20 planos em `prepara()` e `camera()`. Voz: Piper `pt_BR-cadu-medium`; os instantes das palavras vêm do faster-whisper.
- Rodar a narração de novo muda `shaders/macro_tempos.glsl` e o total de quadros em `renderizar.sh`; os planos precisam ser refeitos.
- Fonte das legendas: Archivo Black (licença OFL, em `fontes/`).
- Simplificações: ácido e placa coloridos, tempos encurtados, e a lavagem do ácido não aparece. Não substitui avaliação de um dentista.
