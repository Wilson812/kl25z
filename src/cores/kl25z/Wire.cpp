/*
 * Wire.cpp - I2C master for the local KL25Z core.
 */
#include "Wire.h"

/* Kinetis I2C clock divider table (ICR) used to pick the closest rate. */
static const uint16_t ICR[0x40] = {
    20,  22,  24,  26,  28,  30,  34,  40,  28,  32,
    36,  40,  44,  48,  56,  68,  48,  56,  64,  72,
    80,  88,  104, 128, 80,  96,  112, 128, 144, 160,
    192, 240, 160, 192, 224, 256, 288, 320, 384, 480,
    320, 384, 448, 512, 576, 640, 768, 960, 640, 768,
    896, 1024, 1152, 1280, 1536, 1920, 1280, 1536, 1792, 2048,
    2304, 2560, 3072, 3840
};

static uint32_t wire_bus_clock(void) {
    uint32_t outdiv1 = (SIM->CLKDIV1 & SIM_CLKDIV1_OUTDIV1_MASK) >> SIM_CLKDIV1_OUTDIV1_SHIFT;
    uint32_t outdiv4 = (SIM->CLKDIV1 & SIM_CLKDIV1_OUTDIV4_MASK) >> SIM_CLKDIV1_OUTDIV4_SHIFT;
    return (uint32_t)(((uint64_t)SystemCoreClock * (outdiv1 + 1)) / (outdiv4 + 1));
}

/* Wait until the bus is idle (STOP completed).  Returns 0 on success. */
static int wire_wait_bus_free(I2C_Type *i2c) {
    uint32_t guard = 200000UL;
    while (i2c->S & I2C_S_BUSY_MASK) {
        if (--guard == 0) return 1;
    }
    return 0;
}

static void wire_enable_port(PORT_Type *port) {
    if (port == PORTA) SIM->SCGC5 |= SIM_SCGC5_PORTA_MASK;
    else if (port == PORTB) SIM->SCGC5 |= SIM_SCGC5_PORTB_MASK;
    else if (port == PORTC) SIM->SCGC5 |= SIM_SCGC5_PORTC_MASK;
    else if (port == PORTD) SIM->SCGC5 |= SIM_SCGC5_PORTD_MASK;
    else if (port == PORTE) SIM->SCGC5 |= SIM_SCGC5_PORTE_MASK;
}

TwoWire::TwoWire(I2C_Type *i2c, PORT_Type *sdaPort, uint8_t sdaBit,
                 PORT_Type *sclPort, uint8_t sclBit, uint8_t mux)
    : _i2c(i2c), _sdaPort(sdaPort), _sclPort(sclPort),
      _sdaBit(sdaBit), _sclBit(sclBit), _mux(mux), _clock(100000),
      _txLen(0), _txAddr(0), _busHeld(false),
      _rxLen(0), _rxIdx(0) {}

void TwoWire::begin() {
    SIM->SCGC4 |= (_i2c == I2C0) ? SIM_SCGC4_I2C0_MASK : SIM_SCGC4_I2C1_MASK;
    wire_enable_port(_sdaPort);
    wire_enable_port(_sclPort);

    _sdaPort->PCR[_sdaBit] = (_sdaPort->PCR[_sdaBit] & ~PORT_PCR_MUX_MASK) | PORT_PCR_MUX(_mux);
    _sclPort->PCR[_sclBit] = (_sclPort->PCR[_sclBit] & ~PORT_PCR_MUX_MASK) | PORT_PCR_MUX(_mux);

    _i2c->C1 = 0;
    _i2c->C2 = 0;
    configureFrequency(_clock);
    _i2c->C1 = I2C_C1_IICEN_MASK;
}

void TwoWire::end() { _i2c->C1 = 0; }

void TwoWire::setClock(uint32_t hz) {
    _clock = hz;
    configureFrequency(hz);
}

void TwoWire::configureFrequency(uint32_t hz) {
    uint32_t pclk = wire_bus_clock();
    uint8_t icr = 0;
    uint8_t mult = 0;
    uint32_t bestErr = 0xFFFFFFFFUL;

    for (uint8_t i = 1; i < 5; i *= 2) {
        for (uint8_t j = 0; j < 0x40; j++) {
            uint32_t ref = pclk / ((uint32_t)i * ICR[j]);
            if (ref > hz) continue;
            uint32_t err = hz - ref;
            if (err < bestErr) {
                icr = j;
                mult = (uint8_t)(i / 2);
                bestErr = err;
            }
        }
    }
    _i2c->F = (uint8_t)(icr | (mult << 6));
}

/* Wait for the current transfer to complete.  Returns 0 on success. */
int TwoWire::waitFlag() {
    uint32_t guard = 1000000UL;
    while (!(_i2c->S & I2C_S_IICIF_MASK)) {
        if (--guard == 0) return 1;
    }
    _i2c->S = I2C_S_IICIF_MASK; /* clear IICIF */
    return 0;
}

int TwoWire::start(uint8_t address) {
    if (!_busHeld) {
        /* The previous STOP must have completed, and any stale status flags
         * (IICIF, ARBL) plus the TXAK left over from a receive must be cleared
         * before a fresh START.  Otherwise the peripheral latches ARBL and
         * every following transfer fails. */
        wire_wait_bus_free(_i2c);
        _i2c->C1 &= ~(I2C_C1_MST_MASK | I2C_C1_TX_MASK | I2C_C1_TXAK_MASK |
                      I2C_C1_RSTA_MASK);
        _i2c->S = I2C_S_IICIF_MASK | I2C_S_ARBL_MASK;
        _i2c->C1 = I2C_C1_IICEN_MASK | I2C_C1_TX_MASK | I2C_C1_MST_MASK;
    } else {
        _i2c->C1 &= ~I2C_C1_TXAK_MASK;
        _i2c->C1 |= I2C_C1_TX_MASK | I2C_C1_RSTA_MASK; /* repeated start */
    }
    _i2c->D = address;
    if (waitFlag()) return 2;
    if (_i2c->S & I2C_S_ARBL_MASK) {
        _i2c->C1 &= ~(I2C_C1_MST_MASK | I2C_C1_TX_MASK);
        _i2c->S = I2C_S_ARBL_MASK | I2C_S_IICIF_MASK; /* clear so we can retry */
        return 4;
    }
    return (_i2c->S & I2C_S_RXAK_MASK) ? 2 : 0;
}

int TwoWire::writeByte(uint8_t data) {
    uint32_t guard = 1000000UL;
    while (!(_i2c->S & I2C_S_TCF_MASK)) {
        if (--guard == 0) return 3;
    }
    _i2c->D = data;
    if (waitFlag()) return 3;
    return (_i2c->S & I2C_S_RXAK_MASK) ? 3 : 0;
}

void TwoWire::stop() {
    /* Give the last ACK/NACK bit time to finish clocking out before pulling the
     * STOP.  If MST is cleared while a receive is still finishing, the module
     * never generates the STOP and leaves BUSY set (the next START then reports
     * arbitration lost).  Scale the settle with the configured SCL rate. */
    uint32_t scl = _clock ? _clock : 100000UL;
    uint32_t settle = (wire_bus_clock() / scl) * 2 + 50;   /* ~2 SCL periods */
    for (volatile uint32_t i = 0; i < settle; i++) { }

    /* Write C1 once, clearing MST/TX/TXAK/RSTA together. */
    uint8_t c1 = _i2c->C1;
    c1 &= ~(I2C_C1_MST_MASK | I2C_C1_TX_MASK | I2C_C1_TXAK_MASK | I2C_C1_RSTA_MASK);
    c1 |= I2C_C1_IICEN_MASK;
    _i2c->C1 = c1;
    wire_wait_bus_free(_i2c);                 /* let the STOP complete */
    _i2c->S = I2C_S_ARBL_MASK | I2C_S_IICIF_MASK; /* clear stray flags */
    _busHeld = false;
}

int TwoWire::readByte(uint8_t *data, bool ack) {
    if (ack) _i2c->C1 &= ~I2C_C1_TXAK_MASK;
    else _i2c->C1 |= I2C_C1_TXAK_MASK;
    if (waitFlag()) return 1;
    *data = _i2c->D;
    return 0;
}

void TwoWire::beginTransmission(uint8_t address) {
    _txAddr = address;
    _txLen = 0;
}

size_t TwoWire::write(uint8_t data) {
    if (_txLen >= WIRE_BUFFER_SIZE) return 0;
    _txBuf[_txLen++] = data;
    return 1;
}

size_t TwoWire::write(const uint8_t *data, size_t quantity) {
    size_t n = 0;
    while (quantity--) {
        if (write(*data++) == 0) break;
        n++;
    }
    return n;
}

uint8_t TwoWire::endTransmission(uint8_t sendStop) {
    int rc = start((uint8_t)(_txAddr << 1));
    if (rc == 0) {
        for (uint8_t i = 0; i < _txLen; i++) {
            rc = writeByte(_txBuf[i]);
            if (rc) break;
        }
    }
    if (sendStop) {
        stop();
    } else {
        _busHeld = true;
    }
    _txLen = 0;
    return (uint8_t)rc;
}

uint8_t TwoWire::requestFrom(uint8_t address, uint8_t quantity, uint8_t sendStop) {
    if (quantity > WIRE_BUFFER_SIZE) quantity = WIRE_BUFFER_SIZE;

    _rxLen = 0;
    _rxIdx = 0;

    int rc = start((uint8_t)((address << 1) | 1));
    if (rc != 0) {
        if (sendStop) stop();
        return 0;
    }

    /* Switch to receive. */
    _i2c->C1 &= ~I2C_C1_TX_MASK;

    /* NACK the last byte, ACK all others. */
    if (quantity == 1) _i2c->C1 |= I2C_C1_TXAK_MASK;
    else _i2c->C1 &= ~I2C_C1_TXAK_MASK;

    /* Dummy read starts the reception of the first byte. */
    (void)_i2c->D;

    uint8_t count = 0;
    for (uint8_t i = 0; i < quantity; i++) {
        if (i == (uint8_t)(quantity - 1)) {
            _i2c->C1 |= I2C_C1_TXAK_MASK; /* NACK */
        }
        if (waitFlag()) break;
        _rxBuf[count++] = _i2c->D;
    }

    if (sendStop) stop();
    else _busHeld = true;

    _rxLen = count;
    return count;
}

int TwoWire::available() { return _rxLen - _rxIdx; }

int TwoWire::read() {
    if (_rxIdx >= _rxLen) return -1;
    return _rxBuf[_rxIdx++];
}

int TwoWire::peek() {
    if (_rxIdx >= _rxLen) return -1;
    return _rxBuf[_rxIdx];
}

/* I2C1: Wi-Go sensors on PTE0/PTE1 (alt 6). */
TwoWire Wire(I2C1, PORTE, 0, PORTE, 1, 6);
/* I2C0: on-board MMA8451Q on PTE24/PTE25 (alt 5). */
TwoWire Wire1(I2C0, PORTE, 25, PORTE, 24, 5);
