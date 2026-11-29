# Formatos de arquivo: estado conhecido

Este documento registra apenas assinaturas e metadados observados. Não representa uma especificação completa dos formatos proprietários.

| Formato/extensão | Evidência disponível | Estado |
|---|---|---|
| ELF32 | Cabeçalho ELF, classe 32-bit, little/big-endian, segmentos e seções | Parser inicial implementado |
| PSP PRX / `~PSP` | Assinatura no EBOOT.BIN | Contêiner identificado, não descriptografado |
| `SHT_PSP_REL` | Tipo de seção `0x700000A0` em `.rel.text`; formato de 8 bytes corroborado por PPSSPP/PSPSDK | Parser lê tipo MIPS e campos de segmento; inventaria candidatos HI16/LO16, sem aplicação |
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

A seção `.rel.text` usa `sh_type=0x700000A0` e registros de 8 bytes. O parser agora separa `r_offset` de `r_info`, decodifica o tipo MIPS pelos 4 bits inferiores e preserva os campos de segmento nos bits 8..15 e 16..23. `sh_info` continua registrado como índice da seção-alvo. Os campos são mantidos também em forma bruta para permitir auditoria.

A análise estrutural procura, para cada `R_MIPS_HI16`, um `R_MIPS_LO16` ou `R_MIPS_16` posterior, ignorando outros `HI16` intermediários. Ela registra os índices candidatos e se os campos de segmento coincidem. Isso é apenas inventário, não prova que cada par é semanticamente correto. Nenhum opcode, endereço ou byte do BOOT.BIN é alterado. A aplicação real exige reconstruir os segmentos carregados e validar os pares e bases de relocação contra o carregador PSP.

Referências de implementação: [PPSSPP ElfReader](https://github.com/hrydgard/ppsspp/blob/master/Core/ELF/ElfReader.cpp) e [PSPSDK psp-prxgen](https://github.com/pspdev/pspsdk/blob/master/tools/psp-prxgen.c).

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
