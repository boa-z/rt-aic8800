#include <drivers/mmcsd_core.h>
#include <drivers/sdio.h>

#include "rt_aic8800/rtthread.h"

int rt_aic8800_sdio_snapshot(struct rt_mmcsd_host *host,
                            struct rt_aic8800_sdio_snapshot *snapshot)
{
    struct rt_aic8800_sdio_snapshot current = {0};
    struct rt_mmcsd_card *card;
    struct rt_sdio_function *common;
    rt_int32_t result = -RT_ERROR;

    if (!host || !snapshot)
        return -RT_EINVAL;

    mmcsd_host_lock(host);
    card = host->card;
    if (!card || card->card_type != CARD_TYPE_SDIO)
        goto unlock;

    common = card->sdio_function[0];
    if (!common || card->sdio_function_num == 0 ||
        card->sdio_function_num > sizeof(current.functions) / sizeof(current.functions[0]))
        goto unlock;

    for (size_t index = 1; index <= card->sdio_function_num; ++index)
    {
        const struct rt_sdio_function *function = card->sdio_function[index];

        if (!function)
            goto unlock;
        current.functions[index - 1].number = function->num;
        current.functions[index - 1].manufacturer = function->manufacturer;
        current.functions[index - 1].product = function->product;
        current.functions[index - 1].max_block_size = function->max_blk_size;
        ++current.function_count;
    }

    current.cccr_revision = sdio_io_readb(common, SDIO_REG_CCCR_CCCR_REV, &result);
    if (result != RT_EOK)
        goto unlock;
    current.io_enable = sdio_io_readb(common, SDIO_REG_CCCR_IO_EN, &result);
    if (result != RT_EOK)
        goto unlock;
    current.io_ready = sdio_io_readb(common, SDIO_REG_CCCR_IO_RDY, &result);
    if (result == RT_EOK)
        *snapshot = current;

unlock:
    mmcsd_host_unlock(host);
    return result;
}
