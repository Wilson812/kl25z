/*
 * SPI.h - SPI master for the local KL25Z core.
 *
 *   SPI   : SPI0 on the Arduino header  D13=SCK(PTD1) D11=MOSI(PTD2)
 *           D12=MISO(PTD3)  D10=CS(PTD0, drive manually)
 *   SPI_1 : SPI1 wired to the Wi-Go S25FL216K flash
 *           SCK=PTB11 MOSI=PTD6 MISO=PTD7 CS=PTE4 (drive WIGO_FLASH_CS)
 */
#ifndef SPI_h
#define SPI_h

#include "Arduino.h"

#define SPI_MODE0 0x00
#define SPI_MODE1 0x04
#define SPI_MODE2 0x08
#define SPI_MODE3 0x0C

class SPISettings {
  public:
    uint32_t clock;
    uint8_t bitOrder;
    uint8_t dataMode;

    SPISettings() : clock(4000000), bitOrder(MSBFIRST), dataMode(SPI_MODE0) {}
    SPISettings(uint32_t clk, uint8_t order, uint8_t mode)
        : clock(clk), bitOrder(order), dataMode(mode) {}
};

class SPIClass {
  private:
    SPI_Type *_spi;
    uint32_t _clkMask;
    PORT_Type *_sckPort, *_mosiPort, *_misoPort;
    uint8_t _sckBit, _mosiBit, _misoBit, _mux;
    uint8_t _bitOrder;
    uint8_t _dataMode;
    uint32_t _clock;

    void applySettings();

  public:
    SPIClass(SPI_Type *spi, uint32_t clkMask,
             PORT_Type *sckPort, uint8_t sckBit,
             PORT_Type *mosiPort, uint8_t mosiBit,
             PORT_Type *misoPort, uint8_t misoBit,
             uint8_t mux);

    void begin();
    void end();

    void beginTransaction(SPISettings settings) {
        _bitOrder = settings.bitOrder;
        _dataMode = settings.dataMode;
        if (settings.clock) _clock = settings.clock;
        applySettings();
    }
    void endTransaction() {}

    void setBitOrder(uint8_t order) { _bitOrder = order; applySettings(); }
    void setDataMode(uint8_t mode) { _dataMode = mode; applySettings(); }
    void setClockDivider(uint8_t divider) { (void)divider; }

    uint8_t transfer(uint8_t data);
    void transfer(void *buf, size_t count);
};

extern SPIClass SPI;    /* SPI0: Arduino header */
extern SPIClass SPI_1;  /* SPI1: Wi-Go flash */
extern SPIClass SPI_WIFI; /* SPI0: Wi-Go Wi-Fi (SCK=PTC5, CS=PTD0 manual) */

#endif
