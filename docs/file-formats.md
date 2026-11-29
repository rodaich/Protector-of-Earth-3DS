# Formatos de arquivo: estado conhecido

Este documento registra apenas assinaturas e metadados observados. Não representa uma especificação completa dos formatos proprietários.

| Formato/extensão | Evidência disponível | Estado |
|---|---|---|
| ELF32 | Cabeçalho ELF, classe 32-bit, little/big-endian, segmentos e seções | Parser inicial implementado |
| PSP PRX / `~PSP` | Assinatura no EBOOT.BIN | Contêiner identificado, não descriptografado |
| `SHT_PSP_REL` | Tipo de seção `0x700000A0` em `.rel.text` | Reconhecido; layout de entradas ainda provisório |
| `.lib.stub` / `.lib.ent` | Seções PSP identificadas | Preview hexadecimal; NIDs ainda não decodificados |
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

A seção `.rel.text` foi observada com `sh_type=0x700000A0`, um tipo específico do PSP. O analisador identifica esse valor como `SHT_PSP_REL` e tenta contar entradas com a hipótese provisória de registros `Elf32_Rel` de 8 bytes. Não usar as amostras para reescrever binários ou aplicar relocations até confirmar a estrutura e a semântica.

## Imports e exports

O analisador lista seções cujo nome contém `.lib.stub` ou `.lib.ent` e registra um pequeno preview hexadecimal. O formato de `SceLibraryStubTable`, ponteiros, NIDs e contagens de funções/variáveis ainda precisa ser decodificado e validado em amostras reais.

## Política para novos formatos

Para cada formato, documentar:
1. Assinatura/magic e versão.
2. Endianness, alinhamento e estrutura de cabeçalho.
3. Tabelas de offsets, tamanhos e compressão.
4. Referências cruzadas entre arquivos.
5. Validação por múltiplos exemplos.
6. Testes automatizados e round-trip, quando possível.

Não inferir conteúdo apenas pela extensão ou pelo nome do arquivo.
