# Настройки заказа JLCPCB — плата v0.1

Параметры, с которыми заказываются плата и пайка у JLCPCB. Количество задаётся при заказе. Названия параметров — как на сайте JLCPCB.

Файлы из этой папки: `Gerber_UlpanIR_v0.1_0.8mm_2026-12-01.zip`, `UlpanIR_BOM_jlcpcb.csv`, `UlpanIR_CPL_jlcpcb.csv`.

## 1. Изготовление платы (PCB prototype)

| Параметр JLCPCB | Значение | Примечание |
|---|---|---|
| Gerber file | `Gerber_UlpanIR_v0.1_0.8mm_2026-12-01.zip` | |
| Base Material | FR-4 | |
| Layers | 2 | |
| Dimension | 33.75 × 22.5 mm | определил калькулятор по контуру |
| Product Type | Industrial/Consumer electronics | |
| Different Design | 1 | |
| Delivery Format | Single PCB | без панели |
| PCB Thickness | **0.8 mm** | ради сборки Economic: она берёт платы от 0,8 мм (см. `README.md`) |
| Specify Stackup | no | |
| PCB Color | Green | |
| Silkscreen | White | |
| Silkscreen Technology | Ink-jet Printing Silkscreen | |
| Material Type | FR4 TG135 | |
| Via Covering | Tented | переходные отверстия закрыты маской |
| Surface Finish | **LeadFree HASL** | с OSP сборка Economic недоступна |
| Deburring/Edge rounding | No | |
| Outer Copper Weight | 1 oz | |
| Gold Fingers | No | |
| Electrical Test | Flying Probe Fully Test | |
| Castellated Holes | no | |
| Edge Plating | No | |
| Mark on PCB | Remove Mark | номер заказа на плату не печатается |
| Blind Slot | No | |
| Min via hole size/diameter | 0.3mm/(0.4/0.45mm) | |
| Via Plating Method | Not Specified | |
| 4-Wire Kelvin Test | No | |
| Paper between PCBs | No | |
| Appearance Quality | IPC Class 2 Standard | |
| Confirm Production file | No | |
| Package Box | With JLCPCB logo | |
| Inspection Report | No | |
| Board Outline Tolerance | ±0.2mm (Regular) | **риск:** антенна в 0,3 мм от края (`../components.md`, U2) |
| UL Marking | No | |
| Countersink Hole | No | |
| Shortage Preference | Require Full Quantity | |
| Build Time | 24 hours | |

## 2. Сборка (Economic PCBA)

| Параметр JLCPCB | Значение | Примечание |
|---|---|---|
| PCBA Type | **Economic** | |
| Assembly Side | Top Side | |
| Tooling holes | Added by JLCPCB | технологические отверстия ставит завод |
| Confirm Parts Placement | No | |
| Bake Components | No | |
| Photo Confirmation | No | |
| Board Cleaning | No | |
| Conformal Coating | No | |
| Packaging | Antistatic bubble film | |
| Special stencil | No | |
| Depanel boards & edge rail before delivery | No | у Economic технологических полей нет |
| Solder Paste | High temp. | |
| Flying Probe Test | No | |
| Nitrogen reflow soldering | Yes (for Economic) | |
| Function test | No | |
| Assembly remark | No | |
| File provided as | Complete File, just proceed with my own files | |
| Panel Format | 1 × 1 | |
| Build Time | 1–2 days | |
| Stencil Storage / Fixture Storage | No / No | |
| Product Description (для таможни) | Reserch\Education\DIY\Entertainment / Development Board — HS Code 847330 | так написано в списке JLCPCB |

### Детали

Все 20 строк `UlpanIR_BOM_jlcpcb.csv` подбираются по кодам LCSC автоматически, невыбранных нет.
Калькулятор показывает 19 позиций: две строки 100 нФ C1525 он считает одной.

| Детали | Деталь | LCSC | Тип |
|---|---|---|---|
| U1 | CH592F | C39831287 | Extended |
| X1 | S201632M10PF10PPM | C7420782 | Extended |
| LED1, LED2 | VSMY14940 | C511069 | Extended |
| D3 | BAW56W | C30219 | Extended |
| C13 | CC0402KRX7R7BB473 (47 нФ) | C106260 | Extended |
| Q1, Q4 | AO3400A | C20917 | Basic |
| Q3 | AO3401A | C15127 | Basic |
| D1, D2 | 1N4148WS | C2128 | Basic |
| C4 | CL21A226MAQNNNE (22 мкФ 0805) | C45783 | Basic |
| C1, C2, C3, C5, C9 | CL05B104KO5NNNC (100 нФ) | C1525 | Basic |
| C6, C7 | CL05A105KA5NQNC (1 мкФ) | C52923 | Basic |
| R1, R3, R6 | 0402WGF1003TCE (100 кОм) | C25741 | Basic |
| R2 | 0402WGF1004TCE (1 МОм) | C26083 | Basic |
| R4 | 0402WGF1000TCE (100 Ом) | C25076 | Basic |
| R5 | 0402WGF4700TCE (470 Ом) | C25117 | Basic |
| R7, R8 | 0402WGF330JTCE (33 Ом) | C25105 | Basic |
| R9 | 0402WGF0000TCE (0 Ом) | C17168 | Basic |
| LED3 | KT-0603R | C2286 | Basic |
| SW1, SW2 | TS-1187A-B-A-B | C318884 | Basic |

JLCPCB не паяет:
- J1 — гребёнка;
- JP1 — перемычка;
- C11, C12 — «NC»;
- U2 — антенна, это медь платы;
- площадки RST, TP_BOOT, TP_HOLD, TP_IRK.
