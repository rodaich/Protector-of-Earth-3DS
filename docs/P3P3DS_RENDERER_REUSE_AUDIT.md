# Auditoria de reaproveitamento P3P3DS / Ben10 PSP2CTR

Data da auditoria: 2026-12-05

## Estado encontrado no repositório

O submódulo `third_party/P3P3DS` já aponta para `rodaich/p3pfork`, branch `upstream-root`, commit `4171959494be9cf887a831c00a41ffc39b9bd259`. Esse snapshot já contém:

- `platform/3ds/gpu_renderer.cpp/.hpp`: backend PICA200 completo do P3P3DS.
- `core/src/ge/geometry.cpp`: decodificação de vértices, texturas swizzled, CLUT e formatos de texel.
- `platform/3ds/main.cpp`: worker gráfico opcional no core 2 e fila assíncrona.
- `docs/3DS_PLATFORM.md`: arquitetura, medições e limitações do backend.

O CMake raiz do Ben 10 importa seletivamente `P3P3DS_CORE_SOURCES` para os serviços HLE genéricos e exclui o agregador específico de Persona 3. Ele **não** compila `platform/3ds/gpu_renderer.cpp`; a renderização do Ben 10 continua no backend próprio `3ds-test/source/poe_ge_citro3d.c`. Portanto, ter o renderer upstream no submódulo não significa que suas otimizações já estejam ativas no jogo Ben 10.

Há reaproveitamento parcial do front-end GE: `PspGeHleTextureCache` usa `p3p3ds::ge::vertex_layout`, `draw_is_textured` e `texture_info`, mas a expansão dos pixels é feita por `poe_ge_texture_decode_ex` do Ben 10, não pela rotina de decodificação do upstream. A lista `P3P3DS_CORE_SOURCES` também já compila `core/src/ge/async_renderer.cpp`; porém o runner Ben 10 não instancia `AsyncRenderer` nem cria o worker gráfico do P3P3DS.

## O que mudou no upstream entre 0.2.3 e 0.3.0

- **0.2.3:** removeu flush de cache do heap linear inteiro (12 MiB) a cada frame, pulou apresentações de frames inalterados, corrigiu vazamento de display lists e passou a dividir o tempo por subsistema. O próprio release observou que o ganho no hardware ainda precisava ser medido.
- **0.2.8:** reduziu mudanças redundantes de estado da GPU e combinou draws consecutivos.
- **0.2.9:** adicionou cache de vértices de modelos e agrupamento mais agressivo de draws.
- **0.3.0:** transferiu preparação e submissão gráfica para um worker no segundo núcleo do New 3DS. O projeto relata 28–30 FPS em áreas externas e 16–25 FPS em batalha no New 2DS XL de teste; não é uma garantia de desempenho para Ben 10.

Referências:
- https://github.com/endercodezz/P3P3DS/releases/tag/v0.2.3
- https://github.com/endercodezz/P3P3DS/releases/tag/v0.3.0
- https://github.com/endercodezz/P3P3DS/blob/master/platform/3ds/gpu_renderer.cpp
- https://github.com/endercodezz/P3P3DS/blob/master/core/src/ge/geometry.cpp
- https://github.com/endercodezz/P3P3DS/blob/master/platform/3ds/main.cpp
- https://github.com/endercodezz/P3P3DS/blob/master/docs/3DS_PLATFORM.md

## Correção portada nesta branch

O renderer Ben 10 já fazia `GSPGPU_FlushDataCache(vbo, bytes_usados)`, mas ainda chamava `C3D_FrameEnd(0)`. Isso não reproduzia a otimização upstream: `C3D_FrameEnd(0)` pode provocar flush do heap linear inteiro. Agora o código usa `C3D_FrameEnd(GX_CMDLIST_FLUSH)`, depois de limpar explicitamente apenas os vértices usados. O mock de GPU verifica esse flag.

Também foram adicionados:
- oito modos configuráveis de orientação e padrão visual dos quatro cantos;
- profundidade mapeada estritamente dentro do intervalo de clipping;
- profiling de conversão, estado, flush e espera em `C3D_FrameEnd`;
- controle de calibração pela tecla R, sem enviar R ao jogo enquanto a calibração estiver habilitada.

## Próximas otimizações: ordem segura

1. **Primeiro obter imagem real:** compilar `POE_GE_DIAGNOSTIC_ORIENTATION=1`, fixar o modo correto no hardware e registrar foto + `boot-report.txt`.
2. **Decodificação de texturas:** comparar `poe_ge_texture.c` com `core/src/ge/geometry.cpp`. O upstream contempla swizzle PSP, CLUT, RGB565, RGBA5551, RGBA4 e RGBA8; portar só funções independentes e validar com texturas conhecidas e hashes.
3. **Cache de estado e batching:** o upstream usa versão de estado GE, alvo/frame e assinatura da textura para decidir quando draws podem ser agrupados. Não basta comparar bytes de `PoeGeState` (padding e ponteiros podem tornar isso incorreto). A versão Ben 10 precisa de uma chave explícita e flush em qualquer mudança de estado, textura, alvo, sincronização ou escrita CPU em EDRAM.
4. **Frames repetidos:** só pular apresentação quando endereço, formato e versão do framebuffer forem idênticos. Não pular frames apenas porque não houve draw novo.
5. **Segundo núcleo:** só depois da imagem estável. Exige fila assíncrona ordenada, snapshots/ownership da memória guest, barreiras em sync/readback e garantia de que todas as chamadas Citro3D ocorram no mesmo worker. Não mover isoladamente `on_vblank` ou `C3D_FrameBegin/End`.
6. **Áudio/HLE:** implementar ATRAC3+ e SAS em trilhas separadas; os leads de PC são referências semânticas, não substitutos de uma implementação 3DS validada.

## Licenças e limites de reaproveitamento

- **P3P3DS:** MIT no código original; manter avisos de copyright/licença em trechos reaproveitados. Dependências de terceiros conservam suas próprias licenças.
- **highcmd / SSX On Tour PSP Recomp:** GPL-2.0-or-later, com referências a PPSSPP também GPL. Usar como referência de semântica HLE/áudio; não copiar código para o runtime MIT sem decisão explícita de relicenciamento e revisão de obrigações.
- **FFmpeg ATRAC3+:** o decoder `libavcodec/atrac3plus.c` identifica LGPL-2.1-or-later e depende de infraestrutura libavcodec/libavutil. Extrair um subconjunto não remove automaticamente as obrigações LGPL nem suas dependências.
- **citro3d:** Zlib.
- **picasso:** MIT.
- **fuc-recomp:** o repositório informa que o código original é MIT e que PPSSPP não está bundled; nesta auditoria não foi localizado/validado um componente ATRAC/PMF standalone específico para portar. Tratar a referência de mídia como lead pendente, não como decoder pronto.

Nenhuma implementação de ATRAC, SAS ou worker gráfico de segundo núcleo foi copiada nesta etapa. A prioridade é validar pixels no New 3DS XL antes de ampliar a arquitetura.


## 2026-12-05 — Architecture decision: asynchronous GE worker, main-thread PICA presentation

The pinned P3P3DS submodule already contains a reusable implementation that should be preferred over a second custom GE queue:

- `core/src/ge/async_renderer.cpp` and `core/include/p3p3ds/ge/async_renderer.hpp` implement a bounded single-producer/single-consumer byte ring with acquire/release publication, snapshots of GE registers and CLUT, ordered draw/transfer/sync records, queue-full wait accounting, worker busy accounting, and a synchronous fallback when the worker hook cannot start.
- `GeManager::pump()` preserves GE ordering and invokes `sync()`; the explicit PSP GE wait path invokes `drain()`. This is the intended overlap model: GE work can progress while the guest CPU runs, and guest-visible GE waits fence the worker.
- The current Ben 10 runtime does **not** instantiate `AsyncRenderer`. It installs `PspGeHleRenderer` directly. Therefore the existing reusable worker is available in the pinned source but is not yet active in the game.

### Required integration boundary

Do not simply wrap the current `PspGeHleRenderer` in `AsyncRenderer` and move it to another core. Its current state callback (`psp_ge_c3d_hle_state_callback`) calls Citro3D texture/state functions, so invoking it from the worker would violate the intended presentation ownership and risk unsafe Citro3D/GSP access.

The safe integration is:

1. Instantiate P3P3DS `AsyncRenderer` around a CPU-only GE preparation backend, with a New 3DS native worker hook and a synchronous fallback.
2. In the worker, snapshot the decoded `PoeGeState`, decoded texture RGBA bytes/hash, and converted triangle vertices into immutable per-draw batches. The worker must not call Citro3D or write the live Citro3D VBO.
3. Publish complete batches through a bounded SPSC handoff with monotonically increasing sequence/frame IDs. Preserve GE list order; a queue overflow must apply back-pressure or use the synchronous fallback, never silently drop game geometry.
4. On the main/presentation thread, consume only complete batches, bind/upload textures and apply state, append vertices to the frame VBO, and present only after the frame fence confirms all batches for that frame are complete.
5. Keep the GE worker's existing guest-memory lifetime contract: GE wait/drain fences must complete before the guest can reuse vertex/index/texture memory. Do not copy raw guest pointers into a second queue that outlives the GE worker fence.
6. Add deterministic host tests for ordering, state/CLUT snapshots, queue wrap/full behavior, frame fences, shutdown, fallback, and no partial-batch presentation.

### Audio separation

The current NDSP callback submits PCM directly from the PSP runtime thread. A bounded PCM handoff should be added before moving audio work to its own worker. The worker may prepare/resample/mix PCM; NDSP buffer submission must have one serialized owner. Track submitted/dropped frames, queue-full events, peak occupancy, worker time, and NDSP enqueue time. Never share the current `ndspWaveBuf` ring unsafely between producer and consumer.

### Measurement gates

- Baseline: current synchronous GE and audio path with wall-time, renderer phase, VBO overflow, NDSP enqueue and queue occupancy metrics.
- GE worker: compare CPU-side GE preparation time, worker busy time, queue wait/back-pressure, and frame pacing against baseline.
- Audio worker: compare PCM preparation cost and dropped/underrun frames.
- Hardware acceptance: boot and gameplay on physical New Nintendo 3DS XL, first stable 30 FPS; pursue 60 FPS only after the 30 FPS floor is stable. Host mocks and CI builds are not hardware evidence.

This architecture uses the public P3P3DS worker design as the reference; it does not rely on unavailable private converter source.


## 2026-12-05 — First implementation landed

The following implementation slice is now committed on `builder/ben10-native-builder`:

- Ben 10 installs the pinned P3P3DS `AsyncRenderer` around its CPU GE renderer. The New 3DS worker is requested on processor 2; failed worker creation retains P3P3DS' synchronous fallback.
- GE state callbacks and triangle conversion now build CPU-side draw batches. Texture bytes, state and triangle vertices are copied into batch-owned storage; Citro3D is no longer called by those GE worker callbacks.
- The VBlank/presentation path enqueues a GE sync, drains the worker, then applies complete batches on the main thread before ending the Citro3D frame.
- The CIA RSF now grants Core 2 access and allows processors 0 and 2. This is required for the requested New 3DS worker and should be reviewed if packaging for a different target.
- Audio PCM now enters a bounded 32-chunk handoff. When APT grants the system-core CPU time slice, a worker on processor 1 owns NDSP submission; if worker creation fails, the previous synchronous submission path is retained.
- Runtime report now records GE worker records/draws, drain and queue wait ticks, worker busy ticks, published/presented batch counts, audio queue occupancy, PCM drops and worker/enqueue time.

### Known validation boundary

These commits implement the first asynchronous pipeline, but they are not yet a hardware-validated release. CI must compile the ARM11 runner and packaging, and the New Nintendo 3DS XL must confirm the Core 1/Core 2 thread creation permissions, Citro3D presentation, audio continuity, queue pressure, and frame pacing. The GE batches are currently held in a CPU-side deque until the VBlank fence; profiling must confirm its memory/latency behavior under the actual title. If a worker cannot start, the renderer/audio path deliberately falls back to synchronous operation.
