/*
 * SPDX-FileCopyrightText: 2026 Fernando Azevedo PU2TQF
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "app/app.h"

#include <stddef.h>
#include <stdint.h>

#include "app/content.h"
#include "app/game.h"
#include "app/item.h"
#include "app/keyin.h"
#include "app/say.h"
#include "app/session.h"
#include "app/store.h"
#include "app/text.h"
#include "app/ui.h"
#include "backlight/backlight.h"
#include "cw/morse.h"
#include "lcd/lcd.h"
#include "settings/settings.h"
#include "sidetone/sidetone.h"
#include "tick/tick.h"
#include "util/rng.h"
#include "version.h"

#define SCREEN_SPLASH 0U
#define SCREEN_HOME 1U
#define SCREEN_LIST 2U
#define SCREEN_SESSION 3U
#define SCREEN_FREE 4U
#define SCREEN_BROWSE 5U
#define SCREEN_DETECT 6U
#define SCREEN_CALL 7U
#define SCREEN_ABOUT 8U
#define SCREEN_CONFIRM 9U
#define SCREEN_INTRO 10U
#define SCREEN_PROGRESS 11U

#define LIST_LESSONS 0U
#define LIST_STAGES 1U
#define LIST_PRACTICE 2U
#define LIST_DIRECTION 3U
#define LIST_REFERENCE 4U
#define LIST_QSO 5U
#define LIST_SETTINGS 6U
#define LIST_GAMES 7U
#define LIST_COUNT 8U

#define HOME_CONTINUE 0U
#define HOME_LESSONS 1U
#define HOME_PRACTICE 2U
#define HOME_GAMES 3U
#define HOME_QSO 4U
#define HOME_FREE 5U
#define HOME_PROGRESS 6U
#define HOME_REFERENCE 7U
#define HOME_SETTINGS 8U
#define HOME_COUNT 9U

#define BROWSE_MORSE 0U
#define BROWSE_ABBR 1U
#define BROWSE_QCODE 2U
#define BROWSE_WORLD 3U
#define BROWSE_COUNTRY 4U
#define HUGE_CHARS 7U

/* Pages of the progress screen; the medals follow. */
#define PROGRESS_RANK 0U
#define PROGRESS_NUMBERS 1U
#define PROGRESS_HARD 2U
#define PROGRESS_MEDALS 3U
#define HARD_CHARS_MAX 7U

#define LIST_ROWS 5U
#define LIST_FIRST_Y 10U
#define LIST_ROW_HEIGHT 9U
#define SPLASH_MS 2500U
#define DETECT_DONE_MS 1500U
#define PREVIEW_MS 300U
#define FREE_ROW_CHARS 15U
#define FREE_SIZE (2U * FREE_ROW_CHARS)

#define SETTING_CALL 0x80U
#define SETTING_DETECT 0x81U
#define SETTING_RESET 0x82U
#define SETTING_ABOUT 0x83U

typedef struct {
  uint8_t label;
  uint8_t id; /* SETTINGS_ID_* or SETTING_* */
} setting_row_t;

static const setting_row_t MEM_CODE setting_rows[] = {
    {TXT_SET_LANGUAGE, SETTINGS_ID_LANGUAGE}, {TXT_SET_CALL, SETTING_CALL},
    {TXT_SET_DETECT, SETTING_DETECT},         {TXT_SET_KEY, SETTINGS_ID_KEY_TYPE},
    {TXT_SET_SWAP, SETTINGS_ID_PADDLE_SWAP},  {TXT_SET_TX, SETTINGS_ID_TX_WPM},
    {TXT_SET_RX, SETTINGS_ID_RX_WPM},         {TXT_SET_EFF, SETTINGS_ID_RX_EFF_WPM},
    {TXT_SET_TONE, SETTINGS_ID_TONE_HZ},      {TXT_SET_RAMP, SETTINGS_ID_RAMP_MS},
    {TXT_SET_HINT, SETTINGS_ID_SHOW_CW_CODE}, {TXT_SET_LIGHT, SETTINGS_ID_BACKLIGHT},
    {TXT_SET_CONTRAST, SETTINGS_ID_CONTRAST}, {TXT_SET_RESET, SETTING_RESET},
    {TXT_SET_ABOUT, SETTING_ABOUT},
};
#define SETTING_ROW_COUNT ((uint8_t)(sizeof(setting_rows) / sizeof(setting_rows[0])))

/* The item source of each practice row, in the order of the texts from TXT_PR_CHARS on. */
static const uint8_t MEM_CODE practice_sources[] = {ITEM_SRC_CHARS,   ITEM_SRC_WORDS,    ITEM_SRC_ABBR,
                                                    ITEM_SRC_QCODE,   ITEM_SRC_PHONETIC, ITEM_SRC_CALLS,
                                                    ITEM_SRC_NUMBERS, ITEM_SRC_WORLD};
static const uint8_t MEM_CODE list_counts[LIST_COUNT] = {CONTENT_LESSON_COUNT, STORE_STAGE_COUNT, 8U, 2U, 5U,
                                                         CONTENT_QSO_COUNT,    SETTING_ROW_COUNT, 4U};
static const uint8_t MEM_CODE list_titles[LIST_COUNT] = {TXT_LESSONS,   TXT_LESSON, TXT_PRACTICE, TXT_PRACTICE,
                                                         TXT_REFERENCE, TXT_QSO,    TXT_SETTINGS, TXT_GAMES};

static MEM_XDATA uint8_t screen;
static MEM_XDATA uint8_t home_cursor;
static MEM_XDATA uint8_t list_id;
static MEM_XDATA uint8_t list_cursors[LIST_COUNT];
static MEM_XDATA bool is_from_home; /* a session of Continue goes back to the home screen */
static MEM_XDATA bool is_editing;
static MEM_XDATA bool is_preview;
static MEM_XDATA bool is_redraw;
static MEM_XDATA uint16_t since;
static MEM_XDATA uint8_t detect_step;
static MEM_XDATA uint8_t detect_target; /* screen after the detection */
static MEM_XDATA uint8_t browse_kind;
static MEM_XDATA uint8_t browse_index;
static MEM_XDATA uint8_t browse_count;
static MEM_XDATA char free_text[FREE_SIZE];
static MEM_XDATA uint8_t free_length;
static MEM_XDATA uint8_t call_position;
static MEM_XDATA uint8_t code;
static MEM_XDATA bool is_long;
static MEM_XDATA bool is_repeat;
static MEM_XDATA uint8_t i;
static MEM_XDATA char short_text[FREE_ROW_CHARS + 1U];

static void show(uint8_t next) {
  screen = next;
  is_redraw = true;
}

static void show_list(uint8_t list) {
  list_id = list;
  is_editing = false;
  show(SCREEN_LIST);
}

static uint8_t cursor_get(void) { return list_cursors[list_id]; }

/* Moves @p value one step in 0..count - 1. A press wraps, a repeat stops at the ends. */
static uint8_t step_index(uint8_t value, MEM_XDATA uint8_t count) {
  if (code == BUTTON_EVENT_NEXT) {
    if ((uint8_t)(value + 1U) < count) {
      ++value;
    } else if (!is_repeat) {
      value = 0U;
    }
  } else if (code == BUTTON_EVENT_PREV) {
    if (value != 0U) {
      --value;
    } else if (!is_repeat) {
      value = (uint8_t)(count - 1U);
    }
  }
  is_redraw = true;
  return value;
}

/* --- Key detection, before the first screen that needs the key --- */

static void free_enter(void) {
  free_length = 0U;
  buttons_set_tap_mode(true);
  keyin_start();
  show(SCREEN_FREE);
}

static void enter_target(void) {
  if (detect_target == SCREEN_FREE) {
    free_enter();
  } else if (detect_target == SCREEN_SESSION) {
    show(SCREEN_SESSION);
    session_run();
  } else {
    show_list(LIST_SETTINGS);
  }
}

static void detect_enter(uint8_t target) {
  detect_target = target;
  detect_step = KEYIN_DETECT_DIT;
  keyin_detect_start();
  show(SCREEN_DETECT);
}

static void enter_with_key(uint8_t target) {
  detect_target = target;
  if (keyin_needs_detection() && ((target == SCREEN_FREE) || session_uses_key())) {
    detect_enter(target);
  } else {
    enter_target();
  }
}

static void start_stage(uint8_t lesson, MEM_XDATA uint8_t stage) {
  session_start_lesson(lesson, stage);
  enter_with_key(SCREEN_SESSION);
}

static uint8_t first_open_stage(uint8_t lesson) {
  static MEM_XDATA uint8_t open;
  uint8_t stage = 0U;

  open = (uint8_t)(store_stage_mask(lesson) & (uint8_t)~store.stages[lesson]);
  if (open == 0U) {
    open = store_stage_mask(lesson);
  }
  while ((open & 1U) == 0U) {
    open >>= 1;
    ++stage;
  }
  return stage;
}

/* --- Introduction for a user who never heard Morse --- */

static void intro_play(void) {
  if (content_intro[browse_index].sound != '\0') {
    item_text[0] = content_intro[browse_index].sound;
    item_text[1] = '\0';
    sidetone_set_tone_hz(settings_get(SETTINGS_ID_TONE_HZ));
    say_start(item_text, (uint8_t)settings_get(SETTINGS_ID_RX_WPM), (uint8_t)settings_get(SETTINGS_ID_RX_EFF_WPM));
  }
}

static void intro_show(uint8_t page) {
  say_stop();
  browse_index = page;
  intro_play();
  show(SCREEN_INTRO);
}

static void intro_handle(void) {
  if (code == BUTTON_EVENT_MENU) {
    say_stop();
    show(SCREEN_HOME);
  } else if (code == BUTTON_EVENT_NEXT) {
    intro_play();
  } else if (code == BUTTON_EVENT_PREV) {
    if (browse_index != 0U) {
      intro_show((uint8_t)(browse_index - 1U));
    }
  } else if (browse_index < (CONTENT_INTRO_COUNT - 1U)) {
    intro_show((uint8_t)(browse_index + 1U));
  } else {
    /* The course starts at once: the best moment is now. */
    say_stop();
    game_award(GAME_MEDAL_START);
    (void)store_save();
    is_from_home = true;
    i = store_current_lesson();
    if (i < CONTENT_LESSON_COUNT) {
      start_stage(i, first_open_stage(i));
    } else {
      show(SCREEN_HOME);
    }
  }
}

static void render_intro(void) {
  static MEM_XDATA uint8_t row;
  const content_intro_t MEM_CODE* page = &content_intro[browse_index];

  ui_header(text_pick(page->en[0], page->pt[0]), ui_number((uint16_t)(browse_index + 1U)));
  ui_bar(0U, 9U, 128U, (uint8_t)(browse_index + 1U), CONTENT_INTRO_COUNT);
  row = 24U;
  if (page->sound != '\0') {
    ui_code(20U, morse_encode(page->sound));
    row = 32U;
  }
  ui_center(row, text_pick(page->en[1], page->pt[1]), UI_NORMAL);
  ui_center((uint8_t)(row + 11U), text_pick(page->en[2], page->pt[2]), UI_NORMAL);
  ui_hints(text_get(TXT_EXIT), (browse_index != 0U) ? "<" : UI_NONE,
           (page->sound != '\0') ? text_get(TXT_HEAR) : UI_NONE, text_get(TXT_NEXT));
}

/* --- Rank, numbers and medals --- */

static void render_pair(uint8_t y, MEM_XDATA uint8_t label, MEM_XDATA uint16_t value) {
  (void)ui_text(4U, y, text_get(label), UI_NORMAL);
  ui_right(y, ui_number(value), UI_NORMAL);
}

/* The characters with the highest weights, the hardest first. */
static void render_hard(void) {
  static MEM_XDATA uint8_t weight;
  static MEM_XDATA uint8_t length;

  length = 0U;
  for (weight = STORE_WEIGHT_MAX; weight != 0U; --weight) {
    for (i = 0U; i < CONTENT_CHAR_COUNT; ++i) {
      if ((store.weights[i] == weight) && (length < HARD_CHARS_MAX) && ((uint8_t)content_chars[i] >= 0x20U)) {
        short_text[length] = content_chars[i];
        ++length;
      }
    }
  }
  short_text[length] = '\0';
  ui_header(text_get(TXT_HARD_CHARS), UI_NONE);
  if (length == 0U) {
    ui_center(26U, text_get(TXT_HARD_NONE), UI_NORMAL);
  } else {
    ui_huge(2U, short_text);
    ui_center(46U, text_get(TXT_HARD_NOTE), UI_NORMAL);
  }
}

static void render_medal(uint8_t medal) {
  const content_medal_t MEM_CODE* entry = &content_medals[medal];

  ui_header(text_get(TXT_MEDALS), ui_number((uint16_t)(medal + 1U)));
  if (game_has_medal(medal)) {
    ui_icon(4U, 2U, HOME_PROGRESS);
    (void)ui_text(34U, 30U, text_get(TXT_EARNED), UI_INVERTED);
  } else {
    ui_big_at(12U, 19U, "?");
    (void)ui_text(34U, 30U, text_get(TXT_LOCKED), UI_NORMAL);
  }
  (void)ui_text(34U, 18U, text_pick(entry->en, entry->pt), UI_NORMAL);
  ui_center(44U, text_pick(entry->how_en, entry->how_pt), UI_NORMAL);
}

static void render_progress(void) {
  static MEM_XDATA uint8_t rank;
  static MEM_XDATA uint8_t x;

  if (browse_index == PROGRESS_RANK) {
    rank = game_rank();
    ui_header(store.call, UI_NONE);
    x = ui_text(80U, 0U, ui_number(store.xp), UI_INVERTED);
    (void)ui_text(x, 0U, " XP", UI_INVERTED);
    ui_big(11U, text_pick(content_ranks[rank][0], content_ranks[rank][1]));
    ui_bar(14U, 29U, 100U, game_rank_percent(), 100U);
    render_pair(37U, TXT_MEDALS, game_medal_count());
    render_pair(46U, TXT_COUNTRIES, game_country_count());
  } else if (browse_index == PROGRESS_NUMBERS) {
    ui_header(text_get(TXT_RECORD), UI_NONE);
    render_pair(10U, TXT_ANSWERS, store.answers);
    render_pair(19U, TXT_BEST_STREAK, store.best_streak);
    render_pair(28U, TXT_GM_LIVES, store.best_lives);
    render_pair(37U, TXT_GM_BLITZ, store.best_blitz);
    render_pair(46U, TXT_GM_SPEED, store.top_speed);
  } else if (browse_index == PROGRESS_HARD) {
    render_hard();
  } else {
    render_medal((uint8_t)(browse_index - PROGRESS_MEDALS));
  }
  ui_hints(text_get(TXT_BACK), "<", ">", UI_NONE);
}

/* --- Home --- */

static void home_open(void) {
  is_from_home = false;
  if ((home_cursor == HOME_CONTINUE) && !game_has_medal(GAME_MEDAL_START)) {
    intro_show(0U);
  } else if (home_cursor == HOME_CONTINUE) {
    i = store_current_lesson();
    if (i >= CONTENT_LESSON_COUNT) {
      home_cursor = HOME_PRACTICE;
      is_redraw = true;
      return;
    }
    is_from_home = true;
    start_stage(i, first_open_stage(i));
  } else if (home_cursor == HOME_LESSONS) {
    i = store_current_lesson();
    if (i < CONTENT_LESSON_COUNT) {
      list_cursors[LIST_LESSONS] = i;
    }
    show_list(LIST_LESSONS);
  } else if (home_cursor == HOME_PRACTICE) {
    show_list(LIST_PRACTICE);
  } else if (home_cursor == HOME_GAMES) {
    show_list(LIST_GAMES);
  } else if (home_cursor == HOME_PROGRESS) {
    browse_index = 0U;
    show(SCREEN_PROGRESS);
  } else if (home_cursor == HOME_QSO) {
    show_list(LIST_QSO);
  } else if (home_cursor == HOME_FREE) {
    enter_with_key(SCREEN_FREE);
  } else if (home_cursor == HOME_REFERENCE) {
    show_list(LIST_REFERENCE);
  } else {
    show_list(LIST_SETTINGS);
  }
}

static void render_home(void) {
  static MEM_XDATA uint8_t lesson;
  static MEM_XDATA uint8_t x;

  lesson = store_current_lesson();
  x = game_rank();
  ui_header(store.call, text_pick(content_ranks[x][0], content_ranks[x][1]));
  ui_bar(0U, 9U, 128U, game_rank_percent(), 100U);
  ui_icon(6U, 2U, home_cursor);
  if ((home_cursor == HOME_CONTINUE) && !game_has_medal(GAME_MEDAL_START)) {
    ui_big_at(36U, 19U, text_get(TXT_START_HERE));
    ui_center(42U, text_get(TXT_HOME_SUB_START), UI_NORMAL);
    ui_hints(UI_NONE, "<", ">", text_get(TXT_OK));
    return;
  }
  ui_big_at(36U, 19U, text_get((uint8_t)(TXT_CONTINUE + home_cursor)));
  if (home_cursor != HOME_CONTINUE) {
    ui_center(42U, text_get((uint8_t)(TXT_HOME_SUB_LESSONS + home_cursor - 1U)), UI_NORMAL);
  } else if (lesson >= CONTENT_LESSON_COUNT) {
    ui_center(42U, text_get(TXT_COURSE_DONE), UI_NORMAL);
  } else {
    x = ui_text(4U, 42U, text_get(TXT_LESSON), UI_NORMAL);
    x = ui_text((uint8_t)(x + 5U), 42U, ui_number((uint16_t)(lesson + 1U)), UI_NORMAL);
    x = ui_text(x, 42U, ": ", UI_NORMAL);
    (void)ui_text(x, 42U, text_pick(content_lessons[lesson].en, content_lessons[lesson].pt), UI_NORMAL);
  }
  ui_hints(UI_NONE, "<", ">", text_get(TXT_OK));
}

/* --- Lists --- */

static void list_back(void) {
  is_redraw = true;
  if (list_id == LIST_STAGES) {
    show_list(LIST_LESSONS);
  } else if (list_id == LIST_DIRECTION) {
    show_list(LIST_PRACTICE);
  } else {
    if (list_id == LIST_SETTINGS) {
      (void)settings_save_if_changed();
    }
    show(SCREEN_HOME);
  }
}

static uint8_t stage_of_row(uint8_t row) {
  /* A usage lesson shows only its two stages. */
  return (list_cursors[LIST_LESSONS] < CONTENT_LETTER_LESSONS) ? row : (uint8_t)(row + 2U);
}

static uint8_t list_size(void) {
  if ((list_id == LIST_STAGES) && (list_cursors[LIST_LESSONS] >= CONTENT_LETTER_LESSONS)) {
    return 2U;
  }
  return list_counts[list_id];
}

static void browse_enter(uint8_t kind) {
  browse_kind = kind;
  browse_index = 0U;
  browse_count = CONTENT_CHAR_COUNT;
  if (kind == BROWSE_ABBR) {
    browse_count = CONTENT_ABBR_COUNT;
  } else if (kind == BROWSE_QCODE) {
    browse_count = CONTENT_QCODE_COUNT;
  } else if (kind == BROWSE_WORLD) {
    browse_count = CONTENT_WORLD_COUNT;
  } else if (kind == BROWSE_COUNTRY) {
    browse_count = CONTENT_COUNTRY_COUNT;
  }
  show(SCREEN_BROWSE);
}

static void preview_tone(void) {
  sidetone_set_ramp_ms((uint8_t)settings_get(SETTINGS_ID_RAMP_MS));
  sidetone_set_tone_hz(settings_get(SETTINGS_ID_TONE_HZ));
  sidetone_set_on(true);
  since = tick_now();
  is_preview = true;
}

static void setting_open(void) {
  const uint8_t id = setting_rows[cursor_get()].id;

  if (id == SETTING_CALL) {
    call_position = 0U;
    show(SCREEN_CALL);
  } else if (id == SETTING_DETECT) {
    (void)settings_set(SETTINGS_ID_KEY_TYPE, SETTINGS_KEY_AUTO);
    detect_enter(SCREEN_LIST);
  } else if (id == SETTING_RESET) {
    show(SCREEN_CONFIRM);
  } else if (id == SETTING_ABOUT) {
    show(SCREEN_ABOUT);
  } else {
    is_editing = true;
    is_redraw = true;
  }
}

static void list_open(void) {
  i = cursor_get();
  if (list_id == LIST_LESSONS) {
    list_cursors[LIST_STAGES] = first_open_stage(i);
    if (i >= CONTENT_LETTER_LESSONS) {
      list_cursors[LIST_STAGES] = (uint8_t)(list_cursors[LIST_STAGES] - 2U);
    }
    show_list(LIST_STAGES);
  } else if (list_id == LIST_STAGES) {
    start_stage(list_cursors[LIST_LESSONS], stage_of_row(i));
  } else if (list_id == LIST_PRACTICE) {
    show_list(LIST_DIRECTION);
  } else if (list_id == LIST_GAMES) {
    session_start_game(i);
    enter_with_key(SCREEN_SESSION);
  } else if (list_id == LIST_DIRECTION) {
    session_start_practice(practice_sources[list_cursors[LIST_PRACTICE]], i == 1U);
    enter_with_key(SCREEN_SESSION);
  } else if (list_id == LIST_REFERENCE) {
    browse_enter(i);
  } else if (list_id == LIST_QSO) {
    session_start_qso(i);
    enter_with_key(SCREEN_SESSION);
  } else {
    setting_open();
  }
}

static void setting_change(void) {
  static MEM_XDATA uint16_t value;
  const uint8_t id = setting_rows[cursor_get()].id;

  if ((code == BUTTON_EVENT_ENTER) || (code == BUTTON_EVENT_MENU)) {
    is_editing = false;
    is_redraw = true;
    return;
  }
  value = settings_get(id);
  if (code == BUTTON_EVENT_NEXT) {
    value = (uint16_t)(value + settings_step(id));
  } else if (value >= settings_step(id)) {
    value = (uint16_t)(value - settings_step(id));
  }
  if (!settings_set(id, value)) {
    return;
  }
  is_redraw = true;
  if (id == SETTINGS_ID_TX_WPM) {
    /* The trainer keeps the word gap of the keyer at the sending speed. */
    (void)settings_set(SETTINGS_ID_TX_EFF_WPM, value);
  } else if (id == SETTINGS_ID_CONTRAST) {
    lcd_set_contrast((uint8_t)value);
  } else if (id == SETTINGS_ID_BACKLIGHT) {
    backlight_set_level((uint8_t)value);
  } else if ((id == SETTINGS_ID_TONE_HZ) || (id == SETTINGS_ID_RAMP_MS)) {
    preview_tone();
  }
}

static const char* list_label(uint8_t row) {
  switch (list_id) {
    case LIST_LESSONS:
      return text_pick(content_lessons[row].en, content_lessons[row].pt);
    case LIST_STAGES:
      return text_get((uint8_t)(TXT_STAGE_MEET + stage_of_row(row)));
    case LIST_PRACTICE:
      return text_get((uint8_t)(TXT_PR_CHARS + row));
    case LIST_DIRECTION:
      return text_get((uint8_t)(TXT_DIR_LISTEN + row));
    case LIST_REFERENCE:
      if (row == BROWSE_MORSE) {
        return text_get(TXT_REF_MORSE);
      }
      if (row >= BROWSE_WORLD) {
        return text_get((row == BROWSE_WORLD) ? TXT_PR_WORLD : TXT_REF_COUNTRY);
      }
      return text_get((row == BROWSE_ABBR) ? TXT_PR_ABBR : TXT_PR_QCODE);
    case LIST_GAMES:
      return text_get((uint8_t)(TXT_GM_LIVES + row));
    case LIST_QSO:
      return text_get((uint8_t)(TXT_QSO_ANSWER + row));
    default:
      return text_get(setting_rows[row].label);
  }
}

static const char* setting_value(uint8_t row) {
  static MEM_XDATA uint16_t value;
  const uint8_t id = setting_rows[row].id;

  if (id == SETTING_CALL) {
    return store.call;
  }
  if (id >= SETTING_CALL) {
    return UI_NONE;
  }
  value = settings_get(id);
  switch (id) {
    case SETTINGS_ID_LANGUAGE:
      return text_get(TXT_V_LANGUAGE);
    case SETTINGS_ID_KEY_TYPE:
      if (value == SETTINGS_KEY_AUTO) {
        return text_get(TXT_V_AUTO);
      }
      if (value == SETTINGS_KEY_STRAIGHT) {
        return text_get(TXT_V_STRAIGHT);
      }
      return (value == SETTINGS_KEY_IAMBIC_A) ? "Iambic A" : "Iambic B";
    case SETTINGS_ID_PADDLE_SWAP:
      return text_get((value != 0U) ? TXT_V_SWAPPED : TXT_V_NORMAL);
    case SETTINGS_ID_SHOW_CW_CODE:
      return text_get((value != 0U) ? TXT_V_ON : TXT_V_OFF);
    default:
      return ui_number(value);
  }
}

static void render_list(void) {
  static MEM_XDATA uint8_t row;
  static MEM_XDATA uint8_t top;
  static MEM_XDATA uint8_t y;
  static MEM_XDATA uint8_t style;
  static MEM_XDATA uint8_t x;
  static MEM_XDATA uint8_t cursor;
  static MEM_XDATA uint8_t size;
  const char* value;

  cursor = cursor_get();
  size = list_size();
  if (list_id == LIST_STAGES) {
    ui_header(text_get(TXT_LESSON), ui_number((uint16_t)(list_cursors[LIST_LESSONS] + 1U)));
  } else if (list_id == LIST_DIRECTION) {
    ui_header(text_get((uint8_t)(TXT_PR_CHARS + list_cursors[LIST_PRACTICE])), UI_NONE);
  } else {
    ui_header(text_get(list_titles[list_id]), ui_number((uint16_t)(cursor + 1U)));
  }
  top = 0U;
  if ((size > LIST_ROWS) && (cursor > (LIST_ROWS / 2U))) {
    top = (uint8_t)(cursor - (LIST_ROWS / 2U));
    if (top > (uint8_t)(size - LIST_ROWS)) {
      top = (uint8_t)(size - LIST_ROWS);
    }
  }
  y = LIST_FIRST_Y;
  for (row = top; (row < size) && (row < (uint8_t)(top + LIST_ROWS)); ++row) {
    style = UI_NORMAL;
    if (row == cursor) {
      style = UI_INVERTED;
      if (!is_editing) {
        (void)ui_text(0U, y, "                         ", UI_INVERTED);
      }
    }
    x = 2U;
    if (list_id == LIST_LESSONS) {
      x = ui_text(x, y, ui_number((uint16_t)(row + 1U)), style);
      x = ui_text(x, y, " ", style);
    }
    (void)ui_text(x, y, list_label(row), (is_editing && (row == cursor)) ? UI_NORMAL : style);
    value = UI_NONE;
    if (list_id == LIST_SETTINGS) {
      value = setting_value(row);
    } else if (list_id == LIST_LESSONS) {
      if ((store.stages[row] & store_stage_mask(row)) == store_stage_mask(row)) {
        value = &"***"[(uint8_t)(3U - game_stars(row))];
      } else if (store.stages[row] != 0U) {
        value = "...";
      }
    } else if (list_id == LIST_QSO) {
      if ((store.qsos & (uint8_t)(1U << row)) != 0U) {
        value = text_get(TXT_OK);
      }
    } else if (list_id == LIST_GAMES) {
      x = store.top_speed;
      if (row == SESSION_GAME_LIVES) {
        x = store.best_lives;
      } else if (row == SESSION_GAME_BLITZ) {
        x = store.best_blitz;
      } else if (row == SESSION_GAME_WORLD) {
        x = game_country_count();
      }
      value = ui_number(x);
    } else if (list_id == LIST_STAGES) {
      if ((store.stages[list_cursors[LIST_LESSONS]] & (uint8_t)(1U << stage_of_row(row))) != 0U) {
        value = text_get(TXT_OK);
      }
    }
    if (value != UI_NONE) {
      ui_right(y, value, style);
    }
    y = (uint8_t)(y + LIST_ROW_HEIGHT);
  }
  if (is_editing) {
    ui_hints(text_get(TXT_OK), "-", "+", text_get(TXT_OK));
  } else {
    ui_hints(text_get(TXT_BACK), "^", "v", text_get(TXT_OK));
  }
}

/* --- Reference cards --- */

static const content_entry_t MEM_CODE* browse_entry(void) {
  switch (browse_kind) {
    case BROWSE_ABBR:
      return &content_abbr[browse_index];
    case BROWSE_WORLD:
      return &content_world[browse_index];
    case BROWSE_COUNTRY:
      return &content_countries[browse_index];
    default:
      return &content_qcodes[browse_index];
  }
}

static void browse_load(void) {
  const char* source;

  if (browse_kind == BROWSE_MORSE) {
    item_text[0] = content_chars[browse_index];
    item_text[1] = '\0';
    return;
  }
  source = browse_entry()->code;
  for (i = 0U; source[i] != '\0'; ++i) {
    item_text[i] = source[i];
  }
  item_text[i] = '\0';
}

static void render_browse(void) {
  browse_load();
  ui_header(list_label(browse_kind), ui_number((uint16_t)(browse_index + 1U)));
  if (browse_kind == BROWSE_MORSE) {
    if ((item_text[0] >= 'A') && (item_text[0] <= 'Z')) {
      ui_center(10U, content_phonetic[(uint8_t)(item_text[0] - 'A')], UI_NORMAL);
    }
    ui_huge(2U, item_text);
    ui_code(49U, morse_encode(item_text[0]));
  } else {
    if (ui_length(item_text) <= HUGE_CHARS) {
      ui_huge(2U, item_text);
    } else {
      ui_big(22U, item_text);
    }
    ui_center(46U, text_pick(browse_entry()->en, browse_entry()->pt), UI_NORMAL);
  }
  ui_hints(text_get(TXT_BACK), "<", ">", text_get(TXT_HEAR));
}

/* --- Free key --- */

static void free_append(char character) {
  static MEM_XDATA char added;

  added = character;
  if (added == MORSE_CHAR_UNKNOWN) {
    added = '*';
  }
  if ((added == ' ') && ((free_length == 0U) || (free_text[(uint8_t)(free_length - 1U)] == ' '))) {
    return;
  }
  if (free_length == FREE_SIZE) {
    /* The second row moves up. */
    for (i = 0U; i < FREE_ROW_CHARS; ++i) {
      free_text[i] = free_text[(uint8_t)(i + FREE_ROW_CHARS)];
    }
    free_length = FREE_ROW_CHARS;
  }
  free_text[free_length] = added;
  ++free_length;
  is_redraw = true;
}

static void render_free(void) {
  static MEM_XDATA uint8_t row;
  static MEM_XDATA uint8_t from;

  ui_header(text_get(TXT_FREE), ui_number(settings_get(SETTINGS_ID_TX_WPM)));
  for (row = 0U; row < 2U; ++row) {
    from = (row == 0U) ? 0U : FREE_ROW_CHARS;
    for (i = 0U; (i < FREE_ROW_CHARS) && ((uint8_t)(from + i) < free_length); ++i) {
      /* One cell per character: a prosign shows its punctuation mark. */
      const char character = free_text[(uint8_t)(from + i)];
      short_text[i] = character;
      if ((uint8_t)character <= (uint8_t)MORSE_CHAR_AS) {
        (void)morse_format(character, MORSE_STYLE_PUNCTUATION, short_text + i);
        if (character == MORSE_CHAR_SK) {
          short_text[i] = '#';
        }
      }
    }
    short_text[i] = '\0';
    ui_big_at(4U, (row == 0U) ? 11U : 28U, short_text);
  }
  ui_code(48U, keyin_pattern());
  ui_hints(text_get(TXT_EXIT), "-", "+", text_get(TXT_KEY));
}

static void free_handle(void) {
  if (code == BUTTON_EVENT_MENU) {
    keyin_stop();
    buttons_set_tap_mode(false);
    (void)settings_save_if_changed();
    show(SCREEN_HOME);
    return;
  }
  if (is_long) {
    free_length = 0U;
    is_redraw = true;
    return;
  }
  if (code == BUTTON_EVENT_ENTER) {
    return;
  }
  i = (uint8_t)settings_get(SETTINGS_ID_TX_WPM);
  i = (code == BUTTON_EVENT_NEXT) ? (uint8_t)(i + 1U) : (uint8_t)(i - 1U);
  if (settings_set(SETTINGS_ID_TX_WPM, i)) {
    (void)settings_set(SETTINGS_ID_TX_EFF_WPM, i);
    keyin_start();
    is_redraw = true;
  }
}

/* --- Own callsign --- */

/* Next character in the order blank, A-Z, 0-9. */
static char next_call_char(char character) {
  if (code == BUTTON_EVENT_NEXT) {
    if (character == '\0') {
      return 'A';
    }
    if (character == 'Z') {
      return '0';
    }
    return (character == '9') ? '\0' : (char)(character + 1);
  }
  if (character == '\0') {
    return '9';
  }
  if (character == '0') {
    return 'Z';
  }
  return (character == 'A') ? '\0' : (char)(character - 1);
}

static void call_handle(void) {
  if (code == BUTTON_EVENT_MENU) {
    if (store.call[0] == '\0') {
      return;
    }
    (void)store_save();
    show_list(LIST_SETTINGS);
  } else if (code == BUTTON_EVENT_ENTER) {
    /* A blank ends the callsign, so the next position after it is the first one. */
    if ((store.call[call_position] == '\0') || (call_position == (STORE_CALL_MAX - 1U))) {
      call_position = 0U;
    } else {
      ++call_position;
    }
    is_redraw = true;
  } else {
    store.call[call_position] = next_call_char(store.call[call_position]);
    if (store.call[call_position] == '\0') {
      for (i = call_position; i < STORE_CALL_MAX; ++i) {
        store.call[i] = '\0';
      }
    }
    is_redraw = true;
  }
}

static void render_call(void) {
  ui_header(text_get(TXT_SET_CALL), UI_NONE);
  ui_big_at(24U, 18U, store.call);
  ui_bar((uint8_t)(24U + (uint8_t)(call_position * 8U)), 35U, 8U, 1U, 1U);
  ui_center(44U, text_get(TXT_CALL_HELP), UI_NORMAL);
  ui_hints(text_get(TXT_BACK), "<", ">", text_get(TXT_NEXT));
}

/* --- Other screens --- */

static void render_detect(void) {
  ui_header(text_get(TXT_DET_TITLE), UI_NONE);
  if (detect_step == KEYIN_DETECT_DONE) {
    ui_big(18U, text_get(TXT_RIGHT));
    i = TXT_DET_PADDLE;
    if (store.key == STORE_KEY_STRAIGHT) {
      i = TXT_DET_STRAIGHT;
    } else if (store.key == STORE_KEY_PADDLE_SWAPPED) {
      i = TXT_DET_SWAPPED;
    }
    ui_center(38U, text_get(i), UI_NORMAL);
    return;
  }
  if (detect_step == KEYIN_DETECT_DAH) {
    ui_center(16U, text_get(TXT_DET_DAH), UI_NORMAL);
    ui_code(29U, 3U);
  } else {
    ui_center(16U, text_get(TXT_DET_DIT), UI_NORMAL);
    ui_code(29U, 2U);
  }
  ui_center(42U, text_get((detect_step == KEYIN_DETECT_RETRY) ? TXT_DET_RETRY : TXT_DET_NOTE), UI_NORMAL);
  ui_hints(text_get(TXT_BACK), UI_NONE, UI_NONE, text_get(TXT_KEY));
}

static void render_splash(void) {
  ui_center(4U, "CW TRAINER", UI_NORMAL);
  if (ui_length(store.call) <= HUGE_CHARS) {
    ui_huge(2U, store.call);
  } else {
    ui_big(24U, store.call);
  }
  ui_code(50U, morse_encode('R'));
  ui_right(56U, "v" FIRMWARE_VERSION, UI_NORMAL);
}

static void render_about(void) {
  ui_header(text_get(TXT_SET_ABOUT), "v" FIRMWARE_VERSION);
  ui_big(11U, "PU2TQF");
  ui_center(29U, text_get(TXT_ABOUT_BASED), UI_NORMAL);
  ui_center(38U, text_get(TXT_ABOUT_LICENSE), UI_NORMAL);
  ui_center(47U, "putikeeg-cw-pu2tqf", UI_NORMAL);
  ui_hints(text_get(TXT_BACK), UI_NONE, UI_NONE, UI_NONE);
}

static void render_confirm(void) {
  ui_header(text_get(TXT_SET_RESET), UI_NONE);
  ui_center(26U, text_get(TXT_RESET_ASK), UI_NORMAL);
  ui_hints(text_get(TXT_NO), UI_NONE, UI_NONE, text_get(TXT_YES));
}

static void session_exit(void) {
  session_leave();
  if (is_from_home) {
    is_from_home = false;
    show(SCREEN_HOME);
  } else {
    show(SCREEN_LIST);
  }
}

void app_init(void) {
  game_init();
  for (i = 0U; i < LIST_COUNT; ++i) {
    list_cursors[i] = 0U;
  }
  home_cursor = HOME_CONTINUE;
  is_from_home = false;
  is_editing = false;
  is_preview = false;
  since = tick_now();
  show(SCREEN_SPLASH);
}

void app_handle(button_event_t event) {
  code = BUTTON_EVENT_CODE(event);
  is_long = false;
  if ((event & BUTTON_EVENT_LONG_FLAG) != 0U) {
    is_long = true;
  }
  is_repeat = false;
  if ((event & BUTTON_EVENT_REPEAT_FLAG) != 0U) {
    is_repeat = true;
  }
  if (code == BUTTON_EVENT_NONE) {
    return;
  }
  rng_mix(tick_now());
  if (screen == SCREEN_SESSION) {
    if (session_handle(event)) {
      session_exit();
    }
    return;
  }
  if (screen == SCREEN_FREE) {
    free_handle();
    return;
  }
  /* Outside tap mode the press already acted. */
  if (is_long) {
    return;
  }
  switch (screen) {
    case SCREEN_SPLASH:
      show(SCREEN_HOME);
      break;
    case SCREEN_HOME:
      if (code == BUTTON_EVENT_ENTER) {
        home_open();
      } else if (code != BUTTON_EVENT_MENU) {
        home_cursor = step_index(home_cursor, HOME_COUNT);
      }
      break;
    case SCREEN_LIST:
      if (is_editing) {
        setting_change();
      } else if (code == BUTTON_EVENT_ENTER) {
        list_open();
      } else if (code == BUTTON_EVENT_MENU) {
        list_back();
      } else {
        list_cursors[list_id] = step_index(cursor_get(), list_size());
      }
      break;
    case SCREEN_BROWSE:
      say_stop();
      if (code == BUTTON_EVENT_MENU) {
        show(SCREEN_LIST);
      } else if (code == BUTTON_EVENT_ENTER) {
        sidetone_set_tone_hz(settings_get(SETTINGS_ID_TONE_HZ));
        say_start(item_text, (uint8_t)settings_get(SETTINGS_ID_RX_WPM), (uint8_t)settings_get(SETTINGS_ID_RX_EFF_WPM));
      } else {
        browse_index = step_index(browse_index, browse_count);
      }
      break;
    case SCREEN_INTRO:
      intro_handle();
      break;
    case SCREEN_PROGRESS:
      if (code == BUTTON_EVENT_MENU) {
        show(SCREEN_HOME);
      } else {
        browse_index = step_index(browse_index, PROGRESS_MEDALS + CONTENT_MEDAL_COUNT);
      }
      break;
    case SCREEN_DETECT:
      if (code == BUTTON_EVENT_MENU) {
        keyin_detect_stop();
        if (is_from_home || (detect_target == SCREEN_FREE)) {
          is_from_home = false;
          show(SCREEN_HOME);
        } else {
          show(SCREEN_LIST);
        }
      }
      break;
    case SCREEN_CALL:
      call_handle();
      break;
    case SCREEN_CONFIRM:
      if (code == BUTTON_EVENT_ENTER) {
        store_reset_progress();
        game_init();
        (void)store_save();
        show(SCREEN_LIST);
      } else if (code == BUTTON_EVENT_MENU) {
        show(SCREEN_LIST);
      }
      break;
    default:
      show(SCREEN_LIST);
      break;
  }
}

static void poll_detect(void) {
  i = keyin_detect_poll();
  if (i != detect_step) {
    detect_step = i;
    is_redraw = true;
    since = tick_now();
    if (detect_step == KEYIN_DETECT_DONE) {
      (void)store_save();
    }
  } else if ((detect_step == KEYIN_DETECT_DONE) && (tick_elapsed_since(since) >= DETECT_DONE_MS)) {
    keyin_detect_stop();
    enter_target();
  }
}

static void poll_free(void) {
  i = keyin_poll();
  if (i == KEYIN_CHAR) {
    free_append(keyin_char());
  } else if (i == KEYIN_WORD) {
    free_append(' ');
  }
}

void app_poll(void) {
  if (screen == SCREEN_SESSION) {
    if (session_poll()) {
      is_redraw = true;
    }
  } else if (screen == SCREEN_FREE) {
    poll_free();
  } else if (screen == SCREEN_DETECT) {
    poll_detect();
  } else if ((screen == SCREEN_BROWSE) || (screen == SCREEN_INTRO)) {
    say_poll();
  } else if ((screen == SCREEN_SPLASH) && (tick_elapsed_since(since) >= SPLASH_MS)) {
    show(SCREEN_HOME);
  }
  if (is_preview && (tick_elapsed_since(since) >= PREVIEW_MS)) {
    sidetone_set_on(false);
    is_preview = false;
  }
}

bool app_needs_redraw(void) { return is_redraw; }

void app_render(void) {
  is_redraw = false;
  ui_clear();
  switch (screen) {
    case SCREEN_SPLASH:
      render_splash();
      break;
    case SCREEN_HOME:
      render_home();
      break;
    case SCREEN_LIST:
      render_list();
      break;
    case SCREEN_SESSION:
      session_render();
      break;
    case SCREEN_FREE:
      render_free();
      break;
    case SCREEN_BROWSE:
      render_browse();
      break;
    case SCREEN_INTRO:
      render_intro();
      break;
    case SCREEN_PROGRESS:
      render_progress();
      break;
    case SCREEN_DETECT:
      render_detect();
      break;
    case SCREEN_CALL:
      render_call();
      break;
    case SCREEN_ABOUT:
      render_about();
      break;
    default:
      render_confirm();
      break;
  }
}
