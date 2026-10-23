/**
 * @file    main.c
 * @brief   智能环境监测与物联网控制站 — FreeRTOS 版本
 * @note    6 个任务替代裸机超级循环:
 *          SensorTask(3) / AlarmTask(3) / DisplayTask(2) /
 *          ButtonTask(2) / BuzzerTask(2) / CloudTask(1)
 *
 *          资源保护: I2C_Mutex / Data_Mutex / UART_Mutex
 *          任务通信: ButtonQueue / BuzzerQueue
 */

#include "main.h"
#include "gpio.h"
#include "i2c.h"
#include "tim.h"
#include "usart.h"

/* ==================== 全局变量 ==================== */
SensorData_t g_sensorData = {0};
volatile uint32_t g_sysTick = 0;

/* ==================== 上电 I2C 自检 ==================== */
/* 只探测本机实际接的 3 个 7 位地址，用于接线后的第一轮排查：
 * SCD30=0x61，BH1750=0x23，OLED=0x3C。不会修改任何设备配置。 */
static void I2C_BootScan(uint8_t *scd30_ok, uint8_t *bh1750_ok, uint8_t *oled_ok)
{
    *scd30_ok = (HAL_I2C_IsDeviceReady(&hi2c1, (uint16_t)(0x61U << 1), 3, 20) == HAL_OK);
    *bh1750_ok = (HAL_I2C_IsDeviceReady(&hi2c1, (uint16_t)(0x23U << 1), 3, 20) == HAL_OK);
    *oled_ok = (HAL_I2C_IsDeviceReady(&hi2c1, (uint16_t)(0x3CU << 1), 3, 20) == HAL_OK);
}

/* ==================== 主函数 ==================== */
int main(void)
{
    uint8_t scd30_ok, bh1750_ok, oled_ok;
    char    i2c_line[24];

    /* 首轮采样前显示 --，不要用 0 冒充有效数据 */
    g_sensorData.temperature = -999.0f;
    g_sensorData.humidity    = -999.0f;
    g_sensorData.light       = -999.0f;
    g_sensorData.distance    = -999.0f;
    g_sensorData.co2         = -999.0f;
    g_sensorData.noise_db    = -999.0f;

    /* HAL 初始化 */
    HAL_Init();

    /* 系统时钟 72MHz */
    SystemClock_Config();

    /* 外设初始化（CubeMX 生成） */
    MX_GPIO_Init();
    MX_I2C1_Init();
    MX_TIM3_Init();
    MX_USART1_UART_Init();

    /* 上电先探测 I2C 设备，结果会显示在启动画面，便于接线排查 */
    I2C_BootScan(&scd30_ok, &bh1750_ok, &oled_ok);

    /* 驱动层初始化 */
    OLED_Init();
#if HW_ENABLE_DHT22
    DHT22_Init();
#endif
#if HW_ENABLE_BH1750
    BH1750_Init();           /* 光照传感器 (I2C) */
#endif
    (void)SCD30_Init(&I2C_BUS);  /* CO2+温湿度 (I2C)，失败时 SensorTask 会把 co2 置 -999 */
    Noise_Init();            /* 噪声传感器 (ADC1) */
#if HW_ENABLE_SR04
    SR04_Init();
#endif
    // ESP8266_Init 移到 CloudTask 内（调度器启动后执行）
    Button_Init();
    Buzzer_Init();           /* 蜂鸣器（当前高电平触发） */
    LED_Init();

    /* 启动画面：显示当前实际接的 I2C 设备（Y=应答，-=无应答） */
    snprintf(i2c_line, sizeof(i2c_line), "61:%c 23:%c 3C:%c",
             scd30_ok ? 'Y' : '-', bh1750_ok ? 'Y' : '-', oled_ok ? 'Y' : '-');
    OLED_ShowString(0, 2, "Air Quality v1.1", 0);
    OLED_ShowString(0, 4, "I2C", 0);
    OLED_ShowString(0, 5, i2c_line, 0);
#if HW_ENABLE_SR04
    OLED_ShowString(0, 6, "DIST ON", 0);
#else
    OLED_ShowString(0, 6, "DIST OFF", 0);
#endif
    OLED_Refresh();
    HAL_Delay(2500);
    OLED_Clear();

    /* 共享资源初始化（互斥量 + 队列） */
    TaskShared_Init();

    /* ========== 创建 RTOS 任务 ========== */
    BaseType_t ret;

    /* --- SensorTask --- */
    ret = xTaskCreate(SensorTask_Run,
                      "Sensor",
                      SENSOR_TASK_STACK_SIZE,
                      NULL,
                      SENSOR_TASK_PRIORITY,
                      NULL);
    configASSERT(ret == pdPASS);

    /* --- AlarmTask (prio=3, 500ms周期) --- */
    ret = xTaskCreate(AlarmTask_Run,
                      "Alarm",
                      ALARM_TASK_STACK_SIZE,
                      NULL,
                      ALARM_TASK_PRIORITY,
                      NULL);
    configASSERT(ret == pdPASS);

    /* --- DisplayTask (prio=2, 1s周期) --- */
    ret = xTaskCreate(DisplayTask_Run,
                      "Display",
                      DISPLAY_TASK_STACK_SIZE,
                      NULL,
                      DISPLAY_TASK_PRIORITY,
                      NULL);
    configASSERT(ret == pdPASS);

    /* --- ButtonTask (prio=2, 20ms周期) --- */
    ret = xTaskCreate(ButtonTask_Run,
                      "Button",
                      BUTTON_TASK_STACK_SIZE,
                      NULL,
                      BUTTON_TASK_PRIORITY,
                      NULL);
    configASSERT(ret == pdPASS);

    /* --- BuzzerTask (prio=2, 队列驱动，收到报警指令才动作) --- */
    ret = xTaskCreate(BuzzerTask_Run,
                      "Buzzer",
                      BUZZER_TASK_STACK_SIZE,
                      NULL,
                      BUZZER_TASK_PRIORITY,
                      NULL);
    configASSERT(ret == pdPASS);

    /* --- CloudTask (prio=1, 最低, 60s周期) --- */
    ret = xTaskCreate(CloudTask_Run,
                      "Cloud",
                      CLOUD_TASK_STACK_SIZE,
                      NULL,
                      CLOUD_TASK_PRIORITY,
                      NULL);
    configASSERT(ret == pdPASS);

    /* ========== 启动调度器（永不返回） ========== */
    vTaskStartScheduler();

    /* 理论上不会到这里，但如果发生则进入错误处理 */
    Error_Handler();
    return 0;
}

/* ==================== 系统时钟配置 ==================== */
/**
 * @brief  HSE(8MHz) → PLL(×9) → SYSCLK(72MHz)
 */
void SystemClock_Config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    RCC_OscInitStruct.HSEState = RCC_HSE_ON;
    RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
    RCC_OscInitStruct.HSIState = RCC_HSI_ON;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) {
        Error_Handler();
    }

    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
                                | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK) {
        Error_Handler();
    }
}

/* ==================== 错误处理 ==================== */
void Error_Handler(void)
{
    __disable_irq();
    while (1) {
        HAL_GPIO_TogglePin(LED_RED_PORT, LED_RED_PIN);
        for (volatile uint32_t i = 0; i < 500000; i++) { __NOP(); }
    }
}

/* FreeRTOS 栈溢出钩子 —— 红灯极快闪 = 栈溢出 */
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    (void)xTask;
    (void)pcTaskName;
    /* 所有 LED 同时快闪表示栈溢出 */
    while (1) {
        HAL_GPIO_WritePin(LED_RED_PORT,    LED_RED_PIN,    GPIO_PIN_SET);
        HAL_GPIO_WritePin(LED_YELLOW_PORT, LED_YELLOW_PIN, GPIO_PIN_SET);
        HAL_GPIO_WritePin(LED_GREEN_PORT,  LED_GREEN_PIN,  GPIO_PIN_SET);
        for (volatile uint32_t i = 0; i < 50000; i++) { __NOP(); }
        HAL_GPIO_WritePin(LED_RED_PORT,    LED_RED_PIN,    GPIO_PIN_RESET);
        HAL_GPIO_WritePin(LED_YELLOW_PORT, LED_YELLOW_PIN, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(LED_GREEN_PORT,  LED_GREEN_PIN,  GPIO_PIN_RESET);
        for (volatile uint32_t i = 0; i < 50000; i++) { __NOP(); }
    }
}

#ifdef USE_FULL_ASSERT
void assert_failed(uint8_t *file, uint32_t line)
{
    printf("Assert failed: %s, line %lu\r\n", file, line);
    Error_Handler();
}
#endif
