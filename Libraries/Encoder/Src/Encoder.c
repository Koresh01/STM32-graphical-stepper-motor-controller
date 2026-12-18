
#include "Encoder.h"

bool Encoder_isRight(Encoder_HandleTypeDef *encoder)
{
    bool clk = HAL_GPIO_ReadPin(
        encoder->clk_port,
        encoder->clk_pin
    ) == GPIO_PIN_RESET;

    bool dt = HAL_GPIO_ReadPin(
        encoder->dt_port,
        encoder->dt_pin
    ) == GPIO_PIN_RESET;

    return clk && !dt;
}


bool Encoder_isLeft(Encoder_HandleTypeDef *encoder)
{
    bool clk = HAL_GPIO_ReadPin(
        encoder->clk_port,
        encoder->clk_pin
    ) == GPIO_PIN_RESET;

    bool dt = HAL_GPIO_ReadPin(
        encoder->dt_port,
        encoder->dt_pin
    ) == GPIO_PIN_RESET;

    return !clk && dt;
}
