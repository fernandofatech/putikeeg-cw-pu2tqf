/*
 * SPDX-FileCopyrightText: 2026 Fernando Azevedo PU2TQF
 * SPDX-License-Identifier: BSD-3-Clause
 */

/*
 * Walks through the real screens with button and key events. With a directory as argument, it also writes each named
 * screen as a PBM picture (second argument "en" for English); tools/screens.py turns them into the PNG files of the
 * manual.
 */
#include <stdio.h>
#include <string.h>

#include "app/app.h"
#include "app/content.h"
#include "app/game.h"
#include "app/item.h"
#include "app/store.h"
#include "cw/morse.h"
#include "eeprom/eeprom.h"
#include "fake_iap.h"
#include "fake_keyer.h"
#include "fake_paddle_pins.h"
#include "fake_player.h"
#include "fake_tick.h"
#include "gfx/gfx.h"
#include "lcd/lcd_fb.h"
#include "settings/settings.h"
#include "util/rng.h"

static int failures;
static const char* directory;
static unsigned now_ms;
#define CHECK(ok, ...)               \
  do {                               \
    if (!(ok)) {                     \
      ++failures;                    \
      printf("FAIL %d: ", __LINE__); \
      printf(__VA_ARGS__);           \
      printf("\n");                  \
    }                                \
  } while (0)
#define LONG(event) ((button_event_t)((event) | BUTTON_EVENT_LONG_FLAG))

static void run_ms(unsigned ms) {
  while (ms-- != 0U) {
    fake_tick_set_now((uint16_t)++now_ms);
    app_poll();
    if (app_needs_redraw()) app_render();
  }
}
static void tap(button_event_t event) {
  app_handle(event);
  run_ms(2U);
}
static void finish_playback(void) {
  for (unsigned n = 0; n < 40U; ++n) {
    fake_player_finish();
    run_ms(200U);
  }
}
static void key_text(const char* text) {
  for (; *text != '\0'; ++text) {
    if (*text == ' ') continue;
    uint8_t pattern = morse_encode(*text), mask = 0x80U;
    while ((pattern & mask) == 0U) mask >>= 1;
    for (mask >>= 1; mask != 0U; mask >>= 1) {
      fake_keyer_push_event((pattern & mask) ? KEYER_EVENT_DAH : KEYER_EVENT_DIT);
      run_ms(2U);
    }
    fake_keyer_push_event(KEYER_EVENT_CHAR_GAP);
    run_ms(3U);
  }
}
static void shot(const char* name) {
  char path[512];
  unsigned lit = 0;
  for (int y = 0; y < 64; ++y)
    for (int x = 0; x < 128; ++x) lit += lcd_fb_get_pixel((int16_t)x, (int16_t)y);
  CHECK(lit > 100U, "screen %s is empty", name);
  if (directory == NULL) return;
  snprintf(path, sizeof path, "%s/%s.pbm", directory, name);
  FILE* file = fopen(path, "w");
  if (file == NULL) {
    CHECK(0, "cannot write %s", path);
    return;
  }
  fprintf(file, "P1\n128 64\n");
  for (int y = 0; y < 64; ++y) {
    for (int x = 0; x < 128; ++x) fputc(lcd_fb_get_pixel((int16_t)x, (int16_t)y) ? '1' : '0', file);
    fputc('\n', file);
  }
  fclose(file);
}
static void contact(int tip, int ring, unsigned ms) {
  run_ms(20U);
  fake_paddle_pins_set_tip_closed(tip);
  fake_paddle_pins_set_ring_closed(ring);
  run_ms(ms);
  fake_paddle_pins_set_tip_closed(false);
  fake_paddle_pins_set_ring_closed(false);
  run_ms(60U);
}
static void answer(int is_right) {
  static const button_event_t buttons[4] = {BUTTON_EVENT_MENU, BUTTON_EVENT_PREV, BUTTON_EVENT_NEXT,
                                            BUTTON_EVENT_ENTER};
  uint8_t choice = is_right ? item_right : (uint8_t)((item_right + 1U) % item_option_count);
  run_ms(600U);
  if (item_option_count == 4U) {
    tap(buttons[choice]);
    return;
  }
  while (choice-- != 0U) tap(BUTTON_EVENT_NEXT);
  tap(BUTTON_EVENT_ENTER);
}

/* Shows every reward screen, then goes on. A picture that did not change means that no reward is left. */
static void shot_rewards(const char* name) {
  for (int n = 0; n < 24; ++n) {
    char full[32];
    tap(BUTTON_EVENT_ENTER);
    if (!fake_player_is_running() || strcmp(fake_player_last_text(), "FB") != 0) return;
    snprintf(full, sizeof full, "%s%d", name, n);
    shot(full);
  }
}

int main(int argc, char** argv) {
  const int is_english = (argc > 2) && (strcmp(argv[2], "en") == 0);
  directory = (argc > 1) ? argv[1] : NULL;
  fake_iap_reset();
  fake_tick_reset(0U);
  fake_keyer_reset();
  fake_player_reset();
  fake_paddle_pins_reset();
  (void)settings_load();
  store_load();
  gfx_init();
  if (is_english) (void)settings_set(SETTINGS_ID_LANGUAGE, 1U);
  rng_seed(77U);
  app_init();
  run_ms(5U);
  shot("splash");
  run_ms(2600U);
  shot("home_continue");
  for (int n = 1; n < 9; ++n) {
    char name[16];
    tap(BUTTON_EVENT_NEXT);
    snprintf(name, sizeof name, "home_%d", n);
    shot(name);
  }
  tap(BUTTON_EVENT_NEXT);

  /* The introduction comes first and leads into lesson 1. */
  tap(BUTTON_EVENT_ENTER);
  for (int n = 0; n < 8; ++n) {
    char name[16];
    snprintf(name, sizeof name, "intro_%d", n);
    shot(name);
    if (n < 7) tap(BUTTON_EVENT_ENTER);
  }
  tap(BUTTON_EVENT_PREV);
  tap(BUTTON_EVENT_ENTER);

  /* The start asks for the key. Dit on the tip, dah on the ring: a paddle. */
  fake_paddle_pins_set_tip_closed(true); /* the enter button closes the tip contact of the key jack */
  tap(BUTTON_EVENT_ENTER);
  run_ms(90U);
  shot("detect_dit");
  fake_paddle_pins_set_tip_closed(false);
  run_ms(60U);
  contact(1, 0, 80U);
  shot("detect_dah");
  contact(0, 1, 250U);
  shot("detect_done");
  CHECK(store.key == STORE_KEY_PADDLE, "paddle, got %u", store.key);
  run_ms(1600U);
  shot("meet_A");
  CHECK(fake_player_is_running() && strcmp(fake_player_last_text(), "A") == 0, "the trainer plays A first");
  CHECK(!fake_keyer_is_running(), "the key rests during the playback");
  fake_player_finish();
  run_ms(5U);
  CHECK(fake_keyer_is_running() && fake_keyer_last_key_type() == KEYER_KEY_IAMBIC_B, "the key works after it");
  key_text("N");
  shot("meet_error");
  key_text("A");
  shot("meet_right");
  run_ms(1000U);
  CHECK(strcmp(item_text, "E") == 0, "E comes next, got %s", item_text);
  for (int n = 0; n < 3; ++n) {
    fake_player_finish();
    run_ms(5U);
    key_text(item_text);
    run_ms(1000U);
  }
  shot("result_meet");
  CHECK(store.stages[0] == 1U, "stage 1 passed: %02x", store.stages[0]);

  shot_rewards("reward_a");
  run_ms(600U);
  shot("listen_grid");
  CHECK(fake_player_last_wpm() == 20U && fake_player_last_eff_wpm() == 8U, "20/8 WPM");
  answer(0);
  shot("listen_wrong");
  tap(BUTTON_EVENT_ENTER);
  answer(1);
  shot("listen_right");
  run_ms(1000U);
  for (int n = 2; n < 16; ++n) {
    answer(1);
    run_ms(1000U);
  }
  shot("result_listen");
  CHECK((store.stages[0] & 2U) != 0U && store.best[0] == 93U, "93 %%: %u", store.best[0]);
  shot_rewards("reward_b");
  run_ms(5U);
  shot("send_char");
  for (int n = 0; n < 10; ++n) {
    key_text(item_text);
    run_ms(1000U);
  }
  CHECK((store.stages[0] & 4U) != 0U, "sending passed");
  shot_rewards("reward_c");
  run_ms(600U);
  shot("listen_words");
  for (int n = 0; n < 10; ++n) {
    answer(1);
    if (n == 0) shot("words_right");
    run_ms(1000U);
  }
  CHECK(store.stages[0] == 0x0FU, "lesson 1 complete");
  CHECK(game_stars(0U) == 3U && game_has_medal(GAME_MEDAL_LESSON) && game_has_medal(GAME_MEDAL_STREAK_10),
        "stars and medals");
  shot_rewards("reward_d");
  shot("home_rank");
  tap(BUTTON_EVENT_NEXT);
  tap(BUTTON_EVENT_ENTER);
  shot("list_lessons");
  tap(BUTTON_EVENT_ENTER);
  shot("list_stages");
  tap(BUTTON_EVENT_MENU);
  tap(BUTTON_EVENT_MENU);

  /* The progress survives a restart. */
  memset(&store, 0, sizeof store);
  store_load();
  CHECK(store.stages[0] == 0x0FU && store.key == STORE_KEY_PADDLE && strcmp(store.call, "PU2TQF") == 0, "restart");

  tap(BUTTON_EVENT_NEXT);
  tap(BUTTON_EVENT_ENTER);
  shot("list_practice");
  for (int row = 0; row < 8; ++row) {
    char name[24];
    for (int direction = 0; direction < 2; ++direction) {
      tap(BUTTON_EVENT_ENTER);
      if (row == 0 && direction == 0) shot("list_direction");
      if (direction == 1) tap(BUTTON_EVENT_NEXT);
      tap(BUTTON_EVENT_ENTER);
      run_ms(600U);
      snprintf(name, sizeof name, "practice_%d_%s", row, direction ? "send" : "listen");
      shot(name);
      if (direction == 0) {
        answer(1);
        snprintf(name, sizeof name, "practice_%d_answer", row);
        shot(name);
      } else {
        fake_keyer_push_event(KEYER_EVENT_DIT);
        fake_keyer_push_event(KEYER_EVENT_DIT);
        fake_keyer_push_event(KEYER_EVENT_DIT);
        fake_keyer_push_event(KEYER_EVENT_DAH);
        fake_keyer_push_event(KEYER_EVENT_DAH);
        fake_keyer_push_event(KEYER_EVENT_CHAR_GAP);
        run_ms(10U);
        snprintf(name, sizeof name, "practice_%d_error", row);
        shot(name);
      }
      tap(LONG(BUTTON_EVENT_MENU));
      CHECK(!fake_keyer_is_running() && !fake_player_is_running(), "leaving stops all sound");
      if (direction == 1) {
        tap(BUTTON_EVENT_PREV);
      }
      tap(BUTTON_EVENT_MENU);
    }
    tap(BUTTON_EVENT_NEXT);
  }
  tap(BUTTON_EVENT_MENU);
  tap(BUTTON_EVENT_NEXT);
  tap(BUTTON_EVENT_ENTER);
  shot("list_games");
  tap(BUTTON_EVENT_ENTER);
  run_ms(600U);
  shot("game_lives");
  for (int n = 0; n < 23; ++n) {
    answer(1);
    run_ms(1000U);
  }
  for (int n = 0; n < 3; ++n) {
    answer(0);
    shot(n ? "game_lives_wrong2" : "game_lives_wrong");
    tap(BUTTON_EVENT_ENTER);
  }
  shot("result_lives");
  CHECK(store.best_lives == 23U && game_has_medal(GAME_MEDAL_LIVES), "three lives: %u", store.best_lives);
  shot_rewards("reward_e");
  tap(LONG(BUTTON_EVENT_MENU));
  tap(BUTTON_EVENT_NEXT);
  tap(BUTTON_EVENT_ENTER);
  answer(0);
  run_ms(1100U);
  for (int n = 0; n < 22; ++n) {
    answer(1);
    if (n == 5) shot("game_blitz");
    run_ms(300U);
  }
  run_ms(40000U);
  shot("result_blitz");
  CHECK(store.best_blitz == 22U, "60 seconds: %u", store.best_blitz);
  shot_rewards("reward_f");
  tap(LONG(BUTTON_EVENT_MENU));
  tap(BUTTON_EVENT_NEXT);
  tap(BUTTON_EVENT_ENTER);
  for (int n = 0; n < 20; ++n) {
    answer(1);
    if (n == 4) shot("game_world");
    run_ms(1000U);
  }
  CHECK(game_country_count() >= 5U, "%u countries", game_country_count());
  shot_rewards("reward_g");
  tap(LONG(BUTTON_EVENT_MENU));
  tap(BUTTON_EVENT_NEXT);
  tap(BUTTON_EVENT_ENTER);
  for (int n = 0; n < 20; ++n) {
    answer(1);
    run_ms(1000U);
  }
  shot("result_speed");
  CHECK(store.top_speed == 27U, "20 right answers from 8 WPM: %u", store.top_speed);
  tap(BUTTON_EVENT_MENU);
  shot("list_games_records");
  tap(BUTTON_EVENT_MENU);

  /* All contacts from the first to the last step. */
  tap(BUTTON_EVENT_NEXT);
  tap(BUTTON_EVENT_ENTER);
  shot("list_qso");
  for (unsigned qso = 0; qso < CONTENT_QSO_COUNT; ++qso) {
    tap(BUTTON_EVENT_ENTER);
    for (unsigned step = content_qso_first[qso]; step < content_qso_first[qso + 1U]; ++step) {
      char name[24];
      snprintf(name, sizeof name, "qso_%02u", step);
      if (content_steps[step].is_mine) {
        shot(name);
        key_text(item_text);
        run_ms(1000U);
      } else {
        finish_playback();
        tap(BUTTON_EVENT_NEXT);
        shot(name);
        tap(BUTTON_EVENT_ENTER);
      }
    }
    if (qso == 0U) shot("qso_done");
    CHECK((store.qsos & (1U << qso)) != 0U, "QSO %u is in the log", qso);
    tap(BUTTON_EVENT_MENU);
    tap(BUTTON_EVENT_NEXT);
  }
  CHECK(game_has_medal(GAME_MEDAL_ALL_QSO), "all contacts");
  shot("list_qso_done");
  /* A skipped step gives no new log entry. */
  store.qsos = 0U;
  tap(BUTTON_EVENT_ENTER);
  for (int n = 0; n < 16; ++n) {
    finish_playback();
    tap(BUTTON_EVENT_NEXT);
    tap(BUTTON_EVENT_ENTER);
  }
  CHECK(store.qsos == 0U, "a skipped contact is not logged");
  shot("qso_skipped");
  tap(BUTTON_EVENT_MENU);
  tap(BUTTON_EVENT_MENU);

  tap(BUTTON_EVENT_NEXT);
  tap(BUTTON_EVENT_ENTER);
  key_text("CQ CQ DE PU2TQF K");
  fake_keyer_push_event(KEYER_EVENT_WORD_GAP);
  run_ms(3U);
  key_text("73");
  fake_keyer_push_event(KEYER_EVENT_DAH);
  fake_keyer_push_event(KEYER_EVENT_DIT);
  run_ms(5U);
  app_render();
  shot("free");
  tap(BUTTON_EVENT_NEXT);
  CHECK(settings_get(SETTINGS_ID_TX_WPM) == 13U && fake_keyer_last_wpm() == 13U, "live speed");
  tap(BUTTON_EVENT_MENU);

  store.weights[3] = 9U;
  store.weights[10] = 5U;
  store.weights[20] = 7U;
  tap(BUTTON_EVENT_NEXT);
  tap(BUTTON_EVENT_ENTER);
  for (int n = 0; n < 21; ++n) {
    char name[24];
    snprintf(name, sizeof name, "progress_%02d", n);
    shot(name);
    tap(BUTTON_EVENT_NEXT);
  }
  tap(BUTTON_EVENT_MENU);

  tap(BUTTON_EVENT_NEXT);
  tap(BUTTON_EVENT_ENTER);
  shot("list_reference");
  for (int n = 0; n < 5; ++n) {
    char name[24];
    tap(BUTTON_EVENT_ENTER);
    snprintf(name, sizeof name, "browse_%d", n);
    shot(name);
    for (int k = 0; k < 44; ++k) tap(BUTTON_EVENT_NEXT);
    if (n != 2) {
      snprintf(name, sizeof name, "browse_%d_last", n);
      tap(BUTTON_EVENT_PREV);
      shot(name);
    }
    tap(BUTTON_EVENT_ENTER);
    tap(BUTTON_EVENT_MENU);
    tap(BUTTON_EVENT_NEXT);
  }
  tap(BUTTON_EVENT_MENU);

  tap(BUTTON_EVENT_NEXT);
  tap(BUTTON_EVENT_ENTER);
  shot("settings");
  tap(BUTTON_EVENT_ENTER);
  tap(BUTTON_EVENT_NEXT);
  shot("settings_english");
  CHECK(settings_get(SETTINGS_ID_LANGUAGE) == 1U, "English");
  tap(BUTTON_EVENT_ENTER);
  tap(BUTTON_EVENT_NEXT);
  tap(BUTTON_EVENT_ENTER);
  shot("call");
  tap(BUTTON_EVENT_NEXT);
  CHECK(strcmp(store.call, "QU2TQF") == 0, "callsign %s", store.call);
  tap(BUTTON_EVENT_PREV);
  tap(BUTTON_EVENT_MENU);
  /* A second detection: short and long on the tip is a straight key; a closed ring is a mono plug. */
  tap(BUTTON_EVENT_NEXT);
  tap(BUTTON_EVENT_ENTER);
  contact(1, 0, 90U);
  contact(1, 0, 300U);
  CHECK(store.key == STORE_KEY_STRAIGHT, "straight key");
  run_ms(1600U);
  tap(BUTTON_EVENT_ENTER);
  contact(0, 1, 90U);
  contact(1, 0, 300U);
  CHECK(store.key == STORE_KEY_PADDLE_SWAPPED, "swapped paddle");
  shot("detect_swapped");
  run_ms(1600U);
  tap(BUTTON_EVENT_ENTER);
  contact(0, 1, 1500U);
  CHECK(store.key == STORE_KEY_STRAIGHT, "mono plug");
  run_ms(1600U);
  for (int n = 0; n < 12; ++n) tap(BUTTON_EVENT_NEXT);
  shot("settings_last");
  tap(BUTTON_EVENT_ENTER);
  shot("about");
  tap(BUTTON_EVENT_MENU);
  tap(BUTTON_EVENT_PREV);
  tap(BUTTON_EVENT_ENTER);
  shot("confirm");
  tap(BUTTON_EVENT_ENTER);
  CHECK(store.stages[0] == 0U && store.xp == 0U && game_medal_count() == 0U && store.key == STORE_KEY_STRAIGHT,
        "reset keeps the key");
  tap(BUTTON_EVENT_MENU);
  settings_load();
  CHECK(settings_get(SETTINGS_ID_LANGUAGE) == 1U, "the language is saved");

  /* Auto: a straight key becomes a paddle when the ring closes. */
  tap(BUTTON_EVENT_PREV);
  tap(BUTTON_EVENT_PREV);
  tap(BUTTON_EVENT_PREV);
  tap(BUTTON_EVENT_ENTER);
  CHECK(fake_keyer_last_key_type() == KEYER_KEY_STRAIGHT, "straight");
  fake_paddle_pins_set_ring_closed(true);
  run_ms(5U);
  CHECK(fake_keyer_last_key_type() == KEYER_KEY_IAMBIC_B, "the paddle takes over");
  return (failures == 0) ? 0 : 1;
}
