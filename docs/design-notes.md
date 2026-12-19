# Design notes

## Layers
```
 ground_tool.py  <-- stdin/stdout pipes (host) / UART or CAN (target) -->  node
                                                                        |
   app/main_host.c  or  firmware main                                   |
   src/node/node_app.c   command handling, replies                      |
   src/node/node_fsm.c   NOMINAL / DEGRADED / SAFE logic               |
   src/protocol/         CRC-16, byte-at-a-time frame parser            |
   src/hal/hal.h         time, byte output, watchdog                    |
```
`src/protocol` and `src/node` contain no hardware calls, so they are unit-tested on the PC and reused unchanged on the STM32.

## State machine
```
 INIT --good frame--> NOMINAL --3 bad / 500 ms silence--> DEGRADED --6 bad / 2 s silence--> SAFE
                         ^                                   |                               |
                         +------ 3 good frames in a row -----+                       CMD_RESET only -> INIT
```
Counters are 16-bit and saturate rather than wrap.

## Why byte-at-a-time parsing
It matches how a UART RX interrupt delivers data, needs no large buffer, and keeps the parser independent of the transport.

## Timeouts on the host
The host node reads stdin in a blocking loop, so timeouts are evaluated when the next byte arrives. On a real target a periodic tick calls `node_app_tick`.

## Known limitations
- Corrupted LEN field can misalign the parser until the next sync pair (inter-byte timeout planned).
- Only two commands exist; the point is the framing and fault handling, not the feature list.
- CAN is not implemented. The protocol is transport-agnostic, but CAN needs a mapping (see ICD open items).
