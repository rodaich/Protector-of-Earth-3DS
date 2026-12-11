# Builder portátil autossuficiente (atualização 2026-12-02)

## Conversor PSP → 3DS: pipeline genérico AOT (experimental)

A build genérica permite escolher entre o interpretador Allegrex e recompilação estática.
Com o modo AOT, o PSPRecomp traduz o ELF MIPS fornecido localmente para C++;
o devkitARM compila e liga o código com o runtime PSP independente de título.
Nenhum ELF comercial, ISO, código traduzido ou asset comercial acompanha o conversor.

Pré-requisitos: Python 3.10+, CMake, compilador C++ no host, 7-Zip, devkitPro com
`3ds-dev` e submódulos inicializados (`git submodule update --init --recursive`).

```bash
python3 tools/build_psp_aot.py /caminho/para/seu-jogo.iso --jobs 4
```

O comando extrai somente um ELF MIPS plaintext de BOOT.BIN ou EBOOT.BIN,
calcula SHA-256, gera unidades AOT, compila com devkitARM, e salva um
`psp-aot-pica200.3dsx` e manifesto JSON em `build/psp-aot-local/<sha256>/`.
A ISO original permanece externa: copie-a para `SD:/3ds/psp-iso/`. O runtime
recusa uma ISO cujo ELF não tenha o hash compilado. Use `--software-ge` para
comparar a saída de software EDRAM com o backend experimental PICA200.

O runtime compartilha HLE de arquivos, threads, controle, GE e áudio. A
execução principal roda no contexto ARM11 do aplicativo; NDSP tenta usar
um worker no núcleo 1 via quota APT, e GE tenta usar núcleo 2 quando disponível.
Esta divisão não representa ainda execução paralela de todas as threads guest PSP.
Em caso de núcleo indisponível os caminhos síncronos são preservados.

A CI `Generic PSP AOT converter end-to-end` usa exclusivamente um ELF
MIPS sintético original para verificar conversão, build ARM11 e execução no
Azahar. Isso não comprova gameplay de um título comercial.


O Builder compila um 3DSX ARM11 e um CIA instalável (quando a etapa de empacotamento passa) a partir do `BOOT.BIN` da ISO selecionada e registra hashes de proveniência. O CIA contém o mesmo executável ARM11 nativo — não é um forwarder que procura um 3DSX externo — e usa o `PSP_GAME/ICON0.PNG` convertido para SMDH no ícone do Home Menu. A saída CIA usa um perfil de permissões New Nintendo 3DS XL e Title ID de desenvolvimento `000400000B10B100`. A distribuição portátil está sendo preparada para incluir o toolchain oficial devkitPro `3ds-dev` dentro de `toolchain/devkitPro`, permitindo compilar sem instalar devkitPro no Windows. O empacotamento CIA requer Project_CTR `makerom` e `smdhtool` para gerar o ícone SMDH a partir da ISO. Isso é diferente do harness e da build de referência do CI. A build de referência ARM11/Citro3D passou no GitHub Actions, mas **não foi executada no New 3DS XL e não comprova gameplay**.

Antes de chamar o port de concluído, ainda precisam ser fechados e comprovados: 46 imports PSP da auditoria estática (mais revisão de imports dinâmicos), cobertura VFPU usada pelo jogo, renderer GE/PICA200 com cenas reais, áudio ATRAC3+ e ciclo de vida dos PRXs, validação do load base e primeiro boot físico.

O documento [FINAL-PORT-VALIDATION.md](docs/FINAL-PORT-VALIDATION.md) registra os critérios, as evidências atuais, as limitações e o procedimento de teste no New 3DS XL.

## Teste pelo Home Menu (CIA)

O workflow `Rebuild user ISO, generate AOT, compile native 3DSX and CIA` publica o artefato `Ben10-user-ISO-native-build` com `.cia`, `.3dsx`, `.elf`, `.smdh` e diagnóstico (sem incluir a ISO). Instale o CIA pelo FBI no New Nintendo 3DS XL com Luma3DS. Copie sua ISO compatível para `SD:/3ds/ben10/ULUS10307.iso`; o executável verifica o hash de `BOOT.BIN` usado na compilação antes de iniciar. O ícone do Home Menu é gerado do `PSP_GAME/ICON0.PNG` da ISO. O CIA é nativo e independente do arquivo 3DSX; os dois formatos compartilham o mesmo ELF/AOT e runtime. O perfil CIA é específico de New 3DS (124 MB estendidos, CPU 804 MHz e L2); não instalar em Old 3DS. A compilação e a instalação não comprovam, por si só, boot ou gameplay: validar no console e compartilhar `SD:/3ds/ben10/boot-report.txt` se houver falha.
 Estado de release: **pre-alpha / não validado como jogável**.

O ZIP portátil completo deve ser extraído integralmente: `Ben10-3DS-Builder.exe`, `tools/`, `source/` e `toolchain/` precisam permanecer juntos. Não use somente o EXE isolado.
