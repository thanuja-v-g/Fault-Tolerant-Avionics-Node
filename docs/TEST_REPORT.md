# Test report (fill in from your own runs)

| Date | Commit | Unit tests | Ground-tool scenarios | cppcheck | Notes |
|---|---|---|---|---|---|
| YYYY-MM-DD | `abc1234` | 4/4 suites | 5/5 | clean | |

## Defects found and closed
| ID | Found by | Description | Root cause | Fix commit |
|---|---|---|---|---|
| D-001 | ground tool | (example format) Heartbeat missing when replies arrive one byte at a time | Reader dropped a lone sync byte | `abc1234` |

## Fault-injection results
| Fault | Expected | Observed |
|---|---|---|
| 3 consecutive CRC errors | DEGRADED | |
| 6 consecutive CRC errors | SAFE | |
| 0.8 s silence | DEGRADED | |
| 2.3 s silence | SAFE | |
