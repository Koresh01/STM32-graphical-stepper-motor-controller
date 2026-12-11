#ifndef __FONTS_H
#define __FONTS_H

#include <stdint.h>

#define FONT_WIDTH          7
#define FONT_HEIGHT         7

#define FONT_ASCII_COUNT    95
#define FONT_CYRILLIC_COUNT 66
#define FONT_TOTAL_COUNT    161

extern const uint8_t Font7x7_Data[];

uint8_t Font7x7_TestByte(uint16_t index);

#endif
