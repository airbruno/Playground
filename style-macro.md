# Guia de estilo macro: anatomia brilhante em close, com legenda palavra a palavra

Referência para vídeos curtos de saúde narrados, em 3D realista e lustroso. É separado do `style.md` (pixel art 2D) e do `style-hd.md` (pixel art 3D).

**Fonte:** gravação de tela de 19,4 s (592×1280, 120 qps) de um reel sobre casca de pipoca presa na gengiva. O reel aparece uma vez inteiro e começa a repetir no fim. A publicação traz o rótulo "AI content".

**Como ler os valores:** **[medido]** tirado dos quadros ou do som; **[observado]** visto, sem medição exata; **[inferido]** deduzido; **[sugerido]** decisão minha.

---

## 1. Essência em uma frase

> Um problema banal do corpo, visto em macro como se fosse foto de produto: superfícies úmidas e saturadas, fundo verde-petróleo liso, uma frase curta por plano e um corte a cada 2 segundos.

Seis traços que não podem faltar:

1. **Macro com pouca profundidade de campo**: um dente ocupa a tela; o resto da fileira derrete no desfoque.
2. **Brilho molhado**: reflexos brancos, largos e de borda irregular na gengiva, no dente e no objeto.
3. **Fundo único verde-petróleo**, sem cenário.
4. **Três cores de assunto**: rosa da gengiva, marfim do dente, âmbar do intruso. Vermelho escuro só quando inflama.
5. **Legenda gigante no terço inferior**, de 1 a 3 palavras, branca, com a palavra-chave em amarelo.
6. **Alternância fora e dentro**: close externo, corte anatômico, close externo.

---

## 2. Formato

| Item | Valor | Origem |
|---|---|---|
| Proporção | 9:16 | [inferido] |
| Duração | ~19 s, com emenda no início | [medido] |
| Planos | 8 cortes secos em 19 s; de 0,8 a 3,5 s, média de 2,3 s | [medido] |
| Saída | 1080×1920, 30 qps | [sugerido] |

**Área segura:** ícones do aplicativo cobrem a coluna direita (últimos 12%) entre 48% e 88% da altura, e o perfil cobre os 20% de baixo. O assunto fica entre 15% e 65% da altura.

---

## 3. Imagem

- **Modelo:** formas anatômicas simplificadas e limpas, volumes cheios, cantos arredondados. Lembra maquete de consultório, não foto clínica.
- **Dente:** marfim quase branco, estrias verticais suaves, borda levemente translúcida.
- **Gengiva:** rosa liso e inchado, com microtextura visível só dentro dos reflexos. Forma uma gola em volta do dente.
- **Corte anatômico:** gengiva em seção rosa com pontinhos brilhantes, osso creme poroso, raiz bege mais escura que a coroa, fresta escura entre dente e gengiva.
- **Intruso:** translúcido, âmbar a marrom queimado, bordas finas e rasgadas. É o objeto mais detalhado da cena.
- **Ferramenta:** uma por vez, entra em diagonal pelo canto superior direito e toca o ponto exato do problema.
- **Luz:** softbox grande de cima e da esquerda, preenchimento alto, sombras macias. Nada de preto puro fora das frestas.
- **Sem sangue, sem rosto, sem sujeira.** O desconforto vem do inchaço e da cor.

---

## 4. Cor

A gravação está escurecida: o branco da legenda aparece em 204 de 255. "Sugerido" multiplica o valor medido por 1,25 e ajusta a olho; é uma **estimativa** do original.

| Papel | Medido | Sugerido |
|---|---|---|
| Fundo, plano externo | `#4d7871` | `#5f9a90` |
| Fundo, corte anatômico | `#3c736a` | `#4b9385` |
| Dente, luz | `#afaba8` | `#efe9e4` |
| Dente, base | `#a9a3a0` | `#dcd3cc` |
| Raiz | `#847462` | `#c4a987` |
| Osso | `#837a6a` | `#d9cfb8` |
| Gengiva, base | `#884146` | `#cf6672` |
| Gengiva, sombra | `#76363e` | `#a8434f` |
| Gengiva inflamada | `#740d1f` | `#b3122c` |
| Inflamada, sombra | `#5b0013` | `#720017` |
| Âmbar do intruso | `#68331a` | `#a35a1e` |
| Legenda, branco | `#cccacc` | `#ffffff` |
| Legenda, amarelo | `#b99324` | `#f2c230` |

**Regras**
- Rosa e verde são opostos: é o contraste que faz o assunto saltar. Não usar verde em nada que não seja fundo ou germe.
- A saturação da gengiva conta a história: rosa claro (sadia), rosa forte (irritada), carmim (inflamada).
- Todos os brilhos são brancos, nunca coloridos.

---

## 5. Legenda

| Item | Valor | Origem |
|---|---|---|
| Fonte | sem serifa extra pesada e larga, caixa alta (família da Arial Black) | [observado] |
| Altura da maiúscula | 4,7% da largura do vídeo (~51 px em 1080) | [medido] |
| Posição | centralizada, perto de 70% da altura da gravação | [medido] |
| Contorno | preto grosso, ~1/6 da altura da letra, com sombra curta para baixo e direita | [observado] |
| Conteúdo | 1 a 3 palavras por vez; 27 blocos em 19 s | [medido] |
| Duração | 0,3 a 0,8 s, trocada junto com a fala | [medido] |
| Entrada | surge a ~92% do tamanho e chega a 100% em 1 ou 2 quadros | [medido] |
| Destaque | amarelo em 1 bloco a cada 3: perigo, lugar, ação ou profissional | [medido] |

- Uma linha só. Sem caixa, sem título, sem etiqueta apontando peça.
- A legenda some nas pausas da fala.
- Pontuação faz parte do ritmo: `DON'T DIG!`, `THEN…`.

---

## 6. Câmera e movimento

- **Corte seco** entre planos; nada de fusão ou efeito de transição.
- **Dentro do plano**, aproximação lenta e contínua (~5% por segundo).
- **Um empurrão rápido** de ~0,4 s no momento do aviso (12,0 a 12,4 s): do plano aberto ao close na mesma tomada.
- Três enquadramentos que se repetem, para o espectador nunca se perder:
  - **A. Fileira em diagonal**, dentes fugindo para o alto à esquerda, muito fundo visível.
  - **B. Close extremo** da gola da gengiva, quase sem fundo.
  - **C. Corte anatômico** de frente, dente e raiz inteiros ou só a fresta.
- **Uma ação por plano**, visível em menos de 1 s: escorrega, incha, espeta, puxa.
- Deformação macia: a gengiva cede ao toque e volta.
- O primeiro quadro já mostra o problema, sem tela de título.

---

## 7. Roteiro

Beats do original [medido, ±0,1 s]:

| Tempo | Plano | Beat |
|---|---|---|
| 0–2,6 | A, B | **Gancho**: coisa banal faz algo inesperado |
| 2,6–6,1 | C | **Por dentro**: por onde ela passa |
| 6,1–8,7 | C perto | **Reação**: o corpo incha em volta |
| 8,7–11,5 | B | **Consequência**: o nome do risco, em amarelo |
| 11,5–14,6 | A → B | **Erro comum**: o que não fazer, em tom de ordem |
| 14,6–16,6 | A | **Solução caseira** |
| 16,6–17,9 | B | **Limite**: quando procurar o profissional |
| 17,9–19,4 | A | **Emenda**: tudo limpo, "então…", e a causa volta a cair |

- Frases de 3 a 9 palavras, segunda pessoa, verbos concretos.
- ~3,3 palavras por segundo [medido].
- A última frase fica incompleta e se completa na primeira: o vídeo vira ciclo.
- Aviso de saúde sempre com saída: o que fazer em casa e quando ir ao profissional.

---

## 8. Som

- Narração do início ao fim, próxima e enérgica; pausas de 0,2 a 0,6 s nos cortes. [medido]
- −14 LUFS, com pouca variação (LRA 1,7). [medido]
- Pancadas curtas de ruído em ~0, 0,8, 3,1, 3,8, 14,3, 15,6 e 18,2 s, junto das ações: estalo, escorregão, puxão. [medido no espectro; o tipo de efeito é inferido]
- Não identifiquei trilha musical. Se usar, manter quase inaudível. [sugerido]

---

## 9. Fazer e evitar

| Fazer | Evitar |
|---|---|
| Um assunto enorme na tela | cenário, mesa, rosto |
| Brilho largo e branco | pele fosca, realismo sujo |
| Fundo de uma cor só | degradê escuro de documentário |
| Legenda curta e sincronizada | parágrafo, etiqueta com seta |
| Corte seco a cada ~2 s | fusão, plano de 5 s parado |
| Mostrar a saída | assustar e parar |
| Objetos e textos próprios | copiar cenas, nome ou marca do perfil |

---

## 10. Ficha para um vídeo novo

```
Gancho (coisa banal + ação inesperada):
Intruso: material, cor âmbar, detalhe:
Por dentro (corte C): caminho que ele faz:
Reação do corpo, da cor sadia à inflamada:
Risco em amarelo:
Erro comum ou espera perigosa:
Solução e quando ir ao profissional:
Frase incompleta que emenda no gancho:
Blocos de legenda (1 a 3 palavras; * = amarelo):
```
