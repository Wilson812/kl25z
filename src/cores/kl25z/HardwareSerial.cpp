/*
 * HardwareSerial.cpp - UART serial port for the local KL25Z core
 */
#include "Arduino.h"
#include "HardwareSerial.h"

HardwareSerial *HardwareSerial::_instances[3] = {0, 0, 0};

HardwareSerial::HardwareSerial(UART_Type *uart, uint32_t clkMask, PORT_Type *port,
                               uint8_t rxBit, uint8_t txBit, uint8_t mux, IRQn_Type irq)
    : _uart(uart), _clkMask(clkMask), _port(port), _rxBit(rxBit), _txBit(txBit),
      _mux(mux), _irq(irq), _rxHead(0), _rxTail(0) {
    registerInstance(this);
}

void HardwareSerial::registerInstance(HardwareSerial *s) {
    for (int i = 0; i < 3; i++) {
        if (_instances[i] == 0) { _instances[i] = s; return; }
    }
}

/* Bus clock derived from the configured clock dividers.
 * SystemCoreClock is the core clock (MCGOUTCLK / (OUTDIV1 + 1)), so scale it
 * by (OUTDIV1 + 1) / (OUTDIV4 + 1) to get the bus clock.  With CLOCK_SETUP=1
 * (PEE, MCGOUTCLK=96 MHz, OUTDIV1=OUTDIV4=1) this is 48 MHz. */
static uint32_t kl25z_bus_clock(void) {
    uint32_t outdiv1 = (SIM->CLKDIV1 & SIM_CLKDIV1_OUTDIV1_MASK) >> SIM_CLKDIV1_OUTDIV1_SHIFT;
    uint32_t outdiv4 = (SIM->CLKDIV1 & SIM_CLKDIV1_OUTDIV4_MASK) >> SIM_CLKDIV1_OUTDIV4_SHIFT;
    return (uint32_t)(((uint64_t)SystemCoreClock * (outdiv1 + 1)) / (outdiv4 + 1));
}

void HardwareSerial::begin(unsigned long baud) {
    /* Enable peripheral and port clocks. */
    SIM->SCGC4 |= _clkMask;
    if (_port == PORTA) SIM->SCGC5 |= SIM_SCGC5_PORTA_MASK;
    else if (_port == PORTB) SIM->SCGC5 |= SIM_SCGC5_PORTB_MASK;
    else if (_port == PORTC) SIM->SCGC5 |= SIM_SCGC5_PORTC_MASK;
    else if (_port == PORTD) SIM->SCGC5 |= SIM_SCGC5_PORTD_MASK;
    else if (_port == PORTE) SIM->SCGC5 |= SIM_SCGC5_PORTE_MASK;

    /* Route the pins to the UART alternate function. */
    _port->PCR[_rxBit] = (_port->PCR[_rxBit] & ~PORT_PCR_MUX_MASK) | PORT_PCR_MUX(_mux);
    _port->PCR[_txBit] = (_port->PCR[_txBit] & ~PORT_PCR_MUX_MASK) | PORT_PCR_MUX(_mux);

    /* Reset the UART and program the baud rate. */
    _uart->C2 = 0;
    _uart->C1 = 0;

    /* UART0 (the LPSCI) can be clocked from MCGFLLCLK, MCGPLLCLK/2, OSCERCLK or
     * MCGIRCLK via SIM_SOPT2[UART0SRC]:
     *   00 = clock disabled, 01 = MCGFLLCLK/PLL, 10 = OSCERCLK, 11 = MCGIRCLK.
     * The core runs in FEI (internal reference) mode, where MCGFLLCLK is the
     * DCO/MCGOUTCLK, so select option 01 and use the core clock.  NOTE: 00 is
     * "clock disabled", not MCGFLLCLK - selecting 0 leaves the transmitter with
     * no shift clock and write() spins forever on TDRE.  UART1/UART2 are clocked
     * from the bus clock. */
    uint32_t clk;
    if (_uart == (UART_Type *)UART0) {
        SIM->SOPT2 = (SIM->SOPT2 & ~SIM_SOPT2_UART0SRC_MASK) | SIM_SOPT2_UART0SRC(1);
        uint32_t outdiv1 = (SIM->CLKDIV1 & SIM_CLKDIV1_OUTDIV1_MASK) >> SIM_CLKDIV1_OUTDIV1_SHIFT;
        clk = SystemCoreClock * (outdiv1 + 1);
    } else {
        clk = kl25z_bus_clock();
    }

    /* Round to the nearest divisor: sbr = round(clk / (16 * baud)). */
    uint32_t sbr = (clk + 8UL * baud) / (16UL * baud);
    if (sbr < 1) sbr = 1;
    if (sbr > 0x1FFF) sbr = 0x1FFF;
    _uart->BDH = (uint8_t)((sbr >> 8) & 0x1F);
    _uart->BDL = (uint8_t)(sbr & 0xFF);

    _rxHead = 0;
    _rxTail = 0;

    /* Enable transmitter, receiver and receive interrupt. */
    _uart->C2 = UART_C2_TE_MASK | UART_C2_RE_MASK | UART_C2_RIE_MASK;

    NVIC_ClearPendingIRQ(_irq);
    NVIC_EnableIRQ(_irq);
}

void HardwareSerial::end() {
    _uart->C2 = 0;
    NVIC_DisableIRQ(_irq);
}

int HardwareSerial::available() {
    return (int)((uint16_t)(_rxHead - _rxTail) % SERIAL_RX_BUFFER_SIZE);
}

int HardwareSerial::peek() {
    if (_rxHead == _rxTail) return -1;
    return _rxBuf[_rxTail];
}

int HardwareSerial::read() {
    if (_rxHead == _rxTail) return -1;
    uint8_t c = _rxBuf[_rxTail];
    _rxTail = (uint16_t)((_rxTail + 1) % SERIAL_RX_BUFFER_SIZE);
    return c;
}

void HardwareSerial::flush() {
    while (!(_uart->S1 & UART_S1_TC_MASK)) {
    }
}

size_t HardwareSerial::write(uint8_t c) {
    while (!(_uart->S1 & UART_S1_TDRE_MASK)) {
    }
    _uart->D = c;
    return 1;
}

void HardwareSerial::handleIrq() {
    uint8_t s1 = _uart->S1;
    if (s1 & UART_S1_RDRF_MASK) {
        uint8_t c = _uart->D; /* reading S1 then D clears RX flags */
        uint16_t next = (uint16_t)((_rxHead + 1) % SERIAL_RX_BUFFER_SIZE);
        if (next != _rxTail) {
            _rxBuf[_rxHead] = c;
            _rxHead = next;
        }
    } else if (s1 & (UART_S1_OR_MASK | UART_S1_NF_MASK | UART_S1_FE_MASK | UART_S1_PF_MASK)) {
        (void)_uart->D; /* clear error flags */
    }
}

void HardwareSerial::irqHandler(UART_Type *u) {
    for (int i = 0; i < 3; i++) {
        HardwareSerial *s = _instances[i];
        if (s && s->_uart == u) {
            s->handleIrq();
            return;
        }
    }
}

/* UART0: OpenSDA virtual COM port (D0/D1). */
HardwareSerial Serial((UART_Type *)UART0, SIM_SCGC4_UART0_MASK, PORTA, 1, 2, 2, UART0_IRQn);
/* UART2: D2 (PTD4) / D9 (PTD5). */
HardwareSerial Serial1((UART_Type *)UART2, SIM_SCGC4_UART2_MASK, PORTD, 4, 5, 3, UART2_IRQn);

extern "C" void UART0_IRQHandler(void) { HardwareSerial::irqHandler((UART_Type *)UART0); }
extern "C" void UART1_IRQHandler(void) { HardwareSerial::irqHandler((UART_Type *)UART1); }
extern "C" void UART2_IRQHandler(void) { HardwareSerial::irqHandler((UART_Type *)UART2); }
