# Даташиты деталей

Скачаны с LCSC (ссылка «Datasheet» на странице детали) и с wch-ic.com (CH592, английский).
Позиции, коды и зачем каждая деталь — `../../hardware/components.md`.

| Поз. | Деталь | Код LCSC | Файл |
|---|---|---|---|
| U1 | WCH CH592F, английский V1.7 | C39831287 | `CH592_CH591_datasheet_V1.7_EN.pdf` |
| U1 | WCH CH592F, китайский V1.8 (новее английского) | C39831287 | `CH592_CH591_datasheet_V1.8_CN_C39831287.pdf` |
| X1 | кварц 32 МГц SOSET S201632M10PF10PPM, 2016, 10 пФ, ±10 ppm | C7420782 | не скачан |
| Q3 | AO3401A (AOS), ключ защёлки | C15127 | не скачан |
| Q1, Q4 | AO3400A (AOS), удержание и ИК-ключ | C20917 | `AO3400A_AOS_C20917.pdf` |
| D1, D2 | 1N4148WS (JSCJ), SOD-323 | C2128 | `1N4148WS_JSCJ_C2128.pdf` |
| D3 | BAW56W (CJ), сдвоенный, общий анод | C30219 | не скачан |
| C13 | 47 нФ 0402 YAGEO CC0402KRX7R7BB473 | C106260 | не скачан |
| LED1, LED2 | VSMY14940 (Vishay) | C511069 | `VSMY14940_Vishay_C511069.pdf`, фото `VSMY14940_photo.png` |
| LED1, LED2 — замена | A-SP158IR1C-A02-2D (Amicc) | C5179598 | `A-SP158IR1C-A02-2D_Amicc_C5179598.pdf`; на площадках Vishay — `ir_led_footprint.png` |
| LED3 | KT-0603R красный (KENTO) | C2286 | `KT-0603R_red_LED_C2286.pdf` |
| SW1, SW2 (v0.2) | TS-1187A-C-D-B (XKB), высота 2,0 мм | C318888 | не скачан; на LCSC — item.szlcsc.com/datasheet/TS-1187A-C-D-B/299980.html |
| SW1, SW2 (v0.1) | TS-1187A-B-A-B (XKB), высота 1,5 мм | C318884 | `TS-1187A-B-A-B_switch_C318884.pdf` |
| J1 | гребёнка 1×9, 2,54 мм, PZ254V-11-09P (XFCN) — в BOM не входит | C492408 | не скачан |
| R1–R9 | резисторы UNI-ROYAL 0402WGF (общий даташит серии); коды по позициям — `../../hardware/components.md` | C25741, C26083, C25076, C25105, C25117, C17168 | `UNI-ROYAL_0402WGF_resistors.pdf` |
| C1–C7, C9 | конденсаторы Samsung CL (общий каталог MLCC): C1, C2, C3, C5, C9 — C1525; C6/C7 — C52923; C4 — C45783 | C1525, C52923, C45783 | `Samsung_CL_MLCC_capacitors.pdf` |
| U2 | антенна IFA — медь платы, рассчитал и развёл электронщик | — | расчёт — `../../hardware/antenna/sim_2026-11-30/README.md` |

Эталонные схемы CH592F — `../ref_WeAct_CH592F_CoreBoard_sch.pdf`, `../ref_WCH_CH592F_mouse_sch.pdf`.

## Прежние детали

На плате v0.1 их нет; даташиты оставлены для истории.

| Деталь | Код LCSC | Файл |
|---|---|---|
| кварц 32 МГц TAITIEN XYDCELNANF-32M | C124330 | `XYDCELNANF-32M_crystal_32MHz_C124330.pdf` |
| IRLML6401TRPBF-JSM (JSMSEMI), P-MOSFET | C2874694 | `IRLML6401TRPBF-JSM_JSMSEMI_C2874694.pdf` |
| IRLML6344TRPBF (Infineon), N-MOSFET | C53550 | `IRLML6344TRPBF_Infineon_C53550.pdf` |
| RB520S30 (Nexperia), диод Шоттки | C96237 | `RB520S30_Nexperia_C96237.pdf` |
| держатель CR2032 XDCR-2032-603 — не ставится: контакты батарейки донора паяются в пазы BAT+/BAT− | C7498148 | `XDCR-2032-603_CR2032_holder_C7498148.pdf` |
| антенна PIFA WCH: шаблоны — `../wch/ANT-F-2.4G-FR4.zip`, указания — `../wch/WCH_BLE_circuit_PCB_design_notes_CN.pdf` | — | — |
| печатная антенна TI AN043 | — | `../TI_AN043_swra117d_small_2.4GHz_PCB_antenna.pdf` |
