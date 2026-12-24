/*
 * SPDX-FileCopyrightText: 2026 Fernando Azevedo PU2TQF
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "app/ui.h"

#include "cw/morse.h"
#include "gfx/fonts.h"
#include "gfx/gfx.h"
#include "icons.h"
#include "lcd/lcd_fb.h"

#define CELL_WIDTH GFX_FONT_5X8_WIDTH
#define UTF8_LEAD 0xC3U
#define ACCENT_NONE 0U
#define ACCENT_ACUTE 1U
#define ACCENT_GRAVE 2U
#define ACCENT_CIRCUMFLEX 3U
#define ACCENT_TILDE 4U
#define ACCENT_CEDILLA 5U
#define ACCENT_ENTRY_SIZE 3U

/* Second UTF-8 byte (of the lowercase letter), base letter, accent. */
static const uint8_t MEM_CODE accent_table[] = {
    0xA0U, 'a', ACCENT_GRAVE,   0xA1U, 'a', ACCENT_ACUTE,      0xA2U, 'a', ACCENT_CIRCUMFLEX, 0xA3U, 'a', ACCENT_TILDE,
    0xA7U, 'c', ACCENT_CEDILLA, 0xA9U, 'e', ACCENT_ACUTE,      0xAAU, 'e', ACCENT_CIRCUMFLEX, 0xADU, 'i', ACCENT_ACUTE,
    0xB3U, 'o', ACCENT_ACUTE,   0xB4U, 'o', ACCENT_CIRCUMFLEX, 0xB5U, 'o', ACCENT_TILDE,      0xBAU, 'u', ACCENT_ACUTE,
    0U,
};
/* Rows 0 and 1 of the mark over the 5 pixel cell, bit 0 is the left pixel; row 7 for the cedilla. */
static const uint8_t MEM_CODE accent_rows[][2] = {{0U, 0U},       {0x08U, 0x04U}, {0x02U, 0x04U},
                                                  {0x04U, 0x0AU}, {0x0AU, 0x05U}, {0x04U, 0x02U}};

static const uint8_t MEM_CODE hint_x[4] = {2U, 30U, 58U, 87U};
static const uint8_t MEM_CODE hint_width[4] = {25U, 25U, 25U, 40U};

static MEM_XDATA char glyph[MORSE_TEXT_SIZE];
static MEM_XDATA uint8_t glyph_accent;
static MEM_XDATA uint8_t text_at;
static MEM_XDATA uint8_t text_row;
static MEM_XDATA uint8_t text_style;
static MEM_XDATA uint8_t loop_index;
static MEM_XDATA uint8_t loop_bits;
static MEM_XDATA char number_text[GFX_U16_TEXT_SIZE];

void ui_clear(void) { gfx_fill_rect(0, 0, (int16_t)LCD_WIDTH, (int16_t)LCD_HEIGHT, LCD_PIXEL_OFF); }

static void rect(uint8_t x, MEM_XDATA uint8_t y, MEM_XDATA uint8_t width, MEM_XDATA uint8_t height,
                 MEM_XDATA uint8_t color) {
  gfx_fill_rect((int16_t)x, (int16_t)y, (int16_t)width, (int16_t)height, color);
}

/* Loads the next character of @p text to glyph[] and returns the bytes it takes. */
static uint8_t load_glyph(const char* text) {
  uint8_t code = (uint8_t)*text;
  const uint8_t MEM_CODE* entry;
  bool is_upper = false;

  glyph_accent = ACCENT_NONE;
  glyph[0] = (char)code;
  glyph[1] = '\0';
  if (code <= (uint8_t)MORSE_CHAR_AS) {
    (void)morse_format((char)code, MORSE_STYLE_NAME, glyph);
    return 1U;
  }
  if (code != UTF8_LEAD) {
    return 1U;
  }
  code = (uint8_t)text[1];
  if (code < 0xA0U) {
    code = (uint8_t)(code + 0x20U);
    is_upper = true;
  }
  glyph[0] = '?';
  for (entry = accent_table; *entry != 0U; entry += ACCENT_ENTRY_SIZE) {
    if (*entry == code) {
      glyph[0] = (char)(is_upper ? (uint8_t)(entry[1] - 0x20U) : entry[1]);
      glyph_accent = entry[2];
      break;
    }
  }
  return 2U;
}

uint8_t ui_length(const char* text) {
  uint8_t length = 0U;
  while (*text != '\0') {
    if ((uint8_t)*text == UTF8_LEAD) {
      ++text;
    } else if ((uint8_t)*text <= (uint8_t)MORSE_CHAR_AS) {
      length = (uint8_t)(length + 3U);
    }
    ++length;
    ++text;
  }
  return length;
}

static void draw_accent(void) {
  static MEM_XDATA uint8_t row;
  static MEM_XDATA uint8_t color;

  color = (text_style == UI_INVERTED) ? LCD_PIXEL_OFF : LCD_PIXEL_ON;
  for (loop_index = 0U; loop_index < 2U; ++loop_index) {
    row = (uint8_t)(text_row + loop_index);
    if (glyph_accent == ACCENT_CEDILLA) {
      if (loop_index != 0U) {
        break;
      }
      row = (uint8_t)(text_row + 7U);
    } else if ((loop_index != 0U) && (glyph[0] < 'a')) {
      break; /* a capital uses row 1 itself */
    }
    loop_bits = accent_rows[glyph_accent][loop_index];
    if (glyph[0] == 'i') {
      /* The dot gives way to the acute. */
      rect(text_at, row, CELL_WIDTH, 1U, (uint8_t)(LCD_PIXEL_ON - color));
    }
    lcd_fb_set_pixel((int16_t)(text_at + 0U), (int16_t)row, ((loop_bits & 1U) != 0U) ? color : 0xFFU);
    lcd_fb_set_pixel((int16_t)(text_at + 1U), (int16_t)row, ((loop_bits & 2U) != 0U) ? color : 0xFFU);
    lcd_fb_set_pixel((int16_t)(text_at + 2U), (int16_t)row, ((loop_bits & 4U) != 0U) ? color : 0xFFU);
    lcd_fb_set_pixel((int16_t)(text_at + 3U), (int16_t)row, ((loop_bits & 8U) != 0U) ? color : 0xFFU);
  }
}

uint8_t ui_text(uint8_t x, MEM_XDATA uint8_t y, const char* MEM_XDATA text, MEM_XDATA uint8_t style) {
  text_at = x;
  text_row = y;
  text_style = style;
  while (*text != '\0') {
    text += load_glyph(text);
    x = (uint8_t)gfx_draw_text((int16_t)text_at, (int16_t)text_row, glyph, text_style);
    if (glyph_accent != ACCENT_NONE) {
      draw_accent();
    }
    text_at = x;
  }
  return text_at;
}

void ui_center(uint8_t y, const char* MEM_XDATA text, MEM_XDATA uint8_t style) {
  const uint8_t width = (uint8_t)(ui_length(text) * CELL_WIDTH);
  (void)ui_text((width >= LCD_WIDTH) ? 0U : (uint8_t)((uint8_t)(LCD_WIDTH - width) / 2U), y, text, style);
}

void ui_right(uint8_t y, const char* MEM_XDATA text, MEM_XDATA uint8_t style) {
  (void)ui_text((uint8_t)(126U - (uint8_t)(ui_length(text) * CELL_WIDTH)), y, text, style);
}

/* Draws 8 x 16 text at (text_at, text_row). */
static void big_text(const char* text) {
  (void)gfx_set_font(FONTS_ID_8X16);
  while (*text != '\0') {
    text += load_glyph(text);
    loop_bits = text_at;
    text_at = (uint8_t)gfx_draw_text((int16_t)text_at, (int16_t)text_row, glyph, GFX_TEXT_NORMAL);
    if (glyph_accent != ACCENT_NONE) {
      if (glyph_accent == ACCENT_CEDILLA) {
        rect((uint8_t)(loop_bits + 3U), (uint8_t)(text_row + 13U), 2U, 2U, LCD_PIXEL_ON);
      } else {
        /* Two rows of double-width marks over the letter. */
        static MEM_XDATA uint8_t row;
        static MEM_XDATA uint8_t column;
        const uint8_t top = (glyph[0] < 'a') ? 0U : 1U;
        if (glyph[0] == 'i') {
          rect(loop_bits, (uint8_t)(text_row + 1U), 7U, 3U, LCD_PIXEL_OFF);
        }
        for (row = 0U; row < 2U; ++row) {
          for (column = 0U; column < 4U; ++column) {
            if ((accent_rows[glyph_accent][row] & (uint8_t)(1U << column)) != 0U) {
              rect((uint8_t)(loop_bits + 1U + column), (uint8_t)(text_row + top + row), 2U, 1U, LCD_PIXEL_ON);
            }
          }
        }
      }
    }
  }
  (void)gfx_set_font(FONTS_ID_5X8);
}

void ui_big(uint8_t y, const char* MEM_XDATA text) {
  text_row = y;
  text_at = (uint8_t)((uint8_t)(LCD_WIDTH - (uint8_t)(ui_length(text) * 8U)) / 2U);
  big_text(text);
}

void ui_big_at(uint8_t x, MEM_XDATA uint8_t y, const char* MEM_XDATA text) {
  text_row = y;
  text_at = x;
  big_text(text);
}

void ui_big_slot(uint8_t slot, MEM_XDATA uint8_t y, const char* MEM_XDATA text) {
  /* A prosign in 8 x 16 is wider than a button, so it uses the small font. */
  const uint8_t length = ui_length(text);
  if (length > 1U) {
    (void)ui_text(
        (uint8_t)(hint_x[slot] + (uint8_t)((uint8_t)(hint_width[slot] - (uint8_t)(length * CELL_WIDTH)) / 2U)),
        (uint8_t)(y + 4U), text, UI_NORMAL);
    return;
  }
  ui_big_at((uint8_t)(hint_x[slot] + (uint8_t)((uint8_t)(hint_width[slot] - 8U) / 2U)), y, text);
}

/* Doubles the low four bits of @p bits. */
static uint8_t double_bits(uint8_t bits) {
  uint8_t result = 0U;
  if ((bits & 1U) != 0U) {
    result |= 0x03U;
  }
  if ((bits & 2U) != 0U) {
    result |= 0x0CU;
  }
  if ((bits & 4U) != 0U) {
    result |= 0x30U;
  }
  if ((bits & 8U) != 0U) {
    result |= 0xC0U;
  }
  return result;
}

void ui_huge(uint8_t page, const char* MEM_XDATA text) {
  static MEM_XDATA uint8_t left;
  static MEM_XDATA uint8_t column;
  static MEM_XDATA uint8_t upper;
  static MEM_XDATA uint8_t lower;
  static MEM_XDATA uint8_t target;
  static MEM_XDATA uint8_t* MEM_XDATA cells;

  column = (uint8_t)(ui_length(text) * 8U);
  left = (uint8_t)((uint8_t)(LCD_WIDTH - (uint8_t)(column * 2U)) / 2U);
  text_row = (uint8_t)(page * 8U);
  text_at = left;
  big_text(text);
  cells = lcd_fb_page(page);
  /* In place, right to left: the target never overwrites a source column that is still needed. */
  while (column != 0U) {
    --column;
    upper = cells[(uint16_t)(left + column)];
    lower = cells[(uint16_t)(left + column) + LCD_WIDTH];
    target = (uint8_t)(left + (uint8_t)(column * 2U));
    for (loop_index = 0U; loop_index < 2U; ++loop_index) {
      cells[(uint16_t)target] = double_bits(upper);
      cells[(uint16_t)target + LCD_WIDTH] = double_bits((uint8_t)(upper >> 4));
      cells[(uint16_t)target + (2U * LCD_WIDTH)] = double_bits(lower);
      cells[(uint16_t)target + (3U * LCD_WIDTH)] = double_bits((uint8_t)(lower >> 4));
      ++target;
    }
  }
  for (loop_index = 0U; loop_index < 4U; ++loop_index) {
    lcd_fb_mark_dirty((uint8_t)(page + loop_index));
  }
}

void ui_header(const char* title, const char* MEM_XDATA right) {
  rect(0U, 0U, LCD_WIDTH, 9U, LCD_PIXEL_ON);
  (void)ui_text(2U, 0U, title, UI_INVERTED);
  if (right != UI_NONE) {
    ui_right(0U, right, UI_INVERTED);
  }
}

void ui_hint(uint8_t slot, const char* MEM_XDATA text, MEM_XDATA uint8_t style) {
  static MEM_XDATA uint8_t width;

  rect(hint_x[slot], UI_HINT_Y - 1U, hint_width[slot], 9U, (style == UI_INVERTED) ? LCD_PIXEL_ON : LCD_PIXEL_OFF);
  if ((text == UI_NONE) || (*text == '\0')) {
    return;
  }
  rect(hint_x[slot], UI_HINT_Y - 1U, hint_width[slot], 1U, LCD_PIXEL_ON);
  width = (uint8_t)(ui_length(text) * CELL_WIDTH);
  (void)ui_text((uint8_t)(hint_x[slot] + (uint8_t)((uint8_t)(hint_width[slot] - width) / 2U)), UI_HINT_Y, text, style);
}

void ui_hints(const char* menu, const char* MEM_XDATA prev, const char* MEM_XDATA next, const char* MEM_XDATA enter) {
  ui_hint(0U, menu, UI_NORMAL);
  ui_hint(1U, prev, UI_NORMAL);
  ui_hint(2U, next, UI_NORMAL);
  ui_hint(3U, enter, UI_NORMAL);
}

void ui_code(uint8_t y, MEM_XDATA uint8_t pattern) {
  static MEM_XDATA uint8_t mask;
  static MEM_XDATA uint8_t width;

  if (pattern < 2U) {
    return;
  }
  mask = 0x80U;
  while ((pattern & mask) == 0U) {
    mask >>= 1;
  }
  mask >>= 1;
  width = 0U;
  for (loop_bits = mask; loop_bits != 0U; loop_bits >>= 1) {
    width = (uint8_t)(width + (((pattern & loop_bits) != 0U) ? 15U : 7U));
  }
  text_at = (uint8_t)((uint8_t)(LCD_WIDTH + 3U - width) / 2U);
  for (loop_bits = mask; loop_bits != 0U; loop_bits >>= 1) {
    width = ((pattern & loop_bits) != 0U) ? 12U : 4U;
    rect(text_at, y, width, 4U, LCD_PIXEL_ON);
    text_at = (uint8_t)(text_at + width + 3U);
  }
}

void ui_bar(uint8_t x, MEM_XDATA uint8_t y, MEM_XDATA uint8_t width, MEM_XDATA uint8_t value, MEM_XDATA uint8_t max) {
  rect(x, y, width, 5U, LCD_PIXEL_ON);
  rect((uint8_t)(x + 1U), (uint8_t)(y + 1U), (uint8_t)(width - 2U), 3U, LCD_PIXEL_OFF);
  if (max != 0U) {
    if (value > max) {
      value = max;
    }
    rect(x, y, (uint8_t)((uint16_t)((uint16_t)width * value) / max), 5U, LCD_PIXEL_ON);
  }
}

void ui_icon(uint8_t x, MEM_XDATA uint8_t page, MEM_XDATA uint8_t icon) {
  static MEM_XDATA uint8_t row;
  const uint8_t MEM_CODE* source = icons_data[icon];
  MEM_XDATA uint8_t* target;

  for (row = 0U; row < 3U; ++row) {
    target = lcd_fb_page((uint8_t)(page + row)) + x;
    for (loop_index = 0U; loop_index < UI_ICON_SIZE; ++loop_index) {
      *target = *source;
      ++target;
      ++source;
    }
    lcd_fb_mark_dirty((uint8_t)(page + row));
  }
}

void ui_wrap(uint8_t y, const char* MEM_XDATA text) {
  static MEM_XDATA char row_text[27];
  static MEM_XDATA uint8_t cut;

  if (ui_length(text) <= 25U) {
    ui_center(y, text, UI_NORMAL);
    return;
  }
  cut = 25U;
  while ((cut != 0U) && (text[cut] != ' ')) {
    --cut;
  }
  for (loop_index = 0U; loop_index < cut; ++loop_index) {
    row_text[loop_index] = text[loop_index];
  }
  row_text[cut] = '\0';
  ui_center(y, row_text, UI_NORMAL);
  ui_center((uint8_t)(y + 9U), text + cut + 1U, UI_NORMAL);
}

const char* ui_number(uint16_t value) {
  (void)gfx_format_u16(value, number_text);
  return number_text;
}
