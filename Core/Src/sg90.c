#include "sg90.h"
#include "stm32f4xx.h"

#define SG90_PIN             6U
#define SG90_TIMER_AF        2U
#define SG90_TICK_HZ         1000000U
#define SG90_PERIOD_US       20000U
#define SG90_CENTER_US       1500U
#define SG90_MIN_PULSE_US    1300U
#define SG90_MAX_PULSE_US    1700U

static uint32_t tim3_clock_hz(void)
{
    // SystemCoreClock 表示 HCLK。先按当前 RCC 配置刷新。
    SystemCoreClockUpdate();

    // STM32F407 的 RCC_CFGR.PPRE1 在位 12:10。
    // 编码 0xx、100、101、110、111 分别对应 /1、/2、/4、/8、/16。
    static const uint8_t apb1_dividers[8] = {1, 1, 1, 1, 2, 4, 8, 16};
    uint32_t ppre1 = (RCC->CFGR >> 10U) & 0x7U;
    uint32_t divider = apb1_dividers[ppre1];
    uint32_t pclk1 = SystemCoreClock / divider;

    return divider == 1U ? pclk1 : 2U * pclk1;
}

bool sg90_init(void)
{
    uint32_t timer_hz = tim3_clock_hz();

    // 驱动约定每计数一次正好为 1 µs。
    if (timer_hz < SG90_TICK_HZ || timer_hz % SG90_TICK_HZ != 0U) {
        return false;
    }

    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    (void)RCC->AHB1ENR;
    RCC->APB1ENR |= RCC_APB1ENR_TIM3EN;
    (void)RCC->APB1ENR;

    RCC->APB1RSTR |= RCC_APB1RSTR_TIM3RST;
    RCC->APB1RSTR &= ~RCC_APB1RSTR_TIM3RST;

    // 先准备好定时器，再把输出连接到 PA6。
    TIM3->PSC  = timer_hz / SG90_TICK_HZ - 1U;
    TIM3->ARR  = SG90_PERIOD_US - 1U;
    TIM3->CCR1 = SG90_CENTER_US;

    // CH1 为输出，PWM 模式 1，开启 CCR1 和 ARR 预装载。
    TIM3->CCMR1 = TIM_CCMR1_OC1M_2 | TIM_CCMR1_OC1M_1 | TIM_CCMR1_OC1PE;
    TIM3->CR1   = TIM_CR1_ARPE;
    TIM3->EGR   = TIM_EGR_UG;
    TIM3->SR    = 0U;

    // PA6 使用 AFR[0] 的第 27:24 位，复用 AF2，推挽，无上下拉。
    const uint32_t mode_shift = SG90_PIN * 2U;
    const uint32_t af_shift = SG90_PIN * 4U;

    GPIOA->AFR[0] = (GPIOA->AFR[0] & ~(0xFU << af_shift))
                  | (SG90_TIMER_AF << af_shift);
    GPIOA->OTYPER &= ~(1U << SG90_PIN);
    GPIOA->PUPDR  &= ~(3U << mode_shift);
    GPIOA->MODER   = (GPIOA->MODER & ~(3U << mode_shift))
                   | (2U << mode_shift);

    TIM3->CCER = TIM_CCER_CC1E;   // 通道 1 输出，高电平有效
    TIM3->CR1 |= TIM_CR1_CEN;     // 开始连续输出

    return true;
}

void sg90_set_pulse_us(uint16_t pulse_us)
{
    if (pulse_us < SG90_MIN_PULSE_US) {
        pulse_us = SG90_MIN_PULSE_US;
    }
    if (pulse_us > SG90_MAX_PULSE_US) {
        pulse_us = SG90_MAX_PULSE_US;
    }

    // 已打开预装载，新值从下一个 PWM 周期生效。
    TIM3->CCR1 = pulse_us;
}