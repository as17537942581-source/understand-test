#include "FreeRTOS.h"
#include "bsp_led.h"
#include "bsp_key.h"
#include "queue.h"
#include "task.h"
#include "main.h"
#include <stdio.h>
#include "tim.h"

static void led_task(void);
static void led_on(void);

static void led_off(void);

static void led_toggle(void);
static void led_init(void);

/* Remaining blink cycles and half-cycle tick counter used by TIM2 ISR */
static volatile uint8_t g_led_blink_cnt;
static volatile uint8_t g_led_run_cnt;

/* LED driver interface instance exposed to upper layers */
struct LedInterface led_interface = {

    .pfinit = led_init,
    .pfoff = led_off,
    .pfon = led_on,
    .pftask = led_task,
    .pftoggle = led_toggle,
};

/* Wait for key press results and configure the target LED blink count */
static void led_task(void)
{

    key_result_t key_value = key_interface.pfget_result();

    switch (key_value)
    {
    case KEY_SHORT_PRESS:
        /* Short press: blink once */
        taskENTER_CRITICAL();
        g_led_blink_cnt = 1;
        g_led_run_cnt = 0;
        htim2.Instance->CNT = 0;
        htim2.Instance->ARR = 100000 - 1;
        taskEXIT_CRITICAL();
        break;

    case KEY_LONG_PRESS:
        /* Long press: blink 10 times */
        taskENTER_CRITICAL();
        g_led_blink_cnt = 10;
        g_led_run_cnt = 0;
        htim2.Instance->CNT = 0;
        htim2.Instance->ARR = 10000 - 1;
        taskEXIT_CRITICAL();
        break;

    default:
        break;
    }
}

/* Turn LED on (active-low) */
static void led_on(void)
{
    if (HAL_GPIO_ReadPin(LED_GPIO_Port, LED_Pin) == GPIO_PIN_SET)
    {
        HAL_GPIO_WritePin(LED_GPIO_Port, LED_Pin, GPIO_PIN_RESET);
    }
}

/* Turn LED off (active-low) */
static void led_off(void)
{
    if (HAL_GPIO_ReadPin(LED_GPIO_Port, LED_Pin) == GPIO_PIN_RESET)
    {
        HAL_GPIO_WritePin(LED_GPIO_Port, LED_Pin, GPIO_PIN_SET);
    }
}

/* Toggle LED state with a 100 ms RTOS delay */
static void led_toggle(void)
{
    HAL_GPIO_TogglePin(LED_GPIO_Port, LED_Pin);
    vTaskDelay(100);
}

/* Initialize LED to the off state */
static void led_init(void)
{
    led_off();
}

/* Called periodically from TIM2 ISR to drive non-blocking LED blinking */
void LED_BlinkUpdate()
{
    if (g_led_blink_cnt > 0)
    {
        /* Even ticks turn LED on; odd ticks turn LED off and complete one blink cycle */
        if (g_led_run_cnt % 2 == 0)
        {
            led_on();
        }
        else
        {
            led_off();
            g_led_blink_cnt--;
            if (g_led_blink_cnt == 0)
            {
                htim2.Instance->ARR = 100000 - 1;
            }
        }
        g_led_run_cnt++;
    }
}
