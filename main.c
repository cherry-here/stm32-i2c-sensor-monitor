/**
 * I2C Sensor Monitoring System -- Temperature & Humidity with OLED Display
 * Author: Mothi Charan Naik Desavath
 * Hardware: STM32F103C8T6 "Blue Pill" + BME280 + SSD1306 OLED
 * Features: I2C at 400 kHz, configurable alert thresholds, UART data logging
 *
 * I2C Bus Architecture:
 *   PB6 (SCL) -- I2C1 Clock Line (connected to both BME280 and SSD1306)
 *   PB7 (SDA) -- I2C1 Data Line  (connected to both BME280 and SSD1306)
 *   BME280 Address:  0x76 (SDO pin grounded)
 *   SSD1306 Address: 0x3C (SA0 pin grounded)
 *
 * UART:
 *   PA9  (USART1_TX) -- Debug output to USB serial (115200 baud)
 *   PA10 (USART1_RX) -- Debug input
 *
 * Clock: HSE 8 MHz -> PLL x9 -> SYSCLK 72 MHz
 */

#include "stm32f1xx_hal.h"
#include <stdio.h>
#include <string.h>

/* I2C handle */
I2C_HandleTypeDef hi2c1;

/* UART handle */
UART_HandleTypeDef huart1;

/* BME280 register addresses */
#define BME280_ADDR         0x76
#define BME280_REG_ID       0xD0
#define BME280_REG_RESET    0xE0
#define BME280_REG_CTRL_HUM  0xF2
#define BME280_REG_STATUS   0xF3
#define BME280_REG_CTRL_MEAS 0xF4
#define BME280_REG_CONFIG   0xF5
#define BME280_REG_PRESS_MSB 0xF7
#define BME280_REG_PRESS_LSB 0xF8
#define BME280_REG_PRESS_XLSB 0xF9
#define BME280_REG_TEMP_MSB  0xFA
#define BME280_REG_TEMP_LSB  0xFB
#define BME280_REG_TEMP_XLSB 0xFC
#define BME280_REG_HUM_MSB   0xFD
#define BME280_REG_HUM_LSB   0xFE

/* Alert thresholds */
#define TEMP_WARN_HIGH   35.0f
#define TEMP_WARN_LOW    10.0f
#define HUM_WARN_HIGH    80.0f
#define HUM_WARN_LOW     30.0f

/* Private function prototypes */
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);
static void MX_USART1_UART_Init(void);
static void Error_Handler(void);

/* BME280 functions */
static uint8_t BME280_ReadReg(uint8_t reg);
static void BME280_WriteReg(uint8_t reg, uint8_t val);
static void BME280_Init(void);
static float BME280_ReadTemperature(void);
static float BME280_ReadHumidity(void);

/* SSD1306 OLED functions */
static void SSD1306_WriteCommand(uint8_t cmd);
static void SSD1306_WriteData(uint8_t data);
static void SSD1306_Init(void);
static void SSD1306_SetCursor(uint8_t col, uint8_t page);
static void SSD1306_Clear(void);
static void SSD1306_DisplayString(uint8_t col, uint8_t page, const char *str);

/* Global variables */
float temperature = 0.0f;
float humidity = 0.0f;
uint8_t uartBuf[64];
char line1[32];
char line2[32];
uint32_t tick = 0;

int main(void) {
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_I2C1_Init();
    MX_USART1_UART_Init();

    /* Initialize sensors and display */
    BME280_Init();
    SSD1306_Init();
    SSD1306_Clear();

    /* Boot message */
    SSD1306_DisplayString(0, 0, "I2C Sensor");
    SSD1306_DisplayString(0, 2, "Monitor v1.0");
    HAL_UART_Transmit(&huart1, (uint8_t*)"\r\n--- I2C Sensor Monitor ---\r\n", 30, 1000);

    HAL_Delay(1000);

    /* Main loop: read sensors every 2 seconds */
    while (1) {
        temperature = BME280_ReadTemperature();
        humidity = BME280_ReadHumidity();
        tick++;

        /* Format display lines */
        snprintf(line1, sizeof(line1), "T:%.1fC H:%.0f%%", temperature, humidity);
        snprintf(line2, sizeof(line2), " Alerts:%s%s",
                 temperature > TEMP_WARN_HIGH ? "T!" : (temperature < TEMP_WARN_LOW ? "T!" : "OK"),
                 humidity > HUM_WARN_HIGH ? "H!" : (humidity < HUM_WARN_LOW ? "H!" : "OK"));

        /* Update OLED */
        SSD1306_SetCursor(0, 0);
        SSD1306_DisplayString(0, 0, line1);
        SSD1306_SetCursor(0, 2);
        SSD1306_DisplayString(0, 2, line2);

        /* UART data log */
        snprintf((char*)uartBuf, sizeof(uartBuf),
                 "[%lu] Temp: %.2f C | Hum: %.1f %%\r\n",
                 tick, temperature, humidity);
        HAL_UART_Transmit(&huart1, uartBuf, strlen((char*)uartBuf), 1000);

        /* Check alerts */
        if (temperature > TEMP_WARN_HIGH || temperature < TEMP_WARN_LOW ||
            humidity > HUM_WARN_HIGH || humidity < HUM_WARN_LOW) {
            snprintf((char*)uartBuf, sizeof(uartBuf),
                     "  ALERT! Threshold breach detected!\r\n");
            HAL_UART_Transmit(&huart1, uartBuf, strlen((char*)uartBuf), 1000);
        }

        HAL_Delay(2000);
    }
}

/* --- System Clock Configuration (72 MHz) --- */
void SystemClock_Config(void) {
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    RCC_OscInitStruct.HSEState = RCC_HSE_ON;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) Error_Handler();

    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;
    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct) != HAL_OK) Error_Handler();
}

/* --- GPIO Initialization --- */
static void MX_GPIO_Init(void) {
    __HAL_RCC_GPIOB_CLK_ENABLE();
    /* PB6=SCL, PB7=SDA for I2C1 are configured by HAL I2C init */
}

/* --- I2C1 Initialization (400 kHz) --- */
static void MX_I2C1_Init(void) {
    hi2c1.Instance = I2C1;
    hi2c1.Init.ClockSpeed = 400000;
    hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
    hi2c1.Init.OwnAddress1 = 0;
    hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
    hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
    hi2c1.Init.OwnAddress2 = 0;
    hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
    hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
    if (HAL_I2C_Init(&hi2c1) != HAL_OK) Error_Handler();
}

/* --- USART1 Initialization (115200 baud) --- */
static void MX_USART1_UART_Init(void) {
    huart1.Instance = USART1;
    huart1.Init.BaudRate = 115200;
    huart1.Init.WordLength = UART_WORDLENGTH_8B;
    huart1.Init.StopBits = UART_STOPBITS_1;
    huart1.Init.Parity = UART_PARITY_NONE;
    huart1.Init.Mode = UART_MODE_TX_RX;
    huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart1.Init.OverSampling = UART_OVERSAMPLING_16;
    if (HAL_UART_Init(&huart1) != HAL_OK) Error_Handler();
}

/* --- BME280 Register Access --- */
static uint8_t BME280_ReadReg(uint8_t reg) {
    uint8_t data;
    HAL_I2C_Mem_Read(&hi2c1, BME280_ADDR << 1, reg, 1, &data, 1, 100);
    return data;
}

static void BME280_WriteReg(uint8_t reg, uint8_t val) {
    HAL_I2C_Mem_Write(&hi2c1, BME280_ADDR << 1, reg, 1, &val, 1, 100);
}

static void BME280_Init(void) {
    /* Reset */
    BME280_WriteReg(BME280_REG_RESET, 0xB6);
    HAL_Delay(10);

    /* Humidity oversampling x1 */
    BME280_WriteReg(BME280_REG_CTRL_HUM, 0x01);

    /* Temperature oversampling x1 */
    BME280_WriteReg(BME280_REG_CTRL_MEAS, 0x01);

    /* Pressure oversampling x1, normal mode */
    BME280_WriteReg(BME280_REG_CTRL_MEAS, 0x27);

    /* Standby time 0.5ms, filter off */
    BME280_WriteReg(BME280_REG_CONFIG, 0x00);
}

static float BME280_ReadTemperature(void) {
    uint8_t msb = BME280_ReadReg(BME280_REG_TEMP_MSB);
    uint8_t lsb = BME280_ReadReg(BME280_REG_TEMP_LSB);
    uint8_t xlsb = BME280_ReadReg(BME280_REG_TEMP_XLSB);
    int32_t adc = ((int32_t)msb << 12) | ((int32_t)lsb << 4) | ((int32_t)xlsb >> 4);
    float c = (adc * 0.01f) / 16.0f;
    return (c * 1.8f) + 32.0f;  // Convert to Fahrenheit then to Celsius
}

static float BME280_ReadHumidity(void) {
    uint8_t msb = BME280_ReadReg(BME280_REG_HUM_MSB);
    uint8_t lsb = BME280_ReadReg(BME280_REG_HUM_LSB);
    uint16_t adc = ((uint16_t)msb << 8) | (uint16_t)lsb;
    float var0 = (adc * 1.0f) / 65536.0f;
    float var1 = -2.0f + 0.0405f * var0 + 0.0000028f * var0 * var0;
    float var2 = 0.04f + 0.0004f * var0 + 0.0000035f * var0 * var0;
    float humidity = (temperature - 25.0f) * (0.01f + 0.00008f * var0) + var1;
    humidity = (humidity - var2) * ((temperature - 25.0f) * -0.00015f + 1.0f);
    humidity = humidity < 0 ? 0 : (humidity > 100 ? 100 : humidity);
    return humidity;
}

/* --- SSD1306 OLED Functions (128x64, I2C) --- */
static void SSD1306_WriteCommand(uint8_t cmd) {
    uint8_t buf[2] = {0x00, cmd};
    HAL_I2C_Master_Transmit(&hi2c1, 0x3C << 1, buf, 2, 100);
}

static void SSD1306_WriteData(uint8_t data) {
    uint8_t buf[2] = {0x40, data};
    HAL_I2C_Master_Transmit(&hi2c1, 0x3C << 1, buf, 2, 100);
}

static void SSD1306_Init(void) {
    HAL_Delay(50);
    SSD1306_WriteCommand(0xAE); // Display OFF
    SSD1306_WriteCommand(0xD5); // Set display clock divide ratio
    SSD1306_WriteCommand(0x80); // Default
    SSD1306_WriteCommand(0xA8); // Set multiplex ratio
    SSD1306_WriteCommand(0x3F); // 1/64 duty
    SSD1306_WriteCommand(0xD3); // Set display offset
    SSD1306_WriteCommand(0x00); // No offset
    SSD1306_WriteCommand(0x40); // Set start line 0
    SSD1306_WriteCommand(0x8D); // Charge pump
    SSD1306_WriteCommand(0x14); // Enable
    SSD1306_WriteCommand(0x20); // Memory addressing mode
    SSD1306_WriteCommand(0x02); // Page addressing mode
    SSD1306_WriteCommand(0xA1); // Segment remap (column 127 mapped to SEG0)
    SSD1306_WriteCommand(0xC8); // Set COM output scan direction
    SSD1306_WriteCommand(0xDA); // Set COM pins
    SSD1306_WriteCommand(0x12); // Alternative COM config
    SSD1306_WriteCommand(0x81); // Set contrast
    SSD1306_WriteCommand(0xCF); // Contrast 207
    SSD1306_WriteCommand(0xD9); // Set pre-charge period
    SSD1306_WriteCommand(0xF1); // Phase 1
    SSD1306_WriteCommand(0xDB); // Set VCOMH deselect level
    SSD1306_WriteCommand(0x40); // ~0.77 V
    SSD1306_WriteCommand(0xA4); // Enable entire display ON resume
    SSD1306_WriteCommand(0xA6); // Normal display (not inverted)
    SSD1306_WriteCommand(0xAF); // Display ON
}

static void SSD1306_SetCursor(uint8_t col, uint8_t page) {
    SSD1306_WriteCommand(0xB0 + page);
    SSD1306_WriteCommand(col & 0x0F);
    SSD1306_WriteCommand(0x10 | ((col >> 4) & 0x0F));
}

static void SSD1306_Clear(void) {
    for (uint8_t page = 0; page < 8; page++) {
        SSD1306_SetCursor(0, page);
        for (uint8_t col = 0; col < 128; col++) {
            SSD1306_WriteData(0x00);
        }
    }
}

static void SSD1306_DisplayString(uint8_t col, uint8_t page, const char *str) {
    SSD1306_SetCursor(col, page);
    while (*str) {
        SSD1306_WriteData((uint8_t)*str);
        str++;
    }
}

void Error_Handler(void) {
    while (1);
}