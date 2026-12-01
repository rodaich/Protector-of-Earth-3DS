# Ben 10 New 3DS XL — desempenho e concessões gráficas

## Meta

- **Piso de desempenho desejado: 30 FPS**, orçamento médio de 33,33 ms por frame.
- Prioridade: jogabilidade, controles, colisões, lógica de fases e animações corretas.
- A meta é para o New Nintendo 3DS / New 3DS XL. Não é uma garantia até medir cenas reais do jogo no console.

## Política gráfica

1. Preservar a resolução de saída do LCD superior do New 3DS XL (400×240, orientação de render target tratada pelo Citro3D).
2. Não reduzir a resolução interna automaticamente até existir medição de GPU real e validação de HUD, texto, sprites e efeitos. Uma redução agressiva pode tornar a interface ilegível e não garante ganho proporcional.
3. Preservar depth test, alpha blending, clipping, transparência, texturas de UI e a geometria necessária à jogabilidade.
4. Evitar efeitos pós-processados, filtros adicionais e cópias de framebuffer que não sejam essenciais.
5. Permitir simplificação de efeitos puramente visuais, partículas cosméticas e detalhes de cenário somente depois de identificar seus comandos/recursos no jogo; nunca descartar triângulos aleatoriamente.
6. Sob carga sustentada, mudar texturas filtradas para nearest-neighbour como primeiro fallback. A lógica, a resolução do LCD, a ordem de desenho e o estado de profundidade permanecem inalterados.

## Governor adaptativo

O runner mede o intervalo entre callbacks de VBlank do jogo, em janelas de 30 amostras:
- 2 janelas consecutivas acima de 33,33 ms ativam o modo de desempenho (nearest texture filtering).
- 5 janelas consecutivas abaixo de 28 ms restauram o filtro definido pelo jogo.
- A histerese evita alternância constante perto do limite.
- O relatório registra FPS estimado, último intervalo e quantidade de amostras.

**Importante:** VBlank cadence é uma métrica de ritmo do loop, não um timer de GPU. Ela não substitui temporização de GPU/CPU isolada. A meta de 30 FPS só pode ser confirmada com gameplay real, em várias cenas e no hardware.

## Próximas concessões após profiling real

- Redução de resolução interna com upscale para 400×240, se o backend de transferência e os testes visuais demonstrarem benefício.
- Redução seletiva da densidade de partículas e efeitos de transparência.
- Texturas menores para materiais de cenário, mantendo UI, fontes e personagens na resolução necessária.
- Simplificação de geometria distante por LOD, quando houver dados de distância e limites de malha.
- Perfis selecionáveis: Qualidade, Balanceado e Desempenho, com padrão Balanceado.

Não usar um FPS fixo artificial, pular quadros de simulação, desativar depth/alpha globalmente ou produzir um CIA que apenas pareça iniciar. Primeiro boot, cena renderizada e frame pacing devem ser reportados separadamente.
