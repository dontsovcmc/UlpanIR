// Host tests of the page logic: block v2 (docs/ble_protocol.md), protocols (docs/ir_protocols.md), i18n, session timers.
import { test } from 'node:test';
import assert from 'node:assert/strict';
import {
  UUID, DEVICE_REJECTED, defaults, validate, encodeBlock, decodeBlock, decodeStatus, testPayload, hex, parseHex,
  Session, IRP, PROTOCOLS, protocolInfo, firmwareOk, BLOCK_LEN,
} from '../protocol.js';
import { STRINGS, LANGS, DEFAULT_LANG, t } from '../i18n.js';
import { DEVICES, findPreset } from '../devices.js';

// Same bytes as firmware/test/test_settings.c: A = NEC 0x32/0x02, B = NEC 0x32/0x03.
const EXAMPLE = [0x02, 0x01, 0x32, 0, 0, 0, 0x02, 0x00, 0x01, 0x32, 0, 0, 0, 0x03, 0x00];
// Panasonic TV power as in Flipper-IRDB: Kaseikyo (11), address 80 02 20 00, command D0 03; B not assigned.
const PANASONIC = [0x02, 0x17, 0x80, 0x02, 0x20, 0x00, 0xd0, 0x03, 0, 0, 0, 0, 0, 0, 0];
const exampleSettings = () => ({
  a: { assigned: true, protocol: IRP.NEC, address: 0x32, command: 0x02 },
  b: { assigned: true, protocol: IRP.NEC, address: 0x32, command: 0x03 },
});

test('UUIDs match docs/ble_protocol.md', () => {
  assert.equal(UUID.service, 'd5e80001-b2f6-4b31-98c6-7923e11860fc');
  assert.equal(UUID.test, 'd5e80005-b2f6-4b31-98c6-7923e11860fc');
});

test('block v2: documented examples, both ways', () => {
  assert.equal(BLOCK_LEN, 15);
  assert.deepEqual([...encodeBlock(exampleSettings())], EXAMPLE);
  assert.deepEqual(decodeBlock(Uint8Array.from(EXAMPLE)), exampleSettings());
  const pan = decodeBlock(Uint8Array.from(PANASONIC));
  assert.deepEqual(pan.a, { assigned: true, protocol: IRP.KASEIKYO, address: 0x00200280, command: 0x03d0 });
  assert.equal(pan.b.assigned, false);
  assert.deepEqual([...encodeBlock(pan)], PANASONIC);
});

test('decode: DataView from Web Bluetooth', () => {
  const dv = new DataView(Uint8Array.from([0xee, ...PANASONIC]).buffer, 1, BLOCK_LEN);
  assert.equal(decodeBlock(dv).a.address, 0x00200280);
});

test('decode: wrong version, length or protocol is rejected', () => {
  assert.throws(() => decodeBlock(Uint8Array.from([0x01, 1, 0x32, 0, 2, 1, 0x32, 0, 3, 3, 0])), /errBlockLength/);
  assert.throws(() => decodeBlock(Uint8Array.from([0x01, ...EXAMPLE.slice(1)])), /errBlockVersion/);
  const b = Uint8Array.from(EXAMPLE);
  b[1] = 0x1d; // protocol 14
  assert.throws(() => decodeBlock(b), /errBlockProtocol/);
});

test('protocols: the same table as the firmware (docs/ir_protocols.md)', () => {
  assert.equal(PROTOCOLS.length, 14);
  assert.deepEqual(PROTOCOLS.map((p) => p.id), [...Array(14).keys()]);
  const k = protocolInfo(IRP.KASEIKYO);
  assert.deepEqual([k.name, k.carrierHz, k.addressBits, k.commandBits, k.hold, k.periodMs, k.minFrames],
    ['Kaseikyo', 36700, 26, 10, 'fullFrame', 130, 1]);
  assert.equal(protocolInfo(IRP.SIRC).minFrames, 3);
  assert.equal(protocolInfo(IRP.RCA).periodMs, 100); // no published period: default
  assert.equal(protocolInfo(14), null);
});

test('validate: field width by protocol', () => {
  const s = exampleSettings();
  assert.equal(validate(s), null);
  s.a.address = 0x100;
  assert.equal(validate(s).key, 'errAddressBits');
  s.a.protocol = IRP.NECEXT;
  assert.equal(validate(s), null);
  s.a.command = 0x10000;
  assert.equal(validate(s).key, 'errCommandBits');
  s.a = { assigned: true, protocol: IRP.KASEIKYO, address: 0x03ffffff, command: 0x3ff };
  assert.equal(validate(s), null);
  s.a.address = 0x04000000;
  assert.equal(validate(s).params.bits, 26);
  s.a = { assigned: true, protocol: IRP.NEC, address: NaN, command: 1 };
  assert.equal(validate(s).key, 'errHex');
});

test('validate: unassigned button — fields not checked, protocol is', () => {
  const s = exampleSettings();
  s.b = { assigned: false, protocol: IRP.NEC, address: NaN, command: NaN };
  assert.equal(validate(s), null);
  assert.equal(encodeBlock(s)[8], 0x00);
  s.b.protocol = 14;
  assert.equal(validate(s).key, 'errProtocol');
});

test('device: one rejection code', () => {
  assert.equal(DEVICE_REJECTED, 0x80);
});

test('i18n: English by default, Russian available', () => {
  assert.equal(DEFAULT_LANG, 'en');
  assert.deepEqual(Object.keys(LANGS), ['en', 'ru']);
  assert.equal(t('en', 'connect'), 'Connect');
  assert.equal(t('ru', 'connect'), 'Подключить');
});

test('i18n: every language has every key with the same placeholders', () => {
  const ph = (s) => [...s.matchAll(/\{(\w+)\}/g)].map((m) => m[1]).sort().join(',');
  const en = STRINGS.en;
  for (const lang of Object.keys(LANGS)) {
    assert.deepEqual(Object.keys(STRINGS[lang]).sort(), Object.keys(en).sort(), lang);
    for (const k of Object.keys(en)) assert.equal(ph(STRINGS[lang][k]), ph(en[k]), `${lang}.${k}`);
  }
});

test('i18n: placeholders, fallback to English', () => {
  assert.equal(t('en', 'codeSent', { button: 'B' }), 'Code B sent');
  assert.equal(t('ru', 'errHex', { button: 'A' }).startsWith('Кнопка A:'), true);
  assert.equal(t('de', 'connect'), 'Connect');
  assert.equal(t('en', 'noSuchKey'), 'noSuchKey');
});

test('i18n: every key used by validate exists', () => {
  for (const k of ['errHex', 'errProtocol', 'errAddressBits', 'errCommandBits', 'errBlockLength', 'errBlockVersion',
    'errBlockProtocol', 'errFirmwareOld', 'errStatusLength', 'protocolInfo']) assert.ok(k in STRINGS.en, k);
  for (const p of PROTOCOLS) assert.ok(`hold_${p.hold}` in STRINGS.en, p.hold);
});

test('status: version and battery volts; firmware below 0.4.0 cannot take block v2', () => {
  assert.deepEqual(decodeStatus(Uint8Array.from([1, 0, 4, 0, 0x39, 0x0b])), {
    proto: 1, firmware: '0.4.0', batteryV: 2.873,
  });
  assert.equal(firmwareOk('0.4.0'), true);
  assert.equal(firmwareOk('0.10.0'), true);
  assert.equal(firmwareOk('1.0.0'), true);
  assert.equal(firmwareOk('0.3.0'), false);
  assert.equal(firmwareOk('0.2.9'), false);
});

test('test payload: button + unsaved block', () => {
  const p = testPayload(1, exampleSettings());
  assert.equal(p.length, 16);
  assert.equal(p[0], 1);
  assert.deepEqual([...p.slice(1)], EXAMPLE);
});

test('parseHex: up to 8 digits', () => {
  assert.equal(parseHex('0x32'), 0x32);
  assert.equal(parseHex('32'), 0x32);
  assert.equal(parseHex(' 0X00200280 '), 0x00200280);
  assert.ok(Number.isNaN(parseHex('0x123456789')));
  assert.ok(Number.isNaN(parseHex('')));
  assert.ok(Number.isNaN(parseHex('xyz')));
  assert.equal(hex([0x02, 0xab]), '02 AB');
});

function run(session, from, to, log) {
  for (let t = from; t <= to; t += 1000) {
    const a = session.tick(t);
    if (a) log.push([a, t]);
  }
}

test('session: ping every 30 s, user idle 5 min keeps the connection', () => {
  const s = new Session();
  const log = [];
  s.start(0);
  run(s, 0, 5 * 60_000, log);
  assert.equal(log.filter(([a]) => a === 'ping').length, 10);
  assert.ok(!log.some(([a]) => a === 'disconnect'));
});

test('session: warning after 9 min, "Продолжить" restarts the 9 min', () => {
  const s = new Session();
  const log = [];
  s.start(0);
  run(s, 0, 9 * 60_000, log);
  assert.deepEqual(log.filter(([a]) => a === 'warn'), [['warn', 9 * 60_000]]);
  s.continue(9 * 60_000 + 5000);
  const log2 = [];
  run(s, 9 * 60_000 + 6000, 18 * 60_000 + 4000, log2);
  assert.ok(!log2.some(([a]) => a === 'warn' || a === 'disconnect'));
  run(s, 18 * 60_000 + 5000, 18 * 60_000 + 5000, log2);
  assert.deepEqual(log2.at(-1), ['warn', 18 * 60_000 + 5000]);
});

test('session: no answer for 60 s -> disconnect, then nothing more', () => {
  const s = new Session();
  const log = [];
  s.start(0);
  run(s, 0, 11 * 60_000, log);
  const warn = log.find(([a]) => a === 'warn')[1];
  const disc = log.find(([a]) => a === 'disconnect')[1];
  assert.equal(disc - warn, 60_000);
  assert.ok(!log.some(([, t]) => t > disc)); // no ping after disconnect
});

test('session: ping continues while the warning is shown', () => {
  const s = new Session();
  const log = [];
  s.start(0);
  run(s, 0, 10 * 60_000, log);
  const warn = log.find(([a]) => a === 'warn')[1];
  assert.ok(log.some(([a, t]) => a === 'ping' && t > warn));
});

test('session: accelerated timers (debug parameter)', () => {
  const s = new Session({ pingMs: 3000, warnAfterMs: 9000, answerMs: 6000 });
  const log = [];
  s.start(0);
  run(s, 0, 20_000, log);
  assert.deepEqual(log.filter(([a]) => a !== 'ping'), [['warn', 9000], ['disconnect', 15000]]);
});

test('device list: presets are found again by protocol, address and command', () => {
  const tv = DEVICES.tv.brands.panasonic.models.tzz00000009a.buttons.powerToggle;
  assert.deepEqual(tv, { protocol: IRP.KASEIKYO, address: 0x00200280, command: 0x03d0 });
  assert.deepEqual(findPreset({ assigned: true, ...tv }), { type: 'tv', brand: 'panasonic', model: 'tzz00000009a', action: 'powerToggle' });
  assert.equal(findPreset({ assigned: true, protocol: IRP.NECEXT, address: tv.address, command: tv.command }), null);
  assert.equal(findPreset({ assigned: true, protocol: IRP.NEC, address: 0x32, command: 0x02 }).action, 'power');
  assert.equal(findPreset({ assigned: false, protocol: IRP.NEC, address: 0x32, command: 0x02 }), null);
  for (const t of Object.values(DEVICES)) for (const b of Object.values(t.brands)) for (const m of Object.values(b.models))
    for (const c of Object.values(m.buttons))
      assert.equal(validate({ a: { assigned: true, protocol: IRP.NEC, ...c }, b: defaults().b }), null);
});
