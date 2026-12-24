/*
 * SPDX-FileCopyrightText: 2026 Fernando Azevedo PU2TQF
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef APP_CONTENT_H
#define APP_CONTENT_H

/* Course and reference content, all in code memory. Prosigns use the MORSE_CHAR_* codes. */

#include <stdint.h>

#include "mcu/compiler.h"

#define CONTENT_LESSON_COUNT 20U
#define CONTENT_LETTER_LESSONS 11U /* lessons that teach new characters */
#define CONTENT_CHAR_COUNT 44U
#define CONTENT_TEXT_MAX 47U
#define CONTENT_ROW_CHARS 24U

typedef const char MEM_CODE* content_text_t;

typedef struct {
  content_text_t en;
  content_text_t pt;
  content_text_t chars; /* new characters; NULL in a usage lesson */
  content_text_t items; /* words and phrases, separated by '|'; item_expand() lists the marks */
} content_lesson_t;

typedef struct {
  content_text_t code;
  content_text_t en;
  content_text_t pt;
} content_entry_t;

typedef struct {
  content_text_t text; /* the DX sends it, or the user when is_mine is 1 */
  content_text_t en;
  content_text_t pt;
  uint8_t is_mine;
} content_step_t;

typedef struct {
  content_text_t en;
  content_text_t pt;
  content_text_t how_en;
  content_text_t how_pt;
} content_medal_t;

typedef struct {
  char sound;           /* the page plays this character, or 0 */
  content_text_t en[3]; /* title and two rows */
  content_text_t pt[3];
} content_intro_t;

#define CONTENT_ABBR_COUNT 44U
#define CONTENT_QCODE_COUNT 20U
#define CONTENT_COUNTRY_COUNT 24U
#define CONTENT_BRAZIL_COUNT 5U /* the first prefixes; a DX station is never from the home country */
#define CONTENT_QSO_COUNT 6U
#define CONTENT_WORLD_COUNT 16U
#define CONTENT_MEDAL_COUNT 18U
#define CONTENT_RANK_COUNT 10U
#define CONTENT_INTRO_COUNT 8U

extern const content_lesson_t MEM_CODE content_lessons[CONTENT_LESSON_COUNT];
/* Every character in teaching order. A lesson knows the characters of all lessons before it. */
extern const char MEM_CODE content_chars[CONTENT_CHAR_COUNT + 1U];
extern const content_entry_t MEM_CODE content_abbr[CONTENT_ABBR_COUNT];
extern const content_entry_t MEM_CODE content_qcodes[CONTENT_QCODE_COUNT];
extern const content_entry_t MEM_CODE content_countries[CONTENT_COUNTRY_COUNT];
/* Courtesy words of other languages. */
extern const content_entry_t MEM_CODE content_world[CONTENT_WORLD_COUNT];
extern const content_medal_t MEM_CODE content_medals[CONTENT_MEDAL_COUNT];
extern const content_text_t MEM_CODE content_ranks[CONTENT_RANK_COUNT][2]; /* English, Portuguese */
extern const content_intro_t MEM_CODE content_intro[CONTENT_INTRO_COUNT];
extern const content_text_t MEM_CODE content_phonetic[26];
extern const char MEM_CODE content_words[];
extern const content_step_t MEM_CODE content_steps[];
extern const uint8_t MEM_CODE content_qso_first[CONTENT_QSO_COUNT + 1U];

/** Characters known at the end of @p lesson (0-based). */
uint8_t content_known_count(uint8_t lesson);
/** Number of '|'-separated items. */
uint8_t content_item_count(const char* items);
/** Copies item @p index, without expansion, to @p target (CONTENT_TEXT_MAX + 1 bytes). */
void content_item_copy(const char* items, MEM_XDATA uint8_t index, char MEM_XDATA* MEM_XDATA target);

#endif /* APP_CONTENT_H */
