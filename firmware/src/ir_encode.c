#include "ir_encode.h"
#include "panasonic.h"

int ir_encode(const button_code_t *c, nec_frame_t *out) {
    switch (c->protocol) {
    case IRP_NEC: return nec_encode(c->address, c->command, false, out);
    case IRP_NECEXT: return nec_encode(c->address, c->command, true, out);
    case IRP_KASEIKYO: return panasonic_encode(c->address, c->command, out);
    }
    return 0;
}
