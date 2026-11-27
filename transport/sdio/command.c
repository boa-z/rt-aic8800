/*
 * Copyright (c) 2026, Canaan Bright Sight Co., Ltd
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "rt_aic8800/sdio.h"

#include <string.h>

enum
{
    COMMAND_TYPE = 0x11,
    DRIVER_TASK = 100,
    COMMAND_HEADER_SIZE = 16,
    SDIO_HEADER_SIZE = 4,
    MANAGEMENT_TX_TYPE = 0x01,
    TX_DESCRIPTOR_SIZE = 28,
    TX_MANAGEMENT_FLAG = 0x08,
    COMMAND_MAX_SIZE = 1536
};

static void put_le16(uint8_t *data, uint16_t value)
{
    data[0] = (uint8_t)value;
    data[1] = (uint8_t)(value >> 8);
}

static uint16_t get_le16(const uint8_t *data)
{
    return (uint16_t)(data[0] | ((uint16_t)data[1] << 8));
}

enum rt_aic8800_result rt_aic8800_d80_block_write(
    uint8_t *record, size_t capacity, uint32_t address, const void *data,
    size_t size, size_t *record_size)
{
    uint8_t parameters[8U + RT_AIC8800_SDIO_BLOCK_SIZE];
    const uint8_t *bytes = data;

    if (!data || !size || size > RT_AIC8800_SDIO_BLOCK_SIZE ||
        ((address | size) & 3U) != 0 || UINT32_MAX - address < size - 1U)
        return RT_AIC8800_INVALID;

    put_le16(parameters, (uint16_t)address);
    put_le16(parameters + 2, (uint16_t)(address >> 16));
    put_le16(parameters + 4, (uint16_t)size);
    put_le16(parameters + 6, 0);
    for (size_t index = 0; index < size; ++index)
        parameters[8 + index] = bytes[index];
    return rt_aic8800_sdio_v3_command(record, capacity, RT_AIC8800_DBG_MEM_BLOCK_WRITE_REQ, parameters,
                                     8U + size, record_size);
}

static uint8_t header_crc(const uint8_t *data)
{
    uint8_t crc = 0;

    for (size_t index = 0; index < SDIO_HEADER_SIZE - 1; ++index)
    {
        crc ^= data[index];
        for (unsigned int bit = 0; bit < 8; ++bit)
        {
            unsigned int next = (unsigned int)crc << 1;

            if (crc & 0x80U)
                next ^= 0x07U;
            crc = (uint8_t)next;
        }
    }
    return crc;
}

enum rt_aic8800_result rt_aic8800_sdio_v3_command(
    uint8_t *record, size_t capacity, uint16_t message_id,
    const void *parameters, size_t parameter_count, size_t *record_size)
{
    const uint8_t *bytes = parameters;
    size_t size;

    if (!record || !record_size || (!parameters && parameter_count) ||
        parameter_count > COMMAND_MAX_SIZE - COMMAND_HEADER_SIZE)
        return RT_AIC8800_INVALID;

    size = (COMMAND_HEADER_SIZE + parameter_count + 3U) & ~(size_t)3U;
    if (capacity < size)
        return RT_AIC8800_TRUNCATED;

    put_le16(record, (uint16_t)(COMMAND_HEADER_SIZE - SDIO_HEADER_SIZE +
                               parameter_count));
    record[2] = COMMAND_TYPE;
    record[3] = header_crc(record);
    for (size_t index = 4; index < 8; ++index)
        record[index] = 0;
    put_le16(record + 8, message_id);
    put_le16(record + 10, (uint16_t)(message_id >> 10));
    put_le16(record + 12, DRIVER_TASK);
    put_le16(record + 14, (uint16_t)parameter_count);
    for (size_t index = 0; index < parameter_count; ++index)
        record[COMMAND_HEADER_SIZE + index] = bytes[index];
    for (size_t index = COMMAND_HEADER_SIZE + parameter_count; index < size; ++index)
        record[index] = 0;
    *record_size = size;
    return RT_AIC8800_OK;
}

enum rt_aic8800_result rt_aic8800_sdio_v3_management(
    uint8_t *record, size_t capacity, uint8_t vif_index, uint32_t cookie,
    const uint8_t *frame, size_t frame_size, size_t *record_size)
{
    if (!record || !record_size || !frame || frame_size < 24 ||
        frame_size > COMMAND_MAX_SIZE || vif_index == UINT8_MAX || cookie > INT32_MAX)
        return RT_AIC8800_INVALID;

    const size_t size = (SDIO_HEADER_SIZE + TX_DESCRIPTOR_SIZE + frame_size + 3U) & ~(size_t)3U;
    if (capacity < size)
        return RT_AIC8800_TRUNCATED;

    memset(record, 0, size);
    put_le16(record, (uint16_t)(TX_DESCRIPTOR_SIZE + frame_size));
    record[2] = MANAGEMENT_TX_TYPE;
    record[3] = header_crc(record);
    uint8_t *descriptor = record + SDIO_HEADER_SIZE;
    put_le16(descriptor, (uint16_t)frame_size);
    put_le16(descriptor + 4, (uint16_t)cookie);
    put_le16(descriptor + 6, (uint16_t)((cookie >> 16) | 0x8000U));
    memcpy(descriptor + 8, frame + 4, 6);
    memcpy(descriptor + 14, frame + 10, 6);
    descriptor[22] = 3;
    descriptor[23] = UINT8_MAX;
    descriptor[24] = vif_index;
    descriptor[25] = UINT8_MAX;
    put_le16(descriptor + 26, TX_MANAGEMENT_FLAG);
    memcpy(descriptor + TX_DESCRIPTOR_SIZE, frame, frame_size);
    *record_size = size;
    return RT_AIC8800_OK;
}

enum rt_aic8800_result rt_aic8800_sdio_pad_transfer(
    uint8_t *buffer, size_t capacity, size_t used, size_t *transfer_size)
{
    const size_t remainder = used % RT_AIC8800_SDIO_BLOCK_SIZE;
    const size_t padding = remainder ? RT_AIC8800_SDIO_BLOCK_SIZE - remainder : 0;

    if (!buffer || !transfer_size || used == 0 || used % 4U)
        return RT_AIC8800_INVALID;
    if (used > capacity || padding > capacity - used)
        return RT_AIC8800_TRUNCATED;
    for (size_t index = 0; index < padding; ++index)
        buffer[used + index] = 0;
    *transfer_size = used + padding;
    return RT_AIC8800_OK;
}

enum rt_aic8800_result rt_aic8800_sdio_decode_control(
    const uint8_t *record, size_t size, enum rt_aic8800_control_layout layout,
    struct rt_aic8800_control *control)
{
    size_t payload_offset;
    size_t packet_size;
    size_t parameter_count;

    switch (layout)
    {
    case RT_AIC8800_CONTROL_K230:
        payload_offset = 16;
        break;
    case RT_AIC8800_CONTROL_TGOSKITS:
        payload_offset = 12;
        break;
    default:
        return RT_AIC8800_INVALID;
    }

    if (!record || !control)
        return RT_AIC8800_INVALID;
    if (size < SDIO_HEADER_SIZE)
        return RT_AIC8800_TRUNCATED;
    if ((record[2] & 0x7fU) != COMMAND_TYPE)
        return RT_AIC8800_INVALID;

    packet_size = get_le16(record);
    if (packet_size < payload_offset - SDIO_HEADER_SIZE)
        return RT_AIC8800_INVALID;
    if (packet_size > size - SDIO_HEADER_SIZE)
        return RT_AIC8800_TRUNCATED;

    const size_t available = packet_size - (payload_offset - SDIO_HEADER_SIZE);
    parameter_count = get_le16(record + 10);
    if (parameter_count > available ||
        (layout == RT_AIC8800_CONTROL_TGOSKITS && parameter_count != available))
        return RT_AIC8800_INVALID;

    control->message_id = get_le16(record + SDIO_HEADER_SIZE);
    control->parameters = record + payload_offset;
    control->parameter_count = parameter_count;
    return RT_AIC8800_OK;
}
