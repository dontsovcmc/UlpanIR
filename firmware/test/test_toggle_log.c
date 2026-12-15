/* Host tests: RC5/RC6 toggle log (written words form a prefix; count by binary search). */
#include "toggle_log.h"
#include <stdio.h>

static int fails;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); fails++; } } while (0)

static bool used_below(uint16_t i, void *ctx) { return i < *(uint16_t *)ctx; }

int main(void) {
    uint16_t written[] = {0, 1, 2, 511, 512, 1023, 1024};
    for (unsigned k = 0; k < sizeof(written) / sizeof(written[0]); k++)
        CHECK(toggle_log_count(used_below, &written[k]) == written[k]);
    if (fails) return 1;
    printf("test_toggle_log: ok\n");
    return 0;
}
