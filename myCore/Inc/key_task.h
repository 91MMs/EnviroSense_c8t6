// key_task.h
#ifndef KEY_TASK_H
#define KEY_TASK_H

#include "cmsis_os.h"
#include "stdbool.h"

// 1. 定义按键ID 
typedef enum {
    KEY0_ID = 0,
    KEY1_ID = 1,
} KeyID_t;

// 2. 定义按键事件 
typedef enum {
    KEY_EVENT_NONE = 0,
    KEY_EVENT_SHORT_PRESS,
    KEY_EVENT_LONG_PRESS,
} KeyEvent_t;

// 3. 定义消息结构体 
typedef struct {
    KeyID_t id;
    KeyEvent_t event;
} KeyMessage_t;

// 4. 声明全局消息队列句柄 (公开，供消费者任务使用)
extern osMessageQId g_key_message_queue;

/**
 * @brief 初始化按键模块，包括硬件、消息队列和任务创建
 * @note  这是唯一需要外部调用的初始化函数
 */
bool Key_Task_Init(void);

#endif // KEY_TASK_H
