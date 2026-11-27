/*
 * Copyright (c) 2026, Canaan Bright Sight Co., Ltd
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <drivers/mmcsd_core.h>
#include <drivers/sdio.h>

#include "rt_aic8800/rtthread.h"
#include "rt_aic8800/sdio.h"

enum
{
    FLOW_CREDITS = 0x03,
    RX_STATUS = 0x04,
    RX_WORD_COUNT = 0x05,
    BYTE_MODE_CONTROL = 0x07,
    READ_FIFO = 0x0f,
    WRITE_FIFO = 0x10,
    F0_VENDOR_CONFIG = 0xf2,
    V3_SLEEP_STATUS = 0x01,
    V3_WAKEUP = 0x02,
    READ_MEM_REQ = 0x0400,
    READ_MEM_CFM = 0x0401,
    WRITE_MEM_REQ = 0x0402,
    WRITE_MEM_CFM = 0x0403,
    WRITE_BLOCK_CFM = 0x040c,
    START_APP_REQ = 0x040d,
    START_APP_CFM = 0x040e,
    STACK_START_REQ = 0x007b,
    STACK_START_CFM = 0x007c,
    GET_MAC_REQ = 0x0073,
    GET_MAC_CFM = 0x0074,
    RESET_REQ = 0x0000,
    RESET_CFM = 0x0001,
    MM_START_REQ = 0x0002,
    MM_START_CFM = 0x0003,
    ADD_VIF_REQ = 0x0006,
    ADD_VIF_CFM = 0x0007,
    REMOVE_VIF_REQ = 0x0008,
    REMOVE_VIF_CFM = 0x0009,
    AP_STATION_LOSS_IND = 0x007d,
    ME_CONFIG_REQ = 0x1400,
    ME_CONFIG_CFM = 0x1401,
    ME_CHANNEL_REQ = 0x1402,
    ME_CHANNEL_CFM = 0x1403,
    SCAN_REQ = 0x1000,
    SCAN_DONE = 0x1001,
    SCAN_RESULT = 0x1004,
    SCAN_ACCEPTED = 0x1009,
    SCAN_CHANNELS = 11,
    SCAN_CHANNEL_PASSIVE = 1,
    SCAN_RESULT_HEADER_SIZE = 12,
    BEACON_FIXED_SIZE = 36,
    CHANNEL_FIRST_MHZ = 2412,
    CHANNEL_SPACING_MHZ = 5,
    JOIN_CHANNEL_POWER_DBM = 10,
    SCAN_REQUEST_SIZE = 376,
    SCAN_BSSID_OFFSET = 352,
    SCAN_VIF_OFFSET = 366,
    SCAN_CHANNEL_COUNT_OFFSET = 367,
    SCAN_RX_CAPACITY = 112 * RT_AIC8800_SDIO_BLOCK_SIZE,
    SCAN_TIMEOUT_MS = 5000,
    RF_CALIB_REQ = 0x0069,
    RF_CALIB_CFM = 0x006a,
    TX_POWER_REQ = 0x0077,
    TX_POWER_CFM = 0x0078,
    RF_CALIB_TIMEOUT_MS = 5000,
    CONNECT_REQ = 0x1800,
    CONNECT_CFM = 0x1801,
    CONNECT_IND = 0x1802,
    DISCONNECT_REQ = 0x1803,
    DISCONNECT_CFM = 0x1804,
    CONNECT_REQUEST_SIZE = 320,
    CONNECT_BSSID_OFFSET = 34,
    CONNECT_CHANNEL_OFFSET = 40,
    CONNECT_ETHERTYPE_OFFSET = 52,
    CONNECT_UAPSD_OFFSET = 60,
    CONNECT_UAPSD_VOICE = 1,
    CONNECT_VIF_OFFSET = 61,
    CONNECT_TIMEOUT_MS = 10000,
    AP_START_REQ = 0x1c00,
    AP_START_CFM = 0x1c01,
    AP_STOP_REQ = 0x1c02,
    AP_STOP_CFM = 0x1c03,
    AP_BEACON_REQ = 0x1c08,
    AP_BEACON_CFM = 0x1c09,
    D80_U02_BEACON_STORED_STATUS = 1,
    AP_BEACON_INTERVAL = 100,
    SDIO_CONTROL_TYPE = 0x10,
    SDIO_DATA_CONFIRM_TYPE = 0x12,
    SDIO_CONTROL_HEADER_SIZE = 4,
    SDIO_DATA_HEADER_SIZE = 60,
    SDIO_DATA_FLAGS_OFFSET = 48,
    SDIO_DATA_VIF_OFFSET = 49,
    SDIO_DATA_STATION_OFFSET = 50,
    SDIO_DATA_IS_MPDU = 0x02,
    WLAN_MANAGEMENT_HEADER_SIZE = 24,
    WLAN_AUTH_FRAME_SIZE = 30,
    AP_AUTH_TX_COOKIE = 0x4155,
    AP_AUTH_TX_ACKNOWLEDGED = 0x08,
    SSID_MAX_SIZE = 32,
    VIF_ROLE_STA = 0,
    VIF_ROLE_AP = 2,
    FMAC_BASE = 0x00120000,
    FMAC_IMAGE_SIZE = 330500,
    RX_CAPACITY = 2048,
    BOOT_SDIO_CLOCK = 20000000,
    POLL_TIMEOUT_MS = 500
};

enum vif_probe_kind
{
    VIF_PAIR,
    VIF_PASSIVE_SCAN,
    VIF_OPEN_JOIN,
    VIF_OPEN_AP
};

static void put_le16(uint8_t *data, uint16_t value)
{
    data[0] = (uint8_t)value;
    data[1] = (uint8_t)(value >> 8);
}

static uint32_t get_le32(const uint8_t *data)
{
    return (uint32_t)data[0] | ((uint32_t)data[1] << 8) |
           ((uint32_t)data[2] << 16) | ((uint32_t)data[3] << 24);
}

static void put_le32(uint8_t *data, uint32_t value)
{
    data[0] = (uint8_t)value;
    data[1] = (uint8_t)(value >> 8);
    data[2] = (uint8_t)(value >> 16);
    data[3] = (uint8_t)(value >> 24);
}

static int poll_register(struct rt_sdio_function *function, unsigned int address,
                         uint8_t mask, unsigned int timeout_ms, uint8_t *value)
{
    rt_tick_t start = rt_tick_get();
    const rt_tick_t timeout = rt_tick_from_millisecond(timeout_ms);

    do
    {
        rt_int32_t result;

        *value = sdio_io_readb(function, address, &result);
        if (result != RT_EOK || (*value & mask) != 0)
            return result;
        rt_thread_delay(1);
    } while ((rt_tick_t)(rt_tick_get() - start) < timeout);

    return -RT_ETIMEOUT;
}

static int decode_reply(const uint8_t *buffer, size_t length, uint16_t expected_id,
                        size_t expected_size, struct rt_aic8800_rom_probe *probe,
                        struct rt_aic8800_control *reply)
{
    static const enum rt_aic8800_control_layout layouts[] = {
        RT_AIC8800_CONTROL_K230,
        RT_AIC8800_CONTROL_TGOSKITS
    };

    for (size_t index = 0; index < sizeof(layouts) / sizeof(layouts[0]); ++index)
    {
        struct rt_aic8800_control control;

        if (rt_aic8800_sdio_decode_control(buffer, length, layouts[index], &control) ==
                RT_AIC8800_OK &&
            control.message_id == expected_id &&
            (control.parameter_count == expected_size ||
             (expected_id == AP_STOP_CFM && control.parameter_count == 1)) &&
            (expected_id != READ_MEM_CFM ||
             get_le32(control.parameters) == probe->request_address))
        {
            *reply = control;
            probe->payload_offset = (uint8_t)(control.parameters - buffer);
            return RT_EOK;
        }
    }
    return -RT_EIO;
}

static int send_command(struct rt_sdio_function *function, uint8_t *buffer,
                        size_t length, uint16_t request_id, struct rt_aic8800_rom_probe *probe)
{
    rt_int32_t result;

    probe->request_id = request_id;
    probe->credits = 0;
    probe->status = 0;
    probe->payload_offset = 0;
    probe->response_type = 0;
    probe->response_id = 0;
    probe->response_length = 0;
    if (rt_aic8800_sdio_pad_transfer(buffer, RX_CAPACITY, length, &length) != RT_AIC8800_OK)
        return -RT_EINVAL;

    probe->stage = "credit";
    result = poll_register(function, FLOW_CREDITS, 0x7f, POLL_TIMEOUT_MS, &probe->credits);
    if (result != RT_EOK)
        return result;

    probe->stage = "cmd53 write";
    return sdio_io_write_multi_fifo_b(function, WRITE_FIFO, buffer, length);
}

static int receive_fifo(struct rt_sdio_function *function, uint8_t *buffer,
                        size_t capacity, struct rt_aic8800_rom_probe *probe)
{
    size_t length;
    const unsigned int timeout_ms = probe->request_id == RF_CALIB_REQ ?
                                    RF_CALIB_TIMEOUT_MS : POLL_TIMEOUT_MS;

    probe->stage = "rx status";
    int result = poll_register(function, RX_STATUS, 0xff, timeout_ms, &probe->status);
    if (result != RT_EOK)
        return result;
    if ((probe->status | 0x08U) > 120U)
        return -RT_EIO;

    if (probe->status == 120U)
    {
        const uint8_t words = sdio_io_readb(function, RX_WORD_COUNT, &result);

        if (result != RT_EOK)
            return result;
        length = (size_t)words * 4U;
    }
    else
    {
        length = (size_t)probe->status * RT_AIC8800_SDIO_BLOCK_SIZE;
    }

    probe->stage = "cmd53 read";
    if (!length || length > capacity)
        return -RT_EFULL;
    result = sdio_io_read_multi_fifo_b(function, READ_FIFO, buffer, length);
    if (result != RT_EOK)
        return result;

    probe->stage = "confirmation";
    probe->response_length = (uint16_t)length;
    return RT_EOK;
}

static size_t next_record(const uint8_t *record, size_t available,
                          struct rt_aic8800_rom_probe *probe)
{
    if (available < SDIO_CONTROL_HEADER_SIZE)
        return 0;
    const size_t payload_size = record[0] | ((size_t)record[1] << 8);
    const rt_bool_t control = (record[2] & SDIO_CONTROL_TYPE) != 0;
    const size_t header_size = control ? SDIO_CONTROL_HEADER_SIZE : SDIO_DATA_HEADER_SIZE;
    const size_t raw_size = payload_size + header_size;
    const size_t aligned_size = (raw_size + 3U) & ~(size_t)3U;

    if (!payload_size || raw_size > available)
        return 0;
    probe->response_type = record[2];
    probe->response_id = control && payload_size >= 2 ?
                         (uint16_t)(record[4] | ((uint16_t)record[5] << 8)) : 0;
    probe->response_record_length = (uint16_t)payload_size;
    probe->response_parameter_length = control && payload_size >= 8 ?
                                       (uint16_t)(record[10] | ((uint16_t)record[11] << 8)) : 0;
    return aligned_size <= available ? aligned_size : raw_size;
}

static int transfer_command(struct rt_sdio_function *function, uint8_t *buffer,
                            size_t length, uint16_t request_id, uint16_t reply_id,
                            size_t reply_size, struct rt_aic8800_rom_probe *probe,
                            struct rt_aic8800_control *reply)
{
    int result = send_command(function, buffer, length, request_id, probe);
    if (result != RT_EOK)
        return result;

    const unsigned int receive_limit = request_id == DISCONNECT_REQ || request_id == REMOVE_VIF_REQ ||
                                       request_id == AP_STOP_REQ || request_id == AP_START_REQ ? 4 : 1;
    for (unsigned int attempt = 0; attempt < receive_limit; ++attempt)
    {
        result = receive_fifo(function, buffer, RX_CAPACITY, probe);
        if (result != RT_EOK)
            return result;

        for (size_t offset = 0; offset < probe->response_length;)
        {
            const uint8_t *record = buffer + offset;
            const size_t record_size = next_record(record, probe->response_length - offset, probe);

            if (!record_size)
                break;
            result = decode_reply(record, record_size, reply_id, reply_size, probe, reply);
            if (result == RT_EOK)
                return result;
            offset += record_size;
        }
    }
    return -RT_EIO;
}

static int exchange(struct rt_sdio_function *function, uint8_t *buffer,
                    uint16_t request_id, const void *request, size_t request_size,
                    uint16_t reply_id, size_t reply_size,
                    struct rt_aic8800_rom_probe *probe, struct rt_aic8800_control *reply)
{
    size_t length;

    probe->stage = "encode";
    probe->request_id = request_id;
    probe->response_id = 0;
    probe->response_record_length = 0;
    probe->response_parameter_length = 0;
    if (rt_aic8800_sdio_v3_command(buffer, RX_CAPACITY, request_id,
                                  request, request_size, &length) != RT_AIC8800_OK)
        return -RT_EINVAL;
    return transfer_command(function, buffer, length, request_id, reply_id,
                            reply_size, probe, reply);
}

static int read_rom_word(struct rt_sdio_function *function, uint8_t *buffer,
                         uint32_t address, uint32_t *value,
                         struct rt_aic8800_rom_probe *probe)
{
    uint8_t request[4];
    struct rt_aic8800_control reply;

    probe->request_address = address;
    put_le32(request, address);
    int result = exchange(function, buffer, READ_MEM_REQ, request, sizeof(request),
                          READ_MEM_CFM, 8, probe, &reply);
    if (result == RT_EOK)
        *value = get_le32(reply.parameters + 4);
    return result;
}

static int write_rom_word(struct rt_sdio_function *function, uint8_t *buffer,
                          uint32_t address, uint32_t value, struct rt_aic8800_rom_probe *probe)
{
    uint8_t request[8];
    struct rt_aic8800_control reply;

    probe->request_address = address;
    put_le32(request, address);
    put_le32(request + 4, value);
    int result = exchange(function, buffer, WRITE_MEM_REQ, request, sizeof(request),
                          WRITE_MEM_CFM, 8, probe, &reply);
    if (result == RT_EOK && (get_le32(reply.parameters) != address ||
                           get_le32(reply.parameters + 4) != value))
        result = -RT_EIO;
    return result;
}

static int load_firmware(struct rt_sdio_function *function, uint8_t *buffer,
                         const uint8_t *firmware, size_t size, struct rt_aic8800_boot_result *boot)
{
    struct rt_aic8800_control reply;
    struct rt_aic8800_rom_probe *probe = &boot->mailbox;

    boot->upload_started = 1;
    while (boot->uploaded < size)
    {
        size_t length = size - boot->uploaded;
        size_t record_size;

        if (length > RT_AIC8800_SDIO_BLOCK_SIZE)
            length = RT_AIC8800_SDIO_BLOCK_SIZE;
        probe->request_address = FMAC_BASE + (uint32_t)boot->uploaded;
        probe->request_id = RT_AIC8800_DBG_MEM_BLOCK_WRITE_REQ;
        probe->stage = "encode block";
        if (rt_aic8800_d80_block_write(buffer, RX_CAPACITY, probe->request_address,
                                     firmware + boot->uploaded, length, &record_size) !=
            RT_AIC8800_OK)
            return -RT_EINVAL;
        int result = transfer_command(function, buffer, record_size, probe->request_id,
                                      WRITE_BLOCK_CFM, 4, probe, &reply);
        if (result != RT_EOK)
            return result;
        if (get_le32(reply.parameters) != 0)
            return -RT_EIO;
        boot->uploaded += length;
    }
    return RT_EOK;
}

static int configure_fmac(struct rt_sdio_function *function, uint8_t *buffer,
                          const uint8_t *firmware, struct rt_aic8800_rom_probe *probe)
{
    const uint32_t offsets[] = {0x198, 0x1a0, 0x1a4};
    uint32_t pointers[3];

    for (size_t index = 0; index < sizeof(offsets) / sizeof(offsets[0]); ++index)
    {
        int result = read_rom_word(function, buffer, FMAC_BASE + offsets[index],
                                   &pointers[index], probe);
        if (result != RT_EOK)
            return result;
        if (pointers[index] != get_le32(firmware + offsets[index]) ||
            pointers[index] < 0x00170000 || pointers[index] > 0x0017ff00 ||
            (pointers[index] & 3U) != 0)
            return -RT_EIO;
    }

    const uint32_t config = pointers[0];
    const uint32_t descriptor = pointers[1];
    const uint32_t pairs = pointers[2];
    const uint32_t writes[][2] = {
        {pairs, config + 0xb4}, {pairs + 4, 0xf3010000},
        {descriptor, 0x48435450}, {descriptor + 8, 0x50544348},
        {descriptor + 4, pairs}, {descriptor + 48, 0},
        {descriptor + 52, 0}, {descriptor + 56, 0}, {descriptor + 60, 0},
        {descriptor + 12, 1}
    };

    for (size_t index = 0; index < sizeof(writes) / sizeof(writes[0]); ++index)
    {
        int result = write_rom_word(function, buffer, writes[index][0], writes[index][1], probe);
        if (result != RT_EOK)
            return result;
    }
    return RT_EOK;
}

static int configure_radio(struct rt_sdio_function *function, uint8_t *buffer,
                           const struct rt_aic8800_d80_radio_config *radio,
                           struct rt_aic8800_rom_probe *probe)
{
    uint8_t calibration[24] = {0};
    struct rt_aic8800_control reply;

    int result = exchange(function, buffer, TX_POWER_REQ, radio->tx_power_levels,
                          sizeof(radio->tx_power_levels), TX_POWER_CFM, 0, probe, &reply);
    if (result != RT_EOK)
        return result;
    put_le32(calibration, 0x00000f8f);
    put_le32(calibration + 4, 0x00000f0f);
    put_le32(calibration + 8, 0x0c34c008);
    put_le32(calibration + 16, 0x00264203);
    return exchange(function, buffer, RF_CALIB_REQ, calibration, sizeof(calibration),
                    RF_CALIB_CFM, 16, probe, &reply);
}

static int start_fmac(struct rt_sdio_function *function, uint8_t *buffer,
                      const struct rt_aic8800_d80_radio_config *radio,
                      struct rt_aic8800_boot_result *boot)
{
    uint8_t request[8];
    const uint8_t stack_start[] = {1, 0, 0x20, 0};
    struct rt_aic8800_control reply;
    struct rt_aic8800_rom_probe *probe = &boot->mailbox;

    probe->request_address = FMAC_BASE;
    put_le32(request, FMAC_BASE);
    put_le32(request + 4, 1);
    int result = exchange(function, buffer, START_APP_REQ, request, sizeof(request),
                          START_APP_CFM, 4, probe, &reply);
    if (result != RT_EOK)
        return result;
    boot->start_app_word = get_le32(reply.parameters);
    boot->start_app_confirmed = 1;

    probe->stage = "runtime wake";
    rt_thread_mdelay(100);
    result = sdio_io_writeb(function, BYTE_MODE_CONTROL, 1);
    if (result == RT_EOK)
        result = sdio_io_writeb(function, V3_WAKEUP, 0x11);
    if (result == RT_EOK)
        result = poll_register(function, V3_SLEEP_STATUS, 0x10, POLL_TIMEOUT_MS, &probe->status);
    if (result != RT_EOK)
        return result;

    probe->request_address = 0;
    result = exchange(function, buffer, STACK_START_REQ, stack_start, sizeof(stack_start),
                      STACK_START_CFM, 2, probe, &reply);
    if (result != RT_EOK)
        return result;

    if (radio)
    {
        result = configure_radio(function, buffer, radio, probe);
        if (result != RT_EOK)
            return result;
        boot->radio_ready = 1;
    }

    result = exchange(function, buffer, GET_MAC_REQ, RT_NULL, 0,
                      GET_MAC_CFM, sizeof(boot->mac_address), probe, &reply);
    if (result != RT_EOK)
        return result;
    rt_memcpy(boot->mac_address, reply.parameters, sizeof(boot->mac_address));

    result = exchange(function, buffer, RESET_REQ, RT_NULL, 0, RESET_CFM, 0, probe, &reply);
    if (result != RT_EOK)
        return result;

    result = exchange(function, buffer, RT_AIC8800_MM_VERSION_REQ, RT_NULL, 0,
                      RT_AIC8800_MM_VERSION_CFM, RT_AIC8800_MM_VERSION_SIZE, probe, &reply);
    if (result != RT_EOK)
        return result;
    rt_memcpy(boot->version_payload, reply.parameters, sizeof(boot->version_payload));
    if (rt_aic8800_decode_version(reply.parameters, reply.parameter_count, &boot->version) !=
        RT_AIC8800_OK)
        return -RT_EIO;
    return RT_EOK;
}

static int run_probe(struct rt_mmcsd_host *host, struct rt_aic8800_rom_probe *probe,
                     const uint8_t *firmware, size_t firmware_size,
                     const struct rt_aic8800_d80_radio_config *radio,
                     struct rt_aic8800_boot_result *boot)
{
    struct rt_sdio_function *common;
    struct rt_sdio_function *function;
    struct rt_sdio_function *second;
    struct rt_mmcsd_card *card;
    uint8_t *buffer;
    uint8_t original_enable;
    uint8_t original_vendor;
    uint8_t original_byte_mode;
    uint32_t original_clock;
    uint32_t original_block_size;
    rt_int32_t result;
    rt_bool_t restore_vendor = RT_FALSE;
    rt_bool_t restore_byte_mode = RT_FALSE;

    if (!probe)
        return -RT_EINVAL;
    *probe = (struct rt_aic8800_rom_probe){0};
    probe->stage = "host";
    if (!host)
        return -RT_EINVAL;

    probe->stage = "allocate";
    buffer = rt_malloc_align(RX_CAPACITY, 64);
    if (!buffer)
        return -RT_ENOMEM;

    mmcsd_host_lock(host);
    probe->stage = "profile";
    result = -RT_EINVAL;
    card = host->card;
    if (!card || card->card_type != CARD_TYPE_SDIO || card->sdio_function_num != 2)
        goto unlock;

    common = card->sdio_function[0];
    function = card->sdio_function[1];
    second = card->sdio_function[2];
    if (!common || !function || !second ||
        function->manufacturer != RT_AIC8800_D80_SDIO_VENDOR ||
        function->product != RT_AIC8800_D80_SDIO_PRODUCT ||
        second->manufacturer != RT_AIC8800_D80_SDIO_VENDOR ||
        second->product != 0x0182 || function->max_blk_size < RT_AIC8800_SDIO_BLOCK_SIZE)
        goto unlock;

    probe->stage = "idle check";
    original_enable = sdio_io_readb(common, SDIO_REG_CCCR_IO_EN, &result);
    if (result != RT_EOK)
        goto unlock;
    if (original_enable != 0)
    {
        result = -RT_EBUSY;
        goto unlock;
    }

    probe->stage = "read F0 vendor register";
    original_vendor = sdio_io_readb(common, F0_VENDOR_CONFIG, &result);
    if (result != RT_EOK)
        goto unlock;
    original_clock = host->io_cfg.clock;
    original_block_size = function->cur_blk_size;

    probe->stage = "block size";
    result = sdio_set_block_size(function, RT_AIC8800_SDIO_BLOCK_SIZE);
    if (result != RT_EOK)
        goto restore;
    probe->stage = "enable F1";
    result = sdio_enable_func(function);
    if (result != RT_EOK)
        goto restore;
    probe->stage = "v3 setup";
    restore_vendor = RT_TRUE;
    result = sdio_io_writeb(common, F0_VENDOR_CONFIG, 0x7f);
    if (result != RT_EOK)
        goto restore;
    mmcsd_set_clock(host, BOOT_SDIO_CLOCK);
    original_byte_mode = sdio_io_readb(function, BYTE_MODE_CONTROL, &result);
    if (result != RT_EOK)
        goto restore;
    restore_byte_mode = RT_TRUE;
    result = sdio_io_writeb(function, BYTE_MODE_CONTROL, 1);
    if (result != RT_EOK)
        goto restore;

    result = read_rom_word(function, buffer, UINT32_C(0x40500000), &probe->chip_word, probe);
    if (result == RT_EOK)
        result = read_rom_word(function, buffer, UINT32_C(0x00000020), &probe->flag_word, probe);
    if (result == RT_EOK && boot)
    {
        probe->stage = "firmware profile";
        if (probe->chip_word != UINT32_C(0xf3078820) ||
            probe->flag_word != UINT32_C(0x88200002))
            result = -RT_EINVAL;
        else
            result = load_firmware(function, buffer, firmware, firmware_size, boot);
        if (result == RT_EOK)
            result = configure_fmac(function, buffer, firmware, probe);
        if (result == RT_EOK)
            result = start_fmac(function, buffer, radio, boot);
        if (result == RT_EOK)
        {
            probe->stage = "runtime ready";
            boot->runtime_ready = 1;
            goto unlock;
        }
    }
    if (result == RT_EOK)
        probe->stage = "done";

restore:
    if (restore_byte_mode)
        probe->cleanup_result = sdio_io_writeb(function, BYTE_MODE_CONTROL, original_byte_mode);
    const int disable_result = sdio_io_writeb(common, SDIO_REG_CCCR_IO_EN, original_enable);
    if (probe->cleanup_result == RT_EOK)
        probe->cleanup_result = disable_result;
    if (restore_vendor)
    {
        int cleanup = sdio_io_writeb(common, F0_VENDOR_CONFIG, original_vendor);

        if (probe->cleanup_result == RT_EOK)
            probe->cleanup_result = cleanup;
    }
    if (original_block_size)
    {
        int cleanup = sdio_set_block_size(function, original_block_size);

        if (probe->cleanup_result == RT_EOK)
            probe->cleanup_result = cleanup;
    }
    mmcsd_set_clock(host, original_clock);
unlock:
    mmcsd_host_unlock(host);
    rt_free_align(buffer);
    return result == RT_EOK ? probe->cleanup_result : result;
}

int rt_aic8800_sdio_rom_probe(struct rt_mmcsd_host *host, struct rt_aic8800_rom_probe *probe)
{
    return run_probe(host, probe, RT_NULL, 0, RT_NULL, RT_NULL);
}

int rt_aic8800_sdio_boot_d80_radio(struct rt_mmcsd_host *host, const void *firmware,
                                  size_t firmware_size,
                                  const struct rt_aic8800_d80_radio_config *radio,
                                  struct rt_aic8800_boot_result *boot)
{
    if (!boot)
        return -RT_EINVAL;
    *boot = (struct rt_aic8800_boot_result){0};
    boot->mailbox.stage = "firmware image";
    if (!firmware || firmware_size != FMAC_IMAGE_SIZE ||
        get_le32((const uint8_t *)firmware + 0x1c) != 0x06090101)
        return -RT_EINVAL;
    return run_probe(host, &boot->mailbox, firmware, firmware_size, radio, boot);
}

int rt_aic8800_sdio_boot_d80(struct rt_mmcsd_host *host, const void *firmware,
                            size_t firmware_size, struct rt_aic8800_boot_result *boot)
{
    return rt_aic8800_sdio_boot_d80_radio(host, firmware, firmware_size, RT_NULL, boot);
}

static void fill_channels(uint8_t *channels, uint8_t count, uint8_t flags, uint8_t max_power)
{
    for (uint8_t index = 0; index < count; ++index)
    {
        uint16_t mhz = CHANNEL_FIRST_MHZ + index * CHANNEL_SPACING_MHZ;

        channels[index * 6U] = (uint8_t)mhz;
        channels[index * 6U + 1] = (uint8_t)(mhz >> 8);
        channels[index * 6U + 3] = flags;
        channels[index * 6U + 4] = max_power;
    }
}

static int configure_vif_probe(struct rt_sdio_function *function, uint8_t *buffer,
                               uint8_t channel_count, uint8_t max_power,
                               struct rt_aic8800_rom_probe *probe)
{
    const uint8_t me_config[112] = {
        [0] = 1, [2] = 31, [3] = 0xff, [13] = 65, [15] = 1,
        [100] = 0xe8, [101] = 0x03, [103] = 1
    };
    uint8_t channels[254] = {0};
    const uint8_t start[72] = {[64] = 0x2c, [65] = 1, [68] = 20};
    struct rt_aic8800_control reply;

    fill_channels(channels, channel_count, 0, max_power);
    channels[252] = channel_count;
    int result = exchange(function, buffer, ME_CONFIG_REQ, me_config, sizeof(me_config),
                          ME_CONFIG_CFM, 0, probe, &reply);
    if (result == RT_EOK)
        result = exchange(function, buffer, ME_CHANNEL_REQ, channels, sizeof(channels),
                          ME_CHANNEL_CFM, 0, probe, &reply);
    if (result == RT_EOK)
        result = exchange(function, buffer, MM_START_REQ, start, sizeof(start),
                          MM_START_CFM, 0, probe, &reply);
    return result;
}

static int add_vif(struct rt_sdio_function *function, uint8_t *buffer, uint8_t role,
                   const uint8_t *mac, uint8_t *index, struct rt_aic8800_vif_result *probe)
{
    uint8_t request[10] = {role};
    struct rt_aic8800_control reply;

    rt_memcpy(request + 2, mac, 6);
    if (role == VIF_ROLE_AP)
        request[2] ^= 0x02;

    int result = exchange(function, buffer, ADD_VIF_REQ, request, sizeof(request),
                          ADD_VIF_CFM, 2, &probe->mailbox, &reply);
    if (result != RT_EOK)
        return result;

    probe->firmware_status = reply.parameters[0];
    if (probe->firmware_status != 0 || reply.parameters[1] == UINT8_MAX)
        return -RT_EIO;
    *index = reply.parameters[1];
    return RT_EOK;
}

static void select_open_bss(const uint8_t *data, size_t frame_size,
                            const void *ssid, size_t ssid_length,
                            struct rt_aic8800_vif_result *probe)
{
    const uint8_t *frame = data + SCAN_RESULT_HEADER_SIZE;
    const uint8_t subtype = frame[0] & 0xfcU;
    const uint16_t frequency = (uint16_t)(data[4] | ((uint16_t)data[5] << 8));
    const int8_t rssi = (int8_t)data[9];
    rt_bool_t matches = RT_FALSE;
    rt_bool_t protected = (frame[34] & 0x10U) != 0;

    if ((subtype != 0x80 && subtype != 0x50) || !(frame[34] & 0x01U) ||
        (frame[16] & 1U) || data[6] != 0 ||
        frequency < CHANNEL_FIRST_MHZ ||
        frequency >= CHANNEL_FIRST_MHZ + SCAN_CHANNELS * CHANNEL_SPACING_MHZ ||
        (frequency - CHANNEL_FIRST_MHZ) % CHANNEL_SPACING_MHZ != 0)
        return;

    for (size_t offset = BEACON_FIXED_SIZE; frame_size - offset >= 2;)
    {
        const uint8_t element = frame[offset];
        const size_t size = frame[offset + 1];
        offset += 2;
        if (size > frame_size - offset)
            return;
        if (element == 0 && size == ssid_length &&
            rt_memcmp(frame + offset, ssid, size) == 0)
            matches = RT_TRUE;
        if (element == 48)
            protected = RT_TRUE;
        offset += size;
    }
    if (!matches)
        return;
    if (protected)
    {
        probe->target_protected = 1;
        return;
    }
    if (!probe->target_frequency || rssi > probe->target_rssi)
    {
        probe->target_frequency = frequency;
        probe->target_rssi = rssi;
        rt_memcpy(probe->target_bssid, frame + 16, sizeof(probe->target_bssid));
    }
}

static int scan_station(struct rt_sdio_function *function, uint8_t *buffer,
                        const void *ssid, size_t ssid_length,
                        struct rt_aic8800_vif_result *probe)
{
    uint8_t request[SCAN_REQUEST_SIZE] = {0};
    size_t length;
    struct rt_aic8800_rom_probe *mailbox = &probe->mailbox;

    fill_channels(request, SCAN_CHANNELS, SCAN_CHANNEL_PASSIVE, 0);
    rt_memset(request + SCAN_BSSID_OFFSET, 0xff, 6);
    request[SCAN_VIF_OFFSET] = probe->station_index;
    request[SCAN_CHANNEL_COUNT_OFFSET] = SCAN_CHANNELS;
    mailbox->stage = "encode scan";
    mailbox->request_id = SCAN_REQ;
    if (rt_aic8800_sdio_v3_command(buffer, RX_CAPACITY, SCAN_REQ, request, sizeof(request),
                                 &length) != RT_AIC8800_OK)
        return -RT_EINVAL;
    int result = send_command(function, buffer, length, SCAN_REQ, mailbox);
    if (result != RT_EOK)
        return result;

    const rt_tick_t start = rt_tick_get();
    const rt_tick_t timeout = rt_tick_from_millisecond(SCAN_TIMEOUT_MS);
    do
    {
        result = receive_fifo(function, buffer, SCAN_RX_CAPACITY, mailbox);
        if (result == -RT_ETIMEOUT)
            continue;
        if (result != RT_EOK)
            return result;

        for (size_t offset = 0; offset < mailbox->response_length;)
        {
            const uint8_t *record = buffer + offset;
            size_t record_size = next_record(record, mailbox->response_length - offset, mailbox);
            struct rt_aic8800_control message;

            if (!record_size)
                break;
            offset += record_size;
            if (rt_aic8800_sdio_decode_control(record, record_size, RT_AIC8800_CONTROL_K230,
                                             &message) != RT_AIC8800_OK)
                continue;
            if (message.message_id == SCAN_ACCEPTED)
                probe->scan_accepted = 1;
            if (message.message_id == SCAN_RESULT)
            {
                const uint8_t *data = message.parameters;
                size_t frame_size = message.parameter_count >= SCAN_RESULT_HEADER_SIZE ?
                                    (unsigned int)data[0] | ((unsigned int)data[1] << 8) : 0;

                if (frame_size >= BEACON_FIXED_SIZE &&
                    frame_size <= message.parameter_count - SCAN_RESULT_HEADER_SIZE)
                {
                    ++probe->scan_frames;
                    if (ssid)
                        select_open_bss(data, frame_size, ssid, ssid_length, probe);
                }
                else
                    ++probe->scan_malformed;
            }
            if (message.message_id == SCAN_DONE && message.parameter_count >= 2 &&
                message.parameters[0] == probe->station_index)
            {
                probe->scan_completion_received = 1;
                probe->firmware_status = message.parameters[1];
                if (message.parameter_count >= 3)
                    probe->scan_firmware_count = message.parameters[2];
            }
        }
        if (probe->scan_completion_received)
        {
            mailbox->stage = "scan done";
            return probe->firmware_status == 0 ? RT_EOK : -RT_EIO;
        }
    } while ((rt_tick_t)(rt_tick_get() - start) < timeout);
    mailbox->stage = "scan timeout";
    return -RT_ETIMEOUT;
}

static int associate_station(struct rt_sdio_function *function, uint8_t *buffer,
                             const void *ssid, size_t ssid_length,
                             struct rt_aic8800_vif_result *probe)
{
    uint8_t request[CONNECT_REQUEST_SIZE] = {0};
    struct rt_aic8800_rom_probe *mailbox = &probe->mailbox;
    size_t length;

    request[0] = (uint8_t)ssid_length;
    rt_memcpy(request + 1, ssid, ssid_length);
    rt_memcpy(request + CONNECT_BSSID_OFFSET, probe->target_bssid, sizeof(probe->target_bssid));
    request[CONNECT_CHANNEL_OFFSET] = (uint8_t)probe->target_frequency;
    request[CONNECT_CHANNEL_OFFSET + 1] = (uint8_t)(probe->target_frequency >> 8);
    request[CONNECT_CHANNEL_OFFSET + 4] = JOIN_CHANNEL_POWER_DBM;
    request[CONNECT_ETHERTYPE_OFFSET] = 0x88;
    request[CONNECT_ETHERTYPE_OFFSET + 1] = 0x8e;
    request[CONNECT_UAPSD_OFFSET] = CONNECT_UAPSD_VOICE;
    request[CONNECT_VIF_OFFSET] = probe->station_index;
    mailbox->stage = "encode connect";
    mailbox->request_id = CONNECT_REQ;
    if (rt_aic8800_sdio_v3_command(buffer, RX_CAPACITY, CONNECT_REQ, request, sizeof(request),
                                  &length) != RT_AIC8800_OK)
        return -RT_EINVAL;
    int result = send_command(function, buffer, length, CONNECT_REQ, mailbox);
    if (result != RT_EOK)
        return result;

    const rt_tick_t start = rt_tick_get();
    const rt_tick_t timeout = rt_tick_from_millisecond(CONNECT_TIMEOUT_MS);
    do
    {
        result = receive_fifo(function, buffer, SCAN_RX_CAPACITY, mailbox);
        if (result == -RT_ETIMEOUT)
            continue;
        if (result != RT_EOK)
            return result;

        for (size_t offset = 0; offset < mailbox->response_length;)
        {
            const uint8_t *record = buffer + offset;
            const size_t record_size = next_record(record, mailbox->response_length - offset, mailbox);
            struct rt_aic8800_control message;

            if (!record_size)
                break;
            offset += record_size;
            if (rt_aic8800_sdio_decode_control(record, record_size, RT_AIC8800_CONTROL_K230,
                                              &message) != RT_AIC8800_OK)
                continue;
            const uint8_t *data = message.parameters;
            if (message.message_id == CONNECT_CFM && message.parameter_count == 1)
            {
                probe->firmware_status = data[0];
                if (data[0] != 0)
                {
                    mailbox->stage = "connect rejected";
                    return -RT_EIO;
                }
                probe->association_accepted = 1;
            }
            if (message.message_id == CONNECT_IND && message.parameter_count >= 12 &&
                data[9] == probe->station_index)
            {
                probe->association_status = (uint16_t)(data[0] | ((uint16_t)data[1] << 8));
                probe->association_completed = 1;
                probe->peer_index = data[10];
                probe->channel_context = data[11];
            }
        }

        if (probe->association_accepted && probe->association_completed)
        {
            if (probe->association_status != 0 || probe->peer_index == UINT8_MAX ||
                probe->channel_context == UINT8_MAX)
            {
                mailbox->stage = "association failed";
                return -RT_EIO;
            }
            mailbox->stage = "association complete";
            return RT_EOK;
        }
    } while ((rt_tick_t)(rt_tick_get() - start) < timeout);
    mailbox->stage = "association timeout";
    return -RT_ETIMEOUT;
}

static int start_open_ap(struct rt_sdio_function *function, uint8_t *buffer,
                         const uint8_t *mac, const void *ssid, size_t ssid_length,
                         uint8_t channel, struct rt_aic8800_vif_result *probe)
{
    static const uint8_t rates[] = {1, 8, 0x82, 0x84, 0x8b, 0x96, 0x0c, 0x12, 0x18, 0x24};
    static const uint8_t tim[] = {5, 4, 0, 1, 0, 0};
    static const uint8_t erp_rates[] = {42, 1, 0, 50, 4, 0x30, 0x48, 0x60, 0x6c};
    uint8_t beacon_request[516] = {probe->ap_index};
    uint8_t request[52] = {0};
    uint8_t *beacon = beacon_request + 4;
    uint16_t offset = BEACON_FIXED_SIZE;
    const uint16_t frequency = CHANNEL_FIRST_MHZ + (channel - 1U) * CHANNEL_SPACING_MHZ;
    struct rt_aic8800_control reply;

    beacon[0] = 0x80;
    rt_memset(beacon + 4, 0xff, 6);
    rt_memcpy(beacon + 10, mac, 6);
    beacon[10] ^= 0x02;
    rt_memcpy(probe->ap_bssid, beacon + 10, sizeof(probe->ap_bssid));
    rt_memcpy(beacon + 16, beacon + 10, 6);
    put_le16(beacon + 32, AP_BEACON_INTERVAL);
    put_le16(beacon + 34, 0x0401);

    beacon[offset++] = 0;
    beacon[offset++] = (uint8_t)ssid_length;
    rt_memcpy(beacon + offset, ssid, ssid_length);
    offset += ssid_length;
    rt_memcpy(beacon + offset, rates, sizeof(rates));
    offset += sizeof(rates);
    beacon[offset++] = 3;
    beacon[offset++] = 1;
    beacon[offset++] = channel;
    const uint16_t tim_offset = offset;
    rt_memcpy(beacon + offset, tim, sizeof(tim));
    offset += sizeof(tim);
    rt_memcpy(beacon + offset, erp_rates, sizeof(erp_rates));
    offset += sizeof(erp_rates);
    put_le16(beacon_request + 2, offset);

    int result = exchange(function, buffer, AP_BEACON_REQ, beacon_request, sizeof(beacon_request),
                          AP_BEACON_CFM, 2, &probe->mailbox, &reply);
    if (result != RT_EOK)
        return result;
    probe->ap_beacon_status = reply.parameters[0];
    probe->ap_beacon_confirmed = 1;
    if ((probe->ap_beacon_status != 0 &&
         probe->ap_beacon_status != D80_U02_BEACON_STORED_STATUS) ||
        reply.parameters[1] != probe->ap_index)
    {
        probe->firmware_status = probe->ap_beacon_status;
        probe->mailbox.stage = "beacon rejected";
        return -RT_EIO;
    }

    request[0] = 4;
    rt_memcpy(request + 1, rates + 2, 4);
    put_le16(request + 14, frequency);
    request[18] = JOIN_CHANNEL_POWER_DBM;
    put_le32(request + 20, frequency);
    put_le16(request + 36, offset);
    put_le16(request + 38, tim_offset);
    put_le16(request + 40, AP_BEACON_INTERVAL);
    request[50] = sizeof(tim);
    request[51] = probe->ap_index;
    probe->ap_stop_pending = 1;
    result = exchange(function, buffer, AP_START_REQ, request, sizeof(request),
                      AP_START_CFM, 4, &probe->mailbox, &reply);
    if (result != RT_EOK)
        return result;

    probe->firmware_status = reply.parameters[0];
    if (reply.parameters[1] != probe->ap_index)
        return -RT_EIO;
    if (probe->firmware_status)
    {
        probe->ap_stop_pending = 0;
        probe->mailbox.stage = "AP start rejected";
        return -RT_EIO;
    }
    probe->channel_context = reply.parameters[2];
    probe->ap_broadcast_index = reply.parameters[3];
    if (probe->channel_context == UINT8_MAX || probe->ap_broadcast_index == UINT8_MAX)
        return -RT_EIO;
    probe->mailbox.stage = "AP started";
    return RT_EOK;
}

static int release_ap(struct rt_sdio_function *function, uint8_t *buffer,
                      struct rt_aic8800_vif_result *probe, struct rt_aic8800_rom_probe *mailbox)
{
    struct rt_aic8800_control reply;
    int result;

    if (probe->ap_stop_pending)
    {
        result = exchange(function, buffer, AP_STOP_REQ, &probe->ap_index, sizeof(probe->ap_index),
                          AP_STOP_CFM, 0, mailbox, &reply);
        if (result != RT_EOK)
            return result;
        if (reply.parameter_count && reply.parameters[0])
            return -RT_EIO;
        probe->ap_stop_pending = 0;
    }
    result = exchange(function, buffer, REMOVE_VIF_REQ, &probe->ap_index, sizeof(probe->ap_index),
                      REMOVE_VIF_CFM, 0, mailbox, &reply);
    if (result == RT_EOK)
    {
        probe->ap_remove_pending = 0;
        mailbox->stage = "AP stopped";
    }
    return result;
}

static int wake_runtime(struct rt_mmcsd_host *host, struct rt_sdio_function **function,
                        struct rt_aic8800_rom_probe *mailbox)
{
    int result;

    mailbox->stage = "runtime check";
    if (!host->card || host->card->card_type != CARD_TYPE_SDIO ||
        !host->card->sdio_function[0] || !host->card->sdio_function[1])
        return -RT_EINVAL;
    *function = host->card->sdio_function[1];
    const uint8_t enabled = sdio_io_readb(host->card->sdio_function[0],
                                          SDIO_REG_CCCR_IO_EN, &result);
    if (result != RT_EOK)
        return result;
    if (enabled != 0x02 || (*function)->manufacturer != RT_AIC8800_D80_SDIO_VENDOR ||
        (*function)->product != RT_AIC8800_D80_SDIO_PRODUCT)
        return -RT_EINVAL;

    mailbox->stage = "runtime wake";
    result = sdio_io_writeb(*function, V3_WAKEUP, 0x11);
    if (result == RT_EOK)
        result = poll_register(*function, V3_SLEEP_STATUS, 0x10, POLL_TIMEOUT_MS, &mailbox->status);
    return result;
}

static int run_vif_probe(struct rt_mmcsd_host *host, const struct rt_aic8800_boot_result *boot,
                         enum vif_probe_kind kind, const void *ssid, size_t ssid_length,
                         uint8_t channel, struct rt_aic8800_vif_result *probe)
{
    if (!probe)
        return -RT_EINVAL;
    *probe = (struct rt_aic8800_vif_result){
        .mailbox = {.stage = "runtime check"},
        .station_index = UINT8_MAX,
        .ap_index = UINT8_MAX,
        .association_status = UINT16_MAX,
        .peer_index = UINT8_MAX,
        .channel_context = UINT8_MAX,
        .ap_broadcast_index = UINT8_MAX
    };
    const rt_bool_t pair = kind == VIF_PAIR;
    const rt_bool_t ap = kind == VIF_OPEN_AP;
    if (!host || !boot || !boot->runtime_ready || boot->version.max_vifs < (pair ? 2 : 1) ||
        ((kind == VIF_OPEN_JOIN || ap) && (!boot->radio_ready || !ssid || !ssid_length ||
                                           ssid_length > SSID_MAX_SIZE)) ||
        (ap && (!channel || channel > SCAN_CHANNELS)))
        return -RT_EINVAL;

    uint8_t *buffer = rt_malloc_align(pair || ap ? RX_CAPACITY : SCAN_RX_CAPACITY, 64);
    if (!buffer)
        return -RT_ENOMEM;

    mmcsd_host_lock(host);
    struct rt_sdio_function *function;
    int result = wake_runtime(host, &function, &probe->mailbox);
    if (result != RT_EOK)
        goto unlock;

    result = configure_vif_probe(function, buffer, pair ? 1 : SCAN_CHANNELS,
                                 kind == VIF_OPEN_JOIN || ap ? JOIN_CHANNEL_POWER_DBM : 0,
                                 &probe->mailbox);
    if (result == RT_EOK && ap)
    {
        result = add_vif(function, buffer, VIF_ROLE_AP, boot->mac_address, &probe->ap_index, probe);
        if (result == RT_EOK)
        {
            probe->ap_remove_pending = 1;
            result = start_open_ap(function, buffer, boot->mac_address, ssid, ssid_length,
                                   channel, probe);
            if (result != RT_EOK)
            {
                struct rt_aic8800_rom_probe cleanup = {0};

                probe->mailbox.cleanup_result = release_ap(function, buffer, probe, &cleanup);
            }
        }
        goto unlock;
    }
    if (result == RT_EOK)
        result = add_vif(function, buffer, VIF_ROLE_STA, boot->mac_address,
                         &probe->station_index, probe);
    if (result == RT_EOK && pair)
        result = add_vif(function, buffer, VIF_ROLE_AP, boot->mac_address,
                         &probe->ap_index, probe);
    if (result == RT_EOK && kind == VIF_OPEN_JOIN)
    {
        result = scan_station(function, buffer, ssid, ssid_length, probe);
        if (result == RT_EOK && probe->target_frequency)
            result = associate_station(function, buffer, ssid, ssid_length, probe);
        else if (result == RT_EOK)
        {
            probe->mailbox.stage = probe->target_protected ? "target requires security" :
                                                            "target not seen";
            result = -RT_EEMPTY;
        }
    }
    if (result == RT_EOK && kind == VIF_PASSIVE_SCAN)
        result = scan_station(function, buffer, RT_NULL, 0, probe);
    if (result == RT_EOK && pair && probe->station_index == probe->ap_index)
        result = -RT_EIO;

    if (probe->association_accepted &&
        (!probe->association_completed || probe->association_status == 0))
    {
        const uint8_t request[] = {3, 0, probe->station_index, 0};
        struct rt_aic8800_rom_probe cleanup = {0};
        struct rt_aic8800_control reply;

        probe->mailbox.cleanup_result = exchange(function, buffer, DISCONNECT_REQ, request,
                                                  sizeof(request), DISCONNECT_CFM, 0,
                                                  &cleanup, &reply);
    }
    const uint8_t indices[] = {probe->ap_index, probe->station_index};
    for (size_t index = 0; index < sizeof(indices); ++index)
    {
        struct rt_aic8800_rom_probe cleanup = {0};
        struct rt_aic8800_control reply;

        if (indices[index] == UINT8_MAX || (index == 1 && indices[0] == indices[1]))
            continue;
        int remove_result = exchange(function, buffer, REMOVE_VIF_REQ, &indices[index],
                                     sizeof(indices[index]), REMOVE_VIF_CFM, 0, &cleanup, &reply);
        if (probe->mailbox.cleanup_result == RT_EOK)
            probe->mailbox.cleanup_result = remove_result;
    }
    if (result == RT_EOK && pair)
        probe->mailbox.stage = "vifs allocated";

unlock:
    mmcsd_host_unlock(host);
    rt_free_align(buffer);
    return result == RT_EOK ? probe->mailbox.cleanup_result : result;
}

int rt_aic8800_sdio_vif_probe(struct rt_mmcsd_host *host,
                             const struct rt_aic8800_boot_result *boot,
                             struct rt_aic8800_vif_result *probe)
{
    return run_vif_probe(host, boot, VIF_PAIR, RT_NULL, 0, 0, probe);
}

int rt_aic8800_sdio_scan_probe(struct rt_mmcsd_host *host,
                              const struct rt_aic8800_boot_result *boot,
                              struct rt_aic8800_vif_result *probe)
{
    return run_vif_probe(host, boot, VIF_PASSIVE_SCAN, RT_NULL, 0, 0, probe);
}

int rt_aic8800_sdio_open_join_probe(struct rt_mmcsd_host *host,
                                   const struct rt_aic8800_boot_result *boot,
                                   const void *ssid, size_t ssid_length,
                                   struct rt_aic8800_vif_result *probe)
{
    return run_vif_probe(host, boot, VIF_OPEN_JOIN, ssid, ssid_length, 0, probe);
}

int rt_aic8800_sdio_open_ap_start(struct rt_mmcsd_host *host,
                                 const struct rt_aic8800_boot_result *boot,
                                 const void *ssid, size_t ssid_length, uint8_t channel,
                                 struct rt_aic8800_vif_result *probe)
{
    return run_vif_probe(host, boot, VIF_OPEN_AP, ssid, ssid_length, channel, probe);
}

int rt_aic8800_sdio_open_ap_stop(struct rt_mmcsd_host *host, struct rt_aic8800_vif_result *probe)
{
    if (!host || !probe || !probe->ap_remove_pending)
        return -RT_EINVAL;
    uint8_t *buffer = rt_malloc_align(RX_CAPACITY, 64);
    if (!buffer)
        return -RT_ENOMEM;

    struct rt_sdio_function *function;
    probe->mailbox = (struct rt_aic8800_rom_probe){0};
    probe->firmware_status = 0;
    mmcsd_host_lock(host);
    int result = wake_runtime(host, &function, &probe->mailbox);
    if (result == RT_EOK)
        result = release_ap(function, buffer, probe, &probe->mailbox);
    mmcsd_host_unlock(host);
    rt_free_align(buffer);
    return result;
}

static int reply_open_auth(struct rt_sdio_function *function, uint8_t *tx,
                           const uint8_t *frame, uint8_t vif)
{
    uint8_t reply[WLAN_AUTH_FRAME_SIZE] = {0xb0};
    size_t length;
    uint8_t credits;

    rt_memcpy(reply + 4, frame + 10, 6);
    rt_memcpy(reply + 10, frame + 4, 6);
    rt_memcpy(reply + 16, frame + 16, 6);
    reply[26] = 2;
    if (rt_aic8800_sdio_v3_management(tx, RT_AIC8800_SDIO_BLOCK_SIZE, vif,
                                    AP_AUTH_TX_COOKIE, reply, sizeof(reply), &length) != RT_AIC8800_OK ||
        rt_aic8800_sdio_pad_transfer(tx, RT_AIC8800_SDIO_BLOCK_SIZE, length, &length) != RT_AIC8800_OK)
        return -RT_EINVAL;

    const int result = poll_register(function, FLOW_CREDITS, 0x7f, 20, &credits);
    if (result != RT_EOK)
        return result;
    return sdio_io_write_multi_fifo_b(function, WRITE_FIFO, tx, length);
}

static void handle_ap_rx(struct rt_sdio_function *function, const uint8_t *buffer, uint8_t *tx,
                         struct rt_aic8800_rom_probe *mailbox,
                         const struct rt_aic8800_vif_result *ap,
                         struct rt_aic8800_ap_rx_stats *stats)
{
    for (size_t offset = 0; mailbox->response_length - offset >= SDIO_CONTROL_HEADER_SIZE;)
    {
        const uint8_t *record = buffer + offset;
        const size_t length = next_record(record, mailbox->response_length - offset, mailbox);

        if (!length)
        {
            if (record[0] || record[1] || record[2])
                ++stats->malformed_records;
            break;
        }
        offset += length;
        if ((mailbox->response_type & 0x7fU) == SDIO_DATA_CONFIRM_TYPE &&
            mailbox->response_record_length == 8 && get_le32(record + 8) == AP_AUTH_TX_COOKIE)
        {
            ++stats->auth_tx_confirmed;
            if (get_le32(record + 4) & AP_AUTH_TX_ACKNOWLEDGED)
                ++stats->auth_tx_acked;
            continue;
        }
        if (mailbox->response_type & SDIO_CONTROL_TYPE)
        {
            struct rt_aic8800_control message;

            if (rt_aic8800_sdio_decode_control(record, length, RT_AIC8800_CONTROL_K230,
                                               &message) == RT_AIC8800_OK &&
                message.message_id == AP_STATION_LOSS_IND &&
                message.parameter_count >= 8 && message.parameters[1] == ap->ap_index)
                ++stats->station_losses;
            else
                ++stats->other_records;
            continue;
        }
        if (record[SDIO_DATA_VIF_OFFSET] != ap->ap_index)
        {
            ++stats->other_records;
            continue;
        }
        if (record[SDIO_DATA_FLAGS_OFFSET] & SDIO_DATA_IS_MPDU)
        {
            if (mailbox->response_record_length < WLAN_MANAGEMENT_HEADER_SIZE)
            {
                ++stats->malformed_records;
                continue;
            }

            const uint8_t *frame = record + SDIO_DATA_HEADER_SIZE;
            switch (frame[0] & 0xfcU)
            {
            case 0xb0:
                ++stats->auth_frames;
                if (mailbox->response_record_length >= WLAN_AUTH_FRAME_SIZE &&
                    !(frame[1] & 0x40U) && !(frame[10] & 1U) &&
                    rt_memcmp(frame + 4, ap->ap_bssid, 6) == 0 &&
                    rt_memcmp(frame + 16, ap->ap_bssid, 6) == 0 &&
                    !frame[24] && !frame[25] && frame[26] == 1 && !frame[27] &&
                    !frame[28] && !frame[29])
                {
                    if (reply_open_auth(function, tx, frame, ap->ap_index) == RT_EOK)
                        ++stats->auth_tx;
                    else
                        ++stats->auth_tx_errors;
                }
                break;
            case 0x00:
            case 0x20:
                ++stats->assoc_frames;
                break;
            default:
                ++stats->other_records;
                break;
            }
        }
        else if (mailbox->response_record_length >= 14)
        {
            ++stats->data_frames;
            stats->last_data_station = record[SDIO_DATA_STATION_OFFSET];
        }
        else
            ++stats->malformed_records;
    }
}

int rt_aic8800_sdio_open_ap_monitor(struct rt_mmcsd_host *host,
                                   const struct rt_aic8800_vif_result *ap,
                                   unsigned int duration_ms,
                                   struct rt_aic8800_ap_rx_stats *stats)
{
    if (!host || !ap || !stats || !duration_ms || duration_ms > 30000 ||
        !ap->ap_stop_pending || ap->ap_broadcast_index == UINT8_MAX)
        return -RT_EINVAL;
    *stats = (struct rt_aic8800_ap_rx_stats){.last_data_station = UINT8_MAX};
    uint8_t *buffer = rt_malloc_align(SCAN_RX_CAPACITY + RT_AIC8800_SDIO_BLOCK_SIZE, 64);
    if (!buffer)
        return -RT_ENOMEM;

    struct rt_sdio_function *function;
    struct rt_aic8800_rom_probe mailbox = {0};
    const rt_tick_t start = rt_tick_get();
    const rt_tick_t duration = rt_tick_from_millisecond(duration_ms);
    int result;

    do
    {
        mmcsd_host_lock(host);
        result = wake_runtime(host, &function, &mailbox);
        if (result == RT_EOK)
            result = receive_fifo(function, buffer, SCAN_RX_CAPACITY, &mailbox);
        if (result == RT_EOK)
            handle_ap_rx(function, buffer, buffer + SCAN_RX_CAPACITY, &mailbox, ap, stats);
        mmcsd_host_unlock(host);
        if (result == RT_EOK)
            continue;
        if (result != -RT_ETIMEOUT || rt_strcmp(mailbox.stage, "rx status") != 0)
            break;
        result = RT_EOK;
    } while ((rt_tick_t)(rt_tick_get() - start) < duration);

    rt_free_align(buffer);
    return result;
}
