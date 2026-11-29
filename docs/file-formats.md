# Formatos de arquivo: estado conhecido

Este documento registra apenas assinaturas e metadados observados. Não representa uma especificação completa dos formatos proprietários.

| Formato/extensão | Evidência disponível | Estado |
|---|---|---|
| ELF32 | Cabeçalho ELF, classe 32-bit, little-endian, machine MIPS no BOOT.BIN | Parcialmente identificado |
| PSP PRX / `~PSP` | Assinatura no EBOOT.BIN; BOOT.BIN tem e_type PSP PRX | Contêiner identificado, conteúdo não totalmente analisado |
| `.r4s` | Extensão e nomes-base no inventário | Desconhecido |
| `.r4m` | Extensão e nomes-base no inventário | Desconhecido |
| `.pmf` | Assinatura PSMF reconhecida pelo scanner | Vídeo PSP candidato; decodificação pendente |
| `.prx` | Extensão de módulos PSP no inventário | Analisar cabeçalhos e imports individualmente |
| PNG | Assinatura PNG suportada pelo scanner | Identificação por assinatura |
| AT3 / ATRAC3+ | API de áudio PSP observada nos imports; arquivos precisam ser inventariados | Não confirmar codec sem inspecionar arquivos |

## ELF32 little-endian

O BOOT.BIN analisado reportou:
- `e_type = 0xFFA0`
- `e_machine = 8 (EM_MIPS)`
- `e_entry = 0x000954D4`
- 2 program headers
- 53 section headers
- `e_flags = 0x10A23001`

Seções relevantes observadas incluem `.text`, `.rel.text`, `.rodata`, `.data`, `.bss` e `.lib.stub`. Os detalhes de símbolos, NIDs e relocations ainda precisam ser extraídos e validados.

## Política para novos formatos

Para cada formato, documentar:
1. Assinatura/magic e versão.
2. Endianness, alinhamento e estrutura de cabeçalho.
3. Tabelas de offsets, tamanhos e compressão.
4. Referências cruzadas entre arquivos.
5. Validação por múltiplos exemplos.
6. Conversor reversível ou teste de round-trip, quando possível.

Não inferir conteúdo apenas pela extensão ou pelo nome do arquivo.
