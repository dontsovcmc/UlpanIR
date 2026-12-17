// Host tests of the page logic: block v3 (docs/ble_protocol.md), protocols (docs/ir_protocols.md), i18n, session timers.
import { test } from 'node:test';
import assert from 'node:assert/strict';
import {
  UUID, DEVICE_REJECTED, defaults, validate, encodeBlock, decodeBlock, decodeStatus, testPayload, hex, parseHex,
  Session, IRP, PROTOCOLS, protocolInfo, BLOCK_LEN, MODE, KEYS, KEY_LIST, hidKind, keysFor,
  OTA, PING, compareVersions, parseLatest, updatePlan, otaBegin, otaChunks, otaEnd, sha256Hex, hexToBytes, errorReason, withTimeout,
} from '../protocol.js';
import { STRINGS, LANGS, DEFAULT_LANG, FLAGS, dirOf, t, readmeUrl, REPO_URL } from '../i18n.js';
import { readFileSync } from 'node:fs';
import { DEVICES, findPreset, finderVariants, byName } from '../devices.js';

// Same bytes as firmware/test/test_settings.c and docs/ble_protocol.md: IR mode, keys next/previous,
// A = NEC 0x32/0x02, B = NEC 0x32/0x03.
const EXAMPLE = [0x03, 0x00, 0x00, 0x01, 0x01, 0x32, 0, 0, 0, 0x02, 0x00, 0x01, 0x32, 0, 0, 0, 0x03, 0x00];
// Bluetooth mode, A and B = shutter, the IR codes kept.
const SELFIE = [0x03, 0x01, 0x02, 0x02, 0x01, 0x32, 0, 0, 0, 0x02, 0x00, 0x01, 0x32, 0, 0, 0, 0x03, 0x00];
// Panasonic TV power as in Flipper-IRDB: Kaseikyo (11), address 80 02 20 00, command D0 03; B not assigned.
const PANASONIC = [0x03, 0x00, 0x00, 0x01, 0x17, 0x80, 0x02, 0x20, 0x00, 0xd0, 0x03, 0, 0, 0, 0, 0, 0, 0];
const exampleSettings = () => ({
  mode: MODE.IR,
  a: { assigned: true, protocol: IRP.NEC, address: 0x32, command: 0x02, key: KEYS.NEXT },
  b: { assigned: true, protocol: IRP.NEC, address: 0x32, command: 0x03, key: KEYS.PREV },
});

test('UUIDs match docs/ble_protocol.md', () => {
  assert.equal(UUID.service, 'd5e80001-b2f6-4b31-98c6-7923e11860fc');
  assert.equal(UUID.test, 'd5e80005-b2f6-4b31-98c6-7923e11860fc');
});

test('ping payloads match docs/ble_protocol.md and firmware/src/proto.h', () => {
  assert.deepEqual(PING, { KEEP: 0, OFF: 1 });
});

test('block v3: documented examples, both ways', () => {
  assert.equal(BLOCK_LEN, 18);
  assert.deepEqual([...encodeBlock(exampleSettings())], EXAMPLE);
  assert.deepEqual(decodeBlock(Uint8Array.from(EXAMPLE)), exampleSettings());
  const selfie = { ...exampleSettings(), mode: MODE.BLE };
  selfie.a.key = selfie.b.key = KEYS.SHUTTER;
  assert.deepEqual([...encodeBlock(selfie)], SELFIE);
  assert.deepEqual(decodeBlock(Uint8Array.from(SELFIE)), selfie);
  const pan = decodeBlock(Uint8Array.from(PANASONIC));
  assert.deepEqual(pan.a, { assigned: true, protocol: IRP.KASEIKYO, address: 0x00200280, command: 0x03d0, key: KEYS.NEXT });
  assert.equal(pan.b.assigned, false);
  assert.deepEqual([...encodeBlock(pan)], PANASONIC);
});

test('decode: DataView from Web Bluetooth', () => {
  const dv = new DataView(Uint8Array.from([0xee, ...PANASONIC]).buffer, 1, BLOCK_LEN);
  assert.equal(decodeBlock(dv).a.address, 0x00200280);
});

test('decode: wrong version, length, mode, key or protocol is rejected', () => {
  // firmware 0.4.0-0.5.x answers a 15-byte block v2: the page offers the update (spec "Страница и пульт со старой прошивкой")
  assert.throws(() => decodeBlock(Uint8Array.from([0x02, 0x01, 0x32, 0, 0, 0, 0x02, 0, 0x01, 0x32, 0, 0, 0, 0x03, 0])), /errOldFirmware/);
  assert.throws(() => decodeBlock(Uint8Array.from([0x03, ...EXAMPLE.slice(1, 15)])), /errBlockLength/);
  assert.throws(() => decodeBlock(Uint8Array.from([0x04, ...EXAMPLE.slice(1)])), /errBlockVersion/);
  for (const [at, v] of [[1, 2], [2, 8], [3, 9]]) { // key 8: not defined (7 = not used, fw 0.7.0)
    const b = Uint8Array.from(EXAMPLE);
    b[at] = v;
    assert.throws(() => decodeBlock(b), /errBlockMode/);
  }
  const b = Uint8Array.from(EXAMPLE);
  b[4] = 0x1d; // protocol 14
  assert.throws(() => decodeBlock(b), /errBlockProtocol/);
});

test('keys: the same table as firmware/src/hid_keys.c', () => {
  assert.deepEqual(KEYS, { NEXT: 0, PREV: 1, SHUTTER: 2, PAGE_UP: 3, PAGE_DOWN: 4, VIDEO: 5, ENTER: 6, NONE: 7 });
  assert.deepEqual(KEY_LIST.map((k) => [k.id, k.report]),
    [[0, 'keyboard'], [1, 'keyboard'], [2, 'consumer'], [3, 'keyboard'], [4, 'keyboard'], [5, 'consumer'], [6, 'keyboard'], [7, 'none']]);
  for (const k of KEY_LIST) for (const p of ['key', 'keyShort']) assert.ok(`${p}${k.name}` in STRINGS.en, p + k.name);
  // the key in brackets after the action; "not used" presses nothing
  for (const k of KEY_LIST) assert.equal(`keyCap${k.name}` in STRINGS.en, k.report !== 'none', 'keyCap' + k.name);
});

test('keysFor: Page Up/Down and the video only for firmware 0.7.0 and later', () => {
  const ids = (fw) => keysFor(fw).map((k) => k.id);
  assert.deepEqual(ids('0.6.1'), [0, 1, 2]); // older firmware refuses keys 3-5 ("unknown key")
  assert.deepEqual(ids('0.7.0'), [0, 1, 2, 3, 4, 5, 6, 7]);
  assert.deepEqual(ids('1.0.0'), [0, 1, 2, 3, 4, 5, 6, 7]);
  assert.deepEqual(ids(undefined), [0, 1, 2, 3, 4, 5, 6, 7]); // the preview without a remote shows everything
});

test('hidKind: keyboard with any arrow, remote with shutters only (as hid_kind in test_hid_keys.c)', () => {
  assert.equal(hidKind(KEYS.NEXT, KEYS.PREV), 'keyboard');
  assert.equal(hidKind(KEYS.PREV, KEYS.NEXT), 'keyboard');
  assert.equal(hidKind(KEYS.NEXT, KEYS.SHUTTER), 'keyboard');
  assert.equal(hidKind(KEYS.SHUTTER, KEYS.PREV), 'keyboard');
  assert.equal(hidKind(KEYS.SHUTTER, KEYS.SHUTTER), 'remote');
  assert.equal(hidKind(KEYS.VIDEO, KEYS.SHUTTER), 'remote');
  assert.equal(hidKind(KEYS.PAGE_UP, KEYS.VIDEO), 'keyboard');
  assert.equal(hidKind(KEYS.SHUTTER, KEYS.PAGE_DOWN), 'keyboard');
  assert.equal(hidKind(KEYS.NONE, KEYS.NONE), 'remote');
  assert.equal(hidKind(KEYS.NONE, KEYS.VIDEO), 'remote');
  assert.equal(hidKind(KEYS.NEXT, KEYS.NONE), 'keyboard');
  assert.equal(hidKind(KEYS.ENTER, KEYS.SHUTTER), 'keyboard');
});

test('defaults: IR mode, nothing assigned, keys next and previous', () => {
  const d = defaults();
  assert.equal(d.mode, MODE.IR);
  assert.deepEqual([d.a.assigned, d.b.assigned, d.a.key, d.b.key], [false, false, KEYS.NEXT, KEYS.PREV]);
  assert.equal(validate(d), null);
});

test('validate: mode and keys', () => {
  const s = exampleSettings();
  s.mode = 2;
  assert.equal(validate(s).key, 'errMode');
  s.mode = MODE.BLE;
  s.b.key = 8; // not defined (7 = not used)
  assert.deepEqual(validate(s), { key: 'errKey', params: { button: 'B' } });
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
  s.a = { assigned: true, protocol: IRP.KASEIKYO, address: 0x03ffffff, command: 0x3ff, key: KEYS.NEXT };
  assert.equal(validate(s), null);
  s.a.address = 0x04000000;
  assert.equal(validate(s).params.bits, 26);
  s.a = { assigned: true, protocol: IRP.NEC, address: NaN, command: 1, key: KEYS.NEXT };
  assert.equal(validate(s).key, 'errHex');
});

test('validate: unassigned button — fields not checked, protocol is', () => {
  const s = exampleSettings();
  s.b = { assigned: false, protocol: IRP.NEC, address: NaN, command: NaN, key: KEYS.PREV };
  assert.equal(validate(s), null);
  assert.equal(encodeBlock(s)[11], 0x00);
  s.b.protocol = 14;
  assert.equal(validate(s).key, 'errProtocol');
});

test('device: one rejection code', () => {
  assert.equal(DEVICE_REJECTED, 0x80);
});

test('i18n: English by default, Russian and Hebrew available', () => {
  assert.equal(DEFAULT_LANG, 'en');
  assert.deepEqual(Object.keys(LANGS), ['en', 'ru', 'he']);
  assert.equal(t('en', 'connect'), 'Connect');
  assert.equal(t('ru', 'connect'), 'Подключить');
  assert.equal(t('he', 'connect'), 'חיבור');
});

test('i18n: Hebrew is right to left, the others left to right', () => {
  assert.equal(dirOf('he'), 'rtl');
  assert.equal(dirOf('en'), 'ltr');
  assert.equal(dirOf('ru'), 'ltr');
});

test('i18n: right-to-left texts isolate their placeholders, the others do not', () => {
  const p = { name: 'UlpanIR_5E55', firmware: '0.7.1', volts: '2.95' };
  const he = t('he', 'deviceLine', p);
  for (const v of Object.values(p)) assert.ok(he.includes(`\u2068${v}\u2069`), v);
  assert.equal(t('en', 'deviceLine', p), 'UlpanIR_5E55 · firmware 0.7.1 · battery 2.95 V');
  assert.equal(/[\u2068\u2069]/.test(t('ru', 'deviceLine', p)), false);
});

test('i18n: a bare number is not isolated, so "%" stays next to it in Hebrew', () => {
  // an isolated 45 followed by "%" shows as «%45» right to left
  assert.ok(t('he', 'fwSending', { percent: 45 }).includes(' 45%.'));
  assert.ok(t('he', 'fwDownloading', { version: '0.7.1', percent: 45 }).includes('\u20680.7.1\u2069'));
});

test('i18n: Hebrew texts are translated', () => {
  // only key names, the mode name and file names stay in Latin letters
  const latinOnly = new Set(['modeBle', 'keyEnter', 'keyShortEnter', 'keyCapEnter', 'keyCapPageUp', 'keyCapPageDown']);
  for (const [k, en] of Object.entries(STRINGS.en)) {
    if (latinOnly.has(k) || !/[A-Za-z]{2}/.test(en.replace(/\{\w+\}/g, ''))) continue;
    assert.match(STRINGS.he[k], /[\u05D0-\u05EA]/, `he.${k}`);
  }
});

test('i18n: every language has a flag drawn as a picture, not an emoji', () => {
  assert.deepEqual(Object.keys(FLAGS), Object.keys(LANGS));
  for (const [lang, svg] of Object.entries(FLAGS)) {
    assert.ok(svg.startsWith('<svg'), lang);
    assert.equal(/[\u{1F1E6}-\u{1F1FF}]/u.test(svg), false, lang); // regional indicator letters: Windows shows "GB"
    assert.equal(/\sid=/.test(svg), false, lang); // the flag is drawn twice (button and list): no ids
  }
});

test('i18n: the GitHub link opens the README in the page language; every README links to all the others', () => {
  const file = (lang) => (lang === DEFAULT_LANG ? 'README.md' : `README.${lang}.md`);
  assert.equal(readmeUrl('en'), `${REPO_URL}#readme`);
  assert.equal(readmeUrl('he'), `${REPO_URL}/blob/main/README.he.md`);
  for (const lang of Object.keys(LANGS)) {
    const text = readFileSync(new URL(`../../${file(lang)}`, import.meta.url), 'utf8'); // throws if there is none
    for (const other of Object.keys(LANGS)) assert.ok(text.includes(`](${file(other)})`), `${file(lang)} -> ${file(other)}`);
  }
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
  assert.equal(t('en', 'connectFailed', { why: t('en', 'whyTimeout') }),
    'Could not connect. The remote did not answer in time: bring it closer and try again. If the light on the remote blinks, press «Connect» again. If it does not, hold both buttons for 4 seconds until it blinks, then press «Connect».');
  assert.equal(t('ru', 'errHex', { button: t('ru', 'buttonA') }).startsWith('Большая кнопка:'), true);
  assert.equal(t('de', 'connect'), 'Connect');
  assert.equal(t('en', 'noSuchKey'), 'noSuchKey');
});

test('i18n: every key used by validate exists', () => {
  for (const k of ['errHex', 'errProtocol', 'errAddressBits', 'errCommandBits', 'errBlockLength', 'errBlockVersion',
    'errBlockProtocol', 'errBlockMode', 'errOldFirmware', 'errMode', 'errKey', 'errStatusLength', 'protocolInfo']) assert.ok(k in STRINGS.en, k);
  for (const p of PROTOCOLS) assert.ok(`hold_${p.hold}` in STRINGS.en, p.hold);
});

test('status: version and battery volts', () => {
  assert.deepEqual(decodeStatus(Uint8Array.from([1, 0, 4, 0, 0x39, 0x0b])), {
    proto: 1, firmware: '0.4.0', batteryV: 2.873, activeSlot: null, // before 0.5.0: no slot, no update over the air
  });
  assert.equal(decodeStatus(Uint8Array.from([1, 0, 4, 0, 0x39, 0x0b, 1])).activeSlot, 1);
});

test('test payload: button + unsaved block', () => {
  const p = testPayload(1, exampleSettings());
  assert.equal(p.length, 19);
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

test('device list: a code shared by several models is shown under the model the user picked', () => {
  const p = findPreset({ assigned: true, protocol: IRP.NEC, address: 0x32, command: 0x81 });
  const twins = Object.entries(DEVICES.projector.brands.optoma.models)
    .filter(([, m]) => m.buttons.power?.command === 0x81 && m.buttons.power.address === 0x32).map(([id]) => id);
  assert.ok(twins.length >= 2, 'at least two Optoma models share Power 0x32/0x81');
  const other = twins.find((id) => id !== p.model);
  const prefer = { type: 'projector', brand: 'optoma', model: other };
  assert.deepEqual(findPreset({ assigned: true, protocol: IRP.NEC, address: 0x32, command: 0x81 }, prefer), { ...prefer, action: 'power' });
  // the preferred model does not have this code: the first model with it is shown
  assert.equal(findPreset({ assigned: true, protocol: IRP.KASEIKYO, address: 0x00200280, command: 0x0200 }, prefer).model, 'tzz00000009a');
});

test('device list: Optoma models are grouped by code set, each model in exactly one group, names alphabetical', () => {
  const groups = Object.values(DEVICES.projector.brands.optoma.models);
  const all = groups.flatMap((g) => g.models);
  assert.equal(new Set(all).size, all.length, 'no model in two groups');
  assert.ok(all.length >= 90 && groups.length < 20, `${all.length} models in ${groups.length} groups`);
  for (const g of groups) assert.deepEqual(g.models, [...g.models].sort(byName));
  const key = (b) => JSON.stringify(Object.entries(b).sort());
  assert.equal(new Set(groups.map((g) => key(g.buttons))).size, groups.length, 'every group has its own code set');
  assert.equal(Object.keys(DEVICES.projector.brands.optoma.models)[0], 'x341', 'the X341 group first (the default)');
});

test('model finder: one variant per probe code, models with the same code together, never a power-off code', () => {
  const v = finderVariants('projector');
  const key = (c) => `${c.protocol ?? IRP.NEC}/${c.address}/${c.command}`;
  assert.equal(new Set(v.map((x) => x.how + key(x.code))).size, v.length, 'every probe code is tried once');
  for (const x of v) {
    const models = DEVICES.projector.brands[x.brand].models;
    for (const id of x.models) {
      const b = models[id].buttons, probe = b.power ?? b.powerToggle ?? b.volUp ?? b.mute;
      assert.equal(key(probe), key(x.code), id);
      if (b.powerOff) assert.notEqual(key(b.powerOff), key(x.code), `${id}: power off is never a probe`);
    }
    if (x.blank) for (const id of x.models) assert.equal(key(models[id].buttons.blank), key(x.blank));
  }
  assert.equal(v[0].how, 'power');
  const classic = v.find((x) => x.names.includes('X341'));
  assert.deepEqual(classic.code, { address: 0x32, command: 0x81 });
  assert.ok(classic.names.includes('X400') && classic.names.includes('EH341'));
  assert.deepEqual(classic.names, [...classic.names].sort(byName), 'model names alphabetical');
  assert.equal(v.find((x) => x.names.includes('ZW350')).how, 'volUp');
  const uhz45 = v.find((x) => x.names.includes('UHZ45'));
  assert.equal(uhz45.how, 'power', 'UHZ45: one key switches on and off');
  assert.deepEqual(uhz45.code, { address: 0x32, command: 0x02 });
  assert.ok(uhz45.names.includes('ZH400'), 'the same on/off code as the laser models');
  assert.deepEqual(finderVariants('tv').map((x) => x.names), [['TZZ00000009A']]);
  assert.deepEqual(finderVariants('nothing'), []);
});

test('device list: presets are found again by protocol, address and command', () => {
  const tv = DEVICES.tv.brands.panasonic.models.tzz00000009a.buttons.powerToggle;
  assert.deepEqual(tv, { protocol: IRP.KASEIKYO, address: 0x00200280, command: 0x03d0 });
  assert.deepEqual(findPreset({ assigned: true, ...tv }), { type: 'tv', brand: 'panasonic', model: 'tzz00000009a', action: 'powerToggle' });
  assert.equal(findPreset({ assigned: true, protocol: IRP.NECEXT, address: tv.address, command: tv.command }), null);
  assert.equal(findPreset({ assigned: true, protocol: IRP.NEC, address: 0x32, command: 0x81 }).action, 'power');
  assert.equal(findPreset({ assigned: true, protocol: IRP.NEC, address: 0x32, command: 0x8a }).action, 'blank');
  assert.deepEqual(findPreset({ assigned: true, protocol: IRP.NECEXT, address: 0xffff, command: 0x17e8 }), { type: 'projector', brand: 'optoma', model: 'ff', action: 'power' });
  assert.equal(findPreset({ assigned: true, protocol: IRP.KASEIKYO, address: 0x00200280, command: 0x0200 }).action, 'volUp');
  assert.equal(findPreset({ assigned: true, protocol: IRP.KASEIKYO, address: 0x00200280, command: 0x0210 }).action, 'volDown');
  assert.equal(findPreset({ assigned: false, protocol: IRP.NEC, address: 0x32, command: 0x02 }), null);
  for (const t of Object.values(DEVICES)) for (const b of Object.values(t.brands)) for (const m of Object.values(b.models))
    for (const c of Object.values(m.buttons))
      assert.equal(validate({ ...defaults(), a: { assigned: true, protocol: IRP.NEC, key: KEYS.NEXT, ...c } }), null);
});

// ---- firmware update ----

test('UUID of ota', () => {
  assert.equal(UUID.ota, 'd5e80006-b2f6-4b31-98c6-7923e11860fc');
});

test('compareVersions', () => {
  assert.equal(compareVersions('0.4.0', '0.3.0'), 1);
  assert.equal(compareVersions('0.3.0', '0.4.0'), -1);
  assert.equal(compareVersions('0.10.0', '0.9.9'), 1);
  assert.equal(compareVersions('1.0.0', '1.0.0'), 0);
});

const SHA_A = 'a'.repeat(64), SHA_B = 'b'.repeat(64);
const LATEST = {
  version: '0.5.0', notes: 'Faster repeat',
  slots: {
    A: { file: 'ulpanir-0.5.0-slotA.bin', size: 162672, sha256: SHA_A },
    B: { file: 'ulpanir-0.5.0-slotB.bin', size: 162672, sha256: SHA_B },
  },
};

test('parseLatest: release.py output accepted, broken files rejected', () => {
  assert.equal(parseLatest(LATEST).version, '0.5.0');
  assert.throws(() => parseLatest(null), /errLatest/);
  assert.throws(() => parseLatest({ ...LATEST, version: 'v0.5' }), /errLatest/);
  const bigger = structuredClone(LATEST); bigger.slots.B.size = OTA.slotSize + 1;
  assert.throws(() => parseLatest(bigger), /errLatest/);
  const path = structuredClone(LATEST); path.slots.A.file = '../x.bin';
  assert.throws(() => parseLatest(path), /errLatest/);
  const noB = structuredClone(LATEST); delete noB.slots.B;
  assert.throws(() => parseLatest(noB), /errLatest/);
});

const st = (firmware, batteryV, activeSlot) => ({ proto: 1, firmware, batteryV, activeSlot });

test('updatePlan: spec scenarios', () => {
  // "Есть новая версия": 0.4.0 on the remote, release 0.5.0, running from A -> image for B
  const p = updatePlan(st('0.4.0', 3.0, 0), LATEST);
  assert.equal(p.state, 'available');
  assert.equal(p.slot, 1);
  assert.equal(p.slotName, 'B');
  assert.equal(p.file, 'ulpanir-0.5.0-slotB.bin');
  assert.equal(p.sha256, SHA_B);
  // running from B -> image for A
  assert.equal(updatePlan(st('0.4.0', 3.0, 1), LATEST).file, 'ulpanir-0.5.0-slotA.bin');
  // "Версия актуальна" (and a newer remote than the release)
  assert.equal(updatePlan(st('0.5.0', 3.0, 0), LATEST).state, 'upToDate');
  assert.equal(updatePlan(st('0.6.0', 3.0, 0), LATEST).state, 'upToDate');
  // "Релизы недоступны"
  assert.equal(updatePlan(st('0.4.0', 3.0, 0), null).state, 'noRelease');
  // firmware before 0.4.0: no bootloader, only by cable
  assert.equal(updatePlan(st('0.3.0', 3.0, null), LATEST).state, 'noOta');
  // "Батарейка села": below 2.7 V
  assert.equal(updatePlan(st('0.4.0', 2.69, 0), LATEST).state, 'lowBattery');
  assert.equal(updatePlan(st('0.4.0', 2.7, 0), LATEST).state, 'available');
});

test('otaBegin: documented example (159 124 bytes into slot B)', () => {
  const sha = hexToBytes('00112233445566778899aabbccddeeff00112233445566778899aabbccddeeff');
  const b = otaBegin(1, 159124, sha);
  assert.equal(b.length, 38);
  assert.deepEqual([...b.slice(0, 6)], [0x01, 0x01, 0x94, 0x6d, 0x02, 0x00]);
  assert.deepEqual([...b.slice(6)], [...sha]);
  assert.deepEqual([...otaBegin(0, 4, 'ff'.repeat(32)).slice(6, 8)], [0xff, 0xff]); // hex string accepted
});

test('otaChunks: in order from 0, 236 bytes, last one shorter, image rebuilt exactly', () => {
  const image = new Uint8Array(1001).map((_, i) => (i * 7) & 0xff);
  const chunks = [...otaChunks(image)];
  assert.equal(chunks.length, Math.ceil(1001 / OTA.chunk));
  assert.deepEqual([...chunks[1].payload.slice(0, 5)], [0x02, 0xec, 0x00, 0x00, 0x00]); // offset 236
  for (const c of chunks.slice(0, -1)) {
    assert.equal(c.payload.length, 5 + OTA.chunk);
    assert.equal((c.payload.length - 5) % 4, 0); // the remote wants multiples of 4 except the last
  }
  assert.ok(3 + chunks[0].payload.length <= 247); // ATT MTU of the remote
  const rebuilt = new Uint8Array(image.length);
  for (const c of chunks) rebuilt.set(c.payload.subarray(5), c.offset);
  assert.deepEqual(rebuilt, image);
  assert.deepEqual([...otaEnd()], [0x03]);
});

test('otaChunks: fallback chunks fit ATT MTU 23 and are multiples of 4', () => {
  const image = new Uint8Array(1001).map((_, i) => i & 0xff);
  const chunks = [...otaChunks(image, OTA.chunkSmall)];
  for (const c of chunks) assert.ok(3 + c.payload.length <= 23);
  for (const c of chunks.slice(0, -1)) assert.equal((c.payload.length - 5) % 4, 0);
  const rebuilt = new Uint8Array(image.length);
  for (const c of chunks) rebuilt.set(c.payload.subarray(5), c.offset);
  assert.deepEqual(rebuilt, image);
});

test('sha256Hex: known vector, and a changed byte is caught', async () => {
  assert.equal(await sha256Hex(new TextEncoder().encode('abc')),
    'ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad');
  const img = new Uint8Array(5000).fill(7), want = await sha256Hex(img);
  img[4000] ^= 1;
  assert.notEqual(await sha256Hex(img), want); // the page compares and sends nothing on a mismatch
});

test('errorReason: browser and Bluetooth errors → a text for people in both languages', () => {
  const err = (name, message) => Object.assign(new Error(message), { name });
  const cases = [
    [err('NetworkError', "Failed to execute 'writeValueWithResponse' on 'BluetoothRemoteGATTCharacteristic': GATT Server is disconnected. Cannot perform GATT operations. (Re)connect first with `device.gatt.connect`."), 'whyLost'],
    [err('NetworkError', 'Connection attempt failed.'), 'whyLost'],
    [err('Error', 'GATT Server is disconnected.'), 'whyLost'],
    [err('NotFoundError', 'Bluetooth adapter not available.'), 'whyNoAdapter'],
    [err('NotFoundError', "No Services matching UUID 0000ffe0 found in Device."), 'whyNotRemote'],
    [err('SecurityError', 'Origin is not allowed to access the service.'), 'whyDenied'],
    [err('NotAllowedError', 'Must be handling a user gesture to show a permission request.'), 'whyDenied'],
    [err('NetworkError', 'GATT operation already in progress.'), 'whyLost'],
    [err('InvalidStateError', 'GATT operation already in progress.'), 'whyBusy'],
    [err('NotSupportedError', 'GATT operation failed for unknown reason.'), 'whyRefused'],
    [err('TypeError', 'Failed to fetch'), 'whyDownload'],
    [new Error('HTTP 404'), 'whyDownload'],
    [err('TimeoutError', 'Timed out'), 'whyTimeout'],
    ['something', 'whyUnknown'],
    [undefined, 'whyUnknown'],
  ];
  for (const [e, key] of cases) {
    assert.equal(errorReason(e), key, String(e?.message ?? e));
    for (const l of Object.keys(LANGS)) assert.ok(STRINGS[l][key], `${l}.${key}`);
  }
  // the technical text never reaches the page
  for (const l of Object.keys(LANGS)) for (const k of ['connectFailed', 'deviceRejected', 'fwFailed'])
    assert.ok(STRINGS[l][k].includes('{why}') && !STRINGS[l][k].includes('{error}'), `${l}.${k}`);
});

test('withTimeout: the answer in time passes, silence becomes TimeoutError → whyTimeout', async () => {
  assert.equal(await withTimeout(Promise.resolve(7), 50), 7);
  await assert.rejects(withTimeout(Promise.reject(new Error('GATT Error')), 50), /GATT Error/);
  const silent = new Promise(() => {});
  const e = await withTimeout(silent, 20).catch((x) => x);
  assert.equal(e.name, 'TimeoutError');
  assert.equal(errorReason(e), 'whyTimeout');
  assert.ok(OTA.answerMs >= 5000, 'a 4 KB erase plus a write fits easily');
});
