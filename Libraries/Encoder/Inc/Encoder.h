
#ifndef ENCODER_H
#define ENCODER_H

#include "stm32f1xx_hal.h"
#include <stdbool.h>

typedef struct
{
    GPIO_TypeDef *clk_port;
    uint16_t clk_pin;

    GPIO_TypeDef *dt_port;
    uint16_t dt_pin;

    GPIO_TypeDef *sw_port;
    uint16_t sw_pin;

} Encoder_HandleTypeDef;

bool Encoder_isRight(Encoder_HandleTypeDef *encoder);
bool Encoder_isLeft(Encoder_HandleTypeDef *encoder);

#endif
