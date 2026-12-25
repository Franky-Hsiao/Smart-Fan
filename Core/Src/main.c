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
#include "adc.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <string.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define TEMP_MIN_C 24.0f
#define TEMP_MAX_C 31.0f
#define DUTY_MIN_PCT 20U
#define DUTY_MAX_PCT 100U
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
volatile uint8_t btn_pressed_flag = 0;
uint8_t fan_enabled = 0;
uint8_t fan_duty = 0;

uint32_t last_btn_tick = 0;
uint32_t adc_raw_avg = 0;
uint32_t last_temp_tick = 0;

char msg[64];

float temp_c = 0.0f;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
static void Read_TMP36_TempC(void);
static uint8_t Calc_Fan_Duty(float temp);
static void Set_Fan_PWM_Duty(uint8_t duty_percent);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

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

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_USART2_UART_Init();
  MX_ADC1_Init();
  MX_TIM4_Init();
  /* USER CODE BEGIN 2 */
  HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_1);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
	  if(btn_pressed_flag){
		  btn_pressed_flag = 0;
		  fan_enabled = !fan_enabled;

		  HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, fan_enabled ? GPIO_PIN_SET : GPIO_PIN_RESET);
		  HAL_GPIO_WritePin(FAN_RELAY_GPIO_Port, FAN_RELAY_Pin, fan_enabled ? GPIO_PIN_SET : GPIO_PIN_RESET);

		  snprintf(msg, sizeof(msg),"Fan Mode: %s\r\n", fan_enabled ? "ON " : "OFF");
		  HAL_UART_Transmit(&huart2, (uint8_t *)msg, strlen(msg), 100);

		  if(fan_enabled == 1){
			  fan_duty = Calc_Fan_Duty(temp_c);
			  Set_Fan_PWM_Duty(fan_duty);
		  }
		  else{
			  fan_duty = 0;
			  Set_Fan_PWM_Duty(0);
		  }
	  }
	  if (HAL_GetTick() - last_temp_tick >= 500){
		  last_temp_tick = HAL_GetTick();

		  Read_TMP36_TempC();

		  int32_t temp_x10 = (int32_t)(temp_c * 10.0f);
		  const char *sign = (temp_x10 < 0) ? "-" : "";
		  if (temp_x10 < 0) {
			  temp_x10 = -temp_x10;
		  }

		  if(fan_enabled == 1){
			  fan_duty = Calc_Fan_Duty(temp_c);
			  Set_Fan_PWM_Duty(fan_duty);
		  }

		  snprintf(msg, sizeof(msg),"ADC: %lu | Temp: %s%ld.%ld C | Fan: %s | Duty: %u%%\r\n",
				  adc_raw_avg, sign, temp_x10 / 10, temp_x10 % 10, fan_enabled == 1 ? "ON" : "OFF", fan_duty);
		  HAL_UART_Transmit(&huart2, (uint8_t *)msg, strlen(msg), 100);
	  }
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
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
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE2);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 16;
  RCC_OscInitStruct.PLL.PLLN = 336;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV4;
  RCC_OscInitStruct.PLL.PLLQ = 7;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin){
	if(GPIO_Pin == FAN_BTN_Pin){
		uint32_t time_now = HAL_GetTick();

		if(time_now - last_btn_tick >= 200){
			last_btn_tick = time_now;
			btn_pressed_flag = 1;
		}
	}
}
static void Read_TMP36_TempC(void){
	uint8_t samples = 16;
	uint32_t sum = 0;
	float voltage;

	for(uint8_t i = 0 ; i < samples ; i++){
		HAL_ADC_Start(&hadc1);

		if (HAL_ADC_PollForConversion(&hadc1, 10) == HAL_OK)
		{
			sum += HAL_ADC_GetValue(&hadc1);
		}

		HAL_ADC_Stop(&hadc1);
	}

	adc_raw_avg = sum / samples;
	voltage = (float)adc_raw_avg * 3.3f / 4095.0f;
	temp_c = (voltage - 0.5f) * 100.0f;
}
static uint8_t Calc_Fan_Duty(float temp){
	if(temp <= TEMP_MIN_C)return DUTY_MIN_PCT;
	if(temp >= TEMP_MAX_C)return DUTY_MAX_PCT;

	float ratio = (temp - TEMP_MIN_C) / (TEMP_MAX_C - TEMP_MIN_C);
	uint8_t duty = DUTY_MIN_PCT + ratio * (DUTY_MAX_PCT - DUTY_MIN_PCT);

	return duty;
}
static void Set_Fan_PWM_Duty(uint8_t duty_percent){
	if (duty_percent > 100U)duty_percent = 100U;

	uint32_t ccr = duty_percent * (__HAL_TIM_GET_AUTORELOAD(&htim4) + 1U) / 100;

	__HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_1, ccr);
}
/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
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
