# Compatibility

| Target | Source or reference evidence | Implementation | Board verification |
| --- | --- | --- | --- |
| D213 + AIC8800D40 | SDK maps D40 to vendor D80 profile and expects F1 `c8a1:0082`. SDMC2, four-bit bus, configured 40 MHz SDIO clock. | CIS and CCCR snapshot, compile/link coverage in the experiment. | MSH, enumeration, and read-only CMD52 passed on one board with the UART0 diagnostic image built November 26, 2026. F1 `c8a1:0082`, F2 `c8a1:0182`, and 2048-byte CIS maximum block size on both. |
| D80 SDIO | K230 and TGOSKits use F1, v3 register map, 512-byte FIFO, CRC-8 and credit gating. K230 declares SDIO message API 33. | Command encoding, transfer padding, version payload decoding with host coverage. | Pending. |
| D40 Wi-Fi bandwidth | D40 reference material describes up to 40 MHz RF channel width. USB D40-family behavior demonstrates that D80 IDs and reported modem capability can overstate width. SDIO bus clock is independent of RF width. | Width enforcement pending until WLAN port. | Pending. |
| D40 with alternate D80 SDIO images | Distinct FMAC/patch bytes and RX envelopes in reviewed sources. | Compatibility unresolved per revision and image. | Pending. |
| D40L / D80N / D80X2 | K230 USB support and vendor Linux mappings are transport- and revision-specific. CanMV's firmware repository flags missing D80N/D80X2 SDIO paths. | Pending. | Pending. |
| STA / WPA2, SoftAP / WPA2 | K230 has relevant WLAN Offload paths. | Pending. | Pending. |
| AP+STA, SCC / MCC | K230 SCC is an upstream baseline. Wire channel-context events are insufficient to infer support on D40 firmware. | Pending. VIF count, context count and MCC remain unknown. | Pending. |
| BT Classic coexistence | Vendor baseline uses SDIO patch setup plus UART H:4. | Pending. | Pending. |

The D213 UART log reports `CCCR=0x43`, `IOEx=0x00` and `IORx=0x00` before
the probe. The open driver read `0xf3078820` and `0x88200002` on D213
through the F1 CMD53 ROM mailbox, matching the vendor boot and identifying
`chip_id=7`, `chip_sub_id=2`. The final confirmation was `0x0401` in a
512-byte transfer with control type `0x11` and response offset 16.
After the first probe, consecutive snapshots showed `IOEx=0x00` and
`IORx=0x06`. A second probe in the same boot returned the same ROM words
and confirmation metadata with `rc=0` and `cleanup=0`. Subsequent snapshots
still showed `IOEx=0x00` and `IORx=0x06`. The UART transcript has no
timestamps to establish a duration. The CIS maximum is a function
capability and the 512-byte mailbox block size is a host transport setting.
F2's runtime role remains unverified on this board.

The same board's vendor boot succeeded with a D80 SDIO v3 host profile at
20 MHz and a 512-byte function block setting. It reported `chip_id=7`,
`chip_sub_id=2` from ROM words `0xf3078820` and `0x88200002`. The vendor
host loaded 330500 bytes at `0x00120000` and reported BT patch `ba7a7b5`.
The upload size matches the normal Luban-Lite D80 SDIO array. The runtime
FMAC version and an on-target image digest were unavailable in the log.

The open driver uploaded 330500 bytes and reached runtime IPC on the same
D213 board. `DBG_START_APP_CFM` carried `0x00000021`. `MM_VERSION_CFM`
used offset 16 and reported LMAC `0x06090101`, features `0x01e877d7`,
32 stations, and 4 VIFs. `IOEx=0x02` after successful startup confirms
that only F1 was enabled. The VIF probe allocated STA index 0 and AP
index 1 in the same session and received both removal confirmations.
RF calibration and passive scan passed. A phone discovered the open SoftAP
and the AP received authentication requests. STA association, AP client
association and concurrent traffic remain pending.
