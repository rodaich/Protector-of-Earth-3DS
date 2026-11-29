# Formato intermediário PPMG v1

PPMG é um formato intermediário de malha estática usado para alimentar o viewer/runtime 3D. O layout v1 é compatível com o formato PPMG do projeto público [PocketPort Anything](https://github.com/Alexispher/pocketport-anything), com atribuição MIT registrada em [POCKETPORT-ATTRIBUTION.txt](POCKETPORT-ATTRIBUTION.txt).

**PPMG não é um formato original do PSP nem uma descrição dos arquivos `.R4S`/`.R4M`.** É o destino intermediário que um futuro decodificador R4 poderá gerar depois que a estrutura proprietária for compreendida.

## Layout binário

Todos os campos são little-endian.

| Offset | Tamanho | Campo |
|---:|---:|---|
| 0 | 4 | Magic ASCII `PPMG` |
| 4 | 2 | Versão, `1` |
| 6 | 2 | Flags, atualmente `0` |
| 8 | 4 | Quantidade de vértices |
| 12 | 4 | Quantidade de triângulos |
| 16 | `32 × vertex_count` | Vértices |
| variável | `6 × triangle_count` | Índices de triângulos |

Cada vértice possui oito `float32`, nesta ordem: posição `x,y,z`, normal `nx,ny,nz`, UV `u,v`. Cada triângulo possui três índices `uint16` para a tabela de vértices.

Tamanho exato esperado: `16 + 32 × vertex_count + 6 × triangle_count`.

O leitor C rejeita versões/flags desconhecidos, contagens acima do limite, floats não finitos, índices fora da tabela, dados truncados e bytes extras no final. Limites atuais: 4.096 vértices e 4.096 triângulos.

## Gerar uma malha

```sh
python3 tools/obj_to_ppmg.py personagem.obj personagem.ppmg --scale 1.0
```

O conversor aceita geometria estática OBJ com posições, UVs, normais e faces poligonais. Faces com mais de três vértices são trianguladas por fan. Quando não existem normais, são calculadas a partir das faces. Por padrão, a malha é centralizada no centro da caixa delimitadora.

Copie `personagem.ppmg` para `/3ds/ben10/player.ppmg` no SD. O protótipo usa a malha como substituta visual do personagem. Materiais, texturas, esqueleto, animação, colisão e múltiplos submeshes ainda não são suportados.
