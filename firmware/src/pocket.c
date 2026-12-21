#include "pocket.h"
#include <string.h>

void pocket_init(pocket_t *p, uint8_t debounce_ms, uint16_t stuck_ms) {
    memset(p, 0, sizeof(*p));
    p->debounce_ms = debounce_ms;
    p->stuck_ms = stuck_ms;
}

bool pocket_tick(pocket_t *p, uint32_t now_ms, bool a_down, bool b_down) {
    if (a_down && b_down) {
        if (!p->both) {
            p->both = true;
            p->both_since = now_ms;
        }
        if (now_ms - p->both_since >= p->debounce_ms) return true;
    } else {
        p->both = false;
    }

    if (a_down || b_down) {
        p->up = false;
        if (!p->held) {
            p->held = true;
            p->held_since = now_ms;
        }
    } else if (p->held) {
        if (!p->up) {
            p->up = true;
            p->up_since = now_ms;
        }
        if (now_ms - p->up_since >= p->debounce_ms) p->held = false; /* a real release, not a bounce */
    }
    return p->held && now_ms - p->held_since >= p->stuck_ms;
}

const char *pocket_settings(settings_t *s) {
    settings_defaults(s);
    s->mode = MODE_IR;
    s->a = (button_code_t){true, POCKET_A_PROTOCOL, POCKET_A_ADDRESS, POCKET_A_COMMAND};
    s->b = (button_code_t){true, POCKET_B_PROTOCOL, POCKET_B_ADDRESS, POCKET_B_COMMAND};
    /* the same checks as a block written from the page */
    uint8_t block[SETTINGS_BLOCK_LEN];
    settings_serialize(s, block);
    settings_t checked;
    const char *err = settings_parse(block, sizeof(block), &checked);
    if (err) {
        s->a.assigned = false;
        s->b.assigned = false;
    }
    return err;
}
