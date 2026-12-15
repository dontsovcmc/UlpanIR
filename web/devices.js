// Ready-made IR codes for the “device type → brand → model → button” pickers on the page.
// Every code is NEC (8-bit address, 8-bit command), the format the remote sends (docs/ble_protocol.md).
//
// SOURCES AND HONESTY: the Optoma codes are taken from the open Flipper-IRDB files
// (github.com/Lucaslhm/Flipper-IRDB, Projectors/Optoma: Optoma_UHZ45.ir and Optoma_Profomo_L-27-5KEY.ir,
// both NEC address 0x32: Power 0x02, Power_off 0x2E, Mute 0x03 / 0x52). There is no X341 file in that base,
// so these codes are NOT verified on the X341 (checked 15.12.2026). “blank” is the Optoma “Mute” key code 0x03
// (the UHZ45 file); the page tells the user to press “Send code” to check it on the real projector.

// Panasonic TV power (TV remote TZZ00000009A, TV status 1 «SPC32PM», 15.12.2026): the frame 40 04 01 00 BC BD is
// Panasonic's 48-bit format (vendor 0x4004, device 0x01, subdevice 0x00, function 0xBC). Sources: Tasmota docs
// “Codes for IR Remotes” (Panasonic TX65FXW784 ON/OFF = 0x40040100BCBD) and every Panasonic TV remote in
// Flipper-IRDB (TVs/Panasonic, e.g. N2QAYB000352.ir: Kaseikyo, address 80 02 20 00, command D0 03 00 00 — the same
// bits in the other bit order). There is no file for TZZ00000009A itself: NOT verified on this TV.
// Power is ONE toggle key: the same code switches the TV on and off.

export const DEVICES = {
  projector: {
    brands: {
      optoma: {
        name: 'Optoma',
        models: {
          x341: {
            name: 'X341',
            note: 'noteOptoma',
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
              powerToggle: { protocol: 'panasonic', address: 0x0100, command: 0xbc },
            },
          },
        },
      },
    },
  },
};

/** Which preset (type/brand/model/action) a decoded button code equals, or null for a custom code. */
export function findPreset(code) {
  if (!code || !code.assigned || code.extended) return null;
  const protocol = code.panasonic ? 'panasonic' : 'nec';
  for (const [type, t] of Object.entries(DEVICES)) {
    for (const [brand, b] of Object.entries(t.brands)) {
      for (const [model, m] of Object.entries(b.models)) {
        for (const [action, c] of Object.entries(m.buttons)) {
          if ((c.protocol ?? 'nec') === protocol && c.address === code.address && c.command === code.command)
            return { type, brand, model, action };
        }
      }
    }
  }
  return null;
}
