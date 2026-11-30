# Exportação experimental de texturas para PICA200

`tools/export_r4m_textures_pica.py` lê as variantes RGBA8 PNG geradas por
`tools/extract_r4m_textures.py` e exporta blobs binários destinados a testes
com `GPU_TEXCOLOR_RGBA8` no Citro3D.

## Executar

```powershell
py -3 tools/export_r4m_textures_pica.py --manifest build/Ben10_Repository_Assets/r4m_textures/textures_manifest.json --out build/Ben10_Repository_Assets/pica_textures
```

A saída inclui `*.pica_rgba8.bin` e `pica_textures_manifest.json`.
O manifesto registra dimensões de origem, dimensões de GPU (preenchidas até a
próxima potência de dois, com mínimo de 8), escala UV, tamanho e SHA-256.

## Hipótese de layout

A implementação organiza a imagem em tiles 8x8, percorre tiles em ordem de
linhas e pixels dentro de cada tile em ordem Morton (Z-order). Áreas adicionadas
pelo padding ficam transparentes. O conversor valida PNG RGBA8 não interlaçado,
CRC dos chunks, filtros PNG 0 a 4 e dimensões contra o manifesto.

**Ainda não está comprovado** que essa ordem de tiles, a ordem Morton, a ordem
dos canais RGBA e a interpretação do padding correspondam exatamente ao
Citro3D/PICA200 desta build. Os testes atuais verificam decodificação PNG,
permutação Morton, posicionamento e padding, não a leitura pelo hardware.
Antes de ligar texturas ao renderizador, é necessário carregar uma textura
conhecida no 3DS/Azahar e comparar orientação, canais, transparência e UVs.

A validade estrutural das PNGs também não confirma que a paleta CLUT, o nibble
T4 ou o swizzle PSP tenham sido interpretados corretamente na extração original.
