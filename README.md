# PS5SX2-NASBridge

Experimental PS5SX2 executable for testing Vulkan (RADV) and the existing NFS reader. Direct SMB2/SMB3 ISO and CHD streaming is planned after hardware validation.

[Baseline 1 build](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/runs/49027800325) passed linking and signing. Console testing is pending. The extracted `eboot.bin` is 40,755,678 bytes with SHA-256 `4aa46d5632428bfa33c202938e90190c05eb99282b452a3ee1e26d31830c8657`.

## Test on an existing PS5SX2 installation

1. With the original executable, check the shelf and a local game. Note the firmware, PS5SX2 version and graphics settings.
2. Close PS5SX2. Back up saves, settings and the original `/data/homebrew/PPSA99203/eboot.bin` outside the app folder.
3. From a successful [link run](https://github.com/Finaldarkleaf/PS5SX2-NASBridge/actions/workflows/emulator-link.yml), download `ps5sx2-nasbridge-experimental-eboot`. Extract it and compare the file's SHA-256 with the link log. Replace only `eboot.bin`. Keep the existing assets, `sce_sys`, `sce_module/libc.prx` and Helper.
4. Check the shelf, controller input and cover rendering. Launch the same local game, check picture and audio, then return to the shelf.
5. Test a known-good ISO and CHD over NFS. For each, play through a loading transition, return to the shelf and reopen the game. Record hangs, missing graphics or slow reads.
6. If the app fails, close it and restore the original executable. Report the last successful step and sanitized `boot.log` and `stderr.log` from the configured PCSX2 data folder. Remove private paths and credentials. Never share `achievements-secrets.ini`.

## Build

The [GitHub Actions workflow](.github/workflows/emulator-link.yml) pins [PS5SX2](https://github.com/Swordpdf/PS5SX2/tree/fbc5c7ab35fff570484fb0fa3ae3b2610742da27) and reuses the emulator objects, RADV platform and driver, glslang libraries and host tools from prior runs. When artifacts expire, rebuild the matching inputs and update the run IDs together.

The workflow extracts graphics export names for link-time use only. NFS handles remote files first. For other files, close and flush pass through RADV's memory stream handlers before libc. A successful link cannot verify these paths on a console.

PS5SX2 is GPL-3.0-or-later. See [upstream licensing and credits](https://github.com/Swordpdf/PS5SX2/blob/fbc5c7ab35fff570484fb0fa3ae3b2610742da27/ps5/README.md#licence-and-credits).
