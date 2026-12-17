/*
 * wiring_analog.c - analogRead (ADC0) and analogWrite (TPM) for the KL25Z core
 */
#include "Arduino.h"
#include "kl25z_pins.h"

typedef struct {
    TPM_Type *tpm;
    uint8_t channel;
    uint8_t mux;
    uint32_t clkMask;
} kl25z_pwm_t;

/* Returns the TPM channel able to drive the given Arduino pin, or 0. */
static const kl25z_pwm_t *pwm_for_pin(uint8_t pin) {
    static const kl25z_pwm_t table[] = {
        /* index = Arduino pin number; tpm, channel, mux, clock mask */
        [2]  = {TPM0, 4, 4, SIM_SCGC6_TPM0_MASK}, /* D2  PTD4 TPM0_CH4 */
        [3]  = {TPM1, 0, 3, SIM_SCGC6_TPM1_MASK}, /* D3  PTA12 TPM1_CH0 */
        [4]  = {TPM0, 1, 3, SIM_SCGC6_TPM0_MASK}, /* D4  PTA4 TPM0_CH1 */
        [5]  = {TPM0, 2, 3, SIM_SCGC6_TPM0_MASK}, /* D5  PTA5 TPM0_CH2 */
        [6]  = {TPM0, 4, 3, SIM_SCGC6_TPM0_MASK}, /* D6  PTC8 TPM0_CH4 */
        [7]  = {TPM0, 5, 3, SIM_SCGC6_TPM0_MASK}, /* D7  PTC9 TPM0_CH5 */
        [8]  = {TPM1, 1, 3, SIM_SCGC6_TPM1_MASK}, /* D8  PTA13 TPM1_CH1 */
        [9]  = {TPM0, 5, 4, SIM_SCGC6_TPM0_MASK}, /* D9  PTD5 TPM0_CH5 */
        [10] = {TPM0, 0, 4, SIM_SCGC6_TPM0_MASK}, /* D10 PTD0 TPM0_CH0 */
        [11] = {TPM0, 2, 4, SIM_SCGC6_TPM0_MASK}, /* D11 PTD2 TPM0_CH2 */
        [12] = {TPM0, 3, 4, SIM_SCGC6_TPM0_MASK}, /* D12 PTD3 TPM0_CH3 */
        [13] = {TPM0, 1, 4, SIM_SCGC6_TPM0_MASK}, /* D13 PTD1 TPM0_CH1 */
        [16] = {TPM1, 0, 3, SIM_SCGC6_TPM1_MASK}, /* A0  PTB0 TPM1_CH0 */
        [17] = {TPM1, 1, 3, SIM_SCGC6_TPM1_MASK}, /* A1  PTB1 TPM1_CH1 */
        [18] = {TPM2, 0, 3, SIM_SCGC6_TPM2_MASK}, /* A2  PTB2 TPM2_CH0 */
        [19] = {TPM2, 1, 3, SIM_SCGC6_TPM2_MASK}, /* A3  PTB3 TPM2_CH1 */
        [20] = {TPM0, 1, 4, SIM_SCGC6_TPM0_MASK}, /* A4  PTC2 TPM0_CH1 */
        [21] = {TPM0, 0, 4, SIM_SCGC6_TPM0_MASK}, /* A5  PTC1 TPM0_CH0 */
    };
    if (pin >= sizeof(table) / sizeof(table[0])) return 0;
    if (table[pin].tpm == 0) return 0;
    return &table[pin];
}

static void adc_init(void) {
    static bool done = false;
    if (done) return;
    SIM->SCGC6 |= SIM_SCGC6_ADC0_MASK;
    /* Bus clock / 2, 12-bit single-ended conversions. */
    ADC0->CFG1 = ADC_CFG1_ADICLK(1) | ADC_CFG1_MODE(1) | ADC_CFG1_ADIV(0);
    ADC0->CFG2 = 0;
    ADC0->SC2 = 0;
    ADC0->SC3 = 0;
    done = true;
}

uint16_t analogRead(uint8_t pin) {
    if (pin >= kl25z_pins_count) return 0;
    const kl25z_pin_t *p = &kl25z_pins[pin];
    if (p->adc_channel == KL25Z_NO_ADC) return 0;

    /* Analog mode: PORT MUX = 0 disables the digital path. */
    p->port->PCR[p->bit] &= ~PORT_PCR_MUX_MASK;

    return analogReadChannel(p->adc_channel);
}

uint16_t analogReadChannel(uint8_t channel) {
    adc_init();
    /* Analog mode: MUX = 0. */
    /* Caller is responsible for pin routing for direct channel use. */
    ADC0->SC1[0] = (uint32_t)(channel & ADC_SC1_ADCH_MASK);
    uint32_t guard = 200000;
    while (!(ADC0->SC1[0] & ADC_SC1_COCO_MASK)) {
        if (--guard == 0) break;
    }
    return (uint16_t)(ADC0->R[0] >> 2); /* 12-bit -> 10-bit Arduino range */
}

void analogReference(uint8_t mode) { (void)mode; }

void analogWrite(uint8_t pin, int val) {
    if (pin >= kl25z_pins_count) return;
    if (val <= 0) {
        digitalWrite(pin, LOW);
        return;
    }
    if (val >= 255) {
        digitalWrite(pin, HIGH);
        return;
    }

    const kl25z_pwm_t *pwm = pwm_for_pin(pin);
    if (!pwm) {
        digitalWrite(pin, val < 128 ? LOW : HIGH);
        return;
    }

    const kl25z_pin_t *p = &kl25z_pins[pin];

    /* Route pin to the TPM alternate function. */
    p->port->PCR[p->bit] = (p->port->PCR[p->bit] & ~PORT_PCR_MUX_MASK) |
                           PORT_PCR_MUX(pwm->mux);

    SIM->SCGC6 |= pwm->clkMask;

    /* TPM clock = OSCERCLK (8 MHz): PS=/8 -> 1 MHz, MOD=1000 -> 1 kHz. */
    SIM->SOPT2 = (SIM->SOPT2 & ~SIM_SOPT2_TPMSRC_MASK) | SIM_SOPT2_TPMSRC(2);

    TPM_Type *tpm = pwm->tpm;
    tpm->SC = 0;
    tpm->MOD = 1000;
    tpm->CONTROLS[pwm->channel].CnSC = TPM_CnSC_MSB_MASK | TPM_CnSC_ELSB_MASK;
    tpm->CONTROLS[pwm->channel].CnV = ((uint32_t)val * 1000UL) / 255UL;
    tpm->SC = (3 << 0) /* PS = /8 */ | (1 << 3) /* CMOD = increment */;
}
