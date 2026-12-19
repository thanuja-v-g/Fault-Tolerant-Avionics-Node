# STM32 port (not started)

The portable core in `../../src/protocol` and `../../src/node` is hardware-free. A port needs only the HAL:

| HAL function | STM32 implementation idea |
|---|---|
| `hal_millis()` | SysTick or HAL_GetTick() |
| `hal_write()` | UART TX (polling first, then DMA/interrupt) |
| `hal_watchdog_kick()` | Independent watchdog (IWDG) refresh from the main loop |

Receive path: UART RX interrupt pushes bytes into a small ring buffer; the main loop pops bytes and calls `node_app_on_byte()`, and a periodic tick calls `node_app_tick()`.

Record bring-up notes (clocks, pin map, what you measured on a scope or logic analyser) in `docs/bringup-log.md` once you have hardware or a Renode setup.
