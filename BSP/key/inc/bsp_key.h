
#ifndef __BSP_KEY_H__
#define __BSP_KEY_H__

#include <stdint.h>

/* Key physical edge state */
typedef enum
{
    KEY_NULL,
    KEY_PRESS,
    KEY_RELEASE
} key_status_t;

/* Key identifier */
typedef enum
{
    KEY_USER_KEY,
    KEY_NUM,
} key_type_t;

/* Decoded key press action */
typedef enum
{
    KEY_NO_PRESS,
    KEY_SHORT_PRESS,
    KEY_LONG_PRESS,
    KEY_TIMEOUT_PRESS
} key_result_t;

/* Key event payload passed by pointer through the event queue */
typedef struct
{
    key_type_t key_type;
    uint32_t timestamp;
    key_status_t key_status;
} key_event_t;

/* Key module interface table */
struct KeyInterface
{
    void (*pfinit)(void);
    void (*pftask)(void);
    key_result_t (*pfget_result)(void);
};

extern struct KeyInterface key_interface;

#endif
