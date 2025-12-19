#ifndef SENSOR_H
#define SENSOR_H
#include <stdint.h>

void Sensor_Init(void);

// 【保留】读取微触开关 (PA3)
uint8_t Sensor_ReadMicroSwitch(void);

// 【核心】读取顶针传感器 ADC 是否达标 (ADC1_IN0 > 阈值)
// 返回 1=到位, 0=未到位
uint8_t Sensor_CheckThimble(void);

// 读取顶针就绪状态 (用于状态查询)
uint8_t Sensor_ReadReady(void);

#endif
