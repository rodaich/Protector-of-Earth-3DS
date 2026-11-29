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
- [x] Investigação inicial do contêiner BIGB/HVS Quantum3 para R4S/R4M, ainda pendente de validação nos binários originais.
- [x] Pipeline intermediário OBJ → PPMG v1 para alimentar o runtime 3D com malhas estáticas externas.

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

### Inspeção inicial dos arquivos R4S/R4M

A pesquisa identificou uma estrutura candidata HVS Quantum3 com magic `BIGB`, cabeçalho de `0x198` bytes, metadados comprimidos e tabela de relocations. O inspetor ainda precisa ser validado contra os payloads do Ben 10:

```sh
python3 tools/inspect_r4_archive.py USRDIR/05_05.r4s -o 05_05.report.json --extract-dir 05_05.blocks
```

O relatório separa file-info, relocations, memory stream e blocos de áudio. Não aplica relocations e ainda não extrai modelos/texturas prontos. Detalhes e limites: [investigação R4S/R4M](docs/r4-asset-investigation.md).

Execute os testes:

```sh
python3 -m unittest discover -s tests -v
```

### Protótipo nativo 3D de gameplay

- [x] Aplicativo nativo em C com libctru e Citro3D.
- [x] Shader PICA200 para transformação de vértices e cor.
- [x] Geometria 3D procedural renderizada pela GPU, com depth buffer.
- [x] Arena, personagem placeholder e inimigo placeholder.
- [x] Movimento por D-Pad, ataque por A e reinício do inimigo por X.
- [x] Inimigo persegue o personagem; ataque reduz a vida quando está próximo.
- [x] GitHub Actions está configurada para compilar e publicar o executável 3DSX e ELF; a última execução ainda está em validação.
- [ ] Validar a inicialização e controles no Azahar.
- [ ] Validar em New Nintendo 3DS físico.
- [x] Leitor PPMG v1 opcional no 3DS, com fallback procedural.
- [ ] Validar o parser BIGB com os arquivos R4S/R4M originais e converter os primeiros recursos para PPMG.

O protótipo usa Citro3D/PICA200 para renderização 3D real. Personagem, inimigo e arena são formas procedurais temporárias, não modelos extraídos do jogo. O loop ainda é uma prova inicial de gameplay, não o port completo.

### Como testar o protótipo

1. Abra [Actions: Build Nintendo 3DS test harness](https://github.com/rodaich/Protector-of-Earth-3DS/actions/workflows/build-3ds-test.yml).
2. Baixe o artifact da execução concluída com sucesso.
3. Extraia `ben10_3ds_game.3dsx` e copie para `/3ds/` no cartão SD.
4. Inicie pelo Homebrew Launcher.
5. Use D-Pad para mover, A para atacar quando estiver perto do inimigo, X para reiniciar o inimigo e START para sair.

A build da CI comprova compilação. A inicialização em Azahar e em hardware físico ainda precisa ser verificada separadamente.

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
- `3ds-test/ben10_3ds_game.3dsx`
- `3ds-test/ben10_3ds_game.elf`

### Baixar build da CI

1. Abra [Actions: Build Nintendo 3DS test harness](https://github.com/rodaich/Protector-of-Earth-3DS/actions/workflows/build-3ds-test.yml).
2. Selecione uma execução concluída com sucesso.
3. Baixe o artifact `ben10-3ds-gameplay-prototype`.
4. Extraia o ZIP e copie `ben10_3ds_game.3dsx` para `/3ds/` no SD.
5. Inicie pelo Homebrew Launcher.

### Controles atuais

| Entrada | Ação |
|---|---|
| D-Pad / Circle Pad | Mover o personagem placeholder |
| A | Atacar o inimigo quando estiver próximo |
| X | Reiniciar o inimigo |
| START | Sair |

## Pesquisa e referências de portabilidade

- [PocketPort Anything](https://github.com/Alexispher/pocketport-anything): referência para workflows de portabilidade, runtime Citro3D, formato intermediário PPMG e pipeline de recursos. Integração adaptada e atribuída em `docs/POCKETPORT-ATTRIBUTION.txt`; não converte automaticamente executáveis PSP/MIPS para ARM11.
- [nnsdk-lite](https://github.com/DaniElectra/nnsdk-lite): referência comunitária parcial sobre estruturas e comportamento do SDK 3DS. Não fornece emulação PSP.
- [devkitPro 3DS Examples](https://github.com/devkitPro/3ds-examples)
- [libctru](https://github.com/devkitPro/libctru)
- [citro3d](https://github.com/devkitPro/citro3d)
- [citro2d](https://github.com/devkitPro/citro2d)

Veja o [formato intermediário PPMG v1](docs/ppmg-format.md) e a [investigação dos recursos R4S/R4M](docs/r4-asset-investigation.md), o [plano da primeira fatia 3D jogável](docs/vertical-slice-plan.md), [arquitetura](docs/architecture.md), [formatos](docs/file-formats.md) e [roadmap](docs/porting-roadmap.md).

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
