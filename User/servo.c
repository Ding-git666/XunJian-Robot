#include "servo.h"
#include "tim.h" // from CubeMX
#include "stm32f4xx_hal.h"
#include "gpio.h"

extern TIM_HandleTypeDef htim1; // PA8 TIM1_CH1
extern TIM_HandleTypeDef htim2; // PB3 TIM2_CH2
extern TIM_HandleTypeDef htim3; // PC7 TIM3_CH2

static int16_t target_h = 0;
static int16_t target_s = 0;
static int16_t target_w = 0;

void Servo_Init(void){
    HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
    HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_2);
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2);
}

static uint32_t angle_to_pulse(int16_t angle){
    // map -135..135 to 500..2500 us
    if(angle < -135) angle = -135;
    if(angle > 135) angle = 135;
    int32_t pulse = 1500 + (int32_t)angle * 1000 / 135;
    if(pulse < 500) pulse = 500;
    if(pulse > 2500) pulse = 2500;
    return (uint32_t)pulse;
}

void Servo_SetAngle_Horizontal(int16_t angle){
    target_h = angle;
    uint32_t pulse = angle_to_pulse(angle);
		//volatile uint32_t pulse_debug = pulse;
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, pulse);
}

void Servo_SetAngle_Spin(int16_t angle){
    target_s = angle;
    uint32_t pulse = angle_to_pulse(angle);
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, pulse);
}

void Servo_SetAngle_Swing(int16_t angle){
    target_w = angle;
    uint32_t pulse = angle_to_pulse(angle);
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, pulse);
}

void Servo_Update(void){
    // nothing for now; direct set functions already apply CCR
    (void)target_h; (void)target_s; (void)target_w;
}
