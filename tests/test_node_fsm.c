#include "node_fsm.h"
#include "unity.h"

void setUp(void) {}
void tearDown(void) {}

static void test_starts_in_init_then_first_good_frame_goes_nominal(void)
{
    node_fsm_t n; node_fsm_init(&n, 0);
    TEST_ASSERT_EQUAL(NODE_INIT, n.state);
    node_fsm_on_good_frame(&n, 10);
    TEST_ASSERT_EQUAL(NODE_NOMINAL, n.state);
}

static void test_bad_frames_degrade_then_safe(void)
{
    node_fsm_t n; node_fsm_init(&n, 0);
    node_fsm_on_good_frame(&n, 1);
    for (unsigned i = 0; i < NODE_BAD_TO_DEGRADED - 1u; i++) { node_fsm_on_bad_frame(&n, 2); }
    TEST_ASSERT_EQUAL(NODE_NOMINAL, n.state);
    node_fsm_on_bad_frame(&n, 2);
    TEST_ASSERT_EQUAL(NODE_DEGRADED, n.state);
    for (unsigned i = 0; i < NODE_BAD_TO_SAFE - NODE_BAD_TO_DEGRADED; i++) { node_fsm_on_bad_frame(&n, 3); }
    TEST_ASSERT_EQUAL(NODE_SAFE, n.state);
}

static void test_good_frame_resets_bad_counter(void)
{
    node_fsm_t n; node_fsm_init(&n, 0);
    node_fsm_on_good_frame(&n, 1);
    node_fsm_on_bad_frame(&n, 2);
    node_fsm_on_bad_frame(&n, 2);
    node_fsm_on_good_frame(&n, 3);
    node_fsm_on_bad_frame(&n, 4);
    node_fsm_on_bad_frame(&n, 4);
    TEST_ASSERT_EQUAL(NODE_NOMINAL, n.state);   /* never reached 3 in a row */
}

static void test_recovery_from_degraded_needs_consecutive_good_frames(void)
{
    node_fsm_t n; node_fsm_init(&n, 0);
    node_fsm_on_good_frame(&n, 1);
    for (unsigned i = 0; i < NODE_BAD_TO_DEGRADED; i++) { node_fsm_on_bad_frame(&n, 2); }
    TEST_ASSERT_EQUAL(NODE_DEGRADED, n.state);
    for (unsigned i = 0; i < NODE_GOOD_TO_RECOVER - 1u; i++) { node_fsm_on_good_frame(&n, 3); }
    TEST_ASSERT_EQUAL(NODE_DEGRADED, n.state);
    node_fsm_on_good_frame(&n, 3);
    TEST_ASSERT_EQUAL(NODE_NOMINAL, n.state);
}

static void test_safe_is_latched_and_only_reset_leaves_it(void)
{
    node_fsm_t n; node_fsm_init(&n, 0);
    node_fsm_on_good_frame(&n, 1);
    for (unsigned i = 0; i < NODE_BAD_TO_SAFE; i++) { node_fsm_on_bad_frame(&n, 2); }
    TEST_ASSERT_EQUAL(NODE_SAFE, n.state);
    for (int i = 0; i < 20; i++) { node_fsm_on_good_frame(&n, 3); }
    TEST_ASSERT_EQUAL(NODE_SAFE, n.state);
    TEST_ASSERT_TRUE(node_fsm_request_reset(&n, 4));
    TEST_ASSERT_EQUAL(NODE_INIT, n.state);
}

static void test_reset_rejected_outside_safe(void)
{
    node_fsm_t n; node_fsm_init(&n, 0);
    node_fsm_on_good_frame(&n, 1);
    TEST_ASSERT_FALSE(node_fsm_request_reset(&n, 2));
    TEST_ASSERT_EQUAL(NODE_NOMINAL, n.state);
}

static void test_timeout_degrades_then_safe(void)
{
    node_fsm_t n; node_fsm_init(&n, 0);
    node_fsm_on_good_frame(&n, 1000);
    node_fsm_tick(&n, 1000 + NODE_TIMEOUT_DEGRADED_MS);
    TEST_ASSERT_EQUAL(NODE_NOMINAL, n.state);   /* not strictly greater yet */
    node_fsm_tick(&n, 1000 + NODE_TIMEOUT_DEGRADED_MS + 1u);
    TEST_ASSERT_EQUAL(NODE_DEGRADED, n.state);
    TEST_ASSERT_EQUAL_UINT16(1, n.timeouts);
    node_fsm_tick(&n, 1000 + NODE_TIMEOUT_SAFE_MS + 1u);
    TEST_ASSERT_EQUAL(NODE_SAFE, n.state);
}

static void test_no_timeout_while_waiting_in_init(void)
{
    node_fsm_t n; node_fsm_init(&n, 0);
    node_fsm_tick(&n, 100000);
    TEST_ASSERT_EQUAL(NODE_INIT, n.state);
}

static void test_timeout_logic_survives_millis_wraparound(void)
{
    node_fsm_t n; node_fsm_init(&n, 0xFFFFFF00u);
    node_fsm_on_good_frame(&n, 0xFFFFFF00u);
    node_fsm_tick(&n, 0xFFFFFF00u + 100u);   /* wraps past zero, only ~100 ms elapsed */
    TEST_ASSERT_EQUAL(NODE_NOMINAL, n.state);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_starts_in_init_then_first_good_frame_goes_nominal);
    RUN_TEST(test_bad_frames_degrade_then_safe);
    RUN_TEST(test_good_frame_resets_bad_counter);
    RUN_TEST(test_recovery_from_degraded_needs_consecutive_good_frames);
    RUN_TEST(test_safe_is_latched_and_only_reset_leaves_it);
    RUN_TEST(test_reset_rejected_outside_safe);
    RUN_TEST(test_timeout_degrades_then_safe);
    RUN_TEST(test_no_timeout_while_waiting_in_init);
    RUN_TEST(test_timeout_logic_survives_millis_wraparound);
    return UNITY_END();
}
