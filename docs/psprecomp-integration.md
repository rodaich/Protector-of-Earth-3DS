# Integração do PSPRecomp para Ben 10: Protector of Earth

**Branch:** `integration/psprecomp-ben10-foundation`  
**Alvo:** `ULUS10307` — Ben 10: Protector of Earth (PSP)  
**Referência técnica:** [P3P3DS](https://github.com/endercodezz/P3P3DS) e o framework `recomp/PSPRecomp` mantido dentro dele.

## Decisão de arquitetura

Reutilizar o **framework genérico PSPRecomp** como base de análise e geração AOT Allegrex/MIPS, e portar/adaptar seletivamente os serviços PSP que forem exigidos pelo Ben 10. Não copiar o perfil Persona 3 Portable nem tratar o runtime P3P3DS como emulador universal.

O P3P3DS documenta estes blocos reutilizáveis:

- parser ELF32 e análise de código Allegrex;
- análise de fluxo de controle e geração AOT em unidades C++;
- runtime de memória e fallback interpretado;
- contratos HLE de kernel/serviços PSP;
- execução de display lists GE com interface de renderer;
- backend New 3DS baseado em libctru/Citro3D e pipeline de áudio NDSP.

O framework PSPRecomp está sob MIT no repositório de referência. Antes de vendorizá-lo, preservar o arquivo de licença, registrar o commit upstream exato e revisar os patches locais do P3P3DS. O runtime, perfil, scripts, assets e patches específicos de Persona não são dependências transferíveis automaticamente.

## Mapeamento para este projeto

| Componente P3P3DS / PSPRecomp | Plano Ben 10 | Estado nesta etapa |
|---|---|---|
| ELF32/Allegrex decoder + analyzer | Base para análise do executável ULUS10307 | PSPRecomp pinned integrado e compilado no host; análise AOT do jogo ainda precisa de validação |
| AOT code generator | Gerar unidades nativas ARM11 a partir do ELF validado | Bloqueado até obter ELF MIPS descriptografado e validado |
| PRX relocation/import support | Adaptar parser e resolver relocations/NIDs reais do jogo | Loader próprio aplica 38.312/38.312 relocations do BOOT.BIN em imagem diagnóstica; load base provisório. Auditoria de imports executada |
| PSP HLE kernel | Implementar apenas imports e comportamentos observados no Ben 10 | Core reutilizável P3P3DS compilado sem o agregador Persona 3; 136 correspondências upstream candidatas, 7 handlers nativos Ben 10 compilados, 46 imports ainda sem handler e 6 entradas P3P específicas excluídas; o ModuleMgr P3P também fica fora |
| VFS / UMD ISO9660 | Reutilizar a ideia de VFS; conectar aos leitores ISO existentes | Parcial: há leitor ISO e extração de recursos, não um VFS PSP runtime |
| GE command executor | Adaptar comandos efetivamente emitidos pelo Ben 10 | Ainda sem captura/traço de display lists |
| Software renderer de referência | Usar como oráculo para validar comandos e estados GE | Não integrado |
| Citro3D / PICA200 | Backend 3DS; separar resolução PSP 480×272 da composição 3DS | Existe harness Citro3D, mas não renderer GE equivalente |
| NDSP | Saída de áudio quando codec/framing e mixer forem conhecidos | R4S ainda sem codec confirmado |
| Builder ISO → AOT → 3DSX | Evoluir o builder Windows existente após existir pipeline host reproduzível | O builder atual ainda é analisador/extrator |

## Perfil inicial do jogo

O perfil Ben 10 deve ser independente do perfil P3P:

- Nome: `Ben 10: Protector of Earth`
- Disc ID: `ULUS10307`
- Versão reportada: `1.01`
- PSP system version reportada: `3.51`
- EBOOT.BIN reportado: `1,419,872 bytes`
- SHA-256 reportado do EBOOT.BIN: `0bf66b5aee4c74f03e31739a5520b65f11ae79c7ba083ac358d8702f50bcadec`

O relatório anterior classificou o EBOOT.BIN como contêiner PSP PRX sem estado de descriptografia confirmado. Separadamente, o BOOT.BIN disponível na branch de pesquisa é um ELF32 little-endian EM_MIPS ET_SCE_PRX válido. O novo loader processa as 38.312 relocations do BOOT.BIN de referência e grava imagens PT_LOAD diagnósticas; o load base ainda é provisório e não foi validado em hardware. Isso permite avançar na análise, mas não torna o módulo executável no 3DS.

## Sequência de integração

### Gate 0 — Proveniência e licença
1. Fixar um commit específico do PSPRecomp upstream.
2. Confirmar que o código importado pertence ao framework MIT e separar patches do P3P.
3. Preservar LICENSE, atribuições e um inventário de arquivos modificados.
4. Não importar binários, assets, patches ou dados de Persona 3 Portable.

### Gate 1 — Entrada executável
1. Alimentar o ELF validado ao analisador PSPRecomp.
2. Comparar entry point, segmentos, seções, símbolos e relocations com `tools/inspect_psp_binary.py`.
3. Registrar relocations suportadas, não suportadas e imports PSP com seus NIDs.
4. Rejeitar a geração AOT quando o ELF estiver criptografado, truncado ou com relocations essenciais sem resolução.

### Gate 2 — Primeiro AOT verificável no PC
1. Criar o perfil `ben10` sem alterar o perfil genérico.
2. Gerar uma pequena unidade de código e compilar no host.
3. Validar instruções Allegrex com testes unitários e comparação de estado/saídas com um interpretador de referência.
4. Só então escalar para o corpus completo, particionado em translation units para limitar RAM do compilador.

### Gate 3 — Runtime PSP mínimo
1. Extrair a lista real de imports do Ben 10.
2. Implementar HLE por contrato e evidência: memória, threads, timers, I/O, controlos e módulos que o jogo realmente importar.
3. Implementar VFS para `umd0:` / `ms0:` conforme as chamadas observadas.
4. Instrumentar chamadas não suportadas com NID, argumentos e callsite; não retornar sucesso fictício.

### Gate 4 — GE e New 3DS
1. Capturar display lists e estado GE do primeiro frame reproduzível.
2. Validar primeiro no renderer de referência no PC.
3. Adaptar comandos, texturas, render targets, blending, depth e transformações ao PICA200/Citro3D.
4. Medir memória, frame time e sincronização no New 3DS XL real e no Azahar; não inferir desempenho a partir de outro jogo.

### Gate 5 — Experiência Ben 10
A composição final não deve copiar a apresentação de Persona 3 Portable. Requisitos deste projeto:
- tela superior: gameplay 3D, sem HUD;
- tela inferior: vida, energia/recursos e seletor circular Omnitrix;
- controles PSP mapeados para Circle Pad, D-Pad, botões e gatilhos do 3DS;
- áudio via NDSP somente após codec e sincronização validados.

## Restrições e critérios de aceite

- O P3P3DS é um projeto específico de Persona 3 Portable; seus números de FPS, consumo de memória e cobertura de HLE não são previsões para Ben 10.
- A semelhança de plataforma (PSP Allegrex → New 3DS ARM11/PICA200) não garante que o Ben 10 use os mesmos imports, instruções VFPU, formatos gráficos ou padrões de sincronização.
- Nenhuma fase será marcada como jogável apenas porque o 3DSX inicia ou porque uma malha candidata aparece no visualizador.
- Um marco AOT só é aceito com ELF de entrada identificado por hash, relatório de relocations/imports, build host reproduzível e teste de equivalência.
- Um marco gráfico só é aceito com frame/cena de referência comparável e documentação dos comandos GE ainda não suportados.

## Referências consultadas

- [P3P3DS README / arquitetura e workflow](https://github.com/endercodezz/P3P3DS)
- [PSPRecomp README](https://github.com/endercodezz/P3P3DS/tree/master/recomp/PSPRecomp)
- [PSPRecomp CMakeLists.txt](https://github.com/endercodezz/P3P3DS/blob/master/recomp/PSPRecomp/CMakeLists.txt)
- [PSPRecomp LICENSE (MIT)](https://github.com/endercodezz/P3P3DS/blob/master/recomp/PSPRecomp/LICENSE)
- [Guia de plataforma New 3DS do P3P3DS](https://github.com/endercodezz/P3P3DS/blob/master/docs/3DS_PLATFORM.md)

## Trabalho executável já iniciado nesta branch

- O inspetor `tools/inspect_psp_binary.py` agora valida o índice e o tipo da section-name string table, exige que a tabela de símbolos aponte para uma `SHT_STRTAB` e rejeita nomes de símbolos sem terminador NUL.
- Foi acrescentada a suíte `windows-recompiler/tests/test_psp_binary.py` com ELF32 sintético para testar leitura de símbolo e rejeição de tabelas/nomes malformados.
- A execução do workflow `Test Windows ISO recompiler` para esta alteração confirmou os testes unitários e a compilação Python; o empacotamento EXE ainda está sendo finalizado no momento desta atualização.
- Isso melhora a porta de entrada para análise de um ELF descriptografado. Não implementa decriptação, parser completo de PRX, resolução de NIDs nem geração AOT.


## Evidência do executável principal fornecida para análise

O relatório de auditoria do conjunto ULUS10307 identifica `PSP_GAME/SYSDIR/BOOT.BIN` como ELF32 little-endian MIPS, com tipo ELF decimal `65440` (`0xFFA0`, perfil PSP PRX), entry point `611540` (`0x95594`) e dois segmentos `PT_LOAD`:
- segmento 1: VMA `0x00000000`, 1.101.544 bytes em arquivo/memória;
- segmento 2: VMA `0x0010C9A8`, 8.276 bytes em arquivo e 664.928 bytes em memória.

Isso é uma descoberta mais útil do que a assinatura PRX isolada do EBOOT: há um ELF MIPS estruturado no BOOT.BIN que pode alimentar a próxima etapa de análise. Contudo, o relatório atual não encontrou tabela de símbolos nem relocations, e o tipo `ET_SCE_PRX` não equivale a um ELF `ET_EXEC` pronto para execução. O pipeline ainda precisa validar imports/NIDs, relocations e inicialização PSP antes de qualquer AOT confiável. O EBOOT.BIN principal continua registrado como contêiner `~PSP` sem estado de descriptografia confirmado.

O inspetor agora nomeia explicitamente o tipo `ET_SCE_PRX`, separa a presença de segmentos de `execution_ready` e não promove um PRX relocável a executável pronto.


## Atualização de implementação — 30/11/2026

- `tools/psp_prx_loader.py` implementa carregamento de segmentos PT_LOAD, zero-fill de BSS e aplicação conservadora de relocations MIPS PSP.
- A validação reproduzível com o BOOT.BIN de referência confirmou 38.312/38.312 relocations processadas, zero tipos não suportados e zero alvos inválidos. O entry point relocacionado é 0x088994D4 sob o load base provisório 0x08804000.
- `ben10_psp_hle_core` compila os módulos reutilizáveis do submodule MIT P3P3DS, e `ben10::register_psp_hle_modules` registra apenas os módulos individuais, sem executar o agregador com overrides de Persona 3.
- O audit estático encontrou 135/195 NIDs com registro na mesma biblioteca no P3P3DS, 4 registros exclusivos do perfil Persona 3 e 56 sem match no código HLE auditado.
- Esse core ainda não está conectado ao runner de gameplay Ben 10; match estático não é prova de compatibilidade ABI/semântica.

