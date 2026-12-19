#ifndef NODE_APP_H
#define NODE_APP_H

#include <stddef.h>
#include <stdint.h>

#include "frame.h"
#include "node_fsm.h"

/* Message IDs and payloads are defined in docs/ICD.md. */
#define MSG_CMD_PING        0x01u
#define MSG_CMD_RESET       0x02u
#define MSG_TLM_HEARTBEAT   0x81u
#define MSG_TLM_ACK         0x82u

#define ACK_OK              0u
#define ACK_REJECTED        1u   /* e.g. reset while not in SAFE */
#define ACK_UNKNOWN_MSG     2u
#define ACK_REJECTED_SAFE   3u   /* command not allowed in SAFE */

typedef void (*node_tx_fn)(const uint8_t *data, size_t len, void *ctx);

typedef struct {
    node_fsm_t     fsm;
    frame_parser_t parser;
    uint8_t        tx_seq;
} node_app_t;

void node_app_init(node_app_t *a, uint32_t now_ms);

/* Call once per received byte. Replies (if any) go out through tx(). */
void node_app_on_byte(node_app_t *a, uint8_t byte, uint32_t now_ms,
                      node_tx_fn tx, void *ctx);

/* Call regularly (and before processing a byte) so timeouts are detected. */
void node_app_tick(node_app_t *a, uint32_t now_ms);

#endif /* NODE_APP_H */
