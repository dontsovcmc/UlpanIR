/* A button code -> the frame to send (one place that knows every protocol). */
#ifndef IR_ENCODE_H
#define IR_ENCODE_H
#include "nec.h"
#include "settings.h"

/* Fills *out for code->protocol; returns the number of durations, 0 for a protocol that is not supported. */
int ir_encode(const button_code_t *code, nec_frame_t *out);
#endif
