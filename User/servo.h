#ifndef SERVO_H
#define SERVO_H
#include <stdint.h>
void Servo_Init(void);
void Servo_SetAngle_Horizontal(int16_t angle); // PB3 TIM2_CH2
void Servo_SetAngle_Spin(int16_t angle); // PA8 TIM1_CH1
void Servo_SetAngle_Swing(int16_t angle); // PC7 TIM3_CH2
void Servo_Update(void);
#endif
