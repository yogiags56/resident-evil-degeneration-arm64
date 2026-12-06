# Stage 128B.6C — Android ARM64 bootstrap artifact verification

## Source and CI provenance

- Source commit: `fa15a570bb66a614aa01e6667c43f92fbedf6310`
- GitHub Actions Android ARM64 run: `47665132008` (run 951)
- GitHub Actions Source checks run: `47665132066` (run 2518)
- Both jobs completed successfully.
- Android job completed the app build, ELF verification, artifact collection and artifact upload steps.

## Artifact identity

Artifact: `resident-evil-degeneration-arm64-stage123d-xe3u-relocation.zip`

Artifact SHA-256 reported by GitHub Actions:
`56597685c55b1af6183d24783b7c8c032b9209700f6ffbdee4f34c4f75a0e40f`

The uploaded artifact manifest reports:

- `build_kind = bootstrap-probe-only`
- `game_ready = false`
- `abi = arm64-v8a`
- `min_sdk = 23`
- `proprietary_game_assets_included = false`

The APK is `resident-evil-degeneration-arm64-bootstrap-probe.apk` (317,960 bytes), SHA-256:
`7564fa693b31f9010beb20fd19076464b84e168328325f22006af8a242aec073`

The packaged native library is `libre_asset_probe.so` (293,864 bytes), SHA-256:
`ab229a500075b4a9c325ee10772e9050be58ee491bed92c938d0e792593938c8`

The unstripped intermediate is `libre_asset_probe-unstripped.so` (910,864 bytes), SHA-256:
`ddddd79c1e3474b2ac20946dacbc97c65ed07c2e8114fc31f36a7e97fad04edf`

The static Android ARM64 liblzma archive is `liblzma-android-arm64.a` (1,943,360 bytes), SHA-256:
`aae6b053b87d8b5429fbc687f1c47769ff2ab97beb2e42e9bb02555250228226`

## Independent ELF / APK inspection

The downloaded CI artifact was inspected without executing the APK.

The packaged `libre_asset_probe.so` is:
- ELF64, little-endian;
- `ET_DYN`;
- `AArch64`;
- Android NDK r30 output targeting Android API 23.

The APK contains `lib/arm64-v8a/libre_asset_probe.so`, the Android manifest, DEX files and signing metadata. It does not contain the proprietary original game image or original ARM32 game DSO.

The probe DSO has no `PT_TLS` program header, no `STT_TLS` symbols, and no AArch64 TLS relocation type in its relocation table. It does contain ordinary `R_AARCH64_JUMP_SLOT` imports whose symbol names include functions such as `re_guest_tls_create` and `re_guest_tls_dtv_bind`. These are ordinary function imports for the project's TLS helper API; they must not be mistaken for ELF TLS relocations merely because the function names contain the substring `tls`.

## Interpretation boundary

This proves that the current Android ARM64 bootstrap probe builds, packages, and passes the CI ELF verification stage. It does not prove:
- the original ARM32 `libjirobiodg.so` TLS model;
- the ABI-visible guest TCB/DTV layout;
- guest `__tls_get_addr` behavior;
- Bionic/guest thread-pointer switching;
- the original XE3U game image boots; or
- the game is playable.

The original donor APK must still be audited locally with `tools/guest_arm_tls_binary_audit.py`. Its proprietary contents remain excluded from Git. The XE3U `biohazard.s3e` game image needs a distinct code/fixup audit and must not be misinterpreted as ELF.

## Decision

Stage 128B.6C confirms Android ARM64 bootstrap packaging only. Do not close the TLS investigation or mark the original game ready. Keep Stage 128B.7 gated on evidence from the original ELF32 ARM DSO and any TLS-related XE3U code paths.
