# rt-aic8800

Open-source AIC8800 Wi-Fi host driver for embedded real-time systems.

The initial target is AIC8800D40 over SDIO on ArtInChip D213 with
Luban-Lite / RT-Thread. This development baseline provides a portable D80-family
SDIO v3 command encoder, FIFO padding, two reference control-record layouts,
a firmware version payload decoder, and
read-only RT-Thread SDIO enumeration diagnostics.

Firmware boot, the WLAN data plane, STA, SoftAP, AP+STA and Bluetooth coexistence
are pending. See the [compatibility matrix](docs/compatibility.md) for the
distinction between source evidence, build results, and device validation.

## Build and test

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

For the D213 experiment, see [porting](docs/porting.md) and
[testing](docs/testing.md). See [upstream](docs/upstream.md) for the audited
source lineage and [firmware](docs/firmware.md) for separately licensed images.
Host source is licensed under Apache-2.0. This repository contains no firmware
images or vendor host archives.
