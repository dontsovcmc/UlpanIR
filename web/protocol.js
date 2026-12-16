// UlpanIR BLE configuration protocol, settings block v3 (docs/ble_protocol.md, docs/ir_protocols.md): pure logic, no DOM, no Bluetooth.
// Used by index.html and tested with `node --test web/test`.

const uuid = (n) => `d5e8000${n}-b2f6-4b31-98c6-7923e11860fc`;
export const UUID = {
  service: uuid(1),
  config: uuid(2),
  status: uuid(3),
  ping: uuid(4),
  test: uuid(5),
  ota: uuid(6), // firmware update, firmware 0.5.0 and later
  button: uuid(7), // notify: a press on the remote in the config mode, firmware 0.6.0 and later
};

// ping payloads: KEEP extends the config mode by 60 s, OFF ends it (the page's "Disconnect"; firmware 0.5.1 and later,
// older firmware takes it as a ping).
export const PING = { KEEP: 0, OFF: 1 };

export const BLOCK_LEN = 18;
export const VERSION = 3; // firmware 0.6.0 and later; v2 (0.4.0-0.5.x) has no modes: the page asks to update
const BUTTON_LEN = 7; // flags u8, address u32, command u16
const OFF_A = 4, OFF_B = OFF_A + BUTTON_LEN; // after version, mode, key A, key B

/** Mode of the whole remote: IR codes, or keys over Bluetooth (openspec add-ble-hid-modes). */
export const MODE = { IR: 0, BLE: 1 };

/** Keys of the Bluetooth mode: the same numbers and reports as firmware/src/hid_keys.c. name: i18n.js key suffix. */
export const KEYS = { NEXT: 0, PREV: 1, SHUTTER: 2, PAGE_UP: 3, PAGE_DOWN: 4, VIDEO: 5, ENTER: 6, NONE: 7 };
// minFw: older firmware refuses the key ("unknown key"), the page does not offer it to such a remote
export const KEY_LIST = [
  { id: KEYS.NEXT, name: 'Next', report: 'keyboard' },    // right arrow
  { id: KEYS.PREV, name: 'Prev', report: 'keyboard' },    // left arrow
  { id: KEYS.SHUTTER, name: 'Shutter', report: 'consumer' }, // volume up: phone cameras shoot
  { id: KEYS.PAGE_UP, name: 'PageUp', report: 'keyboard', minFw: '0.7.0' },
  { id: KEYS.PAGE_DOWN, name: 'PageDown', report: 'keyboard', minFw: '0.7.0' },
  // volume down held while the button is down: the iPhone camera records video, stops on release
  { id: KEYS.VIDEO, name: 'Video', report: 'consumer', minFw: '0.7.0' },
  { id: KEYS.ENTER, name: 'Enter', report: 'keyboard', minFw: '0.7.0' },
  { id: KEYS.NONE, name: 'None', report: 'none', minFw: '0.7.0' }, // the button sends nothing
];
export const keyInfo = (id) => KEY_LIST.find((k) => k.id === id) ?? null;
/** The keys a remote with this firmware takes; all of them without a remote (the preview). */
export const keysFor = (firmware) =>
  KEY_LIST.filter((k) => !firmware || !k.minFw || compareVersions(firmware, k.minFw) >= 0);

/** What the remote presents itself as: 'keyboard' with any arrow, 'remote' with shutters only (hid_kind in the
 * firmware). A change of it makes the remote forget its pairing (docs/ble_protocol.md). */
export function hidKind(keyA, keyB) {
  return [keyA, keyB].some((k) => keyInfo(k)?.report === 'keyboard') ? 'keyboard' : 'remote';
}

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

/** Defaults of a clean remote: IR mode, no codes; keys A = next slide, B = previous slide. */
export function defaults() {
  const none = { assigned: false, protocol: IRP.NEC, address: 0, command: 0 };
  return { mode: MODE.IR, a: { ...none, key: KEYS.NEXT }, b: { ...none, key: KEYS.PREV } };
}

/** The firmware checks (settings_parse) plus form input: null if valid, else { key, params } of i18n.js. */
export function validate(s) {
  if (!Object.values(MODE).includes(s.mode)) return { key: 'errMode', params: {} };
  for (const k of ['a', 'b']) {
    const c = s[k], params = { button: k.toUpperCase() };
    if (!keyInfo(c.key)) return { key: 'errKey', params };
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
  out[1] = s.mode;
  out[2] = s.a.key;
  out[3] = s.b.key;
  encodeButton(s.a, out, OFF_A);
  encodeButton(s.b, out, OFF_B);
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

/** Decodes a block read from the remote; throws Error(i18n key) on a block this page does not understand.
 * 'errOldFirmware': an older block (v2, firmware before 0.6.0) — the page offers the update instead of the buttons. */
export function decodeBlock(bytes) {
  const b = bytes instanceof DataView ? new Uint8Array(bytes.buffer, bytes.byteOffset, bytes.byteLength) : bytes;
  if (b.length > 0 && b[0] < VERSION) throw new Error('errOldFirmware');
  if (b.length !== BLOCK_LEN) throw new Error('errBlockLength');
  if (b[0] !== VERSION) throw new Error('errBlockVersion');
  if (!Object.values(MODE).includes(b[1]) || !keyInfo(b[2]) || !keyInfo(b[3])) throw new Error('errBlockMode');
  return { mode: b[1], a: { ...decodeButton(b, OFF_A), key: b[2] }, b: { ...decodeButton(b, OFF_B), key: b[3] } };
}

/** activeSlot: 0 (A) or 1 (B) from firmware 0.5.0; null for older firmware (6 bytes, no update over the air). */
export function decodeStatus(bytes) {
  const b = bytes instanceof DataView ? new Uint8Array(bytes.buffer, bytes.byteOffset, bytes.byteLength) : bytes;
  if (b.length < 6) throw new Error('errStatusLength');
  return {
    proto: b[0], firmware: `${b[1]}.${b[2]}.${b[3]}`, batteryV: (b[4] | (b[5] << 8)) / 1000,
    activeSlot: b.length >= 7 && b[6] <= 1 ? b[6] : null,
  };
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

// ---- firmware update (docs/ble_protocol.md, `ota`; openspec/changes/archive/2026-12-16-add-web-fw-update) ----

export const OTA = {
  begin: 0x01, data: 0x02, end: 0x03,
  chunk: 236,           // 3 + 5 + 236 = 244 bytes fit ATT MTU 247; a multiple of 4 as the remote wants
  chunkSmall: 12,       // fallback when the first big chunk is refused (MTU stayed 23): 3 + 5 + 12 <= 23, slow
  slotSize: 208 * 1024, // firmware/src/slot.h
  minBatteryMv: 2700,   // owner's decision 15.12.2026: no update below 2.7 V
  answerMs: 10_000,     // one write of the update: the remote answers in milliseconds (a 4 KB erase included);
                        // a remote that keeps silent must not leave the page hanging on "Downloading" (16.12.2026)
};
export const SLOT_NAMES = ['A', 'B'];

/** -1, 0, 1 for versions "major.minor.patch". */
export function compareVersions(a, b) {
  const pa = String(a).split('.').map(Number), pb = String(b).split('.').map(Number);
  for (let i = 0; i < 3; i++) {
    const d = (pa[i] || 0) - (pb[i] || 0);
    if (d) return d < 0 ? -1 : 1;
  }
  return 0;
}

const isSha = (x) => typeof x === 'string' && /^[0-9a-f]{64}$/.test(x);

/** Checks fw/latest.json (firmware/tools/release.py); throws Error('errLatest') if it is not usable. */
export function parseLatest(json) {
  const ok = json && /^\d+\.\d+\.\d+$/.test(json.version) && json.slots &&
    SLOT_NAMES.every((n) => {
      const e = json.slots[n];
      return e && typeof e.file === 'string' && /^[\w.-]+$/.test(e.file) && Number.isInteger(e.size) &&
        e.size > 0 && e.size <= OTA.slotSize && isSha(e.sha256);
    });
  if (!ok) throw new Error('errLatest');
  return { version: json.version, notes: typeof json.notes === 'string' ? json.notes : '', slots: json.slots };
}

/**
 * What the update block shows. state: 'noRelease' (latest.json not loaded), 'noOta' (firmware before 0.5.0),
 * 'upToDate', 'lowBattery', 'available'. For 'available' (and 'lowBattery'): the slot to write — the one the
 * remote does not run from — and its image from latest.json.
 */
export function updatePlan(status, latest) {
  if (!latest) return { state: 'noRelease' };
  if (!status || status.activeSlot === null || status.activeSlot === undefined) return { state: 'noOta' };
  if (compareVersions(latest.version, status.firmware) <= 0) return { state: 'upToDate' };
  const slot = status.activeSlot === 0 ? 1 : 0, name = SLOT_NAMES[slot];
  const plan = { slot, slotName: name, ...latest.slots[name] };
  plan.state = Math.round(status.batteryV * 1000) < OTA.minBatteryMv ? 'lowBattery' : 'available';
  return plan;
}

/** The promise, or a TimeoutError after ms (errorReason → 'whyTimeout'). The operation itself is not cancelled. */
export function withTimeout(promise, ms) {
  let timer;
  const late = new Promise((_, reject) => {
    timer = setTimeout(() => reject(Object.assign(new Error('timed out'), { name: 'TimeoutError' })), ms);
  });
  return Promise.race([promise, late]).finally(() => clearTimeout(timer));
}

export function hexToBytes(h) {
  const out = new Uint8Array(h.length / 2);
  for (let i = 0; i < out.length; i++) out[i] = parseInt(h.substr(2 * i, 2), 16);
  return out;
}

/** SHA-256 of an image as lowercase hex (Web Crypto: browsers on HTTPS/localhost, Node 18+). */
export async function sha256Hex(bytes) {
  const d = new Uint8Array(await crypto.subtle.digest('SHA-256', bytes));
  return Array.from(d, (x) => x.toString(16).padStart(2, '0')).join('');
}

const le32 = (out, off, v) => { out[off] = v & 0xff; out[off + 1] = (v >>> 8) & 0xff; out[off + 2] = (v >>> 16) & 0xff; out[off + 3] = (v >>> 24) & 0xff; };

export function otaBegin(slot, size, sha256) {
  const out = new Uint8Array(38);
  out[0] = OTA.begin;
  out[1] = slot;
  le32(out, 2, size);
  out.set(typeof sha256 === 'string' ? hexToBytes(sha256) : sha256, 6);
  return out;
}

/** `data` commands for the whole image: { offset, payload } in order. */
export function* otaChunks(image, chunk = OTA.chunk) {
  for (let off = 0; off < image.length; off += chunk) {
    const part = image.subarray(off, Math.min(off + chunk, image.length));
    const payload = new Uint8Array(5 + part.length);
    payload[0] = OTA.data;
    le32(payload, 1, off);
    payload.set(part, 5);
    yield { offset: off, payload };
  }
}

export const otaEnd = () => Uint8Array.of(OTA.end);

// ---- Errors for people: a browser or Bluetooth exception → i18n key with the cause and what to do. The technical text
// goes only to the console.
export function errorReason(e) {
  const name = e?.name ?? '', msg = String(e?.message ?? e ?? '');
  if (/adapter|Bluetooth is (not available|disabled|off)|Bluetooth.*unavailable/i.test(msg)) return 'whyNoAdapter';
  if (name === 'NotAllowedError' || name === 'SecurityError') return 'whyDenied';
  if (name === 'NetworkError' || /disconnected|connection (was )?(lost|closed)|Connection attempt failed|out of range|no longer/i.test(msg))
    return 'whyLost';
  if (name === 'NotFoundError' || /No (Services|Characteristics) matching/i.test(msg)) return 'whyNotRemote';
  if (/already in progress/i.test(msg)) return 'whyBusy';
  if (name === 'TimeoutError' || /timed? ?out/i.test(msg)) return 'whyTimeout';
  if ((name === 'TypeError' && /fetch|network/i.test(msg)) || /^HTTP \d+/.test(msg)) return 'whyDownload';
  if (name === 'NotSupportedError' || name === 'InvalidModificationError' || /GATT (operation|Error)|not permitted/i.test(msg))
    return 'whyRefused';
  return 'whyUnknown';
}
