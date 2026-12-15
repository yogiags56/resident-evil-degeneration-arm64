import importlib.util
import hashlib
import tempfile
import unittest
import zipfile
from pathlib import Path
from unittest import mock
import subprocess

MODULE = Path(__file__).resolve().parents[1] / "tools" / "guest_arm_tls_binary_audit.py"
SPEC = importlib.util.spec_from_file_location("guest_arm_tls_binary_audit", MODULE)
audit = importlib.util.module_from_spec(SPEC)
assert SPEC and SPEC.loader
SPEC.loader.exec_module(audit)

HEADER = """ELF Header:
  Class: ELF32
  Data: 2's complement, little endian
  Type: DYN (Shared object file)
  Machine: ARM
  Flags: 0x5000200, Version5 EABI
"""
PROGRAM_HEADERS = """Program Headers:
  LOAD 0x000000 0x00000000 0x00000000 0x0100 0x0100 R E 0x1000
  TLS  0x000100 0x00000100 0x00000100 0x000010 0x000020 R   0x10
"""
DYNAMIC = """Dynamic section:
 0x00000001 (NEEDED) Shared library: [libc.so]
 0x0000001e (FLAGS) BIND_NOW
"""
RELOCATIONS = """Relocation section '.rel.dyn':
  Offset     Info    Type                 Sym. Value  Symbol's Name
 00001000  00000111 R_ARM_TLS_DTPMOD32     00000000    tls_counter
 00001004  00000112 R_ARM_TLS_DTPOFF32     00000000    tls_counter
 00001008  00000313 R_ARM_TLS_DESC         00000000    tls_counter
 0000100c  0000045d R_ARM_THM_TLS_CALL     00000000    __tls_get_addr
 00001010  00000581 R_ARM_THM_TLS_DESCSEQ16 00000000   tls_counter
 00001014  00000203 R_ARM_ABS32             00000000    __tls_get_addr
"""
SYMBOLS = """Symbol table '.dynsym':
   Num: Value Size Type Bind Vis Ndx Name
     1: 00000000 4 TLS GLOBAL DEFAULT UND tls_counter
     2: 00000000 0 FUNC GLOBAL DEFAULT UND __tls_get_addr
"""
ARM_ATTRIBUTES = """Attribute Section: aeabi
  Tag_CPU_name: "ARM926EJ-S"
  Tag_ABI_VFP_args: VFP registers
"""
NOTES = """Displaying notes found in: .note.gnu.build-id
  GNU                  0x00000014 NT_GNU_BUILD_ID
    Build ID: 0123456789abcdef
"""


class GuestArmTLSBinaryAuditTests(unittest.TestCase):
    def test_summary_finds_tls_segment_relocations_symbols_and_needed(self):
        result = audit.summarize_readelf(HEADER, PROGRAM_HEADERS, DYNAMIC, RELOCATIONS, SYMBOLS, ARM_ATTRIBUTES, NOTES)
        self.assertEqual(result["elf"]["machine"], "ARM")
        self.assertTrue(result["pt_tls"]["present"])
        self.assertEqual(result["pt_tls"]["count"], 1)
        self.assertEqual(result["pt_tls"]["parsed"][0]["file_size"], 0x10)
        self.assertEqual(result["pt_tls"]["parsed"][0]["memory_size"], 0x20)
        self.assertEqual(result["pt_tls"]["parsed"][0]["alignment"], 0x10)
        self.assertEqual(result["stt_tls_symbols"]["parsed_count"], 1)
        self.assertEqual(result["stt_tls_symbols"]["defined_count"], 0)
        self.assertEqual(result["pt_tls_stt_tls_cross_validation"]["status"], "consistent")
        self.assertEqual(result["tls_relocations"]["count"], 5)
        self.assertEqual(result["resolver_relocations"]["count"], 1)
        self.assertEqual(result["tls_and_resolver_symbols"]["count"], 2)
        self.assertEqual(result["dynamic_dependencies"], ["0x00000001 (NEEDED) Shared library: [libc.so]"])
        self.assertTrue(any("Tag_CPU_name" in line for line in result["arm_attributes"]))
        self.assertTrue(any("Build ID:" in line for line in result["notes"]))
        self.assertIn({"tag": "Tag_CPU_name", "value": '"ARM926EJ-S"'}, result["arm_attribute_tags"])
        self.assertIn({"tag": "Tag_ABI_VFP_args", "value": "VFP registers"}, result["arm_attribute_tags"])
        self.assertEqual(result["gnu_build_ids"], ["0123456789abcdef"])
        models = result["tls_relocation_models"]
        self.assertEqual(models["general_dynamic"]["count"], 0)
        self.assertEqual(models["tls_descriptor"]["count"], 3)
        self.assertEqual(models["dynamic_module_offset"]["count"], 2)
        self.assertEqual(models["other_tls"]["count"], 0)
        self.assertEqual(
            sum(item["count"] for item in models.values()),
            result["tls_relocations"]["count"],
        )

    def test_absent_tls_is_reported_without_claiming_global_absence(self):
        result = audit.summarize_readelf(
            HEADER, "Program Headers:\n  LOAD 0x0 0x0 0x0 0x10 0x10 R E 0x1000\n",
            DYNAMIC, "There are no relocations in this file.\n", "Symbol table empty\n"
        )
        self.assertFalse(result["pt_tls"]["present"])
        self.assertEqual(result["pt_tls_stt_tls_cross_validation"]["status"], "consistent")
        self.assertEqual(result["stt_tls_symbols"]["defined_count"], 0)
        self.assertEqual(result["tls_relocations"]["count"], 0)
        self.assertTrue(any("this specific ELF object" in item for item in result["interpretation_limits"]))

    def test_cross_validation_rejects_invalid_tls_segment_and_symbol_extent(self):
        bad_program_headers = """Program Headers:
  TLS  0x000100 0x00000100 0x00000100 0x000030 0x000020 R   0x18
"""
        defined_symbol = """Symbol table '.dynsym':
   Num: Value Size Type Bind Vis Ndx Name
     1: 00000018 16 TLS GLOBAL DEFAULT 12 tls_out_of_range
"""
        result = audit.summarize_readelf(
            HEADER, bad_program_headers, DYNAMIC, "", defined_symbol
        )
        self.assertEqual(result["pt_tls_stt_tls_cross_validation"]["status"], "inconsistent")
        self.assertTrue(any("p_filesz exceeds p_memsz" in item for item in result["pt_tls_stt_tls_cross_validation"]["errors"]))
        self.assertTrue(any("p_align" in item for item in result["pt_tls_stt_tls_cross_validation"]["errors"]))
        self.assertTrue(any("extends beyond PT_TLS" in item for item in result["pt_tls_stt_tls_cross_validation"]["errors"]))

    def test_defined_tls_symbol_without_pt_tls_is_inconsistent(self):
        defined_symbol = """Symbol table '.dynsym':
   Num: Value Size Type Bind Vis Ndx Name
     1: 00000000 4 TLS GLOBAL DEFAULT 12 tls_without_segment
"""
        result = audit.summarize_readelf(
            HEADER, "Program Headers:\\n  LOAD 0x0 0x0 0x0 0x10 0x10 R E 0x1000\\n",
            DYNAMIC, "", defined_symbol
        )
        self.assertEqual(result["stt_tls_symbols"]["defined_count"], 1)
        self.assertEqual(result["pt_tls_stt_tls_cross_validation"]["status"], "inconsistent")
        self.assertTrue(any("no PT_TLS" in item for item in result["pt_tls_stt_tls_cross_validation"]["errors"]))

    def test_standalone_elf_input_records_hash_and_report(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "libguest.so"
            path.write_bytes(b"\x7fELF" + b"synthetic")
            version = subprocess.CompletedProcess(args=[], returncode=0, stdout="GNU readelf 2.44", stderr="")
            with mock.patch.object(audit, "_resolve_readelf", return_value="/usr/bin/readelf"), \
                 mock.patch.object(audit.subprocess, "run", return_value=version), \
                 mock.patch.object(audit, "_run_readelf", side_effect=[
                     HEADER, PROGRAM_HEADERS, DYNAMIC, RELOCATIONS, SYMBOLS, ARM_ATTRIBUTES, NOTES
                 ]):
                result = audit.audit_input(path)
            self.assertEqual(result["input"]["kind"], "elf")
            self.assertEqual(result["objects_scanned"], 1)
            self.assertTrue(result["objects"][0]["evidence"]["pt_tls"]["present"])


    def test_readelf_can_reopen_temp_elf_file_before_scan(self):
        observed = []
        def fake_readelf(tool, option, file_path, timeout):
            # This second open models readelf.exe opening the temporary input.
            with open(file_path, "rb") as stream:
                observed.append(stream.read())
            return {
                "-hW": HEADER,
                "-lW": PROGRAM_HEADERS,
                "-dW": DYNAMIC,
                "-rW": RELOCATIONS,
                "-sW": SYMBOLS,
                "-AW": ARM_ATTRIBUTES,
                "-nW": NOTES,
            }[option]

        with mock.patch.object(audit, "_run_readelf", side_effect=fake_readelf):
            result = audit._audit_object(
                "libguest.so", b"\x7fELFsynthetic", Path("libguest.so"),
                "readelf.exe", "GNU readelf 2.44", 5
            )
        self.assertEqual(len(observed), 7)
        self.assertTrue(all(item == b"\x7fELFsynthetic" for item in observed))
        self.assertTrue(result["evidence"]["pt_tls"]["present"])

    def test_apk_scans_native_dso_but_skips_non_elf_asset(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "original.apk"
            with zipfile.ZipFile(path, "w") as archive:
                archive.writestr("assets/biohazard.s3e", b"XE3U-not-ELF")
                archive.writestr("lib/armeabi/libjirobiodg.so", b"\x7fELFsynthetic")
                archive.writestr("lib/arm64-v8a/libother.so", b"\x7fELF64synthetic")
            version = subprocess.CompletedProcess(args=[], returncode=0, stdout="LLVM readelf 20", stderr="")
            with mock.patch.object(audit, "_resolve_readelf", return_value="/usr/bin/llvm-readelf"), \
                 mock.patch.object(audit.subprocess, "run", return_value=version), \
                 mock.patch.object(audit, "_run_readelf", side_effect=[
                     HEADER, PROGRAM_HEADERS, DYNAMIC, RELOCATIONS, SYMBOLS, ARM_ATTRIBUTES, NOTES,
                     HEADER.replace("ELF32", "ELF64").replace("ARM", "AArch64"),
                     PROGRAM_HEADERS.replace("TLS ", "TLS "),
                     DYNAMIC, RELOCATIONS, SYMBOLS, ARM_ATTRIBUTES, NOTES,
                     HEADER.replace("ELF32", "ELF64").replace("ARM", "AArch64"),
                     PROGRAM_HEADERS, DYNAMIC, RELOCATIONS, SYMBOLS, ARM_ATTRIBUTES, NOTES
                 ]):
                result = audit.audit_input(path)
            self.assertEqual(result["input"]["kind"], "apk")
            self.assertEqual(result["objects_scanned"], 2)
            self.assertEqual(
                [item["member"] for item in result["objects"]],
                ["lib/armeabi/libjirobiodg.so", "lib/arm64-v8a/libother.so"]
            )

    def test_specific_apk_member_must_exist(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "original.apk"
            with zipfile.ZipFile(path, "w") as archive:
                archive.writestr("assets/biohazard.s3e", b"XE3U")
            version = subprocess.CompletedProcess(args=[], returncode=0, stdout="GNU readelf", stderr="")
            with mock.patch.object(audit, "_resolve_readelf", return_value="/usr/bin/readelf"), \
                 mock.patch.object(audit.subprocess, "run", return_value=version):
                with self.assertRaises(audit.TLSAuditError):
                    audit.audit_input(path, member="lib/armeabi/libjirobiodg.so")


    def test_expected_standalone_elf_hash_is_enforced_and_reported(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "libguest.so"
            payload = b"\x7fELFsynthetic-hash-pinned"
            path.write_bytes(payload)
            digest = hashlib.sha256(payload).hexdigest()
            version = subprocess.CompletedProcess(args=[], returncode=0, stdout="GNU readelf 2.44", stderr="")
            with mock.patch.object(audit, "_resolve_readelf", return_value="/usr/bin/readelf"), \
                 mock.patch.object(audit.subprocess, "run", return_value=version), \
                 mock.patch.object(audit, "_run_readelf", side_effect=[
                     HEADER, PROGRAM_HEADERS, DYNAMIC, RELOCATIONS, SYMBOLS, ARM_ATTRIBUTES, NOTES
                 ]):
                result = audit.audit_input(path, expected_input_sha256=digest, expected_object_sha256=digest)
            self.assertTrue(result["hash_verification"]["input_verified"])
            self.assertTrue(result["hash_verification"]["object_verified"])
            with self.assertRaisesRegex(audit.TLSAuditError, "input SHA-256 mismatch"):
                audit.audit_input(path, expected_input_sha256="0" * 64)
            with self.assertRaisesRegex(audit.TLSAuditError, "object SHA-256 mismatch"):
                audit.audit_input(path, expected_object_sha256="0" * 64)

    def test_expected_apk_member_hash_is_enforced(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "donor.apk"
            payload = b"\x7fELForiginal-arm-dso"
            with zipfile.ZipFile(path, "w") as archive:
                archive.writestr("lib/armeabi/libjirobiodg.so", payload)
            input_digest = hashlib.sha256(path.read_bytes()).hexdigest()
            object_digest = hashlib.sha256(payload).hexdigest()
            version = subprocess.CompletedProcess(args=[], returncode=0, stdout="LLVM readelf 20", stderr="")
            with mock.patch.object(audit, "_resolve_readelf", return_value="/usr/bin/llvm-readelf"), \
                 mock.patch.object(audit.subprocess, "run", return_value=version), \
                 mock.patch.object(audit, "_run_readelf", side_effect=[
                     HEADER, PROGRAM_HEADERS, DYNAMIC, RELOCATIONS, SYMBOLS, ARM_ATTRIBUTES, NOTES
                 ]):
                result = audit.audit_input(
                    path, member="lib/armeabi/libjirobiodg.so",
                    expected_input_sha256=input_digest,
                    expected_object_sha256=object_digest
                )
            self.assertTrue(result["hash_verification"]["input_verified"])
            self.assertTrue(result["hash_verification"]["object_verified"])
            self.assertEqual(result["objects_scanned"], 1)
            with self.assertRaisesRegex(audit.TLSAuditError, "object SHA-256 mismatch"):
                audit.audit_input(
                    path, member="lib/armeabi/libjirobiodg.so",
                    expected_object_sha256="0" * 64
                )

    def test_expected_hash_must_be_64_hex_characters(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "input.bin"
            path.write_bytes(b"\x7fELF")
            with self.assertRaisesRegex(audit.TLSAuditError, "64 hexadecimal"):
                audit.audit_input(path, expected_input_sha256="not-a-hash")


    def test_require_elf32_arm_rejects_wrong_elf_class_or_machine(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "libwrong.so"
            path.write_bytes(bytes([0x7f]) + b"ELFsynthetic")
            version = subprocess.CompletedProcess(args=[], returncode=0, stdout="LLVM readelf 20", stderr="")
            wrong_class = HEADER.replace("ELF32", "ELF64")
            with mock.patch.object(audit, "_resolve_readelf", return_value="/usr/bin/llvm-readelf"):
                with mock.patch.object(audit.subprocess, "run", return_value=version):
                    with mock.patch.object(audit, "_run_readelf", side_effect=[
                        wrong_class, PROGRAM_HEADERS, DYNAMIC, RELOCATIONS, SYMBOLS, ARM_ATTRIBUTES, NOTES
                    ]):
                        with self.assertRaisesRegex(audit.TLSAuditError, "not ELF32/ARM"):
                            audit.audit_input(path, require_elf32_arm=True)

            wrong_machine = HEADER.replace("Machine: ARM", "Machine: AArch64")
            with mock.patch.object(audit, "_resolve_readelf", return_value="/usr/bin/llvm-readelf"):
                with mock.patch.object(audit.subprocess, "run", return_value=version):
                    with mock.patch.object(audit, "_run_readelf", side_effect=[
                        wrong_machine, PROGRAM_HEADERS, DYNAMIC, RELOCATIONS, SYMBOLS, ARM_ATTRIBUTES, NOTES
                    ]):
                        with self.assertRaisesRegex(audit.TLSAuditError, "not ELF32/ARM"):
                            audit.audit_input(path, require_elf32_arm=True)

    def test_require_elf32_arm_accepts_original_arm_fixture(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "libarm.so"
            path.write_bytes(bytes([0x7f]) + b"ELFsynthetic")
            version = subprocess.CompletedProcess(args=[], returncode=0, stdout="LLVM readelf 20", stderr="")
            with mock.patch.object(audit, "_resolve_readelf", return_value="/usr/bin/llvm-readelf"):
                with mock.patch.object(audit.subprocess, "run", return_value=version):
                    with mock.patch.object(audit, "_run_readelf", side_effect=[
                        HEADER, PROGRAM_HEADERS, DYNAMIC, RELOCATIONS, SYMBOLS, ARM_ATTRIBUTES, NOTES
                    ]):
                        result = audit.audit_input(path, require_elf32_arm=True)
            self.assertEqual(result["objects_scanned"], 1)

    def test_rejects_xe3u_as_not_elf(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "biohazard.s3e"
            path.write_bytes(b"XE3U\x00\x01")
            with self.assertRaisesRegex(audit.TLSAuditError, "XE3U container"):
                audit.audit_input(path)

if __name__ == "__main__":
    unittest.main()
