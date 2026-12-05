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
