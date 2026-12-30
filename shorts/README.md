# Shorts narrados

Quatro vídeos verticais (1080x1920) com narração da ElevenLabs, feitos a partir dos vídeos deste repositório.

| Vídeo | Origem | O que mudou |
|---|---|---|
| `out/ar_parte1.mp4` | `ar-condicionado` | parte 1, o motor: abertura, resumo e final próprios |
| `out/ar_parte2.mp4` | `ar-condicionado` | parte 2, o formato: abertura, resumo e final próprios |
| `out/carie_macro.mp4` | `carie-realista` | mesma imagem; voz e tempo das legendas novos |
| `out/carie_realista.mp4` | `carie-realista` | mesma imagem; voz por cima da trilha original |

```sh
pip install faster-whisper numpy pillow
python ar.py 1 && ./gerar_ar.sh 1            # idem com 2
python carie.py macro && ./gerar_carie.sh macro   # precisa dos blocos em carie-realista/build/tec_final
python carie.py realista && ./gerar_carie.sh realista
```

- Voz: "Davi Menegon - Calm & Professional", modelo `eleven_v4`. Os áudios originais estão em `voz/`, então refazer os vídeos não gasta créditos. Mudar uma fala exige gerar o áudio de novo.
- `fatiar.py` corta o áudio em falas. No ar-condicionado, as cenas esticam para caber a fala; na cárie, a imagem é fixa e a fala acelera no máximo 12%.
