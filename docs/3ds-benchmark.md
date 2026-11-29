# Benchmark nativo do Nintendo 3DS

## Objetivo

Fornecer medições reproduzíveis do hardware ARM11 e da apresentação de quadros antes de portar sistemas do jogo PSP. O aplicativo é homebrew nativo e não executa o jogo PSP.

## Testes

1. **CPU:** cinco milhões de iterações de operações inteiras dependentes entre si. O checksum final é exibido para detectar trabalho eliminado ou resultados inconsistentes.
2. **RAM:** 128 cópias de um bloco de 256 KiB (32 MiB transferidos), com leituras de verificação. A taxa exibida é MiB/s.
3. **Framebuffer:** preenchimento dos framebuffers BGR8 superior e inferior, seguido de flush, troca de buffers e VBlank, durante 90 quadros. A taxa inclui sincronização de apresentação, portanto não é uma medida isolada da largura de banda de RAM.
4. **VBlank:** espera de 120 intervalos de VBlank. A saída mostra o tempo médio por quadro e FPS estimado. É uma medida da cadência de apresentação, não de FPS de uma cena 3D.

## Clock e boost

O tempo é medido por `svcGetSystemTick()` e convertido sempre com `SYSCLOCK_ARM11`. Essa é a frequência do contador retornado por essa SVC, inclusive quando o boost de CPU do New 3DS está habilitado. O boost altera a frequência de execução da CPU, não a frequência usada para converter os ticks de `svcGetSystemTick()`. O usuário pode alternar o boost com Y; a solicitação é implementada por `osSetSpeedupEnable()`, destinada ao New Nintendo 3DS. Para resultados comparáveis, mantenha o mesmo modo, console, estado de energia e condições térmicas. Emuladores podem não reproduzir exatamente o comportamento do hardware físico.

## CSV

Cada execução tenta acrescentar uma linha a:

`sdmc:/3ds/ben10_3ds_benchmark.csv`

As colunas incluem timestamp, modo de boost, tempos de CPU/RAM/framebuffer, throughput, checksums, dimensões das telas, tempo médio de quadro e FPS estimado. O diretório `/3ds` deve existir no cartão SD, como normalmente ocorre ao instalar o homebrew.

## Limitações atuais

- Não é um benchmark de GPU Citro3D: o teste de framebuffer usa preenchimento por CPU.
- Não mede shaders, draw calls, texturas, transparência, skeletal animation, áudio ou streaming.
- Não é uma estimativa direta de desempenho do port PSP.
- A taxa de framebuffer inclui sincronização VBlank e custo de troca de buffers.
- A conversão dos ticks usa a frequência fixa documentada para `svcGetSystemTick()` (`SYSCLOCK_ARM11`), não o clock de execução escolhido pelo boost.

## Próxima extensão

Adicionar um teste Citro3D com cena fixa, número controlado de triângulos/draw calls, texturas e overdraw. Esse será o primeiro indicador de desempenho da GPU 3DS para o renderer futuro.


## Correção de temporização após o primeiro teste físico

O primeiro CSV recebido foi gravado com `boost_requested=1`. A implementação inicial dividia os ticks por `SYSCLOCK_ARM11_NEW`, mas `svcGetSystemTick()` continua usando `SYSCLOCK_ARM11`. Portanto, os tempos daquele CSV estavam subestimados por um fator de 3 e os throughputs/FPS superestimados pelo mesmo fator. Corrigindo os valores do registro:

| Métrica | CSV original | Corrigido |
|---|---:|---:|
| CPU | 16,604 ms | 49,812 ms |
| Cópia de RAM | 24,505 ms | 73,515 ms |
| RAM | 1.305,845 MiB/s | 435,282 MiB/s |
| Framebuffer + apresentação | 497,578 ms | 1.492,734 ms |
| Framebuffer | 89,422 MiB/s | 29,807 MiB/s |
| Quadro médio (VBlank) | 5,571 ms | 16,713 ms |
| FPS estimado | 179,49 | 59,83 |

O CSV continha três linhas com medições idênticas, provavelmente por salvar novamente o mesmo resultado com X; elas não representam três execuções independentes. Esses valores corrigidos são uma reinterpretação do arquivo original, não uma nova medição. O próximo build usa a conversão correta e deve ser executado novamente para confirmar os resultados no console.
