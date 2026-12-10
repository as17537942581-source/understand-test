#ifndef __BSP_LED_H__
#define __BSP_LED_H__

/* LED identifier */
typedef enum
{
    LED_USER,
    LED_MAX,
} led_type_t;

/* LED module interface table */
struct LedInterface
{
    void (*pfinit)(void);
    void (*pftask)(void);
    void (*pfon)(void);
    void (*pfoff)(void);
    void (*pftoggle)(void);
};

extern struct LedInterface led_interface;
/* Timer-driven LED blink state machine update */
extern void LED_BlinkUpdate(void);
#endif
