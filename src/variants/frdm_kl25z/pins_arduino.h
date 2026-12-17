/*
 * pins_arduino.h - FRDM-KL25Z + Avnet Wi-Go (AES-KL-WIGO-ASY)
 *
 * Arduino R3 header mapping is taken from the FRDM-KL25Z schematics
 * (same mapping as the Zephyr "arduino-header-r3" description).
 *
 *   D0=PTA1  D1=PTA2  D2=PTD4  D3=PTA12 D4=PTA4  D5=PTA5  D6=PTC8  D7=PTC9
 *   D8=PTA13 D9=PTD5  D10=PTD0 D11=PTD2 D12=PTD3 D13=PTD1 D14=PTE0 D15=PTE1
 *   A0=PTB0  A1=PTB1  A2=PTB2  A3=PTB3  A4=PTC2  A5=PTC1
 *
 * Wi-Go specific signals (from the Avnet Wi-Go pinmap):
 *   I2C1:      SDA=PTE0 (D14), SCL=PTE1 (D15)  -> MAG3110, MPL3115A2
 *   SPI1:      SCK=PTB11, MOSI=PTD6, MISO=PTD7, CS=PTE4  -> S25FL216K flash
 *   Batt LEDs: low=PTB8, med=PTB9, full=PTB10
 *   Light:     analog=PTB0 (A0), enable=PTD5
 *
 * Wi-Fi (on-shield Murata LBWA1ZZVK7):
 *   The 76-pin list (ENABLE, RS232_RX/TX, SDA/SCL, SDA_EEPROM/SCL_EEPROM,
 *   FUNC2/FUNC4/FUNC5, SPI_CLK/DI/DO/CS/IRQ) matches a Marvell 88W8686-class
 *   module, NOT a TI CC3000.  It needs ~190 KB of host-loaded firmware and
 *   cannot run on a 128 KB KL25Z, so it is not supported by this core.
 *   Verified wiring (shield schematic, page 5 / connectors):
 *   SPI0:  CS=PTD0 (J2.06/D10), MOSI=PTD2 (J2.08/D11), MISO=PTD3 (J2.10/D12)
 *   SCK  = PTC5 (SPI0K_SCK via R24 fitted; R23 "Arduino SCK" is DNP, so
 *          D13/PTD1 is NOT the module clock) -> use the SPI_WIFI instance.
 *   ENABLE = WL_MOD_ENABLE = PTA13 (J2.02/D8), active high (100K pull-down R14)
 *   IRQ    = WL_SPI_IRQ    = PTA16 (J2.09, 10K pull-up R25), active low
 *
 * Free UART for an external module (e.g. ESP-01 on UART2):
 *   PTE22 = UART2_TX = J10.05, PTE23 = UART2_RX = J10.07; the shield does
 *   not connect J10 at all, so both pins are available.
 */

#ifndef Pins_Arduino_h
#define Pins_Arduino_h

#include <stdint.h>

#define NUM_DIGITAL_PINS 28
#define NUM_ANALOG_INPUTS 6

/* Arduino header digital pins */
#define D0 0
#define D1 1
#define D2 2
#define D3 3
#define D4 4
#define D5 5
#define D6 6
#define D7 7
#define D8 8
#define D9 9
#define D10 10
#define D11 11
#define D12 12
#define D13 13
#define D14 14
#define D15 15

/* Analog inputs (A0..A5) */
#define A0 16
#define A1 17
#define A2 18
#define A3 19
#define A4 20
#define A5 21

/* Extra FRDM/Wi-Go signals */
#define LED_RED 22      /* PTB18, active low */
#define LED_GREEN 23    /* PTB19, active low */
#define LED_BLUE D13    /* PTD1, active low */
#define LED_BUILTIN LED_BLUE

#define WIGO_FLASH_CS 24 /* PTE4  */
#define WIGO_LED_LOW 25  /* PTB8  */
#define WIGO_LED_MED 26  /* PTB9  */
#define WIGO_LED_FULL 27 /* PTB10 */

/* On-shield Wi-Fi module (LBWA1ZZVK7) */
#define WIGO_WIFI_EN D8   /* PTA13, WL_MOD_ENABLE, active high */
#define WIGO_WIFI_CS D10  /* PTD0, SPI0_PCS0 */
#define WIGO_WIFI_IRQ_PORT PORTA
#define WIGO_WIFI_IRQ_BIT 16 /* PTA16, not an Arduino digital pin */

/* Bus pins for reference / documentation */
#define PIN_WIRE_SDA D14
#define PIN_WIRE_SCL D15
#define PIN_WIRE1_SDA D14
#define PIN_WIRE1_SCL D15
#define PIN_SPI_CS D10
#define PIN_SPI_MOSI D11
#define PIN_SPI_MISO D12
#define PIN_SPI_SCK D13

#define digitalPinToInterrupt(p) ((p))
#define digitalPinHasPWM(p) \
  ((p) == D3 || (p) == D5 || (p) == D6 || (p) == D8 || (p) == D9 || (p) == D10)

#define analogInputToDigitalPin(p) ((p) + 16)
#define digitalPinToAnalogInput(p) ((p) >= 16 && (p) <= 21 ? (p) - 16 : -1)

#define SERIAL_PORT_MONITOR Serial

#endif /* Pins_Arduino_h */
