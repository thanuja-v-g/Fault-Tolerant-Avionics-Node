# Fault-tolerant avionics node

A small firmware node with a framed command/telemetry protocol (CRC-16), a NOMINAL / DEGRADED / SAFE state machine, a Python ground tool that injects faults, and requirements traced to tests.

> Status: starter. The portable C core, unit tests, host build and ground-tool scenarios work. There is no STM32 port, no hardware watchdog and no CAN/RS-485 transport yet. See [docs/ROADMAP.md](docs/ROADMAP.md).

## Quickstart
```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure   # 4 Unity suites + 5 ground-tool scenarios
python tools/ground_tool.py --exe build/node_host
```
Needs CMake 3.16+, a C compiler, Python 3.9+, and internet access on first configure (Unity is fetched).

## What is here
| Path | Contents |
|---|---|
| `src/protocol/` | CRC-16/CCITT-FALSE, frame encoder, byte-at-a-time parser |
| `src/node/` | State machine and command handling |
| `src/hal/`, `app/` | HAL interface and the host (stdin/stdout) build |
| `tools/ground_tool.py` | Drives the node and injects corrupted frames and silences |
| `tests/` | Unity unit tests |
| `docs/` | ICD, SRS with traceability, design notes, test report template, roadmap |
| `firmware/stm32/` | Notes for the future STM32 port |

## Fault behaviour
| Condition | Result |
|---|---|
| 3 consecutive bad frames | DEGRADED |
| 6 consecutive bad frames | SAFE (latched; only CMD_RESET leaves it) |
| More than 500 ms without a valid frame | DEGRADED |
| More than 2000 ms without a valid frame | SAFE |
| 3 consecutive good frames in DEGRADED | back to NOMINAL |

The thresholds are initial values, not derived from a real link analysis.

## Limits (read before relying on this)
- Host simulation only. Nothing here has run on a microcontroller.
- No real CAN, RS-422/485 or Ethernet yet; the host build uses pipes.
- A corrupted length field can misalign the parser until the next sync pair.

## License
MIT
