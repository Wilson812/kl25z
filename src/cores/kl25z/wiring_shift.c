/*
 * wiring_shift.c - shiftIn / shiftOut for the local KL25Z core
 */
#include "Arduino.h"

void shiftOut(uint8_t dataPin, uint8_t clockPin, uint8_t bitOrder, uint8_t val) {
    for (uint8_t i = 0; i < 8; i++) {
        if (bitOrder == LSBFIRST) {
            digitalWrite(dataPin, (val & (1 << i)) ? HIGH : LOW);
        } else {
            digitalWrite(dataPin, (val & (1 << (7 - i))) ? HIGH : LOW);
        }
        digitalWrite(clockPin, HIGH);
        digitalWrite(clockPin, LOW);
    }
}

uint8_t shiftIn(uint8_t dataPin, uint8_t clockPin, uint8_t bitOrder) {
    uint8_t value = 0;
    for (uint8_t i = 0; i < 8; i++) {
        digitalWrite(clockPin, HIGH);
        uint8_t bit = digitalRead(dataPin);
        if (bitOrder == LSBFIRST) value |= (uint8_t)(bit << i);
        else value |= (uint8_t)(bit << (7 - i));
        digitalWrite(clockPin, LOW);
    }
    return value;
}
