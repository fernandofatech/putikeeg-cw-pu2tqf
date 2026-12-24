/*
 * SPDX-FileCopyrightText: 2026 Fernando Azevedo PU2TQF
 * SPDX-License-Identifier: BSD-3-Clause
 */

/* The course content must fit the screen and must never ask for a character that the lesson did not teach. */
#include <stdio.h>
#include <string.h>

#include "app/content.h"
#include "app/item.h"
#include "app/store.h"
#include "app/text.h"
#include "app/ui.h"
#include "cw/morse.h"
#include "eeprom/eeprom.h"
#include "fake_iap.h"
#include "settings/settings.h"
#include "util/rng.h"

static int failures;
#define CHECK(ok, ...)               \
  do {                               \
    if (!(ok)) {                     \
      ++failures;                    \
      printf("FAIL %d: ", __LINE__); \
      printf(__VA_ARGS__);           \
      printf("\n");                  \
    }                                \
  } while (0)

static void check_row(const char* text, unsigned max) {
  CHECK(ui_length(text) <= max, "'%s' has %u of %u characters", text, ui_length(text), max);
}

static void check_morse(const char* text) {
  for (; *text != '\0'; ++text) {
    CHECK(*text == ' ' || morse_encode(*text) != MORSE_PATTERN_INVALID, "no Morse code for '%c' (%d)", *text, *text);
  }
}

static const char* const texts[][2] = {
#define X(id, en, pt) {en, pt},
#include "text_table.h"
#undef X
};

static void check_texts(void) {
  static const unsigned char hints[] = {TXT_BACK, TXT_EXIT, TXT_OK, TXT_SKIP, TXT_HEAR, TXT_TEXT, TXT_YES, TXT_NO};
  for (unsigned n = 0; n < TXT_COUNT; ++n) {
    check_row(texts[n][0], 25U);
    check_row(texts[n][1], 25U);
  }
  for (unsigned n = 0; n < sizeof(hints); ++n) {
    CHECK(ui_length(texts[hints[n]][0]) <= 5U && ui_length(texts[hints[n]][1]) <= 5U, "hint %u", n);
  }
  for (unsigned n = TXT_CONTINUE; n <= TXT_SETTINGS; ++n) {
    CHECK(ui_length(texts[n][0]) <= 11U && ui_length(texts[n][1]) <= 11U, "home title %s", texts[n][1]);
  }
}

static void check_lessons(void) {
  char text[CONTENT_TEXT_MAX + 1U];
  CHECK(content_known_count(CONTENT_LESSON_COUNT - 1U) == CONTENT_CHAR_COUNT, "characters");
  for (unsigned a = 0; a < CONTENT_CHAR_COUNT; ++a) {
    for (unsigned b = 0; b < a; ++b) CHECK(content_chars[a] != content_chars[b], "char %u twice", a);
  }
  for (unsigned lesson = 0; lesson < CONTENT_LESSON_COUNT; ++lesson) {
    const content_lesson_t* entry = &content_lessons[lesson];
    const unsigned known = content_known_count((uint8_t)lesson);
    const unsigned count = content_item_count(entry->items);
    CHECK((entry->chars != NULL) == (lesson < CONTENT_LETTER_LESSONS), "lesson %u chars", lesson);
    if (entry->chars != NULL) {
      const unsigned size = (unsigned)strlen(entry->chars);
      CHECK(strncmp(entry->chars, &content_chars[known - size], size) == 0, "order of lesson %u", lesson);
    }
    check_row(entry->en, 21U);
    check_row(entry->pt, 21U);
    CHECK(count >= 6U, "lesson %u has %u items", lesson, count);
    for (unsigned n = 0; n < count; ++n) {
      content_item_copy(entry->items, (uint8_t)n, text);
      for (const char* c = text; *c != '\0'; ++c) {
        if (strchr(" $#%&@^~!", *c) != NULL) continue;
        CHECK(item_find_char(*c) < known, "lesson %u '%s' uses '%c' too early", lesson + 1U, text, *c);
      }
      item_expand(text);
      check_morse(text);
      CHECK(ui_length(text) <= 24U, "lesson %u '%s' is too long", lesson + 1U, text);
    }
  }
}

static void check_entries(const content_entry_t* table, unsigned count) {
  for (unsigned n = 0; n < count; ++n) {
    check_morse(table[n].code);
    check_row(table[n].en, CONTENT_ROW_CHARS);
    check_row(table[n].pt, CONTENT_ROW_CHARS);
  }
}

static void check_items(void) {
  for (unsigned source = 0; source <= ITEM_SRC_WORLD; ++source) {
    for (unsigned lesson = 0; lesson < CONTENT_LESSON_COUNT; ++lesson) {
      if (source == ITEM_SRC_LESSON_CHARS && lesson >= CONTENT_LETTER_LESSONS) continue;
      store_reset_progress();
      for (unsigned n = 0; n < lesson; ++n) store.stages[n] = 0x0FU;
      item_begin((uint8_t)source, (uint8_t)lesson);
      for (unsigned round = 0; round < 150U; ++round) {
        item_make();
        CHECK(item_text[0] != '\0' && strlen(item_text) <= CONTENT_TEXT_MAX, "text of source %u", source);
        check_morse(item_text);
        CHECK(item_right < item_option_count, "right");
        for (unsigned a = 0; a < item_option_count; ++a) {
          for (unsigned b = 0; b < a; ++b) {
            CHECK(strcmp(item_options[a], item_options[b]) != 0, "source %u: '%s' twice", source, item_options[a]);
          }
          CHECK(ui_length(item_options[a]) <= 24U, "option '%s'", item_options[a]);
        }
        if (item_meaning == NULL)
          CHECK(strcmp(item_options[item_right], item_text) == 0, "answer of source %u", source);
      }
    }
  }
}

static void check_adaptive(void) {
  unsigned hits = 0;
  store_reset_progress();
  store.stages[3] = 0x0FU;
  store.weights[2] = STORE_WEIGHT_MAX;
  item_begin(ITEM_SRC_CHARS, 0U);
  for (unsigned n = 0; n < 2000U; ++n) {
    item_make();
    hits += (item_char_index == 2U) ? 1U : 0U;
  }
  CHECK(hits > 500U, "a hard character came only %u of 2000 times", hits);
}

static void check_steps(void) {
  char text[CONTENT_TEXT_MAX + 1U];
  for (unsigned n = 0; n < content_qso_first[CONTENT_QSO_COUNT]; ++n) {
    for (unsigned round = 0; round < 40U; ++round) {
      item_new_dx();
      strcpy(text, content_steps[n].text);
      item_expand(text);
      check_morse(text);
      CHECK(ui_length(text) <= 48U, "step '%s'", text);
      CHECK(strlen(text) < CONTENT_TEXT_MAX, "step '%s' was cut", text);
    }
    check_row(content_steps[n].en, 25U);
    check_row(content_steps[n].pt, 25U);
  }
}

int main(void) {
  fake_iap_reset();
  (void)settings_load();
  store_load();
  rng_seed(1234U);
  item_new_dx();
  CHECK(strcmp(store.call, "PU2TQF") == 0, "default callsign");
  check_texts();
  check_lessons();
  check_entries(content_abbr, CONTENT_ABBR_COUNT);
  check_entries(content_qcodes, CONTENT_QCODE_COUNT);
  check_entries(content_countries, CONTENT_COUNTRY_COUNT);
  check_entries(content_world, CONTENT_WORLD_COUNT);
  for (unsigned n = 0; n < CONTENT_MEDAL_COUNT; ++n) {
    check_row(content_medals[n].en, 15U);
    check_row(content_medals[n].pt, 15U);
    check_row(content_medals[n].how_en, 25U);
    check_row(content_medals[n].how_pt, 25U);
  }
  for (unsigned n = 0; n < CONTENT_RANK_COUNT; ++n) {
    check_row(content_ranks[n][0], 12U);
    check_row(content_ranks[n][1], 12U);
  }
  for (unsigned n = 0; n < CONTENT_INTRO_COUNT; ++n) {
    for (unsigned row = 0; row < 3U; ++row) {
      check_row(content_intro[n].en[row], 25U);
      check_row(content_intro[n].pt[row], 25U);
    }
  }
  check_items();
  check_adaptive();
  check_steps();
  return (failures == 0) ? 0 : 1;
}
