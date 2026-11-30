# Análise das amostras reais 11_01.r4m / 11_01.r4s

Data da análise: 2026-11-29  
Branch de entrada: `main`  
Commit com os arquivos do usuário: `a053165512bf13fb7cbb28c4dea8d1b833a70b94`

## Resultado reproduzível

O workflow [Inspect uploaded R4 samples](https://github.com/rodaich/Protector-of-Earth-3DS/actions/runs/46322412809) terminou com sucesso e publicou o artefato `ben10-r4-sample-inspection`. O job leu os dois binários do checkout da branch `main`, validou os cabeçalhos BIGB e descomprimiu os blocos file-info e relocations sem bytes residuais.

| Campo | `11_01.r4m` | `11_01.r4s` |
|---|---:|---:|
| Tamanho do arquivo | 557.056 B | 1.343.488 B |
| SHA-256 | `a8ca3255c65955f265808afe7a988dfea0ae507c6b6011c12688e5a50503a7f6` | `f6e654a99ad8fa4739e912f8e47958d11dbc6a7b671544e18f985d77179c3412` |
| Magic / versão | BIGB / `0xA3` | BIGB / `0xA3` |
| Flag/plataforma | `1` | `1` |
| Descrição | `Canyon Lookout` | `<Strat Wad>` |
| File-info descomprimido | 883.648 B | 2.372.448 B |
| Entradas de relocation | 1.355 | 4.965 |
| Memory stream | 0 B | 0 B |
| Audio stream | 0 B | 258.768 B |

Os blocos comprimidos foram consumidos integralmente. Não houve bytes residuais nos dois fluxos de compressão.

## Identificação de conteúdo

### R4S: registros de áudio identificados

O bloco file-info contém 38 registros RIFF/WAVE e 22 registros AMPC. Os nomes encontrados incluem:

- Interface: `Select.wav`, `Change.wav`, `gotomapf.wav`, `instructwindow.wav`, `optionszoom.wav`, `clickselect.wav`.
- Efeitos: `explosion2.wav`, `fencebreak2.wav`, `stonetrash.wav`, `dronelaser.wav`, `hit2.wav`, `swipe2.wav`, `fire.wav`.
- Outros: `RVhit1.wav`, `vdronehit1.wav`, `enemyexplode2ST.wav`, `droneFALL2.wav`.

Cada registro WAVE contém um chunk `strm` com offset e tamanho no bloco de áudio separado. Os 38 intervalos cobrem exatamente 258.768 bytes, sem lacunas nem sobreposição. As relocations do R4S incluem 60 tipos de áudio (`0x80000113`), 27 parâmetros AMPC (`0x80000115`), 73 referências candidatas a textura (`0x80000001`), 12 ajustes RTBTree (`0x8000010A`), uma StringTable e uma referência StratWad. Essas classes são anotações baseadas no leitor HVS de referência, não uma execução das relocations. O extrator salva cada payload como arquivo binário bruto e registra os metadados em `audio_manifest.json`.

Os registros reportam `format_tag=0x0600`, mono, 4 bits por amostra e taxas de amostragem variáveis. **O codec não foi identificado com segurança.** A análise conservadora agora gera `audio_codec_forensics.json`, agrupando os 38 registros por tag, canais, taxa, block-align, bits e dados auxiliares. A classificação separa ATRAC3 padrão (WAVE tag `0x0270`) de ATRAC3+ em WAVE_FORMAT_EXTENSIBLE (`0xFFFE` com SubFormat GUID correspondente); portanto, o `0x0600` observado **não é o tag WAVE padrão de ATRAC3** e não basta para declarar ATRAC3+ ou qualquer outro codec. A divisibilidade do payload por `block_align` é registrada apenas como pista estrutural, nunca como prova de framing. A [referência pública de HVS](https://gist.github.com/barncastle/c418ab984e7588f43a453eeb10a038f0) descreve os chunks WAVE/AMPC e o bloco de áudio separado, além de classificar tipos de relocation de áudio e parâmetros AMPC. Os arquivos extraídos são payloads brutos, não WAVs reproduzíveis. Não foi criado um cabeçalho WAV artificial nem foi feita conversão de áudio.

### R4M: texturas CLUT4/CLUT8 extraídas

A análise dos 22 registros `0x80000001` encontrou um cabeçalho de textura repetível com magic `0x00623800`, largura/altura, ponteiro da paleta, código de armazenamento e ponteiro dos índices. Os códigos observados são `4` e `5`. O PSPSDK documenta esses valores como `GU_PSM_T4` (CLUT4) e `GU_PSM_T8` (CLUT8), respectivamente: [tabela de comandos de textura do PSP](https://github.com/pspdev/pspsdk/blob/master/src/gu/doc/commands.txt) e [documentação de formatos de imagem PPSSPP](https://www.ppsspp.org/docs/psp-hardware/gpu/image-formats/).

O tamanho das paletas também bate com 16 entradas RGBA para T4 e 256 entradas RGBA para T8. O extrator `tools/extract_r4m_textures.py` usa essa estrutura para separar paletas e índices, desfazer o swizzle PSP em blocos de 16 bytes por 8 linhas e gerar PNGs de inspeção. Para CLUT4, exporta as duas ordens de nibble porque a ordem correta ainda precisa ser confirmada por comparação com uma referência renderizada.

**Resultado:** 22 registros extraídos, incluindo texturas de 64×64, 128×64, 128×128 e 256×256. A identificação T4/T8 é sustentada pelos códigos oficiais do PSP SDK; a interpretação dos campos de ponteiro/paleta foi inferida dos registros reais de Ben 10 e validada pelos tamanhos e limites de todos os payloads. O pipeline não afirma ainda que a renderização de cada textura esteja 100% fiel.

### R4M: estrutura da fase e relocations ainda em investigação

O cabeçalho identifica a descrição `Canyon Lookout`. O campo de build registra:

```
-nodefaultmaplights Maps\\11_01.amf
```

O bloco file-info contém dados binários com padrões numéricos e nomes imprimíveis, incluindo `ABox03` e `ABox02_new`. Não há ocorrências dos FourCC conhecidos pelo inspetor atual. O bloco de relocations, porém, contém os tipos especiais `0x8000010A`, `0x8000010B` e `0x8000010C`, além de `0x80000001` e outros tipos ainda sem classificação. Uma implementação pública de HVS associa os primeiros a ajuste de nó de árvore, objeto de colisão e ponteiro para Map, e associa `0x80000001` a textura. Essas associações são pistas de engenharia reversa de outro jogo da mesma família, não prova suficiente para aplicar relocations no Ben 10. O relatório inclui cada tipo especial, seu índice e a palavra seguinte como argumento candidato. Na amostra R4M, a contagem é: 22 ocorrências do tipo candidato a textura (`0x80000001`), 124 ocorrências do tipo ainda desconhecido (`0x80000008`) e uma ocorrência cada de `0x8000010A`, `0x8000010B` e `0x8000010C`. Isso reforça a presença de referências a textura e colisão/mapa. Os buffers candidatos de vértices estão descritos nas seções seguintes; a tabela de índices e a conectividade ainda não foram confirmadas. O bloco foi extraído integralmente para análise posterior; nenhuma relocation foi aplicada.

### R4M: instâncias e objetos nomeados

O bloco de relocations contém **124 ocorrências de `0x80000008`**. Na amostra, cada uma é seguida por um offset para um registro repetido de 0x30 bytes. O último campo desse registro aponta para uma estrutura que contém um nome ASCII em `+0x10`. A extração encontrou **124 instâncias e 43 nomes distintos**, incluindo:

- `Plane44`: 16 instâncias
- `Object68`: 35 instâncias
- `Object01`: 13 instâncias
- `skyplane_noligh`: 8 instâncias
- `Cylinder07`: 5 instâncias
- `Object61` e `Cylinder19_new0`: 4 instâncias cada

Os três campos imediatamente anteriores ao ponteiro parecem valores de coordenadas signed-16 com extensão de sinal. O extrator preserva os valores brutos e registra a interpretação signed-16 como candidata, sem aplicar escala ou transformar eixos. Também registra três ponteiros candidatos no cabeçalho de cada objeto. Isso fornece uma primeira listagem de instâncias e objetos da fase, mas **ainda não é uma malha OBJ**: os buffers de vértices, índices e submeshes ainda precisam ser decodificados.

### R4M: buffers de vértices candidatos

A cadeia de ponteiros dos objetos expõe um cabeçalho de malha recorrente. Em 108 das 124 instâncias, o campo mesh_header+0x3C aponta para um buffer dentro do file-info e mesh_header+0x40 fornece uma contagem entre 1 e 4.096. O tamanho e os valores são compatíveis com registros de **20 bytes**: dois uint16 candidatos a UV, quatro bytes RGBA e três float32 para posição. A leitura de 108 buffers produziu **14.670 posições candidatas finitas**.

O novo tools/extract_r4m_vertices.py exporta essas posições em r4m_scene_points.ply, com cores candidatas e ID de objeto. O arquivo é uma nuvem de pontos, não uma malha: **não contém faces nem índices**. Os dois uint16 iniciais são preservados sem assumir escala ou sinal definitivos. Isso permite inspecionar a distribuição espacial e os atributos candidatos sem inventar conectividade.

O campo 0x19E aparece repetidamente no cabeçalho de alguns objetos, mas ainda não foi identificado como formato, contagem ou estado de renderização. A reconstrução de triângulos exige localizar a tabela de índices e entender como cada submesh referencia materiais e buffers.

O pipeline também divide o OBJ por objeto e converte os candidatos que cabem no contrato PPMG v1. Cada arquivo PPMG pode ser usado isoladamente no harness 3DS como `player.ppmg`, mas isso testa a leitura e a apresentação de um objeto candidato, não prova que a topologia triangle-strip esteja correta nem que a fase inteira esteja reconstruída.

Na execução [reproduzível do pipeline R4M](https://github.com/rodaich/Protector-of-Earth-3DS/actions/runs/46322852302), os **108 objetos candidatos foram convertidos para 108 arquivos PPMG v1, sem objetos ignorados**. Em seguida, o próprio leitor C usado pelo runtime 3DS (`poe_mesh_read`) aceitou **108/108 arquivos**, sem falhas de cabeçalho, tamanho, floats ou índices. A build 3DSX/ELF do harness passou em [seu workflow](https://github.com/rodaich/Protector-of-Earth-3DS/actions/runs/46322718647). Um objeto de teste foi separado para o cartão SD, mas ainda depende de validação visual no Azahar ou em hardware.

Os dois primeiros uint16 têm distribuição compatível com coordenadas UV; o exportador os preserva junto com RGBA8 e XYZ float32. O exportador OBJ gera **5.743 triângulos candidatos** sob a hipótese de triangle strip, alternando a orientação e removendo triângulos degenerados. Ele associa MTL/PNG a partir do mapa de materiais, mas não deve ser tratado como geometria final até validar o modo primitivo, a escala UV e as transformações.

### R4M: associação entre objetos, materiais e texturas

O cabeçalho de cada objeto aponta para um registro de material. O primeiro campo desse registro é preservado como referência; o campo em +0x08 coincide com os offsets das texturas identificadas pelos relocations 0x80000001. O cruzamento encontrou **124 das 124 instâncias ligadas a texturas**, com 16 registros de material distintos e 15 texturas únicas associadas. Dez objetos de céu/sombra usam um wrapper com magic 0x0062387C, que aponta para a textura real em +0x30. O wrapper 0x117A0 leva à textura 0x9ED40.

O novo tools/extract_r4m_materials.py publica o mapa por instância e por material. Os outros campos do material permanecem brutos; ainda não atribuímos significado a blend modes, shader, UV transforms ou estados de renderização.

## Ferramentas no repositório

- `tools/inspect_r4_archive.py`: valida cabeçalho BIGB, descomprime file-info e relocations e extrai os blocos de memória/áudio sem modificá-los.
- `tools/extract_r4s_audio.py`: extrai payloads WAVE brutos do R4S.
- `tools/extract_r4m_textures.py`: extrai paletas e texturas CLUT4/CLUT8, incluindo des-swizzle PSP.
- `tools/extract_r4m_scene.py`: lista instâncias e nomes de objeto.
- `tools/extract_r4m_vertices.py`: exporta os buffers candidatos em PLY, preservando UV, cor e posição.
- `tools/extract_r4m_materials.py`: resolve materiais, wrappers e referências de textura.
- `tools/extract_r4m_mesh_candidates.py`: gera OBJ/MTL com topologia triangle-strip hipotética.
- `tools/split_r4m_candidate_obj.py`: separa os objetos do OBJ e converte cada candidato para PPMG v1, respeitando os limites do leitor 3DS.
- `.github/workflows/inspect-main-r4.yml`: executa os testes e a extração das amostras na branch `main`.

Para reproduzir localmente:

```sh
python3 tools/inspect_r4_archive.py 11_01.r4m -o 11_01.r4m.json --extract-dir r4m_blocks
python3 tools/inspect_r4_archive.py 11_01.r4s -o 11_01.r4s.json --extract-dir r4s_blocks
python3 tools/extract_r4s_audio.py 11_01.r4s --out r4s_audio
python3 tools/extract_r4m_textures.py --file-info r4m_blocks/file_info.bin --relocations r4m_blocks/relocations.bin --out r4m_textures
python3 tools/extract_r4m_scene.py --file-info r4m_blocks/file_info.bin --relocations r4m_blocks/relocations.bin --out r4m_scene
python3 tools/extract_r4m_vertices.py --file-info r4m_blocks/file_info.bin --relocations r4m_blocks/relocations.bin --out r4m_vertices
python3 tools/extract_r4m_materials.py --file-info r4m_blocks/file_info.bin --relocations r4m_blocks/relocations.bin --out r4m_materials
python3 tools/extract_r4m_mesh_candidates.py --file-info r4m_blocks/file_info.bin --relocations r4m_blocks/relocations.bin --material-map r4m_materials/material_texture_map.json --texture-manifest r4m_textures/textures_manifest.json --texture-dir r4m_textures --out r4m_mesh_candidates
python3 tools/split_r4m_candidate_obj.py r4m_mesh_candidates/scene_candidate.obj --out r4m_ppmg
```

## Próximos passos técnicos

1. Interpretar os 22 registros AMPC e a relação entre `amc`, `amm` e `ams`.
2. Identificar o codec real de `0x0600` por evidência do formato/decoder do jogo, depois validar um decodificador independente.
3. Validar se os registros de 20 bytes são UV16 + RGBA8 + XYZ float32 e confirmar o modo de desenho triangle strip contra o loader original/uma captura do PSP.
4. Decodificar as relocations em uma representação simbólica, sem aplicá-las até que os tipos e bases sejam confirmados.
5. Confirmar a hipótese triangle strip e descobrir a conectividade real dos submeshes.
6. Identificar transformações, normais, estados de material e parâmetros de renderização.
7. Comparar amostras de outras fases para distinguir estruturas globais de estruturas específicas do nível.

## Limites desta etapa

A inspeção confirma a estrutura externa BIGB e a extração dos blocos. Ela não equivale a um loader completo do jogo: não aplica relocations, não reconstrói objetos de cena, não reconstrói a malha completa nem executa a fase no Nintendo 3DS. A extração CLUT4/CLUT8 já gera texturas de inspeção, mas ainda falta validar a apresentação final e associá-las aos materiais da geometria. O protótipo 3DS permanece separado desse pipeline de engenharia reversa.
