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
#include "i2c.h"
#include "spi.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "mpu9250.h"
#include "oled.h"
#include <stdio.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
static mpu9250_handle_t mpu9250;
static mpu9250_data_t   sensor_data;
static volatile uint8_t data_ready_flag = 0;
static uint8_t display_cnt = 0;       /* OLED display throttle counter */
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/*
 * Format float to one decimal place without printf %f dependency.
 * Output: sign + int + "." + 1 decimal (e.g. " -0.5", "-1.2", " 3.1")
 * Returns snprintf result (chars written, excluding null).
 */
static int fmt1dp(char *buf, size_t size, float val)
{
    char sign_ch = ' ';
    if (val < 0.0f) { sign_ch = '-'; val = -val; }
    int int_part = (int)val;
    int dec_part = (int)((val - (float)int_part) * 10.0f + 0.5f);
    if (dec_part >= 10) { dec_part = 0; int_part++; }
    return snprintf(buf, size, "%c%d.%d", sign_ch, int_part, dec_part);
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

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_I2C1_Init();
  MX_SPI1_Init();
  /* USER CODE BEGIN 2 */

  /* Initialize MPU9250 (SPI1: PA5-SCK, PA6-MISO, PA7-MOSI, PA4-CS) */
  if (mpu9250_init(&mpu9250, &hspi1, GPIOA, GPIO_PIN_4) != 0) {
    Error_Handler();
  }

  /* Initialize OLED (I2C1: PB6-SCL, PB7-SDA) */
  oled_init(&hi2c1);

  /* Display startup information */
  oled_clear();
  oled_draw_string(0, 0, "Flight-CTLBRD");
  oled_draw_string(0, 1, "MPU9250 OK");
  oled_display();

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* Check data-ready flag (set by MPU9250_INT external interrupt) */
    if (data_ready_flag) {
      data_ready_flag = 0;

      /* Read all sensor data (accel + gyro + temp) */
      mpu9250_read_all(&mpu9250, &sensor_data);

      /* Update OLED display (~20 Hz, every 10th iteration) */
      if (++display_cnt >= 10) {
        char line[21], ax_s[6], ay_s[6], az_s[6], gx_s[6], gy_s[6], gz_s[6], t_s[6];
        display_cnt = 0;

        fmt1dp(ax_s, sizeof(ax_s), sensor_data.accel_x);
        fmt1dp(ay_s, sizeof(ay_s), sensor_data.accel_y);
        fmt1dp(az_s, sizeof(az_s), sensor_data.accel_z);
        fmt1dp(gx_s, sizeof(gx_s), sensor_data.gyro_x);
        fmt1dp(gy_s, sizeof(gy_s), sensor_data.gyro_y);
        fmt1dp(gz_s, sizeof(gz_s), sensor_data.gyro_z);
        fmt1dp(t_s, sizeof(t_s), sensor_data.temperature);

        oled_clear();
        oled_draw_string(0, 0, "Flight-CTLBRD");

        snprintf(line, sizeof(line), "AX:%s AY:%s AZ:%s", ax_s, ay_s, az_s);
        oled_draw_string(0, 2, line);

        snprintf(line, sizeof(line), "GX:%s GY:%s GZ:%s", gx_s, gy_s, gz_s);
        oled_draw_string(0, 4, line);

        snprintf(line, sizeof(line), "T:%sC", t_s);
        oled_draw_string(0, 6, line);

        oled_display();
      }
    }

    /* Toggle status LED as heartbeat */
    HAL_GPIO_TogglePin(GPIOE, GPIO_PIN_1);
    HAL_Delay(500);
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
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 8;
  RCC_OscInitStruct.PLL.PLLN = 168;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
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
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/**
  * @brief EXTI line 0 callback (MPU9250 data-ready interrupt)
  */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == MPU9250_INT_Pin) {
        data_ready_flag = 1;
    }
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
