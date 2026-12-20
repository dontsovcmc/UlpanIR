# Прошивка «в кармане» — план реализации

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** отдельная прошивка `APP=pocket`: зашитые коды Optoma, без Bluetooth и режима настройки; зажатая кнопка
(одна ≥ 3 с или обе) — ИК прекращается, МК в Shutdown, пока кнопки не отпущены (тогда плата обесточивается сама).

**Architecture:** новый чистый модуль `src/pocket.c` (решение «спать» + зашитые коды, тесты на Mac) и новый
`src/main_pocket.c` — цикл 1 мс как в `main.c`, но без BLE и DataFlash-настроек. Передача, кнопки, защёлка, загрузчик
и слоты — существующие модули без изменений. `main.c` и `APP=remote` не меняются.

**Tech Stack:** C (gnu11), xPack riscv-none-elf-gcc 15.2, SDK WCH CH592 (`vendor/ch592`), тесты — `cc` на Mac
(`firmware/test/Makefile`, `-fsanitize=address,undefined -Werror`).

**Spec:** `docs/superpowers/specs/2026-12-20-pocket-firmware-design.md`

> **Изменено после проверки кода (20.12.2026):** вместо `LowPower_Shutdown(0)` без пробуждения — `LowPower_Sleep` с
> пробуждением от RTC раз в 200 мс и программным сбросом, когда обе кнопки отпущены (spec, «Сон»). Строки ниже про
> Shutdown — история.

## Global Constraints

- Коды: Optoma обычная серия, протокол `IRP_NEC`, адрес `0x32`; кнопка A (большая, SW1) — команда `0x81`
  «вкл/выкл», кнопка B (маленькая, SW2) — `0x8A` «тёмный экран».
- Одна кнопка держится непрерывно `3000` мс → сон. Обе кнопки нажаты непрерывно `DEBOUNCE_MS` (20) мс → сон.
- Сон: `ir_tx_stop()`, индикатор погашен, HOLD = 0, входы кнопок `GPIO_ModeIN_PD`, затем `LowPower_Shutdown(0)`
  без источников пробуждения; из сна не возвращается.
- Нет BLE, нет чтения/записи настроек DataFlash, нет режима настройки.
- Основная прошивка (`APP=remote`, `src/main.c`) не меняется; `make`, `make test` остаются зелёными.
- Тексты в README — для разработчика в `firmware/README.md`; в корневой `README.md` не писать (он для учителей).
- Коммитить явными путями, не `git add -A`.
- Коды и время задаются аргументами `make` (владелец, 20.12.2026), по умолчанию — Optoma:
  `CODE_A_PROTO=NEC CODE_A_ADDR=0x32 CODE_A_CMD=0x81 CODE_B_PROTO=NEC CODE_B_ADDR=0x32 CODE_B_CMD=0x8A STUCK_MS=3000`.
  `CODE_*_PROTO` — имя протокола из `IRP_*` без префикса (`NEC`, `NECEXT`, `SIRC`, `KASEIKYO`…). Смена аргумента
  пересобирает зависимые файлы. Неверный код (шире протокола) — сборка проходит, но кнопка без кода (двойная вспышка),
  причина в логе.

## Review Focus

1. Учитель держит большую кнопку 2,9 с (долгое нажатие на «вкл/выкл») — пульт ещё шлёт, засыпает ровно с 3000 мс.
   Тест на границе 2999/3000 — Task 1.
2. Дребезг отпускания короче 20 мс посреди удержания не сбрасывает счёт 3 с (в сумке кнопку «поджимает»).
   Тест — Task 1.
3. Отпустил (≥ 20 мс) и нажал снова — счёт 3 с начинается заново, короткие нажатия подряд в сон не уводят. Тест — Task 1.
4. Держал одну кнопку 2 с, прижалась вторая — сон через 20 мс, не через 3 с. Тест — Task 1.
5. Пульт от LinkE (3,3 В на J1.8) после сна не обесточится — висит в Shutdown до снятия питания; это ожидаемо,
   написать в README — Task 2.

---

### Task 1: Модуль `pocket` — решение «спать» и зашитые коды

**Files:**
- Create: `firmware/src/pocket.h`, `firmware/src/pocket.c`
- Create: `firmware/test/test_pocket.c`
- Modify: `firmware/test/Makefile` (цель `test_pocket`, добавить в `TESTS`)

**Interfaces:**
- Produces:
  - макросы с умолчаниями (`#ifndef`): `POCKET_STUCK_MS 3000`, `POCKET_A_PROTOCOL IRP_NEC`, `POCKET_A_ADDRESS 0x32`,
    `POCKET_A_COMMAND 0x81`, `POCKET_B_PROTOCOL IRP_NEC`, `POCKET_B_ADDRESS 0x32`, `POCKET_B_COMMAND 0x8A`
  - `typedef struct { uint8_t debounce_ms; uint16_t stuck_ms; bool any; uint32_t any_since, up_since; bool both; uint32_t both_since; } pocket_t;` (поля — на усмотрение исполнителя, публичны только функции)
  - `void pocket_init(pocket_t *p, uint8_t debounce_ms, uint16_t stuck_ms);`
  - `bool pocket_tick(pocket_t *p, uint32_t now_ms, bool a_down, bool b_down);` — вызывается раз в 1 мс с сырыми
    уровнями кнопок; `true` = пора спать (дальше вызывать не будут).
  - `const char *pocket_settings(settings_t *s);` — `settings_defaults(s)`, затем `mode = MODE_IR`, `a`, `b` из
    макросов `POCKET_*`; проверка через `settings_serialize` + `settings_parse`: `NULL` — коды годны, иначе причина
    и обе кнопки `assigned = false`.

Правила `pocket_tick`:
- «удержание» начинается, когда нажата хотя бы одна кнопка, и заканчивается, когда обе отпущены ≥ `debounce_ms`
  подряд; отпускание короче `debounce_ms` удержание не прерывает;
- `true`, если удержание длится ≥ `stuck_ms` (от его начала);
- `true`, если обе кнопки нажаты одновременно непрерывно ≥ `debounce_ms`.

- [ ] **Step 1: Написать тесты `firmware/test/test_pocket.c`** (вспомогательная `run(p, from, to, a, b)` → время
  первого `true` или `UINT32_MAX`, как `run` в `test_power.c`):
  - `short_press_no_sleep`: A нажата 0..499, отпущена 500..5000 → `UINT32_MAX`.
  - `single_hold_sleeps_at_3000`: A нажата с 0 → первый `true` при `t == 3000` (при 2999 — ещё `false`).
  - `b_hold_sleeps_too`: то же для B.
  - `release_bounce_keeps_count`: A 0..1999, отпущена 2000..2009 (10 мс), A снова с 2010 → `true` при `t == 3000`.
  - `real_release_restarts_count`: A 0..1999, отпущена 2000..2099, A снова с 2100 → `true` при `t == 5100`.
  - `taps_never_sleep`: 20 циклов «A 200 мс / отпущена 100 мс» → `UINT32_MAX`.
  - `both_sleep_after_debounce`: A и B нажаты с 0 → `true` при `t == 20`.
  - `second_button_during_hold`: A с 0, B добавлена с 2000 → `true` при `t == 2020`.
  - `both_bounce_no_sleep`: A с 0, B нажата 1000..1009 и отпущена → до 2999 `false` (сон только по 3000).
  - `codes_are_optoma_classic`: после `pocket_settings(&s)`: `s.mode == MODE_IR`, `s.a.assigned`,
    `s.a.protocol == IRP_NEC`, `s.a.address == 0x32`, `s.a.command == 0x81`, `s.b.command == 0x8A`,
    `s.b.address == 0x32`; `pocket_settings` вернул `NULL`.
  - `bad_code_unassigns`: отдельная сборка теста с `-DPOCKET_A_ADDRESS=0x1FF` (шире 8 бит NEC) — цель
    `test_pocket_bad` в Makefile, тот же файл с `#ifdef POCKET_BAD` — `pocket_settings` вернул не `NULL`,
    `!s.a.assigned && !s.b.assigned`.

- [ ] **Step 2: Добавить цель в `firmware/test/Makefile`**: `test_pocket: test_pocket.c ../src/pocket.c ../src/pocket.h ../src/settings.c` — линковать с `../src/settings.c ../src/ir_protocols.c`; добавить `test_pocket` в `TESTS`.

- [ ] **Step 3: Запустить** `make -C firmware/test test_pocket` → ошибка сборки (нет `pocket.h`).

- [ ] **Step 4: Реализовать `firmware/src/pocket.h`, `firmware/src/pocket.c`** по интерфейсу выше. Комментарий
  в начале `pocket.h` — одна-две строки по-английски, как в `power.h`: зачем модуль и ссылка на spec.

- [ ] **Step 5: Запустить** `make -C firmware test` → все тесты, включая `test_pocket`, проходят (последняя строка без
  ошибок, код выхода 0).

- [ ] **Step 6: Коммит**

```bash
git add firmware/src/pocket.h firmware/src/pocket.c firmware/test/test_pocket.c firmware/test/Makefile
git commit -m "pocket: решение «спать» при зажатой кнопке и коды Optoma — чистая логика с тестами"
```

### Task 2: Приложение `APP=pocket` — цикл, сон, сборка, README

**Files:**
- Create: `firmware/src/main_pocket.c`
- Modify: `firmware/Makefile` (APP=pocket: исходники, SDK, LIBS, слотовая сборка; строка в шапке-справке)
- Modify: `firmware/README.md` (раздел «Прошивка „в кармане“»)

**Interfaces:**
- Consumes: `pocket_init`, `pocket_tick`, `pocket_settings`, `POCKET_STUCK_MS` (Task 1); существующие
  `board_init`, `log_init`, `ir_tx_init`, `ir_tx_stop`, `ir_tx_busy`, `slot_confirm_running`, `dispatch_remote_cfg`,
  `dispatch_action`, `ir_out_send`, `remote_init`/`remote_tick` (`config_hold_ms = 0`), `power_*`,
  `battery_measure_mv`, `power_hold`, `led_set`.
- Produces: `make APP=pocket` → `build/ulpanir/pocket.bin` (полный образ: загрузчик + слот A, как `remote.bin`),
  `make APP=pocket flash-link`.

- [ ] **Step 1: `firmware/src/main_pocket.c`.** Копия цикла `main.c` без веток BLE (`to_config`, `MODE_BLE`,
  `ACT_CONFIG`) и без `settings_load`: настройки — `pocket_settings`. Каждый тик сначала
  `if (pocket_tick(&pk, now, btn_a_down(), btn_b_down())) pocket_sleep();`, затем как в `main.c`
  (`remote_tick` → `dispatch_action` → `ir_out_send`, `power_tick` с угасанием при низкой батарейке).
  `fade_out` — та же функция, что в `main.c` (скопировать: `main.c` не трогаем). Лог при старте:
  `"boot: UlpanIR pocket fw %d.%d.%d"`, при засыпании — `"%lu ms: button held -> shutdown"` (одна кнопка) или
  `"... both buttons -> shutdown"`.
  `static void pocket_sleep(void)` (не возвращается): `ir_tx_stop()`; `led_set(0)`; `power_hold(0)`;
  входы кнопок `GPIO_ModeIN_PD` (порты из `board.h`); `PWR_PeriphWakeUpCfg(DISABLE, <все источники>, ...)` — какие
  константы и режим, смотреть в `CH59x_pwr.h`; если лог включён — дождаться опустошения UART1 перед сном;
  `LowPower_Shutdown(0)`; после — `for (;;)` на случай возврата.

- [ ] **Step 2: Makefile.** `APP=pocket`: `APP_SRC = src/main_pocket.c src/pocket.c src/ir_frame.c src/ir_protocols.c
  src/ir_encode.c src/toggle_log.c src/toggle_store.c src/remote.c src/ir_out.c src/ir_timing.c src/ir_tx.c
  src/settings.c src/dispatch.c src/log.c src/battery.c src/power.c src/slot.c src/slot_store.c` плюс то, что
  потребует линковщик (`battery.c` берёт `proto_vbat_mv` из `proto.c`, тому нужен `hid_keys.c`). SDK — общие
  + `CH59x_adc.c CH59x_flash.c CH59x_uart1.c`, без BLE (`LIBCH59xBLE.a`, HAL, Profile, `ble_task_scheduler.S`);
  `LIBS = -lISP592`. Слотовая сборка (`boot` + `-A`/`-B` + `.bin` до `0x39000`) — для `remote` и `pocket`:
  условия `ifeq ($(APP),remote)` вокруг неё заменить на `ifneq ($(filter remote pocket,$(APP)),)`.
  Ошибка `APP must be remote, pocket or blink`. Аргументы `CODE_A_PROTO`… `STUCK_MS` (Global Constraints) →
  `-DPOCKET_A_PROTOCOL=IRP_$(CODE_A_PROTO)` и т. д. только для `APP=pocket`; файл-штамп
  `$(BUILD)/pocket/flags` переписывается, когда строка флагов изменилась, объекты `pocket` зависят от него.
  В шапке-справке строка `make APP=pocket -> build/ulpanir/pocket.bin: pocket firmware (fixed codes, no Bluetooth;
  CODE_A_PROTO/ADDR/CMD, CODE_B_*, STUCK_MS)`.

- [ ] **Step 3: Собрать** `make -C firmware APP=pocket` (и с другим `CODE_A_CMD=0x8B` — `pocket.o` пересобрался,
  в `pocket-A.elf` другая команда: `riscv-none-elf-objdump -d` или лог при старте) → появились `build/ulpanir/pocket.bin`, `pocket-A.elf`,
  `pocket-B.bin`; размер `pocket.bin` = `0x39000` (233 472) байт: `stat -f %z firmware/build/ulpanir/pocket.bin`.
  И `make -C firmware APP=pocket LOG=0` собирается.

- [ ] **Step 4: Основная прошивка не задета:** `make -C firmware` и `make -C firmware test` — успешно;
  `git diff --stat origin/main -- firmware/src/main.c` пусто.

- [ ] **Step 5: `firmware/README.md`, раздел «Прошивка „в кармане“»** (после «Режим настройки по BLE»): зачем;
  коды (Optoma обычная серия, A — `0x81` вкл/выкл, B — `0x8A` тёмный экран, NEC адрес `0x32`); таблица поведения из
  spec; ток в сумке ~31 мкА по расчёту (R1 30 мкА + Shutdown 0,3–1,3 мкА) — «не замерено»; нет Bluetooth — обратно
  только `make flash-link`; от LinkE после сна висит до снятия питания; сборка и прошивка
  `make APP=pocket` / `make APP=pocket flash-link`; таблица аргументов сборки (имя, по умолчанию, что значит) и
  пример под другой проектор, например
  `make APP=pocket CODE_A_CMD=0x02 CODE_B_CMD=0x03` — лазерная серия Optoma (ZH350, ZH400…, `web/devices.js`); где брать коды — страница
  настройки и `web/devices.js`. В начале README в списке «Что умеет прошивка» — одна фраза-ссылка на раздел. Строки `src/pocket.c`, `src/main_pocket.c` — в «Как устроено».

- [ ] **Step 6: Коммит**

```bash
git add firmware/src/main_pocket.c firmware/Makefile firmware/README.md
git commit -m "Прошивка «в кармане» (APP=pocket): коды Optoma, без Bluetooth, сон при зажатой кнопке"
```

### Task 3: Проверка на плате v0.1 (с владельцем)

**Files:**
- Modify: `docs/measurements.md` (строки результатов), `firmware/README.md` (пометка «проверено», ток)

Плата v0.1, CR2032; прошивать по `CLAUDE.md`: `make -C firmware APP=pocket flash-link` (батарейку вынуть, LinkE на
J1), после — `wlink set-power disable3v3`, LinkE отсоединить, вставить батарейку.

- [ ] **Step 1: Прошить** — вывод `flash-link: done (try N)`.
- [ ] **Step 2: Владелец на Optoma:** большая кнопка — проектор включается/выключается; маленькая — тёмный экран.
- [ ] **Step 3: Сон по одной кнопке:** держать большую кнопку ≥ 5 с — индикатор кадров гаснет к ~3 с; тестер мА/мкА
  последовательно с батарейкой при зажатой кнопке после 3 с — ожидаем ~30 мкА (до сна ~12 мА).
- [ ] **Step 4: Сон по двум кнопкам:** обе — индикатор не мигает больше одного раза, ток как в Step 3; отпустить
  одну — ток не меняется; отпустить обе — ток 0 (≤ 1 мкА). Новое нажатие через 1 с, 5 с и 20 с после отпускания —
  каждый раз код уходит (проверка того, что пульт не «мёртв», пока разряжается C4).
- [ ] **Step 5: Записать результаты** в `docs/measurements.md` (таблица замеров, дата 20.12.2026 или фактическая) и
  обновить `firmware/README.md` (замеренный ток вместо расчётного; «проверено на плате v0.1»). Если ток выше
  ожидаемого — записать как есть и разобраться (подтяжки, плавающие входы, UART TX), не подгонять.
- [ ] **Step 6: Коммит**

```bash
git add docs/measurements.md firmware/README.md
git commit -m "Прошивка «в кармане»: проверка на плате v0.1 и ток во сне"
```

### Завершение (по `CLAUDE.md`)

`git fetch origin` → `git merge origin/main` (не rebase) → `make -C firmware test`, `make -C firmware`,
`make -C firmware APP=pocket`, тесты `web/` → `git push` → PR.
