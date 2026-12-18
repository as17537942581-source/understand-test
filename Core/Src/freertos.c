/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * File Name          : freertos.c
 * Description        : Code for freertos applications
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
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "queue.h"
#include "adc.h"
#include <stdio.h>
#include "elog.h"
#include <stdlib.h>
#include <string.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

#define SIZE 1

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */

// static uint32_t buffer1[2] = {0};
// static uint32_t buffer2[2] = {0};

uint32_t *buffer1 = NULL;
uint32_t *buffer2 = NULL;

QueueHandle_t queue_send_b;
QueueHandle_t queue_send_a;

/* USER CODE END Variables */
/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

osThreadId_t TaskAHandle;
const osThreadAttr_t TaskA_attributes = {
    .name = "TaskA",
    .stack_size = 128 * 4,
    .priority = (osPriority_t)osPriorityHigh,
};

osThreadId_t TaskBHandle;
const osThreadAttr_t TaskB_attributes = {
    .name = "TaskB",
    .stack_size = 512 * 4,
    .priority = (osPriority_t)osPriorityNormal2,
};

void TaskA(void *argument);
void TaskB(void *argument);
/* USER CODE END FunctionPrototypes */

void StartDefaultTask(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */

  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  queue_send_a = xQueueCreate(4, sizeof(uint8_t));

  queue_send_b = xQueueCreate(4, sizeof(uint32_t *));
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of defaultTask */
  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  TaskAHandle = osThreadNew(TaskA, NULL, &TaskA_attributes);
  TaskBHandle = osThreadNew(TaskB, NULL, &TaskB_attributes);
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}

/* USER CODE BEGIN Header_StartDefaultTask */
/**
 * @brief  Function implementing the defaultTask thread.
 * @param  argument: Not used
 * @retval None
 */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void *argument)
{
  /* USER CODE BEGIN StartDefaultTask */

  /* Infinite loop */
  for (;;)
  {
    osDelay(1);
  }
  /* USER CODE END StartDefaultTask */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
  if (hadc->Instance == ADC1)
  {
    uint8_t g_adc_dma_done = 1;
  
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    xQueueSendFromISR(queue_send_a, &g_adc_dma_done, &xHigherPriorityTaskWoken);
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
  }
}

void TaskA(void *argument)
{
  /* USER CODE BEGIN StartDefaultTask */
  /* Infinite loop */

  buffer1 = (uint32_t *)malloc(sizeof(uint32_t) * SIZE);
  buffer2 = (uint32_t *)malloc(sizeof(uint32_t) * SIZE);

  if(buffer1 ==NULL || buffer2 ==NULL)
  {
     Error_Handler();
  }


  memset(buffer1, 0xff, sizeof(buffer1)*SIZE);
  memset(buffer2, 0xff, sizeof(buffer2)*SIZE);

  static uint8_t conver = 1; 
  HAL_ADC_Start_DMA(&hadc1, buffer2, SIZE);
  for (;;)
  {
    uint8_t buffa = 0;

    xQueueReceive(queue_send_a, &buffa, portMAX_DELAY);

    if (buffa == 1)
    {
      if (conver == 1)
      {
        uint32_t *ready_buf = buffer2;

        HAL_ADC_Stop_DMA(&hadc1);
        HAL_ADC_Start_DMA(&hadc1, buffer1, SIZE);
        xQueueSend(queue_send_b, &ready_buf, 100);
        conver = 2;
      }
      else if (conver == 2)
      {
        uint32_t *ready_buf = buffer1;

        HAL_ADC_Stop_DMA(&hadc1);
        HAL_ADC_Start_DMA(&hadc1, buffer2, SIZE);
        xQueueSend(queue_send_b, &ready_buf, 100);
        conver = 1;
      }
    }

    /* USER CODE END StartDefaultTask */
  }
}

void TaskB(void *argument)
{
  /* USER CODE BEGIN StartDefaultTask */
  /* Infinite loop */
  for (;;)
  {
    uint32_t *buffer_receive = NULL;
    // 阻塞 ，如果接收到了，转化戝电压并串坣打坰

    BaseType_t queue_receive_a = xQueueReceive(queue_send_b, &buffer_receive, portMAX_DELAY);

    if (queue_receive_a == pdTRUE)
    {

      for (int i = 0; i < SIZE; i++)
      {

        float voltage_val = (float)buffer_receive[i] / 4095.0f * 3.3f;
        // printf("adc_voltage  is   [%.2f] \r\n", voltage_val);
        log_i("adc_voltage[%d] is [%.2f]",i, voltage_val);
      }


    }
  }
  /* USER CODE END StartDefaultTask */
}

/* USER CODE END Application */

