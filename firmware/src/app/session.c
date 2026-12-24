/*
 * SPDX-FileCopyrightText: 2026 Fernando Azevedo PU2TQF
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "app/session.h"

#include <stddef.h>

#include "app/content.h"
#include "app/game.h"
#include "app/item.h"
#include "app/keyin.h"
#include "app/say.h"
#include "app/store.h"
#include "app/text.h"
#include "app/ui.h"
#include "cw/morse.h"
#include "settings/settings.h"
#include "sidetone/sidetone.h"
#include "tick/tick.h"
#include "util/rng.h"

#define KIND_QSO 4U

#define PHASE_ASK 0U
#define PHASE_RIGHT 1U /* short praise, then the next item */
#define PHASE_WRONG 2U /* shows and plays the answer until a tap */
#define PHASE_RESULT 3U
#define PHASE_REWARD 4U /* one new medal or rank per screen */

#define RIGHT_MS 900U
#define START_MS 500U
#define PASS_PERCENT 80U
#define GREAT_PERCENT 95U
#define ITEMS_LISTEN 16U
#define ITEMS_SEND 10U
#define ITEMS_WORDS 10U
#define ITEMS_PRACTICE 20U
#define ANSWER_MS_MAX 9900U
#define SPEED_MIN 5U
#define SPEED_MAX 50U
#define BIG_CHARS 15U
#define HUGE_CHARS 7U
#define DOTS_Y 49U
#define LIVES_COUNT 3U
#define LIVES_PER_SPEED 5U /* right answers for one more WPM */
#define BLITZ_MS 60000U
#define BLITZ_RIGHT_MS 250U
#define BLITZ_WRONG_MS 1000U
#define ENDLESS_ITEMS 250U
#define STREAK_SHOWN 3U
#define TROPHY_ICON 6U
#define LIVES_TEXT "+++"
#define ERROR_CODE_Y 39U

static MEM_XDATA uint8_t s_kind;
static MEM_XDATA uint8_t s_lesson;
static MEM_XDATA uint8_t s_source;
static MEM_XDATA uint8_t s_game;
static MEM_XDATA uint8_t s_lives;
static MEM_XDATA uint8_t s_qso;
static MEM_XDATA uint8_t s_reward;
static MEM_XDATA uint8_t s_seconds; /* seconds left in the 60 second game */
static MEM_XDATA uint16_t s_game_since;
static MEM_XDATA bool s_is_game_over;
static MEM_XDATA bool s_is_skipped;
static MEM_XDATA bool s_is_record;
static MEM_XDATA bool s_is_dirty; /* points that the EEPROM does not have */
static MEM_XDATA uint8_t s_phase;
static MEM_XDATA uint8_t s_total;
static MEM_XDATA uint8_t s_number; /* items finished */
static MEM_XDATA uint8_t s_right;
static MEM_XDATA uint8_t s_percent;
static MEM_XDATA uint8_t s_cursor;
static MEM_XDATA uint8_t s_answer;
static MEM_XDATA uint8_t s_wpm;
static MEM_XDATA uint8_t s_eff_wpm;
static MEM_XDATA uint8_t s_top_speed;
static MEM_XDATA uint8_t s_position; /* next character to key */
static MEM_XDATA char s_got;
static MEM_XDATA bool s_has_error;
static MEM_XDATA bool s_is_hint;
static MEM_XDATA bool s_is_redraw;
static MEM_XDATA bool s_is_key_on;
static MEM_XDATA bool s_is_key_wanted; /* the key starts when the playback ends */
static MEM_XDATA bool s_is_saved;
static MEM_XDATA bool s_is_waiting; /* a pause before the first sound */
static MEM_XDATA uint16_t s_since;
static MEM_XDATA uint16_t s_asked_at;
static MEM_XDATA uint32_t s_answer_ms;
static MEM_XDATA uint8_t s_step; /* QSO step */
static MEM_XDATA uint8_t s_step_end;
static MEM_XDATA bool s_is_text_shown;
static MEM_XDATA char one_char[2];
static MEM_XDATA uint8_t work;
static MEM_XDATA uint8_t event_code;
static MEM_XDATA bool event_is_long;

static void key_off(void) {
  if (s_is_key_on) {
    keyin_stop();
    s_is_key_on = false;
  }
  s_is_key_wanted = false;
}

static void key_on(void) {
  if (!s_is_key_on) {
    keyin_start();
    s_is_key_on = true;
  }
  keyin_flush();
}

/* The player and the keyer share the sidetone, so the key rests while the trainer plays. */
static void play_item(void) {
  const bool is_key_back = s_is_key_on || s_is_key_wanted;
  key_off();
  s_is_key_wanted = is_key_back;
  sidetone_set_tone_hz(settings_get(SETTINGS_ID_TONE_HZ));
  say_start(item_text, s_wpm, s_eff_wpm);
  s_asked_at = tick_now();
}

static bool is_endless(void) { return (s_game == SESSION_GAME_LIVES) || (s_game == SESSION_GAME_BLITZ); }

static bool is_send_kind(void) { return s_kind == SESSION_SEND; }

static bool is_grid(void) { return item_option_count == ITEM_OPTION_MAX; }

static void skip_spaces(void) {
  while (item_text[s_position] == ' ') {
    ++s_position;
  }
}

static void begin_keying(void) {
  s_position = 0U;
  s_got = ' ';
  s_is_hint = false;
  if (settings_get(SETTINGS_ID_SHOW_CW_CODE) != 0U) {
    s_is_hint = true;
  }
  key_on();
}

static void ask_next(void) {
  s_phase = PHASE_ASK;
  s_has_error = false;
  s_cursor = 0U;
  s_is_redraw = true;
  if (s_kind == SESSION_MEET) {
    item_text[0] = content_lessons[s_lesson].chars[s_number];
    item_text[1] = '\0';
    begin_keying();
    play_item();
    return;
  }
  item_make();
  if (is_send_kind()) {
    begin_keying();
    return;
  }
  s_is_waiting = true;
  s_since = tick_now();
}

static void load_step(void) {
  for (work = 0U; content_steps[s_step].text[work] != '\0'; ++work) {
    item_text[work] = content_steps[s_step].text[work];
  }
  item_text[work] = '\0';
  item_expand(item_text);
  s_phase = PHASE_ASK;
  s_is_text_shown = false;
  s_is_redraw = true;
  if (content_steps[s_step].is_mine != 0U) {
    begin_keying();
  } else {
    key_off();
    play_item();
  }
}

static void reset_session(void) {
  s_number = 0U;
  s_right = 0U;
  s_top_speed = 0U;
  s_answer_ms = 0UL;
  s_is_key_on = false;
  s_is_key_wanted = false;
  s_is_waiting = false;
  s_is_saved = true;
  s_lives = LIVES_COUNT;
  s_seconds = (uint8_t)(BLITZ_MS / 1000U);
  s_game_since = tick_now();
  s_is_game_over = false;
  s_is_skipped = false;
  s_is_record = false;
  game_begin();
  s_wpm = (uint8_t)settings_get(SETTINGS_ID_RX_WPM);
  s_eff_wpm = (uint8_t)settings_get(SETTINGS_ID_RX_EFF_WPM);
}

void session_start_lesson(uint8_t lesson, MEM_XDATA uint8_t stage) {
  s_kind = stage;
  s_game = SESSION_GAME_NONE;
  s_lesson = lesson;
  s_source = ITEM_SRC_LESSON_ITEMS;
  s_total = ITEMS_WORDS;
  if (stage == SESSION_MEET) {
    s_total =
        (uint8_t)(content_known_count(lesson) - ((lesson == 0U) ? 0U : content_known_count((uint8_t)(lesson - 1U))));
  } else if (stage == SESSION_LISTEN) {
    s_source = ITEM_SRC_LESSON_CHARS;
    s_total = ITEMS_LISTEN;
  } else if (stage == SESSION_SEND) {
    s_total = ITEMS_SEND;
    if (lesson < CONTENT_LETTER_LESSONS) {
      s_source = ITEM_SRC_LESSON_CHARS;
    }
  }
}

void session_start_practice(uint8_t source, MEM_XDATA bool is_send) {
  s_game = SESSION_GAME_NONE;
  s_kind = is_send ? SESSION_SEND : SESSION_LISTEN;
  s_lesson = SESSION_NO_LESSON;
  s_source = source;
  s_total = ITEMS_PRACTICE;
}

void session_start_game(uint8_t game) {
  session_start_practice(ITEM_SRC_CHARS, false);
  s_game = game;
  if (game == SESSION_GAME_WORLD) {
    s_source = ITEM_SRC_CALLS;
  } else if (game == SESSION_GAME_SPEED) {
    s_source = ITEM_SRC_SPEED;
  } else {
    s_total = ENDLESS_ITEMS;
  }
}

void session_start_qso(uint8_t qso) {
  s_kind = KIND_QSO;
  s_source = ITEM_SRC_LESSON_ITEMS;
  s_game = SESSION_GAME_NONE;
  s_qso = qso;
  s_lesson = SESSION_NO_LESSON;
  s_step = content_qso_first[qso];
  s_step_end = content_qso_first[(uint8_t)(qso + 1U)];
  s_total = (uint8_t)(s_step_end - s_step);
}

bool session_uses_key(void) { return (s_kind == SESSION_MEET) || (s_kind == SESSION_SEND) || (s_kind == KIND_QSO); }

void session_run(void) {
  reset_session();
  buttons_set_tap_mode(true);
  if (s_kind == KIND_QSO) {
    item_new_dx();
    load_step();
    return;
  }
  if (s_kind != SESSION_MEET) {
    item_begin(s_source, s_lesson);
  }
  ask_next();
}

static bool is_new_best(uint8_t value, MEM_XDATA uint8_t best) {
  if (value > best) {
    s_is_record = true;
    return true;
  }
  return false;
}

static void save(void) {
  game_evaluate();
  s_is_saved = store_save();
  s_is_dirty = !s_is_saved;
}

static void finish(void) {
  key_off();
  say_stop();
  s_phase = PHASE_RESULT;
  s_is_redraw = true;
  s_percent = 100U;
  if ((s_kind != SESSION_MEET) && (s_kind != KIND_QSO) && !is_endless()) {
    s_percent = (uint8_t)((uint16_t)(100U * s_right) / s_total);
  }
  if (s_lesson != SESSION_NO_LESSON) {
    if (s_percent >= PASS_PERCENT) {
      store.stages[s_lesson] |= (uint8_t)(1U << s_kind);
    }
    if (((s_kind == SESSION_LISTEN) || (s_kind == SESSION_WORDS)) && (s_percent > store.best[s_lesson])) {
      store.best[s_lesson] = s_percent;
    }
  }
  if ((s_percent == 100U) && ((s_kind == SESSION_LISTEN) || is_send_kind() || (s_kind == SESSION_WORDS)) &&
      !is_endless()) {
    game_award(GAME_MEDAL_PERFECT);
  }
  if ((s_kind == KIND_QSO) && !s_is_skipped) {
    store.qsos |= (uint8_t)(1U << s_qso);
    game_add_country(item_country);
  }
  if (is_new_best(s_top_speed, store.top_speed)) {
    store.top_speed = s_top_speed;
  }
  if ((s_game == SESSION_GAME_LIVES) && is_new_best(s_right, store.best_lives)) {
    store.best_lives = s_right;
  }
  if ((s_game == SESSION_GAME_BLITZ) && is_new_best(s_right, store.best_blitz)) {
    store.best_blitz = s_right;
  }
  save();
}

static void next_item(void) {
  ++s_number;
  if (s_kind == KIND_QSO) {
    ++s_step;
    if (s_step == s_step_end) {
      finish();
    } else {
      load_step();
    }
    return;
  }
  if ((s_number >= s_total) || s_is_game_over) {
    finish();
  } else {
    ask_next();
  }
}

/* The first answer of an item counts for the score, the adaptive choice and the speed challenge. */
static void score(MEM_XDATA bool is_right) {
  s_is_dirty = true;
  game_answer(is_right, is_send_kind());
  if (is_right) {
    ++s_right;
    if (s_game == SESSION_GAME_WORLD) {
      game_add_country(item_country);
    } else if ((s_game == SESSION_GAME_LIVES) && ((s_right % LIVES_PER_SPEED) == 0U) && (s_wpm < SPEED_MAX)) {
      ++s_wpm;
    }
  } else if (s_game == SESSION_GAME_LIVES) {
    --s_lives;
    if (s_lives == 0U) {
      s_is_game_over = true;
    }
  }
  if (item_char_index != ITEM_NO_CHAR) {
    store_note_answer(item_char_index, is_right);
  }
  if (s_source != ITEM_SRC_SPEED) {
    return;
  }
  if (is_right) {
    if (s_eff_wpm > s_top_speed) {
      s_top_speed = s_eff_wpm;
    }
    if (s_eff_wpm < SPEED_MAX) {
      ++s_eff_wpm;
    }
  } else if (s_eff_wpm > SPEED_MIN) {
    --s_eff_wpm;
  }
  if (s_wpm < s_eff_wpm) {
    s_wpm = s_eff_wpm;
  }
}

static void answer(uint8_t choice) {
  static MEM_XDATA uint16_t elapsed;

  s_answer = choice;
  elapsed = tick_elapsed_since(s_asked_at);
  s_answer_ms += (elapsed > ANSWER_MS_MAX) ? ANSWER_MS_MAX : elapsed;
  say_stop();
  s_is_waiting = false;
  s_is_redraw = true;
  s_since = tick_now();
  if (choice == item_right) {
    s_phase = PHASE_RIGHT;
    score(true);
  } else {
    s_phase = PHASE_WRONG;
    score(false);
    if (s_game != SESSION_GAME_BLITZ) {
      play_item();
    }
  }
}

static void handle_listen(void) {
  if (s_phase == PHASE_WRONG) {
    if (event_is_long && (event_code == BUTTON_EVENT_ENTER)) {
      play_item();
    } else if (!event_is_long) {
      say_stop();
      next_item();
    }
    return;
  }
  if (s_phase != PHASE_ASK) {
    return;
  }
  if (event_is_long) {
    if (event_code == BUTTON_EVENT_ENTER) {
      s_is_waiting = false;
      play_item();
    }
    return;
  }
  if (is_grid()) {
    /* Buttons left to right: menu 0, prev 1, next 2, enter 3. */
    if (event_code == BUTTON_EVENT_MENU) {
      answer(0U);
    } else if (event_code == BUTTON_EVENT_PREV) {
      answer(1U);
    } else if (event_code == BUTTON_EVENT_NEXT) {
      answer(2U);
    } else {
      answer(3U);
    }
    return;
  }
  if (event_code == BUTTON_EVENT_ENTER) {
    answer(s_cursor);
  } else if (event_code == BUTTON_EVENT_NEXT) {
    s_cursor = (s_cursor == (ITEM_LIST_OPTIONS - 1U)) ? 0U : (uint8_t)(s_cursor + 1U);
    s_is_redraw = true;
  } else if (event_code == BUTTON_EVENT_PREV) {
    s_cursor = (s_cursor == 0U) ? (ITEM_LIST_OPTIONS - 1U) : (uint8_t)(s_cursor - 1U);
    s_is_redraw = true;
  }
}

static bool is_my_step(void) { return content_steps[s_step].is_mine != 0U; }

bool session_handle(button_event_t event) {
  event_code = BUTTON_EVENT_CODE(event);
  event_is_long = false;
  if ((event & BUTTON_EVENT_LONG_FLAG) != 0U) {
    event_is_long = true;
  }
  rng_mix(tick_now());
  if (event_code == BUTTON_EVENT_MENU) {
    const bool is_answer = (s_phase < PHASE_RESULT) && !session_uses_key() && (is_grid() || (s_phase == PHASE_WRONG));
    if (event_is_long || !is_answer) {
      return true;
    }
  }
  if (s_phase >= PHASE_RESULT) {
    if ((event_code != BUTTON_EVENT_ENTER) || event_is_long) {
      return false;
    }
    say_stop();
    s_reward = game_pop_reward();
    if (s_reward != GAME_REWARD_NONE) {
      s_phase = PHASE_REWARD;
      s_is_redraw = true;
      item_text[0] = 'F';
      item_text[1] = 'B';
      item_text[2] = '\0';
      play_item();
      return false;
    }
    if ((s_lesson == SESSION_NO_LESSON) || (s_percent < PASS_PERCENT)) {
      if (s_kind == KIND_QSO) {
        return true;
      }
      session_run();
      return false;
    }
    /* The next stage of the lesson, then back to the list. */
    if (s_kind == SESSION_WORDS) {
      return true;
    }
    session_start_lesson(s_lesson, (uint8_t)(s_kind + 1U));
    session_run();
    return false;
  }
  if (!session_uses_key()) {
    handle_listen();
    return false;
  }
  if (event_code == BUTTON_EVENT_PREV) {
    play_item();
  } else if (event_code == BUTTON_EVENT_NEXT) {
    if (is_send_kind() && (s_phase == PHASE_ASK) && !s_has_error) {
      score(false);
    }
    if ((s_kind == KIND_QSO) && !is_my_step()) {
      s_is_text_shown = true;
      s_is_redraw = true;
    } else {
      s_is_skipped = true;
      say_stop();
      next_item();
    }
  } else if ((s_kind == KIND_QSO) && !is_my_step()) {
    say_stop();
    next_item();
  }
  return false;
}

/* Compares one keyed character with the text. */
static void check_keyed(void) {
  s_got = keyin_char();
  s_is_redraw = true;
  if (s_got == item_text[s_position]) {
    ++s_position;
    skip_spaces();
    if (item_text[s_position] != '\0') {
      return;
    }
    s_phase = PHASE_RIGHT;
    s_since = tick_now();
    if (!is_send_kind()) {
      s_is_dirty = true;
      game_answer(true, true);
    } else if (!s_has_error) {
      score(true);
    }
    return;
  }
  if (is_send_kind() && !s_has_error) {
    score(false);
  }
  s_has_error = true;
  s_is_hint = true;
}

static void poll_blitz(void) {
  static MEM_XDATA uint16_t elapsed;

  elapsed = tick_elapsed_since(s_game_since);
  if (elapsed >= BLITZ_MS) {
    s_is_waiting = false;
    finish();
    return;
  }
  elapsed = (uint16_t)((BLITZ_MS - elapsed) / 1000U);
  if ((uint8_t)elapsed != s_seconds) {
    s_seconds = (uint8_t)elapsed;
    s_is_redraw = true;
  }
  if ((s_phase == PHASE_WRONG) && (tick_elapsed_since(s_since) >= BLITZ_WRONG_MS)) {
    next_item();
  }
}

bool session_poll(void) {
  bool result;

  say_poll();
  if (s_is_key_wanted && !say_is_busy()) {
    s_is_key_wanted = false;
    key_on();
  }
  if (s_is_waiting && (tick_elapsed_since(s_since) >= START_MS)) {
    s_is_waiting = false;
    play_item();
  }
  if (s_is_key_on && (keyin_poll() == KEYIN_CHAR) && (s_phase == PHASE_ASK)) {
    check_keyed();
  }
  if ((s_phase == PHASE_RIGHT) &&
      (tick_elapsed_since(s_since) >= ((s_game == SESSION_GAME_BLITZ) ? BLITZ_RIGHT_MS : RIGHT_MS))) {
    next_item();
  }
  if ((s_game == SESSION_GAME_BLITZ) && (s_phase < PHASE_RESULT)) {
    poll_blitz();
  }
  result = s_is_redraw;
  s_is_redraw = false;
  return result;
}

void session_leave(void) {
  key_off();
  say_stop();
  sidetone_set_on(false);
  buttons_set_tap_mode(false);
  if (s_is_dirty) {
    save();
  }
}

/* "3/16" at the right of the title. */
static const char* counter(void) {
  static MEM_XDATA char text[8];
  static MEM_XDATA uint8_t length;
  const char* number;

  length = 0U;
  number = ui_number((uint16_t)(s_number + ((s_number < s_total) ? 1U : 0U)));
  while (*number != '\0') {
    text[length] = *number;
    ++length;
    ++number;
  }
  text[length] = '/';
  ++length;
  number = ui_number(s_total);
  while (*number != '\0') {
    text[length] = *number;
    ++length;
    ++number;
  }
  text[length] = '\0';
  return text;
}

static void render_header(const char* title) {
  if (s_game == SESSION_GAME_LIVES) {
    ui_header(title, ui_number(s_right));
    (void)ui_text(ui_text(66U, 0U, text_get(TXT_LIVES), UI_INVERTED) + 3U, 0U,
                  &LIVES_TEXT[(uint8_t)(LIVES_COUNT - s_lives)], UI_INVERTED);
    ui_bar(0U, 9U, 128U, (uint8_t)(s_right % LIVES_PER_SPEED), LIVES_PER_SPEED);
  } else if (s_game == SESSION_GAME_BLITZ) {
    ui_header(title, ui_number(s_right));
    (void)ui_text(ui_text(80U, 0U, ui_number(s_seconds), UI_INVERTED), 0U, " s", UI_INVERTED);
    ui_bar(0U, 9U, 128U, s_seconds, (uint8_t)(BLITZ_MS / 1000U));
  } else {
    ui_header(title, counter());
    ui_bar(0U, 9U, 128U, s_number, s_total);
  }
}

/* "+9 XP   5 in a row" in the hint row, which has no button now. */
static void render_points(void) {
  static MEM_XDATA uint8_t x;

  x = ui_text(4U, UI_HINT_Y, "+", UI_NORMAL);
  x = ui_text(x, UI_HINT_Y, ui_number(game_points), UI_NORMAL);
  (void)ui_text(x, UI_HINT_Y, " XP", UI_NORMAL);
  if (game_streak >= STREAK_SHOWN) {
    x = ui_text(62U, UI_HINT_Y, ui_number(game_streak), UI_NORMAL);
    (void)ui_text((uint8_t)(x + 4U), UI_HINT_Y, text_get(TXT_STREAK), UI_NORMAL);
  }
}

/* The largest font that fits. */
static void render_text(void) {
  work = ui_length(item_text);
  if (work <= HUGE_CHARS) {
    ui_huge(2U, item_text);
  } else if (work <= BIG_CHARS) {
    ui_big(22U, item_text);
  } else {
    ui_wrap(20U, item_text);
  }
}

static void render_list(void) {
  for (work = 0U; work < ITEM_LIST_OPTIONS; ++work) {
    const uint8_t y = (uint8_t)(19U + (uint8_t)(work * 11U));
    if (work == s_cursor) {
      (void)ui_text(0U, y, ">", UI_NORMAL);
      (void)ui_text(6U, y, item_options[work], UI_INVERTED);
    } else {
      (void)ui_text(6U, y, item_options[work], UI_NORMAL);
    }
  }
  ui_hints(text_get(TXT_EXIT), "^", "v", text_get(TXT_OK));
}

static void render_listen(void) {
  if (s_phase == PHASE_ASK) {
    render_header(text_get(TXT_LISTEN_ASK));
    if (!is_grid()) {
      render_list();
      return;
    }
    ui_center(20U, text_get(TXT_HOLD_HINT), UI_NORMAL);
    for (work = 0U; work < ITEM_OPTION_MAX; ++work) {
      ui_big_slot(work, 36U, item_options[work]);
    }
    ui_hints("1", "2", "3", "4");
    return;
  }
  render_header(text_get((s_phase == PHASE_RIGHT) ? TXT_RIGHT : TXT_WAS));
  render_text();
  if (item_meaning != NULL) {
    ui_center(47U, item_meaning, UI_NORMAL);
  } else if (is_grid()) {
    ui_code(DOTS_Y, morse_encode(item_text[0]));
  }
  if (s_phase == PHASE_RIGHT) {
    render_points();
  }
  if (s_phase == PHASE_WRONG) {
    if (item_meaning == NULL) {
      ui_hint(0U, item_options[s_answer], UI_NORMAL);
    }
    ui_hint(3U, text_get(TXT_NEXT), UI_NORMAL);
  }
}

/* What the user keyed, or the code of the character to key. */
static void render_keying(void) {
  if (s_has_error && (s_phase == PHASE_ASK)) {
    one_char[0] = (s_got == MORSE_CHAR_UNKNOWN) ? '*' : s_got;
    one_char[1] = '\0';
    (void)ui_text(ui_text(2U, 47U, text_get(TXT_YOU_SENT), UI_NORMAL) + 3U, 47U, one_char, UI_INVERTED);
  }
  if (s_is_hint && (s_phase == PHASE_ASK)) {
    /* Phrases need the letter too: the code alone does not say where the user is. */
    if (item_text[1] != '\0') {
      one_char[0] = item_text[s_position];
      one_char[1] = '\0';
      ui_right(47U, one_char, UI_INVERTED);
    }
    /* After an error the row of the code shows what the user sent, so the code moves up. */
    ui_code(s_has_error ? ERROR_CODE_Y : DOTS_Y, morse_encode(item_text[s_position]));
  }
}

/* One line under text of 8 x 16 or 16 x 32: the characters that are done. */
static void render_done_bar(void) {
  work = ui_length(item_text);
  if (item_text[1] != '\0') {
    ui_bar(24U, 41U, 80U, s_position, work);
  }
}

static const char* phonetic_name(void) {
  if ((item_text[0] >= 'A') && (item_text[0] <= 'Z')) {
    return content_phonetic[(uint8_t)(item_text[0] - 'A')];
  }
  return text_get(TXT_MEET_TRY);
}

static void render_send(void) {
  if (s_kind == SESSION_MEET) {
    render_header((s_phase == PHASE_RIGHT) ? text_get(TXT_RIGHT) : phonetic_name());
  } else {
    render_header(text_get((s_phase == PHASE_RIGHT) ? TXT_RIGHT : TXT_SEND_ASK));
  }
  if (((item_text[1] != '\0') || (s_has_error && (s_phase == PHASE_ASK))) && (ui_length(item_text) <= BIG_CHARS)) {
    ui_big(20U, item_text);
  } else {
    render_text();
  }
  if (!s_has_error) {
    render_done_bar();
  }
  render_keying();
  if ((s_phase == PHASE_RIGHT) && !s_has_error) {
    render_points();
    return;
  }
  ui_hints(text_get(TXT_EXIT), text_get(TXT_HEAR), text_get(TXT_SKIP), text_get(TXT_KEY));
}

static void render_qso(void) {
  render_header(text_get(is_my_step() ? TXT_QSO_YOUR_TURN : TXT_QSO_LISTEN));
  ui_center(16U, text_pick(content_steps[s_step].en, content_steps[s_step].pt), UI_NORMAL);
  if (is_my_step()) {
    ui_wrap(26U, item_text);
    render_keying();
    ui_hints(text_get(TXT_EXIT), text_get(TXT_HEAR), text_get(TXT_SKIP), text_get(TXT_KEY));
    return;
  }
  if (s_is_text_shown) {
    ui_wrap(30U, item_text);
    ui_hints(text_get(TXT_EXIT), text_get(TXT_HEAR), UI_NONE, text_get(TXT_NEXT));
  } else {
    ui_big(30U, "? ? ?");
    ui_hints(text_get(TXT_EXIT), text_get(TXT_HEAR), text_get(TXT_TEXT), text_get(TXT_NEXT));
  }
}

/* Seconds with one decimal: "2.4 s". */
static void render_seconds(void) {
  static MEM_XDATA uint16_t tenths;
  static MEM_XDATA uint8_t x;

  tenths = (uint16_t)((uint32_t)(s_answer_ms / s_number) / 100UL);
  x = ui_text(8U, 46U, text_get(TXT_RES_TIME), UI_NORMAL);
  x = ui_text((uint8_t)(x + 5U), 46U, ui_number((uint16_t)(tenths / 10U)), UI_NORMAL);
  x = ui_text(x, 46U, ".", UI_NORMAL);
  x = ui_text(x, 46U, ui_number((uint16_t)(tenths % 10U)), UI_NORMAL);
  (void)ui_text(x, 46U, " s", UI_NORMAL);
}

static void render_result(void) {
  static MEM_XDATA char text[6];
  static MEM_XDATA uint8_t x;
  const char* number;

  ui_header(text_get(TXT_RESULT), UI_NONE);
  x = ui_text(86U, 0U, "+", UI_INVERTED);
  x = ui_text(x, 0U, ui_number(game_session_points()), UI_INVERTED);
  (void)ui_text(x, 0U, " XP", UI_INVERTED);
  if (s_kind == KIND_QSO) {
    ui_big(18U, "73!");
    ui_center(38U, text_get(s_is_skipped ? TXT_QSO_SKIPPED : TXT_QSO_DONE), UI_NORMAL);
  } else if (is_endless()) {
    ui_big(14U, ui_number(s_right));
    ui_center(31U, text_get(TXT_POINTS), UI_NORMAL);
    if (s_is_record) {
      ui_center(43U, text_get(TXT_NEW_RECORD), UI_INVERTED);
    } else {
      x = ui_text(34U, 43U, text_get(TXT_RECORD), UI_NORMAL);
      (void)ui_text((uint8_t)(x + 5U), 43U,
                    ui_number((s_game == SESSION_GAME_LIVES) ? store.best_lives : store.best_blitz), UI_NORMAL);
    }
  } else {
    number = ui_number(s_percent);
    for (work = 0U; number[work] != '\0'; ++work) {
      text[work] = number[work];
    }
    text[work] = '%';
    text[(uint8_t)(work + 1U)] = '\0';
    ui_big(11U, text);
    ui_bar(14U, 28U, 100U, s_percent, 100U);
    work = TXT_RES_AGAIN;
    if (s_percent >= GREAT_PERCENT) {
      work = TXT_RES_GREAT;
    } else if (s_percent >= PASS_PERCENT) {
      work = TXT_RES_GOOD;
    }
    ui_center(36U, text_get(work), UI_NORMAL);
    if (s_source == ITEM_SRC_SPEED) {
      x = ui_text(14U, 46U, text_get(TXT_RES_SPEED), UI_NORMAL);
      (void)ui_text((uint8_t)(x + 5U), 46U, ui_number(s_top_speed), UI_NORMAL);
    } else if (!session_uses_key()) {
      render_seconds();
    }
  }
  if (!s_is_saved) {
    ui_center(46U, text_get(TXT_NOT_SAVED), UI_INVERTED);
  }
  ui_hints(text_get(TXT_BACK), UI_NONE, UI_NONE, text_get(TXT_NEXT));
}

static void render_reward(void) {
  ui_icon(52U, 2U, TROPHY_ICON);
  if (s_reward == GAME_REWARD_RANK) {
    ui_header(text_get(TXT_NEW_RANK), UI_NONE);
    work = game_rank();
    ui_big(40U, text_pick(content_ranks[work][0], content_ranks[work][1]));
  } else {
    ui_header(text_get(TXT_NEW_MEDAL), UI_NONE);
    ui_center(41U, text_pick(content_medals[s_reward].en, content_medals[s_reward].pt), UI_INVERTED);
  }
  ui_hint(3U, text_get(TXT_NEXT), UI_NORMAL);
}

void session_render(void) {
  if (s_phase == PHASE_REWARD) {
    render_reward();
  } else if (s_phase == PHASE_RESULT) {
    render_result();
  } else if (s_kind == KIND_QSO) {
    render_qso();
  } else if (session_uses_key()) {
    render_send();
  } else {
    render_listen();
  }
}
