# Architecture

`protocol/` decodes fixed-width little-endian firmware payloads by byte offset.
`transport/sdio/` encodes v3 command records with CRC-8 and calculates the
block-aligned FIFO transfer. Both build without RTOS headers or heap allocation.
The command codec operates on caller-owned buffers and uses the 1,536-byte
limit from the K230 implementation.

`port/rtthread/` snapshots the enumerated CIS functions and reads three
standard CCCR registers under the MMCSD host lock.
The BSP selects the controller and owns GPIO, power, reset, DMA/cache, and
MSH registration. Wi-Fi and Bluetooth initialization remain separate from the
read-only snapshot.

The next milestone is a validated chip/firmware profile and a bounded
single-flight boot mailbox with timeouts and checked matching confirmations.
The firmware source should be a read interface backed by board-supported
storage. USB and SDIO must use distinct image manifests. After P0, adapt the
K230 WLAN offload/data plane to RT-Thread and retain separate STA/AP VIF
lifecycles. The application owns interface selection, routing, and any
CarPlay-specific channel policy.
