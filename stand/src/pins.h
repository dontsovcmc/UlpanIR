// Выводы ESP32-C6 Super Mini к гребёнке J1 пульта. Источник правды — таблица в stand/README.md (design §7).
// Вне команд все — вход без подтяжки. Не заняты: GPIO8, GPIO9, GPIO15 (стяжки и светодиоды Super Mini),
// GPIO12, GPIO13 (USB), GPIO16, GPIO17 (UART0, GPIO16 с самого сброса держит 1).
#pragma once

#ifdef TARGET_S3
// ESP32-S3 Super Mini (в наличии распаяны GPIO1–5 и контакты TX/RX = GPIO43/44, GPIO6 не распаян).
// Кнопки и SWCLK/SWDIO ведутся регистрами банка 0, поэтому им нужны GPIO < 32; АЦП — только GPIO1–5.
#define PIN_SWCLK 1     // J1.5 SWCLK (PB15)
#define PIN_SWDIO 2     // J1.4 SWDIO (PB14)
#define PIN_BTN_A 4     // J1.1 BTNB_N, кнопка A (SW1, ближе к светодиоду)
#define PIN_BTN_B 3     // J1.2 BTNA_N, кнопка B (SW2, у петли)
#define PIN_VBAT_SW 5   // J1.8 VBAT_SW, АЦП1
#define PIN_LOG_RX 44   // J1.6 TX пульта (PA9): UART1 115200 8N1; контакт «RX» платы
#define PIN_IR 43       // выход ИК-приёмника: RMT RX; контакт «TX» платы (ROM-лог при сбросе — только выход, безвреден)
// PIN_IRK нет: свободных выводов не осталось, `#carrier` на S3 не работает
#else
#define PIN_BTN_A 2     // J1.1 BTNB_N, кнопка A (SW1): только 0 или вход
#define PIN_BTN_B 1     // J1.2 BTNA_N, кнопка B (SW2): только 0 или вход
#define PIN_SWCLK 18    // J1.5 SWCLK (PB15): выход только во время сеанса отладки
#define PIN_SWDIO 19    // J1.4 SWDIO (PB14): встроенная подтяжка только во время сеанса
#define PIN_LOG_RX 4    // J1.6 TX пульта (PA9): приём лога UART1 115200 8N1, без подтяжки
#define PIN_VBAT_SW 0   // J1.8 VBAT_SW: АЦП, встроенная подтяжка к земле разряжает C4
#define PIN_IR 3        // выход ИК-приёмника 38 кГц: RMT RX
#define PIN_IRK 5       // площадка IRK пульта (сток Q4): `#carrier`, RMT RX 80 МГц, встроенная подтяжка к 3V3
#endif
