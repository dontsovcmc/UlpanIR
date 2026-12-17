# Настройки заказа JLCPCB — плата v0.1

Параметры, с которыми заказываются плата и пайка у JLCPCB. Количество задаётся при заказе. Названия параметров — как на сайте JLCPCB.

Файлы из этой папки: `Gerber_UlpanIR_v0.2_0.8mm_2026-12-17.zip`, `UlpanIR_BOM_jlcpcb.csv`, `UlpanIR_CPL_jlcpcb.csv`.

## 1. Изготовление платы (PCB prototype)

| Параметр JLCPCB | Значение | Примечание |
|---|---|---|
| Gerber file | `Gerber_UlpanIR_v0.2_0.8mm_2026-12-17.zip` | |
| Base Material | FR-4 | |
| Layers | 2 | |
| Dimension | 37.18 × 22.5 mm (v0.2; у v0.1 — 33.75 × 22.5) | определяет калькулятор по контуру |
| Product Type | Industrial/Consumer electronics | |
| Different Design | 1 | |
| Delivery Format | Single PCB | без панели |
| PCB Thickness | **0.8 mm** | почему — `README.md` |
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
| Product Description | Reserch\Education\DIY\Entertainment / Development Board — HS Code 847330 | так написано в списке JLCPCB |

### Детали

Все 20 строк `UlpanIR_BOM_jlcpcb.csv` подбираются по кодам LCSC автоматически, невыбранных нет.
Калькулятор показывает 19 позиций: две строки 100 нФ C1525 он считает одной.

Что JLCPCB не паяет — `README.md`.
