# Notas de pesquisa e engenharia reversa

Atualizado em: 2026-11-29. Este documento separa observações anteriores dos resultados que o novo analisador pode produzir. Nenhuma nova análise dos binários comerciais foi executada neste commit, pois os dumps permanecem fora do repositório.

## 1. Executáveis PSP observados

### BOOT.BIN

- Tamanho observado: 1.419.532 bytes.
- ELF32 little-endian, `e_type=0xFFA0`, `e_machine=8 (EM_MIPS)`.
- Entry point: `0x000954D4`.
- 2 program headers e 53 section headers.
- `e_flags=0x10A23001`; módulo observado: `Engine`.
- `.text`: offset `0x74`, tamanho `0xE655C`.
- `.rel.text`: tipo `0x700000A0`, offset `0x10FBCC`, tamanho `0x3CA68`.
- Outras seções observadas: `.rodata`, `.data`, `.bss`, `.lib.stub`.

Bibliotecas PSP observadas nos nomes das seções: `sceSuspendForUser`, `UtilsForUser`, `ThreadManForUser`, `SysMemUserForUser`, `StdioForUser`, `ModuleMgrForUser`, `LoadExecForUser`, `Kernel_Library`, `IoFileMgrForUser`, `InterruptManager`, `sceImpose`, `sceUmdUser`, `sceDisplay`, `sceCtrl`, `sceDmac`, `sceGe_user`, `sceMpeg`, `sceUtility`, `scePower`, `sceRtc`, `sceAtrac3plus`, `sceAudio`, `sceSasCore`.

Esses nomes indicam dependências de serviços PSP, mas ainda não equivalem a um mapa de chamadas ou a uma lista de NIDs resolvidos.

### EBOOT.BIN

- Tamanho observado: 1.419.872 bytes.
- Assinatura inicial: `~PSP`.
- SHA-256 observado: `0bf66b5aee4c74f03e31739a5520b65f11ae79c7ba083ac358d8702f50bcadec`.
- Diferença de tamanho em relação ao BOOT.BIN: 340 bytes.

A relação entre EBOOT.BIN e BOOT.BIN ainda não foi analisada byte a byte.

## 2. Novo analisador estático

Arquivo: `tools/psp_prx_inspect.py`.

O analisador atual:
- Confere limites antes de ler cabeçalhos, segmentos e seções.
- Lê ELF32 little-endian e big-endian.
- Lista program headers e section headers.
- Conta entradas em tabelas de símbolos.
- Reconhece `SHT_REL`, `SHT_RELA` e o tipo PSP `SHT_PSP_REL=0x700000A0`, separando a codificação PSP da codificação ELF genérica.
- Registra contagens e amostras de tipos de relocation.
- Preserva um preview hexadecimal de seções `.lib.stub` e `.lib.ent`.
- Reconhece a assinatura `~PSP` sem alegar descriptografia.
- Compara dois arquivos byte a byte e calcula SHA-256.

### Cautela com relocations PSP

O tipo de seção `0x700000A0` observado em `.rel.text` é reconhecido como seção de relocation específica do PSP. A primeira implementação interpreta provisoriamente cada entrada como um par ELF32 `r_offset/r_info` de 8 bytes para permitir inspeção e contagem. Isso ainda precisa ser confrontado com a especificação PRX/PSP e validado com o BOOT.BIN original. Os números de tipo são reportados sem atribuir semântica.

### Limitações atuais

- Não descriptografa EBOOT.BIN/PRX.
- Não resolve NIDs de importação/exportação.
- Não decodifica completamente o layout das tabelas `.lib.stub`.
- Não aplica relocations.
- Não desassembla MIPS/Allegrex.
- Não executa código PSP nem gera código ARM.

## 3. Uso e testes

```sh
python3 tools/psp_prx_inspect.py /caminho/BOOT.BIN --json boot-report.json
python3 tools/psp_prx_inspect.py /caminho/BOOT.BIN --compare /caminho/BOOT.BIN /caminho/EBOOT.BIN --json compare.json
python3 -m unittest discover -s tests -v
```

A CI roda os testes Python separadamente da compilação do homebrew 3DS.

## 4. Recursos e arquivos do jogo

O inventário anterior registrou 487 arquivos e aproximadamente 731,4 MB, incluindo `.r4s`, `.r4m`, `.pmf` e `.prx`. Esses números são históricos e não foram regenerados neste commit. Arquivos multipart anteriormente enviados incluíram `SYSDIR.rar`, `USRDIR.z01` e `USRDIR.z02`; a extração integral de USRDIR não foi confirmada.

## 5. Próximas análises

1. Rodar o novo analisador sobre BOOT.BIN e guardar o JSON fora do Git.
2. Validar o formato das entradas `SHT_PSP_REL` e associar relocations a símbolos.
3. Validar a extração de imports/NIDs com o BOOT.BIN original e adicionar catálogo confiável para resolver nomes.
4. Comparar EBOOT.BIN/BOOT.BIN e identificar se há payload encapsulado/comprimido.
5. Desassemblar MIPS/Allegrex depois de confirmar relocations e regiões executáveis.
6. Mapear chamadas por subsistema: threads, memória, I/O, input, áudio, vídeo e GE.

Nenhum dump, ISO, vídeo, música, textura ou outro recurso comercial deve ser enviado ao repositório público.
