# Builder portátil autossuficiente (atualização 2026-12-02)

O Builder compila um 3DSX ARM11 e um CIA instalável (quando a etapa de empacotamento passa) a partir do `BOOT.BIN` da ISO selecionada e registra hashes de proveniência. O CIA contém o mesmo executável ARM11 nativo — não é um forwarder que procura um 3DSX externo — e usa o `PSP_GAME/ICON0.PNG` convertido para SMDH no ícone do Home Menu. A saída CIA usa um perfil de permissões New Nintendo 3DS XL e Title ID de desenvolvimento `000400000B10B100`. A distribuição portátil está sendo preparada para incluir o toolchain oficial devkitPro `3ds-dev` dentro de `toolchain/devkitPro`, permitindo compilar sem instalar devkitPro no Windows. O empacotamento CIA requer Project_CTR `makerom` e `smdhtool` para gerar o ícone SMDH a partir da ISO. Isso é diferente do harness e da build de referência do CI. A build de referência ARM11/Citro3D passou no GitHub Actions, mas **não foi executada no New 3DS XL e não comprova gameplay**.

Antes de chamar o port de concluído, ainda precisam ser fechados e comprovados: 46 imports PSP da auditoria estática (mais revisão de imports dinâmicos), cobertura VFPU usada pelo jogo, renderer GE/PICA200 com cenas reais, áudio ATRAC3+ e ciclo de vida dos PRXs, validação do load base e primeiro boot físico.

O documento [FINAL-PORT-VALIDATION.md](docs/FINAL-PORT-VALIDATION.md) registra os critérios, as evidências atuais, as limitações e o procedimento de teste no New 3DS XL.

## Teste pelo Home Menu (CIA)

O workflow `Rebuild user ISO, generate AOT, compile native 3DSX and CIA` publica o artefato `Ben10-user-ISO-native-build` com `.cia`, `.3dsx`, `.elf`, `.smdh` e diagnóstico (sem incluir a ISO). Instale o CIA pelo FBI no New Nintendo 3DS XL com Luma3DS. Copie sua ISO compatível para `SD:/3ds/ben10/ULUS10307.iso`; o executável verifica o hash de `BOOT.BIN` usado na compilação antes de iniciar. O ícone do Home Menu é gerado do `PSP_GAME/ICON0.PNG` da ISO. O CIA é nativo e independente do arquivo 3DSX; os dois formatos compartilham o mesmo ELF/AOT e runtime. O perfil CIA é específico de New 3DS (124 MB estendidos, CPU 804 MHz e L2); não instalar em Old 3DS. A compilação e a instalação não comprovam, por si só, boot ou gameplay: validar no console e compartilhar `SD:/3ds/ben10/boot-report.txt` se houver falha.
 Estado de release: **pre-alpha / não validado como jogável**.

O ZIP portátil completo deve ser extraído integralmente: `Ben10-3DS-Builder.exe`, `tools/`, `source/` e `toolchain/` precisam permanecer juntos. Não use somente o EXE isolado.
