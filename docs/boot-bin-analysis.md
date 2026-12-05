# Análise do BOOT.BIN enviado

**Origem:** branch `rodaich-patch-1`, arquivo `BOOT.BIN`  
**Tamanho:** 1.419.532 bytes  
**SHA-256:** `054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee`  
**Validação:** executado em GitHub Actions com `tools/psp_prx_inspect.py` em 29/11/2026.

## Cabeçalho ELF

| Campo | Valor |
|---|---|
| Formato | ELF32 little-endian |
| Tipo | `0xFFA0` (PRX PSP) |
| Máquina | MIPS (EM_MIPS = 8) |
| Entry point | `0x000954D4` |
| Flags | `0x10A23001` |
| Program headers | 2 |
| Section headers | 53 |

Segmentos carregáveis identificados:

- RX: arquivo `0x74`, endereço virtual `0x0`, 1.101.544 bytes.
- RW: arquivo `0x10CF60`, endereço virtual `0x10CEE8`, 8.276 bytes em arquivo e 664.928 bytes em memória.

## Imports identificados em .lib.stub

O analisador encontrou 23 bibliotecas importadas, totalizando 195 imports de função e nenhum import de variável. Os ponteiros para nomes, tabelas NID e stubs de função foram resolvidos para as 23 bibliotecas após excluir as seções de relocation `.rel.lib.stub` da busca de registros.

| Biblioteca | Funções |
|---|---:|
| `sceSasCore` | 25 |
| `sceAudio` | 9 |
| `sceAtrac3plus` | 11 |
| `sceRtc` | 2 |
| `scePower` | 3 |
| `sceUtility` | 8 |
| `sceMpeg` | 25 |
| `sceGe_user` | 10 |
| `sceDmac` | 1 |
| `sceCtrl` | 5 |
| `sceDisplay` | 5 |
| `sceUmdUser` | 6 |
| `sceImpose` | 1 |
| `InterruptManager` | 3 |
| `IoFileMgrForUser` | 15 |
| `Kernel_Library` | 2 |
| `LoadExecForUser` | 2 |
| `ModuleMgrForUser` | 7 |
| `StdioForUser` | 3 |
| `SysMemUserForUser` | 8 |
| `ThreadManForUser` | 34 |
| `UtilsForUser` | 7 |
| `sceSuspendForUser` | 3 |
| **Total** | **195** |

Essa lista fornece um primeiro mapa real das dependências do executável: áudio/SAS/ATRAC, vídeo MPEG, GPU/GE, controle, display, UMD, relógio, energia, utilitários, memória, threads, arquivos e carregamento de módulos.

## Exportação .lib.ent

Foi identificado um registro exportado sem nome de biblioteca (ponteiro de nome zero), com:

- 2 funções e 4 variáveis exportadas.
- NIDs das funções: `0xD632ACDB`, `0xCEE8593C`.
- Endereços das funções: `0x000954D4`, `0x0009586C`.
- NIDs das variáveis: `0xF01D73A7`, `0x11B97506`, `0x0F7C276C`, `0xCF0CC697`.
- Endereços das variáveis: `0x000E6D60`, `0x00103998`, `0x000F76C0`, `0x000F76D0`.

A tabela de entradas foi resolvida. O nome permanece ausente porque o campo de ponteiro é zero, não por falha de leitura.

## Resolução de NIDs

Foi executada uma segunda passagem usando o catálogo XML `ppsspp_niddb.xml` do projeto `pspdev/psp-ghidra-scripts`, fixado no commit `f6bf867ae169a4b5f59de3c71a2880e816ef205f`.

- Catálogo consultado: 2.183 entradas e 2.181 NIDs únicos.
- Imports: **194 de 195 NIDs** receberam um nome candidato único.
- Import não resolvido: biblioteca `scePower`, NID `0xEBD177D6`.
- Exports: os seis NIDs da tabela exportada encontraram candidatos no catálogo.

O NID `0xEBD177D6` aparece como desconhecido na documentação de status do PSP para `scePower`. Há referências comunitárias que o associam a rotinas de clock, mas não há confirmação suficiente para atribuir um nome definitivo no contexto desta importação. Ele permanece explicitamente sem resolução, sem inventar binding.

A resolução é por NID global, não por biblioteca e firmware exatos. O banco contém duas colisões de NID, que são preservadas como ambíguas. Por isso, os nomes recuperados são candidatos de alta confiança, mas precisam ser validados por biblioteca, versão de firmware e assinatura antes de gerar stubs ou bindings.

Referências adicionais:
- [PSP Ghidra Scripts: catálogo NID](https://github.com/pspdev/psp-ghidra-scripts/blob/f6bf867ae169a4b5f59de3c71a2880e816ef205f/ppsspp_niddb.xml)
- [Status NID de scePower](https://pspdev.github.io/psplibdoc/modules/power.prx_scePower.html)
- [Status NID de scePower em power_04g](https://pspdev.github.io/psplibdoc/modules/power_04g.prx_scePower.html)

## Relocations PSP

O pipeline foi ampliado para decodificar o nibble de tipo MIPS e os campos de segmento de `r_info`, além de fazer uma varredura linear de candidatos HI16/LO16. No `BOOT.BIN` real, o resultado foi:

- **38.312 entradas** em 10 tabelas PSP de relocation.
- Na `.rel.text`: **31.053 entradas**, divididas em 9.497 `R_MIPS_26`, 9.903 `R_MIPS_HI16` e 11.653 `R_MIPS_LO16`.
- Os 9.903 registros `HI16` encontraram um candidato `LO16` posterior.
- **0 pares candidatos com divergência** nos campos de segmento e **0 HI16 sem candidato posterior**.
- A seção `.rel.text` aponta para segmento-alvo 0; os campos de segmento relativo observados foram 0 (25.304 entradas) e 1 (5.749 entradas).

Os pares são candidatos estruturais, não prova final de equivalência semântica. A implementação inicial `tools/psp_prx_loader.py` agora carrega os segmentos PT_LOAD em buffers separados, zera BSS e aplica relocations `R_MIPS_32`, `R_MIPS_26`, `R_MIPS_HI16`/`R_MIPS_LO16`, `R_MIPS_16`, `R_MIPS_NONE` e `R_MIPS_GPREL16` em uma imagem diagnóstica separada, preservando o BOOT.BIN original. A aplicação usa os índices de segmento de `r_info` e a lógica de pareamento HI16/LO16 documentada no PPSSPP. Se encontrar tipo desconhecido, alvo inválido ou HI16 sem par, falha sem publicar imagem parcial. Ainda é necessário executar o loader sobre a cópia real do usuário, comparar os 38.312 resultados com PPSSPP/PSP e validar o load base. A imagem produzida não é um ELF ARM11 nem prova de execução do jogo.

## Comparação BOOT.BIN / EBOOT.BIN

| Campo | BOOT.BIN | EBOOT.BIN |
|---|---:|---:|
| Tamanho | 1.419.532 bytes | 1.419.872 bytes |
| SHA-256 | `054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee` | `0bf66b5aee4c74f03e31739a5520b65f11ae79c7ba083ac358d8702f50bcadec` |
| Assinatura | ELF | `~PSP` |

Os arquivos são diferentes desde o primeiro byte e diferem em 340 bytes de tamanho. `EBOOT.BIN` continua sendo tratado como contêiner PRX PSP: o analisador atual não descriptografa seu payload. Portanto, não se deve interpretar `BOOT.BIN` e `EBOOT.BIN` como cópias diretamente comparáveis.

## Próximos passos

1. Validar os endereços de destino e as bases de segmento das 38.312 relocations em uma imagem de memória temporária.
2. Implementar e testar a aplicação de `R_MIPS_32`, `R_MIPS_26` e pares `R_MIPS_HI16`/`R_MIPS_LO16`, preservando o BOOT.BIN original.
3. Desassemblar o código MIPS/Allegrex após a relocação simulada, começando pelo entry point e pelas rotinas de boot.
4. Validar os 194 nomes candidatos por biblioteca/firmware e investigar o NID `scePower` ainda desconhecido.
5. Repetir o pipeline nos módulos PRX do jogo depois de identificar quais estão descriptografados e em formato ELF analisável.

## Limitações

- A arquitetura MIPS está confirmada pelo cabeçalho ELF; isso, isoladamente, não identifica todas as extensões de instrução Allegrex usadas.
- Os 194 nomes candidatos de NID ainda não foram validados por biblioteca/firmware nem transformados em bindings de execução.
- Não houve descriptografia de `EBOOT.BIN`.
- Não houve execução do jogo em PSP, emulador ou 3DS.
- Os dados desta análise são metadados estruturais e não constituem um port jogável.
