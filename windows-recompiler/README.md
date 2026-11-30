# Ben 10 Native 3DS Builder (Windows)

O Builder novo é a interface em `builder_gui.py`; a lógica está em `ben10_builder.py`.
Ele recebe a ISO PSP original do usuário, valida o DISC_ID ULUS10307, extrai os
arquivos localmente, inspeciona o BOOT.BIN ELF/PRX e pode executar o PSPRecomp
incluído no SDK 0.3.3 para gerar o corpus C++ AOT exploratório.

## Requisitos

- Windows 10/11 64-bit
- Python 3.11+ para executar o código-fonte (ou o EXE empacotado)
- ISO própria de Ben 10: Protector of Earth (ULUS10307)
- ZIP P3P3DS-Builder-0.3.3 anexado pelo usuário, se for gerar AOT
- devkitPro/devkitARM será necessário quando o runtime Ben 10 estiver pronto para compilar

## Executar

Na pasta `windows-recompiler`:

```powershell
python builder_gui.py
```

Ou via CLI:

```powershell
python ben10_builder.py --iso "C:\Jogos\Ben10.iso" --sdk-zip "C:\Downloads\P3P3DS-Builder-0.3.3.zip" --output "C:\Ben10Build"
```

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

## Limite atual — importante

Esta versão consegue preparar a ISO e gerar código AOT exploratório a partir
do BOOT.BIN ELF/PRX. Ela **ainda não produz um 3DSX ou CIA jogável**. O runner
e as bibliotecas do SDK são do projeto Persona 3 Portable; o port Ben 10 ainda
precisa do seu próprio bootstrap, bindings HLE para os imports, validação do
load base, input, renderer GE/Citro3D e integração dos recursos. Um CIA é
apenas o pacote de instalação e não transforma código PSP em ARM11.

O perfil e o alvo CMake de AOT estão em `profiles/ben10/` e na raiz do
repositório. Veja também `docs/psprecomp-integration.md`.
