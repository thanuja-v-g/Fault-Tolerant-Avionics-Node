#include <string.h>

#include "node_app.h"
#include "unity.h"

void setUp(void) {}
void tearDown(void) {}

typedef struct { uint8_t buf[256]; size_t len; } capture_t;

static void capture_tx(const uint8_t *d, size_t n, void *ctx)
{
    capture_t *c = (capture_t *)ctx;
    if (c->len + n <= sizeof(c->buf)) {
        memcpy(&c->buf[c->len], d, n);
        c->len += n;
    }
}

static void send_msg(node_app_t *a, uint8_t id, uint8_t seq, uint32_t now, capture_t *cap, int corrupt)
{
    frame_t f = { .msg_id = id, .seq = seq, .len = 0 };
    uint8_t buf[16];
    const size_t n = frame_encode(&f, buf, sizeof(buf));
    if (corrupt) { buf[n - 1] ^= 0x01; }
    for (size_t i = 0; i < n; i++) { node_app_on_byte(a, buf[i], now, capture_tx, cap); }
}

static int parse_reply(const capture_t *c, frame_t *out)
{
    frame_parser_t p; frame_parser_init(&p);
    for (size_t i = 0; i < c->len; i++) {
        if (frame_parser_feed(&p, c->buf[i], out) == PARSE_FRAME_OK) { return 1; }
    }
    return 0;
}

static void test_ping_returns_heartbeat_with_state_and_counters(void)
{
    node_app_t a; capture_t cap = {0}; frame_t r;
    node_app_init(&a, 0);
    send_msg(&a, MSG_CMD_PING, 1, 10, &cap, 0);
    TEST_ASSERT_TRUE(parse_reply(&cap, &r));
    TEST_ASSERT_EQUAL_UINT8(MSG_TLM_HEARTBEAT, r.msg_id);
    TEST_ASSERT_EQUAL_UINT8(8, r.len);
    TEST_ASSERT_EQUAL_UINT8(NODE_NOMINAL, r.payload[0]);
    TEST_ASSERT_EQUAL_UINT8(0, r.payload[3]);          /* crc_errors low byte */
    TEST_ASSERT_EQUAL_UINT8(1, r.payload[5]);          /* frames_ok low byte */
}

static void test_corrupted_frames_are_counted_and_get_no_reply(void)
{
    node_app_t a; capture_t cap = {0};
    node_app_init(&a, 0);
    send_msg(&a, MSG_CMD_PING, 1, 10, &cap, 1);
    TEST_ASSERT_EQUAL_UINT32(0u, cap.len);
    TEST_ASSERT_EQUAL_UINT16(1, a.fsm.crc_errors);
}

static void test_reset_outside_safe_is_rejected(void)
{
    node_app_t a; capture_t cap = {0}; frame_t r;
    node_app_init(&a, 0);
    send_msg(&a, MSG_CMD_RESET, 1, 10, &cap, 0);
    TEST_ASSERT_TRUE(parse_reply(&cap, &r));
    TEST_ASSERT_EQUAL_UINT8(MSG_TLM_ACK, r.msg_id);
    TEST_ASSERT_EQUAL_UINT8(MSG_CMD_RESET, r.payload[0]);
    TEST_ASSERT_EQUAL_UINT8(ACK_REJECTED, r.payload[1]);
}

static void test_reset_in_safe_is_accepted(void)
{
    node_app_t a; capture_t cap = {0}; frame_t r;
    node_app_init(&a, 0);
    send_msg(&a, MSG_CMD_PING, 1, 10, &cap, 0);
    for (unsigned i = 0; i < NODE_BAD_TO_SAFE; i++) { send_msg(&a, MSG_CMD_PING, 2, 20, &cap, 1); }
    TEST_ASSERT_EQUAL(NODE_SAFE, a.fsm.state);
    memset(&cap, 0, sizeof(cap));
    send_msg(&a, MSG_CMD_RESET, 3, 30, &cap, 0);
    TEST_ASSERT_TRUE(parse_reply(&cap, &r));
    TEST_ASSERT_EQUAL_UINT8(ACK_OK, r.payload[1]);
    TEST_ASSERT_EQUAL(NODE_INIT, a.fsm.state);
}

static void test_unknown_message_gets_unknown_ack(void)
{
    node_app_t a; capture_t cap = {0}; frame_t r;
    node_app_init(&a, 0);
    send_msg(&a, 0x77, 1, 10, &cap, 0);
    TEST_ASSERT_TRUE(parse_reply(&cap, &r));
    TEST_ASSERT_EQUAL_UINT8(ACK_UNKNOWN_MSG, r.payload[1]);
}

static void test_reply_sequence_number_increments(void)
{
    node_app_t a; capture_t cap = {0};
    node_app_init(&a, 0);
    send_msg(&a, MSG_CMD_PING, 1, 10, &cap, 0);
    send_msg(&a, MSG_CMD_PING, 2, 11, &cap, 0);
    frame_parser_t p; frame_t f; uint8_t seqs[2]; int k = 0;
    frame_parser_init(&p);
    for (size_t i = 0; i < cap.len; i++) {
        if (frame_parser_feed(&p, cap.buf[i], &f) == PARSE_FRAME_OK && k < 2) { seqs[k++] = f.seq; }
    }
    TEST_ASSERT_EQUAL_INT(2, k);
    TEST_ASSERT_EQUAL_UINT8(seqs[0] + 1u, seqs[1]);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_ping_returns_heartbeat_with_state_and_counters);
    RUN_TEST(test_corrupted_frames_are_counted_and_get_no_reply);
    RUN_TEST(test_reset_outside_safe_is_rejected);
    RUN_TEST(test_reset_in_safe_is_accepted);
    RUN_TEST(test_unknown_message_gets_unknown_ack);
    RUN_TEST(test_reply_sequence_number_increments);
    return UNITY_END();
}
