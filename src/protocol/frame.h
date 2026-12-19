#ifndef FRAME_H
#define FRAME_H

#include <stddef.h>
#include <stdint.h>

/* Wire format (see docs/ICD.md):
 *   [0xA5][0x5A][LEN][MSG_ID][SEQ][PAYLOAD x LEN][CRC_HI][CRC_LO]
 * CRC-16/CCITT-FALSE over LEN, MSG_ID, SEQ and PAYLOAD. */
#define FRAME_SYNC1        0xA5u
#define FRAME_SYNC2        0x5Au
#define FRAME_MAX_PAYLOAD  32u
#define FRAME_OVERHEAD     7u     /* 2 sync + len + id + seq + 2 crc */

typedef struct {
    uint8_t msg_id;
    uint8_t seq;
    uint8_t len;
    uint8_t payload[FRAME_MAX_PAYLOAD];
} frame_t;

/* Returns the number of bytes written, or 0 if the frame is invalid or the buffer is too small. */
size_t frame_encode(const frame_t *f, uint8_t *out, size_t out_cap);

typedef enum {
    PARSE_NONE = 0,     /* need more bytes */
    PARSE_FRAME_OK,     /* *out holds a valid frame */
    PARSE_CRC_ERROR,    /* complete frame, CRC mismatch */
    PARSE_LEN_ERROR     /* length field above FRAME_MAX_PAYLOAD */
} parse_result_t;

typedef enum {
    PS_SYNC1, PS_SYNC2, PS_LEN, PS_ID, PS_SEQ, PS_PAYLOAD, PS_CRC_HI, PS_CRC_LO
} parse_state_t;

typedef struct {
    parse_state_t state;
    frame_t       frame;
    uint8_t       idx;
    uint16_t      crc;
    uint16_t      rx_crc;
} frame_parser_t;

void           frame_parser_init(frame_parser_t *p);
parse_result_t frame_parser_feed(frame_parser_t *p, uint8_t byte, frame_t *out);

#endif /* FRAME_H */
