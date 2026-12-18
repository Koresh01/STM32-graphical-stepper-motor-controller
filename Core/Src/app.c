
#include "main.h"
#include "app.h"
#include "st7789.h"
#include "Encoder.h"

#include <stdio.h>
#include <stdint.h>

extern SPI_HandleTypeDef hspi1;


// --------------------------------------------------
// Display
// --------------------------------------------------

static ST7789_HandleTypeDef display1 =
{
    .spi = &hspi1,

    .cs_port = CS_GPIO_Port,
    .cs_pin = CS_Pin,

    .dc_port = DC_GPIO_Port,
    .dc_pin = DC_Pin,

    .res_port = RES_GPIO_Port,
    .res_pin = RES_Pin,

    .width = 240,
    .height = 240,

    .buff_size_px = 240 * 16
};


// --------------------------------------------------
// Encoder
// --------------------------------------------------

static Encoder_HandleTypeDef encoder1 =
{
    .clk_port = CLK_GPIO_Port,
    .clk_pin = CLK_Pin,

    .dt_port = DT_GPIO_Port,
    .dt_pin = DT_Pin,

    .sw_port = SW_GPIO_Port,
    .sw_pin = SW_Pin,

    .debounce_ms = 5
};


// --------------------------------------------------
// Application data
// --------------------------------------------------

static int32_t value = 0;


// --------------------------------------------------
// Render
// --------------------------------------------------

static void App_Render(void)
{
    char text[32];

    snprintf(text, sizeof(text), "%ld", (long)value);

    ST7789_DrawString(
        &display1,
        70,
        100,
        text,
        GOLD,
        4
    );
}


// --------------------------------------------------
// Initialization
// --------------------------------------------------

void App_Init(void)
{
    ST7789_Init(&display1);

    Encoder_Init(&encoder1);
}


// --------------------------------------------------
// Update
// --------------------------------------------------

void App_Update(void)
{
    // Poll encoder
    Encoder_Tick(&encoder1);


    // Rotate right
    if (Encoder_isRight(&encoder1))
    {
        value++;
    }


    // Rotate left
    if (Encoder_isLeft(&encoder1))
    {
        value--;
    }


    // Encoder button click
    if (Encoder_isClick(&encoder1))
    {
        value = 0;
    }


    // Refresh display
    ST7789_RefreshScreen(&display1, App_Render);
}


// --------------------------------------------------
// SPI DMA callback
// --------------------------------------------------

void HAL_SPI_TxCpltCallback(SPI_HandleTypeDef *hspi)
{
    if (hspi == &hspi1)
    {
        ST7789_TxCompleteCallback(&display1);
    }
}
