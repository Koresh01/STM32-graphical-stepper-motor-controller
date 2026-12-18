
#ifndef ST7789_H
#define ST7789_H

#include "stm32f1xx_hal.h"
#include "fonts.h"
#include <stdint.h>

typedef struct
{
    SPI_HandleTypeDef *spi;

    GPIO_TypeDef *cs_port;
    uint16_t cs_pin;

    GPIO_TypeDef *dc_port;
    uint16_t dc_pin;

    GPIO_TypeDef *res_port;
    uint16_t res_pin;

    uint16_t width;
    uint16_t height;

    uint16_t *buffer;
    uint16_t buff_size_px;
    uint16_t buffer_y;		// координата верхней строки текущей полосы.
    uint16_t buffer_height;	// фактическая высота текущей полосы.

    // DMA
    volatile uint8_t dma_busy;
    uint8_t refresh_active;

    uint16_t refresh_y;
    uint16_t current_rows;

} ST7789_HandleTypeDef;

typedef void (*ST7789_RenderCallback)();

// Цвета RGB565
#define BLACK           0x0000
#define WHITE           0xFFFF

#define RED             0xF800
#define GREEN           0x07E0
#define BLUE            0x001F

#define YELLOW          0xFFE0
#define CYAN            0x07FF
#define MAGENTA         0xF81F

#define ORANGE          0xFD20
#define PURPLE          0x801F
#define PINK            0xFE19

#define GRAY            0x8410
#define DARK_GRAY       0x4208
#define LIGHT_GRAY      0xC618
#define SILVER          0xC618

#define MAROON          0x8000
#define OLIVE           0x8400
#define LIME            0x07E0
#define TEAL            0x0410
#define NAVY            0x000F

#define DARK_RED        0x8800
#define DARK_GREEN      0x03E0
#define DARK_BLUE       0x0011
#define DARK_CYAN       0x03EF

#define GOLD            0xFEA0
#define BROWN           0xA145
#define VIOLET          0x915C
#define SKY_BLUE        0x867D
#define TURQUOISE       0x471A
#define CORAL           0xFBEA
#define CHOCOLATE       0xD343

// Команды ST7789
#define ST7789_SWRESET    0x01
#define ST7789_SLPOUT     0x11
#define ST7789_DISPON     0x29
#define ST7789_CASET      0x2A
#define ST7789_RASET      0x2B
#define ST7789_RAMWR      0x2C
#define ST7789_MADCTL     0x36
#define ST7789_COLMOD     0x3A
#define ST7789_INVON      0x21

void ST7789_Init(ST7789_HandleTypeDef *display);
void ST7789_RefreshScreen(ST7789_HandleTypeDef *display, ST7789_RenderCallback render);
void ST7789_SetBufferSize(ST7789_HandleTypeDef *display, uint16_t buffer_size_px);
void ST7789_FreeBuffer(ST7789_HandleTypeDef *display);

void ST7789_DrawPixel(ST7789_HandleTypeDef *display, uint16_t x, uint16_t y, uint16_t color);

void ST7789_DrawLine(ST7789_HandleTypeDef *display, uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color);
void ST7789_DrawThickLine(ST7789_HandleTypeDef *display, uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color, uint16_t thickness);

void ST7789_DrawRectangle(ST7789_HandleTypeDef *display, uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t color);
void ST7789_FillRectangle(ST7789_HandleTypeDef *display, uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t color);
void ST7789_FillScreen(ST7789_HandleTypeDef *display, uint16_t color);

void ST7789_DrawCircle(ST7789_HandleTypeDef *display, uint16_t x0, uint16_t y0, uint16_t radius, uint16_t color);
void ST7789_FillCircle(ST7789_HandleTypeDef *display, uint16_t x0, uint16_t y0, uint16_t radius, uint16_t color);

void ST7789_DrawRoundRectangle(ST7789_HandleTypeDef *display, uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t radius, uint16_t color);
void ST7789_FillRoundRectangle(ST7789_HandleTypeDef *display, uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t radius, uint16_t color);

void ST7789_DrawTriangle(ST7789_HandleTypeDef *display, uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color);
void ST7789_FillTriangle(ST7789_HandleTypeDef *display, uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color);


void ST7789_DrawString(ST7789_HandleTypeDef *display, uint16_t x, uint16_t y, const char *str, uint16_t color, uint8_t scale);

void ST7789_TxCompleteCallback(ST7789_HandleTypeDef *display);

#endif
