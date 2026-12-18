
#ifndef ENCODER_H
#define ENCODER_H

#include "stm32f1xx_hal.h"
#include <stdbool.h>
#include <stdint.h>

typedef struct
{
    GPIO_TypeDef *clk_port;
    uint16_t clk_pin;

    GPIO_TypeDef *dt_port;
    uint16_t dt_pin;

    GPIO_TypeDef *sw_port;
    uint16_t sw_pin;

    // Время антидребезга в миллисекундах
    uint16_t debounce_ms;

    // Внутреннее состояние энкодера
    uint8_t stable_ab;
    uint8_t candidate_ab;
    uint32_t ab_timer;

    int8_t step_accumulator;

    GPIO_PinState stable_sw;
    GPIO_PinState candidate_sw;
    uint32_t sw_timer;

    bool right_event;
    bool left_event;
    bool press_event;

} Encoder_HandleTypeDef;

void Encoder_Init(Encoder_HandleTypeDef *encoder);
void Encoder_Update(Encoder_HandleTypeDef *encoder);

bool Encoder_isRight(Encoder_HandleTypeDef *encoder);
bool Encoder_isLeft(Encoder_HandleTypeDef *encoder);
bool Encoder_isPressed(Encoder_HandleTypeDef *encoder);

#endif
