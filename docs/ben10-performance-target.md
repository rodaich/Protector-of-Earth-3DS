# Ben 10 New 3DS XL — desempenho e concessões gráficas

## Metas oficiais
- **Meta principal: 60 FPS**, orçamento médio de 16,67 ms por frame.
- **Piso mínimo: 30 FPS sustentados**, orçamento médio de 33,33 ms por frame.
- A medição deve ocorrer em gameplay real no New Nintendo 3DS / New 3DS XL; compilação ou harness não comprovam desempenho.
- Prioridade: jogabilidade, controles, colisões, lógica de fases e animações corretas.

## Política gráfica
1. Preservar a saída do LCD superior do New 3DS XL (400×240).
2. Não reduzir resolução interna antes de medir gargalos CPU/GPU e validar HUD, texto, sprites e efeitos.
3. Preservar depth test, alpha blending, clipping, transparência, texturas de UI e geometria necessária à jogabilidade.
4. Evitar pós-processamento, filtros adicionais e cópias de framebuffer desnecessárias.
5. Simplificar apenas efeitos cosméticos e detalhes identificados como dispensáveis; nunca descartar triângulos aleatoriamente.
6. Sob carga sustentada abaixo de 60 FPS, ativar nearest-neighbour nas texturas filtradas como primeiro fallback.
7. Se a medição ficar abaixo de 30 FPS por duas janelas consecutivas, registrar a violação; não fingir FPS nem pular quadros de simulação.

## Governor adaptativo
O runner mede intervalos entre callbacks VBlank em janelas de 30 amostras:
- 2 janelas acima de 16,67 ms ativam o modo de desempenho.
- 5 janelas abaixo de 15,5 ms restauram o filtro solicitado pelo jogo.
- 2 janelas acima de 33,33 ms marcam violação do piso de 30 FPS.
- Uma janela abaixo de 32 ms limpa o indicador de violação mínima.
- O relatório ge-calibration-report.txt registra meta de 60 FPS, piso de 30 FPS, FPS estimado, último intervalo, amostras, modo de desempenho e violação do piso.

**Limitação:** VBlank cadence mede o ritmo do loop, não o tempo isolado da GPU. Confirmação de 60/30 FPS exige profiling CPU/GPU e gameplay real em várias cenas no console.

## Concessões após profiling real
- Redução de resolução interna com upscale para 400×240, se backend e testes visuais demonstrarem benefício.
- Redução seletiva de partículas e transparências cosméticas.
- Texturas menores para cenário, preservando UI, fontes e personagens.
- LOD de geometria distante quando houver dados de distância e limites de malha.
- Perfis Qualidade, Balanceado e Desempenho, com padrão Balanceado.

Não usar FPS fixo artificial, não pular quadros de simulação e não desativar depth/alpha globalmente. Reportar separadamente compilação, inicialização, primeira cena, gameplay e frame pacing.
