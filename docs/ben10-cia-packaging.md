# CIA packaging — Ben 10 PSP2CTR

The native target creates a 3DSX and ARM11 ELF. CIA packaging is a separate,
explicit step and uses Project_CTR `makerom`; it is not part of the default
build. devkitPro's normal 3DS development package does not guarantee makerom
is installed.

## Requirements

- A successful `ben10_native` build from the actual generated Ben 10 AOT.
- The generated `ben10.smdh`.
- Project_CTR `makerom` on PATH (or pass its full path).
- A reviewed, project-specific RSF file. The Builder intentionally does not
  fabricate Title IDs, kernel capabilities, service ACLs, filesystem access,
  memory mode, or other security-sensitive metadata.
- Optional banner BNR and logo files if the RSF/build configuration requires them.

## Command

```powershell
python tools/package_ben10_cia.py --elf build-3ds/Ben10-Protector-of-Earth.elf --smdh build-3ds/ben10.smdh --rsf path\to\reviewed-ben10.rsf --makerom makerom.exe --output dist\Ben10-Protector-of-Earth.cia
```

Add `--banner` and/or `--logo` only when those assets exist and the RSF expects
them. Version defaults to 0.1.0; override with `--major`, `--minor`, and
`--micro`.

The command checks its inputs and verifies that a non-empty CIA was written.
A successful package operation proves only that makerom assembled the archive;
it does not prove the CIA installs, boots, or runs the PSP game. Validate first
in Azahar and then on the New 3DS XL with FBI. Never distribute a CIA containing
game assets or executable code unless the user has the rights to distribute them.
