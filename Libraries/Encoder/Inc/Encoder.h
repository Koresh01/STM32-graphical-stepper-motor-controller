
#ifndef ENCODER_H
#define ENCODER_H

#include "stm32f1xx_hal.h"
#include <stdbool.h>
#include <stdint.h>

typedef struct
{
    // GPIO
    GPIO_TypeDef *clk_port;
    uint16_t clk_pin;

    GPIO_TypeDef *dt_port;
    uint16_t dt_pin;

    GPIO_TypeDef *sw_port;
    uint16_t sw_pin;

    // Debounce time
    uint32_t debounce_ms;

    // Filter states
    GPIO_PinState stable_clk;
    GPIO_PinState stable_dt;
    GPIO_PinState stable_sw;

    GPIO_PinState candidate_clk;
    GPIO_PinState candidate_dt;
    GPIO_PinState candidate_sw;

    uint32_t clk_change_time;
    uint32_t dt_change_time;
    uint32_t sw_change_time;

    // Encoder rotation
    uint8_t prev_ab;
    int8_t step_counter;

    // Events
    bool right_event;
    bool left_event;
    bool press_event;
    bool click_event;
    bool pressed;

} Encoder_HandleTypeDef;


// Initialization and processing
void Encoder_Init(Encoder_HandleTypeDef *encoder);
void Encoder_Tick(Encoder_HandleTypeDef *encoder);


// Rotation events
bool Encoder_isTurn(Encoder_HandleTypeDef *encoder);
bool Encoder_isRight(Encoder_HandleTypeDef *encoder);
bool Encoder_isLeft(Encoder_HandleTypeDef *encoder);


// Button events
bool Encoder_isPress(Encoder_HandleTypeDef *encoder);
bool Encoder_isClick(Encoder_HandleTypeDef *encoder);
bool Encoder_isHold(Encoder_HandleTypeDef *encoder);


#endif
