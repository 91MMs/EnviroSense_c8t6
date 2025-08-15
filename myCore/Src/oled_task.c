/* oled_task.c */
#include "oled_task.h"
#include "cmsis_os.h"
#include "ssd1306.h"
#include "string.h"
#include <stdio.h>

// --- 渲染器配置 ---
#define MAX_WIDGETS             8       // 屏幕最多同时显示8个元素
#define OLED_FRAME_RATE_MS      30      // 刷新帧率，单位ms
#define MAX_WIDGET_TEXT_LEN     64      // 每个小部件最大文本长度
#define Text_Font Font_7x10             // 使用的字体
#define OLED_HEIGHT   SSD1306_HEIGHT    // OLED屏幕的高

// --- 滚动动画相关参数 ---
#define SCROLL_DELAY_BEFORE_START   1   // 滚动前等待帧数 (n * 30ms )
#define SCROLL_DELAY_AT_END         30  // 滚动到末尾后等待帧数 (30 * 30ms = 0.9s)

// --- 内部数据结构 ---
// 行冲突检测
typedef struct {
    bool y_conflic;                     // y轴出界 
    bool is_conflict;                   // 标志位，表示是否有冲突
    oled_widget_handle_t handle;        // 冲突的小部件句柄
} RowCheckResult_t;

// 小部件文本显示模式
typedef enum { 
    MODE_STATIC, 
    MODE_SCROLLING 
} DisplayMode_t;

// 定义一个UI元素（小部件）
typedef struct {
    bool is_active;                   // 是否激活
    uint8_t x, y;                     // 坐标
    char text[MAX_WIDGET_TEXT_LEN];   // 显示文本
    DisplayMode_t mode;               // 显示模式：静态/滚动
    int16_t scroll_progress;          // 滚动进度
    uint16_t scroll_delay_counter;    // 滚动延迟计数器
} Widget_t;

// 消息类型
typedef enum {
    MSG_CREATE,      // 创建小部件
    MSG_UPDATE,      // 更新小部件内容
    MSG_DELETE,      // 删除小部件
    MSG_CLEAR_ALL    // 清空所有小部件
} MessageType_t;

// 消息结构体
typedef struct {
    MessageType_t type;               // 消息类型
    oled_widget_handle_t handle;      // 小部件句柄
    uint8_t x, y;                     // 坐标
    char text[MAX_WIDGET_TEXT_LEN];   // 文本内容
} OLED_Message_t;

// --- 任务和队列 ---
static osMailQId oledMailQId;               // 邮件队列ID
static osThreadId oledThreadId;             // 线程ID
static Widget_t widget_list[MAX_WIDGETS];   // 小部件列表

// --- 任务函数 ---
void OLED_Task(void const *argument);

/* --------------------------- 私有静态函数实现 --------------------------- */

// 检查指定行是否被小部件占用
static RowCheckResult_t check_row_collision(uint8_t y) {
    // 计算新小部件要占用的垂直范围
    int16_t new_top = y;
    int16_t new_bottom = y + Text_Font.height - 1;

    // 输出合理性检测 上顶为负值,下顶超出界限
    if (new_top < 0 || new_bottom > OLED_HEIGHT) {
        return (RowCheckResult_t){
            .y_conflic = true,
            .is_conflict = true,
            .handle = 0
        };
    }

    for (int i = 0; i < MAX_WIDGETS; i++) {
        if (widget_list[i].is_active) {
            Widget_t* w = &widget_list[i];

            // 已有小部件占用的垂直范围
            int16_t existing_top = w->y;
            int16_t existing_bottom = w->y + Text_Font.height - 1;

            // 判断两个垂直区间是否重叠
            // 不重叠的条件是：一个完全在另一个上方或下方
            if (!(new_top > existing_bottom || new_bottom < existing_top)) {
                // 有重叠，返回详细信息
                return (RowCheckResult_t){
                    .y_conflic = false,
                    .is_conflict = true,
                    .handle = (oled_widget_handle_t)i // i为冲突的小部件句柄
                };
            }
        }
    }
    // 没有发现冲突
    return (RowCheckResult_t){
        .is_conflict = false,
        .handle = OLED_INVALID_HANDLE // 没有冲突，返回无效句柄
    };
}

/* --------------------------- 公共API函数实现 --------------------------- */

// OLED任务初始化，创建消息队列和任务线程
bool OLED_Task_Init(void) {
    osMailQDef(oledMailQ, 16, OLED_Message_t);
    oledMailQId = osMailCreate(osMailQ(oledMailQ), NULL);
    if (oledMailQId == NULL) {
        return false; // 邮件队列创建失败
    }

    osThreadDef(oledTask, OLED_Task, osPriorityNormal, 0, 512);
    oledThreadId = osThreadCreate(osThread(oledTask), NULL);
    if (oledThreadId == NULL) {
        return false; // 线程创建失败
    }

    return true; // 初始化成功
}

// 创建文本小部件，返回句柄
oled_widget_handle_t OLED_Create_TextWidget(uint8_t x, uint8_t y, const char* str) {
    oled_widget_handle_t handle = OLED_INVALID_HANDLE;

    // --- 开始临界区 ---
    vTaskSuspendAll(); // 暂时挂起RTOS调度器，防止多线程冲突

    // 1. 使用行冲突检测函数
    RowCheckResult_t result = check_row_collision(y);

    if (result.is_conflict) {
        // 检测到行冲突，强制提供一个提示并恢复调度
        xTaskResumeAll();

        if (result.y_conflic) {
            printf("y轴超出屏幕界限(0-%d)\n", OLED_HEIGHT);
        } else {
            printf("OLED 部件创建错误:在坐标 y=%d 处的行已被具有句柄 %d 的控件占用.\n", y, result.handle);
            printf("提示: 如果是想改变所在句柄文本, 请使用 use OLED_Update_TextWidget(%d, ...).\n", result.handle);
        }
        return OLED_INVALID_HANDLE;
    }

    // 在小部件列表中找到一个可用的槽位
    for (int i = 0; i < MAX_WIDGETS; i++) {
        if (!widget_list[i].is_active) {
            handle = (oled_widget_handle_t)i;
            widget_list[i].is_active = true;
            widget_list[i].text[0] = '\0'; 
            break; 
        }
    }

    xTaskResumeAll(); // 恢复RTOS调度器
    // --- 结束临界区 ---

    if (handle == OLED_INVALID_HANDLE) {
        // 没有找到空闲槽位
        printf("OLED 部件创建错误: 已无可创建部件.\n");
        return OLED_INVALID_HANDLE;
    }

    // 发送消息到OLED任务，由其安全地处理数据
    OLED_Message_t *pMsg = (OLED_Message_t*)osMailAlloc(oledMailQId, 0);
    if (pMsg) {
        pMsg->type = MSG_CREATE;                            // 消息类型为创建
        pMsg->handle = handle; 
        pMsg->x = x;
        pMsg->y = y;
        strncpy(pMsg->text, str, MAX_WIDGET_TEXT_LEN - 1);  // 拷贝文本
        pMsg->text[MAX_WIDGET_TEXT_LEN - 1] = '\0';         // 保证字符串结尾
        osMailPut(oledMailQId, pMsg);
        return handle;
    } else {
        // 邮件分配失败，应释放预定
        // 这里简单处理为直接释放
        widget_list[handle].is_active = false; // 取消预定
        printf("OLED_Create Error: Failed to allocate mail for widget creation.\n");
        return OLED_INVALID_HANDLE;
    }
}

// 更新小部件文本内容
void OLED_Update_TextWidget(oled_widget_handle_t handle, const char* str) {
    if (handle < 0 || handle >= MAX_WIDGETS) return;
    OLED_Message_t *pMsg = (OLED_Message_t*)osMailAlloc(oledMailQId, 0);
    if (pMsg) {
        pMsg->type = MSG_UPDATE;                            // 更新消息
        pMsg->handle = handle;
        strncpy(pMsg->text, str, MAX_WIDGET_TEXT_LEN - 1);
        pMsg->text[MAX_WIDGET_TEXT_LEN - 1] = '\0';
        osMailPut(oledMailQId, pMsg);
    }
}

// 删除小部件
void OLED_Delete_Widget(oled_widget_handle_t handle) {
    if (handle < 0 || handle >= MAX_WIDGETS) return;
    OLED_Message_t *pMsg = (OLED_Message_t*)osMailAlloc(oledMailQId, 0);
    if (pMsg) {
        pMsg->type = MSG_DELETE;                            // 删除消息     
        pMsg->handle = handle;
        osMailPut(oledMailQId, pMsg);
    }
}

// 清空所有小部件并清屏
void OLED_ClearAll(void) {
    OLED_Message_t *pMsg = (OLED_Message_t*)osMailAlloc(oledMailQId, 0);
    if (pMsg) {
        pMsg->type = MSG_CLEAR_ALL;                         // 清空消息 
        osMailPut(oledMailQId, pMsg);
    }
}

/* --------------------------- 渲染任务主循环 --------------------------- */

// OLED任务主循环，处理消息和渲染所有小部件
void OLED_Task(void const *argument) {
    ssd1306_Init();         // 初始化OLED显示屏
    ssd1306_Fill(Black);    // 清屏
    ssd1306_UpdateScreen(); // 刷新屏幕

    // 初始化小部件列表
    for (int i = 0; i < MAX_WIDGETS; i++) {
        widget_list[i].is_active = false;
    }

    for (;;) {
        osEvent evt;
        
        // 1. 处理所有新消息
        do {
            evt = osMailGet(oledMailQId, 0); 
            if (evt.status == osEventMail) { 
                OLED_Message_t* pMsg = (OLED_Message_t*)evt.value.p;
                Widget_t* widget;

                switch(pMsg->type) {
                    case MSG_CREATE:
                        widget = &widget_list[pMsg->handle];    // 获取小部件指针
                        if (widget->is_active) { // is_active由API侧预定
                            widget->x = pMsg->x;
                            widget->y = pMsg->y;
                            
                            // --- 初始化文本和模式 ---
                            strncpy(widget->text, pMsg->text, MAX_WIDGET_TEXT_LEN - 1);
                            widget->text[MAX_WIDGET_TEXT_LEN - 1] = '\0'; // 保证null结尾

                            uint16_t text_width = strlen(widget->text) * Text_Font.width;
                            if (text_width > (SSD1306_WIDTH - widget->x)) {
                                widget->mode = MODE_SCROLLING;
                                widget->scroll_progress = 0;
                                widget->scroll_delay_counter = 0;
                            } else {
                                widget->mode = MODE_STATIC;
                                widget->scroll_progress = 0;
                            }
                            // --- 结束初始化 ---
                        }
                        break; // 防止case穿透

                    case MSG_UPDATE:
                        widget = &widget_list[pMsg->handle];    // 获取小部件指针
                        if (widget->is_active) {
                            // 1. 更新文本内容
                            strncpy(widget->text, pMsg->text, MAX_WIDGET_TEXT_LEN - 1);
                            widget->text[MAX_WIDGET_TEXT_LEN - 1] = '\0';

                            // 2. 判断是否需要改变模式
                            uint16_t text_width = strlen(widget->text) * Text_Font.width;
                            bool needs_scrolling = (text_width > (SSD1306_WIDTH - widget->x));

                            // 3. 智能处理模式切换
                            if (needs_scrolling) {
                                // 静态转滚动
                                if (widget->mode == MODE_STATIC) {
                                    widget->mode = MODE_SCROLLING;
                                    // 初始化滚动状态，准备开始等待-滚动-等待循环
                                    widget->scroll_progress = 0;
                                    widget->scroll_delay_counter = 0;
                                }
                                // 已经是滚动模式，无需处理
                            } else {
                                // 滚动转静态
                                if (widget->mode == MODE_SCROLLING) {
                                    widget->mode = MODE_STATIC;
                                    widget->scroll_progress = 0; // 复位进度
                                }
                                // 已经是静态模式，无需处理
                            }
                        }
                        break;

                    case MSG_DELETE:
                        // 失活指定小部件
                        if (pMsg->handle < MAX_WIDGETS && widget_list[pMsg->handle].is_active) {
                            widget_list[pMsg->handle].is_active = false;
                        }
                        break;
                        
                    case MSG_CLEAR_ALL:
                        // 失活所有小部件
                        for (int i = 0; i < MAX_WIDGETS; i++) {
                            widget_list[i].is_active = false;
                        }
                        break;
                }
                osMailFree(oledMailQId, pMsg);
            }
        } while (evt.status == osEventMail);

        // 2. 更新所有动画状态
        for (int i = 0; i < MAX_WIDGETS; i++) {
            Widget_t* w = &widget_list[i]; // 获取widget指针以便后续操作
        
            if (w->is_active && w->mode == MODE_SCROLLING) {
                // 只有需要滚动的文本才处理
                uint16_t text_width = strlen(w->text) * Text_Font.width;
                uint16_t visible_width = SSD1306_WIDTH - w->x;
                // 只有文本宽度大于可见宽度才需要滚动
                if (text_width > visible_width) {
                    uint16_t scroll_distance = text_width - visible_width;

                    // --- 滚动状态机 ---

                    // 状态1: 在开头等待，准备开始滚动 (scroll_progress == 0)
                    if (w->scroll_progress == 0) {
                        w->scroll_delay_counter++;
                        if (w->scroll_delay_counter >= SCROLL_DELAY_BEFORE_START) {
                            w->scroll_delay_counter = 0; // 清零计数器
                            w->scroll_progress++;        // 开始滚动
                        }
                    }
                    // 状态2: 正在滚动
                    else if (w->scroll_progress < scroll_distance) {
                        w->scroll_progress++;
                    }
                    // 状态3: 已滚动到末尾，等待一段时间
                    else { // scroll_progress >= scroll_distance
                        w->scroll_delay_counter++;
                        if (w->scroll_delay_counter >= SCROLL_DELAY_AT_END) {
                            w->scroll_delay_counter = 0; // 清零计数器
                            w->scroll_progress = 0;      // 回到初始状态
                        }
                    }
                } else {
                    // 文本变短，停止滚动
                    w->scroll_progress = 0;
                }
            }
        }

        // 3. 渲染所有活动小部件
        ssd1306_Fill(Black);
        for (int i = 0; i < MAX_WIDGETS; i++) {
            if (widget_list[i].is_active) {
                Widget_t* w = &widget_list[i];
                
                if (w->mode == MODE_STATIC) {
                    // 静态文本直接写
                    ssd1306_SetCursor(w->x, w->y);
                    ssd1306_WriteString(w->text, Text_Font, White);
                } 
                else { // MODE_SCROLLING
                    // 计算滚动文本的基准x坐标
                    int16_t base_x_pos = w->x - w->scroll_progress;
                    
                    // 遍历文本每个字符
                    for (int j = 0; w->text[j] != '\0'; j++) {
                        // 计算当前字符的x坐标
                        int16_t char_x = base_x_pos + (j * Text_Font.width);

                        // --- 可见性判断 ---
                        // 只渲染在屏幕内的字符
                        // 字符右边界 > 0 且 字符左边界 < 屏幕宽度
                        if ((char_x + Text_Font.width > 0) && (char_x < SSD1306_WIDTH)) {
                            // 可见则渲染该字符
                            ssd1306_SetCursor(char_x, w->y);
                            // 注意：这里只能用WriteChar而不能用WriteString
                            ssd1306_WriteChar(w->text[j], Text_Font, White);
                        }
                    }
                }
            }
        }
        
        // 4. 刷新屏幕
        ssd1306_UpdateScreen();

        // 5. 等待下一帧
        osDelay(OLED_FRAME_RATE_MS);
    }
}
