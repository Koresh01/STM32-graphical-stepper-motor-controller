
#include "st7789.h"
#include <stdlib.h>
#include <string.h>

static void ST7789_Select(ST7789_HandleTypeDef *display)
{
    HAL_GPIO_WritePin(display->cs_port, display->cs_pin, GPIO_PIN_RESET);
}

static void ST7789_Unselect(ST7789_HandleTypeDef *display)
{
    HAL_GPIO_WritePin(display->cs_port, display->cs_pin, GPIO_PIN_SET);
}

static void ST7789_DC_Command(ST7789_HandleTypeDef *display)
{
    HAL_GPIO_WritePin(display->dc_port, display->dc_pin, GPIO_PIN_RESET);
}

static void ST7789_DC_Data(ST7789_HandleTypeDef *display)
{
    HAL_GPIO_WritePin(display->dc_port, display->dc_pin, GPIO_PIN_SET);
}

static void ST7789_Reset(ST7789_HandleTypeDef *display)
{
    HAL_GPIO_WritePin(display->res_port, display->res_pin, GPIO_PIN_RESET);
    HAL_Delay(20);
    HAL_GPIO_WritePin(display->res_port, display->res_pin, GPIO_PIN_SET);
    HAL_Delay(120);
}

static void ST7789_WriteCommand(ST7789_HandleTypeDef *display, uint8_t command)
{
    ST7789_DC_Command(display);
    HAL_SPI_Transmit(display->spi, &command, 1, HAL_MAX_DELAY);
}

static void ST7789_WriteData(ST7789_HandleTypeDef *display, uint8_t *data, uint16_t size)
{
    if (size == 0) return;

    ST7789_DC_Data(display);
    HAL_SPI_Transmit(display->spi, data, size, HAL_MAX_DELAY);
}

static void ST7789_SetAddressWindow(ST7789_HandleTypeDef *display, uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    uint8_t data[4];

    ST7789_WriteCommand(display, ST7789_CASET);

    data[0] = x0 >> 8;
    data[1] = x0 & 0xFF;
    data[2] = x1 >> 8;
    data[3] = x1 & 0xFF;

    ST7789_WriteData(display, data, 4);

    ST7789_WriteCommand(display, ST7789_RASET);

    data[0] = y0 >> 8;
    data[1] = y0 & 0xFF;
    data[2] = y1 >> 8;
    data[3] = y1 & 0xFF;

    ST7789_WriteData(display, data, 4);

    ST7789_WriteCommand(display, ST7789_RAMWR);
}

static uint16_t ST7789_SwapColor(uint16_t color)
{
    return (color << 8) | (color >> 8);
}

static void ST7789_PutPixel(ST7789_HandleTypeDef *display, int32_t x, int32_t y, uint16_t color)
{
    if (display == NULL || display->buffer == NULL) return;

    if (x < 0 || x >= display->width) return;
    if (y < display->buffer_y || y >= display->buffer_y + display->buffer_height) return;

    uint32_t index = (uint32_t)(y - display->buffer_y) * display->width + x;

    display->buffer[index] = ST7789_SwapColor(color);
}

void ST7789_SetBufferSize(ST7789_HandleTypeDef *display, uint16_t buffer_size_px)
{
    if (display == NULL || display->width == 0 || buffer_size_px < display->width) return;

    if (display->buffer != NULL)
    {
        free(display->buffer);
        display->buffer = NULL;
    }

    display->buffer = malloc((size_t)buffer_size_px * sizeof(uint16_t));

    if (display->buffer != NULL)
        display->buff_size_px = buffer_size_px;
    else
        display->buff_size_px = 0;
}

void ST7789_FreeBuffer(ST7789_HandleTypeDef *display)
{
    if (display == NULL) return;

    free(display->buffer);
    display->buffer = NULL;
    display->buff_size_px = 0;
    display->buffer_height = 0;
}

void ST7789_Init(ST7789_HandleTypeDef *display)
{
    if (display == NULL || display->spi == NULL) return;

    if (display->buffer == NULL)
        ST7789_SetBufferSize(display, display->buff_size_px);

    ST7789_Unselect(display);
    ST7789_Reset(display);

    uint8_t data;

    ST7789_Select(display);

    ST7789_WriteCommand(display, ST7789_SWRESET);
    HAL_Delay(150);

    ST7789_WriteCommand(display, ST7789_SLPOUT);
    HAL_Delay(120);

    ST7789_WriteCommand(display, ST7789_COLMOD);

    data = 0x55;
    ST7789_WriteData(display, &data, 1);
    HAL_Delay(10);

    ST7789_WriteCommand(display, ST7789_MADCTL);

    data = 0x00;
    ST7789_WriteData(display, &data, 1);

    ST7789_WriteCommand(display, ST7789_INVON);
    HAL_Delay(10);

    ST7789_WriteCommand(display, 0x13);
    HAL_Delay(10);

    ST7789_WriteCommand(display, ST7789_DISPON);
    HAL_Delay(20);

    ST7789_Unselect(display);
}

void ST7789_RefreshScreen(ST7789_HandleTypeDef *display, ST7789_RenderCallback render)
{
    if (display == NULL || display->buffer == NULL || render == NULL)
        return;

    if (display->width == 0 || display->height == 0)
        return;


    // DMA занят — ничего не делаем.
    if (display->dma_busy)
        return;


    // Начинаем обновление нового кадра.
    if (!display->refresh_active)
    {
        display->refresh_active = 1;
        display->refresh_y = 0;
    }


    // Все полосы текущего кадра отправлены.
    if (display->refresh_y >= display->height)
    {
        display->refresh_active = 0;
        return;
    }


    uint16_t rows_per_buffer =
        display->buff_size_px / display->width;

    if (rows_per_buffer == 0)
        return;


    // Вычисляем количество строк текущей полосы.
    uint16_t rows = display->height - display->refresh_y;

    if (rows > rows_per_buffer)
        rows = rows_per_buffer;


    uint32_t pixels = (uint32_t)display->width * rows;


    // Настраиваем координаты буфера.
    display->buffer_y = display->refresh_y;
    display->buffer_height = rows;

    display->current_rows = rows;


    // Очищаем буфер.
    memset(
        display->buffer,
        0,
        pixels * sizeof(uint16_t)
    );


    // Рисуем содержимое текущей полосы.
    render(display);


    // Отправляем координаты окна дисплею.
    ST7789_Select(display);

    ST7789_SetAddressWindow(
        display,
        0,
        display->refresh_y,
        display->width - 1,
        display->refresh_y + rows - 1
    );

    ST7789_DC_Data(display);


    // Начинаем DMA-передачу.
    display->dma_busy = 1;

    HAL_StatusTypeDef status = HAL_SPI_Transmit_DMA(
        display->spi,
        (uint8_t *)display->buffer,
        (uint16_t)(pixels * sizeof(uint16_t))
    );


    // Если не удалось запустить DMA.
    if (status != HAL_OK)
    {
        display->dma_busy = 0;

        ST7789_Unselect(display);
    }
}

static void ST7789_FillRectClipped(ST7789_HandleTypeDef *display, int32_t x, int32_t y, int32_t width, int32_t height, uint16_t color)
{
    if (display == NULL || display->buffer == NULL) return;
    if (width <= 0 || height <= 0 || display->buffer_height == 0) return;

    int32_t x1 = x + width;
    int32_t y1 = y + height;

    int32_t buffer_y1 = display->buffer_y + display->buffer_height;

    if (x >= display->width || x1 <= 0) return;
    if (y >= buffer_y1 || y1 <= display->buffer_y) return;

    if (x < 0) x = 0;
    if (x1 > display->width) x1 = display->width;

    if (y < display->buffer_y) y = display->buffer_y;
    if (y1 > buffer_y1) y1 = buffer_y1;

    uint16_t swapped_color = ST7789_SwapColor(color);

    for (int32_t py = y; py < y1; py++)
    {
        uint32_t index = (uint32_t)(py - display->buffer_y) * display->width + x;

        for (int32_t px = x; px < x1; px++)
            display->buffer[index++] = swapped_color;
    }
}


void ST7789_DrawPixel(ST7789_HandleTypeDef *display, uint16_t x, uint16_t y, uint16_t color)
{
    ST7789_PutPixel(display, x, y, color);
}

void ST7789_DrawLine(ST7789_HandleTypeDef *display, uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color)
{
    int32_t dx = abs((int32_t)x1 - x0);
    int32_t dy = abs((int32_t)y1 - y0);

    int32_t sx = x0 < x1 ? 1 : -1;
    int32_t sy = y0 < y1 ? 1 : -1;

    int32_t err = dx - dy;

    int32_t x = x0;
    int32_t y = y0;

    while (1)
    {
        ST7789_PutPixel(display, x, y, color);

        if (x == x1 && y == y1)
            break;

        int32_t e2 = 2 * err;

        if (e2 > -dy)
        {
            err -= dy;
            x += sx;
        }

        if (e2 < dx)
        {
            err += dx;
            y += sy;
        }
    }
}


void ST7789_DrawThickLine(ST7789_HandleTypeDef *display, uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color, uint16_t thickness)
{
    if (display == NULL || thickness == 0) return;

    int32_t dx = abs((int32_t)x1 - x0);
    int32_t dy = abs((int32_t)y1 - y0);

    int32_t sx = x0 < x1 ? 1 : -1;
    int32_t sy = y0 < y1 ? 1 : -1;

    int32_t err = dx - dy;

    int32_t x = x0;
    int32_t y = y0;

    int32_t offset = -(int32_t)(thickness / 2);

    while (1)
    {
        ST7789_FillRectClipped(display, x + offset, y + offset, thickness, thickness, color);

        if (x == x1 && y == y1)
            break;

        int32_t e2 = 2 * err;

        if (e2 > -dy)
        {
            err -= dy;
            x += sx;
        }

        if (e2 < dx)
        {
            err += dx;
            y += sy;
        }
    }
}


void ST7789_FillRectangle(ST7789_HandleTypeDef *display, uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t color)
{
    ST7789_FillRectClipped(display, x, y, width, height, color);
}

void ST7789_FillScreen(ST7789_HandleTypeDef *display, uint16_t color)
{
    if (display == NULL) return;

    ST7789_FillRectangle(display, 0, display->buffer_y, display->width, display->buffer_height, color);
}


void ST7789_DrawRectangle(ST7789_HandleTypeDef *display, uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t color)
{
    if (width == 0 || height == 0) return;

    ST7789_FillRectClipped(display, x, y, width, 1, color);
    ST7789_FillRectClipped(display, x, (int32_t)y + height - 1, width, 1, color);

    ST7789_FillRectClipped(display, x, y, 1, height, color);
    ST7789_FillRectClipped(display, (int32_t)x + width - 1, y, 1, height, color);
}

void ST7789_DrawCircle(ST7789_HandleTypeDef *display, uint16_t x0, uint16_t y0, uint16_t radius, uint16_t color)
{
    int32_t x = radius;
    int32_t y = 0;
    int32_t err = 1 - x;

    while (x >= y)
    {
        ST7789_PutPixel(display, (int32_t)x0 + x, (int32_t)y0 + y, color);
        ST7789_PutPixel(display, (int32_t)x0 + y, (int32_t)y0 + x, color);
        ST7789_PutPixel(display, (int32_t)x0 - y, (int32_t)y0 + x, color);
        ST7789_PutPixel(display, (int32_t)x0 - x, (int32_t)y0 + y, color);

        ST7789_PutPixel(display, (int32_t)x0 - x, (int32_t)y0 - y, color);
        ST7789_PutPixel(display, (int32_t)x0 - y, (int32_t)y0 - x, color);
        ST7789_PutPixel(display, (int32_t)x0 + y, (int32_t)y0 - x, color);
        ST7789_PutPixel(display, (int32_t)x0 + x, (int32_t)y0 - y, color);

        y++;

        if (err < 0)
            err += 2 * y + 1;
        else
        {
            x--;
            err += 2 * (y - x + 1);
        }
    }
}


void ST7789_FillCircle(ST7789_HandleTypeDef *display, uint16_t x0, uint16_t y0, uint16_t radius, uint16_t color)
{
    if (display == NULL) return;

    int32_t x = radius;
    int32_t y = 0;
    int32_t err = 1 - x;

    while (x >= y)
    {
        ST7789_FillRectClipped(display, (int32_t)x0 - x, (int32_t)y0 + y, 2 * x + 1, 1, color);
        ST7789_FillRectClipped(display, (int32_t)x0 - x, (int32_t)y0 - y, 2 * x + 1, 1, color);

        ST7789_FillRectClipped(display, (int32_t)x0 - y, (int32_t)y0 + x, 2 * y + 1, 1, color);
        ST7789_FillRectClipped(display, (int32_t)x0 - y, (int32_t)y0 - x, 2 * y + 1, 1, color);

        y++;

        if (err < 0)
            err += 2 * y + 1;
        else
        {
            x--;
            err += 2 * (y - x + 1);
        }
    }
}


static uint8_t ST7789_IsInsideRoundRect(int32_t px, int32_t py, int32_t x, int32_t y, int32_t width, int32_t height, int32_t radius)
{
    int32_t cx = px;
    int32_t cy = py;

    int32_t x_min = x + radius;
    int32_t x_max = x + width - radius - 1;

    int32_t y_min = y + radius;
    int32_t y_max = y + height - radius - 1;

    if (radius == 0)
        return px >= x && px < x + width && py >= y && py < y + height;

    if (cx < x_min) cx = x_min;
    if (cx > x_max) cx = x_max;

    if (cy < y_min) cy = y_min;
    if (cy > y_max) cy = y_max;

    int32_t dx = px - cx;
    int32_t dy = py - cy;

    return ((int64_t)dx * dx + (int64_t)dy * dy <= (int64_t)radius * radius);
}


void ST7789_FillRoundRectangle(ST7789_HandleTypeDef *display, uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t radius, uint16_t color)
{
    if (display == NULL || width == 0 || height == 0) return;

    int32_t max_radius = ((width < height ? width : height) - 1) / 2;

    if (radius > max_radius)
        radius = max_radius;

    if (radius == 0)
    {
        ST7789_FillRectangle(display, x, y, width, height, color);
        return;
    }

    int32_t x0 = x;
    int32_t y0 = y;
    int32_t x1 = x0 + width;
    int32_t y1 = y0 + height;

    int32_t start_y = y0 > display->buffer_y ? y0 : display->buffer_y;
    int32_t end_y = y1 < (int32_t)display->buffer_y + display->buffer_height ? y1 : (int32_t)display->buffer_y + display->buffer_height;

    if (start_y < 0) start_y = 0;
    if (end_y > display->height) end_y = display->height;

    for (int32_t py = start_y; py < end_y; py++)
    {
        int32_t start_x = x0;
        int32_t end_x = x1;

        if (start_x < 0) start_x = 0;
        if (end_x > display->width) end_x = display->width;

        for (int32_t px = start_x; px < end_x; px++)
        {
            if (ST7789_IsInsideRoundRect(px, py, x0, y0, width, height, radius))
                ST7789_PutPixel(display, px, py, color);
        }
    }
}


void ST7789_DrawRoundRectangle(ST7789_HandleTypeDef *display, uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t radius, uint16_t color)
{
    if (display == NULL || width == 0 || height == 0) return;

    int32_t max_radius = (width < height ? width : height) / 2;

    if (radius > max_radius)
        radius = max_radius;

    if (radius == 0)
    {
        ST7789_DrawRectangle(display, x, y, width, height, color);
        return;
    }

    if (width <= 2 || height <= 2)
    {
        ST7789_FillRoundRectangle(display, x, y, width, height, radius, color);
        return;
    }

    int32_t x0 = x;
    int32_t y0 = y;
    int32_t x1 = x0 + width;
    int32_t y1 = y0 + height;

    int32_t start_y = y0 > display->buffer_y ? y0 : display->buffer_y;
    int32_t end_y = y1 < (int32_t)display->buffer_y + display->buffer_height ? y1 : (int32_t)display->buffer_y + display->buffer_height;

    if (start_y < 0) start_y = 0;
    if (end_y > display->height) end_y = display->height;

    for (int32_t py = start_y; py < end_y; py++)
    {
        int32_t start_x = x0;
        int32_t end_x = x1;

        if (start_x < 0) start_x = 0;
        if (end_x > display->width) end_x = display->width;

        for (int32_t px = start_x; px < end_x; px++)
        {
            if (!ST7789_IsInsideRoundRect(px, py, x0, y0, width, height, radius))
                continue;

            if (!ST7789_IsInsideRoundRect(px, py, x0 + 1, y0 + 1, width - 2, height - 2, radius > 0 ? radius - 1 : 0))
                ST7789_PutPixel(display, px, py, color);
        }
    }
}

void ST7789_DrawTriangle(ST7789_HandleTypeDef *display, uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color)
{
    ST7789_DrawLine(display, x0, y0, x1, y1, color);
    ST7789_DrawLine(display, x1, y1, x2, y2, color);
    ST7789_DrawLine(display, x2, y2, x0, y0, color);
}


static int64_t ST7789_EdgeFunction(int32_t ax, int32_t ay, int32_t bx, int32_t by, int32_t px, int32_t py)
{
    return (int64_t)(px - ax) * (by - ay) - (int64_t)(py - ay) * (bx - ax);
}


void ST7789_FillTriangle(ST7789_HandleTypeDef *display, uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color)
{
    if (display == NULL || display->buffer == NULL || display->buffer_height == 0) return;

    int32_t min_x = x0;
    int32_t max_x = x0;
    int32_t min_y = y0;
    int32_t max_y = y0;

    if (x1 < min_x) min_x = x1;
    if (x2 < min_x) min_x = x2;

    if (x1 > max_x) max_x = x1;
    if (x2 > max_x) max_x = x2;

    if (y1 < min_y) min_y = y1;
    if (y2 < min_y) min_y = y2;

    if (y1 > max_y) max_y = y1;
    if (y2 > max_y) max_y = y2;

    if (min_x >= display->width || max_x < 0) return;
    if (min_y >= (int32_t)display->buffer_y + display->buffer_height || max_y < display->buffer_y) return;

    if (min_x < 0) min_x = 0;
    if (max_x >= display->width) max_x = display->width - 1;

    if (min_y < display->buffer_y) min_y = display->buffer_y;
    if (max_y >= (int32_t)display->buffer_y + display->buffer_height)
        max_y = (int32_t)display->buffer_y + display->buffer_height - 1;

    int64_t area = ST7789_EdgeFunction(x0, y0, x1, y1, x2, y2);

    if (area == 0) return;

    for (int32_t py = min_y; py <= max_y; py++)
    {
        for (int32_t px = min_x; px <= max_x; px++)
        {
            int64_t w0 = ST7789_EdgeFunction(x1, y1, x2, y2, px, py);
            int64_t w1 = ST7789_EdgeFunction(x2, y2, x0, y0, px, py);
            int64_t w2 = ST7789_EdgeFunction(x0, y0, x1, y1, px, py);

            if (area > 0)
            {
                if (w0 >= 0 && w1 >= 0 && w2 >= 0)
                    ST7789_PutPixel(display, px, py, color);
            }
            else
            {
                if (w0 <= 0 && w1 <= 0 && w2 <= 0)
                    ST7789_PutPixel(display, px, py, color);
            }
        }
    }
}


static int16_t ST7789_GetCharIndex(uint16_t code)
{
    // ASCII: пробел ... ~
    if (code >= 32 && code <= 126)
        return code - 32;

    // Заглавная кириллица: А ... Е
    if (code >= 0x0410 && code <= 0x0415)
        return FONT_ASCII_COUNT + (code - 0x0410);

    // Ё
    if (code == 0x0401)
        return FONT_ASCII_COUNT + 6;

    // Ж ... Я
    if (code >= 0x0416 && code <= 0x042F)
        return FONT_ASCII_COUNT + 7 + (code - 0x0416);

    // Строчная кириллица: а ... е
    if (code >= 0x0430 && code <= 0x0435)
        return FONT_ASCII_COUNT + 33 + (code - 0x0430);

    // ё
    if (code == 0x0451)
        return FONT_ASCII_COUNT + 39;

    // ж ... я
    if (code >= 0x0436 && code <= 0x044F)
        return FONT_ASCII_COUNT + 40 + (code - 0x0436);

    return -1;
}


static void ST7789_DrawGlyph(ST7789_HandleTypeDef *display, uint16_t x, uint16_t y, uint16_t index, uint16_t color, uint8_t scale)
{
    if (display == NULL || scale == 0 || index >= FONT_TOTAL_COUNT)
        return;

    uint16_t data_index = index * FONT_WIDTH;

    for (uint8_t col = 0; col < FONT_WIDTH; col++)
    {
        uint8_t line = Font7x7_Data[data_index + col];

        for (uint8_t row = 0; row < FONT_HEIGHT; row++)
        {
            if (line & (1 << row))
            {
                ST7789_FillRectangle(display, x + col * scale, y + row * scale, scale, scale, color);
            }
        }
    }
}

static uint16_t ST7789_DecodeUTF8(const char **str, uint8_t *valid)
{
    const uint8_t *s = (const uint8_t *)*str;

    *valid = 1;

    // ASCII
    if (s[0] < 0x80)
    {
        (*str)++;
        return s[0];
    }

    // Двухбайтовый UTF-8
    if ((s[0] == 0xD0 || s[0] == 0xD1) && s[1] != '\0' && (s[1] & 0xC0) == 0x80)
    {
        uint16_t code = 0x0400 | ((s[0] & 0x0F) << 6) | (s[1] & 0x3F);

        *str += 2;

        return code;
    }

    // Неподдерживаемый символ
    (*str)++;
    *valid = 0;

    return 0;
}

void ST7789_DrawString(ST7789_HandleTypeDef *display, uint16_t x, uint16_t y, const char *str, uint16_t color, uint8_t scale)
{
    if (display == NULL || str == NULL || scale == 0)
        return;

    while (*str != '\0')
    {
        uint8_t valid;
        uint16_t code = ST7789_DecodeUTF8(&str, &valid);

        if (!valid)
            continue;

        int16_t index = ST7789_GetCharIndex(code);

        if (index >= 0)
            ST7789_DrawGlyph(display, x, y, index, color, scale);

        x += (FONT_WIDTH + 1) * scale;
    }
}

void ST7789_TxCompleteCallback(ST7789_HandleTypeDef *display)
{
    if (display == NULL)
        return;

    if (!display->dma_busy)
        return;


    // DMA закончил чтение буфера.
    ST7789_Unselect(display);

    // Переходим к следующей полосе.
    display->refresh_y += display->current_rows;

    // Передача завершена.
    display->dma_busy = 0;
}
