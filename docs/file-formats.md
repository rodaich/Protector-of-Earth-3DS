# Formatos de arquivo: estado conhecido

Este documento registra apenas assinaturas e metadados observados. Não representa uma especificação completa dos formatos proprietários.

| Formato/extensão | Evidência disponível | Estado |
|---|---|---|
| ELF32 | Cabeçalho ELF, classe 32-bit, little/big-endian, segmentos e seções | Parser inicial implementado |
| PSP PRX / `~PSP` | Assinatura no EBOOT.BIN | Contêiner identificado, não descriptografado |
| `SHT_PSP_REL` | Tipo de seção `0x700000A0` em `.rel.text`; formato de 8 bytes corroborado por PPSSPP/PSPSDK | Parser reconhece par offset/tipo; sem aplicação de relocations |
| `.lib.stub` / `.lib.ent` | Estrutura base `SceLibraryStubTable` documentada no PSPSDK | Imports e NIDs brutos decodificados quando os ponteiros resolvem para seções; exports ainda pendentes |
| `.r4s` / `.r4m` | Extensões e nomes-base no inventário | Desconhecido |
| `.pmf` | Assinatura PSMF reconhecida pelo scanner | Vídeo PSP candidato; decodificação pendente |
| `.prx` | Extensão de módulos PSP no inventário | Analisar cabeçalhos e imports individualmente |
| PNG | Assinatura PNG suportada pelo scanner | Identificação por assinatura |

## ELF32 e relocations PSP

O BOOT.BIN observado:
- `e_type = 0xFFA0`
- `e_machine = 8 (EM_MIPS)`
- `e_entry = 0x000954D4`
- 2 program headers
- 53 section headers
- `e_flags = 0x10A23001`

A seção `.rel.text` foi observada com `sh_type=0x700000A0`, tipo específico do PSP. Referências do PSPSDK e do carregador ELF do PPSSPP corroboram entradas de 8 bytes: `r_offset` e uma palavra de informação cujo byte inferior contém o tipo de relocation MIPS. Diferentemente de um `Elf32_Rel` genérico, o analisador não interpreta os bits superiores dessa palavra como índice de símbolo PSP. O parser apenas enumera tipos e offsets; não aplica relocations nem valida os pares HI16/LO16 em contexto.

## Imports e exports

O analisador decodifica registros base de SceLibraryStubTable em .lib.stub: nome da biblioteca, versão, atributos, contagens de funções/variáveis, ponteiros e NIDs brutos. Os ponteiros são resolvidos apenas quando correspondem sem ambiguidade a uma seção ELF com endereço virtual não nulo. Se não resolverem, os valores brutos são preservados e a lista de NIDs fica vazia. Nomes de funções não são inferidos: exigem catálogo de NIDs. .lib.ent ainda recebe apenas preview hexadecimal. A leitura foi coberta por fixture sintética, mas aguarda validação com o BOOT.BIN original. Veja [PSP imports](psp-imports.md).

## Política para novos formatos

Para cada formato, documentar:
1. Assinatura/magic e versão.
2. Endianness, alinhamento e estrutura de cabeçalho.
3. Tabelas de offsets, tamanhos e compressão.
4. Referências cruzadas entre arquivos.
5. Validação por múltiplos exemplos.
6. Testes automatizados e round-trip, quando possível.

Não inferir conteúdo apenas pela extensão ou pelo nome do arquivo.
