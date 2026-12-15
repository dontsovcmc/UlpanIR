/* IR output: carrier of the frame (TMR1 PWM, duty 1/3) gated by the frame envelope (TMR0 interrupts).
 * The indicator LED is on exactly while a frame is being sent. */
#ifndef IR_TX_H
#define IR_TX_H
#include <stdbool.h>
#include "ir_frame.h"
void ir_tx_init(void);
/* Starts sending; returns false if a frame is still in progress. *f must stay valid until done.
 * emit = false: same timing and indicator, no IR (button without a code). */
bool ir_tx_start(const ir_frame_t *f, bool emit);
/* The same frame count times, one every period_ms (BLE `test`: a Sony code needs 3 frames). */
bool ir_tx_start_repeated(const ir_frame_t *f, bool emit, uint8_t count, uint16_t period_ms);
bool ir_tx_busy(void);
/* Aborts the frame in progress (both buttons pressed): carrier off, LED off. */
void ir_tx_stop(void);
#endif
