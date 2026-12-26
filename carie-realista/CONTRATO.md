# O que é a cárie? Versão realista: contrato entre as partes

Vídeo vertical 9:16, 30 s, 30 q/s, `t` global em segundos (`uT`). OpenGL 4.5 por software (llvmpipe, 4 núcleos).
Meta: parecer filmagem macro de clínica ou documentário médico. Nada de aparência de desenho, plástico ou brinquedo.

## Motor (não editar; peça mudança ao coordenador)
- `shaders/comum.glsl`: tipos, ruído, SDF, `Mat`, `Luz`, `luzPara`.
- `shaders/marcha.glsl`: `intersecta`, `livre` e `normalSdf` a partir de `vec2 mapa(vec3)` e `bool opaco(int)`.
- `shaders/integrador.glsl`: caminhos com luz de área, GGX, saliva, difusão sob a superfície e refração.
- `src/motor.hpp`, `teste.sh`. Exemplo completo de cena: `shaders/teste.frag`.

Cena = `shaders/<cena>.frag`. Dados opcionais: `dados/<cena>.bufN.bin` (SSBO N) e `dados/<cena>.texN.ppm` (sampler2D binding 8+N).
Teste: `./teste.sh <cena> <t> build/<cena>_x.png [larg alt amostras]` (padrão 360x640, 16 amostras, 1 thread). Veja o PNG com Read.

## Orçamento
No máximo 1,3 s por amostra em 540x960 com NT=1 (o vídeo tem 900 quadros). Final: 720x1280, 8 a 12 amostras.
Use caixas envolventes, LOD e detalhe fino só na normal. Um render por vez, com 1 thread: três agentes dividem a máquina.

## Linha do tempo
| t (s) | cena | conteúdo |
|---|---|---|
| 0 a 2,7 | boca | Boca humana aberta em close; sonda e espelho de dentista mostram uma cárie escura num molar inferior; câmera aproxima |
| 2,7 a 4,6 | boca | Antes do buraco: o tempo volta, a cárie encolhe até o dente ficar sadio; câmera mergulha no molar |
| 4,6 a 9,1 | bacterias | Macro do esmalte com saliva: colônia cresce; cristais de açúcar caem a partir de 5,5 e dissolvem; de 6,8 em diante o ácido ataca |
| 9,1 a 13,1 | dente | Molar em corte, na gengiva e no osso: mancha branca, esmalte dissolve de 9,8 a 12,6 |
| 13,1 a 17,1 | dente | Cavidade cresce na dentina (13,4 a 16,6), mais larga por baixo do esmalte |
| 17,1 a 22,8 | dente | Dor: polpa inflama e pulsa (2,4 Hz), sinal corre pelos nervos; de 20,6 a 22,6 o dente fica translúcido e mostra polpa e cárie |
| 22,8 a 27,4 | dente | Broca limpa (23,4 a 24,9), resina preenche (25,4 a 26,5), luz azul cura (26,7 a 27,4) |
| 27,4 a 30 | boca | Molar restaurado, boca saudável; a câmera recua |

## Âncoras (`ancora(int i)`; w = 1 quando visível)
- boca: 0 cárie/molar.
- bacterias: 0 bactéria bem visível, 1 cristal de açúcar, 2 ácido na superfície.
- dente: 0 esmalte, 1 dentina, 2 nervo/polpa, 3 cárie, 4 broca, 5 resina, 6 ponta da luz.

## Composição
Título nos 18% de cima e legendas entre 74% e 84% da altura: sem detalhe essencial ali. Assunto principal entre 22% e 72%.
Luz: softbox principal grande e quente, preenchimento fraco, contraluz fria para recortar; fundo escuro e desfocado; pouca profundidade de campo. Calibre para exposição 1.
Continuidade: esmalte marfim levemente translúcido, gengiva coral úmida, cárie marrom a preta irregular, fundo escuro azul-esverdeado.
Não use rosto, foto ou escaneamento de pessoa real. Cada agente edita só os próprios arquivos e não faz commit.
