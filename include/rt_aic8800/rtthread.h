#ifndef RT_AIC8800_RTTHREAD_H
#define RT_AIC8800_RTTHREAD_H

#include <stddef.h>
#include <stdint.h>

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

#endif
