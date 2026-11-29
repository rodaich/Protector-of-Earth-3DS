# Protector-of-Earth-3DS

Projeto independente de pesquisa e desenvolvimento para estudar a adaptação de **Ben 10: Protector of Earth (PSP)** ao Nintendo 3DS.

> Estado experimental. O repositório contém ferramentas próprias de inventário, documentação técnica e um homebrew nativo de teste. **Ainda não é um port jogável do jogo PSP.** Não inclui executáveis, mídia ou recursos comerciais do jogo.

## Objetivos

1. Documentar a estrutura da versão PSP e seus formatos.
2. Analisar executáveis PRX/ELF, dependências e serviços PSP.
3. Identificar e converter recursos para formatos adequados ao 3DS.
4. Construir um runtime/engine nativo usando devkitPro, libctru e citro3d.
5. Validar progressivamente no Azahar e em hardware 3DS.

## Estado atual

### Ferramentas de análise

- [x] Scanner de arquivos, extensões, assinaturas e hashes SHA-256 (`poe3ds_builder.py`).
- [x] Leitura de ELF32 little-endian e big-endian, segmentos, seções e limites de arquivo (`tools/psp_prx_inspect.py`).
- [x] Contagem preliminar de tabelas de símbolos e relocations ELF.
- [x] Reconhecimento de `SHT_PSP_REL (0x700000A0)` com entradas PSP de 8 bytes, separadas da codificação ELF genérica.
- [x] Identificação de contêiner PSP `~PSP` e comparação byte a byte entre arquivos.
- [x] Testes unitários host-side e execução na CI.
- [x] Decodificar registros .lib.stub e .lib.ent, extraindo NIDs e endereços quando os ponteiros são resolvidos.
- [x] Resolver 194 dos 195 NIDs importados no BOOT.BIN com catálogo PSP versionado; um NID permanece sem identificação.
- [ ] Validar semanticamente os tipos de relocation PSP.
- [ ] Desassemblagem MIPS/Allegrex e mapa de funções.
- [ ] Especificação dos formatos R4S/R4M.

### Como usar o analisador PSP

Com Python 3.9+:

```sh
python3 tools/psp_prx_inspect.py /caminho/BOOT.BIN --json boot-report.json
```

Para examinar o contêiner EBOOT e o ELF BOOT em uma chamada:

```sh
python3 tools/psp_prx_inspect.py /caminho/EBOOT.BIN /caminho/BOOT.BIN
```

Para comparar os dois arquivos byte a byte:

```sh
python3 tools/psp_prx_inspect.py /caminho/BOOT.BIN --compare /caminho/BOOT.BIN /caminho/EBOOT.BIN --json boot-eboot-compare.json
```

O relatório inclui SHA-256, cabeçalho ELF, segmentos, seções, contagens de símbolos/relocations, imports .lib.stub, exports .lib.ent, NIDs e endereços brutos quando os ponteiros resolvem sem ambiguidade para seções ELF. O parser não descriptografa PRX, não converte NIDs em nomes, não resolve nomes de NIDs, não aplica relocations e não desassembla código. A leitura dos imports foi testada com fixtures sintéticas; ainda precisa ser validada no BOOT.BIN original.

Execute os testes:

```sh
python3 -m unittest discover -s tests -v
```

### Homebrew nativo de benchmark

- [x] Aplicativo nativo em C com libctru, duas telas e controles.
- [x] Benchmark de carga inteira na CPU ARM11 com temporização por `svcGetSystemTick()`.
- [x] Benchmark de cópia de memória RAM com checksum para impedir eliminação do trabalho.
- [x] Teste de preenchimento dos framebuffers superior/inferior e apresentação sincronizada.
- [x] Medição da cadência de VBlank, tempo médio por quadro e FPS estimado.
- [x] Alternância do boost New 3DS por `osSetSpeedupEnable()`.
- [x] Exportação de resultados CSV para `sdmc:/3ds/ben10_3ds_benchmark.csv`.
- [x] GitHub Actions compila e publica o `.3dsx` e o `.elf`.
- [ ] Validar os números em hardware New 3DS físico e Azahar.
- [ ] Adicionar benchmark de draw calls e fill-rate real com Citro3D.

O benchmark mede CPU, cópia de RAM, preenchimento de framebuffer por CPU e sincronização de tela. Ele **não** executa código PSP, não mede a GPU 3D por Citro3D e não representa ainda o desempenho do jogo final. O boost é solicitado pela API do sistema. A conversão dos ticks permanece em `SYSCLOCK_ARM11`, pois essa é a frequência documentada de `svcGetSystemTick()`; não se deve converter os ticks usando o clock de CPU acelerado.

### Como testar no console

1. Abra [Actions: Build Nintendo 3DS test harness](https://github.com/rodaich/Protector-of-Earth-3DS/actions/workflows/build-3ds-test.yml).
2. Baixe o artifact `ben10-3ds-native-test` de uma execução concluída com sucesso.
3. Extraia `ben10_3ds_test.3dsx` e copie para `/3ds/` no cartão SD.
4. Inicie pelo Homebrew Launcher. O benchmark roda automaticamente.
5. Pressione `Y` para alternar boost New 3DS e repetir, `A` para repetir e `X` para salvar novamente o CSV. `START` encerra.

O CSV fica em `/3ds/ben10_3ds_benchmark.csv` e permite comparar medições entre execuções.

### Executáveis PSP examinados

- `BOOT.BIN`: ELF32 little-endian, `e_machine=8 (EM_MIPS)`, `e_type=0xFFA0`, entry point `0x000954D4`, 2 program headers e 53 section headers.
- A seção `.rel.text` observada usa o tipo PSP `0x700000A0`, tamanho `0x3CA68`.
- `EBOOT.BIN`: cabeçalho `~PSP`, tamanho observado de 1.419.872 bytes.
- `BOOT.BIN`: tamanho observado de 1.419.532 bytes. A diferença de 340 bytes ainda não foi explicada.
- Bibliotecas PSP foram identificadas nominalmente, mas NIDs, stubs e funções ainda não foram mapeados por completo.

Mais detalhes: [notas de pesquisa](docs/research-notes.md), [formato das tabelas PSP](docs/psp-imports.md).

## Build do homebrew 3DS

### Requisitos locais

- devkitPro/devkitARM com pacote `3ds-dev`.
- GNU Make.
- Variáveis de ambiente `DEVKITPRO` e `DEVKITARM` configuradas pelo devkitPro.

### Compilar

```sh
cd 3ds-test
make clean
make
```

Saídas esperadas:
- `3ds-test/ben10_3ds_test.3dsx`
- `3ds-test/ben10_3ds_test.elf`

### Baixar build da CI

1. Abra [Actions: Build Nintendo 3DS test harness](https://github.com/rodaich/Protector-of-Earth-3DS/actions/workflows/build-3ds-test.yml).
2. Selecione uma execução concluída com sucesso.
3. Baixe o artifact `ben10-3ds-native-test`.
4. Extraia o ZIP e copie `ben10_3ds_test.3dsx` para `/3ds/` no SD.
5. Inicie pelo Homebrew Launcher.

### Controles atuais

| Entrada | Ação |
|---|---|
| D-Pad / Circle Pad | Mover o objeto textual de teste |
| Touchscreen | Posicionar o objeto |
| A | Selecionar HeatBlast |
| B | Selecionar forma humana |
| X | Selecionar Quatro Braços |
| START | Sair |

## Pesquisa e referências de portabilidade

- [PocketPort Anything](https://github.com/Alexispher/pocketport-anything): referência para organização de workflow e tarefas de portabilidade. Não converte automaticamente executáveis PSP/MIPS para ARM11.
- [nnsdk-lite](https://github.com/DaniElectra/nnsdk-lite): referência comunitária parcial sobre estruturas e comportamento do SDK 3DS. Não fornece emulação PSP.
- [devkitPro 3DS Examples](https://github.com/devkitPro/3ds-examples)
- [libctru](https://github.com/devkitPro/libctru)
- [citro3d](https://github.com/devkitPro/citro3d)
- [citro2d](https://github.com/devkitPro/citro2d)

Veja [arquitetura](docs/architecture.md), [formatos](docs/file-formats.md) e [roadmap](docs/porting-roadmap.md).

## Inventário histórico de referência

Um levantamento anterior encontrou 487 arquivos, aproximadamente 731,4 MB: 177 `.r4s`, 175 `.r4m`, 77 `.pmf`, 41 `.prx`, 6 `.png` e outros. Esses números são referência do inventário anterior e devem ser regenerados com `poe3ds_builder.py`.

```sh
python3 poe3ds_builder.py "/caminho/para/PSP_GAME" --out poe3ds_report
```

Não publique ISO/CSO, dumps de executáveis, vídeos, músicas, texturas, modelos ou outros materiais protegidos por direitos autorais.

## Documentação

- [Notas de pesquisa](docs/research-notes.md)
- [Formatos de arquivo](docs/file-formats.md)
- [Tabelas PSP: imports, exports e NIDs](docs/psp-imports.md)
- [Análise real do BOOT.BIN enviado](docs/boot-bin-analysis.md)
- Resolvedor de NIDs: `tools/resolve_psp_nids.py`
- [Arquitetura](docs/architecture.md)
- [Roadmap](docs/porting-roadmap.md)

## Aviso

Projeto independente, sem afiliação ou endosso da Nintendo, da desenvolvedora ou da publicadora de Ben 10: Protector of Earth. Marcas e direitos do jogo pertencem aos respectivos titulares.
