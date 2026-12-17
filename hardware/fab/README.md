# Производственные файлы

> **v0.2 (выгрузка 17.12.2026)** — выгружено из EasyEDA (`PCB_v0.2`, источник истины); ещё не заказывали. Что изменено
> против v0.1 — `../pcb_versions/README.md`. **Перед заказом** приложить распечатку контура 1:1 к корпусу
> (`../keychain_board/README.md`, «Корпус: замер 16.12.2026»). Файлы v0.1, по которым платы изготовлены, — в истории git.
> Перед заказом — проверка поворотов деталей на шаге Component Placements.
> **Параметры заказа (плата, пайка) — `order_settings.md`.**

Здесь только последняя версия. Прежние Gerber (v3–v17, v0.1) — в истории git: `git log -- hardware/fab`.

| Файл | Что | Откуда |
|---|---|---|
| `Gerber_UlpanIR_v0.2_0.8mm_2026-12-17.zip` | **для заказа**, плата 37,2 × 22,5 мм, 2 слоя, **толщина 0,8 мм** (в Gerber её нет — задаётся в заказе) | EasyEDA Pro, `PCB_v0.2` → Gerber (Custom Config: без слоя Document — на нём контур корпуса), 17.12.2026. Начало координат — центр платы |
| `UlpanIR_BOM_jlcpcb.csv` | список деталей для сборки JLCPCB: 20 строк, 31 деталь, у всех код LCSC. Против v0.1 изменилась одна строка: кнопки SW1, SW2 — TS-1187A-C-D-B (C318888) | EasyEDA Pro → BOM, 17.12.2026, переведён в CSV формата JLCPCB; убраны U2 (антенна — медь) и RST (тестовая площадка): в EasyEDA у них стоит «Add into BOM» без кода |
| `UlpanIR_CPL_jlcpcb.csv` | координаты и повороты тех же 31 детали, верхняя сторона | EasyEDA Pro → Pick and Place, 17.12.2026. Начало координат — центр платы (в v0.1 было начало EasyEDA, центр в (−1,62; 0,45) мм) |

Не паяет JLCPCB: J1 (гребёнка), JP1 (перемычка), C11, C12 («NC»), U2 (антенна), площадки RST, TP_BOOT, TP_HOLD, TP_IRK.
Зачем каждая деталь — `../components.md`.

**Толщина при заказе — 0,8 мм.** У донора 0,6 мм; 0,8 мм — ради сборки Economic: она принимает 0,8–1,6 мм, для 0,6 мм
у JLCPCB только Standard, она заметно дороже (jlcpcb.com/capabilities/pcb-assembly-capabilities, 28.11.2026).

**Видов Extended-деталей в v0.2 — 6** (в v0.1 — 5; добавилась кнопка TS-1187A-C-D-B; список — `../components.md` §9).

Исходники: проект EasyEDA — `hardware/easyeda/UlpanIR.epro2` (01.12.2026: Board1 = Schematic1 +
`PCB1_FINAL_BY_@iabolshenemogu`, а также рабочая PCB1 и копии прежних разводок), схема в PDF/SVG/PNG и список
соединений — `hardware/schematic/UlpanIR_schematic_easyeda.*`, `hardware/schematic/UlpanIR_netlist.enet`.
