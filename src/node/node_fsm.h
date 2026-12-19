#ifndef NODE_FSM_H
#define NODE_FSM_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    NODE_INIT = 0,   /* waiting for the first valid frame */
    NODE_NOMINAL = 1,
    NODE_DEGRADED = 2,
    NODE_SAFE = 3    /* latched: only an explicit reset command leaves it */
} node_state_t;

/* Thresholds are initial values. Justify or change them in docs/SRS.md. */
#define NODE_BAD_TO_DEGRADED      3u     /* consecutive bad frames */
#define NODE_BAD_TO_SAFE          6u
#define NODE_GOOD_TO_RECOVER      3u     /* consecutive good frames in DEGRADED */
#define NODE_TIMEOUT_DEGRADED_MS  500u   /* no valid frame for this long */
#define NODE_TIMEOUT_SAFE_MS      2000u

typedef struct {
    node_state_t state;
    uint8_t  consecutive_bad;
    uint8_t  consecutive_good;
    uint32_t last_rx_ms;
    uint16_t crc_errors;
    uint16_t frames_ok;
    uint16_t timeouts;
} node_fsm_t;

void node_fsm_init(node_fsm_t *n, uint32_t now_ms);
void node_fsm_on_good_frame(node_fsm_t *n, uint32_t now_ms);
void node_fsm_on_bad_frame(node_fsm_t *n, uint32_t now_ms);
void node_fsm_tick(node_fsm_t *n, uint32_t now_ms);

/* Leaves SAFE (back to INIT). Returns false and does nothing in any other state. */
bool node_fsm_request_reset(node_fsm_t *n, uint32_t now_ms);

#endif /* NODE_FSM_H */
