# Ben 10 Native 3DS Builder (Windows)

O Builder novo é a interface em `builder_gui.py`; a lógica está em `ben10_builder.py`.
Ele recebe a ISO PSP original do usuário, valida o DISC_ID ULUS10307, extrai os
arquivos localmente, inspeciona o BOOT.BIN ELF/PRX e pode executar o PSPRecomp
incluído no SDK 0.3.3 para gerar o corpus C++ AOT exploratório.

## Requisitos

- Windows 10/11 64-bit
- Python 3.11+ para executar o código-fonte (ou o EXE empacotado)
- ISO própria de Ben 10: Protector of Earth (ULUS10307)
- O pacote portátil oficial já inclui `psp_recomp.exe` e o código-fonte do runtime; não é necessário baixar um SDK P3P separado.
- devkitPro/devkitARM com `3ds-dev` e CMake para compilar o 3DSX localmente.
- O parâmetro `--sdk-zip` permanece apenas para uso com pacotes SDK legados/alternativos.

## Executar

Na pasta `windows-recompiler`:

```powershell
python builder_gui.py
```

Ou via CLI (o PSPRecomp é localizado automaticamente no pacote portátil):

```powershell
python ben10_builder.py --iso "C:\Jogos\Ben10.iso" --output "C:\Ben10Build"
```

Extraia o ZIP portátil inteiro antes de executar. Mantenha `tools/psp_recomp.exe` e `source/Ben10-3DS-Builder-Source.zip` ao lado do executável; não copie apenas o EXE para outra pasta.

O programa valida PARAM.SFO, exige ULUS10307, extrai a ISO e inspeciona
PSP_GAME/SYSDIR/BOOT.BIN. Se o SDK for fornecido, importa apenas o PSPRecomp
genérico, os headers e as bibliotecas/objetos 3DS necessários. O arquivo
sdk/patches.txt é intencionalmente excluído porque contém patches com endereços
específicos de Persona 3 Portable.

O relatório completo fica em `ben10-builder-report.json`; logs de geração AOT
ficam em `psp-recomp.log` e fontes geradas em `aot-generated/`.

## Build do Builder EXE

```powershell
powershell -ExecutionPolicy Bypass -File .\build-windows.ps1
```

## Build nativa derivada da ISO selecionada

Quando a ISO contém um `BOOT.BIN` ELF32/MIPS PRX aceito pelo perfil, o Builder:
1. extrai a ISO selecionada e valida `DISC_ID=ULUS10307`;
2. gera o AOT exclusivamente a partir do `BOOT.BIN` extraído daquela ISO;
3. registra SHA-256 do `BOOT.BIN` de entrada e rejeita AOT cuja origem não corresponda;
4. remove unidades AOT e binários antigos antes de cada rebuild;
5. compila o alvo `ben10_native_3dsx` (não o alvo ELF isolado nem o harness);
6. exige exatamente os artefatos nomeados do jogo: `Ben10-Protector-of-Earth.3dsx`, `.elf` e `ben10.smdh`;
7. grava `native-build-provenance.json` com hashes da ISO, BOOT.BIN e artefatos.

O harness em `3ds-test/` continua existindo apenas para testes gráficos e de ferramentas. Ele não é aceito como saída do Builder.

**A ISO não é embutida no 3DSX.** O código executável recompilado vem do BOOT.BIN da ISO selecionada; durante a execução, o runtime lê os recursos e arquivos da ISO no cartão SD. Portanto, copie para `SD:/3ds/ben10/` a mesma ISO usada na compilação e compare o SHA-256 com `native-build-provenance.json`.

## Limite funcional

Um 3DSX nativo do jogo agora pode ser compilado, mas isso **não significa que o jogo já seja jogável**. Ainda existem imports PSP sem implementação validada, VFPU/serviços HLE incompletos, renderer GE/Citro3D sem validação de uma fase real, áudio sem integração confirmada e load base ainda provisório. O primeiro boot no New 3DS XL continua sendo o critério de validação; CIA permanece separado até esse teste.

O perfil e o alvo CMake estão em `profiles/ben10/` e `platform/3ds-ben10/`. Veja também `docs/psprecomp-integration.md`.
