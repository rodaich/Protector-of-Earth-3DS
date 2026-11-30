# Validação das texturas R4M

O extrator `tools/extract_r4m_textures.py` preserva os índices e paletas CLUT4/CLUT8 e exporta variantes PNG para inspeção. Como a ordem dos nibbles CLUT4 e o modo de swizzle ainda são hipóteses pendentes de comparação visual, não se deve escolher uma variante como definitiva sem referência do jogo.

O validador `tools/validate_r4m_texture_assets.py` verifica:

- assinatura e sequência básica dos chunks PNG;
- CRC de cada chunk;
- IHDR em RGBA de 8 bits, sem entrelaçamento;
- descompressão completa e tamanho esperado das linhas;
- filtros PNG válidos;
- existência e segurança dos nomes de arquivo listados no manifesto;
- correspondência entre dimensões PNG e dimensões do registro R4M.

Uso:

```sh
python3 tools/validate_r4m_texture_assets.py caminho/para/textures_manifest.json
```

A reconstrução automática do repositório executa essa validação e registra a quantidade de variantes verificadas em `repository-assets-report.json`.

**Limite importante:** PNG estruturalmente válido não significa textura semanticamente correta. Paleta, transparência, ordem de nibble, swizzle, UVs e ligação material-malha ainda precisam ser confirmados com referências visuais do jogo e no runtime 3DS.
