#ifndef RT_AIC8800_RTTHREAD_H
#define RT_AIC8800_RTTHREAD_H

#include <stddef.h>
#include <stdint.h>

#include "sdio.h"

struct rt_mmcsd_host;

struct rt_aic8800_sdio_function
{
    uint16_t manufacturer;
    uint16_t product;
    uint32_t max_block_size;
    uint8_t number;
};

struct rt_aic8800_sdio_snapshot
{
    struct rt_aic8800_sdio_function functions[7];
    size_t function_count;
    uint8_t cccr_revision;
    uint8_t io_enable;
    uint8_t io_ready;
};

/* Thread context only. Takes the MMCSD host lock. Reads common registers
 * with CMD52 and copies the enumerated function CIS values under that lock. */
int rt_aic8800_sdio_snapshot(struct rt_mmcsd_host *host,
                            struct rt_aic8800_sdio_snapshot *snapshot);

struct rt_aic8800_rom_probe
{
    uint32_t chip_word;
    uint32_t flag_word;
    uint32_t request_address;
    const char *stage;
    int cleanup_result;
    uint16_t request_id;
    uint8_t credits;
    uint8_t status;
    uint8_t payload_offset;
    uint8_t response_type;
    uint16_t response_id;
    uint16_t response_length;
    uint16_t response_record_length;
    uint16_t response_parameter_length;
};

/* Active diagnostic for the D80-family two-function SDIO profile.
 * Requires an idle card with both functions disabled. */
int rt_aic8800_sdio_rom_probe(struct rt_mmcsd_host *host,
                             struct rt_aic8800_rom_probe *probe);

struct rt_aic8800_boot_result
{
    struct rt_aic8800_rom_probe mailbox;
    struct rt_aic8800_version version;
    size_t uploaded;
    uint32_t start_app_word;
    uint8_t mac_address[6];
    uint8_t version_payload[RT_AIC8800_MM_VERSION_SIZE];
    uint8_t upload_started;
    uint8_t start_app_confirmed;
    uint8_t runtime_ready;
    uint8_t radio_ready;
};

struct rt_aic8800_d80_radio_config
{
    uint8_t tx_power_levels[69];
};

/* On success F1 remains enabled for runtime IPC. A fresh power cycle is
 * required before restarting from ROM after an attempted upload. */
int rt_aic8800_sdio_boot_d80(struct rt_mmcsd_host *host, const void *firmware,
                            size_t firmware_size, struct rt_aic8800_boot_result *boot);

int rt_aic8800_sdio_boot_d80_radio(struct rt_mmcsd_host *host, const void *firmware,
                                  size_t firmware_size,
                                  const struct rt_aic8800_d80_radio_config *radio,
                                  struct rt_aic8800_boot_result *boot);

struct rt_aic8800_vif_result
{
    struct rt_aic8800_rom_probe mailbox;
    uint8_t station_index;
    uint8_t ap_index;
    uint8_t firmware_status;
    uint8_t scan_accepted;
    uint8_t scan_completion_received;
    uint8_t scan_firmware_count;
    uint16_t scan_frames;
    uint16_t scan_malformed;
    uint16_t target_frequency;
    uint8_t target_bssid[6];
    int8_t target_rssi;
    uint8_t target_protected;
    uint16_t association_status;
    uint8_t association_accepted;
    uint8_t association_completed;
    uint8_t peer_index;
    uint8_t channel_context;
    uint8_t ap_broadcast_index;
    uint8_t ap_bssid[6];
    uint8_t ap_beacon_status;
    uint8_t ap_beacon_confirmed;
    uint8_t ap_remove_pending;
    uint8_t ap_stop_pending;
};

int rt_aic8800_sdio_vif_probe(struct rt_mmcsd_host *host,
                             const struct rt_aic8800_boot_result *boot,
                             struct rt_aic8800_vif_result *probe);

int rt_aic8800_sdio_scan_probe(struct rt_mmcsd_host *host,
                              const struct rt_aic8800_boot_result *boot,
                              struct rt_aic8800_vif_result *probe);

int rt_aic8800_sdio_open_join_probe(struct rt_mmcsd_host *host,
                                   const struct rt_aic8800_boot_result *boot,
                                   const void *ssid, size_t ssid_length,
                                   struct rt_aic8800_vif_result *probe);

int rt_aic8800_sdio_open_ap_start(struct rt_mmcsd_host *host,
                                 const struct rt_aic8800_boot_result *boot,
                                 const void *ssid, size_t ssid_length, uint8_t channel,
                                 struct rt_aic8800_vif_result *probe);

int rt_aic8800_sdio_open_ap_stop(struct rt_mmcsd_host *host,
                                struct rt_aic8800_vif_result *probe);

struct rt_aic8800_ap_rx_stats
{
    uint32_t auth_frames;
    uint32_t auth_tx;
    uint32_t auth_tx_errors;
    uint32_t auth_tx_confirmed;
    uint32_t auth_tx_acked;
    uint32_t assoc_frames;
    uint32_t data_frames;
    uint32_t station_losses;
    uint32_t other_records;
    uint32_t malformed_records;
    uint8_t last_data_station;
};

int rt_aic8800_sdio_open_ap_monitor(struct rt_mmcsd_host *host,
                                   const struct rt_aic8800_vif_result *ap,
                                   unsigned int duration_ms,
                                   struct rt_aic8800_ap_rx_stats *stats);

#endif
