# Upstream and reuse

| Reference | Revision | Use |
| --- | --- | --- |
| [K230 RT-Smart](https://github.com/canmv-k230/rtsmart/tree/becb68882b32b0a6268705670f076637818bc25f/kernel/bsp/maix3/drivers/extdrv/aic8800) | `becb68882b32b0a6268705670f076637818bc25f` | Apache-2.0. `aic8800_wifi.c`, `aic8800_sdio.c`, and `port/aic8800_protocol.h` supply command serialization, CRC-8, FIFO padding and `MM_VERSION_CFM` layout. The adapted C files retain attribution and upstream NOTICE. |
| [K230 firmware](https://github.com/canmv-k230/aic8800_fw/tree/2a47560abfa473ef7bff32321ef3db94a469d92d) | `2a47560abfa473ef7bff32321ef3db94a469d92d` | Vendor assets, reference and hashing only. |
| [YuzukiHD Zephyr components](https://github.com/YuzukiHD/zephyr-components/tree/ed8886e9e29d5e49d01a6774cae916b71f0bf50a/aic8800) | `ed8886e9e29d5e49d01a6774cae916b71f0bf50a` | FHOST and WPA tree for ABI study. Root Apache-2.0 and build-file SPDX coexist with RivieraWaves copyright and AICSemi All Rights Reserved notices in the AIC8800 subtree. Obtain file-level grant clarification before publication or reuse of vendor portions. |
| [TGOSKits](https://github.com/rcore-os/tgoskits/tree/4cbbc8d6a388df77f3fc243d0302e9b4653fac2d/drivers/net/aic8800) | `4cbbc8d6a388df77f3fc243d0302e9b4653fac2d` | Apache-2.0 Rust `aic8800` v0.3.3. Cross-check SDIO v3 F1, CRC-8, block padding and credit-gated mailbox. Study explicit startup states and firmware digest pinning. Its D80 startup patch config is 2.4 GHz only. |
| [CherryUSB #443](https://github.com/cherry-embedded/CherryUSB/pull/443), [#444](https://github.com/cherry-embedded/CherryUSB/pull/444) | `da9d3a34afbb20a88c20a94792ec236f2091c4f0`, `084fb84dcde01cb615aa0b8918096142b9731ab0` | Open PRs at review. USB class, boot, FMAC, STA/WPA2, lwIP. Apache and BSD source notices plus separately licensed firmware matter when selecting USB files. |
| [Radxa Linux SDK](https://github.com/radxa-pkg/aic8800/tree/5562c254b0231be34588dc608ec28c4f1d613285/src), [OpenIPC](https://github.com/OpenIPC/aic8800/tree/0e218ed686ee04a3006bb142ca70450dfa72f4d2), [Linux FullMAC v5 thread](https://lists.openwall.net/linux-kernel/2026/11/16/819) | `5562c254b0231be34588dc608ec28c4f1d613285`, `0e218ed686ee04a3006bb142ca70450dfa72f4d2`, v5 | Linux research references. The v5 series targets D80 U02 and D80N SDIO STA and splits chip-specific initialization. GPL source is excluded from the Apache baseline. |
| [Luban-Lite CarPlay](https://github.com/boa-z/luban-lite-carplay) | `bae25b6212b982b08debe5b8cf657948efaa6b4b` | D213 board and vendor behavior baseline. Host archives and vendor source stay in the SDK. |
| [AIC porting documents](https://github.com/gtxaspec/aic8800-wifi/tree/a870f7f15170a5899bf0b98769896fd1a7d4bf1e/AIC_Docs) | `a870f7f15170a5899bf0b98769896fd1a7d4bf1e` | SDIO and USB board porting reference. |

[K230 porting notes](https://www.kendryte.com/k230_rtos/en/main/advanced_development_guide/how_to_use_aic8800.html),
[VSF AIC8800M SDK](https://github.com/vsfteam/AIC8800M_SDK_vsf/tree/cec536008ab6a99f205777a6a452439ced529ecb),
[FreeWiFiCam](https://github.com/KevinACoder/freewificam/tree/7415eacc39080ac9f81c9ed8bd4cce34a636280e),
and the [SDIO firmware collection](https://github.com/lxowalle/aic8800-sdio-firmware/tree/c56f910044cc854d6c553bcb9a644f3bca5a4c38)
are additional reference candidates.

## Porting decisions

K230 Wi-Fi owns VIF mapping, channel context events, SCC, AP/STA lifecycle and
the prioritized TX/RX data plane. It depends on RT-Smart WLAN Offload for bus,
command management, authentication and network device registration. K230 SDIO
is the closest C transport to the target, but uses RT-Smart matching, workqueues
and OS types. The loader and radio use `dfs_posix.h`, plus bundled DC data
tables whose firmware provenance needs independent review. The RF test path
adds LWP dependencies. Port WLAN Offload and inspect its crypto and optional
control-device dependencies before importing Wi-Fi, firmware and radio as a
unit. K230 USB remains a separate transport. The `aic8800_tx_queue.c` build
selection is USB-specific in the pinned tree, while SDIO maintains its own
aggregate queue.

Luban-Lite's 12-object archives hold `fhost*`, `wifi_if.o`, `wlan_if.o`,
`driver_rwnx.o`, and the rwnx supplicant glue. SDK source still owns SDIO,
firmware loading, lower MAC IPC, OS/netif adaptation and BT patches. The
archives expose 334 global definitions each. `c906fd` is RISC-V ELF64
double-float, `e907f` is ELF32 single-float, and `e907fdp` is ELF32
double-float. `nm -u` reports 251/250/250 distinct undefined names before
resolving members against each other.

YuzukiHD contains matching definitions for `fhost_env`, `fhost_init`,
`fhost_from_mac_vif`, `fhost_rx_init` and `fhost_tx_cfm_push`. The C906 archive's
`fhost_env` has size `0xe0`. YuzukiHD declares VIF arrays with compile-time
`NX_VIRT_DEV_MAX`, so symbol matches alone leave structure layout, flags,
callback ownership and firmware ABI unresolved. The Allwinner SDIO port groups
`PLATFORM_ALLWIN_RT_THREAD` and `PLATFORM_ALLWIN_FREERTOS` for several paths
but still depends on Allwinner interfaces. Its Zephyr CMake selects the
FreeRTOS-flavored platform macros and its own SDIO/net/RTOS adapters.

K230 and TGOSKits agree on the TX command envelope and FIFO block alignment.
Their RX command payload starts at byte 16 and byte 12 respectively, measured
from the transport record. Save raw D213 `MM_VERSION_CFM` bytes with the exact
firmware digest before selecting an RX layout. The host-testable
`rt_aic8800_sdio_decode_control` requires the caller to choose one layout.
`rt_aic8800_decode_version` accepts the extracted K230 28-byte payload.

The D80 open-network join diagnostic uses the K230 `SCANU_RESULT_IND` frame
offsets and explicit BSSID/channel fields in `SM_CONNECT_REQ`. The scan header
was cross-checked against YuzukiHD `scanu_result_ind`, and the 320-byte
connection request layout against TGOSKits `lmac.rs`. See the pinned revisions
in the table above.

The D80 open SoftAP diagnostic uses K230's beacon upload, `APM_START_REQ`,
and `APM_STOP_REQ` sequence. The request and confirmation fields were
cross-checked against the YuzukiHD `apm_*` definitions at the pinned revision.
YuzukiHD `apm_set_bcn_ie_cfm` defines the beacon confirmation as two bytes:
status and VIF index.
The bundled D80 U02 image with SHA-256
`924a88996449678e854e819a89689edb3447f0719402b3dbd5e8455d32e204be`
stores the per-VIF beacon and length in its `0x1c08` handler, then
unconditionally writes `1` to the first confirmation byte. Validate the
echoed VIF and use `APM_START_CFM` to determine AP start success.

AP receive diagnostics follow K230's four-byte control and 60-byte data
record headers and VIF/station metadata offsets. The aggregate alignment
and data header size were cross-checked with TGOSKits `rx.rs`.
Open System authentication replies use the K230 management TX descriptor,
SDIO v3 record length and CRC, and management TX confirmation ACK bit.

For upstream sync, diff each of the cited files against its pinned commit,
review provenance for newly introduced code and data, and rerun wire vectors
before changing the recorded SHA.
