/*
 * WMath.cpp - random()/map()/makeWord() for the local KL25Z core
 */
#include "Arduino.h"

static uint32_t g_rng = 1;

void randomSeed(unsigned long seed) {
    if (seed != 0) g_rng = (uint32_t)seed;
}

static uint32_t next_random(void) {
    /* 32-bit LCG (Numerical Recipes constants). */
    g_rng = g_rng * 1664525UL + 1013904223UL;
    return (g_rng >> 8) & 0x00FFFFFFUL;
}

long random(long howbig) {
    if (howbig <= 0) return 0;
    return (long)(next_random() % (uint32_t)howbig);
}

long random(long howsmall, long howbig) {
    if (howsmall >= howbig) return howsmall;
    return random(howbig - howsmall) + howsmall;
}

long map(long x, long in_min, long in_max, long out_min, long out_max) {
    return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}

uint16_t makeWord(uint16_t w) { return w; }
uint16_t makeWord(uint8_t h, uint8_t l) { return (uint16_t)(((uint16_t)h << 8) | l); }
