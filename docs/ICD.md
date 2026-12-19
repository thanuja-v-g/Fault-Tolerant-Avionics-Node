# Interface Control Document (ICD)

Status: **draft v0.1.** The host build carries this protocol over stdin/stdout pipes. The planned embedded transports are UART and CAN (see ROADMAP). All multi-byte fields are big-endian.

## 1. Frame format

| Offset | Size | Field | Notes |
|---|---|---|---|
| 0 | 1 | SYNC1 | `0xA5` |
| 1 | 1 | SYNC2 | `0x5A` |
| 2 | 1 | LEN | payload length, 0..32 |
| 3 | 1 | MSG_ID | see section 3 |
| 4 | 1 | SEQ | sender's sequence number, wraps at 255 |
| 5 | LEN | PAYLOAD | message specific |
| 5+LEN | 1 | CRC_HI | CRC-16/CCITT-FALSE over LEN, MSG_ID, SEQ, PAYLOAD |
| 6+LEN | 1 | CRC_LO | |

CRC-16/CCITT-FALSE: polynomial 0x1021, initial value 0xFFFF, no reflection, no final XOR. Check value for ASCII `123456789` is `0x29B1`.

## 2. Receiver behaviour
- Bytes before a valid `A5 5A` pair are discarded.
- LEN above 32: frame rejected as a length error, parser returns to hunting for sync.
- CRC mismatch: frame rejected as a CRC error. No reply is sent.
- Both error types count as a "bad frame" for the node state machine (see SRS).
- Known limitation: after a corrupted LEN field the parser can lose alignment until the next sync pair. Mitigation (inter-byte timeout) is on the roadmap.

## 3. Messages

| MSG_ID | Name | Direction | Payload |
|---|---|---|---|
| 0x01 | CMD_PING | ground -> node | none |
| 0x02 | CMD_RESET | ground -> node | none. Accepted only in SAFE |
| 0x81 | TLM_HEARTBEAT | node -> ground | 8 bytes, see below |
| 0x82 | TLM_ACK | node -> ground | 2 bytes: original MSG_ID, result code |

### TLM_HEARTBEAT payload
| Byte | Field |
|---|---|
| 0 | state: 0 INIT, 1 NOMINAL, 2 DEGRADED, 3 SAFE |
| 1 | consecutive bad frames |
| 2-3 | CRC/length error count (saturates at 65535) |
| 4-5 | valid frame count (saturates at 65535) |
| 6-7 | timeout count (saturates at 65535) |

### TLM_ACK result codes
| Code | Meaning |
|---|---|
| 0 | OK |
| 1 | Rejected (reset requested while not in SAFE) |
| 2 | Unknown message ID |
| 3 | Rejected, node is in SAFE |

## 4. Open items
- Assign final message IDs and ranges once more commands exist.
- Define the time base and sequence-number gap handling.
- Define the CAN mapping (arbitration IDs, one frame per message or segmented).
