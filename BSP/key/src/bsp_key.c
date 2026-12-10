#include "bsp_key.h"
#include "bsp_led.h"
#include "main.h"
#include "freertos.h"
#include "queue.h"
#include <stdio.h>

static void key_init(void);
static void key_task(void);
static key_result_t key_pfget_result(void);
static void GPIO_Triggle_set(key_status_t key_status);
/* Key driver interface instance exposed to upper layers */
struct KeyInterface key_interface =
    {
        .pfinit = key_init,
        .pftask = key_task,
        .pfget_result = key_pfget_result,

};

/* Queue storing pointers to key_event_t (zero-copy) from EXTI ISR to key_task */
static QueueHandle_t g_key_event_queue;
/* Queue storing decoded key_result_t from key_task to led_task */
static QueueHandle_t g_key_result_queue;

/* Initialize FreeRTOS queues for key events and key press results */
static void key_init(void)
{
    g_key_event_queue = xQueueCreate(2, sizeof(key_event_t *));
    g_key_result_queue = xQueueCreate(1, sizeof(key_result_t));
}

/* EXTI interrupt callback: detect press (low) or release (high) */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (HAL_GPIO_ReadPin(KEY_GPIO_Port, KEY_Pin) == RESET)
    {
        GPIO_Triggle_set(KEY_PRESS);
    }
    else
    {
        GPIO_Triggle_set(KEY_RELEASE);
    }
}

/* Switch EXTI edge trigger and push event pointer into queue from ISR */
void GPIO_Triggle_set(key_status_t key_status)
{
    BaseType_t xHigherPriorityTaskWoken=pdFALSE;
    /* Pull debug pin high to measure ISR execution time */
    HAL_GPIO_WritePin(IRQ_TIME_GPIO_Port, IRQ_TIME_Pin, GPIO_PIN_SET);

    /* Static ring buffer pool (size >= queue depth + 2) to avoid overwriting unread events */
    static key_event_t event_pool[4];

    /* Next available slot index in event_pool */
    static uint8_t pool_idx = 0;

    /* Track previous key status to filter duplicate edge triggers */
    static key_status_t last_status = KEY_NULL;

    GPIO_InitTypeDef GPIO_init = {0};
    key_status_t key_value = key_status;

    if (key_value != last_status)
    {
        /* Point to the current free slot in the ring buffer pool */
        key_event_t *event1 = &event_pool[pool_idx];
        last_status=key_value;
        switch (key_value)
        {
        case KEY_PRESS:
            event1->key_status = key_value;
            /* Switch to rising-edge trigger to catch the upcoming release */
            GPIO_init.Mode = GPIO_MODE_IT_RISING;
            break;

        case KEY_RELEASE:
            event1->key_status = key_value;
            /* Switch to falling-edge trigger to catch the next press */
            GPIO_init.Mode = GPIO_MODE_IT_FALLING;
            break;
        default:
            break;
        }
        event1->key_type = KEY_USER_KEY;
        event1->timestamp = HAL_GetTick();
        GPIO_init.Pin = KEY_Pin;
        GPIO_init.Pull = GPIO_PULLUP;
        HAL_GPIO_Init(KEY_GPIO_Port, &GPIO_init);
        /* Pass address of the pointer (&event1) so the queue copies the 4-byte pointer value */
        BaseType_t key_send_queue = xQueueSendFromISR(g_key_event_queue, &event1, &xHigherPriorityTaskWoken);
        if (pdTRUE == key_send_queue)
        {
            /* Advance ring buffer index only when enqueue succeeds */
            pool_idx = (pool_idx + 1) % 4;
            //printf("send key_send_queue successed at [%d]\r\n", HAL_GetTick());
        }
    }
    /* Pull debug pin low after ISR processing completes */
    HAL_GPIO_WritePin(IRQ_TIME_GPIO_Port, IRQ_TIME_Pin, GPIO_PIN_RESET);

    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}

/* Consumer task: receive event pointers, measure press duration, and send press result */
static void key_task(void)
{

    key_event_t *event3 = NULL;
    key_result_t result;

    uint32_t interval_value = 0;
    static uint32_t press_value = 0; // Retain the press timestamp until the release event.

    /* Block until an event pointer arrives from the ISR */
    BaseType_t key_receive_queue = xQueueReceive(g_key_event_queue, &event3, portMAX_DELAY);
    if (key_receive_queue != pdFALSE)
    {
        if (event3->key_type == KEY_USER_KEY)
        {

            switch (event3->key_status)
            {
            case KEY_PRESS:
                /* Record press timestamp */
                press_value = event3->timestamp;
                break;

            case KEY_RELEASE:
                /* Calculate hold duration in milliseconds */
                interval_value = event3->timestamp - press_value;

                if (interval_value < 50)
                {
                    /* Ignore glitches shorter than 50 ms (debounce) */
                    interval_value = 0;
                }
                else if (interval_value < 2000)
                {
                    /* Short press: 50 ms <= duration < 2000 ms */
                    interval_value = 0;
                    result = KEY_SHORT_PRESS;
                    //printf("short press at [%d]\r\n", HAL_GetTick());
                    xQueueSend(g_key_result_queue, &result, portMAX_DELAY);
                }
                else if (interval_value < 5000)
                {
                    /* Long press: 2000 ms <= duration < 5000 ms */
                    interval_value = 0;
                    result = KEY_LONG_PRESS;
                    //printf("long press at [%d]\r\n", HAL_GetTick());
                    xQueueSend(g_key_result_queue, &result, portMAX_DELAY);
                }
                else
                {
                    /* Timeout press: duration >= 5000 ms */
                    interval_value = 0;
                    result = KEY_TIMEOUT_PRESS;
                    //printf("timeout press at [%d]\r\n", HAL_GetTick());
                    xQueueSend(g_key_result_queue, &result, portMAX_DELAY);
                }

            default:
                break;
            }
        }
    }
}

/* Blocking getter for upper layers (e.g. led_task) to fetch decoded key results */
static key_result_t key_pfget_result(void)
{
    key_result_t result;

    BaseType_t key_result_receive = xQueueReceive(g_key_result_queue, &result, portMAX_DELAY);

    if (key_result_receive == pdTRUE)
    {
        return result;
    }
    else
    {
        return KEY_NO_PRESS;
    }
}
