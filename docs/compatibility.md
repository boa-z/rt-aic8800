# Compatibility

| Target | Source or reference evidence | Implementation | Board verification |
| --- | --- | --- | --- |
| D213 + AIC8800D40 | SDK maps D40 to vendor D80 profile and expects F1 `c8a1:0082`. SDMC2, four-bit bus, configured 40 MHz SDIO clock. | CIS and CCCR snapshot, compile/link coverage in the experiment. | Pending. |
| D80 SDIO | K230 and TGOSKits use F1, v3 register map, 512-byte FIFO, CRC-8 and credit gating. K230 declares SDIO message API 33. | Command encoding, transfer padding, version payload decoding with host coverage. | Pending. |
| D40 Wi-Fi bandwidth | D40 reference material describes up to 40 MHz RF channel width. USB D40-family behavior demonstrates that D80 IDs and reported modem capability can overstate width. SDIO bus clock is independent of RF width. | Width enforcement pending until WLAN port. | Pending. |
| D40 with alternate D80 SDIO images | Distinct FMAC/patch bytes and RX envelopes in reviewed sources. | Compatibility unresolved per revision and image. | Pending. |
| D40L / D80N / D80X2 | K230 USB support and vendor Linux mappings are transport- and revision-specific. CanMV's firmware repository flags missing D80N/D80X2 SDIO paths. | Pending. | Pending. |
| STA / WPA2, SoftAP / WPA2 | K230 has relevant WLAN Offload paths. | Pending. | Pending. |
| AP+STA, SCC / MCC | K230 SCC is an upstream baseline. Wire channel-context events are insufficient to infer support on D40 firmware. | Pending. VIF count, context count and MCC remain unknown. | Pending. |
| BT Classic coexistence | Vendor baseline uses SDIO patch setup plus UART H:4. | Pending. | Pending. |
