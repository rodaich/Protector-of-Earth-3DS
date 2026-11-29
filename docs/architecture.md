# Arquitetura técnica proposta

## Princípio

Separar a análise do jogo PSP, os conversores de recursos e o aplicativo nativo Nintendo 3DS. Não acoplar o parser de arquivos à engine.

## Componentes

```text
game-input/                 # cópia local privada, fora do Git
  SYSDIR/
  USRDIR/

tools/
  poe3ds_builder.py         # inventário, hashes, relatórios
  psp-analyzer/             # futuro parser ELF/PRX, imports e relocations
  asset-inspector/          # futuro detector e extrator de contêineres
  asset-converters/         # futuros conversores testáveis

docs/
  research-notes.md
  file-formats.md
  architecture.md
  porting-roadmap.md

3ds-test/
  source/main.c             # harness nativo libctru
  Makefile
  romfs/                    # metadados/recursos de teste não protegidos

runtime/
  psp-compat/               # futuro: serviços PSP reimplementados
  renderer-3ds/              # futuro: renderer citro3d
  audio-3ds/                 # futuro: áudio
  input-3ds/                 # futuro: input/HID
```

## Fluxo de dados

1. O scanner gera manifesto, hashes e relatórios sem modificar a origem.
2. Parsers especializados analisam executáveis e contêineres.
3. Conversores produzem formatos intermediários abertos e documentados.
4. O app 3DS carrega somente recursos convertidos e autorizados.
5. Testes automatizados verificam parsers/conversores no host.
6. CI compila o app nativo; testes de emulador/hardware são registrados como evidência separada.

## Dependências de plataforma

- devkitPro/devkitARM: toolchain ARM para Nintendo 3DS.
- libctru: serviços e APIs básicas do 3DS.
- citro3d: renderização 3D.
- citro2d: interface e gráficos 2D.
- Azahar: teste de compatibilidade/emulação, sem substituir validação física.

## Repositórios de referência

- [PocketPort Anything](https://github.com/Alexispher/pocketport-anything): referência de fluxo de trabalho e ferramentas de engenharia de portabilidade. Não é um conversor automático de binário MIPS para ARM.
- [nnsdk-lite](https://github.com/DaniElectra/nnsdk-lite): referência comunitária para estruturas/implementações parciais relacionadas ao SDK 3DS. Não é runtime PSP nem substitui libctru.

Esses projetos são dependências de pesquisa/referência. Nenhum código deles é declarado incorporado neste repositório por esta documentação.
