/*
 * startup_kl25z.c - vector table and reset handler for MKL25Z128VLK4
 *
 * The application is linked at 0x00000000 (no KL25 bootloader in use),
 * so the vector table is simply placed at the start of flash.
 */
#include <stdint.h>
#include "MKL25Z4.h"

extern uint32_t _sidata;
extern uint32_t _sdata;
extern uint32_t _edata;
extern uint32_t _sbss;
extern uint32_t _ebss;
extern uint32_t _estack;

extern void SystemInit(void);
extern int main(void);

extern void (*__preinit_array_start[])(void);
extern void (*__preinit_array_end[])(void);
extern void (*__init_array_start[])(void);
extern void (*__init_array_end[])(void);

void Reset_Handler(void);
void Default_Handler(void);

/* Weak defaults, overridden by the strong definitions in the core. */
void NMI_Handler(void)        __attribute__((weak, alias("Default_Handler")));
void HardFault_Handler(void)  __attribute__((weak, alias("Default_Handler")));
void SVC_Handler(void)        __attribute__((weak, alias("Default_Handler")));
void PendSV_Handler(void)     __attribute__((weak, alias("Default_Handler")));
void SysTick_Handler(void)    __attribute__((weak, alias("Default_Handler")));

void DMA0_IRQHandler(void)         __attribute__((weak, alias("Default_Handler")));
void DMA1_IRQHandler(void)         __attribute__((weak, alias("Default_Handler")));
void DMA2_IRQHandler(void)         __attribute__((weak, alias("Default_Handler")));
void DMA3_IRQHandler(void)         __attribute__((weak, alias("Default_Handler")));
void Reserved20_IRQHandler(void)   __attribute__((weak, alias("Default_Handler")));
void FTFA_IRQHandler(void)         __attribute__((weak, alias("Default_Handler")));
void LVD_LVW_IRQHandler(void)      __attribute__((weak, alias("Default_Handler")));
void LLWU_IRQHandler(void)         __attribute__((weak, alias("Default_Handler")));
void I2C0_IRQHandler(void)         __attribute__((weak, alias("Default_Handler")));
void I2C1_IRQHandler(void)         __attribute__((weak, alias("Default_Handler")));
void SPI0_IRQHandler(void)         __attribute__((weak, alias("Default_Handler")));
void SPI1_IRQHandler(void)         __attribute__((weak, alias("Default_Handler")));
void UART0_IRQHandler(void)        __attribute__((weak, alias("Default_Handler")));
void UART1_IRQHandler(void)        __attribute__((weak, alias("Default_Handler")));
void UART2_IRQHandler(void)        __attribute__((weak, alias("Default_Handler")));
void ADC0_IRQHandler(void)         __attribute__((weak, alias("Default_Handler")));
void CMP0_IRQHandler(void)         __attribute__((weak, alias("Default_Handler")));
void TPM0_IRQHandler(void)         __attribute__((weak, alias("Default_Handler")));
void TPM1_IRQHandler(void)         __attribute__((weak, alias("Default_Handler")));
void TPM2_IRQHandler(void)         __attribute__((weak, alias("Default_Handler")));
void RTC_IRQHandler(void)          __attribute__((weak, alias("Default_Handler")));
void RTC_Seconds_IRQHandler(void)  __attribute__((weak, alias("Default_Handler")));
void PIT_IRQHandler(void)          __attribute__((weak, alias("Default_Handler")));
void Reserved39_IRQHandler(void)   __attribute__((weak, alias("Default_Handler")));
void USB0_IRQHandler(void)         __attribute__((weak, alias("Default_Handler")));
void DAC0_IRQHandler(void)         __attribute__((weak, alias("Default_Handler")));
void TSI0_IRQHandler(void)         __attribute__((weak, alias("Default_Handler")));
void MCG_IRQHandler(void)          __attribute__((weak, alias("Default_Handler")));
void LPTMR0_IRQHandler(void)       __attribute__((weak, alias("Default_Handler")));
void Reserved45_IRQHandler(void)   __attribute__((weak, alias("Default_Handler")));
void PORTA_IRQHandler(void)        __attribute__((weak, alias("Default_Handler")));
void PORTD_IRQHandler(void)        __attribute__((weak, alias("Default_Handler")));

typedef void (*vector_t)(void);

__attribute__((section(".isr_vector"), used))
const vector_t g_vectors[48] = {
    (vector_t)&_estack,
    Reset_Handler,
    NMI_Handler,
    HardFault_Handler,
    0, 0, 0, 0, 0, 0, 0,
    SVC_Handler,
    0, 0,
    PendSV_Handler,
    SysTick_Handler,
    /* Device IRQs 0..31 */
    DMA0_IRQHandler,
    DMA1_IRQHandler,
    DMA2_IRQHandler,
    DMA3_IRQHandler,
    Reserved20_IRQHandler,
    FTFA_IRQHandler,
    LVD_LVW_IRQHandler,
    LLWU_IRQHandler,
    I2C0_IRQHandler,
    I2C1_IRQHandler,
    SPI0_IRQHandler,
    SPI1_IRQHandler,
    UART0_IRQHandler,
    UART1_IRQHandler,
    UART2_IRQHandler,
    ADC0_IRQHandler,
    CMP0_IRQHandler,
    TPM0_IRQHandler,
    TPM1_IRQHandler,
    TPM2_IRQHandler,
    RTC_IRQHandler,
    RTC_Seconds_IRQHandler,
    PIT_IRQHandler,
    Reserved39_IRQHandler,
    USB0_IRQHandler,
    DAC0_IRQHandler,
    TSI0_IRQHandler,
    MCG_IRQHandler,
    LPTMR0_IRQHandler,
    Reserved45_IRQHandler,
    PORTA_IRQHandler,
    PORTD_IRQHandler
};

/* Kinetis flash configuration field (0x400..0x40F).  These are the erased
 * defaults, which is what we want: unsecured, no flash protection, NMI
 * enabled.  Defining it explicitly guarantees the programmer writes known
 * values and never places code in this region. */
__attribute__((section(".flash_config"), used))
const uint8_t g_flash_config[16] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, /* backdoor key (disabled) */
    0xFF, 0xFF, 0xFF, 0xFF,                         /* FPROT3..FPROT0: unprotected */
    0xFE,                                           /* FSEC: unsecured, mass erase allowed */
    0xFF,                                           /* FOPT: defaults */
    0xFF,                                           /* FEPROT: no EEPROM protection */
    0xFF                                            /* FDPROT: no D-Flash protection */
};

static void run_constructors(void) {
    void (**p)(void);
    for (p = __preinit_array_start; p < __preinit_array_end; p++) (*p)();
    for (p = __init_array_start; p < __init_array_end; p++) (*p)();
}

void Reset_Handler(void) {
    uint32_t *src = &_sidata;
    uint32_t *dst = &_sdata;
    while (dst < &_edata) *dst++ = *src++;

    for (dst = &_sbss; dst < &_ebss; dst++) *dst = 0;

    SystemInit();
    run_constructors();
    main();

    for (;;) {
    }
}

void Default_Handler(void) {
    for (;;) {
    }
}

/* Normally provided by crti/crtn/crtbegin when the standard startup files
 * are linked.  We link with -nostartfiles, so provide them here. */
void _init(void) {}
void _fini(void) {}
void *__dso_handle __attribute__((visibility("hidden"))) = 0;
