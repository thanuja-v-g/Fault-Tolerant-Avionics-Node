#ifndef HAL_H
#define HAL_H

#include <stddef.h>
#include <stdint.h>

/* Thin hardware abstraction. The host build implements it with stdio and the
 * system clock (hal_host.c); the STM32 port will implement it with UART,
 * SysTick and the independent watchdog (firmware/stm32). */
uint32_t hal_millis(void);
void     hal_write(const uint8_t *data, size_t len);
void     hal_watchdog_kick(void);   /* host: no-op */

#endif /* HAL_H */
