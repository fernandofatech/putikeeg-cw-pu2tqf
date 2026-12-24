/*
 * SPDX-FileCopyrightText: 2026 Fernando Azevedo PU2TQF
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef APP_STORE_H
#define APP_STORE_H

/*
 * Progress, own callsign and detected key in EEPROM. Pages 1 and 2 hold two copies; each save goes to the older one,
 * so a power loss during a save keeps the last good copy. Main loop only.
 */

#include <stdbool.h>
#include <stdint.h>

#include "app/content.h"
#include "mcu/compiler.h"

#define STORE_CALL_MAX 10U
#define STORE_KEY_UNKNOWN 0U
#define STORE_KEY_STRAIGHT 1U
#define STORE_KEY_PADDLE 2U
#define STORE_KEY_PADDLE_SWAPPED 3U
#define STORE_STAGE_COUNT 4U
#define STORE_WEIGHT_MAX 9U
#define STORE_MEDAL_BYTES 3U
#define STORE_COUNTRY_BYTES 3U

typedef struct {
  uint8_t magic[2];
  uint8_t version;
  uint8_t sequence;
  uint8_t stages[CONTENT_LESSON_COUNT]; /* bit n: stage n passed */
  uint8_t best[CONTENT_LESSON_COUNT];   /* best percent of the listening stages */
  uint8_t weights[CONTENT_CHAR_COUNT];  /* how hard each character is for this user, 0..STORE_WEIGHT_MAX */
  char call[STORE_CALL_MAX + 1U];
  uint8_t key;
  uint16_t xp;
  uint16_t answers;
  uint8_t sent; /* right keyed answers, stops at 255 */
  uint8_t best_streak;
  uint8_t best_lives; /* records of the games */
  uint8_t best_blitz;
  uint8_t top_speed;
  uint8_t qsos; /* bit n: contact n done without a skipped step */
  uint8_t medals[STORE_MEDAL_BYTES];
  uint8_t countries[STORE_COUNTRY_BYTES];
  uint8_t reserved; /* an even size: the tests on the computer align the 16-bit fields */
  uint8_t crc;
} store_record_t;

extern MEM_XDATA store_record_t store;

/** Loads the newer valid copy, or the defaults. Never writes. */
void store_load(void);
/** Returns false when the EEPROM write failed. The values in RAM stay. */
bool store_save(void);
/** Clears the progress. Keeps the callsign and the key. */
void store_reset_progress(void);
/** Stages of @p lesson that exist: usage lessons have no stage 0 (meet the sounds). */
uint8_t store_stage_mask(uint8_t lesson);
/** First lesson with an open stage, or CONTENT_LESSON_COUNT when the course is complete. */
uint8_t store_current_lesson(void);
/** Characters to use in free practice: known in the furthest lesson with a passed stage, at least lesson 1. */
uint8_t store_known_count(void);
/** Changes the weight of the character @p index after an answer. */
void store_note_answer(uint8_t index, MEM_XDATA bool is_right);

#endif /* APP_STORE_H */
