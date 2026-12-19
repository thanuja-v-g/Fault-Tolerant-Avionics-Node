/* Host build of the node: reads raw bytes on stdin, writes reply frames on
 * stdout. tools/ground_tool.py launches this and talks to it over pipes. */
#include <stdio.h>

#include "hal.h"
#include "node_app.h"

#if defined(_WIN32)
#include <fcntl.h>
#include <io.h>
#endif

static void tx_to_hal(const uint8_t *data, size_t len, void *ctx)
{
    (void)ctx;
    hal_write(data, len);
}

int main(void)
{
#if defined(_WIN32)
    (void)_setmode(_fileno(stdin), _O_BINARY);
    (void)_setmode(_fileno(stdout), _O_BINARY);
#endif
    node_app_t app;
    node_app_init(&app, hal_millis());

    int c;
    while ((c = getchar()) != EOF) {
        const uint32_t now = hal_millis();
        hal_watchdog_kick();
        node_app_tick(&app, now);                      /* detect timeouts first */
        node_app_on_byte(&app, (uint8_t)c, now, tx_to_hal, NULL);
    }
    return 0;
}
