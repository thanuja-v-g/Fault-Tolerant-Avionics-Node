#include <string.h>

#include "crc16.h"
#include "unity.h"

void setUp(void) {}
void tearDown(void) {}

static void test_known_check_value(void)
{
    const char *s = "123456789";
    TEST_ASSERT_EQUAL_HEX16(0x29B1, crc16((const uint8_t *)s, strlen(s)));
}

static void test_empty_input_returns_init_value(void)
{
    TEST_ASSERT_EQUAL_HEX16(0xFFFF, crc16((const uint8_t *)"", 0));
}

static void test_incremental_matches_one_shot(void)
{
    const uint8_t data[] = { 0x01, 0x02, 0x03, 0xFE, 0xFF };
    uint16_t c = CRC16_INIT;
    for (size_t i = 0; i < sizeof(data); i++) {
        c = crc16_update(c, data[i]);
    }
    TEST_ASSERT_EQUAL_HEX16(crc16(data, sizeof(data)), c);
}

static void test_single_bit_flip_changes_crc(void)
{
    uint8_t data[] = { 0x10, 0x20, 0x30, 0x40 };
    const uint16_t good = crc16(data, sizeof(data));
    data[2] ^= 0x01;
    TEST_ASSERT_NOT_EQUAL(good, crc16(data, sizeof(data)));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_known_check_value);
    RUN_TEST(test_empty_input_returns_init_value);
    RUN_TEST(test_incremental_matches_one_shot);
    RUN_TEST(test_single_bit_flip_changes_crc);
    return UNITY_END();
}
