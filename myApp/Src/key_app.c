#include "key_app.h"
#include "cmsis_os.h"
#include "key_task.h"
#include "stdio.h"
#include "main.h"

extern osMailQId g_key_mail_id;
void KeyProcessTask(void const * argument);

bool Key_Process_Init(void) {
    osThreadDef(KeyProcessTask, KeyProcessTask, osPriorityNormal, 0, 128);
    osThreadId keyScanTaskHandle = osThreadCreate(osThread(KeyProcessTask), NULL);
    if (keyScanTaskHandle == NULL) {
        return false; // 任务创建失败
    }
    return true;
}

void KeyProcessTask(void const * argument) {
    osEvent event; // 用于接收消息队列事件
    
    for(;;) {
        event = osMailGet(g_key_mail_id, osWaitForever);

        if (event.status == osEventMail) {
            // 成功接收到消息
            // 将收到的uint32_t值转回指针类型
            KeyMessage_t* p_mail = (KeyMessage_t*)event.value.p;
        
            // 处理逻辑不变
            switch (p_mail->id) {
                case KEY0_ID:
                    if (p_mail->event == KEY_EVENT_SHORT_PRESS)
                    {
                        printf("KEY0 Short Press Detected!\r\n");
                    }
                    else if (p_mail->event == KEY_EVENT_LONG_PRESS)
                    {
                        printf("KEY0 Long Press Detected!\r\n");
                    }
                    break;
        
                case KEY1_ID:
                    if (p_mail->event == KEY_EVENT_SHORT_PRESS)
                    {
                        HAL_GPIO_TogglePin(MOTOR_GPIO_Port, MOTOR_Pin);
                        printf("KEY1 Short Press Detected!\r\n");
                    }
                    else if (p_mail->event == KEY_EVENT_LONG_PRESS)
                    {
                        printf("KEY1 Long Press Detected!\r\n");
                    }
                    break;
            }
            osMailFree(g_key_mail_id, p_mail);
        }
    }
}
