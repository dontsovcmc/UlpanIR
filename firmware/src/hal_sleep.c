/* CH59x_LowPower and HAL_SleepInit as in vendor/ch592/BLE/HAL/SLEEP.c (SDK d839fa17), with hal_sleep_allow(). */
#include "hal_sleep.h"
#include "HAL.h"

static volatile bool allowed;

void hal_sleep_allow(bool on) { allowed = on; }

uint32_t CH59x_LowPower(uint32_t time) {
#if (defined(HAL_SLEEP)) && (HAL_SLEEP == TRUE)
    volatile uint32_t i;
    uint32_t time_sleep, time_curr;
    unsigned long irq_status;

    if (!allowed) return 1; /* stay awake: the stack polls again */
    /* wake up early: the high-frequency clock must be stable before the radio event */
    if (time <= WAKE_UP_RTC_MAX_TIME)
        time = time + (RTC_MAX_COUNT - WAKE_UP_RTC_MAX_TIME);
    else
        time = time - WAKE_UP_RTC_MAX_TIME;

    SYS_DisableAllIrq(&irq_status);
    time_curr = RTC_GetCycle32k();
    if (time < time_curr)
        time_sleep = time + (RTC_MAX_COUNT - time_curr);
    else
        time_sleep = time - time_curr;
    if ((time_sleep < SLEEP_RTC_MIN_TIME) || (time_sleep > SLEEP_RTC_MAX_TIME)) { /* too short or too long */
        SYS_RecoverIrq(irq_status);
        return 2;
    }
    RTC_SetTignTime(time);
    SYS_RecoverIrq(irq_status);
#if (DEBUG == Debug_UART1)
    while ((R8_UART1_LSR & RB_LSR_TX_ALL_EMP) == 0) __nop(); /* the log line goes out before the clock stops */
#endif
    if (!RTCTigFlag) {
        LowPower_Sleep(RB_PWR_RAM2K | RB_PWR_RAM24K | RB_PWR_EXTEND | RB_XT_PRE_EN);
        HSECFG_Current(HSE_RCur_100); /* back to rated current (lowered for sleep) */
        i = RTC_GetCycle32k();
        while (i == RTC_GetCycle32k()) {
        }
        return 0;
    }
#endif
    return 3;
}

void HAL_SleepInit(void) {
#if (defined(HAL_SLEEP)) && (HAL_SLEEP == TRUE)
    sys_safe_access_enable();
    R8_SLP_WAKE_CTRL |= RB_SLP_RTC_WAKE; /* RTC wakes */
    sys_safe_access_disable();
    sys_safe_access_enable();
    R8_RTC_MODE_CTRL |= RB_RTC_TRIG_EN; /* trigger mode */
    sys_safe_access_disable();
    PFIC_EnableIRQ(RTC_IRQn);
#endif
}
