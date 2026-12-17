/*
 * WInterrupts.c - external pin interrupts for the KL25Z core.
 *
 * The KL25Z only routes pin-detect interrupts through PORTA and PORTD,
 * so attachInterrupt() is supported on PORTA/PORTD pins only.
 */
#include "Arduino.h"
#include "kl25z_pins.h"

static voidFuncPtr handlersA[32];
static voidFuncPtr handlersD[32];

static uint8_t irqc_for_mode(int mode) {
    switch (mode) {
        case RISING:  return 0x9;
        case FALLING: return 0xA;
        case CHANGE:  return 0xB;
        default:      return 0x0;
    }
}

void attachInterrupt(uint8_t interruptNum, voidFuncPtr userFunc, int mode) {
    if (interruptNum >= kl25z_pins_count) return;
    const kl25z_pin_t *p = &kl25z_pins[interruptNum];
    uint8_t irqc = irqc_for_mode(mode);

    if (p->port == PORTA) {
        handlersA[p->bit] = userFunc;
        p->port->PCR[p->bit] = (p->port->PCR[p->bit] &
                                ~(PORT_PCR_MUX_MASK | PORT_PCR_IRQC_MASK)) |
                               PORT_PCR_MUX(1) | (irqc << PORT_PCR_IRQC_SHIFT);
        p->port->ISFR = (1UL << p->bit);
        NVIC_ClearPendingIRQ(PORTA_IRQn);
        NVIC_EnableIRQ(PORTA_IRQn);
    } else if (p->port == PORTD) {
        handlersD[p->bit] = userFunc;
        p->port->PCR[p->bit] = (p->port->PCR[p->bit] &
                                ~(PORT_PCR_MUX_MASK | PORT_PCR_IRQC_MASK)) |
                               PORT_PCR_MUX(1) | (irqc << PORT_PCR_IRQC_SHIFT);
        p->port->ISFR = (1UL << p->bit);
        NVIC_ClearPendingIRQ(PORTD_IRQn);
        NVIC_EnableIRQ(PORTD_IRQn);
    }
}

void detachInterrupt(uint8_t interruptNum) {
    if (interruptNum >= kl25z_pins_count) return;
    const kl25z_pin_t *p = &kl25z_pins[interruptNum];
    if (p->port == PORTA) {
        handlersA[p->bit] = 0;
    } else if (p->port == PORTD) {
        handlersD[p->bit] = 0;
    } else {
        return;
    }
    p->port->PCR[p->bit] &= ~PORT_PCR_IRQC_MASK;
}

void PORTA_IRQHandler(void) {
    uint32_t flags = PORTA->ISFR;
    PORTA->ISFR = flags;
    for (uint8_t i = 0; i < 32; i++) {
        if ((flags & (1UL << i)) && handlersA[i]) handlersA[i]();
    }
}

void PORTD_IRQHandler(void) {
    uint32_t flags = PORTD->ISFR;
    PORTD->ISFR = flags;
    for (uint8_t i = 0; i < 32; i++) {
        if ((flags & (1UL << i)) && handlersD[i]) handlersD[i]();
    }
}
