#include "node_fsm.h"

void node_fsm_init(node_fsm_t *n, uint32_t now_ms)
{
    n->state = NODE_INIT;
    n->consecutive_bad = 0;
    n->consecutive_good = 0;
    n->last_rx_ms = now_ms;
    n->crc_errors = 0;
    n->frames_ok = 0;
    n->timeouts = 0;
}

void node_fsm_on_good_frame(node_fsm_t *n, uint32_t now_ms)
{
    n->last_rx_ms = now_ms;
    n->consecutive_bad = 0;
    if (n->frames_ok < UINT16_MAX) { n->frames_ok++; }

    switch (n->state) {
    case NODE_INIT:
        n->state = NODE_NOMINAL;
        n->consecutive_good = 0;
        break;
    case NODE_DEGRADED:
        n->consecutive_good++;
        if (n->consecutive_good >= NODE_GOOD_TO_RECOVER) {
            n->state = NODE_NOMINAL;
            n->consecutive_good = 0;
        }
        break;
    case NODE_NOMINAL:
    case NODE_SAFE:
    default:
        break;   /* SAFE is latched */
    }
}

void node_fsm_on_bad_frame(node_fsm_t *n, uint32_t now_ms)
{
    (void)now_ms;
    if (n->crc_errors < UINT16_MAX) { n->crc_errors++; }
    n->consecutive_good = 0;
    if (n->consecutive_bad < UINT8_MAX) { n->consecutive_bad++; }

    if (n->state == NODE_SAFE) {
        return;
    }
    if (n->consecutive_bad >= NODE_BAD_TO_SAFE) {
        n->state = NODE_SAFE;
    } else if ((n->consecutive_bad >= NODE_BAD_TO_DEGRADED) && (n->state == NODE_NOMINAL)) {
        n->state = NODE_DEGRADED;
    }
}

void node_fsm_tick(node_fsm_t *n, uint32_t now_ms)
{
    if ((n->state != NODE_NOMINAL) && (n->state != NODE_DEGRADED)) {
        return;   /* INIT waits; SAFE is already latched */
    }
    const uint32_t silent_ms = now_ms - n->last_rx_ms;   /* unsigned: safe across wrap-around */

    if (silent_ms > NODE_TIMEOUT_SAFE_MS) {
        n->state = NODE_SAFE;
        if (n->timeouts < UINT16_MAX) { n->timeouts++; }
    } else if ((silent_ms > NODE_TIMEOUT_DEGRADED_MS) && (n->state == NODE_NOMINAL)) {
        n->state = NODE_DEGRADED;
        n->consecutive_good = 0;
        if (n->timeouts < UINT16_MAX) { n->timeouts++; }
    }
}

bool node_fsm_request_reset(node_fsm_t *n, uint32_t now_ms)
{
    if (n->state != NODE_SAFE) {
        return false;
    }
    node_fsm_init(n, now_ms);
    return true;
}
