/*
 * SPDX-FileCopyrightText: 2026 Fernando Azevedo PU2TQF
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef APP_UI_H
#define APP_UI_H

/* Drawing helpers over gfx: UTF-8 Portuguese text, large text, Morse as graphics, header and button hints. */

#include <stdbool.h>
#include <stdint.h>

#include "mcu/compiler.h"

#define UI_NORMAL 0U
#define UI_INVERTED 1U
#define UI_HINT_Y 56
#define UI_ICON_SIZE 24U
#define UI_NONE ((const char*)0)

void ui_clear(void);
/** Characters of @p text on the screen: a UTF-8 pair counts one, a prosign code four. */
uint8_t ui_length(const char* text);
/** 5 x 8 text. Accents are drawn over the base letter; a prosign code shows as <AR>. Returns the next x. */
uint8_t ui_text(uint8_t x, MEM_XDATA uint8_t y, const char* MEM_XDATA text, MEM_XDATA uint8_t style);
void ui_center(uint8_t y, const char* MEM_XDATA text, MEM_XDATA uint8_t style);
void ui_right(uint8_t y, const char* MEM_XDATA text, MEM_XDATA uint8_t style);
/** 8 x 16 text, centered. */
void ui_big(uint8_t y, const char* MEM_XDATA text);
/** 8 x 16 text at @p x. */
void ui_big_at(uint8_t x, MEM_XDATA uint8_t y, const char* MEM_XDATA text);
/** One big answer above button @p slot. */
void ui_big_slot(uint8_t slot, MEM_XDATA uint8_t y, const char* MEM_XDATA text);
/** 16 x 32 text, centered; @p page is the top page. At most 8 characters. */
void ui_huge(uint8_t page, const char* MEM_XDATA text);
/** Inverted title row with @p right at the right end (or UI_NONE). */
void ui_header(const char* title, const char* MEM_XDATA right);
/** Bottom row: one label above each button, left to right: menu, prev, next, enter. */
void ui_hints(const char* menu, const char* MEM_XDATA prev, const char* MEM_XDATA next, const char* MEM_XDATA enter);
/** One label of the hint row; @p style UI_INVERTED highlights it. */
void ui_hint(uint8_t slot, const char* MEM_XDATA text, MEM_XDATA uint8_t style);
/** Dits as squares and dahs as bars, centered. @p pattern is a morse.h pattern. */
void ui_code(uint8_t y, MEM_XDATA uint8_t pattern);
void ui_bar(uint8_t x, MEM_XDATA uint8_t y, MEM_XDATA uint8_t width, MEM_XDATA uint8_t value, MEM_XDATA uint8_t max);
void ui_icon(uint8_t x, MEM_XDATA uint8_t page, MEM_XDATA uint8_t icon);
/** Text of at most 48 characters on up to two centered rows of 25, broken at a space. */
void ui_wrap(uint8_t y, const char* MEM_XDATA text);
/** Decimal text in a shared buffer. */
const char* ui_number(uint16_t value);

#endif /* APP_UI_H */
