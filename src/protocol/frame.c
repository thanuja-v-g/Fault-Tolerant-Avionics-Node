#include "frame.h"

#include "crc16.h"

size_t frame_encode(const frame_t *f, uint8_t *out, size_t out_cap)
{
    if (f->len > FRAME_MAX_PAYLOAD) {
        return 0;
    }
    const size_t total = FRAME_OVERHEAD + f->len;
    if (out_cap < total) {
        return 0;
    }

    size_t n = 0;
    out[n++] = (uint8_t)FRAME_SYNC1;
    out[n++] = (uint8_t)FRAME_SYNC2;
    out[n++] = f->len;
    out[n++] = f->msg_id;
    out[n++] = f->seq;
    for (uint8_t i = 0; i < f->len; i++) {
        out[n++] = f->payload[i];
    }
    const uint16_t crc = crc16(&out[2], (size_t)3u + f->len);   /* LEN..PAYLOAD */
    out[n++] = (uint8_t)(crc >> 8);
    out[n++] = (uint8_t)(crc & 0xFFu);
    return n;
}

void frame_parser_init(frame_parser_t *p)
{
    p->state = PS_SYNC1;
    p->idx = 0;
    p->crc = CRC16_INIT;
    p->rx_crc = 0;
}

parse_result_t frame_parser_feed(frame_parser_t *p, uint8_t byte, frame_t *out)
{
    switch (p->state) {
    case PS_SYNC1:
        if (byte == FRAME_SYNC1) { p->state = PS_SYNC2; }
        break;

    case PS_SYNC2:
        if (byte == FRAME_SYNC2) {
            p->crc = CRC16_INIT;
            p->state = PS_LEN;
        } else if (byte != FRAME_SYNC1) {
            p->state = PS_SYNC1;
        }
        break;

    case PS_LEN:
        if (byte > FRAME_MAX_PAYLOAD) {
            p->state = PS_SYNC1;
            return PARSE_LEN_ERROR;
        }
        p->frame.len = byte;
        p->crc = crc16_update(p->crc, byte);
        p->state = PS_ID;
        break;

    case PS_ID:
        p->frame.msg_id = byte;
        p->crc = crc16_update(p->crc, byte);
        p->state = PS_SEQ;
        break;

    case PS_SEQ:
        p->frame.seq = byte;
        p->crc = crc16_update(p->crc, byte);
        p->idx = 0;
        p->state = (p->frame.len == 0u) ? PS_CRC_HI : PS_PAYLOAD;
        break;

    case PS_PAYLOAD:
        p->frame.payload[p->idx++] = byte;
        p->crc = crc16_update(p->crc, byte);
        if (p->idx >= p->frame.len) { p->state = PS_CRC_HI; }
        break;

    case PS_CRC_HI:
        p->rx_crc = (uint16_t)((uint16_t)byte << 8);
        p->state = PS_CRC_LO;
        break;

    case PS_CRC_LO:
        p->rx_crc = (uint16_t)(p->rx_crc | byte);
        p->state = PS_SYNC1;
        if (p->rx_crc == p->crc) {
            *out = p->frame;
            return PARSE_FRAME_OK;
        }
        return PARSE_CRC_ERROR;

    default:
        p->state = PS_SYNC1;
        break;
    }
    return PARSE_NONE;
}
