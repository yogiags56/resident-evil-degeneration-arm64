# Stage 128B.6D — Windows-safe local TLS audit

## Finding

The local ELF auditor previously used `NamedTemporaryFile` while keeping its handle open and passed that path to an external `readelf.exe` process. Windows sharing semantics can prevent the child process from reopening the file.

## Change

The auditor now writes each temporary ELF into a `TemporaryDirectory` using `Path.write_bytes`. The write handle is closed before any `readelf` invocation. The temporary directory is automatically removed after the scan, including on errors.

## Regression test

`test_readelf_can_reopen_temp_elf_file_before_scan` models the external process by opening the generated path independently on every readelf option. It verifies that the file is readable and contains the exact ELF bytes.

## Scope

- No original APK or game asset is uploaded or modified.
- No ELF is executed.
- This is a local tooling portability fix; it does not alter guest TLS ABI behavior.
- The original donor APK/DSO still needs to be audited locally before Stage 128B.7.
