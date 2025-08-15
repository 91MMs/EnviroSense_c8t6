/**
 * @file gy30_sensor.c
 * @brief GY30传感器集成到传感器任务系统
 * @author MmsY
 * @date 2025
*/

#include "gy30_sensor.h"
#include "gy30.h"
#include <stdio.h>
#include <string.h>

/* --------------------------- 私有变量 --------------------------- */
static GY30_Device_t g_gy30_device = {0};      // GY30设备实例

/* --------------------------- 私有函数声明 --------------------------- */
static bool GY30_Sensor_Init(SensorInstance_t* sensor);
static bool GY30_Sensor_Read(SensorInstance_t* sensor);
static bool GY30_Sensor_Deinit(SensorInstance_t* sensor);
static const char* GY30_Sensor_GetUnit(void);

/* --------------------------- 回调函数结构体 --------------------------- */
static const SensorCallbacks_t gy30_callbacks = {
    .init_func = GY30_Sensor_Init,
    .read_func = GY30_Sensor_Read,
    .deinit_func = GY30_Sensor_Deinit,
    .get_unit = GY30_Sensor_GetUnit
};

/* --------------------------- 公共函数实现 --------------------------- */

/**
 * @brief 注册GY30传感器到传感器任务系统
 */
bool GY30_Sensor_Register(void) {
    // 1. 注册GY30传感器
    bool result = SensorTask_RegisterSensor(
        SENSOR_TYPE_GY30,           // 传感器类型
        "GY30 光照传感器",          // 传感器名称
        &gy30_callbacks,            // 回调函数
        &g_gy30_device,             // 设备句柄
        2000                        // 更新间隔2秒
    );
    if (!result) {
        return false;  // 注册失败直接返回
    }

    // 2. 启用GY30传感器
    SensorTask_EnableSensor(SENSOR_TYPE_GY30);
    return result;
}

/**
 * @brief 获取GY30传感器数据
 */
bool GY30_Sensor_GetData(float* lux) {
    if (lux == NULL) return false;
    
    SensorData_t data;
    if (SensorTask_GetSensorData(SENSOR_TYPE_GY30, &data)) {
        *lux = data.values.gy30.lux;  // 获取光照强度
        return true;
    }
    return false;
}

/**
 * @brief 检查GY30传感器状态
 */
SensorStatus_t GY30_Sensor_GetStatus(void) {
    return SensorTask_GetSensorStatus(SENSOR_TYPE_GY30);
}

/**
 * @brief 设置GY30传感器更新间隔
 */
bool GY30_Sensor_SetUpdateInterval(uint32_t interval_ms) {
    return SensorTask_SetUpdateInterval(SENSOR_TYPE_GY30, interval_ms);
}

/* --------------------------- 传感器回调函数实现 --------------------------- */

/**
 * @brief GY30传感器初始化回调
 */
static bool GY30_Sensor_Init(SensorInstance_t* sensor) {
    if (sensor == NULL || sensor->device_handle == NULL) {
        GY30_SENSOR_LOG("GY30传感器初始化参数错误");
        return false;
    }
    
    GY30_Device_t* device = (GY30_Device_t*)sensor->device_handle;

    // 已经初始化则直接返回
    if (device->is_initialized) {
        return true;
    }
    
    // 初始化GY30传感器
    GY30_Status_t status = GY30_Init(device, BH1750_DEFAULT_ADDR);
    if (status != GY30_OK) {
        GY30_SENSOR_LOG("GY30传感器硬件初始化失败，状态码: %d", status);
        return false;
    }
    return true;
}

/**
 * @brief GY30传感器读取回调
 */
static bool GY30_Sensor_Read(SensorInstance_t* sensor) {
    if (sensor == NULL || sensor->device_handle == NULL) {
        GY30_SENSOR_LOG("GY30传感器读取数据时出现参数错误");
        return false;
    }
    
    GY30_Device_t* device = (GY30_Device_t*)sensor->device_handle;
    float lux_value = 0.0f;
    GY30_Status_t status = GY30_ReadLux(device, &lux_value);
    
    if (status == GY30_OK) {
        // 更新传感器数据
        sensor->data.values.gy30.lux = lux_value;
        sensor->data.is_valid = true;
        sensor->data.timestamp = HAL_GetTick();

        return true;
    } else if (status == GY30_NOT_READY) {
        // 数据还未准备好，不算错误
        return true;
    } else {
        // 读取失败
        sensor->data.is_valid = false;
        GY30_SENSOR_LOG("GY30读取失败，状态码: %d", status);
        return false;
    }
}

/**
 * @brief GY30传感器反初始化回调
 */
static bool GY30_Sensor_Deinit(SensorInstance_t* sensor) {
    if (sensor == NULL || sensor->device_handle == NULL) {
        GY30_SENSOR_LOG("GY30传感器反初始化参数错误");
        return false;
    }

    GY30_Device_t* device = (GY30_Device_t*)sensor->device_handle;
    if (!device->is_initialized) {
        return true;  // 如果未初始化则直接返回
    }
    
    // 让传感器进入睡眠模式以节省功耗
    GY30_Status_t status = GY30_Sleep(device);
    if (status != GY30_OK) {
        GY30_SENSOR_LOG("GY30传感器进入睡眠模式失败，状态码: %d", status);
    }

    device->is_initialized = false;  // 标记为未初始化
    sensor->data.is_valid = false;   // 标记数据无效
    return true;
}

/**
 * @brief 获取GY30传感器单位字符串
 */
static const char* GY30_Sensor_GetUnit(void) {
    return "lux";
}
