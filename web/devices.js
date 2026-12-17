// Ready-made IR codes for the “device type → brand → model → button” pickers on the page.
// Every code is NEC (8-bit address, 8-bit command), the format the remote sends (docs/ble_protocol.md).
//
// OPTOMA — code sets from the “IR codes” tables of the official user manuals (optoma.co.uk/uploads/manuals/ and
// optomaeurope.com / optoma.co.uk ContentStorage/Documents/, read 16.12.2026; model lists = product pages serving the
// same PDF). NEC, customer code 32 CD = address 0x32, except the “FF FF” set (NEC extended, address 0xFFFF, command =
// key | ~key << 8) and HD65 (Flipper-IRDB only, NEC extended 4F 50). Many projectors ship with 2–4 remotes and accept
// every set printed in their manual; one set per model is listed here — the one with Power on/off, blank and freeze.
// Teacher buttons only: power, blank (AV mute / Hide), freeze, volume, mute, source — no menu, keystone, picture.
// Not verified on real projectors except as noted; the page has “Send code” and the “I don't know the model” finder.
//
// classic — X400-M-en-GB.pdf (remote 2), X316ST-M-en-GB.pdf p.23, EH341, W340UST, EH416, EH512 manuals:
//   Power on/off 81, AV mute 8A, Freeze 8B, Vol+ 8C, Vol− 8F, Mute 92, Source C3. Also Flipper-IRDB Optoma_DH1011.ir.
// classic, arrows for volume — EH339 manual (remote 2): the same, but Vol+ C9 / Vol− C8 (the ►/◄ keys).
// X341, W341, W331 — X341-M-en-GB.pdf p.51–52: classic; Freeze printed as 87, which every other table gives to
//   Brightness mode — left out. (Before 16.12.2026 the page had 0x02/0x03 for the X341, from Flipper-IRDB UHZ45 —
//   the projector did not react.)
// W501 “mid-range” book (W501-M-en-GB.pdf EN-76/77, also X501, EH501, EW501): classic plus discrete Power on 80 and
//   Power off 82 (“for user-defined remote only”); no Mute. Power off single push 79 is left out on purpose.
// on/off — HD146X/HD28e/HD145X (29cf1dc9-….pdf p.46): Power on 02, Power off 2E, Vol+ 09, Vol− 0C, Mute 52, Source 18;
//   ZW350, ZW400, ZH403, ZW403, HD27e, HD143X, HD144X: the same without Mute. No on/off toggle, no blank.
// laser — ZH350/ZH400 (883be603-….pdf p.50), ZH350ST (02387d20-…), ZH450, ZH462/ZH520: Power on/off 02, AV mute 03,
//   Freeze 06, Vol+ 8C, Vol− 8F, Mute 52, Source C3.
// install — ZH406 (0175fd81-….pdf p.67), ZU506, ZH606e, ZU607T: Power on 02, off 2E, AV mute 03, Freeze 06, Vol+ 09,
//   Vol− 0C, Source 18; W515/EH515/EH515T/X515 (94ad48de-…): the same without Freeze. Remote ID can change byte 2.
// UHZ45 (f1025b66-….pdf p.47): Power 02, Vol+ 8C, Vol− 8F, Mute 52, Source C3 — Flipper-IRDB gives other codes;
//   the manual wins. The table calls 02 “Power on” but has no Power off row, and the UHZ45 remote has one power key
//   that switches the projector on and off (owner, 16.12.2026) — so 02 is the on/off toggle, as on the laser models. UHD55 (a2ccc527-….pdf p.69): Power on/off 71, Vol+ 09, Vol− 0C, Mute 52, Source 18.
//   UHD38/UHD35/UHD38x/UHD35x: Power on 02, off 2E, Mute 52 (volume and source rows garbled — left out).
// FF FF — ZW400UST (5b587e7b-….pdf p.22), ZH400UST/ZH500UST, ZW310STe/ZX310STe: Power E8, Blank BE, Freeze EC,
//   Vol+ BD, Vol− F2, Input E0. Flipper-IRDB Optoma_IAR_Projector.ir has the same Power/Freeze/Vol codes.
// HD65 — Flipper-IRDB OPTOMA_HD65.ir only: Power NECext 4F 50 02 FD.

// Panasonic TV power (TV remote TZZ00000009A, TV status 1 «SPC32PM», 15.12.2026): Flipper-IRDB TVs/Panasonic,
// Power of every Panasonic TV file (e.g. N2QAYB000352.ir): Kaseikyo, address 80 02 20 00, command D0 03 00 00 —
// here as the numbers 0x00200280 / 0x03D0 (bytes least significant first). On air 40 04 01 00 BC BD (most significant
// bit first), the same as Tasmota's TX65FXW784 ON/OFF. No file for TZZ00000009A itself: NOT verified on this TV.
// Power is ONE toggle key: the same code switches the TV on and off.
// Volume (16.12.2026): Vol_up D0 → 00 02 00 00, Vol_dn → 10 02 00 00, same address, in all five Flipper-IRDB Panasonic
// TV files checked (N2QAYB000352, N2QAYB001109, TX29AS10C, TX_43GXW584, Viera) — here 0x0200 / 0x0210. On air
// 40 04 01 00 04 05 / 40 04 01 00 84 85, the same as IRremote's Panasonic Vol+ / Vol−. NOT verified on TZZ00000009A.

import { IRP } from './protocol.js';

const nec = (command) => ({ address: 0x32, command });
const ff = (key) => ({ protocol: IRP.NECEXT, address: 0xffff, command: key | ((~key & 0xff) << 8) });
const CLASSIC = { power: nec(0x81), blank: nec(0x8a), freeze: nec(0x8b), volUp: nec(0x8c), volDown: nec(0x8f), mute: nec(0x92), source: nec(0xc3) };
const OPTOMA_SETS = {
  classic: CLASSIC,
  classicArrows: { ...CLASSIC, volUp: nec(0xc9), volDown: nec(0xc8) },
  x341: { power: CLASSIC.power, blank: CLASSIC.blank, volUp: CLASSIC.volUp, volDown: CLASSIC.volDown, mute: CLASSIC.mute, source: CLASSIC.source },
  w501: { power: CLASSIC.power, blank: CLASSIC.blank, freeze: CLASSIC.freeze, volUp: CLASSIC.volUp, volDown: CLASSIC.volDown, source: CLASSIC.source, powerOn: nec(0x80), powerOff: nec(0x82) },
  onOff: { powerOn: nec(0x02), powerOff: nec(0x2e), volUp: nec(0x09), volDown: nec(0x0c), mute: nec(0x52), source: nec(0x18) },
  onOffNoMute: { powerOn: nec(0x02), powerOff: nec(0x2e), volUp: nec(0x09), volDown: nec(0x0c), source: nec(0x18) },
  laser: { power: nec(0x02), blank: nec(0x03), freeze: nec(0x06), volUp: nec(0x8c), volDown: nec(0x8f), mute: nec(0x52), source: nec(0xc3) },
  install: { powerOn: nec(0x02), powerOff: nec(0x2e), blank: nec(0x03), freeze: nec(0x06), volUp: nec(0x09), volDown: nec(0x0c), source: nec(0x18) },
  installNoFreeze: { powerOn: nec(0x02), powerOff: nec(0x2e), blank: nec(0x03), volUp: nec(0x09), volDown: nec(0x0c), source: nec(0x18) },
  uhz45: { power: nec(0x02), volUp: nec(0x8c), volDown: nec(0x8f), mute: nec(0x52), source: nec(0xc3) },
  uhd55: { power: nec(0x71), volUp: nec(0x09), volDown: nec(0x0c), mute: nec(0x52), source: nec(0x18) },
  uhd38: { powerOn: nec(0x02), powerOff: nec(0x2e), mute: nec(0x52) },
  ff: { power: ff(0xe8), blank: ff(0xbe), freeze: ff(0xec), volUp: ff(0xbd), volDown: ff(0xf2), source: ff(0xe0) },
  hd65: { power: { protocol: IRP.NECEXT, address: 0x504f, command: 0xfd02 } },
};
const OPTOMA_MODELS = {
  x341: 'X341 W341 W331',
  classic: 'DH1011 EH341 X316ST W316ST W340UST EH340UST W330UST X330UST EH330UST EH416 EH512 W512 X400 W400 EH400 EH338 ' +
    'EH400Plus HD28i X355 W355 X308STe W308STe X309ST W309ST W319ST EH345 EH334 W400LVe X400LVe X381 W381 X343e DX318e ' +
    'DW318e S322e S343e S334e W334e H184X EH412 EH412ST ZX300 ZH461 ZH507',
  classicArrows: 'EH339 HD30LV HD29He',
  w501: 'W501 X501 EH501 EW501',
  onOff: 'HD146X HD28e HD145X',
  onOffNoMute: 'ZW350 ZW400 ZH403 ZW403 HD27e HD143X HD144X',
  laser: 'ZH350 ZH400 ZW350e ZX350e ZW340e ZH350ST ZW350ST ZH420 ZX350ST ZH450 ZH462 ZH520',
  install: 'ZH406 ZH406ST ZU506 ZH606e ZU607T',
  installNoFreeze: 'W515 EH515 EH515T X515',
  uhz45: 'UHZ45',
  uhd55: 'UHD55',
  uhd38: 'UHD38 UHD35 UHD38x UHD35x',
  ff: 'ZW400UST ZH400UST ZH500UST ZW310STe ZX310STe',
  hd65: 'HD65',
};

export const DEVICES = {
  projector: {
    brands: {
      optoma: {
        name: 'Optoma',
        models: {
          // filled in below from the code sets (OPTOMA_MODELS)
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
            remoteModel: true, // the name is the TV remote's model, not the TV's: the list shows «TZZ00000009A (remote)»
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

const same = (c, code) => (c.protocol ?? IRP.NEC) === code.protocol && c.address === code.address && c.command === code.command;

// One entry per code set, not per model: the models of a group answer the same codes. `models` — the model names,
// alphabetical (shown in three columns under the list); `name` — the first three of them and how many in all.
export const byName = (a, b) => a.localeCompare(b, 'en', { numeric: true, sensitivity: 'base' });
const groupName = (list) => (list.length <= 3 ? list.join(', ') : `${list.slice(0, 3).join(', ')} … (${list.length})`);
{
  const groups = Object.entries(OPTOMA_MODELS).map(([set, names]) => {
    const models = names.split(' ').sort(byName);
    return [set, { name: groupName(models), models, buttons: OPTOMA_SETS[set] }];
  });
  // the X341 group first: it is the default; the rest by name
  groups.sort(([a, x], [b, y]) => (a === 'x341' ? -1 : b === 'x341' ? 1 : byName(x.name, y.name)));
  DEVICES.projector.brands.optoma.models = Object.fromEntries(groups);
}

/** Which preset (type/brand/model/action) a decoded button code equals, or null for a custom code.
 * Many models share one code set: `prefer` ({type, brand, model}, the model the user picked last) wins when it has the code. */
export function findPreset(code, prefer = null) {
  if (!code || !code.assigned) return null;
  const pm = prefer && DEVICES[prefer.type]?.brands[prefer.brand]?.models[prefer.model];
  if (pm) for (const [action, c] of Object.entries(pm.buttons)) if (same(c, code)) return { ...prefer, action };
  for (const [type, t] of Object.entries(DEVICES)) {
    for (const [brand, b] of Object.entries(t.brands)) {
      for (const [model, m] of Object.entries(b.models)) {
        for (const [action, c] of Object.entries(m.buttons)) {
          if (same(c, code)) return { type, brand, model, action };
        }
      }
    }
  }
  return null;
}

/** How the finder checks a model when the projector is already on: the on/off toggle shows “press again to switch off”;
 * without a toggle — volume up (the volume bar shows), then sound off (the mute sign shows). Never “power off”. */
export const PROBES = ['power', 'powerToggle', 'volUp', 'mute'];

/** Variants for the “I don't know the model” finder: one per distinct probe code of a device type, the model groups that
 * share it together (`models` — entry ids, `names` — every model name, alphabetical). `blank` is set only when all those models have the same blank code. */
export function finderVariants(type) {
  const out = [], key = (c) => `${c.protocol ?? IRP.NEC}/${c.address}/${c.command}`;
  for (const [brand, b] of Object.entries(DEVICES[type]?.brands ?? {})) {
    for (const [id, m] of Object.entries(b.models)) {
      const probe = PROBES.find((k) => m.buttons[k]);
      if (!probe) continue;
      const code = m.buttons[probe], how = probe === 'powerToggle' ? 'power' : probe;
      let v = out.find((x) => x.brand === brand && x.how === how && key(x.code) === key(code));
      if (!v) out.push((v = { brand, brandName: b.name, how, code, blank: m.buttons.blank ?? null, models: [], names: [] }));
      else if (v.blank && (!m.buttons.blank || key(m.buttons.blank) !== key(v.blank))) v.blank = null;
      v.models.push(id);
      v.names.push(...(m.models ?? [m.name]));
    }
  }
  for (const v of out) v.names.sort(byName);
  const order = { power: 0, volUp: 1, mute: 2 }; // the on/off message first: it is what the teacher was told to look for
  return out.sort((a, b) => order[a.how] - order[b.how] || b.models.length - a.models.length);
}
