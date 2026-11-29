# Roadmap de port para Nintendo 3DS

## Prioridade atual

A prioridade mudou de ferramentas de diagnóstico para obter o primeiro protótipo 3D controlável. O plano detalhado e os critérios de aceite estão em [vertical-slice-plan.md](vertical-slice-plan.md).

### Estado comprovado
- [x] Homebrew C/libctru compila em CI.
- [x] Benchmark nativo de CPU, RAM, framebuffer por CPU e VBlank.
- [x] Scanner de inventário e hashes.
- [x] Análise estrutural de ELF/PRX, imports e NIDs do BOOT.BIN.
- [ ] Renderização 3D real com Citro3D.
- [ ] Personagem placeholder controlável.
- [ ] Câmera, chão e colisão.
- [ ] Primeiro loop de combate.
- [ ] Carregar uma malha/textura original convertida.
- [ ] Vertical slice reconhecível e jogável.

## Estratégia técnica

Não executar o binário MIPS PSP diretamente como se fosse ARM. A rota rápida é reimplementar o loop de jogo em C nativo sobre libctru/Citro3D e converter os recursos originais progressivamente. Placeholders procedurais liberam o trabalho de câmera, controles, colisão e gameplay enquanto os formatos R4S/R4M são investigados em paralelo.

## Fases

1. **Cena 3D nativa:** shader PICA200, VBO, depth buffer, chão, personagem placeholder, câmera em perspectiva e controle por Circle Pad.
2. **Gameplay mínimo:** inimigo, ataque, dano, colisão, HUD, vitória/derrota e reinício.
3. **Assets originais:** identificar e converter uma malha e textura reais, depois skeleton/animações.
4. **Vertical slice:** substituir placeholders, incluir cenário reconhecível e combate completo.
5. **Expansão:** áudio, demais inimigos, fases, salvamento e otimização.

## Evidência e qualidade

| Nível | Significado |
|---|---|
| L0 | Arquivo/sistema identificado |
| L1 | Análise técnica documentada |
| L2 | Código compila |
| L3 | Aplicativo inicializa |
| L4 | Entrada/interação validada |
| L5 | Vertical slice jogável |
| L6 | Validado em hardware |
| L7 | Jogo completo validado |

Não marcar L3/L4/L5/L6 com base apenas em sucesso de compilação. A build atual ainda é benchmark/harness, não um port jogável.
