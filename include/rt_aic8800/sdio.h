#ifndef RT_AIC8800_SDIO_H
#define RT_AIC8800_SDIO_H

#include <stddef.h>
#include <stdint.h>

#define RT_AIC8800_D80_SDIO_VENDOR UINT16_C(0xc8a1)
#define RT_AIC8800_D80_SDIO_PRODUCT UINT16_C(0x0082)
#define RT_AIC8800_MM_VERSION_REQ UINT16_C(4)
#define RT_AIC8800_MM_VERSION_CFM UINT16_C(5)
#define RT_AIC8800_MM_VERSION_SIZE 28U
#define RT_AIC8800_SDIO_BLOCK_SIZE 512U
#define RT_AIC8800_DBG_MEM_BLOCK_WRITE_REQ UINT16_C(0x040b)

enum rt_aic8800_result
{
    RT_AIC8800_OK,
    RT_AIC8800_INVALID,
    RT_AIC8800_TRUNCATED
};

enum rt_aic8800_control_layout
{
    RT_AIC8800_CONTROL_K230,
    RT_AIC8800_CONTROL_TGOSKITS
};

struct rt_aic8800_control
{
    const uint8_t *parameters;
    size_t parameter_count;
    uint16_t message_id;
};

struct rt_aic8800_version
{
    uint32_t lmac_version;
    uint32_t mac_version[2];
    uint32_t phy_version[2];
    uint32_t features;
    uint16_t max_stations;
    uint8_t max_vifs;
};

/* Writes one SDIO v3 command record, including 4-byte record padding.
 * The caller supplies any additional FIFO block padding and serialization.
 * Output storage and parameters must not overlap. */
enum rt_aic8800_result rt_aic8800_sdio_v3_command(
    uint8_t *record, size_t capacity, uint16_t message_id,
    const void *parameters, size_t parameter_count, size_t *record_size);

enum rt_aic8800_result rt_aic8800_sdio_v3_management(
    uint8_t *record, size_t capacity, uint8_t vif_index, uint32_t cookie,
    const uint8_t *frame, size_t frame_size, size_t *record_size);

/* Adds the aggregate terminator and zero padding when a transfer is not
 * already block-aligned. Use after assembling 4-byte-aligned records. */
enum rt_aic8800_result rt_aic8800_sdio_pad_transfer(
    uint8_t *buffer, size_t capacity, size_t used, size_t *transfer_size);

enum rt_aic8800_result rt_aic8800_d80_block_write(
    uint8_t *record, size_t capacity, uint32_t address, const void *data,
    size_t size, size_t *record_size);

/* Parses one firmware-to-host control record using the selected reference
 * layout. The view borrows the input buffer, and the caller matches the ID
 * to its pending command or indication dispatch. */
enum rt_aic8800_result rt_aic8800_sdio_decode_control(
    const uint8_t *record, size_t size, enum rt_aic8800_control_layout layout,
    struct rt_aic8800_control *control);

/* Decodes the payload of an MM_VERSION_CFM, after the IPC envelope. */
enum rt_aic8800_result rt_aic8800_decode_version(
    const void *payload, size_t size, struct rt_aic8800_version *version);

#endif
