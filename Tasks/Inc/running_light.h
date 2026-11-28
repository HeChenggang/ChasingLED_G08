#ifndef __RUNNING_LIGHT_H
#define __RUNNING_LIGHT_H

#include "main.h"

#define LED_ON_STATE GPIO_PIN_RESET
#define LED_OFF_STATE GPIO_PIN_SET

#define KEY_PRESSED_STATE GPIO_PIN_RESET

typedef enum {
    MODE_1_AUTO_1LED_1S = 0,    // 模式1：点亮1个LED，自动轮动，间隔1s
    MODE_2_AUTO_2LED_05S,       // 模式2：点亮2个LED，自动轮动，间隔0.5s
    MODE_3_MANUAL_1LED,         // 模式3：点亮1个LED，手动切换
    MODE_4_MANUAL_2LED,         // 模式4：点亮2个LED，手动切换
    MODE_COUNT
} RunMode_t;

void RunningLight_Init(void);
void RunningLight_Task(void);
void RunningLight_Timer10ms_ISR(void);

#endif /* __RUNNING_LIGHT_H */