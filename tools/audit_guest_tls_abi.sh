#!/usr/bin/env bash
set -euo pipefail
usage() {
  echo "Usage: $0 <original-libjirobiodg.so> <expected-sha256> <output-directory>" >&2
  exit 2
}
[[ $# -eq 3 ]] || usage
ELF_PATH="$1"
EXPECTED_SHA="${2,,}"
OUT_DIR="$3"
[[ -f "$ELF_PATH" ]] || { echo "ELF file not found: $ELF_PATH" >&2; exit 2; }
[[ "$EXPECTED_SHA" =~ ^[0-9a-f]{64}$ ]] || { echo "Expected SHA-256 must be 64 hexadecimal characters" >&2; exit 2; }
for tool in sha256sum readelf grep awk; do
  command -v "$tool" >/dev/null 2>&1 || { echo "Missing required tool: $tool" >&2; exit 2; }
done
if command -v llvm-objdump >/dev/null 2>&1; then
  DISASM_MODE="llvm"
elif command -v arm-linux-gnueabi-objdump >/dev/null 2>&1; then
  DISASM_MODE="gnu"
elif command -v arm-linux-gnueabihf-objdump >/dev/null 2>&1; then
  DISASM_MODE="gnu-hardfloat"
else
  echo "Missing ARM-capable disassembler (llvm-objdump or arm-linux-gnueabi-objdump)" >&2
  exit 2
fi
ACTUAL_SHA="$(sha256sum "$ELF_PATH" | awk '{print tolower($1)}')"
if [[ "$ACTUAL_SHA" != "$EXPECTED_SHA" ]]; then
  echo "SHA-256 mismatch; refusing to audit an unverified binary." >&2
  echo "Expected: $EXPECTED_SHA" >&2
  echo "Actual:   $ACTUAL_SHA" >&2
  exit 3
fi
mkdir -p "$OUT_DIR"
readelf -W -h "$ELF_PATH" > "$OUT_DIR/elf-header.txt"
grep -q 'Class:.*ELF32' "$OUT_DIR/elf-header.txt" || { echo "Expected ELF32 input" >&2; exit 4; }
grep -q 'Machine:.*ARM' "$OUT_DIR/elf-header.txt" || { echo "Expected ARM ELF input" >&2; exit 4; }
readelf -W -l "$ELF_PATH" > "$OUT_DIR/program-headers.txt"
readelf -W -S "$ELF_PATH" > "$OUT_DIR/section-headers.txt"
readelf -W -d "$ELF_PATH" > "$OUT_DIR/dynamic-section.txt"
readelf -W --dyn-syms "$ELF_PATH" > "$OUT_DIR/dynamic-symbols.txt"
readelf -W -r "$ELF_PATH" > "$OUT_DIR/dynamic-relocations.txt"
if [[ "$DISASM_MODE" == "llvm" ]]; then
  llvm-objdump -d --triple=armv5t-linux-gnueabi "$ELF_PATH" > "$OUT_DIR/disassembly-arm.txt"
  llvm-objdump -d --triple=thumbv5t-linux-gnueabi "$ELF_PATH" > "$OUT_DIR/disassembly-thumb.txt"
elif [[ "$DISASM_MODE" == "gnu" ]]; then
  arm-linux-gnueabi-objdump -d "$ELF_PATH" > "$OUT_DIR/disassembly-arm.txt"
  arm-linux-gnueabi-objdump -d -M force-thumb "$ELF_PATH" > "$OUT_DIR/disassembly-thumb.txt"
else
  arm-linux-gnueabihf-objdump -d "$ELF_PATH" > "$OUT_DIR/disassembly-arm.txt"
  arm-linux-gnueabihf-objdump -d -M force-thumb "$ELF_PATH" > "$OUT_DIR/disassembly-thumb.txt"
fi
{
  echo "input=$ELF_PATH"
  echo "sha256=$ACTUAL_SHA"
  echo
  echo "=== PT_TLS / TLS program-header evidence ==="
  grep -n -E 'TLS|LOAD|PHDR' "$OUT_DIR/program-headers.txt" || true
  echo
  echo "=== STT_TLS and pthread-key symbol candidates ==="
  grep -n -E 'TLS|pthread_(key_create|key_delete|getspecific|setspecific|self|create|join)' "$OUT_DIR/dynamic-symbols.txt" || true
  echo
  echo "=== TLS relocation candidates ==="
  grep -n -E 'TLS|DTP|TPOFF|TLSDESC' "$OUT_DIR/dynamic-relocations.txt" || true
  echo
  echo "=== ARM/Thumb thread-pointer instruction candidates ==="
  grep -n -Ei '\\bmrc\\b|\\bmcr\\b|\\bc13\\b|tpidr|thread.pointer' "$OUT_DIR/disassembly-arm.txt" "$OUT_DIR/disassembly-thumb.txt" || true
} > "$OUT_DIR/tls-evidence-index.txt"
cat > "$OUT_DIR/README.txt" <<EOF
Audited ELF32 ARM binary
SHA-256: $ACTUAL_SHA

Files:
- elf-header.txt: ELF identity and ABI flags
- program-headers.txt: includes PT_TLS fields if present
- section-headers.txt: section metadata
- dynamic-section.txt: dynamic tags
- dynamic-symbols.txt: dynamic symbols; inspect STT_TLS entries
- dynamic-relocations.txt: full relocation inventory
- disassembly-arm.txt: ARM-state disassembly candidate view
- disassembly-thumb.txt: Thumb-state disassembly candidate view
- tls-evidence-index.txt: searchable candidate index only

IMPORTANT:
The ARM and Thumb disassemblies are separate candidate views of the same
executable bytes; do not treat every decoded line as a real instruction because
the ELF may mix ARM and Thumb functions and has no mapping symbols.
The candidate index is not an ABI verdict. Manually correlate any coprocessor
register access with its function, control flow, guest OS/Bionic ABI, and the
matching TLS metadata. Absence of grep matches is not proof of absence.
This script audits only the supplied ELF. It does not parse the compressed
XE3U game image and cannot establish the game's TLS convention by itself.
EOF
echo "TLS ABI evidence collected: $OUT_DIR"
echo "Verified SHA-256: $ACTUAL_SHA"
