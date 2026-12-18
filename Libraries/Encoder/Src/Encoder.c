
#include "Encoder.h"

static uint8_t Encoder_ReadAB(Encoder_HandleTypeDef *encoder)
{
    uint8_t clk =
        HAL_GPIO_ReadPin(encoder->clk_port, encoder->clk_pin);

    uint8_t dt =
        HAL_GPIO_ReadPin(encoder->dt_port, encoder->dt_pin);

    return (clk << 1) | dt;
}

void Encoder_Init(Encoder_HandleTypeDef *encoder)
{
    if (encoder == NULL)
        return;

    uint32_t now = HAL_GetTick();

    encoder->stable_ab = Encoder_ReadAB(encoder);
    encoder->candidate_ab = encoder->stable_ab;
    encoder->ab_timer = now;

    encoder->step_accumulator = 0;

    encoder->stable_sw =
        HAL_GPIO_ReadPin(encoder->sw_port, encoder->sw_pin);

    encoder->candidate_sw = encoder->stable_sw;
    encoder->sw_timer = now;

    encoder->right_event = false;
    encoder->left_event = false;
    encoder->press_event = false;
}

void Encoder_Update(Encoder_HandleTypeDef *encoder)
{
    if (encoder == NULL)
        return;

    uint32_t now = HAL_GetTick();

    // -----------------------------
    // Обработка CLK и DT
    // -----------------------------

    uint8_t ab = Encoder_ReadAB(encoder);

    if (ab != encoder->candidate_ab)
    {
        encoder->candidate_ab = ab;
        encoder->ab_timer = now;
    }

    if ((uint32_t)(now - encoder->ab_timer) >= encoder->debounce_ms)
    {
        if (encoder->stable_ab != encoder->candidate_ab)
        {
            static const int8_t transition_table[16] =
            {
                 0, -1,  1,  0,
                 1,  0,  0, -1,
                -1,  0,  0,  1,
                 0,  1, -1,  0
            };

            uint8_t previous = encoder->stable_ab;
            uint8_t current = encoder->candidate_ab;

            uint8_t index = (previous << 2) | current;

            encoder->step_accumulator += transition_table[index];

            encoder->stable_ab = current;

            if (encoder->step_accumulator >= 4)
            {
                encoder->right_event = true;
                encoder->step_accumulator = 0;
            }
            else if (encoder->step_accumulator <= -4)
            {
                encoder->left_event = true;
                encoder->step_accumulator = 0;
            }
        }
    }

    // -----------------------------
    // Обработка кнопки SW
    // -----------------------------

    GPIO_PinState sw =
        HAL_GPIO_ReadPin(encoder->sw_port, encoder->sw_pin);

    if (sw != encoder->candidate_sw)
    {
        encoder->candidate_sw = sw;
        encoder->sw_timer = now;
    }

    if ((uint32_t)(now - encoder->sw_timer) >= encoder->debounce_ms)
    {
        if (encoder->stable_sw != encoder->candidate_sw)
        {
            encoder->stable_sw = encoder->candidate_sw;

            // Нажатие: переход HIGH -> LOW
            if (encoder->stable_sw == GPIO_PIN_RESET)
            {
                encoder->press_event = true;
            }
        }
    }
}

bool Encoder_isRight(Encoder_HandleTypeDef *encoder)
{
    if (encoder == NULL)
        return false;

    bool event = encoder->right_event;
    encoder->right_event = false;

    return event;
}

bool Encoder_isLeft(Encoder_HandleTypeDef *encoder)
{
    if (encoder == NULL)
        return false;

    bool event = encoder->left_event;
    encoder->left_event = false;

    return event;
}

bool Encoder_isPressed(Encoder_HandleTypeDef *encoder)
{
    if (encoder == NULL)
        return false;

    bool event = encoder->press_event;
    encoder->press_event = false;

    return event;
}
