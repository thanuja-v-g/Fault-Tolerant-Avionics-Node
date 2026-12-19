#include <string.h>

#include "frame.h"
#include "unity.h"

void setUp(void) {}
void tearDown(void) {}

static parse_result_t feed_all(frame_parser_t *p, const uint8_t *b, size_t n, frame_t *out)
{
    parse_result_t last = PARSE_NONE;
    for (size_t i = 0; i < n; i++) {
        const parse_result_t r = frame_parser_feed(p, b[i], out);
        if (r != PARSE_NONE) { last = r; }
    }
    return last;
}

static void test_round_trip(void)
{
    frame_t in = { .msg_id = 0x42, .seq = 7, .len = 3, .payload = { 1, 2, 3 } };
    uint8_t buf[64];
    const size_t n = frame_encode(&in, buf, sizeof(buf));
    TEST_ASSERT_EQUAL_UINT32(FRAME_OVERHEAD + 3u, n);

    frame_parser_t p; frame_t out;
    frame_parser_init(&p);
    TEST_ASSERT_EQUAL(PARSE_FRAME_OK, feed_all(&p, buf, n, &out));
    TEST_ASSERT_EQUAL_UINT8(0x42, out.msg_id);
    TEST_ASSERT_EQUAL_UINT8(7, out.seq);
    TEST_ASSERT_EQUAL_UINT8(3, out.len);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(in.payload, out.payload, 3);
}

static void test_zero_length_payload(void)
{
    frame_t in = { .msg_id = 0x01, .seq = 0, .len = 0 };
    uint8_t buf[16];
    const size_t n = frame_encode(&in, buf, sizeof(buf));
    TEST_ASSERT_EQUAL_UINT32(FRAME_OVERHEAD, n);
    frame_parser_t p; frame_t out;
    frame_parser_init(&p);
    TEST_ASSERT_EQUAL(PARSE_FRAME_OK, feed_all(&p, buf, n, &out));
}

static void test_max_payload_round_trip(void)
{
    frame_t in = { .msg_id = 0x10, .seq = 1, .len = FRAME_MAX_PAYLOAD };
    for (uint8_t i = 0; i < FRAME_MAX_PAYLOAD; i++) { in.payload[i] = i; }
    uint8_t buf[FRAME_OVERHEAD + FRAME_MAX_PAYLOAD];
    const size_t n = frame_encode(&in, buf, sizeof(buf));
    frame_parser_t p; frame_t out;
    frame_parser_init(&p);
    TEST_ASSERT_EQUAL(PARSE_FRAME_OK, feed_all(&p, buf, n, &out));
    TEST_ASSERT_EQUAL_UINT8_ARRAY(in.payload, out.payload, FRAME_MAX_PAYLOAD);
}

static void test_corrupted_payload_is_crc_error(void)
{
    frame_t in = { .msg_id = 0x42, .seq = 1, .len = 2, .payload = { 9, 9 } };
    uint8_t buf[32];
    const size_t n = frame_encode(&in, buf, sizeof(buf));
    buf[5] ^= 0x40;   /* flip a bit in the first payload byte */
    frame_parser_t p; frame_t out;
    frame_parser_init(&p);
    TEST_ASSERT_EQUAL(PARSE_CRC_ERROR, feed_all(&p, buf, n, &out));
}

static void test_oversize_length_is_len_error(void)
{
    const uint8_t bad[] = { FRAME_SYNC1, FRAME_SYNC2, (uint8_t)(FRAME_MAX_PAYLOAD + 1u) };
    frame_parser_t p; frame_t out;
    frame_parser_init(&p);
    TEST_ASSERT_EQUAL(PARSE_LEN_ERROR, feed_all(&p, bad, sizeof(bad), &out));
}

static void test_resync_after_garbage(void)
{
    frame_t in = { .msg_id = 0x01, .seq = 5, .len = 0 };
    uint8_t buf[32];
    const uint8_t garbage[] = { 0x00, 0xFF, 0x12, FRAME_SYNC1, 0x00, 0x77 };
    memcpy(buf, garbage, sizeof(garbage));
    const size_t n = frame_encode(&in, &buf[sizeof(garbage)], sizeof(buf) - sizeof(garbage));
    frame_parser_t p; frame_t out;
    frame_parser_init(&p);
    TEST_ASSERT_EQUAL(PARSE_FRAME_OK, feed_all(&p, buf, sizeof(garbage) + n, &out));
    TEST_ASSERT_EQUAL_UINT8(5, out.seq);
}

static void test_two_frames_back_to_back(void)
{
    frame_t a = { .msg_id = 1, .seq = 1, .len = 0 };
    frame_t b = { .msg_id = 2, .seq = 2, .len = 1, .payload = { 0xAA } };
    uint8_t buf[64];
    size_t n = frame_encode(&a, buf, sizeof(buf));
    n += frame_encode(&b, &buf[n], sizeof(buf) - n);

    frame_parser_t p; frame_t out;
    int ok = 0;
    frame_parser_init(&p);
    for (size_t i = 0; i < n; i++) {
        if (frame_parser_feed(&p, buf[i], &out) == PARSE_FRAME_OK) { ok++; }
    }
    TEST_ASSERT_EQUAL_INT(2, ok);
}

static void test_encode_rejects_small_buffer_and_bad_length(void)
{
    frame_t f = { .msg_id = 1, .seq = 1, .len = 4 };
    uint8_t small[8];
    TEST_ASSERT_EQUAL_UINT32(0u, frame_encode(&f, small, sizeof(small)));
    f.len = FRAME_MAX_PAYLOAD + 1u;
    uint8_t big[64];
    TEST_ASSERT_EQUAL_UINT32(0u, frame_encode(&f, big, sizeof(big)));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_round_trip);
    RUN_TEST(test_zero_length_payload);
    RUN_TEST(test_max_payload_round_trip);
    RUN_TEST(test_corrupted_payload_is_crc_error);
    RUN_TEST(test_oversize_length_is_len_error);
    RUN_TEST(test_resync_after_garbage);
    RUN_TEST(test_two_frames_back_to_back);
    RUN_TEST(test_encode_rejects_small_buffer_and_bad_length);
    return UNITY_END();
}
