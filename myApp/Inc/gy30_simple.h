/**
 * @file gy30_simple.h
 * @brief GY-30 (BH1750) 光照传感器简化驱动 - 头文件
 * @author MmsY
 * @date 2025
 */

#ifndef __GY30_SIMPLE_H
#define __GY30_SIMPLE_H

#include "main.h"
#include "i2c.h"
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* --------------------------- 硬件配置 --------------------------- */
extern I2C_HandleTypeDef hi2c1;
#define GY30_I2C_HANDLE         (&hi2c1)

/* --------------------------- BH1750基本定义 --------------------------- */
#define BH1750_ADDR_LOW         0x23    // ADDR引脚接GND
#define BH1750_ADDR_HIGH        0x5C    // ADDR引脚接VCC

// BH1750命令
#define BH1750_POWER_DOWN       0x00
#define BH1750_POWER_ON         0x01
#define BH1750_RESET            0x07
#define BH1750_CONT_H_MODE      0x10    // 连续高分辨率模式
#define BH1750_CONT_L_MODE      0x13    // 连续低分辨率模式
#define BH1750_ONE_H_MODE       0x20    // 单次高分辨率模式

/* --------------------------- 简化函数接口 --------------------------- */

/**
 * @brief 初始化GY30传感器
 * @param i2c_addr 传感器I2C地址 (0x23或0x5C)
 * @return true: 成功, false: 失败
 */
bool GY30_Simple_Init(uint8_t i2c_addr);

/**
 * @brief 读取光照强度值
 * @param i2c_addr 传感器I2C地址
 * @param lux 输出光照强度值
 * @return true: 成功, false: 失败
 */
bool GY30_Simple_ReadLux(uint8_t i2c_addr, float *lux);

/**
 * @brief 检测GY30传感器是否在线
 * @param i2c_addr 传感器I2C地址
 * @return true: 在线, false: 离线
 */
bool GY30_Simple_IsOnline(uint8_t i2c_addr);

/**
 * @brief 扫描所有可能的GY30地址
 */
uint8_t GY30_Simple_ScanDevices(void);

#ifdef __cplusplus
}
#endif

#endif /* __GY30_SIMPLE_H */
