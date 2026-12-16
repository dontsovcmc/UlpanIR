/* Host tests for the session of the Bluetooth mode: every row of design.md decision 4 (add-ble-hid-modes). */
#include "hid_session.h"
#include "config.h"
#include <stdio.h>

static int fails;
#define CHECK(c)                                                    \
    do {                                                            \
        if (!(c)) {                                                 \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c);    \
            fails++;                                                \
        }                                                           \
    } while (0)

/* старт по нажатию: поиск, нажатие запомнено; связь не позже 5 с — клавиша отправлена */
static void test_wake_press_sent(void) {
    hid_session_t s;
    hid_session_start(&s, 0);
    CHECK(hid_session_tick(&s, 10) == HS_SEARCH);
    CHECK(hid_session_press(&s, 100, HB_A) == HB_NONE);
    CHECK(hid_session_linked(&s, 100 + HID_FIRST_PRESS_MS) == HB_A); /* spec "Сопряжённый ноутбук рядом" */
    CHECK(hid_session_tick(&s, 5200) == HS_LINKED);
}

/* связь позже 5 с — запомненное нажатие отброшено */
static void test_wake_press_late(void) {
    hid_session_t s;
    hid_session_start(&s, 0);
    hid_session_press(&s, 100, HB_B);
    CHECK(hid_session_linked(&s, 100 + HID_FIRST_PRESS_MS + 1) == HB_NONE);
    CHECK(s.state == HS_LINKED);
}

/* нажатие без связи — отброшено (кроме первого) */
static void test_press_without_link(void) {
    hid_session_t s;
    hid_session_start(&s, 0);
    hid_session_press(&s, 100, HB_A);
    CHECK(hid_session_press(&s, 900, HB_B) == HB_NONE);
    CHECK(hid_session_press(&s, 1500, HB_A) == HB_NONE);
    CHECK(hid_session_linked(&s, 2000) == HB_A); /* only the first one, once */
    CHECK(hid_session_press(&s, 2100, HB_B) == HB_B); /* spec "Связь уже есть": right away */
    CHECK(hid_session_press(&s, 2200, HB_CONFIG) == HB_NONE);
}

/* поиск дольше 30 с — выключиться */
static void test_search_timeout(void) {
    hid_session_t s;
    hid_session_start(&s, 1000);
    hid_session_press(&s, 1000, HB_A);
    CHECK(hid_session_tick(&s, 1000 + HID_SEARCH_MS - 1) == HS_SEARCH);
    CHECK(hid_session_tick(&s, 1000 + HID_SEARCH_MS) == HS_OFF); /* spec "Ноутбука нет рядом" */
    CHECK(hid_session_linked(&s, 1000 + HID_SEARCH_MS + 1) == HB_NONE && s.state == HS_OFF);
}

/* отключение после связи — выключиться; отключение до шифрования — поиск дальше */
static void test_disconnect(void) {
    hid_session_t s;
    hid_session_start(&s, 0);
    hid_session_disconnected(&s); /* pairing broke off: not linked yet */
    CHECK(hid_session_tick(&s, 100) == HS_SEARCH);
    hid_session_linked(&s, 200);
    hid_session_disconnected(&s); /* spec "Урок закончился" */
    CHECK(hid_session_tick(&s, 300) == HS_OFF);
}

/* 60 мин без нажатий — выключиться; нажатие продлевает */
static void test_idle(void) {
    hid_session_t s;
    hid_session_start(&s, 0);
    hid_session_linked(&s, 1000);
    CHECK(hid_session_tick(&s, 1000 + HID_IDLE_MS - 1) == HS_LINKED);
    hid_session_press(&s, 1000 + HID_IDLE_MS - 1, HB_A);
    CHECK(hid_session_tick(&s, 1000 + HID_IDLE_MS + 100) == HS_LINKED);
    CHECK(hid_session_tick(&s, 1000 + 2 * HID_IDLE_MS - 1) == HS_OFF); /* spec "Пульт забыли на столе" */
}

static void test_led(void) {
    hid_session_t s;
    hid_session_start(&s, 0);
    CHECK(hid_session_led(&s, 0) && hid_session_led(&s, HID_BLINK_ON_MS - 1));
    CHECK(!hid_session_led(&s, HID_BLINK_ON_MS) && !hid_session_led(&s, 999));
    CHECK(hid_session_led(&s, 1000));
    hid_session_linked(&s, 2500); /* no woken press: dark */
    CHECK(!hid_session_led(&s, 2500));
    hid_session_press(&s, 3000, HB_A);
    CHECK(hid_session_led(&s, 3000) && hid_session_led(&s, 3000 + HID_FLASH_MS - 1));
    CHECK(!hid_session_led(&s, 3000 + HID_FLASH_MS));
}

int main(void) {
    test_wake_press_sent();
    test_wake_press_late();
    test_press_without_link();
    test_search_timeout();
    test_disconnect();
    test_idle();
    test_led();
    if (fails) return 1;
    printf("test_hid_session: ok\n");
    return 0;
}
