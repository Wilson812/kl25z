/*
 * Wire.h - I2C master for the local KL25Z core.
 *
 *   Wire  : I2C1 on PTE0 (SDA) / PTE1 (SCL)  -> Wi-Go MAG3110 (0x0E),
 *           MPL3115A2 (0x60).  These are Arduino D14/D15.
 *   Wire1 : I2C0 on PTE24 (SCL) / PTE25 (SDA) -> on-board MMA8451Q (0x1D).
 *
 * Note: the Arduino header A4/A5 (PTC2/PTC1) are a second I2C1 pin option,
 * not I2C0.  Only one I2C1 pin pair can be routed at a time.
 */
#ifndef Wire_h
#define Wire_h

#include "Arduino.h"

#define WIRE_BUFFER_SIZE 32

class TwoWire {
  private:
    I2C_Type *_i2c;
    PORT_Type *_sdaPort, *_sclPort;
    uint8_t _sdaBit, _sclBit, _mux;
    uint32_t _clock;

    uint8_t _txBuf[WIRE_BUFFER_SIZE];
    uint8_t _txLen;
    uint8_t _txAddr;
    bool _busHeld;

    uint8_t _rxBuf[WIRE_BUFFER_SIZE];
    uint8_t _rxLen;
    uint8_t _rxIdx;

    void configureFrequency(uint32_t hz);
    int waitFlag();
    int start(uint8_t address);
    int writeByte(uint8_t data);
    void stop();
    int readByte(uint8_t *data, bool ack);

  public:
    TwoWire(I2C_Type *i2c, PORT_Type *sdaPort, uint8_t sdaBit,
            PORT_Type *sclPort, uint8_t sclBit, uint8_t mux);

    void begin();
    void begin(uint8_t address) { (void)address; begin(); }
    void end();
    void setClock(uint32_t hz);

    void beginTransmission(uint8_t address);
    void beginTransmission(int address) { beginTransmission((uint8_t)address); }
    size_t write(uint8_t data);
    size_t write(const uint8_t *data, size_t quantity);
    uint8_t endTransmission(uint8_t sendStop = 1);

    uint8_t requestFrom(uint8_t address, uint8_t quantity, uint8_t sendStop = 1);
    uint8_t requestFrom(int address, int quantity) {
        return requestFrom((uint8_t)address, (uint8_t)quantity, 1);
    }

    int available();
    int read();
    int peek();
    void flush() {}
};

extern TwoWire Wire;   /* I2C1: Wi-Go sensors */
extern TwoWire Wire1;  /* I2C0: on-board accelerometer */

#endif
