// Ready-made IR codes for the “device type → brand → model → button” pickers on the page.
// Every code is NEC (8-bit address, 8-bit command), the format the remote sends (docs/ble_protocol.md).
//
// SOURCES AND HONESTY: the Optoma codes are taken from the open Flipper-IRDB files
// (github.com/Lucaslhm/Flipper-IRDB, Projectors/Optoma: Optoma_UHZ45.ir and Optoma_Profomo_L-27-5KEY.ir,
// both NEC address 0x32: Power 0x02, Power_off 0x2E, Mute 0x03 / 0x52). There is no X341 file in that base,
// so these codes are NOT verified on the X341 (checked 15.12.2026). “blank” is the Optoma “Mute” key code 0x03
// (the UHZ45 file); the page tells the user to press “Send code” to check it on the real projector.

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
};

/** Which preset (type/brand/model/action) a decoded button code equals, or null for a custom code. */
export function findPreset(code) {
  if (!code || !code.assigned || code.extended) return null;
  for (const [type, t] of Object.entries(DEVICES)) {
    for (const [brand, b] of Object.entries(t.brands)) {
      for (const [model, m] of Object.entries(b.models)) {
        for (const [action, c] of Object.entries(m.buttons)) {
          if (c.address === code.address && c.command === code.command) return { type, brand, model, action };
        }
      }
    }
  }
  return null;
}
