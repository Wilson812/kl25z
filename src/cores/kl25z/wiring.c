/*
 * wiring.c - timebase, init and delay for the local KL25Z core
 */
#include "Arduino.h"

static volatile uint32_t g_millis = 0;

void initVariant(void) __attribute__((weak));
void initVariant(void) {}

/* SysTick fires every 1 ms. */
void SysTick_Handler(void) { g_millis++; }

void init(void) {
    /* Enable clocks for all GPIO ports. */
    SIM->SCGC5 |= SIM_SCGC5_PORTA_MASK | SIM_SCGC5_PORTB_MASK |
                  SIM_SCGC5_PORTC_MASK | SIM_SCGC5_PORTD_MASK |
                  SIM_SCGC5_PORTE_MASK;

    /* 1 ms system tick. */
    SysTick_Config(SystemCoreClock / 1000);

    initVariant();
}

unsigned long millis(void) { return g_millis; }

unsigned long micros(void) {
    uint32_t ms, val;
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    ms = g_millis;
    val = SysTick->VAL;
    if (!primask) __enable_irq();

    uint32_t load = SysTick->LOAD;
    uint32_t elapsed = load - val;
    uint32_t us = elapsed / (SystemCoreClock / 1000000UL);
    return ms * 1000UL + us;
}

void delay(unsigned long ms) {
    uint32_t start = micros();
    uint32_t wait = ms * 1000UL;
    while ((micros() - start) < wait) {
    }
}

void delayMicroseconds(unsigned int us) {
    while (us--) {
        for (volatile uint8_t i = 0; i < 12; i++) {
            __NOP();
        }
    }
}
