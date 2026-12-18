
#include "main.h"
#include "app.h"

#include "st7789.h"

#include <stdio.h>
#include <stdint.h>

/* External peripherals */

extern SPI_HandleTypeDef hspi1;


/* Display */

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


/* FPS */

static uint32_t fps = 0;
static uint32_t frame_counter = 0;
static uint32_t fps_timer = 0;

static char fps_string[16];


/* Animation */

static uint8_t spinner_phase = 0;
static uint32_t spinner_timer = 0;

#define SPINNER_INTERVAL_MS 80


/* Spinner coordinates */

static const uint16_t spinner_x[8] =
{
    115, 150, 165, 150,
    115,  80,  65,  80
};

static const uint16_t spinner_y[8] =
{
     65,  80, 115, 150,
    165, 150, 115,  80
};


/* Render */

static void App_Render(void)
{
    /* FPS counter */

    ST7789_DrawString(
        &display1,
        5, 5,
        fps_string,
        GOLD,
        2
    );


    /* Rotating spinner */

    for (uint8_t i = 0; i < 8; i++)
    {
        uint8_t distance = (i + 8 - spinner_phase) % 8;

        uint16_t color;

        if (distance == 0)
            color = GOLD;
        else if (distance == 1)
            color = WHITE;
        else if (distance == 2)
            color = CYAN;
        else
            color = GREEN;

        ST7789_DrawString(
            &display1,
            spinner_x[i],
            spinner_y[i],
            "o",
            color,
            3
        );
    }
}


/* Initialization */

void App_Init(void)
{
    ST7789_Init(&display1);

    fps = 0;
    frame_counter = 0;

    fps_timer = HAL_GetTick();
    spinner_timer = HAL_GetTick();

    spinner_phase = 0;

    snprintf(fps_string, sizeof(fps_string), "FPS: 0");
}


/* Application update */

void App_Update(void)
{
    uint32_t now = HAL_GetTick();


    /* FPS calculation */

    frame_counter++;

    if (now - fps_timer >= 1000)
    {
        fps = frame_counter;

        frame_counter = 0;
        fps_timer = now;

        snprintf(
            fps_string,
            sizeof(fps_string),
            "FPS: %lu",
            (unsigned long)fps
        );
    }


    /* Spinner animation */

    if (now - spinner_timer >= SPINNER_INTERVAL_MS)
    {
        spinner_timer = now;

        spinner_phase++;

        if (spinner_phase >= 8)
            spinner_phase = 0;
    }


    /* Refresh display */

    ST7789_RefreshScreen(&display1, App_Render);
}
