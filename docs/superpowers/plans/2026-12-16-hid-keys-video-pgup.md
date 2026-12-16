# Page Up / Page Down и «Видео (iPhone)» — план реализации

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** три новые клавиши режима Bluetooth: Page Up, Page Down (одно нажатие) и «Видео (iPhone)» — громкость −, держится, пока кнопка нажата.

**Architecture:** таблица клавиш `hid_keys` получает три строки и признак `hold`; логика кнопок `hid_buttons` кроме «нажата» сообщает «отпущена»; `ble_hid` для клавиши с `hold` шлёт отпускание по событию отпускания, остальные — как сейчас. Страница: строки в `KEY_LIST`, тексты, иконки, новые пункты скрыты для прошивки старше 0.7.0.

**Tech Stack:** C (CH592F, тесты на Mac через `make -C firmware test`), JS-модули страницы (`node --test web/test`).

**Spec:** `docs/superpowers/specs/2026-12-16-hid-keys-video-pgup-design.md`

## Global Constraints

- Номера клавиш: Page Up = 3 (клавиатура 0x4B), Page Down = 4 (клавиатура 0x4E), Видео = 5 (consumer 0xEA, `hold`). 0–2 не меняются, блок настроек v3.
- Прошивка 0.7.0 (`FW_VERSION_MINOR 7`, `PATCH 0`); страница скрывает 3–5, если `remote.firmware` < 0.7.0.
- Тексты страницы — для учителей: «Видео на iPhone» / подсказка «держите кнопку — идёт запись».

## Review Focus

- Кнопку «Видео» отпустили, пока отпускание предыдущей клавиши ещё в очереди радио — запись не должна «залипнуть»: отпускание `hold`-клавиши ставится в ту же очередь `release_*` и повторяется (тест логики кнопок: событие отпускания приходит ровно одно).
- Кнопку «Видео» держат, вторая кнопка нажата позже (аккорд) — отпускание первой всё равно приходит.
- Нажатие, разбудившее пульт в поиске (`hid_session` pending): для `hold`-клавиши кнопка к моменту связи может быть уже отпущена — шлём нажатие и сразу отпускание, как обычную клавишу.
- Разрыв связи посреди удержания — хост сам отпускает клавиши (как сейчас в `flush_release`).
- Старая страница (0.6.x) читает блок с ключом 3–5 — `errBlockMode`; это ожидаемо, страница обновится с Pages.

---

### Task 1: прошивка — таблица клавиш и событие «отпущена»

**Files:** `firmware/src/hid_keys.h/.c`, `firmware/src/hid_buttons.h/.c`, `firmware/src/ble_hid.c`, `firmware/src/config.h`, тесты `firmware/test/test_hid_keys.c`, `firmware/test/test_hid_buttons.c`.

**Interfaces:**
- `hid_key_t`: `HID_KEY_PAGE_UP = 3`, `HID_KEY_PAGE_DOWN = 4`, `HID_KEY_VIDEO = 5`; `hid_key_info_t.hold` (`bool`).
- `hb_event_t` += `HB_A_UP`, `HB_B_UP` — отпускание кнопки, которая уже дала событие `HB_A`/`HB_B`.

- [ ] тесты: `hid_key(3..5)` коды и `hold`; `hid_kind(VIDEO, SHUTTER) == REMOTE`, `hid_kind(PAGE_UP, VIDEO) == KEYBOARD`; кнопки: держать A 3 с → одно `HB_A`, после отпускания одно `HB_A_UP`; короткий тап (< chord) → `HB_A`, затем `HB_A_UP` в следующих тиках; аккорд обеих → ни `HB_A`, ни `HB_*_UP`.
- [ ] код; `ble_hid`: `send_key` для `hold` не ставит отпускание, `HB_*_UP` для `hold` — шлёт нулевой отчёт через `release_*`; `hid_session_press` пропускает `HB_*_UP` без учёта как нажатия.
- [ ] `make -C firmware test`, `make -C firmware` без предупреждений; коммит.

### Task 2: страница

**Files:** `web/protocol.js`, `web/i18n.js`, `web/index.html`, `web/test/protocol.test.mjs`.

- [ ] тесты: `KEY_LIST` содержит 3–5 с `report` и `minFw: '0.7.0'`; `hidKind(5, 2) === 'remote'`, `hidKind(3, 5) === 'keyboard'`; `keysFor(firmware)` — для '0.6.1' только 0–2, для '0.7.0' и `undefined` (просмотр без пульта) — все.
- [ ] тексты ru/en: `keyPageUp/Down/Video`, `keyShort*`, `keyCap*` («Page Up», «Page Down», «громкость −»), `keyHintVideo`; иконки `keyPageUp/Down/Video`.
- [ ] `renderKeys` берёт `keysFor(remote?.firmware)`; подсказка под списком для видео.
- [ ] `node --test web/test`; коммит.

### Task 3: документы и проверка

- [ ] `docs/ble_protocol.md` (таблица клавиш), `web/README.md`, `firmware/README.md`, openspec — пометка в `add-ble-hid-modes` не нужна (архивный), запись в docs.
- [ ] прошить по кабелю, проверить на iPhone и ноутбуке (владелец).
