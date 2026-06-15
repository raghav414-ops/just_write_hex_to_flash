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
#include "fatfs.h"
#include "usb_host.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <string.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
typedef void (*pFunction)(void);
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define SECTOR5_START_ADDR  0x08020000
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */
extern ApplicationTypeDef Appli_state;
FATFS USBH_FatFs;
FIL MyFile;
uint8_t FileBuffer[8192];
UINT BytesRead;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
void MX_USB_HOST_Process(void);

/* USER CODE BEGIN PFP */
void Process_USB_And_Flash(void);
void Parse_And_Program_Hex(uint8_t *hex_buffer, uint32_t size);
void Jump_To_Sector5(void);
uint8_t Hex_Char_To_Nibble(char c);
uint8_t Parse_Hex_Byte(uint8_t **ptr);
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
  MX_FATFS_Init();
  MX_USB_HOST_Init();
  /* USER CODE BEGIN 2 */

  uint32_t timeout = HAL_GetTick() + 3000; // 3-second window to detect USB connection

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */
    MX_USB_HOST_Process();

    /* USER CODE BEGIN 3 */

    // Check if USB MSC Device is successfully connected and enumerated
    if (Appli_state == APPLICATION_READY) {
        Process_USB_And_Flash();
        break;
    }

    // Timeout fallback: if no USB is detected within 3 seconds, break and jump
    if (HAL_GetTick() > timeout) {
        break;
    }
  }

  // De-initialize core system components to clear configurations before state-switching
  HAL_RCC_DeInit();
  HAL_DeInit();

  // Validate if Sector 5 contains any application signature (Stack Pointer validity check)
  if (*(__IO uint32_t*)SECTOR5_START_ADDR != 0xFFFFFFFF) {
      Jump_To_Sector5();
  }

  // Fallback trap loop if no target application resides in memory
  while(1);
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
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 25;
  RCC_OscInitStruct.PLL.PLLN = 336;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV4;
  RCC_OscInitStruct.PLL.PLLQ = 7;
  RCC_OscInitStruct.PLL.PLLR = 2;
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

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : B1_Pin */
  GPIO_InitStruct.Pin = B1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(B1_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : LD2_Pin */
  GPIO_InitStruct.Pin = LD2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LD2_GPIO_Port, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
/* USER CODE BEGIN 4 */
void Process_USB_And_Flash(void) {
    // Changed USBH_Path to USBHPath
	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_SET);   // Turn LED On
	    HAL_Delay(100);                                       // On for 100ms
	    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_RESET); // Turn LED Off
	    HAL_Delay(100);                                       // Off for 100ms
	    HAL_Delay(400);
	    // --- SECOND BLINK ---
	    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_SET);   // Turn LED On
	    HAL_Delay(100);                                       // On for 100ms
	    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_RESET); // Turn LED Off

	    // --- PAUSE BETWEEN GROUPS ---

    if (f_mount(&USBH_FatFs, USBHPath, 1) == FR_OK) {
        // Look for the file (8.3 short filename syntax format)
        if (f_open(&MyFile, "led_sector2.HEX", FA_READ) == FR_OK) {
            UINT total_size = f_size(&MyFile);

            if (total_size <= sizeof(FileBuffer)) {
                if (f_read(&MyFile, FileBuffer, total_size, &BytesRead) == FR_OK) {

                    HAL_FLASH_Unlock();

                    // Directly parsing and writing without calling HAL_FLASHEx_Erase
                    Parse_And_Program_Hex(FileBuffer, BytesRead);

                    HAL_FLASH_Lock();
                }
            }
            f_close(&MyFile);
        }
    }
    f_mount(NULL, USBHPath, 0); // Changed USBH_Path to USBHPath
}

uint8_t Hex_Char_To_Nibble(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return 0;
}

uint8_t Parse_Hex_Byte(uint8_t **ptr) {
    uint8_t high = Hex_Char_To_Nibble((*ptr)[0]);
    uint8_t low  = Hex_Char_To_Nibble((*ptr)[1]);
    *ptr += 2;
    return (high << 4) | low;
}

void Parse_And_Program_Hex(uint8_t *hex_buffer, uint32_t size) {
    uint8_t *ptr = hex_buffer;
    uint8_t *end = hex_buffer + size;
    uint32_t extended_linear_address = 0x00000000;

    while (ptr < end) {
        if (*ptr == ':') {
            ptr++;

            uint8_t byte_count  = Parse_Hex_Byte(&ptr);
            uint16_t offset     = ((uint16_t)Parse_Hex_Byte(&ptr) << 8) | Parse_Hex_Byte(&ptr);
            uint8_t record_type = Parse_Hex_Byte(&ptr);

            if (record_type == 0x04) { // Extended Linear Address Record
                extended_linear_address = ((uint32_t)Parse_Hex_Byte(&ptr) << 24) |
                                          ((uint32_t)Parse_Hex_Byte(&ptr) << 16);
                ptr += 2;
            }
            else if (record_type == 0x00) { // Data Record
                uint32_t absolute_address = extended_linear_address + offset;

                if (absolute_address >= SECTOR5_START_ADDR) {
                    for (uint8_t i = 0; i < byte_count; i += 4) {
                        uint32_t word_to_program = 0;

                        word_to_program |= (uint32_t)Parse_Hex_Byte(&ptr) << 0;
                        word_to_program |= (uint32_t)Parse_Hex_Byte(&ptr) << 8;
                        word_to_program |= (uint32_t)Parse_Hex_Byte(&ptr) << 16;
                        word_to_program |= (uint32_t)Parse_Hex_Byte(&ptr) << 24;

                        HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, absolute_address + i, word_to_program);
                    }
                    ptr += 2;
                } else {
                    ptr += (byte_count * 2) + 2;
                }
            }
            else if (record_type == 0x01) { // End of File
                break;
            } else {
                ptr += (byte_count * 2) + 2;
            }
        } else {
            ptr++;
        }
    }
}

void Jump_To_Sector5(void) {
	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_SET);   // Turn LED On
	    HAL_Delay(100);                                       // On for 100ms
	    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_RESET); // Turn LED Off
	    HAL_Delay(100);                                       // Off for 100ms
	    HAL_Delay(400);
	    // --- SECOND BLINK ---
	    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_SET);   // Turn LED On
	    HAL_Delay(100);                                       // On for 100ms
	    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_RESET); // Turn LED Off
	    HAL_Delay(400);
	    // --- SECOND BLINK ---
		HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_SET);   // Turn LED On
		HAL_Delay(100);                                       // On for 100ms
		HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_RESET); // Turn LED Off
	    // --- PAUSE BETWEEN GROUPS ---

    uint32_t jump_address = *(__IO uint32_t*)(SECTOR5_START_ADDR + 4);
    pFunction app_entry = (pFunction)jump_address;

    // Relocate vector table offset to match Sector 5 space
    SCB->VTOR = SECTOR5_START_ADDR;

    // Reset the application Main Stack Pointer boundary
    __set_MSP(*(__IO uint32_t*)SECTOR5_START_ADDR);

    // Call entry pointer
    app_entry();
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
  * where the assert_param error has occurred.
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
