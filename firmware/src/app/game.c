/*
 * SPDX-FileCopyrightText: 2026 Fernando Azevedo PU2TQF
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "app/game.h"

#include "app/store.h"

#define POINTS_LISTEN 5U
#define POINTS_KEYED 8U
#define STREAK_BONUS_MAX 10U
#define XP_MAX 65000U
#define ANSWERS_MAX 65000U
#define STAR_2_PERCENT 90U
#define STAR_3_PERCENT 97U
#define LIVES_GOAL 20U
#define BLITZ_GOAL 20U
#define COUNTRIES_GOAL 10U
#define ANSWERS_GOAL 1000U
#define SENT_GOAL 100U
#define SPEED_GOAL_1 15U
#define SPEED_GOAL_2 25U

static const uint16_t MEM_CODE rank_xp[CONTENT_RANK_COUNT] = {0U,    100U,  400U,  1000U,  2000U,
                                                              3500U, 5500U, 8000U, 12000U, 20000U};

MEM_XDATA uint8_t game_streak;
MEM_XDATA uint8_t game_points;
static MEM_XDATA uint16_t session_points;
static MEM_XDATA uint8_t pending[STORE_MEDAL_BYTES];
static MEM_XDATA uint8_t known_rank; /* the rank the user has seen */
static MEM_XDATA uint8_t n;

static uint8_t bit_of(uint8_t index) { return (uint8_t)(1U << (index & 7U)); }

static uint8_t count_bits(const uint8_t MEM_XDATA* bytes, MEM_XDATA uint8_t size) {
  static MEM_XDATA uint8_t count;
  uint8_t value;

  count = 0U;
  while (size != 0U) {
    --size;
    for (value = bytes[size]; value != 0U; value = (uint8_t)(value & (uint8_t)(value - 1U))) {
      ++count;
    }
  }
  return count;
}

void game_init(void) {
  game_streak = 0U;
  session_points = 0U;
  for (n = 0U; n < STORE_MEDAL_BYTES; ++n) {
    pending[n] = 0U;
  }
  known_rank = game_rank();
}

void game_begin(void) { session_points = 0U; }

uint16_t game_session_points(void) { return session_points; }

void game_answer(bool is_right, MEM_XDATA bool is_keyed) {
  if (store.answers < ANSWERS_MAX) {
    ++store.answers;
  }
  if (!is_right) {
    game_streak = 0U;
    game_points = 0U;
    return;
  }
  if (game_streak != 0xFFU) {
    ++game_streak;
  }
  if (game_streak > store.best_streak) {
    store.best_streak = game_streak;
  }
  if (is_keyed && (store.sent != 0xFFU)) {
    ++store.sent;
  }
  game_points = is_keyed ? POINTS_KEYED : POINTS_LISTEN;
  game_points = (uint8_t)(game_points + ((game_streak > STREAK_BONUS_MAX) ? STREAK_BONUS_MAX : game_streak));
  session_points = (uint16_t)(session_points + game_points);
  if (store.xp < XP_MAX) {
    store.xp = (uint16_t)(store.xp + game_points);
  }
}

bool game_has_medal(uint8_t medal) { return (store.medals[medal >> 3] & bit_of(medal)) != 0U; }

uint8_t game_medal_count(void) { return count_bits(store.medals, STORE_MEDAL_BYTES); }

void game_award(uint8_t medal) {
  if (!game_has_medal(medal)) {
    store.medals[medal >> 3] |= bit_of(medal);
    pending[medal >> 3] |= bit_of(medal);
  }
}

/* Several prefixes belong to one country. The first of them holds the bit. */
static uint8_t first_of_country(uint8_t index) {
  static MEM_XDATA uint8_t first;
  static MEM_XDATA uint8_t at;

  for (first = 0U; first < index; ++first) {
    at = 0U;
    while (content_countries[first].en[at] == content_countries[index].en[at]) {
      if (content_countries[index].en[at] == '\0') {
        return first;
      }
      ++at;
    }
  }
  return index;
}

void game_add_country(uint8_t index) {
  n = first_of_country(index);
  store.countries[n >> 3] |= bit_of(n);
}

uint8_t game_country_count(void) { return count_bits(store.countries, STORE_COUNTRY_BYTES); }

uint8_t game_country_total(void) {
  static MEM_XDATA uint8_t total;

  total = 0U;
  for (n = 0U; n < CONTENT_COUNTRY_COUNT; ++n) {
    if (first_of_country(n) == n) {
      ++total;
    }
  }
  return total;
}

static void award_if(bool is_met, MEM_XDATA uint8_t medal) {
  if (is_met) {
    game_award(medal);
  }
}

void game_evaluate(void) {
  static MEM_XDATA uint8_t done;
  static MEM_XDATA uint8_t lesson;

  done = 0U;
  for (lesson = 0U; lesson < CONTENT_LETTER_LESSONS; ++lesson) {
    if ((store.stages[lesson] & store_stage_mask(lesson)) == store_stage_mask(lesson)) {
      ++done;
    }
  }
  award_if(done != 0U, GAME_MEDAL_LESSON);
  award_if(done == CONTENT_LETTER_LESSONS, GAME_MEDAL_SOUNDS);
  award_if(store_current_lesson() >= CONTENT_LESSON_COUNT, GAME_MEDAL_COURSE);
  award_if(store.best_streak >= 10U, GAME_MEDAL_STREAK_10);
  award_if(store.best_streak >= 25U, GAME_MEDAL_STREAK_25);
  award_if(store.best_streak >= 50U, GAME_MEDAL_STREAK_50);
  award_if(store.qsos != 0U, GAME_MEDAL_QSO);
  award_if(store.qsos == (uint8_t)((1U << CONTENT_QSO_COUNT) - 1U), GAME_MEDAL_ALL_QSO);
  award_if(store.best_lives >= LIVES_GOAL, GAME_MEDAL_LIVES);
  award_if(store.best_blitz >= BLITZ_GOAL, GAME_MEDAL_BLITZ);
  award_if(store.top_speed >= SPEED_GOAL_1, GAME_MEDAL_SPEED_15);
  award_if(store.top_speed >= SPEED_GOAL_2, GAME_MEDAL_SPEED_25);
  done = game_country_count();
  award_if(done >= COUNTRIES_GOAL, GAME_MEDAL_COUNTRIES);
  award_if(done == game_country_total(), GAME_MEDAL_WORLD);
  award_if(store.answers >= ANSWERS_GOAL, GAME_MEDAL_ANSWERS);
  award_if(store.sent >= SENT_GOAL, GAME_MEDAL_SENT);
}

uint8_t game_pop_reward(void) {
  if (game_rank() > known_rank) {
    known_rank = game_rank();
    return GAME_REWARD_RANK;
  }
  for (n = 0U; n < CONTENT_MEDAL_COUNT; ++n) {
    if ((pending[n >> 3] & bit_of(n)) != 0U) {
      pending[n >> 3] = (uint8_t)(pending[n >> 3] & (uint8_t)~bit_of(n));
      return n;
    }
  }
  return GAME_REWARD_NONE;
}

uint8_t game_rank(void) {
  uint8_t rank = CONTENT_RANK_COUNT - 1U;
  while (store.xp < rank_xp[rank]) {
    --rank;
  }
  return rank;
}

uint8_t game_rank_percent(void) {
  const uint8_t rank = game_rank();
  if (rank == (CONTENT_RANK_COUNT - 1U)) {
    return 100U;
  }
  return (uint8_t)((100UL * (uint32_t)(store.xp - rank_xp[rank])) /
                   (uint32_t)(rank_xp[(uint8_t)(rank + 1U)] - rank_xp[rank]));
}

uint8_t game_stars(uint8_t lesson) {
  if ((store.stages[lesson] & store_stage_mask(lesson)) != store_stage_mask(lesson)) {
    return 0U;
  }
  if (store.best[lesson] >= STAR_3_PERCENT) {
    return 3U;
  }
  return (store.best[lesson] >= STAR_2_PERCENT) ? 2U : 1U;
}
