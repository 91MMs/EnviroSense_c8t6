/**
 * @file gy30_sensor.h
 * @brief GY30传感器集成到传感器任务系统头文件
 * @author MmsY
 * @date 2025
*/

#ifndef __GY30_SENSOR_H
#define __GY30_SENSOR_H

#include "sensor_task.h"
#include "gy30.h"
#include <stdint.h>
#include <stdbool.h>

#ifdef  __cplusplus
extern "C" {
#endif

/* --------------------------- 公共函数声明 --------------------------- */

/**
 * @brief 注册GY30传感器到传感器任务系统
 * @return true: 成功, false: 失败
 */
bool GY30_Sensor_Register(void);

/**
 * @brief 获取GY30传感器数据
 * @param lux 输出光照强度值 (单位: lux)
 * @return true: 成功, false: 失败
 */
bool GY30_Sensor_GetData(float* lux);

/**
 * @brief 检查GY30传感器状态
 * @return SensorStatus_t 传感器状态
 */
SensorStatus_t GY30_Sensor_GetStatus(void);

/**
 * @brief 设置GY30传感器更新间隔
 * @param interval_ms 更新间隔(毫秒)
 * @return true: 成功, false: 失败
 */
bool GY30_Sensor_SetUpdateInterval(uint32_t interval_ms);

/* --------------------------- 调试宏定义 --------------------------- */
#ifndef GY30_SENSOR_DEBUG
#define GY30_SENSOR_DEBUG 1
#endif

#if GY30_SENSOR_DEBUG
#define GY30_SENSOR_LOG(fmt, ...) printf("[GY30_SENSOR] " fmt "\r\n", ##__VA_ARGS__)
#else
#define GY30_SENSOR_LOG(fmt, ...)
#endif

#ifdef  __cplusplus
}
#endif

#endif /* __GY30_SENSOR_H */
