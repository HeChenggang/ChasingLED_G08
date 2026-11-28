#include "running_light.h"
#include <stdbool.h>
#include "main.h"

typedef struct {
  GPIO_TypeDef *port;
  uint16_t pin;
} LedPin_t;

static const LedPin_t leds[] = {
  {LED1_GPIO_Port, LED1_Pin},
  {LED2_GPIO_Port, LED2_Pin},
  {LED3_GPIO_Port, LED3_Pin},
  {LED4_GPIO_Port, LED4_Pin},
  {LED5_GPIO_Port, LED5_Pin},
  {LED6_GPIO_Port, LED6_Pin},
  {LED7_GPIO_Port, LED7_Pin},
  {LED8_GPIO_Port, LED8_Pin},
};

static volatile RunMode_t s_Mode = MODE_1_AUTO_1LED_1S;
static volatile uint8_t s_CurrentLedIndex = 0;
static volatile uint16_t s_tick_10ms = 0;

static volatile bool s_flag_step_auto = false;
static volatile bool s_flag_key1_pressed = false;
static volatile bool s_flag_key2_pressed = false;

/* 刷新8个LED的亮灭状态 */
static void Update_LEDs(void)
{
    uint8_t idx1 = s_CurrentLedIndex;
    uint8_t idx2 = (s_CurrentLedIndex + 1) % 8;
    bool two_leds = (s_Mode == MODE_2_AUTO_2LED_05S || s_Mode == MODE_4_MANUAL_2LED);

    for (uint8_t i = 0; i < 8; i++) {
        bool turn_on = (i == idx1) || (two_leds && i == idx2);
        HAL_GPIO_WritePin(leds[i].port, leds[i].pin, turn_on ? LED_ON_STATE : LED_OFF_STATE);
    }
}

static void Scan_Keys(void)
{
    static uint8_t key_mode_cnt = 0;
    static uint8_t key_step_cnt = 0;

    // 扫描模式按键
    if (HAL_GPIO_ReadPin(KEY_MODE_GPIO_Port, KEY_MODE_Pin) == KEY_PRESSED_STATE) {
        key_mode_cnt++;
        if (key_mode_cnt >= 20) { // 按键按下超过200ms
            s_flag_key1_pressed = true;
            key_mode_cnt = 0;
        }
    } else {
        key_mode_cnt = 0;
    }

    // 扫描步骤按键
    if (HAL_GPIO_ReadPin(KEY_STEP_GPIO_Port, KEY_STEP_Pin) == KEY_PRESSED_STATE) {
        key_step_cnt++;
        if (key_step_cnt >= 20) { // 按键按下超过200ms
            s_flag_key2_pressed = true;
            key_step_cnt = 0;
        }
    } else {
        key_step_cnt = 0;
    }
}

/* 初始化：默认进入模式1并点亮初始LED */
void RunningLight_Init(void)
{
    s_Mode = MODE_1_AUTO_1LED_1S;
    s_CurrentLedIndex = 0;
    s_tick_10ms = 0;
    Update_LEDs();
}

/* 10ms定时器中断服务函数 */
void RunningLight_Timer10ms_ISR(void)
{
    // 按键消抖扫描
    Scan_Keys();

    // 自动模式计时
    if (s_Mode == MODE_1_AUTO_1LED_1S) {
        s_tick_10ms++;
        if (s_tick_10ms >= 100) { // 1s
            s_flag_step_auto = true;
            s_tick_10ms = 0;
        }
    } else if (s_Mode == MODE_2_AUTO_2LED_05S) {
        s_tick_10ms++;
        if (s_tick_10ms >= 50) { // 0.5s
            s_flag_step_auto = true;
            s_tick_10ms = 0;
        }
    } else {
        s_tick_10ms = 0; // 手动模式不计时
    }
}

/* 主循环调度任务 */
void RunningLight_Task(void)
{
    // 模式切换处理
    if (s_flag_key1_pressed) {
        s_flag_key1_pressed = false;
        s_Mode = (RunMode_t)((s_Mode + 1) % MODE_COUNT);
        s_CurrentLedIndex = 0; // 切换模式时重置LED索引
        Update_LEDs();
    }

    // 步进处理（自动或手动）
    if (s_flag_step_auto || s_flag_key2_pressed) {
        s_flag_step_auto = false;
        s_flag_key2_pressed = false;

        s_CurrentLedIndex = (s_CurrentLedIndex + 1) % 8;
        Update_LEDs();
    }

    // 处理自动模式定时到达事件
    if (s_Mode == MODE_1_AUTO_1LED_1S || s_Mode == MODE_2_AUTO_2LED_05S) {
        // 自动模式下，步进事件由定时器中断触发
        if (s_flag_step_auto) {
            s_flag_step_auto = false;
            s_CurrentLedIndex = (s_CurrentLedIndex + 1) % 8;
            Update_LEDs();
        }
    }
}