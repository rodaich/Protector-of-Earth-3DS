# Ben 10 PSP2CTR — instruções para continuar com Claude

## Objetivo
Continuar o projeto de portabilidade nativa de **BEN 10: Protector of Earth (PSP)** para **New Nintendo 3DS XL**. Não é conversão de ISO para CIA. O alvo é executar o código MIPS/Allegrex original por um runtime compatível, com renderer PSP GE → Citro3D/PICA200.

## Estado confirmado
- Repositório: https://github.com/rodaich/Protector-of-Earth-3DS
- Branch de trabalho: `builder/ben10-native-builder`
- PR: https://github.com/rodaich/Protector-of-Earth-3DS/pull/2
- Commit de referência ao gerar este pacote: `3c3b26430b6b2cd7e3fc5cf0ddd74787a273d71a`
- Usuário possui New Nintendo 3DS XL com Luma3DS.
- devkitPro/devkitARM instalados no PC Windows.
- Harness homebrew 3DS já foi compilado e executado no console. O harness é apenas teste de UI/comandos, NÃO é o jogo.
- A build Windows do Builder e testes PSPRecomp/harness passaram no último CI registrado.
- Nenhum CIA jogável do Ben 10 foi validado.

## Arquitetura existente
1. `runtime/ben10/allegrex_core.*`: interpretador Allegrex, CP0/erros/branch delay.
2. `runtime/ben10/psp_memory.*`: mapa PSP RAM/VRAM/scratchpad e aliases KSEG.
3. `runtime/ben10/psp_machine.*`: carregamento PT_LOAD em lote e pacote B10P.
4. `tools/psp_prx_inspect.py`: análise ELF/PRX, tabelas import/export e syscall bindings.
5. `tools/psp_prx_loader.py`: relocations PRX e relatório de imagem relocada.
6. `tools/resolve_psp_nids.py`: candidatos NID usando catálogo versionado, sem criar handlers automaticamente.
7. `runtime/ben10/psp_runtime_extensions.*`: primeira camada experimental de resolver HLE, scheduler cooperativo, aritmética VFPU e ponte de primitivas GE.
8. `3ds-test/source/poe_ge_*`: módulos de auditoria/execução de display lists, estado, atributos, transformações, clipping e montagem de primitivas, com testes host.
9. `third_party/psp-nid-db/`: catálogo XML de NIDs com licença incluída. NID global não prova identidade de biblioteca/firmware.

## Dados do executável do usuário
- Título: BEN 10: Protector of Earth
- DISC_ID: ULUS10307
- Versão: 1.01
- EBOOT.BIN: 1,419,872 bytes
- SHA-256 EBOOT: `0bf66b5aee4c74f03e31739a5520b65f11ae79c7ba083ac358d8702f50bcadec`
- BOOT.BIN SHA-256 informado anteriormente: `054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee`
- Validação anterior do BOOT.BIN: 38.312 relocations aplicadas, 0 unsupported e 0 invalid; entry reportado `0x088994D4`. Isso foi diagnóstico de relocations, não prova de boot.
- O arquivo BOOT.BIN/EBOOT.BIN original não está incluído neste pacote. Solicitar ao usuário o relatório/arquivo quando uma tarefa depender de análise do binário real. Não inventar imports reais.

## Formato B10P
- `tools/pack_psp_runtime.py` gera B10P v1 a partir do relatório de imagem relocada.
- `PspMachine::load_module_package(data,size,stack_pointer)` valida cabeçalho, descritores, limites e encaminha PT_LOAD ao batch loader.
- O empacotador verifica contagem de relocations, GP mapeado, tamanhos e SHA-256.
- B10P é pacote de segmentos relocados para memória de convidado, não executável independente, não emulador, não CIA e não prova de jogabilidade.
- Load base, ABI de inicialização do módulo, imports, stack e estado PSP real ainda precisam ser validados.

## Atualização GE integrada (2026-12-01)
- Integrado o arquivo poe_ge_matrix_integration.zip fornecido pelo usuário: comandos WORLD/VIEW/PROJ/TGEN/BONE decodificados, matrizes 4x3/4x4 e dirty/overflow diagnostics.
- O executor pode disparar o pipeline CPU em PRIM triangular e agrega contadores de vértices/triângulos; leitura de memória PSP e callback de triângulo continuam sendo fornecidos pelo runtime.
- Pesos PSP são decodificados como unsigned: u8 / 128 e u16 / 32768.
- Skinning CPU aplica até oito matrizes bone a posição e normal antes de MVP. A ordem segue a documentação PPSSPP, mas a precisão GE float24 ainda não foi reproduzida bit a bit.
- Testes host incluem blend de duas bones, matrix state, executor->PRIM e clipping.
- Isso ainda não é backend Citro3D e não demonstra gameplay real.
- Validação confirmada em commits anteriores: PSPRecomp e Windows Builder passaram em e567d89; consulte os workflows da branch para o commit mais recente.
## Requisitos de interface 3DS
- Tela superior: gameplay sem HUD sobreposto.
- Tela inferior: vida, energia, contadores/recursos e seletor circular do Omnitrix.
- Preservar o harness funcional e não substituir o jogo por uma demo.
- O HUD final deve receber dados do estado real do jogo, nunca valores simulados.

## Próximas tarefas obrigatórias (na ordem)
1. **Imports/NIDs reais:** analisar BOOT.BIN do usuário com `psp_prx_inspect.py`; exportar inventário por biblioteca/NID/stub/syscall. Comparar nomes candidatos com PSPSDK/PPSSPP, registrar proveniência, versão e confiança. Não resolver NID apenas pelo nome global.
2. **HLE:** selecionar somente imports efetivamente presentes no executável e necessários no caminho de boot. Implementar handlers com ABI, estruturas de memória, códigos de erro e semântica corretos. Imports desconhecidos devem parar com diagnóstico claro; nunca retornar sucesso genérico.
3. **Threads:** integrar scheduler com contexto completo da CPU (GPR, HI/LO, PC, delay slot, CP0 e estado VFPU), stacks e continuations. O scheduler isolado atual não troca contexto de CPU e não substitui ThreadMan. Respeitar callbacks e chamadas bloqueantes.
4. **VFPU:** implementar decodificador Allegrex VFPU com mapeamento real de registradores, prefixes S/T/D, swizzles, operações escalares/vetoriais/matrizes e flags/saturação conforme PSP. Adicionar testes por opcode e fixtures independentes.
5. **GE → PICA200:** implementar through-mode, texgen/TGEN e estado scissor/depth; decodificar texturas/CLUT, filtros, wrap, combiners, blend/depth/culling; criar submissão Citro3D e validar capturas de referência.

## Regras de engenharia
- Antes de editar, inspecionar os arquivos e testes atuais; não sobrescrever implementações existentes por versões simplificadas.
- Preferir mudanças pequenas, testáveis, com testes host e CI.
- Compilar Windows Builder, PSPRecomp e harness 3DS. Registrar resultados e logs reais.
- Não afirmar “funciona” por mera compilação. Separar: compilado, teste host, boot em hardware, gameplay.
- Não marcar build CIA/3DSX como jogável sem executar o jogo no New 3DS XL.
- Não remover, quebrar ou substituir o harness que o usuário já testou.
- Preservar copyright: não incluir ROM/ISO/BOOT.BIN/EBOOT.BIN nem assets proprietários do usuário. O usuário deve fornecer seus arquivos localmente.
- Não fabricar código de jogo, imports, resultados, arquivos ou métricas.
- Atualizar documentação e PR #2 com limitações e evidências.

## Primeira ação recomendada
Faça uma auditoria de consistência do branch e dos testes; rode os workflows; depois trabalhe no pipeline que transforma o relatório real do `psp_prx_inspect.py` em um manifesto de imports por biblioteca/NID/syscall, com status de resolução e lista de handlers ainda não implementados. Se o binário/relatório do BOOT.BIN não estiver disponível, deixe o pipeline pronto e peça esse artefato ao usuário em vez de inventar dados.
