
#include "Encoder.h"


// --------------------------------------------------
// Debounce filter
// --------------------------------------------------

static GPIO_PinState Encoder_FilterPin(
    GPIO_PinState raw,
    GPIO_PinState *candidate,
    GPIO_PinState *stable,
    uint32_t *change_time,
    uint32_t debounce_ms
)
{
    uint32_t now = HAL_GetTick();

    if (raw != *candidate)
    {
        *candidate = raw;
        *change_time = now;
    }

    if ((*candidate != *stable) &&
        ((now - *change_time) >= debounce_ms))
    {
        *stable = *candidate;
    }

    return *stable;
}


// --------------------------------------------------
// Read encoder state
// --------------------------------------------------

static uint8_t Encoder_ReadAB(Encoder_HandleTypeDef *encoder)
{
    uint8_t clk = (encoder->stable_clk == GPIO_PIN_SET) ? 1 : 0;
    uint8_t dt  = (encoder->stable_dt == GPIO_PIN_SET) ? 1 : 0;

    return (clk << 1) | dt;
}


// --------------------------------------------------
// Initialization
// --------------------------------------------------

void Encoder_Init(Encoder_HandleTypeDef *encoder)
{
    if (encoder == NULL)
        return;

    encoder->stable_clk = HAL_GPIO_ReadPin(
        encoder->clk_port, encoder->clk_pin);

    encoder->stable_dt = HAL_GPIO_ReadPin(
        encoder->dt_port, encoder->dt_pin);

    encoder->stable_sw = HAL_GPIO_ReadPin(
        encoder->sw_port, encoder->sw_pin);

    encoder->candidate_clk = encoder->stable_clk;
    encoder->candidate_dt  = encoder->stable_dt;
    encoder->candidate_sw  = encoder->stable_sw;

    uint32_t now = HAL_GetTick();

    encoder->clk_change_time = now;
    encoder->dt_change_time  = now;
    encoder->sw_change_time  = now;

    encoder->prev_ab = Encoder_ReadAB(encoder);
    encoder->step_counter = 0;

    encoder->right_event = false;
    encoder->left_event  = false;
    encoder->press_event = false;
    encoder->click_event = false;
    encoder->pressed = (encoder->stable_sw == GPIO_PIN_RESET);
}


// --------------------------------------------------
// Encoder processing
// --------------------------------------------------

void Encoder_Tick(Encoder_HandleTypeDef *encoder)
{
    if (encoder == NULL)
        return;

    // Update filtered GPIO states
    Encoder_FilterPin(
        HAL_GPIO_ReadPin(encoder->clk_port, encoder->clk_pin),
        &encoder->candidate_clk,
        &encoder->stable_clk,
        &encoder->clk_change_time,
        encoder->debounce_ms
    );

    Encoder_FilterPin(
        HAL_GPIO_ReadPin(encoder->dt_port, encoder->dt_pin),
        &encoder->candidate_dt,
        &encoder->stable_dt,
        &encoder->dt_change_time,
        encoder->debounce_ms
    );

    Encoder_FilterPin(
        HAL_GPIO_ReadPin(encoder->sw_port, encoder->sw_pin),
        &encoder->candidate_sw,
        &encoder->stable_sw,
        &encoder->sw_change_time,
        encoder->debounce_ms
    );


    // ----------------------------------------------
    // Rotation detection
    // ----------------------------------------------

    uint8_t current_ab = Encoder_ReadAB(encoder);

    if (current_ab != encoder->prev_ab)
    {
    	static const int8_t transitions[16] =
    	{
    	     0, -1,  1,  0,
    	     1,  0,  0, -1,
    	    -1,  0,  0,  1,
    	     0,  1, -1,  0
    	};

        uint8_t index = (encoder->prev_ab << 2) | current_ab;

        int8_t direction = transitions[index];

        if (direction == 0)
        {
            // Invalid transition: discard incomplete step
            encoder->step_counter = 0;
        }
        else
        {
            encoder->step_counter += direction;

            if (encoder->step_counter >= 4)
            {
                encoder->right_event = true;
                encoder->step_counter = 0;
            }
            else if (encoder->step_counter <= -4)
            {
                encoder->left_event = true;
                encoder->step_counter = 0;
            }
        }

        encoder->prev_ab = current_ab;
    }


    // ----------------------------------------------
    // Button processing
    // ----------------------------------------------

    bool now_pressed = (encoder->stable_sw == GPIO_PIN_RESET);

    if (now_pressed && !encoder->pressed)
    {
        encoder->press_event = true;
    }

    if (!now_pressed && encoder->pressed)
    {
        encoder->click_event = true;
    }

    encoder->pressed = now_pressed;
}


// --------------------------------------------------
// Rotation events
// --------------------------------------------------

bool Encoder_isTurn(Encoder_HandleTypeDef *encoder)
{
    if (encoder == NULL)
        return false;

    if (encoder->right_event || encoder->left_event)
    {
        encoder->right_event = false;
        encoder->left_event = false;
        return true;
    }

    return false;
}


bool Encoder_isRight(Encoder_HandleTypeDef *encoder)
{
    if (encoder == NULL)
        return false;

    if (encoder->right_event)
    {
        encoder->right_event = false;
        return true;
    }

    return false;
}


bool Encoder_isLeft(Encoder_HandleTypeDef *encoder)
{
    if (encoder == NULL)
        return false;

    if (encoder->left_event)
    {
        encoder->left_event = false;
        return true;
    }

    return false;
}


// --------------------------------------------------
// Button events
// --------------------------------------------------

bool Encoder_isPress(Encoder_HandleTypeDef *encoder)
{
    if (encoder == NULL)
        return false;

    if (encoder->press_event)
    {
        encoder->press_event = false;
        return true;
    }

    return false;
}


bool Encoder_isClick(Encoder_HandleTypeDef *encoder)
{
    if (encoder == NULL)
        return false;

    if (encoder->click_event)
    {
        encoder->click_event = false;
        return true;
    }

    return false;
}


bool Encoder_isHold(Encoder_HandleTypeDef *encoder)
{
    if (encoder == NULL)
        return false;

    return encoder->pressed;
}
