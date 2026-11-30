# Даташиты деталей

Скачаны 25.11.2026: с LCSC (ссылка «Datasheet» на странице детали) и с wch-ic.com (CH592, английский).
Позиции, коды и зачем каждая деталь — `../../hardware/components.md`.

**v0.1 (30.11.2026)** — даташиты новых деталей ещё не скачаны (строки ниже «не скачан»): скачать со страниц LCSC.

| Поз. | Деталь | Код LCSC | Файл |
|---|---|---|---|
| U1 | WCH CH592F, английский V1.7 | C39831287 | `CH592_CH591_datasheet_V1.7_EN.pdf` |
| U1 | WCH CH592F, китайский V1.8 (новее английского) | C39831287 | `CH592_CH591_datasheet_V1.8_CN_C39831287.pdf` |
| X1 | кварц 32 МГц SOSET S201632M10PF10PPM, 2016, 10 пФ, ±10 ppm (с 25.11.2026) | C7420782 | даташит не скачан: LCSC отдал 405 — взять со страницы детали вручную |
| X1 (прежний) | кварц 32 МГц TAITIEN XYDCELNANF-32M | C124330 | `XYDCELNANF-32M_crystal_32MHz_C124330.pdf` |
| Q1 (до v17, ключ защёлки) | IRLML6401TRPBF-JSM (JSMSEMI) — снят | C2874694 | `IRLML6401TRPBF-JSM_JSMSEMI_C2874694.pdf` |
| Q2, Q3 (до v0.1) | IRLML6344TRPBF (Infineon) — заменён на 2N7002KW | C53550 | `IRLML6344TRPBF_Infineon_C53550.pdf` |
| LED1, LED2 | VSMY14940 (Vishay) | C511069 | `VSMY14940_Vishay_C511069.pdf`, фото `VSMY14940_photo.png` |
| LED1, LED2 — замена | A-SP158IR1C-A02-2D (Amicc) | C5179598 | `A-SP158IR1C-A02-2D_Amicc_C5179598.pdf`; на площадках Vishay — `ir_led_footprint.png` |
| D1–D4 (до v0.1) | 1N4148WS (JSCJ) — заменён на BAW56W и 1N4148WT | C2128 | `1N4148WS_JSCJ_C2128.pdf` |
| D3, D4 (в ранней v17) | RB520S30 (Nexperia) — снят | C96237 | `RB520S30_Nexperia_C96237.pdf` |
| Q3 (v0.1) | AO3401A (UMW), ключ защёлки | C347476 | не скачан |
| Q1, Q4 (v0.1) | 2N7002KW (CJ), удержание и ИК-ключ | C504047 | не скачан — нужен для проверки порога затвора |
| D3 (v0.1) | BAW56W (CJ), сдвоенный, общий анод | C30219 | не скачан |
| D1, D2 (v0.1) | 1N4148WT (JSMSEMI), SOD-523 | C917006 | не скачан |
| C1, C2, C3, C9 (v0.1) | 100 нФ 0402 FOJAN FCC0402B104M160AT | C5137487 | не скачан |
| C13 (v0.1) | 47 нФ 0402 YAGEO CC0402KRX7R7BB473 | C106260 | не скачан |
| C8 (v0.1) | 22 мкФ 0603 Samsung CL10A226MO7JZNC | C2762594 | общий каталог `Samsung_CL_MLCC_capacitors.pdf` |
| антенна (v0.1) | IFA U2, рассчитал и развёл электронщик (Саша) | — | расчёт — `../../hardware/antenna/sim_2026-11-30/README.md` |
| LED3 | KT-0603R красный (KENTO) | C2286 | `KT-0603R_red_LED_C2286.pdf` |
| SW1, SW2 | TS-1187A-B-A-B (XKB) | C318884 | `TS-1187A-B-A-B_switch_C318884.pdf` |
| BT1 (не используется) | держатель CR2032 XDCR-2032-603 — не ставится: контакты батарейки донора паяются в пазы BAT+/BAT− | C7498148 | `XDCR-2032-603_CR2032_holder_C7498148.pdf` |
| J1 | гребёнка 1×9, 2,54 мм, PZ254V-11-09P (XFCN) — в BOM не входит | C492408 | даташит не скачивался |
| R1–R9 | резисторы UNI-ROYAL 0402WGF (общий даташит серии); коды по позициям — `../../hardware/components.md` | C25741, C26083, C25076, C25105, C25117, C17168 | `UNI-ROYAL_0402WGF_resistors.pdf` |
| C5, C6, C7, C8 | конденсаторы Samsung CL (общий каталог MLCC): C5 — C1525, C6/C7 — C52923, C8 — C2762594 | C1525, C52923, C2762594 | `Samsung_CL_MLCC_capacitors.pdf` |
| антенна (до v0.1) | PIFA WCH под FR4 1,2 мм (с 25.11.2026); шаблоны — `../wch/ANT-F-2.4G-FR4.zip`, указания — `../wch/WCH_BLE_circuit_PCB_design_notes_CN.pdf` | — | — |
| антенна (прежняя) | TI AN043, печатная антенна 2,4 ГГц — заменена 25.11.2026 | — | `../TI_AN043_swra117d_small_2.4GHz_PCB_antenna.pdf` |

Эталонные схемы CH592F — `../ref_WeAct_CH592F_CoreBoard_sch.pdf`, `../ref_WCH_CH592F_mouse_sch.pdf`.
