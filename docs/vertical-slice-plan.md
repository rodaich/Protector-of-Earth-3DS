# Plano de ataque: primeiro protótipo 3D jogável

## Objetivo imediato

Entregar um executável 3DS que apresente uma cena 3D real na GPU PICA200, com um personagem provisório controlável, câmera em terceira pessoa, chão, limites de movimento e colisão simples. Essa é a primeira fatia vertical do port, não uma alegação de que os modelos originais já foram convertidos.

## Decisões para ganhar tempo

1. **Não tentar executar o BOOT.BIN diretamente.** Ele contém código MIPS/Allegrex e imports do sistema PSP. O 3DS executa ARM11. Uma tradução binária completa com todos os serviços PSP seria um projeto separado e não é o caminho curto para obter gameplay.
2. **Reimplementar primeiro o loop de jogo em C nativo.** Usar libctru para input/tempo e Citro3D para renderização PICA200.
3. **Substituir temporariamente assets ainda não convertidos.** Geometria procedural simples e materiais de cor permitem validar câmera, coordenadas, colisão e performance sem bloquear no parser R4S/R4M.
4. **Converter assets em paralelo.** Manter ferramentas offline para identificar modelos, texturas, skeletons e animações e alimentar o runtime por formatos intermediários documentados.
5. **Manter New 3DS como alvo de performance inicial**, sem descartar compatibilidade posterior com Old 3DS.

## Ordem de implementação

### Sprint A: cena 3D nativa
- [ ] Citro3D inicializado e render target superior com depth buffer.
- [ ] Shader PICA200 compilado pela CI.
- [ ] Malha procedural de chão e personagem placeholder.
- [ ] Câmera em perspectiva e transformação model-view.
- [ ] Circle Pad/D-pad controlam movimento no plano XZ.
- [ ] START sai; HUD 2D mostra estado e FPS aproximado.
- [ ] Artefato 3DSX publicado e inicialização validada em Azahar.

### Sprint B: primeiro loop de gameplay
- [ ] Ação de ataque e animação procedural simples.
- [ ] Um inimigo placeholder com estados idle/approach/hit.
- [ ] Colisão personagem/inimigo e limites do cenário.
- [ ] Barra de vida e feedback de acerto.
- [ ] Medição de frame time e draw calls.

### Sprint C: recursos reais
- [ ] Confirmar amostras e especificação dos contêineres R4S/R4M.
- [ ] Extrair/decodificar uma malha e uma textura com testes reproduzíveis.
- [ ] Converter para formato intermediário próprio, sem dependência do formato PSP em runtime.
- [ ] Carregar ao menos um recurso real na cena 3DS.
- [ ] Investigar skeleton e animações depois de validar a malha estática.

### Sprint D: vertical slice reconhecível
- [ ] Substituir o placeholder pelo personagem original convertido.
- [ ] Substituir chão/props por cenário convertido.
- [ ] Animações idle/run/attack/hit.
- [ ] Um encontro de combate completo com vitória/derrota e reinício.
- [ ] Testes de estabilidade e performance em New 3DS físico.

## Critérios de aceite

| Marco | Evidência exigida |
|---|---|
| Renderização 3D | Triângulos com depth buffer renderizados por Citro3D, não framebuffer preenchido pela CPU |
| Personagem controlável | Input altera posição no mundo e câmera acompanha |
| Colisão | Teste reproduzível impede atravessar limites e detecta contato |
| Gameplay | Ataque altera estado/vida de um inimigo e há condição de vitória/derrota |
| Asset original | Malha/textura extraída do jogo aparece no runtime |
| Jogável | Cena completa reinicia e roda sem crash em hardware real |

## Riscos que não devem bloquear o protótipo

- O EBOOT.BIN é um contêiner ~PSP; não assumir que está descriptografado.
- O BOOT.BIN é PRX/ELF MIPS; análise de imports/relocations não equivale a um executável convertido.
- Os nomes R4S/R4M ainda não definem seus formatos. Não escrever conversores baseados em suposições.
- A cena placeholder comprova o pipeline gráfico e o loop de gameplay, não fidelidade visual ao jogo.
- Build verde comprova compilação. Inicialização em emulador/hardware e jogabilidade precisam de evidência própria.

## Referência gráfica

A implementação deve seguir os exemplos oficiais de Citro3D do devkitPro, especialmente graphics/gpu/simple_tri e graphics/gpu/textured_cube: shader PICA200, VBO em linear memory, atributos, matrizes de projeção/model-view, render target com depth e C3D_FrameBegin/End.

- https://github.com/devkitPro/3ds-examples/tree/master/graphics/gpu/simple_tri
- https://github.com/devkitPro/3ds-examples/tree/master/graphics/gpu/textured_cube
- https://github.com/devkitPro/citro3d
