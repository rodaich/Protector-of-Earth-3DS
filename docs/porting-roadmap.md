# Roadmap de port para Nintendo 3DS

## Estado de referência

A branch `prototype/native-3ds-test-harness` contém um homebrew nativo mínimo em C com libctru e uma workflow GitHub Actions. A CI já produziu artefatos `.3dsx` e `.elf` em execuções anteriores. O teste em Azahar e em hardware físico ainda precisa ser registrado separadamente.

O harness atual é diagnóstico textual em duas telas. Não é ainda uma cena gráfica 2D/3D, não carrega recursos do jogo e não executa código PSP.

## Fase 0: base nativa 3DS

- [x] Criar projeto C/libctru em `3ds-test/`.
- [x] Ler Circle Pad, D-Pad, botões e touchscreen.
- [x] Exibir estado e controles nas telas superior/inferior.
- [x] Compilar `.3dsx` e `.elf` em CI.
- [ ] Registrar teste de inicialização no Azahar.
- [ ] Registrar teste de inicialização em New Nintendo 3DS.
- [ ] Medir FPS, memória e estabilidade em execução prolongada.

## Fase 1: pipeline de análise

- [x] Scanner de inventário e hashes SHA-256 no `poe3ds_builder.py`.
- [x] Reconhecimento inicial de assinaturas comuns.
- [x] Leitura preliminar de cabeçalhos ELF32.
- [ ] Parser robusto de PRX e imports PSP/NIDs.
- [ ] Parser de relocations e símbolos.
- [ ] Comparador EBOOT.BIN/BOOT.BIN.
- [ ] Desassemblagem e mapa de funções.

## Fase 2: recursos

- [ ] Confirmar extração completa e integridade de SYSDIR/USRDIR.
- [ ] Identificar estrutura R4S/R4M com amostras pequenas.
- [ ] Identificar modelos, texturas, animações, mapas e áudio.
- [ ] Criar conversores independentes e testes automatizados.
- [ ] Implementar carregador de recursos convertido no 3DS.

## Fase 3: runtime e engine

- [ ] Escolher arquitetura: reimplementação do engine ou tradução seletiva.
- [ ] Definir modelo de memória, threads e sincronização.
- [ ] Mapear filesystem e save data.
- [ ] Implementar input PSP sobre HID 3DS.
- [ ] Implementar áudio sobre serviço de áudio do 3DS.
- [ ] Implementar renderer usando citro3d (e citro2d para UI quando adequado).
- [ ] Definir limites de memória e streaming para o New 3DS e Old 3DS.

## Fase 4: vertical slice

- [ ] Carregar uma cena pequena e recursos convertidos.
- [ ] Implementar câmera, colisão e animação.
- [ ] Implementar um personagem e um inimigo.
- [ ] Implementar áudio e controles completos da cena.
- [ ] Validar no Azahar e em hardware real.

## Fase 5: expansão

- [ ] Completar sistemas de gameplay.
- [ ] Otimizar CPU, GPU, memória e I/O.
- [ ] Implementar progresso e salvamento.
- [ ] Testar fases, transições e estabilidade.
- [ ] Definir critérios de conclusão para uma versão jogável.

## Critérios de evidência

| Nível | Significado |
|---|---|
| L0 | Arquivo ou sistema identificado |
| L1 | Análise técnica documentada |
| L2 | Código compila |
| L3 | Aplicativo inicializa |
| L4 | Entrada/interação validada |
| L5 | Vertical slice jogável |
| L6 | Validado em hardware |
| L7 | Jogo completo validado |

Nunca marcar L3/L4/L5/L6 com base apenas em sucesso de compilação.
