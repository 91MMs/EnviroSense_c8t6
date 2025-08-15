/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include "i2c_bus_manager.h"
#include "gy30.h"
#include "ssd1306.h"
#include "key_task.h"

#include "oled_task.h"
#include "sensor_app.h"
#include "key_app.h"


/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
#ifndef FREERTOS_DEBUG
#define FREERTOS_DEBUG 1
#endif

#if FREERTOS_DEBUG
#define FREERTOS_LOG(fmt, ...) printf("[FREERTOS] " fmt "\r\n", ##__VA_ARGS__)
#else
#define FREERTOS_LOG(fmt, ...)
#endif

#define SENSOR_INIT_TASK 1
#define GY30_TEST_TASK 0
#define SHT30_TEST_TASK 0
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */

/* USER CODE END Variables */
osThreadId defaultTaskHandle;
osThreadId ledTaskHandle;

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */
void SystemAppInitTask(void const* argument);
void GY30TestTask(void const* argument);
void SHT30TestTask(void const* argument);
/* USER CODE END FunctionPrototypes */

void StartDefaultTask(void const * argument);
void StartLedTask(void const * argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/* GetIdleTaskMemory prototype (linked to static allocation support) */
void vApplicationGetIdleTaskMemory( StaticTask_t **ppxIdleTaskTCBBuffer, StackType_t **ppxIdleTaskStackBuffer, uint32_t *pulIdleTaskStackSize );

/* Hook prototypes */
void vApplicationMallocFailedHook(void);

/* USER CODE BEGIN 5 */
__weak void vApplicationMallocFailedHook(void)
{
   /* vApplicationMallocFailedHook() will only be called if
   configUSE_MALLOC_FAILED_HOOK is set to 1 in FreeRTOSConfig.h. It is a hook
   function that will get called if a call to pvPortMalloc() fails.
   pvPortMalloc() is called internally by the kernel whenever a task, queue,
   timer or semaphore is created. It is also called by various parts of the
   demo application. If heap_1.c or heap_2.c are used, then the size of the
   heap available to pvPortMalloc() is defined by configTOTAL_HEAP_SIZE in
   FreeRTOSConfig.h, and the xPortGetFreeHeapSize() API function can be used
   to query the size of free heap space that remains (although it does not
   provide information on how the remaining heap might be fragmented). */
}
/* USER CODE END 5 */

/* USER CODE BEGIN GET_IDLE_TASK_MEMORY */
static StaticTask_t xIdleTaskTCBBuffer;
static StackType_t xIdleStack[configMINIMAL_STACK_SIZE];

void vApplicationGetIdleTaskMemory( StaticTask_t **ppxIdleTaskTCBBuffer, StackType_t **ppxIdleTaskStackBuffer, uint32_t *pulIdleTaskStackSize )
{
  *ppxIdleTaskTCBBuffer = &xIdleTaskTCBBuffer;
  *ppxIdleTaskStackBuffer = &xIdleStack[0];
  *pulIdleTaskStackSize = configMINIMAL_STACK_SIZE;
  /* place for user code */
}
/* USER CODE END GET_IDLE_TASK_MEMORY */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */
    /* 初始化I2C总线管理器 */
    if (!I2C_Bus_Manager_Init()) {
        FREERTOS_LOG("I2C总线管理器初始化失败");
        while (1);
    }
    // FREERTOS_LOG("I2C总线管理器初始化成功");

    /* 初始化OLED任务 */
    if (!OLED_Task_Init()) {
        FREERTOS_LOG("OLED任务初始化失败");
        while (1);
    }
    // FREERTOS_LOG("OLED任务初始化成功");

    /* 初始化KEY消息队列 */
    if (!Key_Task_Init()) {
        FREERTOS_LOG("KEY消息队列初始化获任务创建失败");
        while (1);
    }
    FREERTOS_LOG("KEY消息队列初始化成功");
    
  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* definition and creation of defaultTask */
  osThreadDef(defaultTask, StartDefaultTask, osPriorityNormal, 0, 128);
  defaultTaskHandle = osThreadCreate(osThread(defaultTask), NULL);

  /* definition and creation of ledTask */
  osThreadDef(ledTask, StartLedTask, osPriorityIdle, 0, 128);
  ledTaskHandle = osThreadCreate(osThread(ledTask), NULL);

  /* USER CODE BEGIN RTOS_THREADS */
#if SENSOR_INIT_TASK
    osThreadDef(SystemAppInitTask, SystemAppInitTask, osPriorityNormal, 0, 256);
    osThreadCreate(osThread(SystemAppInitTask), NULL);
#endif

#if GY30_TEST_TASK
    #include "gy30_simple.h"
    osThreadDef(gy30TestTask, GY30TestTask, osPriorityNormal, 0, 512);
    osThreadCreate(osThread(gy30TestTask), NULL);
#endif

#if SHT30_TEST_TASK
    #include "sht30_simple.h"
    osThreadDef(sht30TestTask, SHT30TestTask, osPriorityNormal, 0, 512);
    osThreadCreate(osThread(sht30TestTask), NULL);
#endif
  /* USER CODE END RTOS_THREADS */

}

/* USER CODE BEGIN Header_StartDefaultTask */
/**
  * @brief  Function implementing the defaultTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void const * argument)
{
  /* USER CODE BEGIN StartDefaultTask */
    /* 无限循环 */
    uint16_t counter = 0;
    char buffer[16];

    OLED_ClearAll();
    osDelay(500);

    // 在 (0, 0) 创建一个用于显示计数的widget，创建成功会返回一个句柄
    oled_widget_handle_t counter_handle = OLED_Create_TextWidget(0, 48, "Counter: 0");
    for (;;) {
        osDelay(1000);  // 每秒加一

        // 更新同一个widget的内容，不会产生新的widget实例
        sprintf(buffer, "Counter:%d", ++counter);
        OLED_Update_TextWidget(counter_handle, buffer);        
    }
  /* USER CODE END StartDefaultTask */
}

/* USER CODE BEGIN Header_StartLedTask */
/**
* @brief Function implementing the ledTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartLedTask */
void StartLedTask(void const * argument)
{
  /* USER CODE BEGIN StartLedTask */
    /* 无限循环 */
    for (;;) {
        // 翻转LED
        HAL_GPIO_TogglePin(LED0_GPIO_Port, LED0_Pin);
        // HAL_GPIO_TogglePin(LED_GY30_GPIO_Port, LED_GY30_Pin);
        // HAL_GPIO_TogglePin(LED_SHT30_GPIO_Port, LED_SHT30_Pin);
        // HAL_GPIO_TogglePin(LED_L_GPIO_Port, LED_L_Pin);
        osDelay(500);
    }
  /* USER CODE END StartLedTask */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */
void SystemAppInitTask(void const* argument) {
    // 等待系统完全启动
    osDelay(2000);

    // 初始化传感器系统
    if (!Sensor_System_Init()) {
        FREERTOS_LOG("传感器系统初始化失败");
    } else {
        FREERTOS_LOG("传感器系统初始化成功");
    }

    // 启动按键扫描任务
    if (!Key_Process_Init()) {
        FREERTOS_LOG("按键扫描任务初始化失败");
    } else {
        FREERTOS_LOG("按键扫描任务初始化成功");
    }

    // 初始化完成后删除本任务
    FREERTOS_LOG("系统初始化任务完成，删除本任务");
    osThreadTerminate(osThreadGetId());
}

#if GY30_TEST_TASK
// GY30测试任务
void GY30TestTask(void const* argument) {
    // 1. 扫描设备
    uint8_t addr_to_test = GY30_Simple_ScanDevices();
    if (addr_to_test == 0) {
        printf("未发现GY30设备，任务结束\r\n");
        osThreadTerminate(osThreadGetId());
        return;
    }

    // 2. 初始化找到的设备
    if (GY30_Simple_Init(addr_to_test)) {  // 0x23 或者0x5C
        printf("GY30初始化成功\r\n");

        // 3. 持续读取数据
        printf("\n--- 开始连续读取测试 (10次) ---\r\n");
        for (int i = 0; i < 10; i++) {
            float lux;
            if (GY30_Simple_ReadLux(addr_to_test, &lux)) {
                printf("光照强度: %.1f lux\r\n", lux);
            }
            osDelay(1000);
        }
    }

    FREERTOS_LOG("GY30测试任务完成，删除本任务");
    osThreadTerminate(osThreadGetId());
}
#endif


#if SHT30_TEST_TASK
// SHT30测试任务
void SHT30TestTask(void const* argument) {
    uint8_t addr_to_test = SHT30_Simple_ScanDevices();  // 扫描SHT30设备

    if (addr_to_test == 0) {
        printf("未发现SHT30设备，任务结束\r\n");
        osThreadTerminate(osThreadGetId());
        return;
    }

    printf("找到SHT30设备，地址: 0x%02X\r\n", addr_to_test);  // 0x44 或者0x45
    if (SHT30_Simple_Init(addr_to_test)) {
        printf("\n--- 开始连续读取测试 (10次) ---\r\n");
        for (int i = 0; i < 10; i++) {
            float temp, humi;
            if (SHT30_Simple_ReadTempHumi(addr_to_test, &temp, &humi)) {
                printf("读数 %d: 温度 = %.2f C, 湿度 = %.2f %%RH\r\n", i + 1, temp, humi);
            } else {
                printf("读数 %d: 失败\r\n", i + 1);
            }
            osDelay(2000);  // 每2秒读一次
        }
        printf("--- 测试完成 ---\r\n");
    }

    FREERTOS_LOG("GY30测试任务完成，删除本任务");
    osThreadTerminate(osThreadGetId());
}
#endif
/* USER CODE END Application */

