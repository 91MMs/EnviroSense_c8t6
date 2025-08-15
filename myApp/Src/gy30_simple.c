/**
 * @file gy30_simple.c
 * @brief GY-30 (BH1750) 光照传感器简化驱动 - 源文件
 * @author MmsY
 * @date 2025
 */

#include "gy30_simple.h"
#include "cmsis_os.h"
#include <stdio.h>

/* --------------------------- 私有函数声明 --------------------------- */
static bool GY30_WriteCommand(uint8_t i2c_addr, uint8_t command);
static bool GY30_ReadData(uint8_t i2c_addr, uint8_t *data, uint16_t size);

/* --------------------------- 公共函数实现 --------------------------- */

/**
 * @brief 初始化GY30传感器
 */
bool GY30_Simple_Init(uint8_t i2c_addr) {
    printf("\n=== GY30简化驱动初始化 ===\r\n");
    printf("尝试初始化地址: 0x%02X\r\n", i2c_addr);
    
    // 1. 检查设备是否在线
    if (!GY30_Simple_IsOnline(i2c_addr)) {
        printf("设备离线，初始化失败\r\n");
        return false;
    }
    
    // 2. 重置传感器
    printf("发送重置命令...\r\n");
    if (!GY30_WriteCommand(i2c_addr, BH1750_RESET)) {
        printf("重置命令失败\r\n");
        return false;
    }
    osDelay(50); // 等待重置完成
    
    // 3. 上电
    printf("发送上电命令...\r\n");
    if (!GY30_WriteCommand(i2c_addr, BH1750_POWER_ON)) {
        printf("上电命令失败\r\n");
        return false;
    }
    osDelay(50); // 等待上电稳定
    
    // 4. 设置连续高分辨率模式
    printf("设置测量模式...\r\n");
    if (!GY30_WriteCommand(i2c_addr, BH1750_CONT_H_MODE)) {
        printf("模式设置失败\r\n");
        return false;
    }
    osDelay(200); // 等待第一次测量完成
    
    // 5. 验证初始化 - 尝试读取一次数据
    printf("验证初始化...\r\n");
    float test_lux;
    if (GY30_Simple_ReadLux(i2c_addr, &test_lux)) {
        printf("GY30初始化成功！测试读数: %.1f lux\r\n", test_lux);
        return true;
    } else {
        printf("初始化验证失败\r\n");
        return false;
    }
}

/**
 * @brief 读取光照强度值
 */
bool GY30_Simple_ReadLux(uint8_t i2c_addr, float *lux) {
    if (lux == NULL) {
        return false;
    }
    
    // 读取2字节数据
    uint8_t data[2];
    if (!GY30_ReadData(i2c_addr, data, 2)) {
        printf("数据读取失败\r\n");
        return false;
    }
    
    // 转换为光照强度值
    uint16_t raw_value = (data[0] << 8) | data[1];
    *lux = (float)raw_value / 1.2f; // BH1750标准转换公式
    
    return true;
}

/**
 * @brief 检测GY30传感器是否在线
 */
bool GY30_Simple_IsOnline(uint8_t i2c_addr) {
    // 使用HAL库的设备就绪检测
    HAL_StatusTypeDef status = HAL_I2C_IsDeviceReady(
        GY30_I2C_HANDLE,
        i2c_addr << 1,  // 7位地址需要左移1位
        3,              // 重试次数
        100             // 超时时间
    );
    
    bool is_online = (status == HAL_OK);
    printf("地址0x%02X检测结果: %s (HAL状态: %d)\r\n", 
           i2c_addr, is_online ? "在线" : "离线", status);
    
    return is_online;
}

/**
 * @brief 扫描所有可能的GY30地址
 */
uint8_t GY30_Simple_ScanDevices(void) {
    printf("\n=== GY30设备扫描 ===\r\n");
    
    uint8_t test_addresses[] = {0x23, 0x5C};
    int addr_count = sizeof(test_addresses) / sizeof(test_addresses[0]);
    bool found_device = false;
    
    for (int i = 0; i < addr_count; i++) {
        printf("扫描地址 0x%02X: ", test_addresses[i]);
        
        if (GY30_Simple_IsOnline(test_addresses[i])) {
            printf("发现设备！\r\n");
            found_device = true;
            
            // 尝试读取数据验证设备
            if (GY30_Simple_Init(test_addresses[i])) {
                float lux;
                if (GY30_Simple_ReadLux(test_addresses[i], &lux)) {
                    printf("设备工作正常，当前光照: %.1f lux\r\n", lux);
                }
                return test_addresses[i]; // 返回找到的第一个设备地址
            } else {
                printf("设备初始化失败\r\n");
                return 0; // 初始化失败，返回0
            }

        } else {
            printf("无设备\r\n");
        }
    }
    
    if (!found_device) {
        printf("未发现任何GY30设备\r\n");
        printf("请检查：\r\n");
        printf("1. 电源连接 (VCC, GND)\r\n");
        printf("2. I2C连接 (SDA, SCL)\r\n");
        printf("3. 上拉电阻 (通常4.7K)\r\n");
        printf("4. ADDR引脚连接 (GND=0x23, VCC=0x5C)\r\n");
    }
    
    printf("=== 扫描完成 ===\r\n\n");
    return 0;
}

/* --------------------------- 私有函数实现 --------------------------- */

/**
 * @brief 向GY30发送命令
 */
static bool GY30_WriteCommand(uint8_t i2c_addr, uint8_t command) {
    HAL_StatusTypeDef status;
    
    printf("发送命令 0x%02X 到地址 0x%02X: ", command, i2c_addr);
    
    status = HAL_I2C_Master_Transmit(
        GY30_I2C_HANDLE,
        i2c_addr << 1,  // 7位地址左移1位
        &command,
        1,
        200             // 200ms超时
    );
    
    bool success = (status == HAL_OK);
    printf("%s (HAL状态: %d)\r\n", success ? "成功" : "失败", status);
    
    if (success) {
        osDelay(10); // 命令间隔
    }
    
    return success;
}

/**
 * @brief 从GY30读取数据
 */
static bool GY30_ReadData(uint8_t i2c_addr, uint8_t *data, uint16_t size) {
    if (data == NULL) {
        return false;
    }
    
    HAL_StatusTypeDef status = HAL_I2C_Master_Receive(
        GY30_I2C_HANDLE,
        i2c_addr << 1,  // 7位地址左移1位
        data,
        size,
        200             // 200ms超时
    );
    
    bool success = (status == HAL_OK);
    
    if (success) {
        printf("读取数据成功: ");
        for (int i = 0; i < size; i++) {
            printf("0x%02X ", data[i]);
        }
        printf("\r\n");
    } else {
        printf("数据读取失败 (HAL状态: %d)\r\n", status);
    }
    
    return success;
}
