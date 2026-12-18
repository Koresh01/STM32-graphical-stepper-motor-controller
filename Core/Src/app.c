
#include "main.h"
#include "app.h"
#include "st7789.h"
#include "Encoder.h"

#include <stdio.h>
#include <stdint.h>
#include <math.h>

/* External peripherals */
extern SPI_HandleTypeDef hspi1;


/* ================================================
   DISPLAY
   ================================================ */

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

    .buff_size_px = 240 * 32
};


/* ================================================
   ENCODER
   ================================================ */

static Encoder_HandleTypeDef encoder1 =
{
    .clk_port = CLK_GPIO_Port,
    .clk_pin = CLK_Pin,

    .dt_port = DT_GPIO_Port,
    .dt_pin = DT_Pin,

    .sw_port = SW_GPIO_Port,
    .sw_pin = SW_Pin,

    .debounce_ms = 0
};


/* ================================================
   TACHOMETER SETTINGS
   ================================================ */

#define RPM_MIN             0
#define RPM_MAX             8000

#define RPM_STEP_NORMAL     500
#define RPM_STEP_FINE       100

/* Gauge position */

#define GAUGE_CENTER_X      120
#define GAUGE_CENTER_Y      128

/* Gauge dimensions */

#define GAUGE_RADIUS        85
#define NEEDLE_RADIUS       65

/* Gauge angles */

#define GAUGE_START_ANGLE   135.0f
#define GAUGE_SWEEP_ANGLE   270.0f

#define PI                  3.14159265f


/* ================================================
   APPLICATION VARIABLES
   ================================================ */

static int32_t rpm = 0;

static char rpm_string[20];
static char draw_string[24];

/* Display update flag */

static uint8_t display_update_required = 1;

/* Last completed display rendering time */

static uint32_t draw_time_ms = 0;


/* ================================================
   ANGLE CALCULATION
   ================================================ */

static float Gauge_GetAngle(int32_t value)
{
    float ratio =
        (float)(value - RPM_MIN) /
        (float)(RPM_MAX - RPM_MIN);

    return GAUGE_START_ANGLE +
           ratio * GAUGE_SWEEP_ANGLE;
}


/* ================================================
   CIRCLE POINT CALCULATION
   ================================================ */

static void Gauge_GetPoint(
    float angle,
    uint16_t radius,
    uint16_t *x,
    uint16_t *y
)
{
    float rad = angle * PI / 180.0f;

    float px =
        GAUGE_CENTER_X + radius * cosf(rad);

    float py =
        GAUGE_CENTER_Y + radius * sinf(rad);

    *x = (uint16_t)px;
    *y = (uint16_t)py;
}


/* ================================================
   DRAW SCALE
   ================================================ */

static void Gauge_DrawScale(void)
{
    uint16_t x1, y1;
    uint16_t x2, y2;

    for (int i = 0; i <= 40; i++)
    {
        float angle =
            GAUGE_START_ANGLE +
            (GAUGE_SWEEP_ANGLE / 40.0f) * i;

        uint16_t inner_radius =
            (i % 5 == 0) ? 68 : 76;

        uint16_t outer_radius = 85;

        Gauge_GetPoint(
            angle,
            inner_radius,
            &x1,
            &y1
        );

        Gauge_GetPoint(
            angle,
            outer_radius,
            &x2,
            &y2
        );

        /* Red zone: 6000 - 8000 RPM */

        uint16_t color =
            (i >= 30) ? RED : WHITE;

        uint16_t thickness =
            (i % 5 == 0) ? 3 : 1;

        ST7789_DrawThickLine(
            &display1,
            x1,
            y1,
            x2,
            y2,
            color,
            thickness
        );
    }
}


/* ================================================
   DRAW SCALE NUMBERS
   ================================================ */

static void Gauge_DrawNumbers(void)
{
    uint16_t x, y;

    for (int i = 0; i <= 4; i++)
    {
        int32_t number = i * 2;

        float angle =
            GAUGE_START_ANGLE +
            (GAUGE_SWEEP_ANGLE / 4.0f) * i;

        Gauge_GetPoint(
            angle,
            57,
            &x,
            &y
        );

        char number_string[5];

        snprintf(
            number_string,
            sizeof(number_string),
            "%ld",
            (long)number
        );

        ST7789_DrawString(
            &display1,
            x - 4,
            y - 4,
            number_string,
            (i == 4) ? RED : WHITE,
            2
        );
    }
}


/* ================================================
   DRAW NEEDLE
   ================================================ */

static void Gauge_DrawNeedle(void)
{
    uint16_t x, y;

    float angle = Gauge_GetAngle(rpm);

    Gauge_GetPoint(
        angle,
        NEEDLE_RADIUS,
        &x,
        &y
    );

    /* Needle shadow */

    ST7789_DrawThickLine(
        &display1,
        GAUGE_CENTER_X + 1,
        GAUGE_CENTER_Y + 1,
        x + 1,
        y + 1,
        DARK_GRAY,
        5
    );

    /* Main needle */

    ST7789_DrawThickLine(
        &display1,
        GAUGE_CENTER_X,
        GAUGE_CENTER_Y,
        x,
        y,
        RED,
        3
    );

    /* Center hub */

    ST7789_FillCircle(
        &display1,
        GAUGE_CENTER_X,
        GAUGE_CENTER_Y,
        8,
        SILVER
    );

    ST7789_FillCircle(
        &display1,
        GAUGE_CENTER_X,
        GAUGE_CENTER_Y,
        4,
        DARK_GRAY
    );
}


/* ================================================
   RENDER TACHOMETER
   ================================================ */

static void App_Render(void)
{

    /* --------------------------------------------
       Drawing time (last completed frame)
       -------------------------------------------- */

    snprintf(
        draw_string,
        sizeof(draw_string),
        "%lu ms",
        (unsigned long)draw_time_ms
    );

    ST7789_DrawString(
        &display1,
        5,
        5,
        draw_string,
        CYAN,
        3
    );

    /* --------------------------------------------
       Outer bezel
       -------------------------------------------- */

    ST7789_DrawCircle(
        &display1,
        GAUGE_CENTER_X,
        GAUGE_CENTER_Y,
        90,
        DARK_GRAY
    );

    /* --------------------------------------------
       Scale
       -------------------------------------------- */

    Gauge_DrawScale();

    /* --------------------------------------------
       Scale numbers
       -------------------------------------------- */

    Gauge_DrawNumbers();

    /* --------------------------------------------
       Needle
       -------------------------------------------- */

    Gauge_DrawNeedle();

    /* --------------------------------------------
       Digital RPM
       -------------------------------------------- */

    snprintf(
        rpm_string,
        sizeof(rpm_string),
        "%ld",
        (long)rpm
    );

    ST7789_DrawString(
        &display1,
        91,
        153,
        rpm_string,
        GOLD,
        3
    );

    /* --------------------------------------------
       Units
       -------------------------------------------- */

    ST7789_DrawString(
        &display1,
        102,
        180,
        "RPM",
        CYAN,
        1
    );

    /* --------------------------------------------
       Bottom label
       -------------------------------------------- */

    ST7789_DrawString(
        &display1,
        91,
        207,
        "x1000",
        LIGHT_GRAY,
        1
    );
}


/* ================================================
   INITIALIZATION
   ================================================ */

void App_Init(void)
{
    /* Initialize display */

    ST7789_Init(&display1);

    /* Initialize encoder */

    Encoder_Init(&encoder1);

    /* Initial values */

    rpm = 0;

    draw_time_ms = 0;

    display_update_required = 1;

    /* LED OFF (active-low) */

    HAL_GPIO_WritePin(
        LED_GPIO_Port,
        LED_Pin,
        GPIO_PIN_SET
    );

    /* Initial rendering */

    uint32_t start = HAL_GetTick();

    HAL_GPIO_WritePin(
        LED_GPIO_Port,
        LED_Pin,
        GPIO_PIN_RESET
    );

    ST7789_RefreshScreen(
        &display1,
        App_Render
    );

    HAL_GPIO_WritePin(
        LED_GPIO_Port,
        LED_Pin,
        GPIO_PIN_SET
    );

    draw_time_ms = HAL_GetTick() - start;

    display_update_required = 0;
}


/* ================================================
   APPLICATION UPDATE
   ================================================ */

void App_Update(void)
{
    /* --------------------------------------------
       Encoder update
       -------------------------------------------- */

    Encoder_Update(&encoder1);

    /* --------------------------------------------
       Determine rotation step

       SW released = 500 RPM
       SW pressed  = 100 RPM
       -------------------------------------------- */

    int32_t current_step =
        (encoder1.stable_sw == GPIO_PIN_RESET)
        ? RPM_STEP_FINE
        : RPM_STEP_NORMAL;


    /* --------------------------------------------
       Rotate RIGHT
       -------------------------------------------- */

    if (Encoder_isRight(&encoder1))
    {
        rpm += current_step;

        if (rpm > RPM_MAX)
        {
            rpm = RPM_MAX;
        }

        display_update_required = 1;
    }


    /* --------------------------------------------
       Rotate LEFT
       -------------------------------------------- */

    if (Encoder_isLeft(&encoder1))
    {
        rpm -= current_step;

        if (rpm < RPM_MIN)
        {
            rpm = RPM_MIN;
        }

        display_update_required = 1;
    }


    /* --------------------------------------------
       Display update
       -------------------------------------------- */

    if (display_update_required)
    {
        /* Start measuring */

        uint32_t start = HAL_GetTick();

        /* LED ON: rendering */

        HAL_GPIO_WritePin(
            LED_GPIO_Port,
            LED_Pin,
            GPIO_PIN_RESET
        );

        /* Render and transmit */

        ST7789_RefreshScreen(
            &display1,
            App_Render
        );

        /* LED OFF: rendering finished */

        HAL_GPIO_WritePin(
            LED_GPIO_Port,
            LED_Pin,
            GPIO_PIN_SET
        );

        /* Save rendering time */

        draw_time_ms = HAL_GetTick() - start;

        /* Clear update flag */

        display_update_required = 0;
    }
}
