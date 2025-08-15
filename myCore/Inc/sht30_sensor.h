/**
 * @file sht30_sensor.h
 * @brief SHT30传感器集成到传感器任务系统头文件
 * @author MmsY
 * @date 2025
*/

#ifndef __SHT30_SENSOR_H
#define __SHT30_SENSOR_H

#include "sensor_task.h"
#include <stdint.h>
#include <stdbool.h>

#ifdef  __cplusplus
extern "C" {
#endif

/* --------------------------- 公共函数声明 --------------------------- */

/** 
 * @brief 注册SHT30传感器到传感器任务系统
 * @return true: 成功, false: 失败
 */
bool SHT30_Sensor_Register(void);

/**
 * @brief 获取SHT30传感器温度数据
 * @param temp 输出温度值 (单位: °C)
 * @return true: 成功, false: 失败
 */
bool SHT30_Sensor_GetTemp(float* temp);

/**
 * @brief 获取SHT30传感器湿度数据
 * @param humi 输出湿度值 (单位: %RH)
 * @return true: 成功, false: 失败
 */
bool SHT30_Sensor_GetHumi(float* humi);

/**
 * @brief 获取SHT30传感器温湿度数据
 * @param data 输出温湿度数据结构
 * @return true: 成功, false: 失败
 */
bool SHT30_Sensor_GetData(SensorSHT30Data_t* data);

/**
 * @brief 检查SHT30传感器状态
 * @return SensorStatus_t 传感器状态
 */
SensorStatus_t SHT30_Sensor_GetStatus(void);

/* --------------------------- 调试宏定义 --------------------------- */
#ifndef SHT30_SENSOR_DEBUG
#define SHT30_SENSOR_DEBUG 1
#endif

#if SHT30_SENSOR_DEBUG
#define SHT30_SENSOR_LOG(fmt, ...) printf("[SHT30_SENSOR] " fmt "\r\n", ##__VA_ARGS__)
#else
#define SHT30_SENSOR_LOG(fmt, ...)
#endif

#ifdef  __cplusplus
}
#endif

#endif /* __SHT30_SENSOR_H */
