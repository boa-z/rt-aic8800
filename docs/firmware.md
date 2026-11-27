# Firmware

Firmware and Bluetooth patches carry vendor terms. The host package does
not include, fetch automatically, or redistribute those files. Confirm the
right to use and distribute each artifact, including inside a board image.

These SHA-256 values identify reference bytes, not a supported manifest.
Luban-Lite values hash the little-endian `uint32_t` payload from its embedded
arrays. CanMV values hash the raw SDIO files.

| Variant / asset | Luban-Lite bytes and SHA-256 | CanMV bytes and SHA-256 |
| --- | --- | --- |
| `fmacfw_8800d80_u02` | 330500 `924a88996449678e854e819a89689edb3447f0719402b3dbd5e8455d32e204be` | 341200 `d2c7b7ac0bf8682c976c0c2da34f204c9b2f1ef8821252c6348a3016bd638f24` |
| `fmacfw_8800d80_h_u02` | 330108 `fc1e06477786f3502e171aead6f14e4e0e034b9d264591a2410ff48e9132fcb6` | 341768 `6c197eacc6917e253c2085fd3b3da0879005d0ebe37ccde3bd4be38f261f9b4e` |
| `fw_adid_8800d80_u02` | 1708 `a526cbd02fcdc495f049f3ad6b5933cb08cd984b16790c716a060d582fee1a56` | 1708 `a526cbd02fcdc495f049f3ad6b5933cb08cd984b16790c716a060d582fee1a56` |
| `fw_patch_8800d80_u02` | 32172 `f9bd3f3fb227ccdcaebf19083602ff406767d24ae034e7c8cac23aa5bf9d868e` | 32700 `f0e2f5bbc17bc327ca7f1574ff55370dfd863d931514347bb4abc18a74f6218f` |
| `fw_patch_8800d80_u02_ext0` | 13788 `eddf736f95495a6b38f3a02c421d120639ee11866ed0143bfe6873a61949b50c` | 16136 `ca738f5ea5aca6021c4f48b60ff35e835dfdaf072a8490e3ba8ba0a42440e3e5` |
| `fw_patch_table_8800d80_u02` | 1280 `04f2e331851150751f52fedadd92bb8ad507da28317a77ee7c320fe448cf806b` | 1384 `9decb77435b7e9713e33e32da483d683b7329ed93b672b2d1b134031d7da5f67` |

The Luban-Lite normal image is labeled `fmacfw_8800d80_sdio_2025_0512_1237`.
Its H array comment ends in `_h_u01` although the array name ends in `_h_u02`.
Record the chip revision and chosen array from a vendor-backend boot before
selecting either. CanMV's SDIO files are from a later vendor SDK snapshot.

The D213 FMAC experiment supplies its 330500-byte normal image from the
SDK board adapter. The loader uses the extended D80 patch metadata and
configures 2.4 GHz operation. It follows K230 for the ROM write and start
transactions and TGOSKits for the FMAC-only sequence and runtime stack
start. The K230 and TGOSKits commit IDs are in [the source record](upstream.md).
The diagnostic RF boot applies the D213 power profile and calibration.
The Bluetooth patch flow remains separate work.

For boot enablement, pin transport, silicon revision, FMAC and patch
digests, expected IPC layout, calibration source and BT HCI version. The
D213 vendor backend initializes the combo module via SDIO and provides
Bluetooth H:4 over UART. Characterize patch application and shared power/reset
before testing BR/EDR against an independent Wi-Fi backend.
