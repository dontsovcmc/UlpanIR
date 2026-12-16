// Ready-made IR codes for the “device type → brand → model → button” pickers on the page.
// Every code is NEC (8-bit address, 8-bit command), the format the remote sends (docs/ble_protocol.md).
//
// SOURCES AND HONESTY: the Optoma X341 codes are from the X341 user manual, “IR remote codes” (page 51, read from the
// manua.ls mirror 16.12.2026): customer code 32 CD, Power F1 32 CD 81 7E (one toggle key), AV mute F1 32 CD 8A 75 —
// NEC address 0x32, commands 0x81 and 0x8A. The same Power 0x81 is in Flipper-IRDB Projectors/Optoma/Optoma_DH1011.ir.
// Until 16.12.2026 the page had Power 0x02 / blank 0x03 from Optoma_UHZ45.ir — other models; the X341 did not react.
// Not yet verified on the X341 itself: the page tells the user to press “Send code” in front of the projector.
// The old pair stays as the model “UHZ45” (Optoma_UHZ45.ir: Power 0x02, Mute 0x03 as “blank”), to pick if 0x81 fails.

// Panasonic TV power (TV remote TZZ00000009A, TV status 1 «SPC32PM», 15.12.2026): Flipper-IRDB TVs/Panasonic,
// Power of every Panasonic TV file (e.g. N2QAYB000352.ir): Kaseikyo, address 80 02 20 00, command D0 03 00 00 —
// here as the numbers 0x00200280 / 0x03D0 (bytes least significant first). On air 40 04 01 00 BC BD (most significant
// bit first), the same as Tasmota's TX65FXW784 ON/OFF. No file for TZZ00000009A itself: NOT verified on this TV.
// Power is ONE toggle key: the same code switches the TV on and off.
// Volume (16.12.2026): Vol_up D0 → 00 02 00 00, Vol_dn → 10 02 00 00, same address, in all five Flipper-IRDB Panasonic
// TV files checked (N2QAYB000352, N2QAYB001109, TX29AS10C, TX_43GXW584, Viera) — here 0x0200 / 0x0210. On air
// 40 04 01 00 04 05 / 40 04 01 00 84 85, the same as IRremote's Panasonic Vol+ / Vol−. NOT verified on TZZ00000009A.

import { IRP } from './protocol.js';

export const DEVICES = {
  projector: {
    brands: {
      optoma: {
        name: 'Optoma',
        models: {
          x341: {
            name: 'X341',
            buttons: {
              power: { address: 0x32, command: 0x81 },
              blank: { address: 0x32, command: 0x8a },
            },
          },
          uhz45: {
            name: 'UHZ45',
            buttons: {
              power: { address: 0x32, command: 0x02 },
              blank: { address: 0x32, command: 0x03 },
            },
          },
        },
      },
    },
  },
  tv: {
    brands: {
      panasonic: {
        name: 'Panasonic',
        models: {
          tzz00000009a: {
            name: 'TZZ00000009A',
            note: 'notePanasonic',
            buttons: {
              powerToggle: { protocol: IRP.KASEIKYO, address: 0x00200280, command: 0x03d0 },
              volUp: { protocol: IRP.KASEIKYO, address: 0x00200280, command: 0x0200 },
              volDown: { protocol: IRP.KASEIKYO, address: 0x00200280, command: 0x0210 },
            },
          },
        },
      },
    },
  },
};

/** Which preset (type/brand/model/action) a decoded button code equals, or null for a custom code. */
export function findPreset(code) {
  if (!code || !code.assigned) return null;
  for (const [type, t] of Object.entries(DEVICES)) {
    for (const [brand, b] of Object.entries(t.brands)) {
      for (const [model, m] of Object.entries(b.models)) {
        for (const [action, c] of Object.entries(m.buttons)) {
          if ((c.protocol ?? IRP.NEC) === code.protocol && c.address === code.address && c.command === code.command)
            return { type, brand, model, action };
        }
      }
    }
  }
  return null;
}
