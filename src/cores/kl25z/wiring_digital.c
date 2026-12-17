/*
 * wiring_digital.c - pinMode / digitalWrite / digitalRead for the KL25Z core
 */
#include "Arduino.h"
#include "kl25z_pins.h"

static inline const kl25z_pin_t *pin_desc(uint8_t pin) {
    if (pin >= kl25z_pins_count) return &kl25z_pins[0];
    return &kl25z_pins[pin];
}

void pinMode(uint8_t pin, uint8_t mode) {
    const kl25z_pin_t *p = pin_desc(pin);
    uint32_t mask = (1UL << p->bit);

    uint32_t pcr = p->port->PCR[p->bit];
    pcr &= ~(PORT_PCR_MUX_MASK | PORT_PCR_PE_MASK | PORT_PCR_PS_MASK);
    pcr |= PORT_PCR_MUX(1); /* GPIO */

    if (mode == OUTPUT) {
        p->gpio->PDDR |= mask;
    } else {
        p->gpio->PDDR &= ~mask;
        if (mode == INPUT_PULLUP) {
            pcr |= PORT_PCR_PE_MASK | PORT_PCR_PS_MASK;
        } else if (mode == INPUT_PULLDOWN) {
            pcr |= PORT_PCR_PE_MASK;
        }
    }
    p->port->PCR[p->bit] = pcr;
}

void digitalWrite(uint8_t pin, uint8_t val) {
    const kl25z_pin_t *p = pin_desc(pin);
    uint32_t mask = (1UL << p->bit);
    if (val) p->gpio->PSOR = mask;
    else p->gpio->PCOR = mask;
}

uint8_t digitalRead(uint8_t pin) {
    const kl25z_pin_t *p = pin_desc(pin);
    return (p->gpio->PDIR & (1UL << p->bit)) ? HIGH : LOW;
}

void togglePin(uint8_t pin) {
    const kl25z_pin_t *p = pin_desc(pin);
    p->gpio->PTOR = (1UL << p->bit);
}
