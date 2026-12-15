// UlpanIR BLE configuration protocol, settings block v2 (docs/ble_protocol.md, docs/ir_protocols.md): pure logic, no DOM, no Bluetooth.
// Used by index.html and tested with `node --test web/test`.

const uuid = (n) => `d5e8000${n}-b2f6-4b31-98c6-7923e11860fc`;
export const UUID = {
  service: uuid(1),
  config: uuid(2),
  status: uuid(3),
  ping: uuid(4),
  test: uuid(5),
};

export const BLOCK_LEN = 15;
export const VERSION = 2;
const BUTTON_LEN = 7; // flags u8, address u32, command u16
/** Firmware that understands block v2. */
export const MIN_FIRMWARE = [0, 4, 0];

// The remote answers only "ok" or "rejected" (0x80); the page checks the values itself and names the reason,
// the remote writes its reason to the developer log (UART). Texts are keys of i18n.js.
export const DEVICE_REJECTED = 0x80;

/** IR protocols: numbers and names of Flipper Zero / Flipper-IRDB; the same table as firmware/src/ir_protocols.c.
 * hold: what goes out while the button is held; periodMs: frame start to frame start; minFrames: even for a short press. */
export const IRP = {
  NEC: 0, NECEXT: 1, NEC42: 2, NEC42EXT: 3, SAMSUNG32: 4, RC6: 5, RC5: 6, RC5X: 7,
  SIRC: 8, SIRC15: 9, SIRC20: 10, KASEIKYO: 11, RCA: 12, PIONEER: 13,
};
const P = (id, name, carrierHz, addressBits, commandBits, hold, periodMs, minFrames) =>
  ({ id, name, carrierHz, addressBits, commandBits, hold, periodMs, minFrames });
export const PROTOCOLS = [
  P(0, 'NEC', 38000, 8, 8, 'repeatCode', 110, 1),
  P(1, 'NECext', 38000, 16, 16, 'repeatCode', 110, 1),
  P(2, 'NEC42', 38000, 13, 8, 'repeatCode', 110, 1),
  P(3, 'NEC42ext', 38000, 26, 16, 'repeatCode', 110, 1),
  P(4, 'Samsung32', 38000, 8, 8, 'repeatCode', 108, 1),
  P(5, 'RC6', 36000, 8, 8, 'toggle', 107, 1),
  P(6, 'RC5', 36000, 5, 6, 'toggle', 114, 1),
  P(7, 'RC5X', 36000, 5, 7, 'toggle', 114, 1),
  P(8, 'SIRC', 40000, 5, 7, 'fullFrame', 45, 3),
  P(9, 'SIRC15', 40000, 8, 7, 'fullFrame', 45, 3),
  P(10, 'SIRC20', 40000, 13, 7, 'fullFrame', 45, 3),
  P(11, 'Kaseikyo', 36700, 26, 10, 'fullFrame', 130, 1),
  P(12, 'RCA', 38000, 4, 8, 'fullFrame', 100, 1),
  P(13, 'Pioneer', 40000, 8, 8, 'fullFrame', 100, 2),
];
export const protocolInfo = (id) => PROTOCOLS.find((p) => p.id === id) ?? null;
const fits = (v, bits) => v >= 0 && v < 2 ** bits;

/** Defaults of a clean remote: nothing assigned. */
export function defaults() {
  const none = { assigned: false, protocol: IRP.NEC, address: 0, command: 0 };
  return { a: { ...none }, b: { ...none } };
}

/** The firmware checks (settings_parse) plus form input: null if valid, else { key, params } of i18n.js. */
export function validate(s) {
  for (const k of ['a', 'b']) {
    const c = s[k], params = { button: k.toUpperCase() };
    const p = protocolInfo(c.protocol);
    if (!p) return { key: 'errProtocol', params }; // the firmware checks it even for an unassigned button
    if (!c.assigned) continue;
    if (!Number.isInteger(c.address) || !Number.isInteger(c.command)) return { key: 'errHex', params };
    if (!fits(c.address, p.addressBits)) return { key: 'errAddressBits', params: { ...params, bits: p.addressBits, protocol: p.name } };
    if (!fits(c.command, p.commandBits)) return { key: 'errCommandBits', params: { ...params, bits: p.commandBits, protocol: p.name } };
  }
  return null;
}

function encodeButton(c, out, off) {
  out[off] = (c.assigned ? 1 : 0) | ((c.protocol & 15) << 1);
  const v = new DataView(out.buffer, out.byteOffset);
  v.setUint32(off + 1, (Number.isInteger(c.address) ? c.address : 0) >>> 0, true); // empty field of an unassigned button: 0
  v.setUint16(off + 5, (Number.isInteger(c.command) ? c.command : 0) & 0xffff, true);
}

export function encodeBlock(s) {
  const out = new Uint8Array(BLOCK_LEN);
  out[0] = VERSION;
  encodeButton(s.a, out, 1);
  encodeButton(s.b, out, 1 + BUTTON_LEN);
  return out;
}

function decodeButton(b, off) {
  const v = new DataView(b.buffer, b.byteOffset);
  if (b[off] & 0xe0 || !protocolInfo((b[off] >> 1) & 15)) throw new Error('errBlockProtocol');
  return {
    assigned: (b[off] & 1) !== 0,
    protocol: (b[off] >> 1) & 15,
    address: v.getUint32(off + 1, true),
    command: v.getUint16(off + 5, true),
  };
}

/** Decodes a block read from the remote; throws Error(i18n key) on a block this page does not understand. */
export function decodeBlock(bytes) {
  const b = bytes instanceof DataView ? new Uint8Array(bytes.buffer, bytes.byteOffset, bytes.byteLength) : bytes;
  if (b.length !== BLOCK_LEN) throw new Error('errBlockLength');
  if (b[0] !== VERSION) throw new Error('errBlockVersion');
  return { a: decodeButton(b, 1), b: decodeButton(b, 1 + BUTTON_LEN) };
}

/** true if the remote's firmware ("0.4.0") understands block v2. */
export function firmwareOk(version) {
  const v = String(version).split('.').map(Number);
  for (let i = 0; i < 3; i++) if ((v[i] ?? 0) !== MIN_FIRMWARE[i]) return (v[i] ?? 0) > MIN_FIRMWARE[i];
  return true;
}

export function decodeStatus(bytes) {
  const b = bytes instanceof DataView ? new Uint8Array(bytes.buffer, bytes.byteOffset, bytes.byteLength) : bytes;
  if (b.length < 6) throw new Error('errStatusLength');
  return { proto: b[0], firmware: `${b[1]}.${b[2]}.${b[3]}`, batteryV: (b[4] | (b[5] << 8)) / 1000 };
}

/** `test` payload: button (0 = A, 1 = B) + the block from the form, so an unsaved code can be checked. */
export function testPayload(button, s) {
  const out = new Uint8Array(1 + BLOCK_LEN);
  out[0] = button;
  out.set(encodeBlock(s), 1);
  return out;
}

export const hex = (bytes) => Array.from(bytes, (x) => x.toString(16).padStart(2, '0').toUpperCase()).join(' ');

/** Parses "0x32", "32", "0x00200280" as hex (up to 8 digits); returns NaN for anything else. */
export function parseHex(text) {
  const t = String(text).trim().replace(/^0x/i, '');
  return /^[0-9a-f]{1,8}$/i.test(t) ? parseInt(t, 16) : NaN;
}

/**
 * Session timers (spec "Пинг со страницы", "Предупреждение о долгой сессии"):
 * ping every 30 s; 9 min after connect (or after "Продолжить") ask; no answer within 60 s -> disconnect.
 * tick(now) returns 'ping' | 'warn' | 'disconnect' | null; the page acts on it.
 */
export const TIMERS = { pingMs: 30_000, warnAfterMs: 9 * 60_000, answerMs: 60_000 };

export class Session {
  constructor(timers = TIMERS) {
    this.t = timers;
    this.active = false;
  }
  start(now) {
    this.active = true;
    this.lastPing = now;
    this.periodStart = now;
    this.warnedAt = null;
  }
  continue(now) {
    this.periodStart = now;
    this.warnedAt = null;
  }
  stop() {
    this.active = false;
  }
  tick(now) {
    if (!this.active) return null;
    if (this.warnedAt !== null) {
      if (now - this.warnedAt >= this.t.answerMs) {
        this.active = false;
        return 'disconnect';
      }
    } else if (now - this.periodStart >= this.t.warnAfterMs) {
      this.warnedAt = now;
      return 'warn';
    }
    if (now - this.lastPing >= this.t.pingMs) {
      this.lastPing = now;
      return 'ping';
    }
    return null;
  }
}
