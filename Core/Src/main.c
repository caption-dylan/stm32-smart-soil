/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "sg90.h"
#include "pump.h"
#include <stdio.h>
#include <stdbool.h>

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define SOIL_PUMP_THRESHOLD 2000U

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
// PA4 -> ADC1_IN4，单通道、单次转换、12 位分辨率。
static void soil_adc_init(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    (void)RCC->AHB1ENR;

    RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;
    (void)RCC->APB2ENR;

    // PA4 的 MODER[9:8] = 11，模拟模式；关闭内部上下拉。
    GPIOA->MODER |= 3U << (4U * 2U);
    GPIOA->PUPDR &= ~(3U << (4U * 2U));

    ADC1->CR2 = 0U;   // 配置前关闭 ADC
    ADC1->CR1 = 0U;   // 12 位分辨率

    // F407 的 ADC 公共时钟选 PCLK2 / 4。
    // 即使 PCLK2 = 84 MHz，ADC 时钟也只有 21 MHz。
    ADC->CCR = (ADC->CCR & ~ADC_CCR_ADCPRE) | ADC_CCR_ADCPRE_0;

    // 通道 4 对应 SMPR2[14:12]；111 表示 480 个采样周期。
    ADC1->SMPR2 |= 7U << (4U * 3U);

    ADC1->SQR1 = 0U;  // 常规序列长度为 1
    ADC1->SQR3 = 4U;  // 序列的第一个通道是通道 4
    ADC1->SR = 0U;
    ADC1->CR2 = ADC_CR2_ADON;

    HAL_Delay(1);     // 等 ADC 上电稳定
}

// 连续采 8 次取平均，减少单次读数的跳动。
static bool soil_adc_read(uint16_t *raw)
{
    uint32_t sum = 0U;

    for (uint32_t i = 0U; i < 8U; ++i) {
        uint32_t start_ms = HAL_GetTick();
        ADC1->CR2 |= ADC_CR2_SWSTART;

        while ((ADC1->SR & ADC_SR_EOC) == 0U) {
            if (HAL_GetTick() - start_ms >= 10U) {
                return false;
            }
        }

        sum += ADC1->DR;  // 读取结果，同时清除 EOC
    }

    *raw = (uint16_t)(sum / 8U);
    return true;
}

// PA9 -> USART1_TX -> 板载 USB 转串口，115200，8N1。
static void monitor_uart_init(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    (void)RCC->AHB1ENR;

    RCC->APB2ENR |= RCC_APB2ENR_USART1EN;
    (void)RCC->APB2ENR;

    // PA9 选复用功能 AF7，即 USART1_TX。
    // PA9 在 AFR[1] 内的偏移是 (9 - 8) * 4 = 4。
    GPIOA->AFR[1] = (GPIOA->AFR[1] & ~(0xFU << 4U)) | (7U << 4U);
    GPIOA->OTYPER &= ~(1U << 9U);
    GPIOA->PUPDR &= ~(3U << 18U);
    GPIOA->MODER = (GPIOA->MODER & ~(3U << 18U)) | (2U << 18U);

    USART1->CR1 = 0U;
    USART1->CR2 = 0U;
    USART1->CR3 = 0U;

    // 默认 16 倍过采样。USART1 使用 APB2 总线时钟。
    USART1->BRR = (HAL_RCC_GetPCLK2Freq() + 57600U) / 115200U;
    USART1->CR1 = USART_CR1_TE | USART_CR1_UE;
}

static void monitor_uart_write(const char *text)
{
    while (*text != '\0') {
        while ((USART1->SR & USART_SR_TXE) == 0U) {
            // 等待发送数据寄存器空闲
        }
        USART1->DR = (uint8_t)*text++;
    }
}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */
  pump_init(); // 默认停止，先于系统时钟配置和 ADC 采样

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  /* USER CODE BEGIN 2 */

  /*
  if (!sg90_init()) {
      Error_Handler();
  }

  HAL_Delay(1000);              // 初始化后在中位停留 1 秒
  sg90_set_pulse_us(1300);      // 向一侧转
  HAL_Delay(1000);
  sg90_set_pulse_us(1700);      // 向另一侧转
  HAL_Delay(1000);
  sg90_set_pulse_us(1500);      // 回到中位
*/

  monitor_uart_init();
  monitor_uart_write("\r\nBOOT: USART1 PA9 OK\r\n");
  soil_adc_init();

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    uint16_t raw;

    if (soil_adc_read(&raw)) {
        const bool pump_on = raw <= SOIL_PUMP_THRESHOLD;
        pump_set_running(pump_on);
        // 按 ADC 参考电压 3300 mV 估算。raw 本身不依赖这个估算值。
        uint32_t millivolts = ((uint32_t)raw * 3300U + 2047U) / 4095U;

        char line[96];
        snprintf(line, sizeof(line), "soil_raw=%u, aout=%lu mV, pump=%s\r\n",
                (unsigned)raw, (unsigned long)millivolts, pump_on ? "ON" : "OFF");
        monitor_uart_write(line);
    } else {
        pump_set_running(false);
        monitor_uart_write("soil ADC timeout, pump=OFF\r\n");
    }

    HAL_Delay(500);
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  pump_set_running(false);
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
