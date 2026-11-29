# Notas de pesquisa e engenharia reversa

Atualizado em: 2026-11-29  
Escopo: evidências fornecidas/inspecionadas nas conversas de desenvolvimento. Este documento separa fatos observados, inferências e tarefas ainda abertas.

## 1. Executáveis PSP recebidos

### BOOT.BIN

- Tamanho observado: 1.419.532 bytes.
- Formato: ELF32 little-endian.
- `e_type`: `0xFFA0` (valor usado por PRX PSP).
- `e_machine`: `8` (EM_MIPS).
- Entry point: `0x000954D4`.
- Cabeçalhos: 2 program headers e 53 section headers.
- `e_flags`: `0x10A23001`.
- Nome de módulo observado: `Engine`.
- Seções citadas na inspeção: `.text`, `.rel.text`, `.rodata`, `.data`, `.bss`, `.lib.stub`.
- `.text`: offset `0x74`, tamanho `0xE655C`.
- `.rel.text`: tipo `0x700000A0`, offset `0x10FBCC`, tamanho `0x3CA68`.

Bibliotecas de importação observadas nos nomes de seção: `sceSuspendForUser`, `UtilsForUser`, `ThreadManForUser`, `SysMemUserForUser`, `StdioForUser`, `ModuleMgrForUser`, `LoadExecForUser`, `Kernel_Library`, `IoFileMgrForUser`, `InterruptManager`, `sceImpose`, `sceUmdUser`, `sceDisplay`, `sceCtrl`, `sceDmac`, `sceGe_user`, `sceMpeg`, `sceUtility`, `scePower`, `sceRtc`, `sceAtrac3plus`, `sceAudio`, `sceSasCore`.

Esses nomes indicam dependências de serviços PSP, mas ainda não foi feito o mapeamento completo dos NIDs, stubs, relocations, funções ou chamadas.

### EBOOT.BIN

- Tamanho observado: 1.419.872 bytes.
- Cabeçalho observado: `~PSP`, assinatura de contêiner SCE/PRX.
- SHA-256 observado: `0bf66b5aee4c74f03e31739a5520b65f11ae79c7ba083ac358d8702f50bcadec`.
- Diferença de tamanho em relação ao BOOT.BIN: 340 bytes.

A relação entre EBOOT.BIN e BOOT.BIN ainda precisa ser examinada byte a byte. A assinatura `~PSP` não demonstra que o conteúdo esteja descriptografado ou diretamente analisável como ELF.

## 2. Recursos e arquivos de jogo

O README registra um inventário anterior de 487 arquivos e aproximadamente 731,4 MB, incluindo extensões `.r4s`, `.r4m`, `.pmf` e `.prx`. Esses números são dados do levantamento prévio do projeto, não uma nova varredura executada por este commit.

Arquivos recebidos em partes incluíram `SYSDIR.rar`, `USRDIR.z01` e `USRDIR.z02`. A extração completa do diretório USRDIR não foi confirmada. Para ZIP multipart, normalmente é necessário também o volume final `.zip`; confirme o formato real e a presença desse volume antes de declarar o conjunto completo.

## 3. Hipóteses e limites

- O ELF observado usa `EM_MIPS`; isso prova a arquitetura ELF declarada, mas não basta isoladamente para afirmar detalhes de todas as instruções Allegrex utilizadas.
- O Nintendo 3DS usa ARM11. O executável PSP não pode ser carregado diretamente como um aplicativo 3DS.
- Ainda não existe análise de fluxo de controle, desassemblagem integral, lifting de funções ou recompiler PSP→ARM.
- Os formatos `.r4s` e `.r4m` continuam desconhecidos. Agrupar por nome-base não prova relação semântica.
- Reconhecer `.pmf` por assinatura PSMF não equivale a decodificar ou converter os vídeos.
- Nenhum recurso comercial do jogo deve ser incluído no repositório público.

## 4. Próximas análises binárias

1. Preservar e registrar hashes de cada arquivo original.
2. Comparar EBOOT.BIN e BOOT.BIN byte a byte e documentar regiões diferentes.
3. Decodificar cabeçalhos de importação PSP e associar bibliotecas/NIDs.
4. Interpretar relocations PSP e validar limites das tabelas.
5. Desassemblar MIPS em modo apropriado ao PSP, começando pelo entry point e funções referenciadas por imports.
6. Construir um mapa de chamadas e classificar APIs por subsistema: threads, memória, I/O, input, áudio, vídeo e GE.
7. Identificar contêineres de recursos antes de escrever conversores.

## 5. Evidência e linguagem

Use níveis separados: analisado, compilado, inicializa, interativo, vertical slice jogável e validado em hardware. Uma compilação CI bem-sucedida não comprova execução no emulador ou console.
