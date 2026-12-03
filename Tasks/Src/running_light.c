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

typedef struct {
    bool pressed;
    uint8_t changed_samples;
} KeyState;

enum { DEBOUNCE_SAMPLES = 3 };

static KeyState mode_key;
static KeyState step_key;
static RunMode_t s_Mode;
static uint8_t s_CurrentLedIndex;
static uint16_t s_tick_10ms;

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

/* 连续三次采样一致才确认状态变化，仅在按下时返回 true。 */
static bool KeyPressed(KeyState *key, GPIO_TypeDef *port, uint16_t pin)
{
    GPIO_PinState level = HAL_GPIO_ReadPin(port, pin);
    bool pressed = level == KEY_PRESSED_STATE;
    if (pressed == key->pressed) {
        key->changed_samples = 0;
        return false;
    }

    if (++key->changed_samples < DEBOUNCE_SAMPLES) {
        return false;
    }

    key->pressed = pressed;
    key->changed_samples = 0;
    return pressed;
}

void RunningLight_Init(void)
{
    GPIO_PinState mode_level = HAL_GPIO_ReadPin(KEY_MODE_GPIO_Port, KEY_MODE_Pin);
    GPIO_PinState step_level = HAL_GPIO_ReadPin(KEY_STEP_GPIO_Port, KEY_STEP_Pin);
    bool mode_pressed = (mode_level == KEY_PRESSED_STATE);
    bool step_pressed = (step_level == KEY_PRESSED_STATE);

    mode_key = (KeyState){ .pressed = mode_pressed, .changed_samples = 0 };
    step_key = (KeyState){ .pressed = step_pressed, .changed_samples = 0 };
    s_Mode = MODE_1_AUTO_1LED_1S;
    s_CurrentLedIndex = 0;
    s_tick_10ms = 0;
    Update_LEDs();
}

void RunningLight_Timer10ms_ISR(void)
{
    bool change_mode = KeyPressed(&mode_key, KEY_MODE_GPIO_Port, KEY_MODE_Pin);
    bool step = KeyPressed(&step_key, KEY_STEP_GPIO_Port, KEY_STEP_Pin);

    /* 同一拍优先切换模式，新模式从初始灯位开始完整计时。 */
    if (change_mode) {
        s_Mode = (RunMode_t)((s_Mode + 1) % MODE_COUNT);
        s_CurrentLedIndex = 0;
        s_tick_10ms = 0;
        Update_LEDs();
        return;
    }

    if (s_Mode == MODE_1_AUTO_1LED_1S || s_Mode == MODE_2_AUTO_2LED_05S) {
        uint16_t period_ticks = (s_Mode == MODE_1_AUTO_1LED_1S) ? 100 : 50;
        if (++s_tick_10ms < period_ticks) {
            return;
        }
        s_tick_10ms = 0;
    } else if (!step) {
        return;
    }

    s_CurrentLedIndex = (s_CurrentLedIndex + 1) % 8;
    Update_LEDs();
}
