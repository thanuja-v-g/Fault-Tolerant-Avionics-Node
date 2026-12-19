#include "node_app.h"

static void send_frame(node_app_t *a, uint8_t msg_id, const uint8_t *payload,
                       uint8_t len, node_tx_fn tx, void *ctx)
{
    frame_t f;
    f.msg_id = msg_id;
    f.seq = a->tx_seq++;
    f.len = len;
    for (uint8_t i = 0; i < len; i++) {
        f.payload[i] = payload[i];
    }
    uint8_t buf[FRAME_OVERHEAD + FRAME_MAX_PAYLOAD];
    const size_t n = frame_encode(&f, buf, sizeof(buf));
    if ((n > 0u) && (tx != NULL)) {
        tx(buf, n, ctx);
    }
}

static void send_heartbeat(node_app_t *a, node_tx_fn tx, void *ctx)
{
    uint8_t p[8];
    p[0] = (uint8_t)a->fsm.state;
    p[1] = a->fsm.consecutive_bad;
    p[2] = (uint8_t)(a->fsm.crc_errors >> 8);
    p[3] = (uint8_t)(a->fsm.crc_errors & 0xFFu);
    p[4] = (uint8_t)(a->fsm.frames_ok >> 8);
    p[5] = (uint8_t)(a->fsm.frames_ok & 0xFFu);
    p[6] = (uint8_t)(a->fsm.timeouts >> 8);
    p[7] = (uint8_t)(a->fsm.timeouts & 0xFFu);
    send_frame(a, MSG_TLM_HEARTBEAT, p, (uint8_t)sizeof(p), tx, ctx);
}

static void send_ack(node_app_t *a, uint8_t orig_id, uint8_t result,
                     node_tx_fn tx, void *ctx)
{
    const uint8_t p[2] = { orig_id, result };
    send_frame(a, MSG_TLM_ACK, p, (uint8_t)sizeof(p), tx, ctx);
}

static void handle_frame(node_app_t *a, const frame_t *f, uint32_t now_ms,
                         node_tx_fn tx, void *ctx)
{
    node_fsm_on_good_frame(&a->fsm, now_ms);

    switch (f->msg_id) {
    case MSG_CMD_PING:
        send_heartbeat(a, tx, ctx);
        break;
    case MSG_CMD_RESET:
        if (node_fsm_request_reset(&a->fsm, now_ms)) {
            send_ack(a, f->msg_id, ACK_OK, tx, ctx);
        } else {
            send_ack(a, f->msg_id, ACK_REJECTED, tx, ctx);
        }
        break;
    default:
        send_ack(a, f->msg_id,
                 (a->fsm.state == NODE_SAFE) ? ACK_REJECTED_SAFE : ACK_UNKNOWN_MSG,
                 tx, ctx);
        break;
    }
}

void node_app_init(node_app_t *a, uint32_t now_ms)
{
    node_fsm_init(&a->fsm, now_ms);
    frame_parser_init(&a->parser);
    a->tx_seq = 0;
}

void node_app_tick(node_app_t *a, uint32_t now_ms)
{
    node_fsm_tick(&a->fsm, now_ms);
}

void node_app_on_byte(node_app_t *a, uint8_t byte, uint32_t now_ms,
                      node_tx_fn tx, void *ctx)
{
    frame_t f;
    switch (frame_parser_feed(&a->parser, byte, &f)) {
    case PARSE_FRAME_OK:
        handle_frame(a, &f, now_ms, tx, ctx);
        break;
    case PARSE_CRC_ERROR:
    case PARSE_LEN_ERROR:
        node_fsm_on_bad_frame(&a->fsm, now_ms);
        break;
    case PARSE_NONE:
    default:
        break;
    }
}
