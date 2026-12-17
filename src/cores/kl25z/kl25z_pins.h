#ifndef KL25Z_PINS_H
#define KL25Z_PINS_H

#include <stdint.h>
#include "MKL25Z4.h"

#define KL25Z_NO_ADC 0xFF

typedef struct {
  GPIO_Type *gpio;
  PORT_Type *port;
  uint8_t bit;
  uint8_t adc_channel; /* KL25Z_NO_ADC if not an ADC input */
} kl25z_pin_t;

extern const kl25z_pin_t kl25z_pins[];
extern const uint8_t kl25z_pins_count;

#endif
