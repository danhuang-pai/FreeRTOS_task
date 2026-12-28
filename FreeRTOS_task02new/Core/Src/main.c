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
#include "dma.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "stdio.h"
#include "string.h"
#include "command.h"
#include "CRC8_CRC16.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
typedef struct{
    GPIO_TypeDef * GPIO_Port;
    uint16_t GPIO_PIN;
    GPIO_PinState startstate;
    GPIO_PinState endstate;
    uint16_t delaytime;
    char led[10];
}GPIO_Init;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
static GPIO_Init led1={.GPIO_Port=GPIOC,.GPIO_PIN=GPIO_PIN_13,.startstate=GPIO_PIN_RESET,.endstate=GPIO_PIN_SET,.delaytime=400,.led="led1"};
static GPIO_Init led2={.GPIO_Port=GPIOB,.GPIO_PIN=GPIO_PIN_15,.startstate=GPIO_PIN_SET,.endstate=GPIO_PIN_RESET,.delaytime=300,.led="led2"};
static QueueHandle_t xQueue1;
static QueueHandle_t xQueue2;
uint8_t receivedata[64];
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
void vLEDTask(void *pvParameters);
void print(char * message);
void vtransmitkeeperstask(void *pvParametres);
void vmotorUARTtask(void *pvParameters);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
void vLEDTask(void *pvParameters){
    GPIO_Init * info=(GPIO_Init *)pvParameters;
    TickType_t previous=pdTICKS_TO_MS(xTaskGetTickCount());
    for(;;){
        HAL_GPIO_WritePin(info->GPIO_Port,info->GPIO_PIN,info->startstate);
        vTaskDelay(pdMS_TO_TICKS((info->delaytime)/2));
        HAL_GPIO_WritePin(info->GPIO_Port,info->GPIO_PIN,info->endstate);
        vTaskDelay(pdMS_TO_TICKS((info->delaytime)/2));
        TickType_t now;
        now=pdTICKS_TO_MS(xTaskGetTickCount());
        char message[20];
        sprintf(message,"%stime:%dms\n",info->led,now-previous);
        print(message);
        previous=now;
    }
}

void print(char * message){
    char * data=pvPortMalloc(strlen(message)+1);
    strcpy(data,message);
    xQueueSend(xQueue1,&data,portMAX_DELAY);
}

void vtransmitkeeperstask(void *pvParametres){
    for(;;){
        char * data;
        xQueueReceive(xQueue1,&data,portMAX_DELAY);
        HAL_UART_Transmit(&huart1,(uint8_t *)data,strlen(data),HAL_MAX_DELAY);
        vPortFree(data);
    }
}

void vmotorUARTtask(void *pvParameters){
    uint8_t data[65];
    uint8_t command[20];
    char message[80];
    float speed=0;
    float position=0;
    float current=0;
    for(;;){
        xQueueReceive(xQueue2,data,portMAX_DELAY);
        uint8_t length=data[0];
        command_Write(data+1,length);
//        uint16_t crc_calc = get_CRC16_check_sum(data + 1, 16, 0xFFFF);
//        sprintf(message, "CRC=0x%04X\n", crc_calc);
//        print(message);
        if(command_Get(command)){
            memcpy(&speed,command+4,4);
            memcpy(&position,command+8,4);
            memcpy(&current,command+12,4);
            sprintf(message,"speed:%.1frpm,position:%.1f¡ã,current:%.1fA\n",speed,position,current);
            print(message);
        }            
    }
}
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size){
    if(huart==&huart1){
        uint8_t data[65];//²»¿ÉÓÃvla,eg:Size+1
        memcpy(data,&Size,1);
        memcpy(data+1,receivedata,Size);
        BaseType_t xHigherPriorrityTaskWoKen=pdFALSE;
        xQueueSendFromISR(xQueue2,data,&xHigherPriorrityTaskWoKen);
        portYIELD_FROM_ISR(xHigherPriorrityTaskWoKen);
        HAL_UARTEx_ReceiveToIdle_DMA(&huart1,receivedata,sizeof(receivedata));
        __HAL_DMA_DISABLE_IT(huart1.hdmarx,DMA_IT_HT);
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

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */
  xQueue1=xQueueCreate(5,sizeof(uint8_t *));
  xQueue2=xQueueCreate(5,sizeof(uint8_t)*65);
  xTaskCreate(vLEDTask,"LED1",128,(void*)&led1,2,NULL);
  xTaskCreate(vLEDTask,"LED2",128,(void*)&led2,2,NULL);
  xTaskCreate(vtransmitkeeperstask,"huartkeeper",64,NULL,1,NULL);
  xTaskCreate(vmotorUARTtask,"UART1Task",256,NULL,3,NULL);
  HAL_UARTEx_ReceiveToIdle_DMA(&huart1,receivedata,sizeof(receivedata));
  __HAL_DMA_DISABLE_IT(huart1.hdmarx,DMA_IT_HT);
  vTaskStartScheduler();

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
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
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  Period elapsed callback in non blocking mode
  * @note   This function is called  when TIM4 interrupt took place, inside
  * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
  * a global variable "uwTick" used as application time base.
  * @param  htim : TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* USER CODE BEGIN Callback 0 */

  /* USER CODE END Callback 0 */
  if (htim->Instance == TIM4)
  {
    HAL_IncTick();
  }
  /* USER CODE BEGIN Callback 1 */

  /* USER CODE END Callback 1 */
}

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
