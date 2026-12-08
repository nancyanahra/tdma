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
#include "main.h"
#include "stm32f4xx_hal.h"
#include "stm32f4xx_hal_def.h"
#include "stm32f4xx_hal_gpio.h"
#include "stm32f4xx_hal_spi.h"
#include <stdint.h>
#include <stdio.h>
#include "../../Net/Inc/packet.h"
#include "../../Radio/Inc/nrf24l01.h"
#include "../../Net/Inc/sync.h"
#include "../../Net/Inc/tdma.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define NODE_ID 2 // transmitter = 0 and receivers = 1, 2

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/

/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

SPI_HandleTypeDef hspi2;

TIM_HandleTypeDef htim2;

UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */
static uint8_t tx_seq = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_TIM2_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_SPI2_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */


static void slot_pin_update(void) {
  tdma_pos_t p = tdma_position(sync_now_us());
  HAL_GPIO_WritePin(SLOT_GPIO_Port, SLOT_Pin,
                    (p.slot < TDMA_SLOTS_PER_FRAME / 2u) ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) {
  if (htim->Instance == TIM2){
  }
}

#if NODE_ID ==1

static uint8_t relay_packet(pkt_t pkt){

  uint8_t status;
  pkt.src = NODE_ID; // N1 will send this copy

  // to switch N1 to be a transmitter (to relay pckts to N2), we need to bring CE low, then bring it up later
  HAL_GPIO_WritePin(CE_GPIO_Port, CE_Pin, GPIO_PIN_RESET);

  // TRANSMIT MODE (prim_rx = 0 is transmit mode)
  nrf_write_reg(NRF_REG_CONFIG, NRF_CONFIG_EN_CRC | NRF_CONFIG_PWR_UP);

  //put packet in the TX FIFO, to be sent
  nrf_write_payload((const uint8_t *)&pkt, NRF24_PAYLOAD_LEN);
   
  // section 6.1.5 in datasheet
  // this pulse starts a TX send
  HAL_GPIO_WritePin(CE_GPIO_Port, CE_Pin, GPIO_PIN_SET);
  HAL_Delay(1);
  HAL_GPIO_WritePin(CE_GPIO_Port, CE_Pin, GPIO_PIN_RESET);


  uint32_t start = HAL_GetTick();
  // keep checking while packet is not sent yet & less than 10 ms have passed
  do {
    nrf_read_reg(NRF_REG_STATUS, &status);
  } while (!(status & NRF_STATUS_TX_DS) && (HAL_GetTick() - start) < 10);


  uint8_t ok = (status & NRF_STATUS_TX_DS) ? 1 : 0;
  if (!ok) {
    nrf_cmd(NRF_FLUSH_TX);
  }
  nrf_write_reg(NRF_REG_STATUS, NRF_STATUS_TX_DS); // write 1 to clear

  // go back to RX mode 
  nrf_write_reg(NRF_REG_CONFIG, NRF_CONFIG_EN_CRC | NRF_CONFIG_PWR_UP | NRF_CONFIG_PRIM_RX);
  HAL_GPIO_WritePin(CE_GPIO_Port, CE_Pin, GPIO_PIN_SET);
  return ok;

}

#endif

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
  MX_TIM2_Init();
  MX_USART2_UART_Init();
  MX_SPI2_Init();
  /* USER CODE BEGIN 2 */

  HAL_Delay(100);

  if (nrf_init(&hspi2) != HAL_OK) {
    const char msg[] = "nrf_init FAILED\r\n";
    HAL_UART_Transmit(&huart2, (uint8_t *)msg, sizeof(msg) - 1, 100);
  }

  // Primary transmitter (PTX) address and receive address data pipe 0
   const uint8_t addr[5] = {0xE7, 0xE7, 0xE7, 0xE7, 0xE7};

  // radio config, same on board boards eexcept CONFIG and CE
  nrf_write_reg(NRF_REG_CONFIG, 0x00); // power radio down while changing settins
  nrf_write_reg(NRF_REG_RF_CH, 0x2A);
  nrf_write_reg(NRF_REG_RF_SETUP, 0x06);
  nrf_write_reg(NRF_REG_SETUP_AW, 0x03); // set to 5 byte addresses
  nrf_write_reg(NRF_REG_EN_AA, 0x00); // Tturn auto ack off. just broadcast w no replies
  nrf_write_reg(NRF_REG_EN_RXADDR, 0x01); // enable pipe 0 only
  nrf_write_reg(NRF_REG_SETUP_RETR, 0x00); // no retransmits

  nrf_write_buf(NRF_REG_TX_ADDR, addr, 5);      // who we send to
  nrf_write_buf(NRF_REG_RX_ADDR_P0, addr, 5);   // same address: RX listens here, TX hears its ack here
  nrf_write_reg(NRF_REG_RX_PW_P0, NRF24_PAYLOAD_LEN);

  nrf_cmd(NRF_FLUSH_TX);
  nrf_cmd(NRF_FLUSH_RX);
  nrf_write_reg(NRF_REG_STATUS, NRF_STATUS_RX_DR | NRF_STATUS_TX_DS | NRF_STATUS_MAX_RT);

  // Power radio on for both boards!
  #if NODE_ID == 0
    nrf_write_reg(NRF_REG_CONFIG, NRF_CONFIG_EN_CRC | NRF_CONFIG_PWR_UP);
    HAL_Delay(2); // POWER up time is about 1.5ms
  #else
    // set primary receiver bits
    nrf_write_reg(NRF_REG_CONFIG, NRF_CONFIG_EN_CRC | NRF_CONFIG_PWR_UP | NRF_CONFIG_PRIM_RX);
    HAL_Delay(2);                                
    HAL_GPIO_WritePin(CE_GPIO_Port, CE_Pin, GPIO_PIN_SET);   // start listening, leave high
  #endif   

  uint8_t cfg, ch, pw;
  nrf_read_reg(NRF_REG_CONFIG, &cfg);
  nrf_read_reg(NRF_REG_RF_CH, &ch);
  nrf_read_reg(NRF_REG_RX_PW_P0, &pw);
  char msg[64];
  int len = snprintf(msg, sizeof msg, "N%d CONFIG=0x%02X RF_CH=0x%02X RX_PW_P0=%u\r\n",
                     NODE_ID, cfg, ch, pw);
  HAL_UART_Transmit(&huart2, (uint8_t *)msg, len, 100);


  HAL_TIM_Base_Start_IT(&htim2);
  sync_init(NODE_ID);
  

  /* USER CODE END 2 */

  /* USER CODE BEGIN BSP */

  /* -- Sample board code to switch on leds ---- */
  BSP_LED_On(LED2);

  /* USER CODE END BSP */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {


    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */

    uint8_t status;
    slot_pin_update();

    #if NODE_ID == 0
      // wait for slot - of a new frame, past the start guard
      static uint32_t last_frame = 0xFFFFFFFFu;
      tdma_pos_t pos;
      do {
        slot_pin_update();
        pos = tdma_position(sync_now_us());
      } while (pos.slot != 0u || pos.us_into_slot < TDMA_GUARD_US || pos.frame == last_frame);
      last_frame = pos.frame;
      pkt_t pkt;
      pkt.type = PKT_BEACON;
      pkt.src = NODE_ID;
      pkt.origin = NODE_ID;
      pkt.seq = tx_seq++;
      pkt_set_time(&pkt, sync_now_us());

      nrf_write_payload((const uint8_t *)&pkt, NRF24_PAYLOAD_LEN);

      HAL_GPIO_WritePin(CE_GPIO_Port, CE_Pin, GPIO_PIN_SET );
      HAL_Delay(1);
      HAL_GPIO_WritePin(CE_GPIO_Port, CE_Pin, GPIO_PIN_RESET );

      uint32_t start = HAL_GetTick();
      do {
        nrf_read_reg(NRF_REG_STATUS, &status);
      } while (!(status & (NRF_STATUS_TX_DS | NRF_STATUS_MAX_RT)) && (HAL_GetTick() - start)<10);

      if (status & NRF_STATUS_TX_DS) {
        if ((pkt.seq & 63u) == 0u) {
          char msg[48];
          int len = snprintf(msg, sizeof msg, "TX seq=%u t=%lu\r\n",
                            pkt.seq, (unsigned long)pkt_get_time(&pkt));
          HAL_UART_Transmit(&huart2, (uint8_t *)msg, len, 100);
        }
      } else if (status & NRF_STATUS_MAX_RT){
        const char msg[] = "MAX number of retransmits \r\n";
        HAL_UART_Transmit(&huart2, (uint8_t *)msg, sizeof(msg) - 1, 100);
        nrf_cmd(NRF_FLUSH_TX); // failed packet still in outbox
        
      } else {
        const char msg[] = " Timeout. Neither light came on \r\n";
        HAL_UART_Transmit(&huart2, (uint8_t *)msg, sizeof(msg) - 1, 100);
        
      }
      //status reg is write 1 to clear
      nrf_write_reg(NRF_REG_STATUS, NRF_STATUS_TX_DS | NRF_STATUS_MAX_RT); //clear both of the TX flags 
      
    #else 
    // if the board is the RX board
      nrf_read_reg(NRF_REG_STATUS, &status);
      static int32_t err_max = 0;
      if( status & NRF_STATUS_RX_DR) {
        uint32_t t_rx = sync_local_us(); // rx node's clock when it receives the packet
        // copy of radio's 1-byte status register for FIFO info
        uint8_t fifo;
        do {
          pkt_t pkt;
          nrf_read_payload((uint8_t *)&pkt, NRF24_PAYLOAD_LEN);
          nrf_write_reg(NRF_REG_STATUS, NRF_STATUS_RX_DR);

          uint8_t accept = (NODE_ID != 2) || (pkt.src == 1); // Node 2 can only receive txed pckts from N1
          if (accept) {
            uint32_t ts = pkt_get_time(&pkt);
            int32_t err = sync_on_beacon(ts, t_rx);
            int32_t abs_err = (err < 0) ? -err : err;
            if (abs_err > err_max) err_max = abs_err;
            const char *note = "";
            # if NODE_ID == 1
            if (pkt.src == 0){
              note = relay_packet(pkt) ? " Relay successful" : " Relay failed";
            }
            #endif
            if ((pkt.seq & 63u) == 0u) {
              static uint8_t have_prev = 0;
              static uint32_t ts_prev = 0, off_prev = 0;
              uint32_t off = ts - t_rx;
              long ppm = 0;
              if (have_prev) {
                int32_t d_off = (int32_t)(off - off_prev);
                uint32_t d_ts = ts - ts_prev;
                ppm = (long)(((int64_t)d_off * 1000000) / (int64_t)d_ts);
              }
              have_prev = 1;
              ts_prev = ts;
              off_prev = off;
              char msg[128];
              int len = snprintf(msg, sizeof msg, "RX src=%u seq=%u err=%ld max=%ld ppm=%ld%s\r\n",
                                pkt.src, pkt.seq, (long)err, (long)err_max, ppm, note);
              HAL_UART_Transmit(&huart2, (uint8_t *)msg, len, 100);
              err_max = 0;
            }
          }
          nrf_read_reg(NRF_REG_FIFO_STATUS, &fifo); // reads if FIFO is empty or not, but in FIFO
        } while (!(fifo & NRF_FIFO_RX_EMPTY)); // if fifo not empty, repeat
      }
    #endif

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
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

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
  RCC_OscInitStruct.PLL.PLLQ = 2;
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
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief SPI2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI2_Init(void)
{

  /* USER CODE BEGIN SPI2_Init 0 */

  /* USER CODE END SPI2_Init 0 */

  /* USER CODE BEGIN SPI2_Init 1 */

  /* USER CODE END SPI2_Init 1 */
  /* SPI2 parameter configuration*/
  hspi2.Instance = SPI2;
  hspi2.Init.Mode = SPI_MODE_MASTER;
  hspi2.Init.Direction = SPI_DIRECTION_2LINES;
  hspi2.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi2.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi2.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi2.Init.NSS = SPI_NSS_SOFT;
  hspi2.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_16;
  hspi2.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi2.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi2.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi2.Init.CRCPolynomial = 10;
  if (HAL_SPI_Init(&hspi2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI2_Init 2 */

  /* USER CODE END SPI2_Init 2 */

}

/**
  * @brief TIM2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM2_Init(void)
{

  /* USER CODE BEGIN TIM2_Init 0 */

  /* USER CODE END TIM2_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM2_Init 1 */

  /* USER CODE END TIM2_Init 1 */
  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 83;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 4294967295;
  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
  if (HAL_TIM_Base_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim2, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM2_Init 2 */

  /* USER CODE END TIM2_Init 2 */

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
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5|SLOT_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(CSN_GPIO_Port, CSN_Pin, GPIO_PIN_SET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(CE_GPIO_Port, CE_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pins : PA5 SLOT_Pin CSN_Pin */
  GPIO_InitStruct.Pin = GPIO_PIN_5|SLOT_Pin|CSN_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : CE_Pin */
  GPIO_InitStruct.Pin = CE_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(CE_GPIO_Port, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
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
