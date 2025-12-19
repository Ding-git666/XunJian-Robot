#include "sensor.h"
#include "adc.h"
#include "main.h"
#include "stm32f4xx_hal.h"
#include "gpio.h" // 必须包含，PA3_Pin 定义在这里

// 引入 CubeMX 生成的 ADC 句柄
extern ADC_HandleTypeDef hadc1;

// 设定顶针触发的 ADC 阈值 (范围 0~4095)
// 假设电压越高越紧，大于 2000 算到位
#define THIMBLE_THRESHOLD  2000 

void Sensor_Init(void){
    // ADC init done in MX_ADC1_Init()
}

// 【保留但暂不用于运动控制】读取微触开关 (PA3)
uint8_t Sensor_ReadMicroSwitch(void){
    // 直接使用 gpio.h 中定义的宏，已经确认存在
    GPIO_PinState st = HAL_GPIO_ReadPin(PA3_GPIO_Port, PA3_Pin);
    return (st == GPIO_PIN_SET) ? 1 : 0;
}

// 【核心运动控制】读取顶针传感器 ADC 值是否达标 (ADC1_IN0)
// 返回: 1=到位 (值>阈值), 0=未到位
uint8_t Sensor_CheckThimble(void){
    // 1. 配置 ADC 通道 (适配你的硬件: ADC1_IN0)
    ADC_ChannelConfTypeDef sConfig = {0};
    sConfig.Channel = ADC_CHANNEL_0; // 明确指定 Channel 0
    sConfig.Rank = 1;
    sConfig.SamplingTime = ADC_SAMPLETIME_3CYCLES; 
    
    if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
    {
        return 0; // 配置失败
    }

    // 2. 启动转换
    HAL_ADC_Start(&hadc1);
    
    // 3. 等待转换完成 (超时 10ms)
    if (HAL_ADC_PollForConversion(&hadc1, 10) == HAL_OK) {
        // 4. 读取数值
        uint32_t val = HAL_ADC_GetValue(&hadc1);
        
        // 5. 判断阈值 (核心逻辑)
        if (val > THIMBLE_THRESHOLD) {
            return 1; // 到位
        }
    }
    
    return 0; // 未到位
}

// 读取顶针就绪状态 (对应协议查询的 bit1)
uint8_t Sensor_ReadReady(void){
    return 1; // 默认就绪
}