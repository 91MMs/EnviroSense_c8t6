/* oled_task.h */
#ifndef __OLED_TASK_H
#define __OLED_TASK_H

#include "stdint.h"
#include "stdbool.h"

// 定义一个小部件句柄，供API层使用，实际为元素在数组中的索引
typedef int8_t oled_widget_handle_t;

// 定义一个无效句柄
#define OLED_INVALID_HANDLE   (-1)

#ifdef  __cplusplus
extern "C" {
#endif
  
bool OLED_Task_Init(void);

/**
 * @brief 在屏幕上创建一个新的文本小部件(Widget)
 * @param x   - 起始x坐标
 * @param y   - 起始y坐标
 * @param str - 要显示的字符串
 * @return    - 小部件的句柄(索引值)。若失败则返回 OLED_INVALID_HANDLE。
 */
oled_widget_handle_t OLED_Create_TextWidget(uint8_t x, uint8_t y, const char* str);

/**
 * @brief 更新一个已存在的小部件的文本内容
 * @param handle - 要更新的小部件句柄
 * @param str    - 新的字符串
 */
void OLED_Update_TextWidget(oled_widget_handle_t handle, const char* str);

/**
 * @brief 删除一个屏幕上的小部件
 * @param handle - 要删除的小部件句柄
 */
void OLED_Delete_Widget(oled_widget_handle_t handle);

/**
 * @brief 清空所有小部件并清屏
 */
void OLED_ClearAll(void);

#ifdef  __cplusplus
}
#endif

#endif /* __OLED_TASK_H */
