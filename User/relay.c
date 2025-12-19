#include "relay.h"
#include "main.h"
#include "stm32f4xx_hal.h"
#include "gpio.h"

void Relay_Init(void){
    // GPIO already initialized by MX_GPIO_Init()
}

void Relay_Set(uint8_t id, uint8_t state){
    GPIO_TypeDef* port = NULL;
    uint16_t pin = 0;
    switch(id){
        case 1: port = PA5_GPIO_Port; pin = PA5_Pin; break;
        case 2: port = PB0_GPIO_Port; pin = PB0_Pin; break;
        case 3: port = PB1_GPIO_Port; pin = PB1_Pin; break;
        case 4: port = PC0_GPIO_Port; pin = PC0_Pin; break;
        case 5: port = PD8_GPIO_Port; pin = PD8_Pin; break;
        default: return;
    }
    HAL_GPIO_WritePin(port, pin, state ? GPIO_PIN_SET : GPIO_PIN_RESET);
}
