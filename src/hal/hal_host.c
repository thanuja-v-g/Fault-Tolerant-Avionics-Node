#include <stdio.h>
#include <time.h>

#include "hal.h"

uint32_t hal_millis(void)
{
    struct timespec ts;
    if (timespec_get(&ts, TIME_UTC) == 0) {
        return 0u;
    }
    return (uint32_t)((uint64_t)ts.tv_sec * 1000u + (uint64_t)ts.tv_nsec / 1000000u);
}

void hal_write(const uint8_t *data, size_t len)
{
    (void)fwrite(data, 1u, len, stdout);
    (void)fflush(stdout);
}

void hal_watchdog_kick(void)
{
    /* No watchdog on the host. */
}
