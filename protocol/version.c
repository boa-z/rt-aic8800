/*
 * Copyright (c) 2026, Canaan Bright Sight Co., Ltd
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "rt_aic8800/sdio.h"

static uint32_t get_le32(const uint8_t *bytes)
{
    return (uint32_t)bytes[0] | ((uint32_t)bytes[1] << 8) |
           ((uint32_t)bytes[2] << 16) | ((uint32_t)bytes[3] << 24);
}

enum rt_aic8800_result rt_aic8800_decode_version(
    const void *payload, size_t size, struct rt_aic8800_version *version)
{
    const uint8_t *bytes = payload;

    if (!payload || !version)
        return RT_AIC8800_INVALID;
    if (size < RT_AIC8800_MM_VERSION_SIZE)
        return RT_AIC8800_TRUNCATED;
    if (size != RT_AIC8800_MM_VERSION_SIZE)
        return RT_AIC8800_INVALID;

    version->lmac_version = get_le32(bytes);
    version->mac_version[0] = get_le32(bytes + 4);
    version->mac_version[1] = get_le32(bytes + 8);
    version->phy_version[0] = get_le32(bytes + 12);
    version->phy_version[1] = get_le32(bytes + 16);
    version->features = get_le32(bytes + 20);
    version->max_stations = (uint16_t)(bytes[24] | ((uint16_t)bytes[25] << 8));
    version->max_vifs = bytes[26];
    return RT_AIC8800_OK;
}
