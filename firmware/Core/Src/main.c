/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2023 STMicroelectronics.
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
#include "usb_device.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

int32_t data_cnt,data_error;

uint8_t rxbuffer[20];
uint8_t txbuffer[20];
uint8_t Bytes_Received;
uint8_t USB_RX;
uint8_t adress;

////APPL

#define APPL_RX_BUFFER_SIZE 4096
#define APPL_TX_BUFFER_SIZE 4096
#define APPL_CRC_ERROR 0xFF
#define APPL_FLAG_ERROR 0xFE
#define APPL_OK 0
#define APPL_BUFFER_FULL 1
#define APPL_PACKET_SIZE 9
#define APPL_DATA_SIZE 6
#define APPL_ADRESS_SIZE 128

uint8_t APPL_TX_BUFFER[APPL_TX_BUFFER_SIZE];
int32_t APPL_TX_SIZE;
uint8_t APPL_RX_BUFFER[APPL_RX_BUFFER_SIZE];
int32_t APPL_RX_IN_POINTER;
int32_t APPL_RX_OUT_POINTER;
uint8_t APPL_RX_BUF_ERROR;


uint8_t CRC8(uint8_t* data, uint8_t crc, uint8_t len);
void APPL_PACK(uint8_t adress, uint8_t* DATA, uint8_t* PACK_OUT);
uint8_t APPL_UNPACK(uint8_t* PACK_IN, uint8_t* PACK_OUT);
void APPL_SCAN(void);
uint8_t APPL_MEM_CPY(uint8_t* INPUT_BUFFER, uint32_t RCEIVED_BYTES);
uint8_t APPL_ADD_PACKET(uint8_t adress, uint8_t* DATA);
void APPL_RECEIVE_CALLBACK(uint8_t rx_adress, uint8_t rx_data[6]);


const uint8_t crc8_table[256] = {
        0,155,173,54,193,90,108,247,25,130,180,47,216,67,117,238,
        50,169,159,4,243,104,94,197,43,176,134,29,234,113,71,220,
        100,255,201,82,165,62,8,147,125,230,208,75,188,39,17,138,
        86,205,251,96,151,12,58,161,79,212,226,121,142,21,35,184,
        200,83,101,254,9,146,164,63,209,74,124,231,16,139,189,38,
        250,97,87,204,59,160,150,13,227,120,78,213,34,185,143,20,
        172,55,1,154,109,246,192,91,181,46,24,131,116,239,217,66,
        158,5,51,168,95,196,242,105,135,28,42,177,70,221,235,112,
        11,144,166,61,202,81,103,252,18,137,191,36,211,72,126,229,
        57,162,148,15,248,99,85,206,32,187,141,22,225,122,76,215,
        111,244,194,89,174,53,3,152,118,237,219,64,183,44,26,129,
        93,198,240,107,156,7,49,170,68,223,233,114,133,30,40,179,
        195,88,110,245,2,153,175,52,218,65,119,236,27,128,182,45,
        241,106,92,199,48,171,157,6,232,115,69,222,41,178,132,31,
        167,60,10,145,102,253,203,80,190,37,19,136,127,228,210,73,
        149,14,56,163,84,207,249,98,140,23,33,186,77,214,224,123 };

uint8_t CRC8(uint8_t* data, uint8_t crc, uint8_t len)
{
    for (uint8_t i = 0; i < len; i++) {
        crc = crc8_table[data[i] ^ crc];
    }
    return crc;
}

void APPL_PACK(uint8_t adress, uint8_t* DATA, uint8_t* PACK_OUT)
{
    PACK_OUT[7] = 0;
    PACK_OUT[0] = adress | 0x80;
    for (uint8_t i = 0; i < APPL_DATA_SIZE; i++) {
        PACK_OUT[i + 1] = DATA[i] & 0x7F;
        PACK_OUT[7] |= (DATA[i] & 0x80) >> (7 - i);
    }
    PACK_OUT[8] = CRC8(PACK_OUT, 0, 8);
    PACK_OUT[7] |= (PACK_OUT[8] & 0x80) >> 1;
    PACK_OUT[8] &= 0x7F;
}

uint8_t APPL_UNPACK(uint8_t* PACK_IN, uint8_t* PACK_OUT)
{
    if (!(PACK_IN[0] & 0x80)) return APPL_FLAG_ERROR;
    uint8_t adress = (PACK_IN[0] & 0x7F);
    uint8_t crc = CRC8(PACK_IN, 0, 7);
    uint8_t temp_data = PACK_IN[7] & 0xBF;
    crc = CRC8(&temp_data, crc,1);
    temp_data = PACK_IN[8] | ((PACK_IN[7] & 0x40) << 1);
    crc = CRC8(&temp_data, crc, 1);
    if (crc) return APPL_CRC_ERROR;
    for (uint8_t i = 0; i < APPL_DATA_SIZE; i++) {
        temp_data = PACK_IN[i + 1];
        if (PACK_IN[7] & (1 << i))
        {
            temp_data |= 0x80;
        }
        PACK_OUT[i] = temp_data;
    }
    return adress;
}

void APPL_SCAN(void)
{
    uint8_t APPL_RX_PACKET[APPL_PACKET_SIZE];
    uint8_t APPL_RX_DATA[APPL_DATA_SIZE];
    uint8_t APPL_ADRESS;
    uint32_t APPL_RX_IN_POINTER_ = APPL_RX_IN_POINTER;
    if (APPL_RX_BUF_ERROR == APPL_BUFFER_FULL) {
        APPL_RX_OUT_POINTER = APPL_RX_IN_POINTER_ + 1;
        if (APPL_RX_OUT_POINTER >= APPL_RX_BUFFER_SIZE) {
            APPL_RX_OUT_POINTER = 0;
        }
    }
    uint32_t APPL_RX_UNREAD = APPL_RX_IN_POINTER_ - APPL_RX_OUT_POINTER;
    if (APPL_RX_UNREAD < 0) APPL_RX_UNREAD += APPL_RX_BUFFER_SIZE;
    while (APPL_RX_UNREAD >= APPL_PACKET_SIZE) {
        if (APPL_RX_BUFFER[APPL_RX_OUT_POINTER] & 0x80) {
            for (uint32_t i = 0; i < 9; i++) {
                APPL_RX_PACKET[i] = APPL_RX_BUFFER[APPL_RX_OUT_POINTER];
                APPL_RX_OUT_POINTER++;
                if (APPL_RX_OUT_POINTER >= APPL_RX_BUFFER_SIZE) {
                    APPL_RX_OUT_POINTER = 0;
                }
            }
            APPL_ADRESS = APPL_UNPACK(APPL_RX_PACKET, APPL_RX_DATA);
            APPL_RECEIVE_CALLBACK(APPL_ADRESS, APPL_RX_DATA);
        }
        else {
            APPL_RX_OUT_POINTER++;
            if (APPL_RX_OUT_POINTER >= APPL_RX_BUFFER_SIZE) {
                APPL_RX_OUT_POINTER = 0;
            }
        }
        APPL_RX_UNREAD = APPL_RX_IN_POINTER_ - APPL_RX_OUT_POINTER;
        if (APPL_RX_UNREAD < 0)APPL_RX_UNREAD += APPL_RX_BUFFER_SIZE;
    }
    APPL_RX_BUF_ERROR = APPL_OK;
}

uint8_t APPL_MEM_CPY(uint8_t* INPUT_BUFFER, uint32_t RCEIVED_BYTES) {
    uint32_t APPL_RX_UNREAD = APPL_RX_IN_POINTER - APPL_RX_OUT_POINTER;
    if (APPL_RX_UNREAD < 0) APPL_RX_UNREAD += APPL_RX_BUFFER_SIZE;
    for (uint32_t i = 0; i < RCEIVED_BYTES; i++) {
        APPL_RX_BUFFER[APPL_RX_IN_POINTER] = INPUT_BUFFER[i];
        APPL_RX_IN_POINTER++;
        if (APPL_RX_IN_POINTER >= APPL_RX_BUFFER_SIZE) {
            APPL_RX_IN_POINTER = 0;
        }
    }
    if (APPL_RX_UNREAD + RCEIVED_BYTES >= APPL_RX_BUFFER_SIZE)
    {
        APPL_RX_BUF_ERROR = APPL_BUFFER_FULL;
    }
    return APPL_RX_BUF_ERROR;
}

uint8_t APPL_ADD_PACKET(uint8_t adress, uint8_t* DATA) {
    if (APPL_TX_SIZE + APPL_PACKET_SIZE < APPL_TX_BUFFER_SIZE)
    {
        APPL_PACK(adress, DATA, &APPL_TX_BUFFER[APPL_TX_SIZE]);
        APPL_TX_SIZE += APPL_PACKET_SIZE;
        return APPL_OK;
    }
    else {
        return APPL_BUFFER_FULL;
    }
}

void APPL_RECEIVE_CALLBACK(uint8_t rx_adress, uint8_t rx_data[6])
{
    if (rx_adress < APPL_ADRESS_SIZE)
    {//Data Received
        data_cnt++;
        memcpy(rxbuffer,rx_data,6);
        adress=rx_adress;
    }
    else {//Packet Error
        data_error++;
    }
}

void APPL_TRANSMIT()
{
    CDC_Transmit_FS(APPL_TX_BUFFER, APPL_TX_SIZE);
    APPL_TX_SIZE = 0;
}

////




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
  MX_USB_DEVICE_Init();
  /* USER CODE BEGIN 2 */

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */

  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
      txbuffer[0]++;
      txbuffer[1] = 0;
      txbuffer[2] = 0;
      txbuffer[3] = 150;
      txbuffer[4] = 200;
      txbuffer[5] = 250;
      txbuffer[6] = 6;
      txbuffer[7] = 7;
      txbuffer[8] = 8;
      txbuffer[9] = 9;

      txbuffer[1] = 1;
      APPL_ADD_PACKET(11, txbuffer);
      txbuffer[1] = 2;
      APPL_ADD_PACKET(22, txbuffer);
      APPL_TRANSMIT();

	  APPL_SCAN();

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
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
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
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_USB;
  PeriphClkInit.UsbClockSelection = RCC_USBCLKSOURCE_PLL_DIV1_5;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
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
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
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
