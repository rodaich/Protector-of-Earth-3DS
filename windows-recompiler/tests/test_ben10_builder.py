import sys
import tempfile
import unittest
import zipfile
from pathlib import Path
import struct
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT))
sys.path.insert(0, str(ROOT / "windows-recompiler"))
from ben10_builder import (BuilderError, audit_aot_unsupported, audit_vfpu_candidates, build_native_3ds, native_3dsx_artifact_exists,
                             find_bundled_recompiler, parse_param_sfo, safe_extract_sdk, sha256, run_builder, _prepare_cmake_toolchain, _diagnostic_file_snapshot)


def make_sfo():
    entries = []
    keys = b"DISC_ID\0TITLE\0DISC_VERSION\0"
    values = b"ULUS-10307\0Ben 10: Protector of Earth\0" + b"1.01\0"
    key_offsets = [0, 8, 14]
    value_strings = [b"ULUS-10307\0", b"Ben 10: Protector of Earth\0", b"1.01\0"]
    data_offsets = [0, len(value_strings[0]), len(value_strings[0]) + len(value_strings[1])]
    for key_offset, value, data_offset in zip(key_offsets, value_strings, data_offsets):
        entries.append(struct.pack("<HHIII", key_offset, 0x0204, len(value), len(value), data_offset))
    header = b"\0PSF" + struct.pack("<IIII", 0x00000101, 20 + 16 * 3,
                                     20 + 16 * 3 + len(keys), 3)
    return header + b"".join(entries) + keys + values


class Ben10BuilderTests(unittest.TestCase):
    def test_finds_portable_devkitpro_next_to_builder_without_system_install(self):
        import ben10_builder
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            executable = root / "Ben10-3DS-Builder.exe"
            executable.write_bytes(b"MZ")
            bundled = root / "toolchain" / "devkitPro"
            (bundled / "cmake").mkdir(parents=True)
            (bundled / "cmake" / "3DS.cmake").write_text("# bundled toolchain")
            (bundled / "devkitARM").mkdir()
            with patch("ben10_builder.sys.executable", str(executable)), \
                 patch.dict("ben10_builder.os.environ", {}, clear=True):
                self.assertEqual(ben10_builder._find_devkitpro(), bundled.resolve())

    def test_finds_cmake_bundled_in_portable_package_without_system_path(self):
        import ben10_builder
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            executable = root / "Ben10-3DS-Builder.exe"
            executable.write_bytes(b"MZ")
            cmake = root / "toolchain" / "cmake" / "bin" / "cmake.exe"
            cmake.parent.mkdir(parents=True)
            cmake.write_bytes(b"cmake")
            devkit = root / "toolchain" / "devkitPro"
            (devkit / "cmake").mkdir(parents=True)
            (devkit / "cmake" / "3DS.cmake").write_text("# toolchain")
            (devkit / "devkitARM").mkdir()
            with (
                patch("ben10_builder.sys.executable", str(executable)),
                patch("ben10_builder.shutil.which", return_value=None),
            ):
                self.assertEqual(ben10_builder._find_cmake(devkit).resolve(), cmake.resolve())

    def test_native_3dsx_artifact_exists_accepts_real_nonempty_iso_build(self):
        with tempfile.TemporaryDirectory() as directory:
            artifact = Path(directory) / "Ben10-Protector-of-Earth.3dsx"
            artifact.write_bytes(b"native ARM11 game")
            self.assertTrue(native_3dsx_artifact_exists({
                "native_3ds_build": {"artifact_3dsx": str(artifact)}
            }))

    def test_native_3dsx_artifact_exists_rejects_missing_or_empty_output(self):
        with tempfile.TemporaryDirectory() as directory:
            artifact = Path(directory) / "Ben10-Protector-of-Earth.3dsx"
            self.assertFalse(native_3dsx_artifact_exists({
                "native_3ds_build": {"artifact_3dsx": str(artifact)}
            }))
            artifact.write_bytes(b"")
            self.assertFalse(native_3dsx_artifact_exists({
                "native_3ds_build": {"artifact_3dsx": str(artifact)}
            }))
        self.assertFalse(native_3dsx_artifact_exists({"native_3ds_build": {}}))

    def test_parse_param_sfo_identity(self):
        parsed = parse_param_sfo(make_sfo())
        self.assertEqual(parsed["DISC_ID"], "ULUS-10307")
        self.assertEqual(parsed["TITLE"], "Ben 10: Protector of Earth")
        self.assertEqual(parsed["DISC_VERSION"], "1.01")

    def test_rejects_truncated_sfo(self):
        with self.assertRaises(BuilderError):
            parse_param_sfo(b"\0PSF")

    def test_sdk_import_needs_only_recompiler_and_excludes_persona_patch_list(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            archive = root / "sdk.zip"
            with zipfile.ZipFile(archive, "w") as z:
                prefix = "P3P3DS-Builder-0.3.3/"
                z.writestr(prefix + "sdk/bin/psp_recomp.exe", b"MZ")
                z.writestr(prefix + "sdk/VERSION", b"0.3.3")
                z.writestr(prefix + "sdk/patches.txt", b"Persona-specific patches")
                z.writestr(prefix + "sdk/include/psprecomp/runtime.hpp", b"#pragma once")
            destination = safe_extract_sdk(archive, root / "sdk")
            self.assertTrue((destination / "bin/psp_recomp.exe").is_file())
            self.assertTrue((destination / "include/psprecomp/runtime.hpp").is_file())
            self.assertFalse((destination / "patches.txt").exists())

    def test_finds_bundled_recompiler_beside_standalone_builder(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            executable = root / "Ben10-3DS-Builder.exe"
            executable.write_bytes(b"MZ")
            tool = root / "tools" / "psp_recomp.exe"
            tool.parent.mkdir()
            tool.write_bytes(b"MZ")
            with patch("ben10_builder.sys.executable", str(executable)):
                self.assertEqual(find_bundled_recompiler(), tool.resolve())


    def test_aot_codegen_persists_input_provenance_for_native_build(self):
        import json
        from types import SimpleNamespace

        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            boot = root / "BOOT.BIN"
            boot.write_bytes(b"verified boot image")
            tool = root / "psp_recomp.exe"
            tool.write_bytes(b"tool")
            output = root / "output"

            def fake_run(command, **kwargs):
                generated = Path(command[command.index("--auto") + 1])
                generated.mkdir(parents=True, exist_ok=True)
                (generated / "auto_codegen_report.json").write_text(json.dumps({
                    "mode": "automatic_global_cfg",
                    "translation_units": 2
                }))
                return SimpleNamespace(returncode=0)

            with patch("ben10_builder.subprocess.run", side_effect=fake_run):
                result = __import__("ben10_builder").run_aot_codegen(boot, tool, output)

            persisted = json.loads((output / "aot-generated" / "auto_codegen_report.json").read_text())
            self.assertEqual(persisted["input_elf_sha256"], sha256(boot))
            self.assertEqual(persisted["input_elf_path"], str(boot.resolve()))
            self.assertEqual(persisted["input_elf_sha256"], result["input_elf_sha256"])

    def test_native_builder_builds_game_3dsx_target_from_matching_iso_aot_only(self):
        from types import SimpleNamespace
        import json
        import hashlib

        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            devkit = root / "devkitPro"
            (devkit / "cmake").mkdir(parents=True)
            (devkit / "cmake" / "3DS.cmake").write_text("# toolchain")
            (devkit / "cmake" / "devkitARM.cmake").write_text("# toolchain")
            (devkit / "cmake" / "dkp-initialize-path.cmake").write_text(
                'if(CMAKE_HOST_WIN32)\n\tmessage(FATAL_ERROR "CMake must be installed and launched from msys2: pacman -S cmake")\nendif()\n'
            )
            (devkit / "devkitARM").mkdir()
            source = root / "source"
            (source / "platform" / "3ds-ben10").mkdir(parents=True)
            cmake = root / "cmake.exe"
            cmake.write_bytes(b"cmake")
            # The native builder validates the Ninja executable before CMake configure.
            ninja = root / "ninja.exe"
            ninja.write_bytes(b"ninja")
            iso = root / "Ben10.iso"
            iso.write_bytes(b"selected-user-iso")
            boot = root / "BOOT.BIN"
            boot.write_bytes(b"selected-iso-boot-elf")
            output = root / "output"
            aot = output / "aot-generated"
            aot.mkdir(parents=True)
            (aot / "generated_registry.cpp").write_text("// registry")
            (aot / "generated_unit_000.cpp").write_text("// game AOT")
            (aot / "auto_codegen_report.json").write_text(json.dumps({
                "input_elf_sha256": sha256(boot),
                "mode": "automatic_global_cfg"
            }))

            calls = []
            def fake_run(command, **kwargs):
                calls.append(command)
                if "-B" in command:
                    Path(command[command.index("-B") + 1]).mkdir(parents=True, exist_ok=True)
                if "--build" in command:
                    build_dir = Path(command[command.index("--build") + 1])
                    build_dir.mkdir(parents=True, exist_ok=True)
                    (build_dir / "Ben10-Protector-of-Earth.3dsx").write_bytes(b"GAME-3DSX")
                    (build_dir / "Ben10-Protector-of-Earth.elf").write_bytes(b"GAME-ELF")
                    (build_dir / "ben10.smdh").write_bytes(b"GAME-SMDH")
                return SimpleNamespace(returncode=0)

            with (
                patch("ben10_builder._find_devkitpro", return_value=devkit),
                patch("ben10_builder._find_builder_source", return_value=source),
                patch("ben10_builder.shutil.which", side_effect=lambda name, path=None: str(cmake) if name == "cmake" else (str(root / "ninja.exe") if name == "ninja" else None)),
                patch("ben10_builder.subprocess.run", side_effect=fake_run),
            ):
                result = build_native_3ds(aot, iso, boot, output)

            build_call = next(call for call in calls if "--build" in call)
            configure_call = next(call for call in calls if "-S" in call)
            self.assertIn("ben10_native_3dsx", build_call)
            self.assertIn("-DBEN10_EXPECTED_BOOT_SHA256=" + sha256(boot), configure_call)
            self.assertEqual(Path(result["artifact_3dsx"]).read_bytes(), b"GAME-3DSX")
            self.assertTrue(Path(result["provenance_report"]).is_file())
            provenance = json.loads(Path(result["provenance_report"]).read_text())
            self.assertEqual(provenance["boot_elf_sha256"], hashlib.sha256(boot.read_bytes()).hexdigest())
            self.assertEqual(provenance["source_iso_sha256"], hashlib.sha256(iso.read_bytes()).hexdigest())
            self.assertEqual(provenance["cmake_target"], "ben10_native_3dsx")

    def test_native_builder_rejects_aot_generated_from_another_iso(self):
        import json
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            aot = root / "aot"
            aot.mkdir()
            boot = root / "BOOT.BIN"
            boot.write_bytes(b"this-iso-boot")
            (aot / "auto_codegen_report.json").write_text(json.dumps({
                "input_elf_sha256": "wrong-hash"
            }))
            devkit = root / "devkitPro"
            (devkit / "cmake").mkdir(parents=True)
            (devkit / "cmake" / "3DS.cmake").write_text("# toolchain")
            (devkit / "cmake" / "devkitARM.cmake").write_text("# toolchain")
            (devkit / "cmake" / "dkp-initialize-path.cmake").write_text(
                'if(CMAKE_HOST_WIN32)\n\tmessage(FATAL_ERROR "CMake must be installed and launched from msys2: pacman -S cmake")\nendif()\n'
            )
            (devkit / "devkitARM" / "bin").mkdir(parents=True)
            (devkit / "devkitARM" / "bin" / "arm-none-eabi-gcc").write_text("compiler")
            cmake = root / "cmake.exe"
            cmake.write_bytes(b"cmake")
            with patch("ben10_builder._find_devkitpro", return_value=devkit), \
                 patch("ben10_builder._find_builder_source", return_value=root), \
                 patch("ben10_builder.shutil.which", side_effect=lambda name, path=None: str(cmake) if name == "cmake" else None):
                with self.assertRaisesRegex(BuilderError, "does not match BOOT.BIN"):
                    build_native_3ds(aot, root / "game.iso", boot, root / "out")

    def test_vfpu_audit_classifies_instruction_families_and_ignores_non_executable_data(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "BOOT.BIN"
            data = bytearray(52 + 32 + 17)
            data[:4] = b"\x7fELF"
            data[4] = 1  # ELF32
            data[5] = 1  # little-endian
            struct.pack_into("<H", data, 18, 8)  # EM_MIPS
            struct.pack_into("<I", data, 28, 52)  # e_phoff
            struct.pack_into("<HH", data, 42, 32, 1)  # phentsize, phnum
            struct.pack_into("<IIIIIIII", data, 52,
                             1, 84, 0x08800000, 0, 17, 17, 5, 4)
            struct.pack_into("<IIII", data, 84, 0x48000000, 0x24020001, 0x4A000000, 0x60000000)
            data[100] = 0xAA  # trailing data byte, not a partial instruction
            path.write_bytes(data)

            report = audit_vfpu_candidates(path)
            self.assertEqual(report["status"], "INVENTORIED")
            self.assertEqual(report["executable_word_count"], 4)
            self.assertEqual(report["vfpu_family_candidate_word_count"], 3)
            self.assertEqual(report["family_frequency"]["vadd"], 1)
            self.assertEqual(report["executable_segments"][0]["trailing_non_instruction_bytes"], 1)
            self.assertEqual(len(report["samples"]), 3)
            self.assertIn("not full instruction disassembly", " ".join(report["limitations"]))

    def test_aot_unsupported_audit_extracts_exact_trap_pc_word_and_mnemonic(self):
        with tempfile.TemporaryDirectory() as directory:
            generated = Path(directory)
            source = generated / "generated_unit_0000.cpp"
            source.write_text(
                'rt.unsupported(0x08801234u, 0x48000000u, "cop2/vfpu not lowered yet");\\n'
                'rt.unsupported(0x08805678u, 0xFFFFFFFFu, "special? not lowered yet");\\n'
                'rt.supported(0x08809999u);\\n',
                encoding="utf-8",
            )

            report = audit_aot_unsupported(generated)
            self.assertEqual(report["status"], "UNSUPPORTED_INSTRUCTIONS_PRESENT")
            self.assertEqual(report["unsupported_instruction_count"], 2)
            self.assertEqual(report["unlowered_vfpu_instruction_count"], 1)
            self.assertEqual(report["unsupported_mnemonic_frequency"]["cop2/vfpu"], 1)
            self.assertEqual(report["samples"][0]["pc"], "0X08801234")
            self.assertEqual(report["samples"][0]["word"], "0X48000000")
            self.assertEqual(report["actionable_unsupported_candidate_count"], 2)
            self.assertEqual(report["likely_embedded_data_count"], 0)

    def test_aot_audit_flags_printable_unknown_words_as_likely_data(self):
        with tempfile.TemporaryDirectory() as directory:
            generated = Path(directory)
            source = generated / "generated_unit_0001.cpp"
            source.write_text(
                'rt.unsupported(0x08801234u, 0x73612045u, "unknown not lowered yet");\\n'
                'rt.unsupported(0x08805678u, 0x00000000u, "unknown not lowered yet");\\n',
                encoding="utf-8",
            )

            report = audit_aot_unsupported(generated)
            self.assertEqual(report["unsupported_instruction_count"], 2)
            self.assertEqual(report["likely_embedded_data_count"], 1)
            self.assertEqual(report["actionable_unsupported_candidate_count"], 1)
            self.assertEqual(
                report["likely_embedded_data_samples"][0]["classification"],
                "LIKELY_EMBEDDED_ASCII_DATA",
            )

    def test_aot_audit_filters_ascii_words_even_when_decoder_labels_vfpu_or_delay_slot(self):
        with tempfile.TemporaryDirectory() as directory:
            generated = Path(directory)
            source = generated / "generated_unit_0002.cpp"
            source.write_text(
                'rt.unsupported(0x08801000u, 0x61746166u, "vfpu0 not lowered yet");\\n'
                'rt.unsupported(0x08801004u, 0x5F74656Eu, "control flow in delay slot");\\n'
                'rt.unsupported(0x08801008u, 0x3C010001u, "lui not lowered yet");\\n',
                encoding="utf-8",
            )

            report = audit_aot_unsupported(generated)
            self.assertEqual(report["unsupported_instruction_count"], 3)
            self.assertEqual(report["likely_embedded_data_count"], 2)
            self.assertEqual(report["actionable_unsupported_candidate_count"], 1)
            self.assertEqual(report["unlowered_vfpu_instruction_count"], 1)
            self.assertEqual(report["actionable_unlowered_vfpu_candidate_count"], 0)
            self.assertEqual(len(report["actionable_unsupported_samples"]), 1)
            self.assertEqual(report["actionable_unsupported_samples"][0]["mnemonic"], "lui")
            self.assertEqual(report["actionable_unsupported_samples"][0]["pc"], "0X08801008")
            self.assertEqual(
                {x["mnemonic"] for x in report["likely_embedded_data_samples"]},
                {"vfpu0", "control flow in delay slot"},
            )

    def test_rejects_sdk_archive_without_recompiler(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            archive = root / "sdk.zip"
            with zipfile.ZipFile(archive, "w") as z:
                z.writestr("Builder/sdk/VERSION", "0.3.3")
            with self.assertRaises(BuilderError):
                safe_extract_sdk(archive, root / "out")

    def test_master_diagnostic_is_written_even_when_build_fails(self):
        import json
        from pathlib import Path
        from tempfile import TemporaryDirectory
        from unittest.mock import patch
        with TemporaryDirectory() as directory:
            root = Path(directory)
            missing_iso = root / "missing.iso"
            output = root / "output"
            with self.assertRaises(BuilderError):
                run_builder(missing_iso, output, generate_aot=False, build_3ds=False)
            report_path = output / "BEN10-MASTER-DIAGNOSTIC.json"
            self.assertTrue(report_path.is_file())
            report = json.loads(report_path.read_text(encoding="utf-8"))
            self.assertEqual(report["schema"], "ben10-master-diagnostic-v1")
            self.assertEqual(report["error"]["type"], "BuilderError")
            self.assertIn("missing.iso", report["error"]["message"])
            self.assertTrue(report["truthfulness"]["native_link_is_not_gameplay_proof"])

    def test_master_diagnostic_is_attached_to_successful_result(self):
        import json
        from pathlib import Path
        from tempfile import TemporaryDirectory
        from unittest.mock import patch
        with TemporaryDirectory() as directory:
            root = Path(directory)
            result = {"build_status": "PREFLIGHT_ONLY"}
            with patch("ben10_builder._run_builder_impl", return_value=result):
                completed = run_builder(root / "game.iso", root / "output",
                                        generate_aot=False, build_3ds=False)
            path = Path(completed["master_diagnostic"])
            self.assertTrue(path.is_file())
            report = json.loads(path.read_text(encoding="utf-8"))
            self.assertEqual(report["result"]["build_status"], "PREFLIGHT_ONLY")
            self.assertIsNone(report["error"])


    def test_windows_cmake_toolchain_stages_only_private_guard_adjustment(self):
        import re
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            devkit = root / "devkitPro"
            cmake = devkit / "cmake"
            cmake.mkdir(parents=True)
            (cmake / "3DS.cmake").write_text("include(${CMAKE_CURRENT_LIST_DIR}/devkitARM.cmake)\n")
            (cmake / "devkitARM.cmake").write_text("include(${CMAKE_CURRENT_LIST_DIR}/dkp-initialize-path.cmake)\n")
            original = (
                "cmake_minimum_required(VERSION 3.13)\n"
                "if(CMAKE_HOST_WIN32)\n"
                '\tmessage(FATAL_ERROR "CMake must be installed and launched from msys2: pacman -S cmake")\n'
                "endif()\n"
                'set(DEVKITPRO "$ENV{DEVKITPRO}")\n'
            )
            (cmake / "dkp-initialize-path.cmake").write_text(original)
            staged = _prepare_cmake_toolchain(devkit, root / "output", windows_host=True)
            self.assertTrue(staged.is_file())
            staged_init = staged.parent / "dkp-initialize-path.cmake"
            self.assertNotIn("CMake must be installed and launched from msys2", staged_init.read_text())
            self.assertIn('set(DEVKITPRO "$ENV{DEVKITPRO}")', staged_init.read_text())
            self.assertIn("CMake must be installed and launched from msys2", (cmake / "dkp-initialize-path.cmake").read_text())

    def test_master_diagnostic_omits_per_asset_json_and_nested_logs(self):
        import json
        with tempfile.TemporaryDirectory() as directory:
            output = Path(directory)
            (output / "analysis").mkdir()
            (output / "analysis" / "analysis-report.json").write_text(json.dumps({"summary": {"ok": True}}))
            (output / "analysis" / "hundreds-of-assets.json").write_text(json.dumps({"payload": "x" * 1000}))
            (output / "analysis" / "nested.log").write_text("noise" * 1000)
            (output / "native-3ds-build.log").write_text("configure failed")
            snapshot = _diagnostic_file_snapshot(output)
            self.assertIn("analysis\\analysis-report.json", snapshot["embedded_reports"])
            self.assertNotIn("analysis\\hundreds-of-assets.json", snapshot["embedded_reports"])
            self.assertEqual(set(snapshot["logs"]), {"native-3ds-build.log"})
            self.assertLess(snapshot["file_inventory"]["total_files"], 10)
            self.assertNotIn("files", snapshot)


if __name__ == "__main__":
    unittest.main()
