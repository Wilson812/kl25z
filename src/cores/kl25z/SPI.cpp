/*
 * SPI.cpp - SPI master for the local KL25Z core.
 */
#include "SPI.h"

static uint32_t spi_bus_clock(void) {
    uint32_t outdiv1 = (SIM->CLKDIV1 & SIM_CLKDIV1_OUTDIV1_MASK) >> SIM_CLKDIV1_OUTDIV1_SHIFT;
    uint32_t outdiv4 = (SIM->CLKDIV1 & SIM_CLKDIV1_OUTDIV4_MASK) >> SIM_CLKDIV1_OUTDIV4_SHIFT;
    return (uint32_t)(((uint64_t)SystemCoreClock * (outdiv1 + 1)) / (outdiv4 + 1));
}

static void spi_enable_port(PORT_Type *port) {
    if (port == PORTA) SIM->SCGC5 |= SIM_SCGC5_PORTA_MASK;
    else if (port == PORTB) SIM->SCGC5 |= SIM_SCGC5_PORTB_MASK;
    else if (port == PORTC) SIM->SCGC5 |= SIM_SCGC5_PORTC_MASK;
    else if (port == PORTD) SIM->SCGC5 |= SIM_SCGC5_PORTD_MASK;
    else if (port == PORTE) SIM->SCGC5 |= SIM_SCGC5_PORTE_MASK;
}

SPIClass::SPIClass(SPI_Type *spi, uint32_t clkMask,
                   PORT_Type *sckPort, uint8_t sckBit,
                   PORT_Type *mosiPort, uint8_t mosiBit,
                   PORT_Type *misoPort, uint8_t misoBit,
                   uint8_t mux)
    : _spi(spi), _clkMask(clkMask),
      _sckPort(sckPort), _mosiPort(mosiPort), _misoPort(misoPort),
      _sckBit(sckBit), _mosiBit(mosiBit), _misoBit(misoBit), _mux(mux),
      _bitOrder(MSBFIRST), _dataMode(SPI_MODE0), _clock(4000000UL) {}

void SPIClass::begin() {
    SIM->SCGC4 |= _clkMask;
    spi_enable_port(_sckPort);
    spi_enable_port(_mosiPort);
    spi_enable_port(_misoPort);

    _sckPort->PCR[_sckBit] = (_sckPort->PCR[_sckBit] & ~PORT_PCR_MUX_MASK) | PORT_PCR_MUX(_mux);
    _mosiPort->PCR[_mosiBit] = (_mosiPort->PCR[_mosiBit] & ~PORT_PCR_MUX_MASK) | PORT_PCR_MUX(_mux);
    _misoPort->PCR[_misoBit] = (_misoPort->PCR[_misoBit] & ~PORT_PCR_MUX_MASK) | PORT_PCR_MUX(_mux);

    _spi->C1 = 0;
    _spi->C2 = 0;
    applySettings();
}

void SPIClass::end() {
    _spi->C1 = 0;
}

void SPIClass::applySettings() {
    uint32_t bus = spi_bus_clock();

    /* SCK = bus / (SPPR+1) / 2^(SPR+1).  Pick the slowest-not-below the
     * requested clock, so we never run faster than the caller asked for. */
    uint32_t want = _clock ? _clock : 4000000UL;
    uint32_t div = (bus + want - 1) / want;
    if (div < 2) div = 2;

    uint8_t sppr_best = 0, spr_best = 0;
    uint32_t best = 0;
    bool found = false;
    uint8_t sppr, spr;
    for (sppr = 0; sppr < 8 && !found; sppr++) {
        for (spr = 0; spr < 16; spr++) {
            uint32_t d = (uint32_t)(sppr + 1) << (spr + 1);
            if (d >= div) {
                best = d; sppr_best = sppr; spr_best = spr;
                found = true;
                break;
            }
        }
    }
    if (!found) { best = 32768; sppr_best = 7; spr_best = 15; }
    (void)best;

    uint8_t c1 = SPI_C1_MSTR_MASK | SPI_C1_SPE_MASK;
    c1 |= (uint8_t)(_dataMode & (SPI_MODE3));
    if (_bitOrder == LSBFIRST) c1 |= 0x20; /* LSBFE */
    _spi->C1 = c1;
    _spi->BR = (uint8_t)(((sppr_best & 0x7) << 4) | (spr_best & 0x0F));
}

uint8_t SPIClass::transfer(uint8_t data) {
    while (!(_spi->S & SPI_S_SPTEF_MASK)) {
    }
    _spi->D = data;
    while (!(_spi->S & SPI_S_SPRF_MASK)) {
    }
    return _spi->D;
}

void SPIClass::transfer(void *buf, size_t count) {
    uint8_t *p = (uint8_t *)buf;
    while (count--) {
        *p = transfer(*p);
        p++;
    }
}

/* SPI0: SCK=PTD1, MOSI=PTD2, MISO=PTD3 (D13/D11/D12). */
SPIClass SPI(SPI0, SIM_SCGC4_SPI0_MASK, PORTD, 1, PORTD, 2, PORTD, 3, 2);

/* SPI1: SCK=PTB11, MOSI=PTD6, MISO=PTD7 (Wi-Go flash). */
SPIClass SPI_1(SPI1, SIM_SCGC4_SPI1_MASK, PORTB, 11, PORTD, 6, PORTD, 7, 2);

/* SPI0: SCK=PTC5, MOSI=PTD2, MISO=PTD3 (Wi-Go Wi-Fi / "Kinetis-L" pin set).
 * CS is PTD0 and must be driven manually.  Do not call pinMode/digitalWrite
 * on SCK/MOSI/MISO after begin() or the SPI alternate function is lost. */
SPIClass SPI_WIFI(SPI0, SIM_SCGC4_SPI0_MASK, PORTC, 5, PORTD, 2, PORTD, 3, 2);
