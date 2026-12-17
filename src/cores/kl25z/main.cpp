/*
 * main.cpp - program entry point for the local KL25Z core
 */
#include "Arduino.h"

int main(void) {
    init();
    setup();
    for (;;) {
        loop();
    }
    return 0;
}
