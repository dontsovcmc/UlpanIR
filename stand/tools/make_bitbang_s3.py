#!/usr/bin/env python3
"""Makes src/port/bitbang_rvswdio_esp32s3.h from vendor/esp32s2-cookbook/bitbang_rvswdio_esp32s2.h: the same file
with RV_SYNC() (a read of GPIO_OUT_REG) before every PrecDelay(). Why — in the header of the result."""
import re
from pathlib import Path

HEAD = """// RVSWD bits for the ESP32-S3. Made by stand/tools/make_bitbang_s3.py from
// vendor/esp32s2-cookbook/bitbang_rvswdio_esp32s2.h — do not edit. ONE change: RV_SYNC() before every PrecDelay().
//
// Why: the S3 has two cores sharing the peripheral bus. A GPIO write is posted — the CPU goes on and the pin changes
// later, when the bus is free. With the other core busy (here the "stream" task: UART log, IR) the half-period delay
// was counted from the CPU, not from the pin, a clock pulse shrank, the CH592 missed an edge and answered cmderr = 6
// (parity error): ~50 per flashing (22.12.2026). A read from the same peripheral returns only after the writes before
// it have reached the pins, so each delay starts at the real edge and a pulse can only get longer. With it: no errors
// at any half-period tried (17, 8, 4, 2). The S2 of the original has one core and does not need it.
#include <soc/gpio_reg.h>
#define RV_SYNC() ((void)REG_READ(GPIO_OUT_REG))

"""

root = Path(__file__).resolve().parent.parent
src = (root / "vendor/esp32s2-cookbook/bitbang_rvswdio_esp32s2.h").read_text()
body, n = re.subn(r"^(\s*)PrecDelay\(", r"\1RV_SYNC(); PrecDelay(", src, flags=re.M)
body = body.replace("BITBANG_RVSWDIO_ESP32S2_H", "BITBANG_RVSWDIO_ESP32S3_H")
(root / "src/port/bitbang_rvswdio_esp32s3.h").write_text(HEAD + body)
print(f"RV_SYNC before {n} PrecDelay calls")
