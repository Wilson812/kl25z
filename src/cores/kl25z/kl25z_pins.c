#include "kl25z_pins.h"

/*
 * Order must match pins_arduino.h:
 *   0..15  D0..D15
 *   16..21 A0..A5
 *   22     LED_RED      (PTB18)
 *   23     LED_GREEN    (PTB19)
 *   24     WIGO_FLASH_CS(PTE4)
 *   25     WIGO_LED_LOW (PTB8)
 *   26     WIGO_LED_MED (PTB9)
 *   27     WIGO_LED_FULL(PTB10)
 */
const kl25z_pin_t kl25z_pins[] = {
    {GPIOA, PORTA, 1,  KL25Z_NO_ADC}, /* D0  PTA1  UART0_RX */
    {GPIOA, PORTA, 2,  KL25Z_NO_ADC}, /* D1  PTA2  UART0_TX */
    {GPIOD, PORTD, 4,  KL25Z_NO_ADC}, /* D2  PTD4  UART2_RX */
    {GPIOA, PORTA, 12, KL25Z_NO_ADC}, /* D3  PTA12 TPM1_CH0 */
    {GPIOA, PORTA, 4,  KL25Z_NO_ADC}, /* D4  PTA4  (NMI) */
    {GPIOA, PORTA, 5,  KL25Z_NO_ADC}, /* D5  PTA5  TPM0_CH2 */
    {GPIOC, PORTC, 8,  KL25Z_NO_ADC}, /* D6  PTC8  TPM0_CH4 */
    {GPIOC, PORTC, 9,  KL25Z_NO_ADC}, /* D7  PTC9 */
    {GPIOA, PORTA, 13, KL25Z_NO_ADC}, /* D8  PTA13 TPM1_CH1 */
    {GPIOD, PORTD, 5,  KL25Z_NO_ADC}, /* D9  PTD5  TPM0_CH5 */
    {GPIOD, PORTD, 0,  KL25Z_NO_ADC}, /* D10 PTD0  SPI0_PCS0 */
    {GPIOD, PORTD, 2,  KL25Z_NO_ADC}, /* D11 PTD2  SPI0_MOSI */
    {GPIOD, PORTD, 3,  KL25Z_NO_ADC}, /* D12 PTD3  SPI0_MISO */
    {GPIOD, PORTD, 1,  5},            /* D13 PTD1  SPI0_SCK / blue LED / ADC0_SE5b */
    {GPIOE, PORTE, 0,  KL25Z_NO_ADC}, /* D14 PTE0  I2C1_SDA */
    {GPIOE, PORTE, 1,  KL25Z_NO_ADC}, /* D15 PTE1  I2C1_SCL */
    {GPIOB, PORTB, 0,  8},            /* A0  PTB0  ADC0_SE8  */
    {GPIOB, PORTB, 1,  9},            /* A1  PTB1  ADC0_SE9  */
    {GPIOB, PORTB, 2,  12},           /* A2  PTB2  ADC0_SE12 */
    {GPIOB, PORTB, 3,  13},           /* A3  PTB3  ADC0_SE13 */
    {GPIOC, PORTC, 2,  11},           /* A4  PTC2  ADC0_SE11 */
    {GPIOC, PORTC, 1,  15},           /* A5  PTC1  ADC0_SE15 */
    {GPIOB, PORTB, 18, KL25Z_NO_ADC}, /* LED_RED */
    {GPIOB, PORTB, 19, KL25Z_NO_ADC}, /* LED_GREEN */
    {GPIOE, PORTE, 4,  KL25Z_NO_ADC}, /* Wi-Go flash CS */
    {GPIOB, PORTB, 8,  KL25Z_NO_ADC}, /* Wi-Go batt LED low */
    {GPIOB, PORTB, 9,  KL25Z_NO_ADC}, /* Wi-Go batt LED med */
    {GPIOB, PORTB, 10, KL25Z_NO_ADC}, /* Wi-Go batt LED full */
};

const uint8_t kl25z_pins_count = sizeof(kl25z_pins) / sizeof(kl25z_pins[0]);
