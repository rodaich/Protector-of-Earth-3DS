# Benchmark nativo do Nintendo 3DS

## Objetivo

Fornecer medições reproduzíveis do hardware ARM11 e da apresentação de quadros antes de portar sistemas do jogo PSP. O aplicativo é homebrew nativo e não executa o jogo PSP.

## Testes

1. **CPU:** cinco milhões de iterações de operações inteiras dependentes entre si. O checksum final é exibido para detectar trabalho eliminado ou resultados inconsistentes.
2. **RAM:** 128 cópias de um bloco de 256 KiB (32 MiB transferidos), com leituras de verificação. A taxa exibida é MiB/s.
3. **Framebuffer:** preenchimento dos framebuffers BGR8 superior e inferior, seguido de flush, troca de buffers e VBlank, durante 90 quadros. A taxa inclui sincronização de apresentação, portanto não é uma medida isolada da largura de banda de RAM.
4. **VBlank:** espera de 120 intervalos de VBlank. A saída mostra o tempo médio por quadro e FPS estimado. É uma medida da cadência de apresentação, não de FPS de uma cena 3D.

## Clock e boost

O tempo é medido por `svcGetSystemTick()`. Com boost solicitado, a conversão assume `SYSCLOCK_ARM11_NEW`; sem boost, assume `SYSCLOCK_ARM11`. O usuário pode alternar o boost com Y. A solicitação de boost é implementada por `osSetSpeedupEnable()`, que é destinada ao New Nintendo 3DS. Para resultados comparáveis, mantenha o mesmo modo, console, estado de energia e condições térmicas. Emuladores podem não reproduzir exatamente o comportamento de clock do hardware físico.

## CSV

Cada execução tenta acrescentar uma linha a:

`sdmc:/3ds/ben10_3ds_benchmark.csv`

As colunas incluem timestamp, modo de boost, tempos de CPU/RAM/framebuffer, throughput, checksums, dimensões das telas, tempo médio de quadro e FPS estimado. O diretório `/3ds` deve existir no cartão SD, como normalmente ocorre ao instalar o homebrew.

## Limitações atuais

- Não é um benchmark de GPU Citro3D: o teste de framebuffer usa preenchimento por CPU.
- Não mede shaders, draw calls, texturas, transparência, skeletal animation, áudio ou streaming.
- Não é uma estimativa direta de desempenho do port PSP.
- A taxa de framebuffer inclui sincronização VBlank e custo de troca de buffers.
- A frequência usada para converter ticks é a frequência do modo solicitado. Confirme o modo de boost no New 3DS físico antes de comparar números entre modelos.

## Próxima extensão

Adicionar um teste Citro3D com cena fixa, número controlado de triângulos/draw calls, texturas e overdraw. Esse será o primeiro indicador de desempenho da GPU 3DS para o renderer futuro.
