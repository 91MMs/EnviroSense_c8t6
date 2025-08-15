/**
 * @file sht30_simple.c
 * @brief SHT30 温湿度传感器简化驱动 - 源文件
 * @author MmsY (Adapted for SHT30)
 * @date 2025
 */

#include "sht30_simple.h"
#include "cmsis_os.h"
#include <stdio.h>

/* --------------------------- 私有函数声明 --------------------------- */
static bool SHT30_WriteCommand(uint8_t i2c_addr, const uint8_t* command, uint16_t size);
static bool SHT30_ReadData(uint8_t i2c_addr, uint8_t *data, uint16_t size);
static uint8_t SHT30_CheckCrc(uint8_t *data, uint8_t len);

/* --------------------------- 公共函数实现 --------------------------- */

/**
 * @brief 初始化SHT30传感器
 */
bool SHT30_Simple_Init(uint8_t i2c_addr) {
    printf("\n=== SHT30简化驱动初始化 ===\r\n");
    printf("尝试初始化地址: 0x%02X\r\n", i2c_addr);

    // 1. 检查设备是否在线
    if (!SHT30_Simple_IsOnline(i2c_addr)) {
        printf("设备离线，初始化失败\r\n");
        return false;
    }

    // 2. 复位传感器
    printf("发送复位命令...\r\n");
    uint8_t reset_cmd[2] = SHT30_CMD_RESET;
    if (!SHT30_WriteCommand(i2c_addr, reset_cmd, 2)) {
        printf("复位命令失败\r\n");
        return false;
    }
    osDelay(10); // 等待复位完成

    // 3. 验证初始化 - 尝试读取一次数据
    printf("验证初始化...\r\n");
    float test_temp, test_humi;
    if (SHT30_Simple_ReadTempHumi(i2c_addr, &test_temp, &test_humi)) {
        printf("SHT30初始化成功！测试读数: %.1f C, %.1f %%RH\r\n", test_temp, test_humi);
        return true;
    } else {
        printf("初始化验证失败，无法读取数据\r\n");
        return false;
    }
}

/**
 * @brief 读取温度和湿度值
 */
bool SHT30_Simple_ReadTempHumi(uint8_t i2c_addr, float *temp, float *humi) {
    if (temp == NULL || humi == NULL) {
        return false;
    }

    // 1. 发送单次测量命令
    uint8_t measure_cmd[2] = SHT30_CMD_MEAS_SINGLE_H;
    if (!SHT30_WriteCommand(i2c_addr, measure_cmd, 2)) {
        printf("发送测量命令失败\r\n");
        return false;
    }
    osDelay(20); // 等待测量完成

    // 2. 读取6字节数据
    uint8_t data[6];
    if (!SHT30_ReadData(i2c_addr, data, 6)) {
        return false;
    }

    // 3. 校验CRC
    if (SHT30_CheckCrc(data, 2) != data[2]) {
        printf("温度数据CRC校验失败! Expected: 0x%02X, Got: 0x%02X\r\n", SHT30_CheckCrc(data, 2), data[2]);
        return false;
    }
    printf("温度数据CRC校验成功\r\n");

    if (SHT30_CheckCrc(data + 3, 2) != data[5]) {
        printf("湿度数据CRC校验失败! Expected: 0x%02X, Got: 0x%02X\r\n", SHT30_CheckCrc(data + 3, 2), data[5]);
        return false;
    }
    printf("湿度数据CRC校验成功\r\n");

    // 4. 计算温湿度
    uint16_t raw_temp = (data[0] << 8) | data[1];
    uint16_t raw_humi = (data[3] << 8) | data[4];

    *temp = -45.0f + 175.0f * ((float)raw_temp / 65535.0f);
    *humi = 100.0f * ((float)raw_humi / 65535.0f);

    return true;
}

/**
 * @brief 检测SHT30传感器是否在线
 */
bool SHT30_Simple_IsOnline(uint8_t i2c_addr) {
    HAL_StatusTypeDef status = HAL_I2C_IsDeviceReady(
        SHT30_I2C_HANDLE,
        i2c_addr << 1,
        3,
        100
    );
    bool is_online = (status == HAL_OK);
    printf("地址0x%02X检测结果: %s (HAL状态: %d)\r\n",
           i2c_addr, is_online ? "在线" : "离线", status);
    return is_online;
}

/**
 * @brief 扫描SHT30设备
 */
uint8_t SHT30_Simple_ScanDevices(void) {
    printf("\n=== 扫描SHT30设备 ===\r\n");
    
    uint8_t test_addresses[] = {0x44, 0x45};
    int addr_count = sizeof(test_addresses) / sizeof(test_addresses[0]);
    bool found_device = false;
    
    for (int i = 0; i < addr_count; i++) {
        printf("扫描地址 0x%02X: ", test_addresses[i]);
        
        if (SHT30_Simple_IsOnline(test_addresses[i])) {
            printf("发现设备！\r\n");
            found_device = true;

            // 尝试读取数据验证设备
            if (SHT30_Simple_Init(test_addresses[i])) {
                float temp, humi;
                if (SHT30_Simple_ReadTempHumi(test_addresses[i], &temp, &humi)) {
                    printf("设备工作正常，当前读数: %.2f C, %.2f %%RH\r\n", temp, humi);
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
        printf("未发现任何SHT30设备\r\n");
        printf("请检查：\r\n");
        printf("1. 电源连接 (VCC, GND)\r\n");
        printf("2. I2C连接 (SDA, SCL)\r\n");
        printf("3. 上拉电阻 (通常4.7K)\r\n");
        printf("4. 地址检查 (GND=0x44, VCC=0x45)\r\n");
    }
    
    printf("=== 扫描完成 ===\r\n\n");
    return 0; // 未发现设备
}

/* --------------------------- 私有函数实现 --------------------------- */

static bool SHT30_WriteCommand(uint8_t i2c_addr, const uint8_t* command, uint16_t size) {
    HAL_StatusTypeDef status;
    printf("发送命令到地址 0x%02X: ", i2c_addr);
    for(int i=0; i<size; i++) printf("0x%02X ", command[i]);

    status = HAL_I2C_Master_Transmit(
        SHT30_I2C_HANDLE,
        i2c_addr << 1,
        (uint8_t*)command,
        size,
        200
    );
    
    bool success = (status == HAL_OK);
    printf("-> %s (HAL状态: %d)\r\n", success ? "成功" : "失败", status);
    return success;
}

static bool SHT30_ReadData(uint8_t i2c_addr, uint8_t *data, uint16_t size) {
    HAL_StatusTypeDef status = HAL_I2C_Master_Receive(
        SHT30_I2C_HANDLE,
        i2c_addr << 1,
        data,
        size,
        200
    );
    
    bool success = (status == HAL_OK);
    if (success) {
        printf("读取 %d 字节数据成功: ", size);
        for (int i = 0; i < size; i++) {
            printf("0x%02X ", data[i]);
        }
        printf("\r\n");
    } else {
        printf("数据读取失败 (HAL状态: %d)\r\n", status);
    }
    return success;
}

static uint8_t SHT30_CheckCrc(uint8_t *data, uint8_t len) {
    uint8_t crc = 0xFF;
    for (uint8_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (uint8_t j = 8; j > 0; --j) {
            if (crc & 0x80) {
                crc = (crc << 1) ^ 0x31;
            } else {
                crc = (crc << 1);
            }
        }
    }
    return crc;
}
