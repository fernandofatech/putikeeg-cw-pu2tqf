/*
 * SPDX-FileCopyrightText: 2026 Fernando Azevedo PU2TQF
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "app/item.h"

#include <stddef.h>

#include "app/identity.h"
#include "app/store.h"
#include "app/text.h"
#include "cw/morse.h"
#include "util/rng.h"

#define DX_SIZE 8U
#define NEW_CHAR_SHARE 6U /* a new character comes this many times as often as a known one */
#define WORD_TRIES 60U
#define PHONETIC_COUNT 26U
#define NO_PICK 0xFFU

MEM_XDATA char item_text[CONTENT_TEXT_MAX + 1U];
const char* MEM_XDATA item_options[ITEM_OPTION_MAX];
MEM_XDATA uint8_t item_option_count;
MEM_XDATA uint8_t item_right;
const char* MEM_XDATA item_meaning;
MEM_XDATA uint8_t item_char_index;
MEM_XDATA uint8_t item_country;

static MEM_XDATA char option_text[ITEM_OPTION_MAX][CONTENT_TEXT_MAX + 1U];
static MEM_XDATA char dx_call[DX_SIZE];
static MEM_XDATA char expand_buffer[CONTENT_TEXT_MAX + 1U];
static MEM_XDATA uint8_t item_source;
static MEM_XDATA uint8_t item_lesson;
static MEM_XDATA uint8_t last_pick;
static MEM_XDATA uint8_t pick;
static MEM_XDATA uint8_t option;
static MEM_XDATA uint8_t other;
static MEM_XDATA uint8_t range_first; /* first new character of the lesson */
static MEM_XDATA uint8_t range_count;
static MEM_XDATA uint8_t copy_index;

static bool is_same(const char* first, const char* MEM_XDATA second) {
  while (*first == *second) {
    if (*first == '\0') {
      return true;
    }
    ++first;
    ++second;
  }
  return false;
}

static void copy_text(char MEM_XDATA* target, const char* MEM_XDATA source) {
  copy_index = 0U;
  while ((source[copy_index] != '\0') && (copy_index < CONTENT_TEXT_MAX)) {
    target[copy_index] = source[copy_index];
    ++copy_index;
  }
  target[copy_index] = '\0';
}

uint8_t item_find_char(char character) {
  uint8_t index;
  for (index = 0U; index < CONTENT_CHAR_COUNT; ++index) {
    if (content_chars[index] == character) {
      return index;
    }
  }
  return ITEM_NO_CHAR;
}

static char random_letter(void) { return (char)('A' + rng_fair_below(26U)); }
static char random_digit(void) { return (char)('0' + rng_fair_below(10U)); }

/* A prefix with its digit and a suffix of 2 or 3 letters. Sets item_meaning to the country. */
static void make_call(char MEM_XDATA* target, MEM_XDATA uint8_t first) {
  static MEM_XDATA uint8_t length;
  static MEM_XDATA uint8_t suffix;

  length = (uint8_t)(first + rng_fair_below((uint8_t)(CONTENT_COUNTRY_COUNT - first)));
  item_country = length;
  item_meaning = text_pick(content_countries[length].en, content_countries[length].pt);
  copy_text(target, content_countries[length].code);
  length = copy_index;
  suffix = (uint8_t)(2U + rng_fair_below(2U));
  while (suffix != 0U) {
    target[length] = random_letter();
    ++length;
    --suffix;
  }
  target[length] = '\0';
}

void item_new_dx(void) { make_call(dx_call, CONTENT_BRAZIL_COUNT); }

/* The text behind a mark, or NULL. */
static const char* mark_text(char mark) {
  switch (mark) {
    case '$':
      return store.call;
    case '#':
      return dx_call;
    case '%':
      return identity.name;
    case '&':
      return identity.state;
    case '@':
      return identity.qth;
    case '^':
      return identity.zone;
    case '~':
      return identity.rig;
    case '!':
      return identity.antenna;
    default:
      return NULL;
  }
}

void item_expand(char MEM_XDATA* text) {
  static MEM_XDATA uint8_t from;
  static MEM_XDATA uint8_t to;
  const char* insert;

  copy_text(expand_buffer, text);
  to = 0U;
  for (from = 0U; expand_buffer[from] != '\0'; ++from) {
    insert = mark_text(expand_buffer[from]);
    if (insert == NULL) {
      if (to < CONTENT_TEXT_MAX) {
        text[to] = expand_buffer[from];
        ++to;
      }
    } else {
      while ((*insert != '\0') && (to < CONTENT_TEXT_MAX)) {
        text[to] = *insert;
        ++to;
        ++insert;
      }
    }
  }
  text[to] = '\0';
}

void item_begin(uint8_t source, MEM_XDATA uint8_t lesson) {
  item_source = source;
  item_lesson = lesson;
  last_pick = NO_PICK;
  if (source == ITEM_SRC_LESSON_CHARS) {
    range_count = content_known_count(lesson);
    range_first = (lesson == 0U) ? 0U : content_known_count((uint8_t)(lesson - 1U));
  } else {
    range_count = store_known_count();
    range_first = range_count;
  }
}

/* A new pick below @p count, not the last one. */
static void pick_below(uint8_t count) {
  do {
    pick = rng_fair_below(count);
  } while ((pick == last_pick) && (count > 1U));
  last_pick = pick;
}

static uint8_t char_share(uint8_t index) {
  return (uint8_t)(((index >= range_first) ? NEW_CHAR_SHARE : 1U) + store.weights[index]);
}

/* Characters the user misses come more often. */
static void pick_char(void) {
  static MEM_XDATA uint16_t total;
  static MEM_XDATA uint8_t index;

  do {
    total = 0U;
    for (index = 0U; index < range_count; ++index) {
      total = (uint16_t)(total + char_share(index));
    }
    total = (uint16_t)(rng_next() % total);
    for (index = 0U; index < range_count; ++index) {
      pick = char_share(index);
      if (total < pick) {
        break;
      }
      total = (uint16_t)(total - pick);
    }
  } while (index == last_pick);
  last_pick = index;
  pick = index;
}

static bool is_option_used(uint8_t count) {
  for (other = 0U; other < count; ++other) {
    if (is_same(option_text[other], option_text[count])) {
      return true;
    }
  }
  return false;
}

/* Moves the right answer from option 0 to a random place and sets the option pointers. */
static void finish_options(uint8_t count) {
  static MEM_XDATA uint8_t from;

  item_option_count = count;
  item_right = rng_fair_below(count);
  for (option = 0U; option < count; ++option) {
    from = option;
    if (option == item_right) {
      from = 0U;
    } else if (option == 0U) {
      from = item_right;
    }
    item_options[option] = option_text[from];
  }
}

/* Three more known characters. The first one tries the same code with the last element changed: a near miss. */
static void make_char_options(void) {
  static MEM_XDATA uint8_t index;

  option_text[0][0] = item_text[0];
  option_text[0][1] = '\0';
  for (option = 1U; option < ITEM_OPTION_MAX; ++option) {
    index = ITEM_NO_CHAR;
    if (option == 1U) {
      index = item_find_char(morse_decode((uint8_t)(morse_encode(item_text[0]) ^ 1U)));
    }
    option_text[option][1] = '\0';
    do {
      if (index >= range_count) {
        index = rng_fair_below(range_count);
      }
      option_text[option][0] = content_chars[index];
      index = ITEM_NO_CHAR;
    } while (is_option_used(option));
  }
  finish_options(ITEM_OPTION_MAX);
}

static void make_char(void) {
  pick_char();
  item_char_index = pick;
  item_text[0] = content_chars[pick];
  item_text[1] = '\0';
  make_char_options();
}

/* Two more texts of the same '|' list. */
static void make_list_item(const char* items) {
  static MEM_XDATA uint8_t count;

  count = content_item_count(items);
  pick_below(count);
  item_new_dx();
  item_meaning = NULL;
  content_item_copy(items, pick, item_text);
  item_expand(item_text);
  copy_text(option_text[0], item_text);
  for (option = 1U; option < ITEM_LIST_OPTIONS; ++option) {
    do {
      content_item_copy(items, rng_fair_below(count), option_text[option]);
      item_expand(option_text[option]);
    } while (is_option_used(option));
  }
  finish_options(ITEM_LIST_OPTIONS);
}

static bool is_text_known(void) {
  for (other = 0U; item_text[other] != '\0'; ++other) {
    if (item_find_char(item_text[other]) >= range_count) {
      return false;
    }
  }
  return true;
}

/* Common words of known characters only. With too few characters, the words of the lesson. */
static void make_word(void) {
  static MEM_XDATA uint8_t tries;
  static MEM_XDATA uint8_t count;

  count = content_item_count(content_words);
  item_meaning = NULL;
  for (option = 0U; option < ITEM_LIST_OPTIONS; ++option) {
    for (tries = WORD_TRIES; tries != 0U; --tries) {
      pick_below(count);
      content_item_copy(content_words, pick, item_text);
      if (is_text_known()) {
        copy_text(option_text[option], item_text);
        if (!is_option_used(option)) {
          break;
        }
      }
    }
    if (tries == 0U) {
      for (option = 0U; (option + 1U) < CONTENT_LETTER_LESSONS; ++option) {
        if (content_known_count(option) >= range_count) {
          break;
        }
      }
      last_pick = NO_PICK;
      make_list_item(content_lessons[option].items);
      return;
    }
  }
  copy_text(item_text, option_text[0]);
  finish_options(ITEM_LIST_OPTIONS);
}

static const char* entry_meaning(const content_entry_t MEM_CODE* entry) { return text_pick(entry->en, entry->pt); }

/* The answers are meanings. */
static void make_entry(const content_entry_t MEM_CODE* MEM_XDATA table, MEM_XDATA uint8_t count) {
  static MEM_XDATA uint8_t picks[ITEM_LIST_OPTIONS];

  pick_below(count);
  copy_text(item_text, table[pick].code);
  item_meaning = entry_meaning(&table[pick]);
  picks[0] = pick;
  picks[1] = pick;
  while (picks[1] == pick) {
    picks[1] = rng_fair_below(count);
  }
  do {
    picks[2] = rng_fair_below(count);
  } while ((picks[2] == pick) || (picks[2] == picks[1]));
  finish_options(ITEM_LIST_OPTIONS);
  picks[0] = picks[item_right];
  picks[item_right] = pick;
  for (option = 0U; option < ITEM_LIST_OPTIONS; ++option) {
    item_options[option] = entry_meaning(&table[picks[option]]);
  }
}

static void make_phonetic(void) {
  static MEM_XDATA uint8_t letter;

  do {
    pick_below(PHONETIC_COUNT);
    item_text[0] = (char)('A' + pick);
    item_text[1] = '\0';
  } while (!is_text_known());
  letter = pick;
  item_char_index = item_find_char(item_text[0]);
  item_meaning = content_phonetic[letter];
  finish_options(ITEM_LIST_OPTIONS);
  for (option = 0U; option < ITEM_LIST_OPTIONS; ++option) {
    item_options[option] = NULL;
  }
  item_options[item_right] = content_phonetic[letter];
  for (option = 0U; option < ITEM_LIST_OPTIONS; ++option) {
    if (option != item_right) {
      do {
        other = rng_fair_below(PHONETIC_COUNT);
        item_options[option] = content_phonetic[other];
      } while ((other == letter) || (item_options[0] == item_options[1]) || (item_options[1] == item_options[2]) ||
               (item_options[0] == item_options[2]));
    }
  }
}

/* The wrong answers differ in one character, as a wrong copy does. */
static void make_near_options(void) {
  static MEM_XDATA uint8_t length;
  static MEM_XDATA uint8_t at;

  copy_text(option_text[0], item_text);
  length = copy_index;
  for (option = 1U; option < ITEM_LIST_OPTIONS; ++option) {
    do {
      copy_text(option_text[option], item_text);
      at = rng_fair_below(length);
      option_text[option][at] = ((item_text[at] >= '0') && (item_text[at] <= '9')) ? random_digit() : random_letter();
    } while (is_option_used(option));
  }
  finish_options(ITEM_LIST_OPTIONS);
}

static void make_number(void) {
  static MEM_XDATA uint8_t length;

  item_meaning = NULL;
  length = (uint8_t)(2U + rng_fair_below(3U));
  item_text[length] = '\0';
  while (length != 0U) {
    --length;
    item_text[length] = random_digit();
  }
  make_near_options();
}

void item_make(void) {
  item_char_index = ITEM_NO_CHAR;
  item_meaning = NULL;
  switch (item_source) {
    case ITEM_SRC_LESSON_CHARS:
    case ITEM_SRC_CHARS:
      make_char();
      break;
    case ITEM_SRC_LESSON_ITEMS:
      make_list_item(content_lessons[item_lesson].items);
      break;
    case ITEM_SRC_ABBR:
      make_entry(content_abbr, CONTENT_ABBR_COUNT);
      break;
    case ITEM_SRC_QCODE:
      make_entry(content_qcodes, CONTENT_QCODE_COUNT);
      break;
    case ITEM_SRC_WORLD:
      make_entry(content_world, CONTENT_WORLD_COUNT);
      break;
    case ITEM_SRC_PHONETIC:
      make_phonetic();
      break;
    case ITEM_SRC_CALLS:
      make_call(item_text, 0U);
      make_near_options();
      break;
    case ITEM_SRC_NUMBERS:
      make_number();
      break;
    default:
      make_word();
      break;
  }
}
