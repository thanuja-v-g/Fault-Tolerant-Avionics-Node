# Software Requirements Specification (starter)

Project: fault-tolerant avionics node (framed protocol, state machine, ground tool)
Status: **draft.** Thresholds are initial values. Justify or change them from analysis and test data, then update the traceability column.

## Requirements and traceability

| ID | Requirement | Verified by | Status |
|---|---|---|---|
| REQ-PROTO-001 | Frames shall carry sync, length, message ID, sequence, payload and a CRC-16/CCITT-FALSE as in the ICD. | `test_frame::test_round_trip`, `test_crc16` | Implemented |
| REQ-PROTO-002 | The receiver shall reject frames with a CRC mismatch. | `test_frame::test_corrupted_payload_is_crc_error`, ground tool scenario 2 | Implemented |
| REQ-PROTO-003 | The receiver shall reject frames whose length exceeds 32 bytes. | `test_frame::test_oversize_length_is_len_error` | Implemented |
| REQ-PROTO-004 | The receiver shall resynchronise after garbage bytes. | `test_frame::test_resync_after_garbage` | Implemented |
| REQ-PROTO-005 | The receiver shall recover from a corrupted LEN field within a bounded time. | inter-byte timeout test | TODO |
| REQ-FDIR-001 | The node shall enter DEGRADED after 3 consecutive bad frames and SAFE after 6. | `test_node_fsm::test_bad_frames_degrade_then_safe`, scenarios 2-3 | Implemented |
| REQ-FDIR-002 | The node shall return from DEGRADED to NOMINAL after 3 consecutive good frames. | `test_node_fsm::test_recovery_*`, scenario 2 | Implemented |
| REQ-FDIR-003 | The node shall enter DEGRADED after more than 500 ms without a valid frame and SAFE after more than 2000 ms. | `test_node_fsm::test_timeout_*`, scenario 5 | Implemented |
| REQ-FDIR-004 | SAFE shall be latched; only CMD_RESET shall leave it. | `test_node_fsm::test_safe_is_latched_*`, scenario 3 | Implemented |
| REQ-FDIR-005 | Timeout logic shall be correct across 32-bit millisecond counter wrap-around. | `test_node_fsm::test_timeout_logic_survives_millis_wraparound` | Implemented |
| REQ-FDIR-006 | The node shall be supervised by a hardware watchdog that resets it if the main loop stalls. | Fault-injection test on target | TODO (STM32 port) |
| REQ-FDIR-007 | In SAFE the node shall drive outputs to a defined safe value. | Test on target | TODO |
| REQ-IF-001 | CMD_PING shall be answered with TLM_HEARTBEAT carrying state and counters. | `test_node_app::test_ping_*`, scenario 1 | Implemented |
| REQ-IF-002 | CMD_RESET outside SAFE shall be rejected with an ACK. | `test_node_app::test_reset_outside_safe_*`, scenario 4 | Implemented |
| REQ-IF-003 | Unknown message IDs shall be answered with an ACK result code, not ignored. | `test_node_app::test_unknown_*` | Implemented |
| REQ-TST-001 | All unit tests and ground-tool scenarios shall run in CI on every push. | `.github/workflows/ci.yml` | Implemented |
| REQ-TST-002 | Static analysis shall run in CI with no errors. | CI cppcheck step | Implemented |

## Rationale for thresholds (to complete)
The values 3 / 6 / 3 and 500 ms / 2000 ms are placeholders. For each, write down what failure rate or link behaviour it is meant to tolerate, then change it if the reasoning does not hold. For example: a single corrupted frame should not cause DEGRADED, but a burst should.

## Out of scope for the starter
Real CAN or RS-485 transport, hardware watchdog, flash and memory protection, redundancy between nodes.
