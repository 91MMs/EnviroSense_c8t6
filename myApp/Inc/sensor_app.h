/**
 * @file sensor_app.h
 * @brief 传感器应用层头文件
 * @details
 *  - 该文件定义了整个传感器子系统的应用级接口。
 *  - 主程序(main.c)通过调用这里的函数来启动和控制传感器相关的功能。
 * @author MmsY
 * @date 2025
*/

#ifndef __SENSOR_APP_H
#define __SENSOR_APP_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// 光照强度等级判断宏
#define GY30_IS_DARK(lux)       ((lux) < 10.0f)        // 黑暗
#define GY30_IS_DIM(lux)        ((lux) >= 10.0f && (lux) < 100.0f)   // 昏暗
#define GY30_IS_NORMAL(lux)     ((lux) >= 100.0f && (lux) < 1000.0f) // 正常
#define GY30_IS_BRIGHT(lux)     ((lux) >= 1000.0f)      // 明亮

/* =================================================================================
 *                              主要集成函数
 * =================================================================================
 */

/**
 * @brief 初始化整个传感器系统
 * @details
 *  这是一个总的初始化函数，它会完成以下所有工作：
 *  1. 初始化底层的传感器任务管理器 (SensorTask)。
 *  2. 注册所有需要的传感器 (如 GY-30)。
 *  3. 设置事件回调，将传感器数据与OLED显示等应用逻辑连接起来。
 *  4. 创建用于显示传感器数据的OLED小部件。
 *
 *  在 `main.c` 中，您只需要在RTOS启动前调用这一个函数即可完成所有传感器相关的设置。
 *
 * @param None
 * @return true 初始化成功
 * @return false 初始化过程中发生错误
 */
bool Sensor_System_Init(void);


/* =================================================================================
 *                              可选的演示/调试函数
 * =================================================================================
 *  以下函数主要用于演示和调试，在最终产品代码中可以不调用。
 */

/**
 * @brief 运行一个完整的传感器系统功能演示
 * @details
 *  该函数会依次执行：
 *  - 一次性的数据读取和状态检查示例。
 *  - 动态修改传感器配置（如更新频率）的示例。
 *  - 启动一个低优先级的后台任务，用于周期性地通过串口打印所有传感器的状态。
 * @param None
 * @return None
 */
void Sensor_Demo_All(void);

/**
 * @brief 启动一个后台任务，用于周期性监控并打印所有传感器的状态
 * @details
 *  这个函数会创建一个低优先级的RTOS任务，该任务会定期调用
 *  `SensorTask_GetAllSensorInfo()` 并将结果通过`printf`输出。
 *  这对于长期监控系统运行状态非常有用。
 * @param None
 * @return None
 */
void Sensor_Status_Monitor_Init(void);

#ifndef SENSOR_APP_DEBUG
#define SENSOR_APP_DEBUG 1  // 设置为0禁用调试输出
#endif

#if SENSOR_APP_DEBUG
#define SENSOR_APP_LOG(fmt, ...) printf("[SENSOR_APP] " fmt "\r\n", ##__VA_ARGS__)
#else
#define SENSOR_APP_LOG(fmt, ...)
#endif

#ifdef __cplusplus
}
#endif

#endif /* __SENSOR_APP_H */
