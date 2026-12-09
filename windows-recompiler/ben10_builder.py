#!/usr/bin/env python3
"""Recompile a user-selected Ben 10 ULUS10307 PSP ISO into a native 3DSX.

The Builder extracts BOOT.BIN and game resources from the selected ISO,
generates PSPRecomp AOT code from that exact BOOT.BIN, then links the AOT
corpus with the ARM11/HLE/GE runtime. The resulting 3DSX is tied to the
selected ISO by SHA-256 provenance; successful linking is not gameplay proof.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import shutil
import struct
import subprocess
import sys
import shutil
import zipfile
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from pipeline import run_pipeline
from tools.psp_prx_inspect import inspect_file
from tools.psp_prx_loader import build_load_image, PrxLoadError

EXPECTED_DISC_ID = "ULUS10307"
DEFAULT_LOAD_BASE = "0x08804000"  # PSPRecomp default; provisional for this title.
DEFAULT_UNIT_SPAN = 16384


class BuilderError(RuntimeError):
    pass


def parse_param_sfo(data: bytes) -> dict[str, str]:
    """Read bounded string values from a PARAM.SFO file."""
    if len(data) < 20 or data[:4] != b"\x00PSF":
        raise BuilderError("PARAM.SFO has an invalid header.")
    key_table, value_table, count = struct.unpack_from("<III", data, 8)
    if count > 4096 or 20 + count * 16 > len(data):
        raise BuilderError("PARAM.SFO index table is outside the file.")
    result: dict[str, str] = {}
    for index in range(count):
        entry = 20 + index * 16
        key_offset, fmt, value_len, value_max, data_offset = struct.unpack_from("<HHIII", data, entry)
        key_at = key_table + key_offset
        if key_at >= len(data):
            raise BuilderError(f"PARAM.SFO key {index} is outside the file.")
        key_end = data.find(b"\0", key_at)
        if key_end < 0 or key_end >= value_table:
            raise BuilderError(f"PARAM.SFO key {index} is not terminated.")
        key = data[key_at:key_end].decode("ascii", "replace")
        value_at = value_table + data_offset
        if value_len > value_max or value_at > len(data) or value_len > len(data) - value_at:
            raise BuilderError(f"PARAM.SFO value {key!r} is outside the file.")
        if fmt in (0x0204, 0x0004):
            raw = data[value_at:value_at + value_len].split(b"\0", 1)[0]
            result[key] = raw.decode("utf-8", "replace").strip()
    return result


def sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def safe_extract_sdk(archive: Path, destination: Path) -> Path:
    """Extract only the generic PSPRecomp executable/headers/runtime libraries.

    The P3P3DS patch list is intentionally excluded: it contains Persona 3
    addresses and must never be applied to Ben 10.
    """
    destination.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(archive) as bundle:
        selected = []
        for member in bundle.infolist():
            normalized = member.filename.replace(chr(92), "/")
            if "/sdk/" not in normalized:
                continue
            relative = normalized.split("/sdk/", 1)[1]
            if ".." in Path(relative).parts or relative.startswith("/"):
                raise BuilderError(f"Unsafe SDK archive path: {member.filename}")
            if (relative in ("bin/psp_recomp.exe", "bin/psp_recomp", "VERSION")
                    or relative.startswith("include/psprecomp/")
                    or relative.startswith("lib/")):
                selected.append((member, relative))
        if not any(relative in ("bin/psp_recomp.exe", "bin/psp_recomp")
                   for _, relative in selected):
            raise BuilderError("The selected ZIP does not contain sdk/bin/psp_recomp(.exe).")
        for member, relative in selected:
            if member.is_dir():
                continue
            target = destination / relative
            target.parent.mkdir(parents=True, exist_ok=True)
            with bundle.open(member) as src, target.open("wb") as dst:
                shutil.copyfileobj(src, dst)
    return destination


def _tool_path(sdk: Path) -> Path:
    candidates = [sdk / "bin" / "psp_recomp.exe", sdk / "bin" / "psp_recomp"]
    for candidate in candidates:
        if candidate.is_file():
            return candidate
    raise BuilderError("PSPRecomp was not found in the imported SDK.")


def find_bundled_recompiler() -> Path | None:
    """Find the PSPRecomp executable shipped beside the standalone Builder."""
    executable_dir = Path(sys.executable).resolve().parent
    candidates = (
        ROOT / "tools" / "psp_recomp.exe",
        ROOT / "tools" / "psp_recomp",
        ROOT / "bin" / "psp_recomp.exe",
        executable_dir / "tools" / "psp_recomp.exe",
        executable_dir / "tools" / "psp_recomp",
        executable_dir / "psp_recomp.exe",
    )
    return next((path for path in candidates if path.is_file()), None)


def _looks_like_embedded_ascii_data(word: int) -> bool:
    """Heuristic only: detect printable little-endian words in unknown-op traps."""
    raw = int(word).to_bytes(4, byteorder="little", signed=False)
    printable = sum(1 for byte in raw if 0x20 <= byte <= 0x7E)
    return printable >= 3


def audit_aot_unsupported(generated_dir: Path, sample_limit: int = 256) -> dict[str, Any]:
    """Extract AOT traps and separate likely data/CFG noise from actionable opcodes."""
    pattern = re.compile(
        r'rt\.unsupported\(\s*(0x[0-9A-Fa-f]+)u,\s*'
        r'(0x[0-9A-Fa-f]+)u,\s*"([^"]*)"\s*\)'
    )
    by_mnemonic: dict[str, int] = {}
    actionable_by_mnemonic: dict[str, int] = {}
    records = []
    actionable_records = []
    likely_data_records = []
    total = 0
    vfpu_total = 0
    actionable_vfpu_total = 0
    likely_data_total = 0
    actionable_total = 0
    for source in sorted(generated_dir.glob("generated_unit_*.cpp")):
        text_source = source.read_text(encoding="utf-8", errors="replace")
        for match in pattern.finditer(text_source):
            pc_text, word_text, message = match.groups()
            mnemonic = message.removesuffix(" not lowered yet")
            word = int(word_text, 16)
            # Printable instruction words are overwhelmingly likely to be
            # embedded strings/data accidentally reached by a linear RX scan.
            # Apply this across ALL decoder labels: ASCII words can resemble
            # VFPU/COP1 opcodes and even apparent control-flow delay slots.
            likely_data = _looks_like_embedded_ascii_data(word)
            total += 1
            by_mnemonic[mnemonic] = by_mnemonic.get(mnemonic, 0) + 1
            is_vfpu = mnemonic.startswith(("vfpu", "cop2", "v")) or mnemonic in {
                "bvf", "bvt", "bvfl", "bvtl", "mfv", "mtv"
            }
            if is_vfpu:
                vfpu_total += 1
            if likely_data:
                likely_data_total += 1
            else:
                actionable_total += 1
                actionable_by_mnemonic[mnemonic] = actionable_by_mnemonic.get(mnemonic, 0) + 1
                if is_vfpu:
                    actionable_vfpu_total += 1
            record = {
                "pc": pc_text.upper(),
                "word": word_text.upper(),
                "mnemonic": mnemonic,
                "source": source.name,
            }
            if likely_data:
                record["classification"] = "LIKELY_EMBEDDED_ASCII_DATA"
                if len(likely_data_records) < max(0, sample_limit):
                    likely_data_records.append(record)
            elif len(actionable_records) < max(0, sample_limit):
                actionable_records.append(record)
            if len(records) < max(0, sample_limit):
                records.append(record)
    return {
        "status": "UNSUPPORTED_INSTRUCTIONS_PRESENT" if total else "NO_UNSUPPORTED_TRAPS_EMITTED",
        "unsupported_instruction_count": total,
        "actionable_unsupported_candidate_count": actionable_total,
        "likely_embedded_data_count": likely_data_total,
        "unlowered_vfpu_instruction_count": vfpu_total,
        "actionable_unlowered_vfpu_candidate_count": actionable_vfpu_total,
        "unsupported_mnemonic_frequency": dict(sorted(by_mnemonic.items())),
        "actionable_mnemonic_frequency": dict(sorted(actionable_by_mnemonic.items())),
        "samples": records,
        "actionable_unsupported_samples": actionable_records,
        "likely_embedded_data_samples": likely_data_records,
        "sample_limit": max(0, sample_limit),
        "analysis_scope": (
            "PSPRecomp decodes ELF SHF_ALLOC|SHF_EXECINSTR sections intersected with "
            "PF_X PT_LOAD ranges; stripped PRXs without usable section metadata fall back "
            "to PF_X PT_LOAD ranges."
        ),
        "limitations": [
            "This counts explicit rt.unsupported traps emitted in generated AOT C++.",
            "Printable-word classification is heuristic and must not be treated as proof of data.",
            "Stripped PRX fallback ranges may still include embedded data without section metadata.",
            "It does not detect runtime faults in otherwise lowered instructions.",
            "Only instructions reached by PSPRecomp's static CFG are represented.",
        ],
    }


def run_aot_codegen(boot_elf: Path, tool: Path, output: Path,
                    load_base: str = DEFAULT_LOAD_BASE) -> dict[str, Any]:
    tool = tool.expanduser().resolve()
    if not tool.is_file():
        raise BuilderError(f"PSPRecomp executable not found: {tool}")
    generated = output / "aot-generated"
    # A new ISO must never inherit translation units from a previous game build.
    if generated.exists():
        shutil.rmtree(generated)
    generated.mkdir(parents=True, exist_ok=True)
    command = [str(tool), str(boot_elf), "--auto", str(generated),
               load_base, str(DEFAULT_UNIT_SPAN), "--no-transfer-records"]
    log_path = output / "psp-recomp.log"
    with log_path.open("w", encoding="utf-8", errors="replace") as log:
        completed = subprocess.run(command, cwd=output, stdout=log,
                                   stderr=subprocess.STDOUT, check=False)
    if completed.returncode:
        tail = log_path.read_text(encoding="utf-8", errors="replace")[-6000:]
        raise BuilderError(f"PSPRecomp AOT generation failed (exit {completed.returncode}).\n{tail}")
    report_path = generated / "auto_codegen_report.json"
    if not report_path.is_file():
        raise BuilderError("PSPRecomp exited successfully but did not write auto_codegen_report.json.")
    report = json.loads(report_path.read_text(encoding="utf-8"))
    report["load_base"] = load_base
    report["load_base_status"] = "provisional-default-not-verified-on-Ben10"
    report["input_elf_path"] = str(boot_elf.resolve())
    report["input_elf_sha256"] = sha256(boot_elf)
    report["command"] = command
    report["aot_unsupported_audit"] = audit_aot_unsupported(generated)
    # Persist the enriched provenance: build_native_3ds validates this on-disk
    # report, not the in-memory object returned to run_builder().
    report_path.write_text(
        json.dumps(report, indent=2, ensure_ascii=False) + "\n",
        encoding="utf-8",
    )
    return report


def _normalize_host_path(value: Path | str, label: str = "caminho") -> Path:
    """Resolve native paths and translate Windows drive paths under WSL."""
    raw = os.fspath(value)
    if os.name != "nt":
        import re
        match = re.match(r"^([A-Za-z]):[\\/](.*)$", raw)
        if match:
            drive, tail = match.group(1).lower(), match.group(2).replace("\\\\", "/").replace("\\", "/")
            candidates = (Path(f"/mnt/{drive}") / tail, Path(f"/{drive}") / tail)
            for candidate in candidates:
                if candidate.exists() or candidate.parent.exists():
                    return candidate.expanduser().resolve()
            wslpath = shutil.which("wslpath")
            if wslpath:
                converted = subprocess.run(
                    [wslpath, "-u", raw], capture_output=True, text=True, check=False
                )
                if converted.returncode == 0 and converted.stdout.strip():
                    return Path(converted.stdout.strip()).expanduser().resolve()
            raise BuilderError(
                f"O {label} foi informado como caminho Windows ({raw}), mas essa unidade "
                "não está montada neste ambiente. No WSL, use /mnt/c/...; no Windows, "
                "execute o Builder normalmente."
            )
    return Path(raw).expanduser().resolve()


def _find_devkitpro() -> Path | None:
    candidates = []
    if os.environ.get("DEVKITPRO"):
        try:
            candidates.append(_normalize_host_path(os.environ["DEVKITPRO"], "DEVKITPRO"))
        except BuilderError:
            pass
    # Prefer the self-contained toolchain shipped beside the portable EXE.
    # This keeps the Builder independent from a machine-wide devkitPro install.
    executable_dir = Path(sys.executable).resolve().parent
    bundled_roots = (
        executable_dir / "toolchain" / "devkitPro",
        executable_dir / "toolchain" / "devkitpro",
        ROOT / "toolchain" / "devkitPro",
        ROOT / "toolchain" / "devkitpro",
    )
    candidates.extend(bundled_roots)
    if os.name == "nt":
        candidates.extend((Path("C:/devkitPro"), Path("C:/devkitpro")))
    else:
        candidates.extend((Path("/mnt/c/devkitPro"), Path("/mnt/c/devkitpro")))
    for root in candidates:
        if (root / "cmake" / "3DS.cmake").is_file() and (root / "devkitARM").is_dir():
            return root.resolve()
    return None


def _find_builder_source(output: Path) -> Path:
    if (ROOT / "platform" / "3ds-ben10" / "CMakeLists.txt").is_file():
        return ROOT
    executable_dir = Path(sys.executable).resolve().parent
    candidates = (
        executable_dir / "source" / "Ben10-3DS-Builder-Source.zip",
        executable_dir / "Ben10-3DS-Builder-Source.zip",
        output / "Ben10-3DS-Builder-Source.zip",
    )
    archive = next((p for p in candidates if p.is_file()), None)
    if archive is None:
        raise BuilderError("Builder source package is missing. Keep the 'source' folder beside the portable executable.")
    destination = output / "builder-source"
    marker = destination / "platform" / "3ds-ben10" / "CMakeLists.txt"
    if marker.is_file():
        return destination
    destination.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(archive) as bundle:
        for member in bundle.infolist():
            normalized = member.filename.replace(chr(92), "/")
            parts = Path(normalized).parts
            if normalized.startswith("/") or ".." in parts:
                raise BuilderError(f"Unsafe source archive path: {member.filename}")
        bundle.extractall(destination)
    if not marker.is_file():
        raise BuilderError("Source package does not contain platform/3ds-ben10/CMakeLists.txt.")
    return destination


def _find_cmake(devkitpro: Path) -> Path | None:
    """Find a host-native CMake, including the copy shipped in the portable ZIP."""
    executable_dir = Path(sys.executable).resolve().parent
    bundled_cmake = (
        executable_dir / "toolchain" / "cmake" / "bin" / "cmake.exe",
        executable_dir / "toolchain" / "cmake" / "bin" / "cmake",
        ROOT / "toolchain" / "cmake" / "bin" / "cmake.exe",
        ROOT / "toolchain" / "cmake" / "bin" / "cmake",
        devkitpro / "msys2" / "mingw64" / "bin" / "cmake.exe",
        devkitpro / "msys2" / "usr" / "bin" / "cmake.exe",
        devkitpro / "msys2" / "mingw64" / "bin" / "cmake",
        devkitpro / "msys2" / "usr" / "bin" / "cmake",
    )
    bundled = next((p for p in bundled_cmake if p.is_file()), None)
    path_cmake = shutil.which("cmake")
    if os.name == "nt":
        return bundled or (Path(path_cmake) if path_cmake else None)
    return Path(path_cmake) if path_cmake else (
        bundled if bundled and not bundled.name.lower().endswith(".exe") else None
    )


def _prepare_cmake_toolchain(devkitpro: Path, output: Path,
                            windows_host: bool | None = None) -> Path:
    """Prepare devkitPro CMake entry files for a native Windows CMake host."""
    if windows_host is None:
        windows_host = os.name == "nt"
    original = devkitpro / "cmake" / "3DS.cmake"
    if not windows_host:
        return original
    compatibility_dir = output / "build-3ds" / "host-compatible-devkitpro-cmake"
    compatibility_dir.mkdir(parents=True, exist_ok=True)
    for filename in ("3DS.cmake", "devkitARM.cmake", "dkp-initialize-path.cmake"):
        source_file = devkitpro / "cmake" / filename
        if not source_file.is_file():
            raise BuilderError(f"devkitPro CMake entry file is missing: {source_file}")
        shutil.copy2(source_file, compatibility_dir / filename)
    init_file = compatibility_dir / "dkp-initialize-path.cmake"
    init_text = init_file.read_text(encoding="utf-8")
    guard_pattern = (
        r"(?ms)^if\s*\(\s*CMAKE_HOST_WIN32\s*\)\s*"
        r"message\s*\(\s*FATAL_ERROR[^\n]*msys2[^\n]*\)\s*"
        r"endif\s*\(\s*\)\s*"
    )
    init_text, removed = re.subn(guard_pattern, "", init_text, count=1)
    if removed != 1:
        raise BuilderError(
            "Não foi possível reconhecer com segurança a verificação MSYS2 "
            "do dkp-initialize-path.cmake; o toolchain original foi preservado."
        )
    init_file.write_text(init_text, encoding="utf-8")
    return compatibility_dir / "3DS.cmake"

def build_native_3ds(aot_dir: Path, iso: Path, boot_elf: Path, output: Path,
                     load_base: str = DEFAULT_LOAD_BASE) -> dict[str, Any]:
    """Build the game-specific 3DSX from AOT generated from this exact ISO."""
    devkitpro = _find_devkitpro()
    if not devkitpro:
        raise BuilderError(
            "O toolchain ARM11/3DS não foi encontrado. Extraia o pacote portátil completo, "
            "mantendo a pasta toolchain/devkitPro ao lado de Ben10-3DS-Builder.exe. "
            "Não é necessário instalar devkitPro no Windows quando essa pasta estiver presente."
        )
    source_root = _find_builder_source(output)
    cmake = _find_cmake(devkitpro)
    if cmake is None:
        raise BuilderError(
            "CMake não foi encontrado no pacote portátil (toolchain/cmake/bin/cmake.exe) "
            "nem no PATH do Windows. Extraia o ZIP completo; não mova o executável sozinho."
        )

    toolchain = _prepare_cmake_toolchain(devkitpro, output)

    # Fail early instead of letting a POSIX CMake silently prepend its
    # working directory to Windows-style paths.
    import re
    path_values = (str(source_root), str(aot_dir), str(iso), str(output), str(toolchain))
    contains_windows_drive = any(
        re.search(r"(?:^|/)[A-Za-z]:[\\/]", value) or
        re.match(r"^[A-Za-z]:[\\/]", value)
        for value in path_values
    )
    if os.name != "nt" and contains_windows_drive and not cmake.name.lower().endswith(".exe"):
        raise BuilderError(
            "Ambiente incompatível: o CMake encontrado é POSIX, mas o Builder recebeu "
            "caminhos Windows (C:\\...). Execute o Builder no Windows com o CMake "
            "do devkitPro/MSYS2, ou use caminhos POSIX em todo o processo. "
            f"CMake selecionado: {cmake}"
        )
    if os.name != "nt" and not (devkitpro / "devkitARM" / "bin" / "arm-none-eabi-gcc").is_file():
        raise BuilderError(
            "O devkitPro detectado não contém o compilador ARM nativo deste ambiente. "
            "No Linux/WSL, instale o pacote devkitPro para Linux (3ds-dev); uma instalação "
            "Windows com arm-none-eabi-gcc.exe não pode ser usada pelo CMake Linux."
        )
    if not toolchain.is_file():
        raise BuilderError(f"devkitPro 3DS CMake toolchain is missing: {toolchain}")

    env = os.environ.copy()
    # devkitPro's CMake modules pass these values through CMake list()/string()
    # operations. Native Windows backslashes (for example \\T in D:\\Testes)
    # are parsed as CMake escapes, so expose drive paths with forward slashes.
    env["DEVKITPRO"] = devkitpro.resolve().as_posix()
    env["DEVKITARM"] = (devkitpro / "devkitARM").resolve().as_posix()
    executable_dir = Path(sys.executable).resolve().parent
    path_parts = [
        str(devkitpro / "devkitARM" / "bin"),
        str(devkitpro / "tools" / "bin"),
        str(executable_dir / "toolchain" / "cmake" / "bin"),
        str(ROOT / "toolchain" / "cmake" / "bin"),
        str(executable_dir / "toolchain" / "ninja"),
        str(ROOT / "toolchain" / "ninja"),
        str(devkitpro / "msys2" / "mingw64" / "bin"),
        str(devkitpro / "msys2" / "usr" / "bin"),
        env.get("PATH", ""),
    ]
    env["PATH"] = os.pathsep.join(path_parts)

    aot_report_path = aot_dir / "auto_codegen_report.json"
    if not aot_report_path.is_file():
        raise BuilderError("AOT provenance report is missing; refusing to package an unverified code corpus.")
    aot_report = json.loads(aot_report_path.read_text(encoding="utf-8"))
    aot_unsupported_audit = aot_report.get("aot_unsupported_audit", {})
    boot_hash = sha256(boot_elf)
    if aot_report.get("input_elf_sha256") != boot_hash:
        raise BuilderError("AOT input hash does not match BOOT.BIN extracted from the selected ISO.")
    units = sorted(aot_dir.glob("generated_unit_*.cpp"))
    if not units or not (aot_dir / "generated_registry.cpp").is_file():
        raise BuilderError("The selected ISO did not produce a complete AOT translation corpus.")

    # Clear published outputs first; failed builds must not leave an older game binary looking current.
    for stale_name in (
        "Ben10-Protector-of-Earth.3dsx",
        "Ben10-Protector-of-Earth.elf",
        "ben10.smdh",
        "native-build-provenance.json",
    ):
        stale_output = output / stale_name
        if stale_output.exists():
            stale_output.unlink()

    build_dir = output / "build-3ds"
    log_path = output / "native-3ds-build.log"
    # Remove old products so an earlier harness or stale 3DSX can never be reused.
    if build_dir.exists():
        for pattern in ("Ben10-Protector-of-Earth.3dsx", "Ben10-Protector-of-Earth.elf", "ben10.smdh"):
            for stale in build_dir.rglob(pattern):
                stale.unlink()
    configure = [
        str(cmake), "-S", str(source_root / "platform" / "3ds-ben10"),
        "-B", str(build_dir), "-DCMAKE_TOOLCHAIN_FILE=" + str(toolchain),
        "-DBEN10_AOT_DIR=" + str(aot_dir.resolve()),
        "-DBEN10_ISO_PATH=" + str(iso.resolve()),
        "-DBEN10_EXPECTED_BOOT_SHA256=" + boot_hash,
        "-DBEN10_LOAD_BASE=" + load_base,
        "-DCMAKE_BUILD_TYPE=Release",
    ]
    generator = None
    # Resolve the bundled executable explicitly as well as through PATH.
    # Frozen PyInstaller builds use the executable directory as sys.executable's
    # parent, while source runs may use ROOT; Windows may not resolve extensionless
    # 'ninja' consistently when PATHEXT is customized.
    ninja_candidates = [
        shutil.which("ninja", path=env["PATH"]),
        str(executable_dir / "toolchain" / "ninja" / "ninja.exe"),
        str(ROOT / "toolchain" / "ninja" / "ninja.exe"),
        str(devkitpro / "msys2" / "mingw64" / "bin" / "ninja.exe"),
    ]
    ninja = next((candidate for candidate in ninja_candidates
                  if candidate and Path(candidate).is_file()), None)
    if ninja:
        ninja = str(Path(ninja).resolve())
        env["PATH"] = str(Path(ninja).parent) + os.pathsep + env["PATH"]
        probe = subprocess.run([ninja, "--version"], capture_output=True,
                               text=True, env=env, check=False)
        if probe.returncode:
            raise BuilderError(
                "O Ninja foi localizado, mas não executou corretamente: " +
                (probe.stderr or probe.stdout or f"exit={probe.returncode}")
            )
        generator = "Ninja"
    elif os.name == "nt":
        raise BuilderError(
            "Ninja não foi encontrado. Esperado em "
            "toolchain/ninja/ninja.exe ao lado do Builder; "
            "extraia o ZIP completo sem separar as pastas."
        )
    elif (devkitpro / "msys2" / "mingw64" / "bin" / "mingw32-make.exe").is_file():
        generator = "MinGW Makefiles"
    elif (devkitpro / "msys2" / "usr" / "bin" / "make.exe").is_file():
        generator = "Unix Makefiles"
    if generator:
        configure[1:1] = ["-G", generator]
    with log_path.open("w", encoding="utf-8", errors="replace") as log:
        first = subprocess.run(configure, stdout=log, stderr=subprocess.STDOUT,
                               env=env, check=False)
        if first.returncode:
            raise BuilderError("3DS CMake configure failed. See native-3ds-build.log.\n" +
                log_path.read_text(encoding="utf-8", errors="replace")[-7000:])
        # Use available CPU cores while keeping a conservative cap to avoid
        # exhausting RAM on large generated AOT translation units.
        parallel_jobs = max(2, min(8, os.cpu_count() or 2))
        build = subprocess.run([str(cmake), "--build", str(build_dir),
                                "--target", "ben10_native_3dsx", "--parallel", str(parallel_jobs)],
                               stdout=log, stderr=subprocess.STDOUT, env=env, check=False)
        if build.returncode:
            raise BuilderError("ARM11 runtime/AOT link failed. See native-3ds-build.log.\n" +
                log_path.read_text(encoding="utf-8", errors="replace")[-9000:])
    candidates = [p for p in build_dir.rglob("Ben10-Protector-of-Earth.3dsx") if p.is_file() and p.stat().st_size]
    elf_candidates = [p for p in build_dir.rglob("Ben10-Protector-of-Earth.elf") if p.is_file() and p.stat().st_size]
    smdh_candidates = [p for p in build_dir.rglob("ben10.smdh") if p.is_file() and p.stat().st_size]
    if len(candidates) != 1 or len(elf_candidates) != 1 or len(smdh_candidates) != 1:
        raise BuilderError(
            "The native game target did not produce exactly one non-empty game 3DSX, ELF and SMDH. "
            "A diagnostic harness or stale .3dsx is not accepted as a game build."
        )
    artifact = output / "Ben10-Protector-of-Earth.3dsx"
    elf_artifact = output / "Ben10-Protector-of-Earth.elf"
    smdh_artifact = output / "ben10.smdh"
    shutil.copy2(candidates[0], artifact)
    shutil.copy2(elf_candidates[0], elf_artifact)
    shutil.copy2(smdh_candidates[0], smdh_artifact)
    provenance = {
        "schema": "ben10-native-build-provenance-v1",
        "product": "Ben 10: Protector of Earth native ARM11 recompilation",
        "disc_id": EXPECTED_DISC_ID,
        "source_iso_path": str(iso.resolve()),
        "source_iso_sha256": sha256(iso),
        "boot_elf_path": str(boot_elf.resolve()),
        "boot_elf_sha256": boot_hash,
        "expected_runtime_boot_sha256": boot_hash,
        "aot_input_elf_sha256": aot_report.get("input_elf_sha256"),
        "aot_translation_units": len(units),
        "aot_unsupported_audit": aot_unsupported_audit,
        "gameplay_readiness": (
            "BLOCKED_BY_ACTIONABLE_AOT_CANDIDATES"
            if aot_unsupported_audit.get("actionable_unsupported_candidate_count", aot_unsupported_audit.get("unsupported_instruction_count", 0))
            else "NOT_HARDWARE_VERIFIED"
        ),
        "load_base": load_base,
        "cmake_target": "ben10_native_3dsx",
        "artifacts": {
            "3dsx": {"path": str(artifact), "size_bytes": artifact.stat().st_size, "sha256": sha256(artifact)},
            "elf": {"path": str(elf_artifact), "size_bytes": elf_artifact.stat().st_size, "sha256": sha256(elf_artifact)},
            "smdh": {"path": str(smdh_artifact), "size_bytes": smdh_artifact.stat().st_size, "sha256": sha256(smdh_artifact)}
        },
        "gameplay_verified": False,
        "runtime_iso_required": True,
        "runtime_iso_instruction": "Use the same ISO hash on the 3DS SD card at sdmc:/3ds/ben10/."
    }
    provenance_path = output / "native-build-provenance.json"
    provenance_path.write_text(json.dumps(provenance, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    return {
        "status": "NATIVE_3DSX_COMPILED",
        "artifact_3dsx": str(artifact),
        "artifact_elf": str(elf_artifact) if elf_artifact else None,
        "build_log": str(log_path),
        "toolchain": str(toolchain),
        "source_root": str(source_root),
        "aot_translation_units": len(units),
        "source_iso_sha256": provenance["source_iso_sha256"],
        "boot_elf_sha256": boot_hash,
        "provenance_report": str(provenance_path),
        "runtime_iso_required": True,
        "runtime_linked": True,
        "gameplay_verified": False,
        "cia": "NOT_BUILT",
    }


def _classify_vfpu_candidate(word: int) -> str:
    """Coarse Allegrex VFPU family classification; not a full disassembler."""
    op = (word >> 26) & 0x3F
    rs = (word >> 21) & 0x1F
    operation = (word >> 23) & 7
    if op == 0x12:
        if rs == 0x03:
            return "mfv"
        if rs == 0x07:
            return "mtv"
        if rs == 0x08:
            return "bvf_bvt"
        return "cop2_vfpu_other"
    if op == 0x18:
        return {0: "vadd", 1: "vsub", 7: "vdiv"}.get(operation, "vfpu_op18_other")
    if op == 0x19:
        return {0: "vmul", 1: "vdot", 2: "vscl", 4: "vhdp"}.get(operation, "vfpu_op19_other")
    if op == 0x1B:
        return {0: "vcmp", 2: "vmin", 3: "vmax", 5: "vscmp", 6: "vsge", 7: "vslt"}.get(operation, "vfpu_op1b_other")
    if op == 0x32:
        return "lv_s"
    if op == 0x34:
        group = (word >> 21) & 0x1F
        subop = (word >> 16) & 0x1F
        if group == 3:
            return "vcst"
        if group == 0:
            return {
                0: "vmov", 1: "vabs", 2: "vneg", 3: "vidt",
                4: "vsat0", 5: "vsat1", 6: "vzero", 7: "vone",
                16: "vrcp", 17: "vrsq", 18: "vsin", 19: "vcos",
                20: "vexp2", 21: "vlog2", 22: "vsqrt", 23: "vasin",
            }.get(subop, "vfpu_unary_other")
        return "vfpu_op34_other"
    if op == 0x35:
        return "ulv_q"
    if op == 0x36:
        return "lv_q"
    if op == 0x37:
        return {0: "vpfxs", 1: "vpfxs", 2: "vpfxt", 3: "vpfxt",
                4: "vpfxd", 5: "vpfxd", 6: "viim_s", 7: "vfim_s"}[operation]
    if op == 0x3A:
        return "sv_s"
    if op == 0x3D:
        return "usv_q"
    if op == 0x3E:
        return "sv_q"
    if op == 0x3F:
        return "vflush"
    return "unknown_vfpu_family"


def audit_vfpu_candidates(elf_path: Path, sample_limit: int = 128) -> dict[str, Any]:
    """Inventory coarse VFPU instruction-family candidates in executable ELF segments.

    This classifies the major opcode/sub-opcode families used by Allegrex VFPU.
    It does not decode register lanes, prefixes, or instruction semantics and
    must not be treated as a complete disassembly or implementation audit.
    """
    data = elf_path.read_bytes()
    if len(data) < 52 or data[:4] != b"\x7fELF":
        raise BuilderError("VFPU audit requires an ELF image.")
    if data[4] != 1 or data[5] != 1 or struct.unpack_from("<H", data, 18)[0] != 8:
        raise BuilderError("VFPU audit requires ELF32 little-endian MIPS.")
    phoff = struct.unpack_from("<I", data, 28)[0]
    phentsize, phnum = struct.unpack_from("<HH", data, 42)
    if phentsize < 32 or phnum > 4096 or phoff > len(data) or phnum * phentsize > len(data) - phoff:
        raise BuilderError("ELF program-header table is invalid for VFPU audit.")
    executable_segments = []
    opcode_groups: dict[str, int] = {}
    family_groups: dict[str, int] = {}
    samples = []
    total_words = 0
    candidate_words = 0
    for index in range(phnum):
        off = phoff + index * phentsize
        p_type, p_offset, p_vaddr, _p_paddr, p_filesz, p_memsz, p_flags, _p_align = struct.unpack_from("<IIIIIIII", data, off)
        if p_type != 1 or not (p_flags & 1):
            continue
        if p_filesz > p_memsz or p_offset > len(data) or p_filesz > len(data) - p_offset:
            raise BuilderError(f"Executable PT_LOAD segment {index} exceeds the ELF file.")
        executable_segments.append({
            "index": index,
            "vaddr": f"0x{p_vaddr:08X}",
            "file_size": p_filesz,
            "trailing_non_instruction_bytes": p_filesz % 4,
        })
        # Ignore a final partial word; it may be embedded data, not an instruction.
        for byte_offset in range(0, p_filesz - (p_filesz % 4), 4):
            word = struct.unpack_from("<I", data, p_offset + byte_offset)[0]
            total_words += 1
            family = _classify_vfpu_candidate(word)
            if family == "unknown_vfpu_family":
                continue
            candidate_words += 1
            family_groups[family] = family_groups.get(family, 0) + 1
            op = (word >> 26) & 0x3F
            key = f"opcode_0x{op:02X}"
            opcode_groups[key] = opcode_groups.get(key, 0) + 1
            if len(samples) < max(0, sample_limit):
                samples.append({
                    "pc": f"0x{(p_vaddr + byte_offset) & 0xFFFFFFFF:08X}",
                    "word": f"0x{word:08X}",
                    "primary_opcode": op,
                    "family": family,
                    "classification": "VFPU_FAMILY_CANDIDATE_REQUIRES_FULL_DECODE",
                })
    return {
        "status": "INVENTORIED" if executable_segments else "NO_EXECUTABLE_PT_LOAD",
        "source_sha256": sha256(elf_path),
        "executable_segments": executable_segments,
        "executable_word_count": total_words,
        "vfpu_family_candidate_word_count": candidate_words,
        "vfpu_family_candidate_ratio": (candidate_words / total_words) if total_words else 0.0,
        "primary_opcode_frequency": dict(sorted(opcode_groups.items())),
        "family_frequency": dict(sorted(family_groups.items())),
        "samples": samples,
        "sample_limit": max(0, sample_limit),
        "limitations": [
            "Family names are coarse encoding classifications, not full instruction disassembly.",
            "Register lanes, vector sizes, prefixes, swizzles, saturation, control flags and semantics are not decoded.",
            "The AOT translator/runtime support matrix must be checked against the exact disassembly.",
        ],
    }


def _run_builder_impl(iso: Path, output: Path, sdk_zip: Path | None = None,
                load_base: str = DEFAULT_LOAD_BASE, generate_aot: bool = True,
                build_3ds: bool = True, progress=None) -> dict[str, Any]:
    def notify(percent, stage, detail):
        if progress:
            progress(percent, stage, detail)
    # Normalize Windows drive paths before any extraction or CMake call.
    # This is important when a Windows path is pasted into a WSL/Linux GUI:
    # Path.resolve() alone would turn C:/... into /cwd/C:/..., which CMake
    # then misinterprets as a nonexistent source tree.
    iso = _normalize_host_path(iso, "ISO")
    output = _normalize_host_path(output, "pasta de saída")
    if not iso.is_file():
        raise BuilderError(f"ISO not found: {iso}")
    output.mkdir(parents=True, exist_ok=True)
    # A failed new build must never leave an older executable looking like its result.
    for stale_name in (
        "Ben10-Protector-of-Earth.3dsx",
        "Ben10-Protector-of-Earth.elf",
        "ben10.smdh",
        "native-build-provenance.json",
    ):
        stale_output = output / stale_name
        if stale_output.exists():
            stale_output.unlink()

    notify(4, "VALIDANDO IMAGEM", "Verificando arquivo ISO selecionado")
    analysis = run_pipeline(iso, output / "analysis", progress=progress)
    extracted = output / "analysis" / "workspace" / "umd"
    sfo_path = extracted / "PSP_GAME" / "PARAM.SFO"
    if not sfo_path.is_file():
        raise BuilderError("PSP_GAME/PARAM.SFO is missing from the selected ISO.")
    identity = parse_param_sfo(sfo_path.read_bytes())
    disc_id = identity.get("DISC_ID", "").replace("-", "").upper()
    if disc_id != EXPECTED_DISC_ID:
        raise BuilderError(f"Wrong game image: DISC_ID={identity.get('DISC_ID', 'missing')!r}; expected ULUS-10307.")
    boot_path = extracted / "PSP_GAME" / "SYSDIR" / "BOOT.BIN"
    if not boot_path.is_file():
        raise BuilderError("BOOT.BIN is missing. This build path requires the ELF/PRX image from the disc.")
    notify(55, "ANALISANDO EXECUTÁVEL PSP", "Inspecionando BOOT.BIN, ELF/PRX e instruções COP2")
    boot_report = inspect_file(boot_path)
    vfpu_audit = audit_vfpu_candidates(boot_path)
    vfpu_module_inventory = []
    for module_path in sorted((extracted / "PSP_GAME").rglob("*")):
        if not module_path.is_file() or module_path.suffix.lower() != ".prx":
            continue
        module_record: dict[str, Any] = {
            "path": str(module_path.relative_to(extracted)),
            "sha256": sha256(module_path),
        }
        try:
            module_record["vfpu_opcode_inventory"] = audit_vfpu_candidates(module_path)
            module_record["status"] = "ELF32_MIPS_INVENTORIED"
        except (BuilderError, OSError, struct.error) as exc:
            module_record["status"] = "NOT_INVENTORIED"
            module_record["reason"] = str(exc)
        vfpu_module_inventory.append(module_record)
    elf = boot_report.get("elf", {})
    if boot_report.get("container") != "ELF" or elf.get("machine_id") != 8 or elf.get("type") != "0xffa0":
        raise BuilderError("BOOT.BIN is not the expected ELF32 little-endian MIPS PSP PRX.")
    if not elf.get("relocation_total"):
        raise BuilderError("BOOT.BIN contains no inventoried PSP relocation entries; refusing AOT generation.")

    relocation_image = None
    relocation_error = None
    try:
        notify(61, "PREPARANDO MEMÓRIA PSP", "Aplicando relocations para a imagem de análise")
        relocation_image = build_load_image(
            boot_path, output / "relocated-boot", int(load_base, 0)
        )
    except (PrxLoadError, OSError, ValueError, struct.error) as exc:
        relocation_error = str(exc)

    blockers = [
        "The PSPRecomp load base is provisional until the Ben 10 PRX load address is verified against the runtime.",
        "The first native 3DSX build must still be tested on a New 3DS XL; successful linking does not prove gameplay compatibility.",
        "CIA packaging is a separate finalization step and remains disabled until the native 3DSX passes boot validation.",
    ]
    if relocation_error:
        blockers.insert(0, "PSP PRX relocation image was not produced: " + relocation_error)

    report: dict[str, Any] = {
        "schema": "ben10-builder-preflight-v2",
        "game": {"title": identity.get("TITLE", "Ben 10: Protector of Earth"),
                 "disc_id": disc_id, "version": identity.get("DISC_VERSION", "")},
        "source_iso": {"path": str(iso), "size_bytes": iso.stat().st_size, "sha256": sha256(iso)},
        "analysis": {"status": analysis["pipeline_status"],
                     "extracted_files": analysis["extracted_file_count"],
                     "r4_archives": len(analysis["r4_archives"])},
        "boot_elf": boot_report,
        "vfpu_opcode_inventory": vfpu_audit,
        "vfpu_module_inventory": vfpu_module_inventory,
        "relocation_image": relocation_image,
        "relocation_error": relocation_error,
        "aot_codegen": None,
        "outputs": {"3dsx": "PENDING", "elf": "PENDING", "cia": "BLOCKED"},
        "native_3ds_build": None,
        "build_status": "RELOCATION_IMAGE_READY_RUNTIME_PENDING" if relocation_image else "PREFLIGHT_ONLY",
        "blockers": blockers,
    }
    recompiler = None
    if sdk_zip:
        sdk = safe_extract_sdk(sdk_zip.expanduser().resolve(), output / "sdk")
        recompiler = _tool_path(sdk)
        report["sdk"] = {
            "version": (sdk / "VERSION").read_text(encoding="utf-8").strip()
                       if (sdk / "VERSION").is_file() else "unknown",
            "psp_recomp": str(recompiler),
            "p3p_specific_patches_excluded": True,
        }
    else:
        recompiler = find_bundled_recompiler()
        if recompiler:
            report["sdk"] = {"source": "bundled-with-builder", "psp_recomp": str(recompiler)}

    if generate_aot:
        if not relocation_image:
            report["aot_codegen"] = {
                "status": "BLOCKED_RELOCATION_IMAGE",
                "reason": relocation_error or "PSP relocation image is unavailable",
            }
        elif not recompiler:
            report["aot_codegen"] = {
                "status": "BLOCKED_RECOMPILER_MISSING",
                "reason": "The standalone package must include tools/psp_recomp.exe; no external SDK was selected.",
            }
        else:
            notify(66, "RECOMPILANDO CÓDIGO", "PSPRecomp gerando unidades C++ AOT")
            report["aot_codegen"] = run_aot_codegen(boot_path, recompiler, output, load_base)
            notify(82, "AOT GERADO", f"{report['aot_codegen'].get('translation_units', 0)} unidades de tradução")
            report["build_status"] = "AOT_GENERATED_NATIVE_BUILD_PENDING"

    if build_3ds and (report.get("aot_codegen") or {}).get("mode") == "automatic_global_cfg":
        try:
            notify(85, "COMPILANDO PARA ARM11", "CMake + devkitPro · alvo nativo 3DSX")
            native = build_native_3ds(output / "aot-generated", iso, boot_path, output, load_base)
            aot_unsupported = (report.get("aot_codegen") or {}).get("aot_unsupported_audit", {})
            actionable_aot_count = aot_unsupported.get("actionable_unsupported_candidate_count", aot_unsupported.get("unsupported_instruction_count", 0))
            if actionable_aot_count:
                native["status"] = "NATIVE_3DSX_COMPILED_WITH_ACTIONABLE_AOT_CANDIDATES"
                native["gameplay_readiness"] = "BLOCKED_BY_ACTIONABLE_AOT_CANDIDATES"
            else:
                native["gameplay_readiness"] = "NOT_HARDWARE_VERIFIED"
            report["native_3ds_build"] = native
            report["outputs"]["3dsx"] = native["artifact_3dsx"]
            report["outputs"]["elf"] = native["artifact_elf"] or "NOT_EMITTED"
            report["build_status"] = native["status"]
            report["blockers"] = [
                "The .3dsx is linked with AOT and the PSP HLE/GE-to-Citro3D runtime, but has not yet been boot-tested on the New 3DS XL.",
                "CIA packaging is intentionally withheld until first-boot validation succeeds.",
                "The current HLE audit still contains imports without a validated Ben 10 implementation; runtime may stop at an unsupported import.",
            ]
            aot_unsupported = (report.get("aot_codegen") or {}).get("aot_unsupported_audit", {})
            if actionable_aot_count:
                report["blockers"].append(
                    f"PSPRecomp emitted {aot_unsupported.get('unsupported_instruction_count', 0)} raw traps; "
                    f"{actionable_aot_count} are actionable candidates after printable-data filtering and "
                    f"{aot_unsupported.get('likely_embedded_data_count', 0)} look like embedded data. "
                    f"Actionable VFPU/COP2 candidates: {aot_unsupported.get('actionable_unlowered_vfpu_candidate_count', aot_unsupported.get('unlowered_vfpu_instruction_count', 0))}. "
                    "This is a static heuristic; runtime validation is still required."
                )
        except (BuilderError, OSError, subprocess.SubprocessError) as exc:
            report["native_3ds_build"] = {"status": "NATIVE_3DS_BUILD_FAILED", "error": str(exc),
                                           "build_log": str(output / "native-3ds-build.log")}
            report["outputs"]["3dsx"] = "BUILD_FAILED"
            report["outputs"]["elf"] = "BUILD_FAILED"
            report["build_status"] = "NATIVE_3DS_BUILD_FAILED"
            report["blockers"].append(str(exc))
    elif build_3ds:
        report["native_3ds_build"] = {"status": "BLOCKED_AOT_NOT_READY",
                                      "reason": "A successful PSPRecomp automatic AOT output is required before ARM11 linking."}

    report_path = output / "ben10-builder-report.json"
    report_path.write_text(json.dumps(report, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    notify(100, "PROCESSO FINALIZADO", report["build_status"])
    return report




def _diagnostic_file_snapshot(output: Path) -> dict[str, Any]:
    """Collect a compact, bounded set of reports/logs for one handoff file."""
    import platform
    from collections import Counter

    snapshot: dict[str, Any] = {
        "generated_at_utc": __import__("datetime").datetime.now(
            __import__("datetime").timezone.utc
        ).isoformat(),
        "builder": {
            "python": sys.version,
            "platform": platform.platform(),
            "architecture": platform.machine(),
            "executable": sys.executable,
            "cwd": str(Path.cwd()),
            "builder_root": str(ROOT),
        },
        "environment": {
            key: os.environ.get(key)
            for key in ("DEVKITPRO", "DEVKITARM", "MSYSTEM", "MINGW_PREFIX")
        },
        "file_inventory": {
            "total_files": 0,
            "by_extension": {},
            "largest_files": [],
            "key_files": [],
        },
        "embedded_reports": {},
        "logs": {},
        "collection_limits": {
            "max_embedded_report_bytes_total": 8 * 1024 * 1024,
            "max_log_characters_total": 600_000,
            "max_log_characters_each": 150_000,
            "full_workspace_inventory": False,
        },
    }
    if not output.exists():
        return snapshot

    report_names = {
        "ben10-builder-report.json", "analysis-report.json",
        "native-build-provenance.json", "relocated-load-image-report.json",
        "auto_codegen_report.json", "Ben10-HLE-Coverage.json",
    }
    log_names = {
        "psp-recomp.log", "native-3ds-build.log", "pipeline.log",
        "builder.log", "cmake.log",
    }
    extension_counts: Counter[str] = Counter()
    largest: list[dict[str, Any]] = []
    key_files: list[dict[str, Any]] = []
    report_budget = 8 * 1024 * 1024
    log_budget = 600_000
    log_limit = 150_000
    important_roots = {"analysis", "aot-generated", "build-3ds"}
    for path in sorted(output.rglob("*")):
        if not path.is_file() or path.name == "BEN10-MASTER-DIAGNOSTIC.json":
            continue
        try:
            stat = path.stat()
            relative = str(path.relative_to(output))
            snapshot["file_inventory"]["total_files"] += 1
            extension_counts[path.suffix.lower() or "[no extension]"] += 1
            record = {"path": relative, "size_bytes": stat.st_size}
            if len(largest) < 40 or stat.st_size > min(x["size_bytes"] for x in largest):
                largest.append(record)
                largest = sorted(largest, key=lambda x: x["size_bytes"], reverse=True)[:40]
            parts = path.relative_to(output).parts
            if len(parts) == 1 or path.name in {
                "Ben10-Protector-of-Earth.3dsx", "Ben10-Protector-of-Earth.elf",
                "ben10.smdh", "native-build-provenance.json",
                "ben10-builder-report.json", "analysis-report.json",
                "auto_codegen_report.json", "relocated-load-image-report.json",
                "native-3ds-build.log", "psp-recomp.log",
            }:
                if len(key_files) < 300:
                    key_files.append(record)

            # Only embed explicitly named diagnostic reports. Do not recursively
            # ingest hundreds of per-resource JSON files from the extracted ISO.
            if path.name in report_names and stat.st_size <= report_budget:
                try:
                    parsed = json.loads(path.read_text(encoding="utf-8-sig"))
                    snapshot["embedded_reports"][relative] = parsed
                    report_budget -= stat.st_size
                except (OSError, UnicodeError, json.JSONDecodeError):
                    pass

            # Only collect known top-level logs; generated tool subdirectories can
            # contain enormous compiler/dependency logs with little diagnostic value.
            if path.parent == output and path.name in log_names and log_budget > 0:
                try:
                    raw = path.read_text(encoding="utf-8", errors="replace")
                    take = min(log_limit, log_budget)
                    snapshot["logs"][relative] = {
                        "total_characters": len(raw),
                        "truncated": len(raw) > take,
                        "content": raw[-take:],
                    }
                    log_budget -= min(len(raw), take)
                except OSError:
                    pass
        except OSError:
            continue
    snapshot["file_inventory"]["by_extension"] = dict(sorted(extension_counts.items()))
    snapshot["file_inventory"]["largest_files"] = largest
    snapshot["file_inventory"]["key_files"] = key_files
    return snapshot


def _tool_version(command: list[str], env: dict[str, str] | None = None) -> dict[str, Any]:
    try:
        result = subprocess.run(
            command, capture_output=True, text=True, timeout=12,
            check=False, env=env,
        )
        return {
            "command": command,
            "return_code": result.returncode,
            "stdout": (result.stdout or "")[-4000:],
            "stderr": (result.stderr or "")[-2000:],
        }
    except (OSError, subprocess.SubprocessError) as exc:
        return {"command": command, "error": str(exc)}


def _write_master_diagnostic(
    output: Path,
    result: dict[str, Any] | None,
    error: BaseException | None,
    events: list[dict[str, Any]],
    requested: dict[str, Any],
) -> Path | None:
    import traceback
    try:
        output.mkdir(parents=True, exist_ok=True)
        snapshot = _diagnostic_file_snapshot(output)
        cmake = _find_cmake(_find_devkitpro() or Path("__missing_devkitpro__"))
        devkit = _find_devkitpro()
        tools_report = {
            "cmake": _tool_version([str(cmake), "--version"]) if cmake else {
                "found": False, "path": None
            },
            "arm_none_eabi_gcc": _tool_version([
                str(devkit / "devkitARM" / "bin" /
                    ("arm-none-eabi-gcc.exe" if os.name == "nt" else "arm-none-eabi-gcc")),
                "--version",
            ]) if devkit else {"found": False, "path": None},
            "ninja": _tool_version([shutil.which("ninja") or "ninja", "--version"]),
        }
        diagnostic = {
            "schema": "ben10-master-diagnostic-v1",
            "purpose": "Single-file handoff containing build result, source reports, logs, environment and next-step evidence.",
            "requested_run": requested,
            "result": result,
            "error": None if error is None else {
                "type": type(error).__name__,
                "message": str(error),
                "traceback": "".join(traceback.format_exception(
                    type(error), error, error.__traceback__
                ))[-30000:],
            },
            "progress_events": events,
            "tools": tools_report,
            "evidence": snapshot,
            "truthfulness": {
                "native_link_is_not_gameplay_proof": True,
                "gameplay_hardware_verified": False,
                "fps_hardware_verified": False,
                "cia_allowed_only_after_console_boot_validation": True,
            },
        }
        path = output / "BEN10-MASTER-DIAGNOSTIC.json"
        path.write_text(
            json.dumps(diagnostic, indent=2, ensure_ascii=False, default=str) + "\n",
            encoding="utf-8",
        )
        return path
    except (OSError, TypeError, ValueError) as exc:
        # Preserve the original build exception; expose report-write failure to stderr.
        print(f"Could not write master diagnostic report: {exc}", file=sys.stderr)
        return None


def run_builder(iso: Path, output: Path, sdk_zip: Path | None = None,
                load_base: str = DEFAULT_LOAD_BASE, generate_aot: bool = True,
                build_3ds: bool = True, progress=None) -> dict[str, Any]:
    """Run the build and always emit one consolidated diagnostic handoff JSON."""
    events: list[dict[str, Any]] = []
    def capture_progress(percent, stage, detail):
        events.append({
            "percent": int(percent),
            "stage": str(stage),
            "detail": str(detail),
        })
        if progress:
            progress(percent, stage, detail)

    requested = {
        "iso_path": str(iso),
        "output_path": str(output),
        "sdk_zip": str(sdk_zip) if sdk_zip else None,
        "load_base": load_base,
        "generate_aot": bool(generate_aot),
        "build_3ds": bool(build_3ds),
    }
    try:
        result = _run_builder_impl(
            iso, output, sdk_zip, load_base, generate_aot, build_3ds,
            progress=capture_progress,
        )
    except Exception as exc:
        try:
            normalized_output = _normalize_host_path(output, "pasta de saída")
        except Exception:
            normalized_output = Path(output).expanduser()
        report_path = _write_master_diagnostic(
            normalized_output, None, exc, events, requested
        )
        if report_path:
            try:
                setattr(exc, "master_diagnostic_path", str(report_path))
            except Exception:
                pass
        raise
    report_path = _write_master_diagnostic(
        _normalize_host_path(output, "pasta de saída"), result, None,
        events, requested,
    )
    result["master_diagnostic"] = str(report_path) if report_path else None
    # Keep the legacy report in sync with the master report location.
    legacy = Path(result.get("report_path", "")) if result.get("report_path") else None
    return result


def native_3dsx_artifact_exists(report: dict[str, Any]) -> bool:
    """Return true only when this run produced an actual non-empty game 3DSX."""
    native = report.get("native_3ds_build") or {}
    artifact = native.get("artifact_3dsx")
    if not artifact:
        return False
    try:
        path = Path(artifact)
        return path.is_file() and path.stat().st_size > 0
    except (OSError, TypeError, ValueError):
        return False


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--iso", required=True, type=Path)
    parser.add_argument("--sdk-zip", type=Path, help="P3P3DS-Builder SDK ZIP (0.3.3 or compatible)")
    parser.add_argument("--output", type=Path, default=Path("Ben10_Builder_Output"))
    parser.add_argument("--load-base", default=DEFAULT_LOAD_BASE)
    parser.add_argument("--skip-aot", action="store_true")
    parser.add_argument("--no-build-3ds", action="store_true", help="Only analyze and generate AOT; do not cross-compile the New 3DS executable.")
    args = parser.parse_args()
    try:
        report = run_builder(args.iso, args.output, args.sdk_zip, args.load_base,
                             not args.skip_aot, not args.no_build_3ds)
    except (BuilderError, OSError, ValueError, zipfile.BadZipFile) as exc:
        print(f"Builder failed: {exc}", file=sys.stderr)
        return 2
    print(json.dumps({"build_status": report["build_status"],
                      "disc_id": report["game"]["disc_id"],
                      "aot_codegen": report["aot_codegen"],
                      "outputs": report["outputs"],
                      "native_3ds_build": report.get("native_3ds_build"),
                      "report": str(args.output.resolve() / "ben10-builder-report.json")},
                     indent=2, ensure_ascii=False))
    if not args.no_build_3ds and not native_3dsx_artifact_exists(report):
        return 3
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
