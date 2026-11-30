# Exportação e carregamento de texturas PICA200

O exportador produz contêineres binários `.pica_tex` no formato P2TX v1.
O cabeçalho little-endian de 16 bytes contém magic `P2TX`, versão 1,
formato 1 (ABGR8), largura/altura originais e largura/altura de GPU.
O payload é convertido da ordem RGBA PNG para a ordem de bytes ABGR exigida
por `GPU_RGBA8`, em tiles 8x8 com tiles em ordem de linhas e Morton com o
bit de linha primeiro.

## Exportar

```powershell
py -3 tools/export_r4m_textures_pica.py --manifest build/Ben10_Repository_Assets/r4m_textures/textures_manifest.json --out build/Ben10_Repository_Assets/pica_textures
```

O manifesto registra os hashes, dimensões, escala UV e formato de cada
contêiner. O conversor valida PNG RGBA8 não interlaçado, CRCs, filtros 0 a 4,
dimensões e caminhos do manifesto.

## Teste opcional no protótipo 3DS

Copie uma textura candidata escolhida manualmente para
`SD:/3ds/ben10/player.pica_tex` e a malha para
`SD:/3ds/ben10/player.ppmg`. O runtime lê o cabeçalho P2TX com limites
estritos, inicializa `C3D_Tex`, copia o payload e faz flush do cache.
O UV da malha é multiplicado pela escala entre dimensão original e dimensão
padded. Se o arquivo estiver ausente ou inválido, o protótipo usa a malha
verde sem textura.

A escolha da textura é manual: ainda não foi provado qual dos registros
extraídos corresponde à pele/material do jogador. A validade estrutural da
imagem e do contêiner não prova que o CLUT, o nibble T4, o swizzle PSP, os UVs,
a orientação ou o material original estejam semanticamente corretos.
Verifique o resultado no Azahar e em hardware real.

## Referências técnicas

A disposição 8x8/Morton e a ordem de bytes para GPU_RGBA8 foram comparadas
com os exemplos de textura do ecossistema Citro3D/PICA200. O carregador usa
`C3D_TexInit`, `C3D_TexBind`, `C3D_TexSetFilter`, `C3D_TexFlush` e
`C3D_TexDelete`. Isso valida o contrato do runtime, não a fidelidade da
extração original nem a seleção automática de materiais.
