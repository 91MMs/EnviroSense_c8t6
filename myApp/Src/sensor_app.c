/**
 * @file sensor_task_example.c
 * @brief 传感器系统使用示例及集成指引
 * @author MmsY
 * @date 2025
*/

#include "sensor_app.h"
#include "main.h"
#include "sensor_task.h"
#include "gy30_sensor.h"
#include "sht30_sensor.h"
#include "oled_task.h"
#include <stdio.h>
#include <string.h>

/* --------------------------- 全局变量 --------------------------- */
static oled_widget_handle_t gy30_status_handle = OLED_INVALID_HANDLE;
static oled_widget_handle_t gy30_data_handle = OLED_INVALID_HANDLE;
static oled_widget_handle_t sht30_status_handle = OLED_INVALID_HANDLE;
static oled_widget_handle_t sht30_data_handle = OLED_INVALID_HANDLE;

bool OLED_Widget_Create(void);
void Sensor_Data_Example(void);
/* --------------------------- 事件回调实现 --------------------------- */
void Sensor_EventCallback(const SensorEvent_t* event) {
    if (event == NULL) return;
    
    char display_buffer[64];
    
    switch (event->event_type) {
        case SENSOR_EVENT_DATA_UPDATE: {
            // 数据更新事件
            switch (event->sensor_type) {
                case SENSOR_TYPE_GY30: {
                    // 获取光照强度
                    float lux = event->data.values.gy30.lux;

                    // 更新OLED显示
                    snprintf(display_buffer, sizeof(display_buffer), "Light: %.1f lux", lux);
                    if (gy30_data_handle != OLED_INVALID_HANDLE) {
                        OLED_Update_TextWidget(gy30_data_handle, display_buffer);
                    }
                    
                    // 根据光照强度打印提示
                    if      (GY30_IS_DARK(lux))     { SENSOR_APP_LOG("光线较暗: %.1f lux", lux); } 
                    else if (GY30_IS_DIM(lux))      { SENSOR_APP_LOG("光线昏暗: %.1f lux", lux); } 
                    else if (GY30_IS_NORMAL(lux))   { SENSOR_APP_LOG("光线正常: %.1f lux", lux); } 
                    else                            { SENSOR_APP_LOG("光线充足: %.1f lux", lux); }
                    break;
                }
                case SENSOR_TYPE_SHT30: {
                    // 获取温湿度
                    float temp = event->data.values.sht30.temp;
                    float humi = event->data.values.sht30.humi;

                    // 更新OLED显示
                    snprintf(display_buffer, sizeof(display_buffer), "T: %.1fC H: %.1f%%", temp, humi);
                    if (sht30_data_handle != OLED_INVALID_HANDLE) {
                        OLED_Update_TextWidget(sht30_data_handle, display_buffer);
                    }
                    SENSOR_APP_LOG("环境温湿度: %.1f C, %.1f %%RH", temp, humi);
                    break;
                }
                default:
                    SENSOR_APP_LOG("未知传感器数据更新事件");
                    break;
            }
            break;
        }
        case SENSOR_EVENT_STATUS_CHANGE: {
            // 获取传感器类型和状态
            const char* type_str = SensorType_ToString(event->sensor_type);
            const char* status_str = SensorStatus_ToString(event->status);

            // 重写显示内容并更新OLED
            snprintf(display_buffer, sizeof(display_buffer), "%s: %s", type_str, status_str);
            // 这里不能用*type_str(字符串),只能用枚举值 
            switch (event->sensor_type) { 
                case SENSOR_TYPE_GY30:
                    if (gy30_status_handle != OLED_INVALID_HANDLE) {
                        OLED_Update_TextWidget(gy30_status_handle, display_buffer);
                    }
                    break;
                case SENSOR_TYPE_SHT30:
                    if (sht30_status_handle != OLED_INVALID_HANDLE) {
                        OLED_Update_TextWidget(sht30_status_handle, display_buffer);
                    }
                    break;
                default:
                    SENSOR_APP_LOG("未知传感器类型状态变化事件: %s", type_str);
                    break;
            }
            SENSOR_APP_LOG("传感器状态变化: 类型=%s, 新状态=%s", type_str, status_str);
            break;
        }
        case SENSOR_EVENT_ERROR: {
            // 错误事件
            SENSOR_APP_LOG(" |×| 传感器错误: 类型=%s", SensorType_ToString(event->sensor_type));
            break;
        }
    }
}

/* --------------------------- 传感器系统初始化 --------------------------- */
bool Sensor_System_Init(void) {
    SENSOR_APP_LOG("=== 传感器系统初始化 ===");
    // 1. 初始化传感器任务管理系统
    if (!SensorTask_Init()) {
        SENSOR_APP_LOG("传感器任务管理系统初始化失败");
        return false;
    }
    SENSOR_APP_LOG("传感器任务管理系统初始化成功");
    
    // 2. 注册事件回调函数
    SensorTask_RegisterEventCallback(Sensor_EventCallback);
    SENSOR_APP_LOG("传感器事件回调注册成功");
    
    // 3. 等待I2C总线稳定
    SENSOR_APP_LOG("等待I2C总线稳定...");
    osDelay(500);

    // 4. 注册GY30驱动
    if (!GY30_Sensor_Register()) {
        SENSOR_APP_LOG("GY30传感器注册失败");
        return false;
    }
    SENSOR_APP_LOG("GY30传感器注册成功");

    // 5. 注册SHT30驱动
    if (!SHT30_Sensor_Register()) {
        SENSOR_APP_LOG("SHT30传感器注册失败");
        return false;
    }
    SENSOR_APP_LOG("SHT30传感器注册成功");
    
    // 6. 创建OLED显示控件
    if (!OLED_Widget_Create()) {
        SENSOR_APP_LOG("OLED显示控件创建失败");
        return false;
    }
    SENSOR_APP_LOG("OLED显示控件创建成功");

    
    SENSOR_APP_LOG("=== 传感器系统初始化完成 ===");
    return true;
}

/* ------------------------------ 私有函数实现 -------------------------------*/
bool OLED_Widget_Create(void) {
    // 创建GY30显示控件
    gy30_status_handle = OLED_Create_TextWidget(0, 0, "GY30: --");
    gy30_data_handle = OLED_Create_TextWidget(0,12, "Light: -- lux");
    sht30_status_handle = OLED_Create_TextWidget(0, 24, "SHT30: --");
    sht30_data_handle = OLED_Create_TextWidget(0, 36, "T: --C H: --%");

    if (gy30_status_handle != OLED_INVALID_HANDLE && 
        gy30_data_handle != OLED_INVALID_HANDLE &&
        sht30_status_handle != OLED_INVALID_HANDLE &&
        sht30_data_handle != OLED_INVALID_HANDLE) {
        return true;
    } else {
        return false;
    }
}




// /* --------------------------- 传感器数据读取示例 --------------------------- */
// void Sensor_Data_Example(void) {
//     SENSOR_APP_LOG("=== 传感器数据读取示例 ===");
    
//     // 读取GY30光照数据
//     float lux_value;
//     if (GY30_Sensor_GetData(&lux_value)) {
//         SENSOR_APP_LOG("GY30光照强度: %.1f lux", lux_value);
        
//         // 判断光照等级
//         if (GY30_IS_DARK(lux_value)) {
//             SENSOR_APP_LOG("环境状态: 黑暗环境");
//         } else if (GY30_IS_DIM(lux_value)) {
//             SENSOR_APP_LOG("环境状态: 昏暗环境");
//         } else if (GY30_IS_NORMAL(lux_value)) {
//             SENSOR_APP_LOG("环境状态: 正常光照");
//         } else {
//             SENSOR_APP_LOG("环境状态: 明亮环境");
//         }
//     } else {
//         SENSOR_APP_LOG(" GY30数据读取失败");
//     }
    
//     // 检查当前状态
//     SensorStatus_t status = GY30_Sensor_GetStatus();
//     SENSOR_APP_LOG("GY30当前状态: ");
//     switch (status) {
//         case SENSOR_STATUS_ONLINE:       SENSOR_APP_LOG("在线"); break;
//         case SENSOR_STATUS_OFFLINE:      SENSOR_APP_LOG("离线"); break;
//         case SENSOR_STATUS_ERROR:        SENSOR_APP_LOG("错误状态"); break;
//         case SENSOR_STATUS_INITIALIZING: SENSOR_APP_LOG("初始化中"); break;
//         default:                         SENSOR_APP_LOG("未知状态"); break;
//     }
    
//     SENSOR_APP_LOG("=== 示例结束 ===");
// }

// /* --------------------------- 传感器系统状态监控 --------------------------- */
// void Sensor_Status_Monitor_Task(void const *argument) {
//     char info_buffer[512];
    
//     for (;;) {
//         // 每30秒打印一次系统状态
//         osDelay(30000);
        
//         if (SensorTask_GetAllSensorInfo(info_buffer, sizeof(info_buffer))) {
//             SENSOR_APP_LOG("%s", info_buffer);
//         }
//     }
// }

// void Sensor_Status_Monitor_Init(void) {
//     osThreadDef(sensorMonitorTask, Sensor_Status_Monitor_Task, osPriorityLow, 0, 256);
//     osThreadCreate(osThread(sensorMonitorTask), NULL);
// }

// /* --------------------------- 传感器配置示例 --------------------------- */
// void Sensor_Configuration_Example(void) {
//     SENSOR_APP_LOG("=== 传感器配置示例 ===");
    
//     // 修改GY30采样周期为1秒
//     if (GY30_Sensor_SetUpdateInterval(1000)) {
//         SENSOR_APP_LOG(" |√| GY30采样周期设置为1秒");
//     } else {
//         SENSOR_APP_LOG(" GY30采样周期设置失败");
//     }
    
//     // 等待一段时间观察效果
//     osDelay(5000);
    
//     // 恢复为2秒
//     if (GY30_Sensor_SetUpdateInterval(2000)) {
//         SENSOR_APP_LOG(" |√| GY30采样周期恢复为2秒");
//     }
    
//     SENSOR_APP_LOG("=== 配置示例结束 ===");
// }

// /* --------------------------- 传感器演示总入口 --------------------------- */
// void Sensor_Demo_All(void) {
//     SENSOR_APP_LOG("======== 传感器系统演示开始 ========");
    
//     // 等待系统稳定
//     osDelay(2000);
    
//     // 数据读取示例
//     Sensor_Data_Example();
//     osDelay(3000);
    
//     // 配置示例
//     Sensor_Configuration_Example();
//     osDelay(3000);
    
//     // 启动状态监控任务
//     Sensor_Status_Monitor_Init();
    
//     SENSOR_APP_LOG("======== 传感器系统演示结束 ========");
// }

/* --------------------------- main.c中的集成参考 --------------------------- */
/*
// main.c中的使用示例:

#include "sensor_task.h"
#include "gy30_sensor.h"

int main(void) {
    // ... HAL初始化等 ...
    
    // 初始化RTOS
    osKernelInitialize();
    
    // 初始化OLED任务
    OLED_Task_Init();
    
    // 初始化传感器系统
    if (!Sensor_System_Init()) {
        printf("传感器系统初始化失败，系统停止");
        while(1);
    }
    
    // 等待系统稳定
    HAL_Delay(2000);
    
    // 可选：运行演示
    // Sensor_Demo_All();
    
    // 启动RTOS调度
    osKernelStart();
    
    // 用户主循环
    while (1) {
        // 空循环
    }
}
*/

/* --------------------------- 新增传感器的集成指引 --------------------------- */
/*
以SHT30为例的新增流程:

1. 在sensor_task.h中添加新传感器类型:
   SENSOR_TYPE_SHT30,

2. 新建sht30_sensor.h和sht30_sensor.c文件

3. 实现驱动接口函数:
   - SHT30_Sensor_Init()
   - SHT30_Sensor_Read()
   - SHT30_Sensor_Deinit()
   - SHT30_Sensor_GetUnit()

4. 提供注册函数:
   bool SHT30_Sensor_Register(void);

5. 在系统初始化中调用:
   SHT30_Sensor_Register();

可参考GY30的实现
*/
