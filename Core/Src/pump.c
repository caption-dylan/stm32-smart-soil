#include "pump.h"
#include "stm32f4xx.h"

#define PUMP_IA_PIN 0U
#define PUMP_IB_PIN 1U
#define PUMP_IA_MASK (1U << PUMP_IA_PIN)
#define PUMP_IB_MASK (1U << PUMP_IB_PIN)
#define PUMP_MASK (PUMP_IA_MASK | PUMP_IB_MASK)
#define PUMP_MODE_MASK ((3U << (2U * PUMP_IA_PIN)) | (3U << (2U * PUMP_IB_PIN)))

static bool initialized;

void pump_init(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;
    (void)RCC->AHB1ENR;

    // Preload both outputs low before enabling push-pull output mode.
    GPIOB->BSRR = PUMP_MASK << 16U;
    GPIOB->OTYPER &= ~PUMP_MASK;
    GPIOB->OSPEEDR &= ~PUMP_MODE_MASK;
    GPIOB->PUPDR = (GPIOB->PUPDR & ~PUMP_MODE_MASK)
                 | (2U << (2U * PUMP_IA_PIN))
                 | (2U << (2U * PUMP_IB_PIN));
    GPIOB->MODER = (GPIOB->MODER & ~PUMP_MODE_MASK)
                 | (1U << (2U * PUMP_IA_PIN))
                 | (1U << (2U * PUMP_IB_PIN));
    initialized = true;
}

void pump_set_running(bool running)
{
    if (!initialized) {
        return;
    }

    // One atomic BSRR write: run = IA high / IB low, stop = both low.
    GPIOB->BSRR = running
        ? (PUMP_IA_MASK | (PUMP_IB_MASK << 16U))
        : (PUMP_MASK << 16U);
}
