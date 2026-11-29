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

- [x] Scanner de arquivos, extensões, assinaturas e hashes SHA-256.
- [x] Leitura preliminar de cabeçalhos ELF32 little-endian.
- [x] Identificação preliminar de vídeos PSMF e módulos PRX por assinatura.
- [x] Relatórios JSON de inventário, executáveis, recursos candidatos, arquivos de texto e agrupamentos R4.
- [ ] Parser completo de imports/NIDs e relocations PSP.
- [ ] Desassemblagem e mapa de funções.
- [ ] Especificação dos formatos R4S/R4M.

### Homebrew nativo de teste

- [x] Projeto C usando libctru em `3ds-test/`.
- [x] Diagnóstico textual nas telas superior e inferior.
- [x] Entrada via D-Pad, Circle Pad, botões e touchscreen.
- [x] Makefile para produzir `.3dsx` e `.elf`.
- [x] GitHub Actions para compilar e publicar os binários como artifact.
- [ ] Teste de inicialização no Azahar.
- [ ] Teste no New Nintendo 3DS físico.
- [ ] Renderer gráfico, carregamento de recursos e cena de jogo.

**A CI confirmou compilação bem-sucedida** em 29/11/2026. Isso comprova que o código do harness compila no ambiente devkitPro configurado. Não comprova inicialização no emulador ou console. O harness atual é uma tela de diagnóstico, não uma arena gráfica nem o jogo PSP.

### Executáveis PSP examinados

- `BOOT.BIN`: ELF32 little-endian, `e_machine=8 (EM_MIPS)`, `e_type=0xFFA0`, entry point `0x000954D4`, 2 program headers e 53 section headers.
- `EBOOT.BIN`: cabeçalho `~PSP`, tamanho observado de 1.419.872 bytes.
- O `BOOT.BIN` observado tem 1.419.532 bytes. A diferença de 340 bytes entre os arquivos ainda não foi explicada.
- Imports de bibliotecas PSP foram identificados nominalmente, mas NIDs, stubs, relocations e funções ainda não foram mapeados por completo.

Mais detalhes: [notas de pesquisa](docs/research-notes.md).

## Build do homebrew 3DS

### Requisitos locais

- devkitPro/devkitARM com pacote `3ds-dev`.
- GNU Make.
- Variáveis de ambiente `DEVKITPRO` e `DEVKITARM` configuradas pelo devkitPro.

### Compilar

Linux/macOS/WSL com ambiente devkitPro:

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

Artifacts do GitHub Actions expiram conforme a retenção configurada na workflow. Se um artifact antigo expirou, baixe o de uma execução mais recente.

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

Um levantamento anterior registrado pelo projeto encontrou 487 arquivos, totalizando aproximadamente 731,4 MB: 177 `.r4s`, 175 `.r4m`, 77 `.pmf`, 41 `.prx`, 6 `.png` e outros. Esses números são referência do inventário anterior e devem ser regenerados com `poe3ds_builder.py` para qualquer análise nova.

Execute o scanner em uma cópia local extraída:

```sh
python poe3ds_builder.py "/caminho/para/PSP_GAME" --out poe3ds_report
```

Use `--no-hash` para acelerar uma varredura exploratória. O scanner não descriptografa, não extrai ISO/CSO e não converte recursos proprietários.

## Documentação

- [Notas de pesquisa](docs/research-notes.md)
- [Formatos de arquivo](docs/file-formats.md)
- [Arquitetura](docs/architecture.md)
- [Roadmap](docs/porting-roadmap.md)

## Organização de arquivos

```text
.
├── docs/
├── 3ds-test/
│   ├── source/main.c
│   ├── romfs/
│   └── Makefile
├── .github/workflows/
└── poe3ds_builder.py
```

Arquivos originais do jogo devem permanecer em armazenamento local privado e fora do Git. Não publique ISO/CSO, dumps de executáveis, vídeos, músicas, texturas, modelos ou outros materiais protegidos por direitos autorais.

## Aviso

Projeto independente, sem afiliação ou endosso da Nintendo, da desenvolvedora ou da publicadora de Ben 10: Protector of Earth. Marcas e direitos do jogo pertencem aos respectivos titulares.
