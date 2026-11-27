#include "rt_aic8800/sdio.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(condition)                                                        \
    do {                                                                        \
        if (!(condition)) {                                                     \
            fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #condition);     \
            exit(EXIT_FAILURE);                                                 \
        }                                                                       \
    } while (0)

static void test_command(void)
{
    static const uint8_t version_request[] = {
        0x0c, 0, 0x11, 0x8d, 0, 0, 0, 0, 4, 0, 0, 0, 100, 0, 0, 0
    };
    static const uint8_t parameters[] = {0x12, 0x34, 0x56};
    static const uint8_t parameter_request[] = {
        0x0f, 0, 0x11, 0x30, 0, 0, 0, 0, 0x23, 0x15, 5, 0, 100, 0, 3, 0,
        0x12, 0x34, 0x56, 0
    };
    uint8_t record[1537];
    uint8_t large_parameters[1520] = {0};
    size_t size = 0;

    memset(record, 0xcc, sizeof(record));
    CHECK(rt_aic8800_sdio_v3_command(record, sizeof(record), RT_AIC8800_MM_VERSION_REQ,
                                    NULL, 0, &size) == RT_AIC8800_OK);
    CHECK(size == sizeof(version_request));
    CHECK(memcmp(record, version_request, size) == 0 && record[size] == 0xcc);
    CHECK(rt_aic8800_sdio_v3_command(record, sizeof(record), 0x1523, parameters,
                                    sizeof(parameters), &size) == RT_AIC8800_OK);
    CHECK(size == sizeof(parameter_request));
    CHECK(memcmp(record, parameter_request, size) == 0 && record[size] == 0xcc);
    CHECK(rt_aic8800_sdio_v3_command(record, 19, 4, parameters,
                                    sizeof(parameters), &size) == RT_AIC8800_TRUNCATED);
    CHECK(memcmp(record, parameter_request, size) == 0);
    CHECK(rt_aic8800_sdio_v3_command(record, sizeof(record), 4, NULL,
                                    1, &size) == RT_AIC8800_INVALID);
    CHECK(rt_aic8800_sdio_v3_command(record, sizeof(record), 4, parameters,
                                    SIZE_MAX, &size) == RT_AIC8800_INVALID);
    CHECK(rt_aic8800_sdio_v3_command(record, sizeof(record), 4, large_parameters,
                                    sizeof(large_parameters), &size) == RT_AIC8800_OK);
    CHECK(size == 1536U && record[0] == 0xfc && record[1] == 0x05 &&
          record[size] == 0xcc);
}

static void test_version(void)
{
    static const uint8_t payload[RT_AIC8800_MM_VERSION_SIZE] = {
        0x21, 0x43, 0x65, 0x87, 1, 0, 0, 0, 2, 0, 0, 0,
        3, 0, 0, 0, 4, 0, 0, 0, 0xef, 0xcd, 0xab, 0x89,
        0x23, 0x01, 2, 0xa5
    };
    struct rt_aic8800_version version = {0};

    for (size_t size = 0; size < sizeof(payload); ++size)
        CHECK(rt_aic8800_decode_version(payload, size, &version) == RT_AIC8800_TRUNCATED);
    CHECK(version.lmac_version == 0);
    CHECK(rt_aic8800_decode_version(payload, sizeof(payload) + 1, &version) == RT_AIC8800_INVALID);
    CHECK(rt_aic8800_decode_version(payload, sizeof(payload), &version) == RT_AIC8800_OK);
    CHECK(version.lmac_version == UINT32_C(0x87654321));
    CHECK(version.mac_version[0] == 1 && version.mac_version[1] == 2);
    CHECK(version.phy_version[0] == 3 && version.phy_version[1] == 4);
    CHECK(version.features == UINT32_C(0x89abcdef));
    CHECK(version.max_stations == 0x123 && version.max_vifs == 2);
}

static void test_transfer_padding(void)
{
    uint8_t buffer[1025];
    size_t size = 0;

    memset(buffer, 0xcc, sizeof(buffer));
    CHECK(rt_aic8800_sdio_pad_transfer(buffer, sizeof(buffer), 511, &size) == RT_AIC8800_INVALID);
    CHECK(rt_aic8800_sdio_pad_transfer(buffer, 511, 508, &size) == RT_AIC8800_TRUNCATED);
    CHECK(size == 0 && buffer[508] == 0xcc);
    CHECK(rt_aic8800_sdio_pad_transfer(buffer, sizeof(buffer), 508, &size) == RT_AIC8800_OK);
    CHECK(size == 512 && buffer[507] == 0xcc && buffer[512] == 0xcc);
    for (size_t index = 508; index < size; ++index)
        CHECK(buffer[index] == 0);
    CHECK(rt_aic8800_sdio_pad_transfer(buffer, sizeof(buffer), 512, &size) == RT_AIC8800_OK);
    CHECK(size == 512 && buffer[512] == 0xcc);
    CHECK(rt_aic8800_sdio_pad_transfer(buffer, sizeof(buffer), 516, &size) == RT_AIC8800_OK);
    CHECK(size == 1024 && buffer[515] == 0xcc && buffer[1024] == 0xcc);
    for (size_t index = 516; index < size; ++index)
        CHECK(buffer[index] == 0);
}

static void test_control_record(void)
{
    const uint8_t k230[] = {
        15, 0, 0x11, 0, 5, 0, 100, 0, 0, 0, 3, 0, 0, 0, 0, 0, 7, 8, 9, 0
    };
    uint8_t tgoskits[] = {
        11, 0, 0x91, 0, 5, 0, 100, 0, 0, 0, 3, 0, 7, 8, 9, 0
    };
    struct rt_aic8800_control control = {0};

    for (size_t size = 0; size < 19; ++size)
        CHECK(rt_aic8800_sdio_decode_control(k230, size, RT_AIC8800_CONTROL_K230,
                                             &control) == RT_AIC8800_TRUNCATED);
    CHECK(control.parameters == NULL);
    CHECK(rt_aic8800_sdio_decode_control(k230, sizeof(k230), RT_AIC8800_CONTROL_K230,
                                         &control) == RT_AIC8800_OK);
    CHECK(control.message_id == 5 && control.parameter_count == 3 &&
          control.parameters == k230 + 16 && control.parameters[2] == 9);
    CHECK(rt_aic8800_sdio_decode_control(k230, sizeof(k230), RT_AIC8800_CONTROL_TGOSKITS,
                                         &control) == RT_AIC8800_INVALID);
    CHECK(rt_aic8800_sdio_decode_control(tgoskits, sizeof(tgoskits), RT_AIC8800_CONTROL_TGOSKITS,
                                         &control) == RT_AIC8800_OK);
    CHECK(control.parameters == tgoskits + 12 && control.parameter_count == 3);
    tgoskits[10] = 4;
    CHECK(rt_aic8800_sdio_decode_control(tgoskits, sizeof(tgoskits), RT_AIC8800_CONTROL_TGOSKITS,
                                         &control) == RT_AIC8800_INVALID);
}

static void test_management_record(void)
{
    const uint8_t frame[30] = {
        0xb0, 0, 0, 0, 2, 1, 2, 3, 4, 5, 2, 6, 7, 8, 9, 10,
        2, 6, 7, 8, 9, 10, 0, 0, 0, 0, 2, 0, 0, 0
    };
    const uint8_t header[] = {
        58, 0, 1, 0x61, 30, 0, 0, 0, 0x55, 0x41, 0, 0x80,
        2, 1, 2, 3, 4, 5, 2, 6, 7, 8, 9, 10, 0, 0,
        3, 0xff, 2, 0xff, 8, 0
    };
    uint8_t record[64];
    size_t size = 0;

    CHECK(rt_aic8800_sdio_v3_management(record, 63, 2, 0x4155, frame, sizeof(frame),
                                        &size) == RT_AIC8800_TRUNCATED);
    CHECK(rt_aic8800_sdio_v3_management(record, sizeof(record), 2, 0x4155, frame,
                                        sizeof(frame), &size) == RT_AIC8800_OK);
    CHECK(size == sizeof(record) && memcmp(record, header, sizeof(header)) == 0);
    CHECK(memcmp(record + sizeof(header), frame, sizeof(frame)) == 0);
    CHECK(record[62] == 0 && record[63] == 0);
}

int main(void)
{
    test_command();
    test_version();
    test_transfer_padding();
    test_control_record();
    test_management_record();
    return EXIT_SUCCESS;
}
