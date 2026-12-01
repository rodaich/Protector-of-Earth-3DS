# Protector of Earth 3DS

Projeto independente de pesquisa e desenvolvimento para estudar a adaptação de **Ben 10: Protector of Earth (PSP)** ao Nintendo 3DS.

> **Estado real:** existem dois produtos distintos: (1) o harness de diagnóstico em `3ds-test/`, que não executa o jogo; e (2) o Windows Builder, que gera AOT a partir do `BOOT.BIN` da ISO ULUS10307 selecionada e compila um 3DSX ARM11 específico do jogo. A build nativa ainda não foi validada até gameplay no New 3DS XL e não deve ser chamada de versão jogável.

## Progresso confirmado

- [x] Inventário dos arquivos PSP e análise preliminar de BOOT.BIN/EBOOT.BIN.
- [x] Inspeção BIGB das amostras reais 11_01.r4m e 11_01.r4s.
- [x] Extração de 38 payloads WAVE do R4S, totalizando 258.768 bytes brutos. O codec ainda não foi confirmado.
- [x] Identificação e extração de 22 texturas CLUT4/CLUT8 do R4M, com paletas e des-swizzle PSP.
- [x] Inventário de 124 instâncias de cena e 43 nomes de objeto.
- [x] Cruzamento exato dos words das instâncias com offsets independentes de instância, objeto, malha, material e textura, separando referências próprias e cruzadas sem inferir hierarquia.\n- [x] Inventário dos 12 words brutos de cada registro 0x30 e perfil estatístico por offset (uint32/int32/float reinterpretado), sem atribuir semântica não comprovada.\n- [x] Diagnóstico espacial sem escala: limites por eixo, posições repetidas, contagem de coordenadas inválidas e vizinhos mais próximos em unidades brutas candidatas. Não infere eixos, hierarquia ou função dos objetos.
- [x] Associação de 124/124 instâncias a texturas, incluindo 10 referências resolvidas por wrapper 0x0062387C.
- [x] Catálogo JSON/SVG relacionando instâncias, materiais, texturas de origem e exports PICA200, sem presumir qual material é o jogador.
- [x] Preservação do ID de material em cada PPMG e relatório por malha com as texturas candidatas ligadas ao material.
- [x] Pacote de candidatos para cartão SD com todas as malhas/texturas e TSV de atribuição manual, sem escolher material automaticamente.
- [x] Extração de 108 buffers candidatos, com 14.670 vértices.
- [x] Exportação de OBJ/MTL candidato com 5.743 triângulos sob a hipótese de triangle strip. A topologia ainda não foi validada.
- [x] Separação e conversão de **108/108 objetos candidatos para PPMG v1**, sem falhas; o leitor C do runtime aceitou os 108 arquivos. A topologia de entrada ainda é hipotética.
- [x] Runtime de teste nativo com libctru/Citro3D, leitor PPMG v1 e conversor OBJ para PPMG.
- [x] Visualizador PPMG no 3DS: enumera malhas na pasta candidates/meshes, seleciona os objetos, centraliza/normaliza bounds, permite rotação e zoom.
- [x] Inspeção manual de texturas PICA200 no visualizador: navegação independente por X/Y, aplicação experimental da textura e ajuste de UV pela dimensão útil/padded.
- [x] Núcleo genérico de esqueleto/animação no runtime: hierarquia de até 64 ossos, validação de tracks, interpolação linear de TRS, slerp de quaternion e matrizes skinning; testes host incluídos. O formato de rig/animação proprietário do R4M ainda não foi decodificado nem ligado a esse núcleo.
- [x] Análise conservadora dos metadados de áudio R4S: agrupa tags WAVE e compara somente identificadores conhecidos, sem forçar payloads desconhecidos em decodificadores incompatíveis.
- [x] Fluxo inicial de interface: menu principal, seleção de três entradas de fase, pausa e tela de conclusão. Apenas Canyon Lookout está habilitada como arena de teste; as outras entradas permanecem bloqueadas até existirem dados reais.
- [x] Build 3DSX/ELF do harness de diagnóstico e testes automatizados.
- [x] Pipeline do Windows Builder para gerar AOT a partir do BOOT.BIN da ISO selecionada e compilar o alvo específico `ben10_native_3dsx`, com verificação de proveniência e separação explícita do harness.

## Builds e análises

- [Windows Builder — ISO ULUS10307 → AOT → 3DSX nativo](windows-recompiler/README.md)
- [Build nativa de referência e harness de diagnóstico no GitHub Actions](https://github.com/rodaich/Protector-of-Earth-3DS/actions/workflows/build-3ds-test.yml)
- [Inspeção dos arquivos R4M/R4S](https://github.com/rodaich/Protector-of-Earth-3DS/actions/workflows/inspect-main-r4.yml)
- [Relatório técnico das amostras](docs/r4-sample-analysis.md)

O artefato `ben10_3ds_game.3dsx` continua sendo exclusivamente o **harness de gameplay/renderização e inspeção de assets**, não o jogo. O Windows Builder gera separadamente `Ben10-Protector-of-Earth.3dsx` com código AOT derivado do BOOT.BIN da ISO escolhida. A ISO não é embutida no executável: o runtime lê arquivos do disco pelo SD, portanto deve-se usar a mesma ISO indicada pelo hash de `native-build-provenance.json`. Esse 3DSX nativo ainda pode parar em imports/HLE não implementados e não comprova uma fase jogável. Na tela inicial do harness, pressione SELECT para abrir o visualizador: D-Pad esquerda/direita troca a malha, X/Y troca a textura candidata, A registra um vínculo visual escolhido manualmente em `visual_texture_assignments.tsv`, Circle Pad rotaciona, L/R ajusta o zoom e B retorna ao menu. Copie o pacote `candidates/` gerado pelo rebuild para `/3ds/ben10/candidates/` no SD. A seleção de textura é manual e experimental; o visualizador não declara que um vínculo material/textura esteja correto. Ao terminar a inspeção, copie `visual_texture_assignments.tsv` do cartão SD para `build/Ben10_Repository_Assets/sd/3ds/ben10/candidates/` (ou para a pasta equivalente usada em `--output`) e execute novamente `tools/rebuild_repository_samples.py`. O rebuild importa somente linhas com `VISUAL_MATCH_CONFIRMED_BY_USER` e registra essas escolhas separadamente das texturas candidatas inferidas pelo ID de material. Isso cria um ciclo de inspeção reproduzível, sem converter uma escolha visual em prova automática de topologia ou de material original. O menu e a seleção de fases são estrutura inicial de navegação, não reproduções da interface original. Ele permite validar entrada, renderização 3D, fluxo básico de estados e carregamento opcional de uma malha PPMG. Para converter um OBJ:

```sh
python3 tools/obj_to_ppmg.py personagem.obj personagem.ppmg --scale 1.0
```

Um PPMG convertido de um objeto candidato pode ser colocado no cartão SD em `/3ds/ben10/player.ppmg` para o harness carregar esse objeto. Como a topologia ainda é uma hipótese, esse teste valida o caminho de carregamento/renderização, não a fidelidade da fase.

## Pipeline atual de recursos

| Ferramenta | Responsabilidade |
|---|---|
| `tools/inspect_r4_archive.py` | Valida o cabeçalho BIGB e descomprime file-info/relocations |
| `tools/extract_r4s_audio.py` | Extrai payloads de áudio brutos do R4S |
| `tools/analyze_r4s_audio_manifest.py` | Agrupa tags, canais, taxas e block-align; diferencia ATRAC3 conhecido de tags ainda não identificadas |
| `tools/extract_r4m_textures.py` | Extrai CLUT4/CLUT8, paletas e variantes linear/swizzled |
| `tools/export_r4m_textures_pica.py` | Exporta PNGs para contêineres P2TX v1 com tiles 8x8, Morton e bytes ABGR para GPU_RGBA8 |
| `tools/extract_r4m_scene.py` | Lista instâncias e nomes dos objetos |
| `tools/analyze_r4m_scene_spatial.py` | Calcula estatísticas espaciais e vizinhos em unidades candidatas, sem assumir escala |\n| `tools/analyze_r4m_scene_word_forensics.py` | Perfila os 12 words de cada registro por offset, sem declarar ponteiros ou transforms |\n| `tools/analyze_r4m_scene_reference_crosscheck.py` | Cruza words brutos com offsets de estruturas já extraídas e registra evidências por campo, sem inferir hierarquia |
| `tools/extract_r4m_vertices.py` | Exporta uma nuvem de pontos PLY com atributos candidatos |
| `tools/extract_r4m_materials.py` | Relaciona objetos, materiais, wrappers e texturas |
| `tools/build_r4m_object_texture_catalog.py` | Gera catálogo JSON e prévia SVG dos vínculos objeto/material/textura/PICA200 |
| `tools/build_ppmg_material_texture_map.py` | Cruza o ID preservado em cada PPMG com as texturas candidatas do catálogo R4M |
| `tools/stage_candidate_sd_package.py` | Prepara `sd/3ds/ben10/candidates/` com PPMG/P2TX e `assets.tsv` para inspeção no 3DS |
| `tools/analyze_ppmg_candidates.py` | Mede bounds, UVs, normais, vértices sem uso e triângulos degenerados; gera relatórios JSON/CSV sem atribuir papel aos objetos |
| `tools/extract_r4m_mesh_candidates.py` | Gera OBJ/MTL com hipótese de triangle strip, sem declarar a malha validada |
| `tools/split_r4m_candidate_obj.py` | Divide por objeto e converte candidatos para PPMG v1, para inspeção no 3DS |
| `tools/rebuild_repository_samples.py` | Executa a cadeia diretamente sobre os R4M/R4S já versionados, sem exigir ISO |

### Executar sem anexar ISO

O repositório já contém as amostras `11_01.r4m` e `11_01.r4s`. Para reconstruir os candidatos localmente:

```powershell
py -3 tools/rebuild_repository_samples.py --repo-root . --output build/Ben10_Repository_Assets
```

O relatório `repository-assets-report.json` e os arquivos exportados serão gravados na pasta de saída. O perfil bruto da cena fica em `decoded/11_01_scene_word_forensics/scene_instance_word_forensics.json`; ele compara interpretações inteiras e float por offset, mas não confirma semântica de campos. O cruzamento estrutural fica em `decoded/11_01_scene_reference_crosscheck/scene_instance_reference_crosscheck.json`, com correspondências exatas a offsets conhecidos e candidatos de referência entre instâncias. Na amostra `11_01.r4m`, os 124/124 registros apontam, no word de offset `0x2C`, para o próprio descritor de objeto extraído independentemente. O triplo em `0x20`, `0x24` e `0x28` permanece candidato de coordenadas signed-16, sem escala/eixos confirmados; os campos anteriores continuam opacos. Para cada lote PPMG, o rebuild também gera `ppmg_geometry_report.json` e `ppmg_geometry_report.csv` dentro de `decoded/11_01_ppmg_candidates/geometry_diagnostics/`, com limites espaciais, faixa UV, qualidade das normais e contagem de triângulos degenerados. Também gera `ppmg_wireframe_contact_sheet.svg`, uma prancha de prévias em arame para comparar as 108 malhas rapidamente. Esses indicadores ajudam a priorizar a inspeção visual, mas não identificam automaticamente o personagem nem validam a hipótese de topologia. O workflow `Build Nintendo 3DS test harness` também executa essa cadeia automaticamente e publica o resultado como artefato `ben10-repository-asset-candidates`. Isso valida a extração dos arquivos que já estão no GitHub, não a fidelidade visual ou funcional do jogo.

### Exportação experimental para PICA200

A reconstrução offline também gera `decoded/11_01_pica_textures/`, com contêineres `*.pica_tex` P2TX v1 e `pica_textures_manifest.json`. O conversor organiza pixels em tiles 8x8/Morton e grava bytes ABGR para `GPU_RGBA8`. O runtime aceita uma textura escolhida manualmente em `/3ds/ben10/player.pica_tex` e aplica os UVs da malha. **Ainda falta validar a extração e o material correto visualmente no Azahar ou em hardware**. O rebuild também gera `decoded/11_01_object_texture_catalog/r4m_object_texture_catalog.svg` e o JSON correspondente para inspeção dos vínculos. Cada objeto PPMG também preserva seu ID de material, cruzado em `ppmg_material_texture_map.json`. O rebuild prepara ainda `sd/3ds/ben10/candidates/` com malhas e texturas experimentais para copiar ao cartão SD; `assets.tsv` mantém as texturas sem atribuição até a confirmação visual. Consulte [a documentação de exportação PICA200](docs/pica-texture-export.md).

## O que falta para uma recompilação funcional

1. Confirmar o formato de vértice (UV, cor, posição) e a topologia real dos submeshes contra o loader/renderizador original.
2. Localizar e decodificar índices, normais, transformações, materiais, blend modes e iluminação.
3. Decodificar o formato proprietário de rig/animação e alimentar o núcleo genérico `poe_anim.c`; reconstruir também colisões, câmera, partículas e scripts de fase. O núcleo atual é infraestrutura matemática, não uma extração de animações do jogo.
4. Identificar e decodificar o codec de áudio e relacionar os efeitos às chamadas do jogo. A amostra observada usa tag WAVE `0x0600`, que não é o identificador ATRAC3 padrão (`0x0270`); o classificador apenas registra metadados e não habilita playback até a identificação do framing/codec.
5. Mapear a lógica de gameplay, física, IA, combate, progressão e interface.
6. Implementar os sistemas equivalentes no 3DS, otimizar memória/GPU e validar no Azahar e em hardware New 3DS/Old 3DS.

A simples criação de um 3DSX não comprova a recompilação do jogo. Cada etapa acima precisa ser validada antes de marcar o port como funcional.

## Desenvolvimento

- Nintendo 3DS: devkitARM, libctru e Citro3D.
- Ferramentas de análise: Python 3.9+ e biblioteca padrão.
- Testes: `python3 -m unittest discover -s tests -v`.
- Build: GitHub Actions, com artefatos 3DSX e ELF.

Não publique ISOs, executáveis originais, dumps completos, vídeos, músicas ou recursos protegidos. O repositório deve conter código original, documentação e metadados necessários à engenharia reversa. Cada colaborador deve obter legalmente sua própria cópia do jogo.

Este projeto não é afiliado nem endossado pela Nintendo, pela desenvolvedora ou pela publicadora de _Ben 10: Protector of Earth_. Todos os direitos do jogo permanecem com seus titulares.

## Recompilador Windows (estágio de análise real)

O projeto inclui `windows-recompiler/`, com interface Tkinter e CLI para selecionar uma ISO PSP, validar a estrutura ISO-9660 e extrair o conteúdo localmente. O pipeline também chama os leitores BIGB/HVS já existentes e, quando encontra os arquivos correspondentes, valida contêineres R4M/R4S, extrai blocos, gera as texturas R4M e salva os payloads R4S brutos. Consulte [a documentação do recompilador Windows](windows-recompiler/README.md).

**Limite atual:** esse aplicativo é um analisador/extrator real, não um recompilador de jogo completo. A árvore atual do repositório contém as amostras `11_01.r4m` e `11_01.r4s`, mas não contém `EBOOT.BIN`, `BOOT.BIN` nem módulos PRX originais. Sem esses executáveis e os dados completos das fases, não há base técnica para traduzir o código MIPS, mapear NIDs/imports reais, reconstruir scripts/IA ou declarar as fases originais funcionais. Não traduz EBOOT/PRX MIPS, aplica 38.312 relocations PSP do BOOT.BIN de referência em uma imagem de memória diagnóstica, com load base ainda provisório, não converte áudio cujo codec não foi identificado e não gera CIA/3DSX jogável. A etapa Windows possui workflow próprio de testes e empacotamento; os testes automatizados ainda precisam passar no GitHub Actions antes de considerar esta versão validada em Windows.

## Reconstrução PSP → ARM11/PICA200: ferramentas e compatibilidade

Foi adicionado um inspetor estático de executáveis PSP em `tools/inspect_psp_binary.py`. Ele reconhece PBP, cabeçalhos PRX `~PSP` e ELF32 little-endian, valida limites de segmentos/seções e, em ELF MIPS, inventaria símbolos, relocations e seções de importação PSP. Ele não descriptografa PRX nem executa código.

O runtime também recebeu `poe_psp_gum.c/.h`, uma camada matemática compatível com operações básicas de sceGum (matrizes column-major, multiplicação, translação, escala, rotação e perspectiva), destinada a mapear transformações PSP para a matriz usada pelo pipeline PICA200/Citro3D. Os testes host verificam transformações e entradas inválidas; o workflow compila e executa esse teste com GCC.

**O que isso valida:** estruturas ELF/PRX identificáveis e a matemática de transformação isolada. **O que não valida:** equivalência completa do motor original, interpretação de comandos GU, NIDs/imports reais, animações, colisões, áudio, IA ou gameplay. Para avançar nesses pontos, o EBOOT.BIN e os módulos originais precisam ser analisados; se estiverem criptografados, é necessário obter uma imagem legalmente extraída e um ELF descriptografado por meio de uma cadeia de ferramentas legítima. Não incluí chaves, firmware ou conteúdo proprietário.


## Builder nativo Ben 10 / PSPRecomp

A branch `builder/ben10-native-builder` introduz um Builder Windows separado:
`windows-recompiler/builder_gui.py`. Ele aceita a ISO original ULUS10307,
valida o PARAM.SFO, extrai os arquivos, inspeciona BOOT.BIN e pode gerar um
corpus AOT exploratório usando o PSPRecomp do SDK P3P3DS 0.3.3.

O repositório fixa o upstream MIT em `third_party/P3P3DS` como submódulo e
reutiliza apenas o framework genérico `recomp/PSPRecomp`. Os patches de memória
do Persona 3 são excluídos do fluxo Ben 10.

**Atenção:** o Builder novo ainda não gera um 3DSX/CIA jogável. A etapa AOT não
substitui o perfil de runtime Ben 10, os bindings HLE, o bootstrap, a validação
do renderer GE/Citro3D ou a integração dos recursos. O CIA só deve ser empacotado
depois de existir um executável 3DS funcional. A extensão/formato dos arquivos
“CMG” ainda precisa ser especificada.


## Recompilação PSP e HLE — etapa atual

O Builder agora possui um carregador PRX que aplica as 38.312 relocations identificadas no BOOT.BIN de referência, gerando imagens PT_LOAD separadas e relatório, sem modificar o executável original. A validação automatizada confirmou 38.312/38.312 processadas, sem relocations desconhecidas ou alvos inválidos.

Também foi integrado um alvo CMake `ben10_psp_hle_core` que compila os módulos HLE reutilizáveis do submodule MIT P3P3DS. A função `ben10::register_psp_hle_modules()` evita o agregador com patches exclusivos de Persona 3 Portable. A auditoria estática encontrou 136 correspondências candidatas no código HLE upstream, mais 7 handlers nativos Ben 10 implementados; 46 imports ainda não têm handler e seis entradas específicas de Persona 3 foram excluídas, e 56 imports ainda não têm handler no código HLE auditado.

Consulte [o plano e a cobertura HLE do Ben 10](docs/ben10-hle-integration.md). **O core HLE ainda não está conectado ao runner de gameplay**, o load base não foi validado em hardware e ainda não há 3DSX/CIA jogável. A compilação do core e os matches estáticos são etapas de integração, não comprovação de execução do jogo.

### Referência adicional: PPSSPP

Foi feita uma análise direcionada do [PPSSPP](https://github.com/hrydgard/ppsspp),
especialmente do carregador ELF/PRX (`Core/ELF/ElfReader.cpp`) e das definições
PSP em `Core/ELF/PSPElfTypes.h`. O loader deste projeto agora também reconhece
relocations `PT_PSPREL1` em program headers quando não há section table, além
de `SHT_PSP_REL`, além de decodificar a estrutura comprimida `PT_PSPREL2` em um
parser separado. Os testes cobrem pares HI16/LO16 compartilhados e um stream
REL2 mínimo, incluindo entrada truncada. Nenhum arquivo-fonte PPSSPP foi
copiado nesta etapa. Consulte [as notas de compatibilidade e limites de
licenciamento](docs/ppsspp-compatibility-notes.md).
