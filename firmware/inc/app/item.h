/*
 * SPDX-FileCopyrightText: 2026 Fernando Azevedo PU2TQF
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef APP_ITEM_H
#define APP_ITEM_H

/* Makes the next exercise: its Morse text, its answers and its meaning. Main loop only. */

#include <stdbool.h>
#include <stdint.h>

#include "app/content.h"
#include "mcu/compiler.h"

#define ITEM_SRC_LESSON_CHARS 0U
#define ITEM_SRC_LESSON_ITEMS 1U
#define ITEM_SRC_CHARS 2U
#define ITEM_SRC_WORDS 3U
#define ITEM_SRC_ABBR 4U
#define ITEM_SRC_QCODE 5U
#define ITEM_SRC_PHONETIC 6U
#define ITEM_SRC_CALLS 7U
#define ITEM_SRC_NUMBERS 8U
#define ITEM_SRC_SPEED 9U
#define ITEM_SRC_WORLD 10U

#define ITEM_OPTION_MAX 4U
#define ITEM_LIST_OPTIONS 3U
#define ITEM_NO_CHAR 0xFFU

extern MEM_XDATA char item_text[CONTENT_TEXT_MAX + 1U];
/* Answers; item_option_count is 4 for a character (one per button), else 3. */
extern const char* MEM_XDATA item_options[ITEM_OPTION_MAX];
extern MEM_XDATA uint8_t item_option_count;
extern MEM_XDATA uint8_t item_right;
/* Meaning to show after the answer, or NULL. */
extern const char* MEM_XDATA item_meaning;
/* Index in content_chars, or ITEM_NO_CHAR. */
extern MEM_XDATA uint8_t item_char_index;

/* Country of the last made callsign, an index of content_countries. */
extern MEM_XDATA uint8_t item_country;

/** Starts a series: no item repeats the one before it. */
void item_begin(uint8_t source, MEM_XDATA uint8_t lesson);
void item_make(void);
/**
 * Expands the marks in place: $ own callsign, # DX callsign, % name, & state, @ QTH, ^ CQ zone, ~ radio, ! antenna.
 * None of them has a Morse code here.
 */
void item_expand(char MEM_XDATA* text);
/** Makes a new DX callsign for #. */
void item_new_dx(void);
/** Index of @p character in content_chars, or ITEM_NO_CHAR. */
uint8_t item_find_char(char character);

#endif /* APP_ITEM_H */
