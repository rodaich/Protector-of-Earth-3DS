# Auditoria de referências externas — Ben10 PSP2CTR

Data da revisão: 2026-12-05  
Branch de destino: `builder/ben10-native-builder`

## Decisão resumida

As quatro referências não são quatro peças que devam ser copiadas para dentro do runtime. Elas têm papéis diferentes:

1. **sp00nznet/psprecomp**: melhor referência para validação independente do Allegrex/VFPU, análise AOT, execução GE por software e descoberta de código fora de `.text`. É um toolkit separado, MIT, e não é o PSPRecomp já usado pelo projeto.
2. **ratherDashing/armGBA**: referência de engenharia para New 3DS — orçamento de memória, profiling de filas, divisão de trabalho por cores e áudio NDSP. Não é um recompiler PSP e o código não deve ser copiado sem auditoria de licença.
3. **rodaich/psp3ds**: protótipo de pesquisa do próprio usuário, útil como comparação de parser/relocations e como registro de experimentos. O README declara expressamente que não executa jogos PSP comerciais.
4. **Vídeo YouTube**: o conteúdo não pôde ser inspecionado nesta revisão; não foi usado para justificar mudanças. É necessário título/transcrição ou um link acessível para avaliar suas afirmações.

## 1. sp00nznet/psprecomp

Referência: https://github.com/sp00nznet/psprecomp  
Versão consultada: v0.6.0, licença MIT.

### O que vale aproveitar

- **Um único decoder como fonte de verdade** para disassembler, analyzer, emitter e interpreter-oracle. Isso reduz divergências entre o que o AOT gera e o que os testes consideram correto.
- **Interpreter-oracle e instrumentos de bring-up**: function-entry trace, label reachability, loop back-edge, memory write watch, stack-balance e watchdog. São especialmente úteis para falhas que produzem valores plausíveis, mas errados.
- **VFPU**: casos de prefixos S/T/D, aliasing de registradores, operações de packing e instruções Sony que costumam causar falhas silenciosas.
- **GE por software como oráculo de pixels**: a implementação documenta triângulos, strips, fans, sprites, DXT1/3/5, texturas swizzled, CLUT, blending, alpha/depth test, scissor e iluminação. Os testes verificam posição e cor dos pixels.
- **Código executável fora de `.text`**: o bring-up encontrou construtores em região normalmente tratada como `.data`, apontados por arrays de inicialização. O lesson learned é procurar seeds de construtores/relocations, não simplesmente decodificar todo `.data`.
- **Threading com semântica PSP**: o modelo descrito entrega o CPU virtual a uma thread por vez e salva/restaura o estado do guest nos pontos de espera. É uma referência conceitual para scheduler, não um código a ser transplantado sem adaptação.

### O que não fazer

Não substituir agora o pipeline AOT atual por esse segundo recompiler. O projeto já usa o framework PSPRecomp genérico vindo do submódulo P3P3DS, com patches locais e integração HLE. O repositório sp00nznet/psprecomp é uma codebase independente, em C11, com outro runtime, ABI e modelo de integração. Manter dois codegens ativos aumentaria a superfície de bugs e tornaria mais difícil identificar qual gerou o comportamento incorreto.

### Aplicação ao Ben 10

1. Criar testes diferenciais para a saída de `poe_ge_texture_decode_ex` cobrindo formatos PSP, swizzle, CLUT e DXT. O renderer de software do PSPRecomp pode ser usado como oráculo independente quando os formatos e estados equivalentes estiverem mapeados.
2. Auditar o AOT para seeds de `.init_array`, `.fini_array`, `.ctors` e ponteiros de inicialização relocados. Se houver código fora das ranges executáveis atuais, gerar relatório de candidatos e testes antes de permitir emissão AOT dessas regiões.
3. Selecionar casos de VFPU e branch-delay do psprecomp como corpus de comparação, sem copiar resultados de um jogo diferente como prova de compatibilidade do Ben 10.
4. Preservar o decoder/runtime atualmente integrado como caminho principal; usar o segundo projeto como oráculo e fonte de casos de teste.

## 2. ratherDashing/armGBA

Referência: https://github.com/ratherDashing/armGBA  
Port New 3DS: https://github.com/ratherDashing/armGBA/releases  
Versão de release consultada: `3ds-v1.0.1`.

### O que vale aproveitar como arquitetura

- **Orçamento de memória baseado no Resource Limit**: o port mede o commit disponível e divide heap/linear heap dinamicamente. A documentação explica por que reservas fixas podem falhar antes de `main()` e por que o heap do libctru tem limites de endereço. O nosso runner já usa o split adaptativo do libctru; manter essa decisão e registrar heap/linear heap efetivamente disponíveis.
- **Profiling separado por fase**: medir trabalho de renderização e tempo de espera do thread principal. Para o Ben 10, acrescentar/usar métricas separadas de GE decode, conversão de vértices, upload/cache flush, submissão Citro3D e espera de VBlank.
- **Worker CPU em New 3DS**: o armGBA registra operações de render e mudanças de memória para workers consumirem em ordem, com cópias de estado. A ideia transferível é desacoplar trabalho CPU previsível, não mover chamadas Citro3D arbitrariamente para outra thread.
- **Áudio em fila/ring buffer**: monitorar ocupação e underrun/drop. O nosso backend NDSP já possui buffers por canal e contador de frames descartados; aproveitar a métrica de ocupação para detectar se áudio ou sincronização está bloqueando a gameplay.

### Limites de transferência

armGBA recompila GBA para ARM e usa um renderer de GBA. Isso não resolve Allegrex, VFPU, PSP GE nem PICA200. O mecanismo de render thread dele depende de cópias/snapshots e log ordenado de VRAM/OAM; não é equivalente ao nosso produtor PSP GE e ao consumidor Citro3D.

A metadata do repositório declara GPL-2.0, enquanto arquivos do port 3DS exibem cabeçalho MPL-2.0 e há dependências com licenças próprias. Portanto, **não copiar arquivos ou funções** para o runtime do Ben 10 sem auditoria por arquivo, dependência e obrigação de distribuição. Nesta etapa, usar somente os princípios de arquitetura e profiling.

### Aplicação ao Ben 10

1. Manter Citro3D e apresentação no thread proprietário atual.
2. Só experimentar core 2/core 3 depois de obter pixels reais e perfis de hardware. O primeiro candidato é decodificação/transformação CPU de GE em buffers imutáveis; o worker não deve tocar o contexto Citro3D.
3. Antes de criar workers, definir propriedade dos buffers, barreiras, ordenação de display lists, cancelamento no fim do frame e sincronização de memória.
4. Registrar memória livre, pico de heap, linear heap, VBO usado, cache flush e ocupação NDSP no relatório de diagnóstico.
5. Não usar os 59,7 FPS reportados para jogos GBA como estimativa do Ben 10.

## 3. rodaich/psp3ds

Referência: https://github.com/rodaich/psp3ds  
Repositório pai: https://github.com/abudndle/psp3ds

O README do fork o classifica como protótipo de pesquisa e afirma que não executa jogos PSP comerciais. O loader atual aceita ELF32/MIPS simples, não executáveis retail criptografados nem carregamento completo de PRX. O próprio README lista HLE de kernel, threads, VFPU/FPU, GPU e áudio como incompletos.

### Partes úteis

- Os testes de relocations são úteis como corpus independente para comparar `R_MIPS_32`, `R_MIPS_26`, `HI16/LO16` e modos limitados de `PT_SCE_PSPREL2`.
- O princípio de rejeitar batches inválidos sem escrita parcial é relevante para o loader e para patches de relocations.
- O scheduler portátil é um exemplo simples de estados RUNNABLE/WAITING/STOPPED, prioridade, round-robin e relógio virtual. Serve como referência de teste, mas não substitui o ThreadManager já conectado ao PSPRecomp.
- O decoder GE documentado é deliberadamente restrito a sprites sem textura, em through-mode, 5551 e área 256×192. Seus fixtures podem ser úteis para testes pequenos de parsing, não para o renderer do jogo.

### O que não integrar

Não substituir o ThreadManager, o GE renderer ou o PRX loader do projeto por esse protótipo: os componentes atuais do Ben 10 já cobrem caminhos mais amplos. Em especial, o decoder GE de sprites não é um renderer geral e não deve ser confundido com execução de display lists comerciais.

## 4. Vídeo

URL fornecida: https://youtu.be/pNKXRZmHlcw

O vídeo não pôde ser aberto nem identificado por busca nesta revisão. Nenhuma conclusão técnica foi atribuída a ele. Quando o título, descrição ou transcrição estiverem disponíveis, comparar as afirmações com o código e os testes antes de adotar qualquer técnica.

## Ordem de trabalho recomendada

1. **Imagem real primeiro**: fechar a validação de pixels do GE no New 3DS XL; manter a cena sintética apenas como teste de regressão.
2. **Oráculo de textura**: comparar os formatos/swizzle/CLUT/DXT do decoder Ben 10 com um renderer PSP independente e adicionar vetores dourados.
3. **Seeds AOT**: verificar construtores e código apontado por tabelas de inicialização fora de `.text`; reportar candidatos antes de ampliar ranges.
4. **Profiling em hardware**: coletar tempo de CPU GE, VBO, flush, Citro3D, VBlank e NDSP; identificar o gargalo dominante.
5. **Multicore experimental**: somente se a medição mostrar que o trabalho CPU GE domina. Citro3D continua serializado no thread principal.
6. **Áudio**: avançar ATRAC/SAS e a fila NDSP sem introduzir concorrência até o framing e o mixer PSP estarem validados.

## Critérios de aceite

- Não importar uma segunda cadeia AOT para produção.
- Não copiar código GPL/MPL sem revisão de licença e obrigações.
- Não tratar host tests, Azahar ou FPS de outro emulador como validação no New 3DS XL.
- Só marcar o renderer como funcional após capturar pixels de uma cena real do Ben 10.
- Manter a meta do projeto: 60 FPS desejados e mínimo de 30 FPS sustentados em hardware, sem sacrificar a lógica do jogo.


## Cross-check adicional: imports HLE do Ben 10

Foi feito um cruzamento por **par biblioteca + NID** entre os imports ainda listados em `docs/ben10-hle-gap-backlog.md` e os registros HLE de `sp00nznet/psprecomp@v0.6.0`. Isso é mais útil do que comparar apenas nomes globais.

| Biblioteca / NID | Resultado no psprecomp externo | Decisão para Ben 10 |
|---|---|---|
| `InterruptManager / CA04A2B9` | `sceKernelRegisterSubIntrHandler` | Já existe handler Ben 10 com validação e despacho de callback VBlank; reconciliar a contagem antiga do backlog |
| `InterruptManager / D61E6961` | `sceKernelReleaseSubIntrHandler` | Já existe handler Ben 10; reconciliar a contagem antiga do backlog |
| `InterruptManager / FB8E22EC` | `sceKernelEnableSubIntr` | Já existe handler Ben 10; reconciliar a contagem antiga do backlog |
| `sceGe_user / B448EC0D` | `sceGeBreak` | O psprecomp externo apenas retorna sucesso; não adotar como implementação funcional |
| `sceGe_user / 4C06E472` | `sceGeContinue` | O psprecomp externo apenas retorna sucesso; não adotar como implementação funcional |
| `IoFileMgrForUser / 779103A0` | `sceIoRename` | Existe exemplo com `map_path()` + `rename()`; adaptar somente após definir semântica de `ms0:` e proteção do VFS |
| `ModuleMgrForUser / 2E0911AA` | `sceKernelUnloadModule` | Registro externo encontrado; a implementação Ben 10 atual é simplificada e não substitui unload real |
| `ModuleMgrForUser / F0A26395` | `sceKernelGetModuleId` | Registro externo encontrado; conferir a semântica do ID retornado no runtime Ben 10 |
| `ModuleMgrForUser / D1FF982A` | `sceKernelStopModule` | Registro externo encontrado; não confundir handler de sucesso simplificado com ciclo de vida de módulo |

O psprecomp externo **não apresentou correspondência exata** para os NIDs restantes da lista consultada: os 11 imports ATRAC3+, os sete ThreadMan listados, `sceIoDevctl`, `sceIoWriteAsync`, os dois imports UMD, o NID ModuleMgr desconhecido e os imports Utility/Suspend. Portanto, não é uma solução para o maior bloqueio de áudio nem para as lacunas restantes de ThreadMan.

### Correção de prioridade

- As três entradas InterruptManager não devem continuar sendo tratadas como ausentes: `runtime/ben10/ben10_hle_services.cpp` já as registra e liga o despacho à espera de VBlank. A cobertura ainda precisa ser verificada no fluxo real do jogo.
- `sceGeBreak` e `sceGeContinue` continuam pendentes. O exemplo externo não pausa nem retoma uma display list; apenas retorna zero. A implementação correta exige estado de pausa/continuação no gerenciador GE.
- `sceIoRename` é um candidato de baixo custo, mas não deve escrever diretamente no host sem respeitar o mapeamento PSP, os limites do diretório de save e os dispositivos montados.
- Os três imports ModuleMgr encontrados externamente já aparecem no backlog como registros simplificados. Não os contar como compatibilidade completa enquanto o carregamento/relocação/encerramento de PRX dinâmicos não estiver modelado.


## 5. Vídeo enviado: demonstração PSP → New 3DS e thread GBAtemp

Arquivo de vídeo recebido em 2026-12-05: demonstração de `GTA LCS 3DS` em um New Nintendo 3DS. A tela superior mostra gameplay real; a inferior mantém um painel técnico do runtime. O material corresponde à linha de trabalho discutida no tópico GBAtemp **“Working on a PSP → 3DS converter (full speed on New 3DS so far)”**, iniciado em 25/11/2026 pelo usuário `zzcx88`.

Fonte pública de acompanhamento: https://gbatemp.net/threads/working-on-a-psp-3ds-converter-full-speed-on-new-3ds-so-far.686906/

### O que o autor confirmou no tópico

- Usa **PSPRecomp do projeto lcs-recomp** para traduzir o código MIPS do PSP para C antecipadamente, e depois compila para ARM no 3DS. Não executa o CPU PSP por interpretação/JIT no caminho principal.
- Mantém o código do jogo sem alterações específicas; as otimizações ficam nas camadas compartilhadas: runtime/compatibilidade PSP, tradução gráfica e áudio.
- Implementa uma camada de compatibilidade PSP para arquivos, threads, áudio e GPU.
- No New 3DS, distribui o trabalho pelos três núcleos disponíveis ao homebrew: core 0 para o jogo, core 1 para a thread de som e core 2 para renderização e mixagem de áudio. O autor esclarece que o aparelho tem quatro cores, mas uma fica reservada ao sistema.
- O autor relata LCS em torno de 30 FPS na maior parte do tempo; DJMAX em 60 FPS; Gran Turismo, que roda a 60 FPS no PSP, fica na faixa baixa/média dos 30 FPS no New 3DS em cenas de teste e continua limitado pelo lado CPU do renderer.
- A atualização também relata uma diferença importante entre emulador e console real: um crash no boot apareceu no hardware físico, embora a mesma build funcionasse no Azahar.

Esses resultados são declarações do autor no tópico e não foram medidos independentemente por este projeto. O vídeo recebido mostra gameplay, mas não fornece um benchmark legível o bastante para extrair FPS exato.

### O que isso muda no plano Ben 10

Esta é a referência externa mais diretamente aplicável encontrada até agora. O projeto Ben 10 já usa recompilação estática MIPS→C/ARM e uma camada PSP HLE; portanto, a principal oportunidade não é trocar de recompiler, mas aproximar a arquitetura de execução e as camadas compartilhadas desse modelo.

**Arquitetura-alvo experimental para New 3DS:**

| Núcleo | Responsabilidade proposta | Regra de segurança |
|---|---|---|
| Core 0 | CPU recompilada do jogo + scheduler PSP | Único proprietário do estado guest e dos imports HLE não thread-safe |
| Core 1 | worker de áudio PSP: comandos, mixagem e preparação de PCM | Entregar buffers imutáveis ao NDSP; não acessar estruturas guest sem snapshot/lock |
| Core 2 | worker de GE: processar display lists, transformar/decodificar vértices, estado e preparar batches | Não chamar Citro3D nem alterar o framebuffer diretamente na primeira fase; produzir batches imutáveis e ordenados |
| Core 3 | Reservado ao sistema operacional | Não usar |

A divisão acima é um desenho de implementação, não algo já ativado. O New 3DS e o runtime devem ser consultados em tempo de execução para disponibilidade/prioridade; não presumir que todo modelo ou modo oferece os mesmos recursos.

### Fases obrigatórias antes de ativar multicore

1. **Instrumentar a linha de base:** tempo CPU guest, tempo de processamento GE, conversão de vértices, flush, Citro3D, espera de VBlank, mixagem de áudio e ocupação/underruns NDSP.
2. **Definir propriedade:** GE registers, GuestMemory, VRAM/EDRAM, texture cache e display-list queue não podem ser lidos/escritos simultaneamente sem snapshot, ownership ou sincronização explícita.
3. **Fila GE determinística:** produtor guest envia pacotes com sequência monotônica, estado GE copiado, ranges de memória validados e dados de vértice/índice possuídos pelo pacote; worker não guarda ponteiros temporários do guest.
4. **Barreira de frame:** o thread de apresentação só consome batches completos até um fence de frame; nunca apresenta metade de uma display list nem deixa o worker reutilizar VBO ainda em uso.
5. **Áudio independente:** comandos de áudio são convertidos em blocos PCM em buffers duplos/ring buffer; NDSP continua como consumidor. Medir latência e underruns antes/depois.
6. **Ativação gradual:** primeiro worker GE CPU-only; depois áudio worker; por último avaliar se a submissão GPU pode migrar de thread. Não mover contexto Citro3D até comprovar que a API/driver aceita ownership e sincronização nesse thread.
7. **Teste físico obrigatório:** repetir boot, gameplay, transições, streaming e áudio no New 3DS XL. Azahar não substitui validação em hardware.

### Decisão imediata

- Manter o PSPRecomp/P3P3DS integrado como base AOT; a demonstração externa confirma a estratégia, não justifica trocar de codegen.
- Manter o renderizador Ben 10 atual como referência visual até produzir pixels corretos em hardware.
- Priorizar a separação de trabalho CPU do GE e áudio, mas só depois de uma linha de base mensurável.
- Usar a meta de 30 FPS sustentados como primeiro gate de gameplay; 60 FPS continua sendo objetivo para cenas leves e margem futura. O tópico externo mostra que 30 FPS é um alvo realista para LCS/GT no New 3DS, mas não prova que Ben 10 alcançará esse valor.
- O código do conversor de `zzcx88` ainda não estava público no tópico consultado; não há implementação externa disponível para copiar ou integrar diretamente.
