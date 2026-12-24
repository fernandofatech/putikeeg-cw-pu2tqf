/*
 * SPDX-FileCopyrightText: 2026 Fernando Azevedo PU2TQF
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "app/store.h"

#include <stddef.h>

#include "app/identity.h"
#include "eeprom/eeprom.h"
#include "eeprom/eeprom_map.h"
#include "util/crc8.h"

#define STORE_MAGIC_0 0x50U /* 'P' */
#define STORE_MAGIC_1 0x55U /* 'U' */
#define STORE_VERSION 1U
#define STORE_MAGIC_SIZE 2U
#define STORE_BODY_SIZE ((uint16_t)(sizeof(store_record_t) - STORE_MAGIC_SIZE))
#define STORE_CRC_LENGTH ((uint8_t)(sizeof(store_record_t) - 1U))
#define STORE_PAGE_FIRST 1U
#define STORE_PAGE_ADDRESS(page) ((uint16_t)((uint16_t)(page) * EEPROM_PAGE_SIZE))
_Static_assert(sizeof(((identity_t*)0)->call) == (STORE_CALL_MAX + 1U), "store_load() copies the whole text");
_Static_assert(STORE_MEDAL_BYTES == STORE_COUNTRY_BYTES, "one loop clears both");
_Static_assert(sizeof(store_record_t) < 256U, "the CRC length is one byte");
_Static_assert(offsetof(store_record_t, crc) == (sizeof(store_record_t) - 1U), "the CRC is the last byte");

MEM_XDATA store_record_t store;
static MEM_XDATA uint8_t store_page; /* page of the copy in use */
static MEM_XDATA uint8_t store_index;

static bool store_read(uint8_t page) {
  if (eeprom_read(STORE_PAGE_ADDRESS(page), (MEM_XDATA uint8_t*)&store, sizeof(store)) != EEPROM_OK) {
    return false;
  }
  return (store.magic[0] == STORE_MAGIC_0) && (store.magic[1] == STORE_MAGIC_1) && (store.version == STORE_VERSION) &&
         (crc8_compute((MEM_XDATA uint8_t*)&store, STORE_CRC_LENGTH) == store.crc);
}

void store_reset_progress(void) {
  for (store_index = 0U; store_index < CONTENT_LESSON_COUNT; ++store_index) {
    store.stages[store_index] = 0U;
    store.best[store_index] = 0U;
  }
  for (store_index = 0U; store_index < CONTENT_CHAR_COUNT; ++store_index) {
    store.weights[store_index] = 0U;
  }
  for (store_index = 0U; store_index < STORE_MEDAL_BYTES; ++store_index) {
    store.medals[store_index] = 0U;
    store.countries[store_index] = 0U;
  }
  store.xp = 0U;
  store.answers = 0U;
  store.sent = 0U;
  store.best_streak = 0U;
  store.best_lives = 0U;
  store.best_blitz = 0U;
  store.top_speed = 0U;
  store.qsos = 0U;
}

void store_load(void) {
  static MEM_XDATA bool is_first_valid;
  static MEM_XDATA uint8_t first_sequence;

  is_first_valid = store_read(STORE_PAGE_FIRST);
  first_sequence = store.sequence;
  store_page = STORE_PAGE_FIRST + 1U;
  if (store_read(STORE_PAGE_FIRST + 1U)) {
    /* The sequence wraps, so the sign of the difference tells the newer copy. */
    if (!is_first_valid || ((uint8_t)(store.sequence - first_sequence) < 0x80U)) {
      return;
    }
  }
  store_page = STORE_PAGE_FIRST;
  if (is_first_valid) {
    (void)store_read(STORE_PAGE_FIRST);
    return;
  }
  store_reset_progress();
  store.magic[0] = STORE_MAGIC_0;
  store.magic[1] = STORE_MAGIC_1;
  store.version = STORE_VERSION;
  store.reserved = 0U;
  store.sequence = 0U;
  store.key = STORE_KEY_UNKNOWN;
  for (store_index = 0U; store_index <= STORE_CALL_MAX; ++store_index) {
    store.call[store_index] = identity.call[store_index];
  }
}

bool store_save(void) {
  static MEM_XDATA uint8_t page;

  page = (uint8_t)((STORE_PAGE_FIRST + STORE_PAGE_FIRST + 1U) - store_page);
  ++store.sequence;
  store.crc = crc8_compute((MEM_XDATA uint8_t*)&store, STORE_CRC_LENGTH);
  eeprom_clear_low_supply();
  /* The magic goes last, so an interrupted save never leaves a valid copy. */
  if ((eeprom_erase_page(page) != EEPROM_OK) ||
      (eeprom_write((uint16_t)(STORE_PAGE_ADDRESS(page) + STORE_MAGIC_SIZE), &store.version, STORE_BODY_SIZE) !=
       EEPROM_OK) ||
      (eeprom_write(STORE_PAGE_ADDRESS(page), store.magic, STORE_MAGIC_SIZE) != EEPROM_OK)) {
    return false;
  }
  store_page = page;
  return true;
}

uint8_t store_stage_mask(uint8_t lesson) { return (lesson < CONTENT_LETTER_LESSONS) ? 0x0FU : 0x0CU; }

uint8_t store_current_lesson(void) {
  for (store_index = 0U; store_index < CONTENT_LESSON_COUNT; ++store_index) {
    const uint8_t mask = store_stage_mask(store_index);
    if ((store.stages[store_index] & mask) != mask) {
      break;
    }
  }
  return store_index;
}

uint8_t store_known_count(void) {
  uint8_t lesson = CONTENT_LETTER_LESSONS;
  while (lesson > 1U) {
    --lesson;
    if (store.stages[lesson] != 0U) {
      return content_known_count(lesson);
    }
  }
  return content_known_count(0U);
}

void store_note_answer(uint8_t index, MEM_XDATA bool is_right) {
  uint8_t weight;

  if (index >= CONTENT_CHAR_COUNT) {
    return;
  }
  weight = store.weights[index];
  if (is_right) {
    if (weight != 0U) {
      --weight;
    }
  } else {
    weight = (uint8_t)(weight + 3U);
    if (weight > STORE_WEIGHT_MAX) {
      weight = STORE_WEIGHT_MAX;
    }
  }
  store.weights[index] = weight;
}
