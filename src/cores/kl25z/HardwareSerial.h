/*
 * HardwareSerial.h - UART serial port for the local KL25Z core
 */
#ifndef HardwareSerial_h
#define HardwareSerial_h

#include <stdint.h>
#include "Stream.h"
#include "MKL25Z4.h"

#ifndef SERIAL_RX_BUFFER_SIZE
#define SERIAL_RX_BUFFER_SIZE 64
#endif

class HardwareSerial : public Stream {
  private:
    UART_Type *_uart;
    uint32_t _clkMask;
    PORT_Type *_port;
    uint8_t _rxBit;
    uint8_t _txBit;
    uint8_t _mux;
    IRQn_Type _irq;

    volatile uint8_t _rxBuf[SERIAL_RX_BUFFER_SIZE];
    volatile uint16_t _rxHead;
    volatile uint16_t _rxTail;

    void handleIrq();

    static HardwareSerial *_instances[3];
    static void registerInstance(HardwareSerial *s);

  public:
    HardwareSerial(UART_Type *uart, uint32_t clkMask, PORT_Type *port,
                   uint8_t rxBit, uint8_t txBit, uint8_t mux, IRQn_Type irq);

    void begin(unsigned long baud);
    void begin(unsigned long baud, uint8_t config) { (void)config; begin(baud); }
    void end();

    int available();
    int peek();
    int read();
    void flush();

    size_t write(uint8_t c);
    using Print::write;

    operator bool() { return true; }

    static void irqHandler(UART_Type *u);
};

extern HardwareSerial Serial;   /* UART0: D0=RX(PTA1), D1=TX(PTA2) -> OpenSDA VCOM */
extern HardwareSerial Serial1;  /* UART2: D2=RX(PTD4), D9=TX(PTD5) */

#endif
