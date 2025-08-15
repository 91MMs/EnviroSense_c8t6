/**
 * @file sht30_simple.h
 * @brief SHT30 温湿度传感器简化驱动 - 头文件
 * @author MmsY (Adapted for SHT30)
 * @date 2025
 */

#ifndef __SHT30_SIMPLE_H
#define __SHT30_SIMPLE_H

#include "main.h"
#include "i2c.h"
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* --------------------------- 硬件配置 --------------------------- */
extern I2C_HandleTypeDef hi2c1;
#define SHT30_I2C_HANDLE         (&hi2c1)

/* --------------------------- SHT30基本定义 --------------------------- */
#define SHT30_ADDR_DEFAULT       0x44    // 默认I2C地址
#define SHT30_ADDR_ALT           0x45    // 可选I2C地址 (ADDR引脚接VCC)

// SHT30命令 (2字节)
#define SHT30_CMD_MEAS_SINGLE_H {0x2C, 0x06} // 单次测量，高精度
#define SHT30_CMD_RESET         {0x30, 0xA2} // 软复位

/* --------------------------- 简化函数接口 --------------------------- */

/**
 * @brief 初始化SHT30传感器
 * @param i2c_addr 传感器I2C地址 (通常是0x44)
 * @return true: 成功, false: 失败
 */
bool SHT30_Simple_Init(uint8_t i2c_addr);

/**
 * @brief 读取温度和湿度值
 * @param i2c_addr 传感器I2C地址
 * @param temp 输出温度值 (°C)
 * @param humi 输出湿度值 (%RH)
 * @return true: 成功, false: 失败
 */
bool SHT30_Simple_ReadTempHumi(uint8_t i2c_addr, float *temp, float *humi);

/**
 * @brief 检测SHT30传感器是否在线
 * @param i2c_addr 传感器I2C地址
 * @return true: 在线, false: 离线
 */
bool SHT30_Simple_IsOnline(uint8_t i2c_addr);

/**
 * @brief 扫描所有可能的SHT30地址
 */
uint8_t SHT30_Simple_ScanDevices(void);

#ifdef __cplusplus
}
#endif

#endif /* __SHT30_SIMPLE_H */
