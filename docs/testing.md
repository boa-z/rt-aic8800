# Testing

Host CTest exercises byte vectors for a v3 command (including CRC, task
fields, and 4-byte padding), capacity and limit failures, 512-byte FIFO
rounding, the two reference RX layouts, and little-endian version decoding. CI builds GCC and Clang with
ASan/UBSan and compiles the portable library for RISC-V.

## D213 diagnostic image

Build with the [D213 experiment](porting.md). The ELF and link map live in
`output/d21x_demo128-nand-carplay_rt-thread_helloworld_rt-aic8800/images/`.
Check the map and defined symbols using the SDK toolchain.

```sh
grep -E 'libwlan_aic8800|fhost[.]o|rt_aic8800_sdio_snapshot' output/d21x_demo128-nand-carplay_rt-thread_helloworld_rt-aic8800/images/d21x.map
riscv64-unknown-elf-nm --defined-only output/d21x_demo128-nand-carplay_rt-thread_helloworld_rt-aic8800/images/d21x.elf | grep -E 'rt_aic8800_sdio_snapshot|fhost_init|aic_wifi_open'
```

Expect `rt_aic8800_sdio_snapshot` and no vendor Wi-Fi archive or listed vendor
entry points. Use the matching D213 SDK flash procedure with the experiment
image, then open UART0 at 115200 8N1 and run:

```text
aic8800 info
aic8800 sdio
```

Save a cold-boot log, the complete CIS function list, CCCR revision byte,
IOEx and IORx. Compare with a separate vendor-backend boot from the same
board. CCCR is the SDIO standard revision register. Obtain silicon revision,
firmware identity and BT patch selection from the vendor boot path.

### D80 open SoftAP diagnostic

On a fresh power cycle, run:

```text
aic8800 boot rf
aic8800 ap start AIC8800_TEST 6
aic8800 ap monitor 20
```

The D213 board has been observed broadcasting `AIC8800_TEST` in a phone scan.
During `ap monitor`, select that SSID on the phone. Record the phone's status
and the `AP RX` and `AP AUTH TX` counters. The monitor responds to valid
Open System authentication requests addressed to the AP. Check for a TX
confirmation, an over-the-air ACK and a subsequent association request.
Authentication and association request counters
count incoming management frames forwarded by firmware. Data counts frames
delivered by firmware for the AP VIF. Then run `aic8800 ap stop`, check for
`AP stage=AP stopped`, and confirm
that the SSID disappears after the client refreshes its scan. This diagnostic
covers beaconing and firmware VIF teardown. Client association, DHCP and
packet transfer have separate acceptance tests. Open STA association is
currently assumed for development sequencing and remains pending on hardware.

## WLAN and coexistence acceptance

Run once firmware and WLAN support are available. Record image SHA, module
revision, firmware/patch digests, country/channel, AP mode, RSSI, traffic
direction, duration, and peer count. Keep the same board and workload for
vendor and open backend tests.

| Test | Measurements |
| --- | --- |
| STA-only and AP-only | WPA2 connection, DHCP, reconnect and bidirectional TCP/UDP. |
| AP+STA SCC | Independent MAC/IP, concurrent transfers, disconnect/reconnect each side, channel conflict and scan behavior. |
| BT Classic and CarPlay | 30/60 FPS, navigation, music, Siri, calls, plus STA background traffic and repeated sessions. |
| Long run | Throughput, CPU/heap, network P95/P99 RTT, audio underruns, video queue overflows, SDIO/credit counters, and recovery. |

Mark board tests pending until measured. Use a timestamped ping or UDP echo
stream alongside throughput tests and compare tail latency and application
counters under the same workload.
