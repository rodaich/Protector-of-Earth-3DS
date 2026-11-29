# Tabelas de importação PSP e NIDs

## Formato observado

O PSPSDK documenta SceLibraryStubTable com ponteiros para o nome da biblioteca, tabela de NIDs, stubs de função e stubs de variável. O campo len define o tamanho real do registro em palavras de 32 bits. As macros de importação do PSPSDK em src/base/pspstub.s emitem cinco palavras para o registro base (len=5, 20 bytes). O campo vstubtable documentado pelo SDK pode aparecer em registros estendidos quando len >= 6.

| Offset | Tamanho | Campo |
|---|---:|---|
| 0x00 | 4 | Ponteiro para nome da biblioteca |
| 0x04 | 2 | Versão mínima, dois bytes |
| 0x06 | 2 | Atributos |
| 0x08 | 1 | len, tamanho do registro em palavras de 4 bytes |
| 0x09 | 1 | Quantidade de variáveis importadas |
| 0x0A | 2 | Quantidade de funções importadas |
| 0x0C | 4 | Ponteiro para array de NIDs |
| 0x10 | 4 | Ponteiro para stubs de função |
| 0x14 | 4, se presente | Ponteiro para stubs de variável em registro estendido |

O array de NIDs contém function_count + variable_count valores de 32 bits. O analisador classifica inicialmente os primeiros NIDs como funções e os seguintes como variáveis, seguindo a convenção de ordenação documentada para tabelas de biblioteca. Essa ordenação deve ser confirmada com o binário real antes de qualquer geração de bindings.

## Comportamento do analisador

tools/psp_prx_inspect.py:

- percorre registros pelo campo len, sem assumir que todos tenham exatamente 20 bytes;
- registra comprimentos menores que cinco palavras ou registros que ultrapassem a seção;
- resolve ponteiros apenas quando exatamente uma seção ELF com endereço virtual não nulo contém todo o intervalo solicitado;
- preserva ponteiros brutos quando não é possível resolver o endereço;
- extrai NIDs como números hexadecimais, sem inventar nomes de funções;
- não aplica relocations nem altera os bytes originais.

A suíte automatizada contém um ELF sintético com uma biblioteca, dois NIDs de função e um NID de variável. Isso valida o parser em fixture, não comprova que o formato já foi decodificado com sucesso no BOOT.BIN do jogo.

## Referências

- [PSPSDK: SceLibraryStubTable](https://pspdev.github.io/pspsdk/structSceLibraryStubTable.html)
- [PSPSDK: pspstub.s](https://github.com/pspdev/pspsdk/blob/master/src/base/pspstub.s)
- [PPSSPP: sceKernelModule.h](https://github.com/hrydgard/ppsspp/blob/master/Core/HLE/sceKernelModule.h)
- [Formato PRX e estrutura das tabelas](https://reverseengineering.wiki/index.php/Format:PRX_(PSP_module))
- [NIDs de importação/exportação](https://reverseengineering.wiki/index.php/Technique:SCE_NID_imports_and_exports)

## Próximos passos

1. Executar o analisador no BOOT.BIN original e confirmar se os ponteiros das tabelas resolvem.
2. Conferir contagens e NIDs contra a listagem de bibliotecas já observada.
3. Associar NIDs a nomes usando catálogos PSP versionados e registrar a fonte de cada associação.
4. Decodificar .lib.ent separadamente, com fixtures próprias.
5. Só então produzir uma matriz de APIs PSP que o runtime 3DS precisará implementar.
