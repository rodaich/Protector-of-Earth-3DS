# Tabelas PSP: imports, exports e NIDs

## Estrutura das exportações (.lib.ent)

O PSPSDK define `SceLibraryEntryTable` com um cabeçalho base de 16 bytes. O campo `len` informa o tamanho efetivo do registro em palavras de 32 bits, portanto o parser também preserva registros estendidos (por exemplo, 20 bytes). O cabeçalho contém ponteiro para nome, versão, atributos, contagem de variáveis, contagem de funções e ponteiro para a tabela de entradas.

| Offset | Tamanho | Campo |
|---|---:|---|
| 0x00 | 4 | Ponteiro para nome da biblioteca |
| 0x04 | 2 | Versão |
| 0x06 | 2 | Atributos |
| 0x08 | 1 | len, tamanho do registro em palavras de 4 bytes |
| 0x09 | 1 | Quantidade de variáveis exportadas |
| 0x0A | 2 | Quantidade de funções exportadas |
| 0x0C | 4 | Ponteiro para a tabela de entradas |

A tabela apontada contém primeiro todos os NIDs e depois todos os endereços correspondentes. A ordem é funções primeiro, variáveis depois. Assim, para N exports, o intervalo esperado tem 2 × N palavras de 32 bits. O parser associa cada NID ao endereço no mesmo índice, mas mantém os endereços como valores virtuais brutos, sem presumir que sejam offsets de arquivo.

Uma biblioteca sem nome é mantida como `null`. Embora o formato PRX documente uma primeira entrada sem nome associada ao syslib em casos comuns, o parser não inventa esse nome.

## Estrutura das importações (.lib.stub)

O PSPSDK documenta `SceLibraryStubTable` com ponteiros para nome, tabela de NIDs, stubs de função e stubs de variável. O campo `len` define o tamanho real do registro em palavras de 32 bits. As macros de importação do PSPSDK em `src/base/pspstub.s` emitem cinco palavras para o registro base (20 bytes).

| Offset | Tamanho | Campo |
|---|---:|---|
| 0x00 | 4 | Ponteiro para nome da biblioteca |
| 0x04 | 2 | Versão mínima |
| 0x06 | 2 | Atributos |
| 0x08 | 1 | len |
| 0x09 | 1 | Quantidade de variáveis importadas |
| 0x0A | 2 | Quantidade de funções importadas |
| 0x0C | 4 | Ponteiro para array de NIDs |
| 0x10 | 4 | Ponteiro para stubs de função |
| 0x14 | 4, se presente | Ponteiro para stubs de variável em registro estendido |

## Comportamento do analisador

`tools/psp_prx_inspect.py`:

- percorre ambos os tipos de registros usando o campo `len`;
- rejeita comprimentos abaixo do cabeçalho mínimo e registros fora dos limites da seção;
- resolve ponteiros apenas quando exatamente uma seção ELF com endereço virtual não nulo contém todo o intervalo solicitado;
- preserva ponteiros brutos quando não é possível resolver o endereço;
- extrai NIDs e endereços sem atribuir nomes especulativos;
- o inspetor não altera arquivos; a aplicação separada de relocations é feita por `tools/psp_prx_loader.py` e gera uma imagem de memória diagnóstica sem modificar o ELF original.

A suíte automatizada inclui fixtures ELF sintéticas para uma biblioteca importada e uma exportada. Elas verificam contagens, nomes, NIDs e endereços, mas **não comprovam que as tabelas do BOOT.BIN do jogo já foram decodificadas**.

## Referências

- [PSPSDK: SceLibraryEntryTable](https://pspdev.github.io/pspsdk/structSceLibraryEntryTable.html)
- [PSPSDK: SceResidentLibraryEntryTable](https://pspdev.github.io/pspsdk/structSceResidentLibraryEntryTable.html)
- [PSPSDK: psploadcore.h](https://github.com/pspdev/pspsdk/blob/master/src/kernel/psploadcore.h)
- [PSPSDK: SceLibraryStubTable](https://pspdev.github.io/pspsdk/structSceLibraryStubTable.html)
- [PSPSDK: pspstub.s](https://github.com/pspdev/pspsdk/blob/master/src/base/pspstub.s)
- [Formato PRX](https://reverseengineering.wiki/index.php/Format:PRX_(PSP_module))
- [NIDs de importação/exportação](https://reverseengineering.wiki/index.php/Technique:SCE_NID_imports_and_exports)

## Próximos passos

1. Executar o analisador no BOOT.BIN original e validar resolução dos ponteiros.
2. Conferir contagens e NIDs contra catálogos PSP versionados.
3. Registrar a fonte de cada associação NID → nome.
4. Interpretar as relocations PSP e construir uma matriz de APIs exigidas pelo runtime 3DS.
5. Só então iniciar bindings e stubs de compatibilidade.
