# Roadmap

## Weekend MVP (starter already covers most of this)
- [x] CRC-16, frame encoder and streaming parser with Unity tests
- [x] Node state machine and command handling with tests
- [x] Python ground tool with five fault-injection scenarios
- [x] ICD, SRS with traceability, CI (build, tests, cppcheck)
- [ ] Commit in small real steps; fill in `docs/TEST_REPORT.md` from your own runs

## Polished version (1-2 weeks)
- [ ] STM32 port: UART RX interrupt feeding the parser, SysTick for `hal_millis`, independent watchdog (REQ-FDIR-006)
- [ ] Run the firmware in Renode and rerun the ground-tool scenarios against it
- [ ] Inter-byte timeout for parser resync (REQ-PROTO-005)
- [ ] CAN transport: try SocketCAN with a `vcan` interface on Linux, then a real peripheral
- [ ] RS-485 variant or segmented frames if you want a second link
- [ ] Safe-state output behaviour (REQ-FDIR-007)
- [ ] Add MISRA-aware static analysis only if you actually run it and can show the report
- [ ] Short post-mortem of one injected fault with a fishbone diagram
