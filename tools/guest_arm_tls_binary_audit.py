#!/usr/bin/env python3
"""Read-only TLS evidence audit for locally supplied ELF32 ARM DSOs or APKs.

The tool never executes guest code and never modifies an APK/ELF input. For an APK,
it scans lib/**/*.so entries and reports PT_TLS, ARM TLS relocations, TLS symbols,
and resolver references using a local readelf/llvm-readelf executable.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import re
import shutil
import subprocess
import sys
import tempfile
import zipfile
from pathlib import Path
from typing import Any

TLS_RELOCATION = re.compile(r"\bR_ARM_(?:THM_)?TLS_[A-Z0-9_]+\b")
TLS_SYMBOL_TYPE = re.compile(r"\bTLS\b")
TLS_RESOLVER_NAMES = ("__tls_get_addr", "___tls_get_addr", "__aeabi_read_tp")


class TLSAuditError(ValueError):
    """Invalid input or unavailable static-analysis tool."""


def _resolve_readelf(requested: str) -> str:
    if requested != "auto":
        resolved = shutil.which(requested)
        if resolved:
            return resolved
        candidate = Path(requested)
        if candidate.is_file():
            return str(candidate.resolve())
        raise TLSAuditError(f"readelf tool not found: {requested}")
    for name in ("llvm-readelf", "readelf"):
        resolved = shutil.which(name)
        if resolved:
            return resolved
    raise TLSAuditError(
        "No readelf tool found. Install GNU binutils or LLVM, or pass --readelf "
        "with the full executable path (for example Android NDK llvm-readelf)."
    )


def _run_readelf(tool: str, option: str, file_path: Path, timeout: int) -> str:
    try:
        result = subprocess.run(
            [tool, option, str(file_path)],
            check=False,
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
            timeout=timeout,
        )
    except subprocess.TimeoutExpired as exc:
        raise TLSAuditError(f"readelf timed out while running {option}") from exc
    except OSError as exc:
        raise TLSAuditError(f"could not execute readelf: {exc}") from exc
    if result.returncode != 0:
        detail = (result.stderr or result.stdout).strip()
        raise TLSAuditError(
            f"readelf {option} failed for {file_path.name}: "
            f"{detail[:1200] or f'exit {result.returncode}'}"
        )
    return result.stdout


def summarize_readelf(
    header: str, program_headers: str, dynamic: str, relocations: str, symbols: str,
    arm_attributes: str = "", notes: str = "",
) -> dict[str, Any]:
    """Extract TLS-specific records while preserving the exact readelf evidence."""
    header_fields: dict[str, str] = {}
    for line in header.splitlines():
        match = re.match(r"^\s*(Class|Data|Type|Machine|Flags):\s*(.*?)\s*$", line)
        if match:
            header_fields[match.group(1).lower()] = match.group(2)

    pt_tls_lines = [
        line.rstrip()
        for line in program_headers.splitlines()
        if re.match(r"^\s*TLS\s", line)
    ]
    tls_relocation_lines = [
        line.rstrip()
        for line in relocations.splitlines()
        if TLS_RELOCATION.search(line)
    ]
    resolver_relocation_lines = [
        line.rstrip()
        for line in relocations.splitlines()
        if any(name in line for name in TLS_RESOLVER_NAMES)
        and line.rstrip() not in tls_relocation_lines
    ]
    tls_symbol_lines = [
        line.rstrip()
        for line in symbols.splitlines()
        if TLS_SYMBOL_TYPE.search(line)
        or any(name in line for name in TLS_RESOLVER_NAMES)
    ]
    needed_lines = [
        line.strip()
        for line in dynamic.splitlines()
        if re.search(r"\(NEEDED\)", line)
    ]
    dynamic_tls_lines = [
        line.rstrip()
        for line in dynamic.splitlines()
        if re.search(r"TLS|FLAGS", line, re.IGNORECASE)
    ]
    arm_attribute_tags = []
    for line in arm_attributes.splitlines():
        match = re.match(r"^\s*(Tag_[A-Za-z0-9_]+):\s*(.*?)\s*$", line)
        if match:
            arm_attribute_tags.append({"tag": match.group(1), "value": match.group(2)})
    gnu_build_ids = [
        match.group(1).lower()
        for match in re.finditer(r"\bBuild ID:\s*([0-9a-fA-F]+)", notes)
    ]
    relocation_models = {
        "general_dynamic": [],
        "local_dynamic": [],
        "initial_exec": [],
        "local_exec": [],
        "dynamic_module_offset": [],
        "tls_descriptor": [],
        "other_tls": [],
    }
    for line in tls_relocation_lines:
        kind_match = re.search(r"\bR_ARM_(?:THM_)?(TLS_[A-Z0-9_]+)\b", line)
        if not kind_match:
            continue
        kind = kind_match.group(1)
        if kind in {"TLS_GD32"}:
            bucket = "general_dynamic"
        elif kind in {"TLS_LDM32", "TLS_LDO32"}:
            bucket = "local_dynamic"
        elif kind in {"TLS_IE32", "TLS_IE12GP"}:
            bucket = "initial_exec"
        elif kind in {"TLS_LE32", "TLS_LE12", "TLS_TPOFF32"}:
            bucket = "local_exec"
        elif kind in {"TLS_DTPMOD32", "TLS_DTPOFF32"}:
            bucket = "dynamic_module_offset"
        elif kind in {"TLS_DESC", "TLS_GOTDESC", "TLS_CALL", "TLS_DESCSEQ",
                      "TLS_DESCSEQ16", "TLS_DESCSEQ32"}:
            bucket = "tls_descriptor"
        else:
            bucket = "other_tls"
        relocation_models[bucket].append(line)

    parsed_pt_tls = []
    parse_warnings = []
    for line in pt_tls_lines:
        fields = line.split()
        try:
            if len(fields) < 8:
                raise ValueError("expected TLS type plus seven columns")
            parsed_pt_tls.append({
                "offset": int(fields[1], 16),
                "virtual_address": int(fields[2], 16),
                "physical_address": int(fields[3], 16),
                "file_size": int(fields[4], 16),
                "memory_size": int(fields[5], 16),
                "flags": fields[6],
                "alignment": int(fields[7], 16),
            })
        except (ValueError, IndexError):
            parse_warnings.append(f"Could not parse PT_TLS row: {line.strip()}")

    parsed_tls_symbols = []
    for line in symbols.splitlines():
        match = re.match(
            r"^\\s*\\d+:\\s+([0-9a-fA-F]+)\\s+(\\d+)\\s+TLS\\s+\\S+\\s+\\S+\\s+(\\S+)\\s*(.*)$",
            line,
        )
        if match:
            value, size, section, name = match.groups()
            parsed_tls_symbols.append({
                "value": int(value, 16),
                "size": int(size, 10),
                "section": section,
                "name": name.strip(),
                "defined": section not in {"UND", "ABS"},
            })

    defined_tls_symbols = [item for item in parsed_tls_symbols if item["defined"]]
    cross_validation_errors = []
    if len(parsed_pt_tls) != len(pt_tls_lines):
        parse_warnings.append("One or more PT_TLS rows could not be parsed.")
    if len(parsed_pt_tls) == 1:
        segment = parsed_pt_tls[0]
        if segment["file_size"] > segment["memory_size"]:
            cross_validation_errors.append("PT_TLS p_filesz exceeds p_memsz.")
        alignment = segment["alignment"]
        if alignment not in {0, 1} and alignment & (alignment - 1):
            cross_validation_errors.append("PT_TLS p_align is not zero, one, or a power of two.")
        for symbol in defined_tls_symbols:
            if symbol["value"] + symbol["size"] > segment["memory_size"]:
                cross_validation_errors.append(
                    f"Defined STT_TLS symbol {symbol['name']!r} extends beyond PT_TLS p_memsz."
                )
    elif not parsed_pt_tls and defined_tls_symbols:
        cross_validation_errors.append(
            "Defined STT_TLS symbols exist but this ELF has no PT_TLS program header."
        )
    elif len(parsed_pt_tls) > 1:
        parse_warnings.append("Multiple PT_TLS rows found; symbol extent checks are not applied.")

    if cross_validation_errors:
        cross_validation_status = "inconsistent"
    elif parse_warnings:
        cross_validation_status = "incomplete"
    else:
        cross_validation_status = "consistent"

    return {
        "elf": header_fields,
        "pt_tls": {
            "present": bool(pt_tls_lines),
            "count": len(pt_tls_lines),
            "entries": pt_tls_lines,
            "parsed": parsed_pt_tls,
        },
        "stt_tls_symbols": {
            "count": len(tls_symbol_lines),
            "parsed_count": len(parsed_tls_symbols),
            "defined_count": len(defined_tls_symbols),
            "entries": parsed_tls_symbols,
        },
        "pt_tls_stt_tls_cross_validation": {
            "status": cross_validation_status,
            "errors": cross_validation_errors,
            "warnings": parse_warnings,
        },
        "tls_relocations": {
            "count": len(tls_relocation_lines),
            "entries": tls_relocation_lines,
        },
        "tls_relocation_models": {
            key: {"count": len(value), "entries": value}
            for key, value in relocation_models.items()
        },
        "resolver_relocations": {
            "count": len(resolver_relocation_lines),
            "entries": resolver_relocation_lines,
        },
        "tls_and_resolver_symbols": {
            "count": len(tls_symbol_lines),
            "entries": tls_symbol_lines,
        },
        "dynamic_dependencies": needed_lines,
        "dynamic_tls_metadata": dynamic_tls_lines,
        "arm_attributes": [line.rstrip() for line in arm_attributes.splitlines() if line.strip()],
        "arm_attribute_tags": arm_attribute_tags,
        "gnu_build_ids": gnu_build_ids,
        "notes": [line.rstrip() for line in notes.splitlines() if line.strip()],
        "interpretation_limits": [
            "No PT_TLS header means only that this specific ELF object has no PT_TLS segment.",
            "No TLS relocation in this report does not prove that the containing APK or XE3U game image never uses TLS.",
            "Resolver symbol presence does not prove that a callsite uses it or that its ABI is compatible.",
            "The script records readelf evidence; it does not infer TP variant, TCB layout, DTV generation semantics, or game startup compatibility.",
        ],
    }


def _audit_object(
    label: str,
    data: bytes,
    source_path: Path,
    tool: str,
    tool_version: str,
    timeout: int,
) -> dict[str, Any]:
    # Close the temporary file before invoking readelf. Windows does not
    # permit a second process to reopen a NamedTemporaryFile while its handle
    # is still open with the default sharing flags.
    with tempfile.TemporaryDirectory(prefix="re-tls-audit-") as temp_dir:
        file_path = Path(temp_dir) / "audit-input.so"
        file_path.write_bytes(data)
        outputs = {
            option: _run_readelf(tool, option, file_path, timeout)
            for option in ("-hW", "-lW", "-dW", "-rW", "-sW", "-AW", "-nW")
        }
    return {
        "member": label,
        "size_bytes": len(data),
        "sha256": hashlib.sha256(data).hexdigest(),
        "tool": {"path": tool, "version": tool_version},
        "evidence": summarize_readelf(
            outputs["-hW"], outputs["-lW"], outputs["-dW"],
            outputs["-rW"], outputs["-sW"], outputs["-AW"], outputs["-nW"]
        ),
    }


def _validate_expected_hash(value: str | None, label: str) -> str | None:
    if value is None:
        return None
    normalized = value.lower()
    if not re.fullmatch(r"[0-9a-f]{64}", normalized):
        raise TLSAuditError(f"{label} must be exactly 64 hexadecimal characters")
    return normalized


def audit_input(
    input_path: Path, readelf: str = "auto", member: str | None = None,
    timeout: int = 30, expected_input_sha256: str | None = None,
    expected_object_sha256: str | None = None, require_elf32_arm: bool = False,
) -> dict[str, Any]:
    if not input_path.is_file():
        raise TLSAuditError(f"input file does not exist: {input_path}")
    expected_input_sha256 = _validate_expected_hash(
        expected_input_sha256, "expected input SHA-256"
    )
    expected_object_sha256 = _validate_expected_hash(
        expected_object_sha256, "expected object SHA-256"
    )
    input_data = input_path.read_bytes()
    input_sha256 = hashlib.sha256(input_data).hexdigest()
    if expected_input_sha256 and input_sha256 != expected_input_sha256:
        raise TLSAuditError(
            f"input SHA-256 mismatch: expected {expected_input_sha256}, got {input_sha256}"
        )
    tool = _resolve_readelf(readelf)
    try:
        version = subprocess.run(
            [tool, "--version"], check=False, capture_output=True, text=True,
            encoding="utf-8", errors="replace", timeout=timeout
        )
    except (OSError, subprocess.TimeoutExpired) as exc:
        raise TLSAuditError(f"could not query readelf version: {exc}") from exc
    if version.returncode != 0:
        raise TLSAuditError(f"readelf --version failed: {version.stderr.strip()}")
    tool_version = (version.stdout or version.stderr).splitlines()[0].strip()

    reports: list[dict[str, Any]] = []
    if zipfile.is_zipfile(input_path):
        try:
            with zipfile.ZipFile(input_path) as archive:
                if member:
                    try:
                        selected = [archive.getinfo(member)]
                    except KeyError as exc:
                        raise TLSAuditError(f"APK member not found: {member}") from exc
                else:
                    selected = [
                        info for info in archive.infolist()
                        if not info.is_dir()
                        and info.filename.startswith("lib/")
                        and info.filename.lower().endswith(".so")
                    ]
                if not selected:
                    raise TLSAuditError(
                        "No native .so members found. Supply an APK containing lib/**/*.so "
                        "or pass a standalone ELF file."
                    )
                if expected_object_sha256 and len(selected) != 1:
                    raise TLSAuditError(
                        "--expected-object-sha256 requires --member to select exactly one APK object"
                    )
                for info in selected:
                    try:
                        data = archive.read(info)
                    except (OSError, RuntimeError, zipfile.BadZipFile) as exc:
                        raise TLSAuditError(f"could not read APK member {info.filename}: {exc}") from exc
                    if not data.startswith(b"\x7fELF"):
                        continue
                    object_sha256 = hashlib.sha256(data).hexdigest()
                    if expected_object_sha256 and object_sha256 != expected_object_sha256:
                        raise TLSAuditError(
                            f"object SHA-256 mismatch for {info.filename}: "
                            f"expected {expected_object_sha256}, got {object_sha256}"
                        )
                    object_report = _audit_object(
                        info.filename, data, input_path, tool, tool_version, timeout
                    )
                    if require_elf32_arm:
                        elf = object_report["evidence"]["elf"]
                        if elf.get("class") != "ELF32" or elf.get("machine") != "ARM":
                            raise TLSAuditError(
                                f"{info.filename} is not ELF32/ARM "
                                f"(class={elf.get('class', 'unknown')}, "
                                f"machine={elf.get('machine', 'unknown')})"
                            )
                    reports.append(object_report)
        except zipfile.BadZipFile as exc:
            raise TLSAuditError(f"invalid APK/ZIP archive: {exc}") from exc
        if not reports:
            raise TLSAuditError("Selected APK members did not contain ELF files")
        input_kind = "apk"
    else:
        data = input_data
        object_sha256 = hashlib.sha256(data).hexdigest()
        if expected_object_sha256 and object_sha256 != expected_object_sha256:
            raise TLSAuditError(
                f"object SHA-256 mismatch: expected {expected_object_sha256}, got {object_sha256}"
            )
        if not data.startswith(b"\x7fELF"):
            raise TLSAuditError(
                "input is neither an APK/ZIP with native libraries nor an ELF file. "
                "The original biohazard.s3e is an XE3U container, not an ELF."
            )
        object_report = _audit_object(
            input_path.name, data, input_path, tool, tool_version, timeout
        )
        if require_elf32_arm:
            elf = object_report["evidence"]["elf"]
            if elf.get("class") != "ELF32" or elf.get("machine") != "ARM":
                raise TLSAuditError(
                    f"{input_path.name} is not ELF32/ARM "
                    f"(class={elf.get('class', 'unknown')}, "
                    f"machine={elf.get('machine', 'unknown')})"
                )
        reports.append(object_report)
        input_kind = "elf"

    return {
        "schema": "resident-evil-degeneration-arm-tls-binary-audit/v1",
        "input": {
            "path": input_path.name,
            "kind": input_kind,
            "size_bytes": input_path.stat().st_size,
            "sha256": input_sha256,
        },
        "hash_verification": {
            "expected_input_sha256": expected_input_sha256,
            "input_verified": bool(expected_input_sha256),
            "expected_object_sha256": expected_object_sha256,
            "object_verified": bool(expected_object_sha256),
        },
        "objects_scanned": len(reports),
        "objects": reports,
        "decision_policy": [
            "Treat each PT_TLS header, relocation and symbol as evidence for that ELF object only.",
            "Keep XE3U game-image analysis separate from ELF32 DSO analysis.",
            "Do not implement an ABI-visible TCB/DTV or resolver solely from symbol-name presence.",
        ],
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input", type=Path, help="locally supplied original APK or ELF32 ARM DSO")
    parser.add_argument("--readelf", default="auto", help="readelf/llvm-readelf executable or auto")
    parser.add_argument("--member", help="specific APK member, e.g. lib/armeabi/libjirobiodg.so")
    parser.add_argument("--timeout", type=int, default=30, help="timeout per readelf invocation")
    parser.add_argument("--expected-input-sha256", help="require exact SHA-256 of the APK/ELF input")
    parser.add_argument("--expected-object-sha256", help="require exact SHA-256 of the single selected ELF object")
    parser.add_argument(
        "--require-elf32-arm", action="store_true",
        help="reject any scanned object that is not ELF32 with e_machine=ARM"
    )
    parser.add_argument("--json", type=Path, help="optional machine-readable JSON output path")
    args = parser.parse_args()
    if args.timeout <= 0:
        parser.error("--timeout must be positive")
    try:
        report = audit_input(
            args.input, args.readelf, args.member, args.timeout,
            args.expected_input_sha256, args.expected_object_sha256,
            args.require_elf32_arm
        )
        rendered = json.dumps(report, indent=2)
        if args.json:
            args.json.parent.mkdir(parents=True, exist_ok=True)
            args.json.write_text(rendered + "\n", encoding="utf-8")
        print(rendered)
        return 0
    except (OSError, TLSAuditError) as exc:
        parser.error(str(exc))
    return 2


if __name__ == "__main__":
    raise SystemExit(main())
