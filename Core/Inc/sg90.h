#ifndef SG90_H
#define SG90_H

#include <stdbool.h>
#include <stdint.h>

// 初始化 PA6 和 TIM3_CH1，成功后持续输出 1500 µs 中位脉冲。
bool sg90_init(void);

// 设置高电平宽度。首次空载试转限制在 1300～1700 µs。
void sg90_set_pulse_us(uint16_t pulse_us);

#endif