# Builder portátil autossuficiente (atualização 2026-12-02)

O Windows Builder compila um 3DSX ARM11 específico do jogo a partir do `BOOT.BIN` da ISO selecionada e registra hashes de proveniência. A distribuição portátil está sendo preparada para incluir o toolchain oficial devkitPro `3ds-dev` dentro de `toolchain/devkitPro`, permitindo compilar sem instalar devkitPro no Windows. Isso é diferente do harness e da build de referência do CI. A build de referência ARM11/Citro3D passou no GitHub Actions, mas **não foi executada no New 3DS XL e não comprova gameplay**.

Antes de chamar o port de concluído, ainda precisam ser fechados e comprovados: 46 imports PSP da auditoria estática (mais revisão de imports dinâmicos), cobertura VFPU usada pelo jogo, renderer GE/PICA200 com cenas reais, áudio ATRAC3+ e ciclo de vida dos PRXs, validação do load base e primeiro boot físico.

O documento [FINAL-PORT-VALIDATION.md](docs/FINAL-PORT-VALIDATION.md) registra os critérios, as evidências atuais, as limitações e o procedimento de teste no New 3DS XL. Estado de release: **pre-alpha / não validado como jogável**.

O ZIP portátil completo deve ser extraído integralmente: `Ben10-3DS-Builder.exe`, `tools/`, `source/` e `toolchain/` precisam permanecer juntos. Não use somente o EXE isolado.
