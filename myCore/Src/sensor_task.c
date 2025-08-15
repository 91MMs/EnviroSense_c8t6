/**
 * @file sensor_task.c
 * @brief 传感器任务管理系统源文件
 * @author Your Name
 * @date 2025
*/

#include "sensor_task.h"
#include <string.h>
#include <stdio.h>

/* --------------------------- 私有变量 --------------------------- */
static SensorManager_t g_sensor_manager = {0};          // 全局传感器管理器
static SensorEventCallback_t g_event_callback = NULL;   // 事件回调函数
static osThreadId sensor_task_handle = NULL;            // 任务句柄

/* --------------------------- 私有函数声明 --------------------------- */
static void SensorTask_MainLoop(void const *argument);
static bool SensorTask_InitializeSensor(SensorInstance_t* sensor);
static bool SensorTask_UpdateSensor(SensorInstance_t* sensor);
static void SensorTask_HandleSensorError(SensorInstance_t* sensor);
static void SensorTask_NotifyEvent(SensorEventType_t event_type, 
                                  SensorType_t sensor_type,
                                  const SensorData_t* data,
                                  SensorStatus_t status);

/* --------------------------- 公共函数实现 --------------------------- */

/**
 * @brief 初始化传感器任务管理系统
 */
bool SensorTask_Init(void) {
    SENSOR_TASK_LOG("=== 传感器任务管理系统初始化 ===\n");
    if (g_sensor_manager.is_initialized) {
        SENSOR_TASK_LOG("传感器管理器已经初始化");
        return true;
    }
    
    // 初始化传感器管理器
    memset(&g_sensor_manager, 0, sizeof(SensorManager_t));
    
    // 初始化所有传感器实例
    for (int i = 0; i < SENSOR_TYPE_MAX; i++) {
        g_sensor_manager.sensors[i].type = (SensorType_t)i;
        g_sensor_manager.sensors[i].status = SENSOR_STATUS_OFFLINE;
        g_sensor_manager.sensors[i].is_enabled = false;
        g_sensor_manager.sensors[i].update_interval_ms = SENSOR_UPDATE_INTERVAL_MS;
        g_sensor_manager.sensors[i].device_handle = NULL;
        snprintf(g_sensor_manager.sensors[i].name, SENSOR_MAX_NAME_LEN, "Sensor_%d", i);
    }
    
    // 创建传感器任务
    osThreadDef(sensorTask, SensorTask_MainLoop, SENSOR_TASK_PRIORITY, 0, SENSOR_TASK_STACK_SIZE);
    sensor_task_handle = osThreadCreate(osThread(sensorTask), NULL);
    
    if (sensor_task_handle == NULL) {
        SENSOR_TASK_LOG("传感器任务创建失败");
        return false;
    }
    SENSOR_TASK_LOG("传感器任务创建成功");

    g_sensor_manager.is_initialized = true;
    g_sensor_manager.active_sensor_count = 0;
    
    return true;
}

/**
 * @brief 注册传感器
 */
bool SensorTask_RegisterSensor(SensorType_t type, 
                              const char* name,
                              const SensorCallbacks_t* callbacks,
                              void* device_handle,
                              uint32_t update_interval_ms) {
    if (!g_sensor_manager.is_initialized || type >= SENSOR_TYPE_MAX || type == SENSOR_TYPE_NONE) {
        SENSOR_TASK_LOG("无效的传感器类型: %d", type);
        return false;
    }
    
    if (callbacks == NULL || callbacks->init_func == NULL || callbacks->read_func == NULL) {
        SENSOR_TASK_LOG("传感器回调函数不能为空");
        return false;
    }
    
    SensorInstance_t* sensor = &g_sensor_manager.sensors[type];
    
    // 设置传感器信息
    if (name != NULL) {
        strncpy(sensor->name, name, SENSOR_MAX_NAME_LEN - 1);
        sensor->name[SENSOR_MAX_NAME_LEN - 1] = '\0';
    }
    
    sensor->device_handle = device_handle;
    sensor->update_interval_ms = update_interval_ms;
    sensor->error_count = 0;
    sensor->status = SENSOR_STATUS_OFFLINE;
    
    // 复制回调函数
    g_sensor_manager.callbacks[type] = *callbacks;
    
    SENSOR_TASK_LOG("注册传感器: %s (类型: %d)", sensor->name, type);
    return true;
}

/**
 * @brief 启用传感器
 */
bool SensorTask_EnableSensor(SensorType_t type) {
    if (!g_sensor_manager.is_initialized || type >= SENSOR_TYPE_MAX || type == SENSOR_TYPE_NONE) {
        return false;
    }
    
    SensorInstance_t* sensor = &g_sensor_manager.sensors[type];
    
    if (!sensor->is_enabled) {
        sensor->is_enabled = true;
        sensor->status = SENSOR_STATUS_INITIALIZING;
        sensor->error_count = 0;
        g_sensor_manager.active_sensor_count++;
        
        // 通知状态变化事件
        SensorTask_NotifyEvent(SENSOR_EVENT_STATUS_CHANGE, type, NULL, SENSOR_STATUS_INITIALIZING);
    }
    return true;
}

/**
 * @brief 禁用传感器
 */
bool SensorTask_DisableSensor(SensorType_t type) {
    if (!g_sensor_manager.is_initialized || type >= SENSOR_TYPE_MAX || type == SENSOR_TYPE_NONE) {
        return false;
    }
    
    SensorInstance_t* sensor = &g_sensor_manager.sensors[type];
    
    if (sensor->is_enabled) {
        // 调用反初始化函数
        if (g_sensor_manager.callbacks[type].deinit_func != NULL) {
            g_sensor_manager.callbacks[type].deinit_func(sensor);
        }
        
        sensor->is_enabled = false;
        sensor->status = SENSOR_STATUS_OFFLINE;
        g_sensor_manager.active_sensor_count--;
        
        SENSOR_TASK_LOG("禁用传感器: %s", sensor->name);
        
        // 通知状态变化事件
        SensorTask_NotifyEvent(SENSOR_EVENT_STATUS_CHANGE, type, NULL, SENSOR_STATUS_OFFLINE);
    }
    
    return true;
}

/**
 * @brief 获取传感器数据
 */
bool SensorTask_GetSensorData(SensorType_t type, SensorData_t* data) {
    if (!g_sensor_manager.is_initialized || type >= SENSOR_TYPE_MAX || 
        type == SENSOR_TYPE_NONE || data == NULL) {
        SENSOR_TASK_LOG("获取传感器数据时未初始化或参数、类型错误");    
        return false;
    }
    
    SensorInstance_t* sensor = &g_sensor_manager.sensors[type];
    
    if (sensor->is_enabled && sensor->data.is_valid) {
        *data = sensor->data;
        return true;
    }
    
    return false;
}

/**
 * @brief 获取传感器状态
 */
SensorStatus_t SensorTask_GetSensorStatus(SensorType_t type) {
    if (!g_sensor_manager.is_initialized || type >= SENSOR_TYPE_MAX || type == SENSOR_TYPE_NONE) {
        return SENSOR_STATUS_OFFLINE;
    }
    
    return g_sensor_manager.sensors[type].status;
}

/**
 * @brief 获取传感器实例
 */
SensorInstance_t* SensorTask_GetSensorInstance(SensorType_t type) {
    if (!g_sensor_manager.is_initialized || type >= SENSOR_TYPE_MAX || type == SENSOR_TYPE_NONE) {
        return NULL;
    }
    
    return &g_sensor_manager.sensors[type];
}

/**
 * @brief 设置传感器更新间隔
 */
bool SensorTask_SetUpdateInterval(SensorType_t type, uint32_t interval_ms) {
    if (!g_sensor_manager.is_initialized || type >= SENSOR_TYPE_MAX || 
        type == SENSOR_TYPE_NONE || interval_ms < 100) {
        return false;
    }
    
    g_sensor_manager.sensors[type].update_interval_ms = interval_ms;
    SENSOR_TASK_LOG("设置传感器 %s 更新间隔为 %d ms", 
               g_sensor_manager.sensors[type].name, interval_ms);
    
    return true;
}

/**
 * @brief 获取所有传感器状态信息
 */
bool SensorTask_GetAllSensorInfo(char* buffer, size_t buffer_size) {
    if (buffer == NULL || buffer_size == 0) {
        return false;
    }
    
    buffer[0] = '\0';
    size_t offset = 0;
    
    offset += snprintf(buffer + offset, buffer_size - offset,
                      "=== 传感器状态概览 ===\r\n");
    offset += snprintf(buffer + offset, buffer_size - offset,
                      "活跃传感器数量: %d\r\n\r\n", g_sensor_manager.active_sensor_count);
    
    for (int i = 1; i < SENSOR_TYPE_MAX; i++) {  // 从1开始，跳过SENSOR_TYPE_NONE
        SensorInstance_t* sensor = &g_sensor_manager.sensors[i];
        
        if (sensor->is_enabled) {            
            offset += snprintf(buffer + offset, buffer_size - offset,
                             "[%s]\r\n", sensor->name);
            offset += snprintf(buffer + offset, buffer_size - offset,
                             "  状态: %s\r\n", SensorStatus_ToString(sensor->status));
            // 根据传感器类型显示不同的数据
            offset += snprintf(buffer + offset, buffer_size - offset, "  数据: ");
            if (sensor->data.is_valid) {
                switch(sensor->type) {
                    case SENSOR_TYPE_GY30:
                        offset += snprintf(buffer + offset, buffer_size - offset,
                                         "%.1f lux", sensor->data.values.gy30.lux);
                        break;
                    case SENSOR_TYPE_SHT30:
                        offset += snprintf(buffer + offset, buffer_size - offset,
                                         "%.1f C, %.1f %%RH", 
                                         sensor->data.values.sht30.temp, 
                                         sensor->data.values.sht30.humi);
                        break;
                    default:
                        offset += snprintf(buffer + offset, buffer_size - offset, "N/A");
                        break;
                }
            } else {
                offset += snprintf(buffer + offset, buffer_size - offset, "Invalid");
            }
            offset += snprintf(buffer + offset, buffer_size - offset, "\r\n");

            offset += snprintf(buffer + offset, buffer_size - offset,
                             "  更新间隔: %d ms\r\n", sensor->update_interval_ms);
            offset += snprintf(buffer + offset, buffer_size - offset,
                             "  错误次数: %d\r\n", sensor->error_count);
            offset += snprintf(buffer + offset, buffer_size - offset,
                             "  数据年龄: %d ms\r\n\r\n", SENSOR_GET_AGE_MS(sensor));
            
            if (offset >= buffer_size - 100) {  // 防止缓冲区溢出
                break;
            }
        }
    }
    
    return true;
}

/**
 * @brief 重置传感器错误计数
 */
bool SensorTask_ResetErrorCount(SensorType_t type) {
    if (!g_sensor_manager.is_initialized || type >= SENSOR_TYPE_MAX || type == SENSOR_TYPE_NONE) {
        return false;
    }
    
    g_sensor_manager.sensors[type].error_count = 0;
    SENSOR_TASK_LOG("重置传感器 %s 错误计数", g_sensor_manager.sensors[type].name);
    
    return true;
}

/**
 * @brief 注册传感器事件回调函数
 */
bool SensorTask_RegisterEventCallback(SensorEventCallback_t callback) {
    SENSOR_TASK_LOG("=== 注册传感器事件回调函数 ===\n");
    g_event_callback = callback;
    return true;
}

/* --------------------------- 私有函数实现 --------------------------- */

/**
 * @brief 传感器任务主循环
 */
static void SensorTask_MainLoop(void const *argument) {
    SENSOR_TASK_LOG("=== 传感器任务启动 ===\n");
    
    // 等待系统稳定
    osDelay(1000);
    
    uint8_t loop_count = 0;
    
    for (;;) {
        uint32_t loop_start_time = HAL_GetTick();
        bool any_sensor_updated = false;
        
        // 遍历所有传感器
        for (int i = 1; i < SENSOR_TYPE_MAX; i++) {  // 跳过SENSOR_TYPE_NONE
            SensorInstance_t* sensor = &g_sensor_manager.sensors[i];
            
            if (!sensor->is_enabled) {
                continue;  // 跳过未启用的传感器
            }
            
            // 检查是否需要初始化
            if (sensor->status == SENSOR_STATUS_INITIALIZING) {
                if (SensorTask_InitializeSensor(sensor)) {
                    sensor->status = SENSOR_STATUS_ONLINE;
                    sensor->last_update_time = HAL_GetTick();
                    SENSOR_TASK_LOG("传感器 %s 初始化成功", sensor->name);
                    
                    // 通知状态变化事件
                    SensorTask_NotifyEvent(SENSOR_EVENT_STATUS_CHANGE, (SensorType_t)i, NULL, SENSOR_STATUS_ONLINE);
                } else {
                    SensorTask_HandleSensorError(sensor);
                    continue;
                }
            }
            
            // 检查是否需要更新数据
            uint32_t current_time = HAL_GetTick();
            if ((current_time - sensor->last_update_time) >= sensor->update_interval_ms) {
                if (SensorTask_UpdateSensor(sensor)) {
                    sensor->last_update_time = current_time;
                    any_sensor_updated = true;
                    
                    // 通知数据更新事件
                    SensorTask_NotifyEvent(SENSOR_EVENT_DATA_UPDATE, (SensorType_t)i, &sensor->data, sensor->status);
                } else {
                    SensorTask_HandleSensorError(sensor);
                }
            }
        }
        
        // 每100个循环打印一次状态（约10秒）一个循环大概100ms
        if (++loop_count % 100 == 0) {
            loop_count = 0;
            SENSOR_TASK_LOG("传感器任务运行正常，系统运行时间:%d ms 活跃传感器: %d", 
                HAL_GetTick(), g_sensor_manager.active_sensor_count);
        }
        
        // 动态调整循环间隔
        uint32_t loop_duration = HAL_GetTick() - loop_start_time;
        uint32_t sleep_time = (loop_duration < 100) ? (100 - loop_duration) : 10;
        
        osDelay(sleep_time);
    }
}

/**
 * @brief 初始化传感器
 */
static bool SensorTask_InitializeSensor(SensorInstance_t* sensor) {
    if (sensor == NULL || sensor->type >= SENSOR_TYPE_MAX) {
        return false;
    }
    
    SensorCallbacks_t* callbacks = &g_sensor_manager.callbacks[sensor->type];
    
    if (callbacks->init_func != NULL) {
        return callbacks->init_func(sensor);
    }
    
    return false;
}

/**
 * @brief 更新传感器数据
 */
static bool SensorTask_UpdateSensor(SensorInstance_t* sensor) {
    if (sensor == NULL || sensor->type >= SENSOR_TYPE_MAX) {
        return false;
    }
    
    SensorCallbacks_t* callbacks = &g_sensor_manager.callbacks[sensor->type];
    
    if (callbacks->read_func != NULL) {
        bool result = callbacks->read_func(sensor);
        if (result) {
            sensor->data.timestamp = HAL_GetTick();
            sensor->data.is_valid = true;
            sensor->error_count = 0;  // 成功读取，重置错误计数
        }
        return result;
    }
    
    return false;
}

/**
 * @brief 处理传感器错误
 */
static void SensorTask_HandleSensorError(SensorInstance_t* sensor) {
    sensor->error_count++;
    
    SENSOR_TASK_LOG("传感器 %s 错误，错误次数: %lu", sensor->name, sensor->error_count);
    
    // 如果错误次数过多，将传感器标记为错误状态
    if (sensor->error_count >= 5) {
        if (sensor->status != SENSOR_STATUS_ERROR) {
            sensor->status = SENSOR_STATUS_ERROR;
            SENSOR_TASK_LOG("传感器 %s 状态变更为错误", sensor->name);
            
            // 通知错误事件
            SensorTask_NotifyEvent(SENSOR_EVENT_ERROR, sensor->type, NULL, SENSOR_STATUS_ERROR);
        }
        
        // 如果错误次数过多，尝试重新初始化
        if (sensor->error_count >= 10) {
            SENSOR_TASK_LOG("尝试重新初始化传感器 %s", sensor->name);
            sensor->status = SENSOR_STATUS_INITIALIZING;
            sensor->error_count = 0;
        }
    }
}

/**
 * @brief 通知传感器事件
 */
static void SensorTask_NotifyEvent(SensorEventType_t event_type, 
                                  SensorType_t sensor_type,
                                  const SensorData_t* data,
                                  SensorStatus_t status) {
    if (g_event_callback != NULL) {
        SensorEvent_t event = {
            .event_type = event_type,
            .sensor_type = sensor_type,
            .status = status
        };
        
        if (data != NULL) {
            event.data = *data;
        }
        
        g_event_callback(&event);
    }
}


/**
 * @brief 获取传感器状态枚举字符串
 */
const char* SensorStatus_ToString(SensorStatus_t status) {
    switch (status) {
        case SENSOR_STATUS_OFFLINE:      return "OFFLINE";
        case SENSOR_STATUS_ONLINE:       return "ONLINE";
        case SENSOR_STATUS_ERROR:        return "ERROR";
        case SENSOR_STATUS_INITIALIZING: return "INITIALIZING";
        default:                         return "UNKNOWN";
    }
}

/** 
 * @brief 获取传感器类型枚举字符串
 */
const char* SensorType_ToString(SensorType_t type) {
    switch (type) {
        case SENSOR_TYPE_NONE:      return "NONE";
        case SENSOR_TYPE_GY30:      return "GY30";
        case SENSOR_TYPE_SHT30:     return "SHT30";
        case SENSOR_TYPE_MAX:       return "MAX";
        default:                    return "UNKNOWN";
    }
}

/**
 * @brief 获取传感器事件类型枚举字符串
 */
const char* SensorEventType_ToString(SensorEventType_t event) {
    switch (event) {
        case SENSOR_EVENT_DATA_UPDATE:     return "DATA_UPDATE";
        case SENSOR_EVENT_STATUS_CHANGE:   return "STATUS_CHANGE";
        case SENSOR_EVENT_ERROR:           return "ERROR";
        default:                           return "UNKNOWN_EVENT";
    }
}
