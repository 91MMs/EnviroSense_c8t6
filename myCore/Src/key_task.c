#include "key_task.h"
#include "main.h" 
#include <string.h>
#include <stdio.h>

// ====================================================================
// 模块内部定义 (Static - 外部不可见)
// ====================================================================

// 按键任务参数
#define KEY_SCAN_INTERVAL_MS   (20)
#define KEY_DEBOUNCE_TICKS     (1)
#define KEY_LONG_PRESS_TICKS   (50)

// 按键状态机
enum {
    KEY_STATE_IDLE = 0,         // 0: 空闲状态
    KEY_STATE_DEBOUNCE,         // 1: 消抖状态
    KEY_STATE_PRESS_CONFIRMED,  // 2: 已确认按下，等待释放(短按)或超时(长按)
    KEY_STATE_WAIT_RELEASE,     // 3: 长按已触发，等待按键释放
};

// 按键状态管理结构体
typedef struct {
    KeyID_t id;
    GPIO_TypeDef* port;
    uint16_t pin;
    uint8_t state;
    uint16_t counter;
    GPIO_PinState last_level;
} Key_t;

// 按键硬件实例数组
static Key_t s_keys[] = {
    {KEY0_ID, KEY0_GPIO_Port, KEY0_Pin, KEY_STATE_IDLE, 0, GPIO_PIN_SET},
    {KEY1_ID, KEY1_GPIO_Port, KEY1_Pin, KEY_STATE_IDLE, 0, GPIO_PIN_SET},
};

// 任务和队列的定义
osMailQId g_key_mail_id;
static void key_scan_task(void const *argument);


// ====================================================================
// 内部函数实现
// ====================================================================

/**
 * @brief 按键扫描核心任务
 */
static void key_scan_task(void const *argument)
{
    for (;;)
    {
        for (uint8_t i = 0; i < sizeof(s_keys) / sizeof(s_keys[0]); i++)
        {
            KeyMessage_t msg;
            memset(&msg, 0, sizeof(KeyMessage_t));
 
            // 读取当前按键的电平
            s_keys[i].last_level = HAL_GPIO_ReadPin(s_keys[i].port, s_keys[i].pin);
            
            // 调试打印 (可以保持注释或在需要时打开)
            // printf("Key %d state: %d, level: %d\n", s_keys[i].id, s_keys[i].state, s_keys[i].last_level);
 
            // 按键状态机
            switch (s_keys[i].state)
            {
                case KEY_STATE_IDLE:
                    // 在空闲状态，检测到高电平 (GPIO_PIN_SET)，表示按键被按下
                    if (s_keys[i].last_level == GPIO_PIN_SET) {
                        s_keys[i].state = KEY_STATE_DEBOUNCE;
                    }
                    break;
 
                case KEY_STATE_DEBOUNCE:
                    // 在消抖状态，如果仍然是高电平，则继续计时
                    if (s_keys[i].last_level == GPIO_PIN_SET) {
                        s_keys[i].state = KEY_STATE_PRESS_CONFIRMED;
                        s_keys[i].counter = 0;
                    } else {
                        // 如果电平变回低电平，说明是抖动，返回空闲状态
                        s_keys[i].state = KEY_STATE_IDLE;
                    }
                    break;
 
                case KEY_STATE_PRESS_CONFIRMED:
                    if (s_keys[i].last_level == GPIO_PIN_RESET) {
                        // === 情况1: 按键被释放，确认为一次短按 ===
                        KeyMessage_t* p_mail = osMailAlloc(g_key_mail_id, 0);
                        if (p_mail != NULL) {
                            p_mail->id = s_keys[i].id;
                            p_mail->event = KEY_EVENT_SHORT_PRESS;
                            osMailPut(g_key_mail_id, p_mail);
                        }
                        s_keys[i].state = KEY_STATE_IDLE; // 返回空闲
 
                    } else {
                        // === 情况2: 按键仍被按住，继续计时 ===
                        s_keys[i].counter++;
                        if (s_keys[i].counter >= KEY_LONG_PRESS_TICKS) {
                            // 计时达到长按阈值，确认为一次长按
                            KeyMessage_t* p_mail = osMailAlloc(g_key_mail_id, 0);
                            if (p_mail != NULL) {
                                p_mail->id = s_keys[i].id;
                                p_mail->event = KEY_EVENT_LONG_PRESS;
                                osMailPut(g_key_mail_id, p_mail);
                            }
                            // 进入等待释放状态，防止重复触发长按
                            s_keys[i].state = KEY_STATE_WAIT_RELEASE;
                        }
                    }
                    break;
                // [可选优化] 增加一个等待释放的状态，防止长按事件重复触发
                case KEY_STATE_WAIT_RELEASE:
                    if (s_keys[i].last_level == GPIO_PIN_RESET) {
                        s_keys[i].state = KEY_STATE_IDLE;
                    }
                    break;
            }
        }
 
        // 每次扫描完所有按键后，延时一段时间
        osDelay(KEY_SCAN_INTERVAL_MS);
    }
}

// ====================================================================
// 对外公开的函数实现
// ====================================================================

/**
 * @brief 初始化按键模块
 */
bool Key_Task_Init(void)
{
    // 1. 初始化邮箱队列
    osMailQDef(key_mail_box, 5, KeyMessage_t);
    g_key_mail_id = osMailCreate(osMailQ(key_mail_box), NULL);
    if (g_key_mail_id == NULL) {
        return false; // 邮箱创建失败
    }

    // 2. 创建任务
    osThreadDef(KeyScanTask, key_scan_task, osPriorityNormal, 0, 128);
    osThreadId keyScanTaskHandle = osThreadCreate(osThread(KeyScanTask), NULL);
    if (keyScanTaskHandle == NULL) {
        return false; // 任务创建失败
    }
    return true;
}
