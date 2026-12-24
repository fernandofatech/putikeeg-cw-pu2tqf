/*
 * SPDX-FileCopyrightText: 2026 Fernando Azevedo PU2TQF
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef APP_GAME_H
#define APP_GAME_H

/*
 * Points, ranks, streak, medals and stars. The trainer has no clock, so nothing here depends on the date: a break of
 * some days costs the user nothing. Main loop only.
 */

#include <stdbool.h>
#include <stdint.h>

#include "app/content.h"
#include "mcu/compiler.h"

#define GAME_MEDAL_START 0U
#define GAME_MEDAL_LESSON 1U
#define GAME_MEDAL_SOUNDS 2U
#define GAME_MEDAL_COURSE 3U
#define GAME_MEDAL_STREAK_10 4U
#define GAME_MEDAL_STREAK_25 5U
#define GAME_MEDAL_STREAK_50 6U
#define GAME_MEDAL_PERFECT 7U
#define GAME_MEDAL_QSO 8U
#define GAME_MEDAL_ALL_QSO 9U
#define GAME_MEDAL_LIVES 10U
#define GAME_MEDAL_BLITZ 11U
#define GAME_MEDAL_SPEED_15 12U
#define GAME_MEDAL_SPEED_25 13U
#define GAME_MEDAL_COUNTRIES 14U
#define GAME_MEDAL_WORLD 15U
#define GAME_MEDAL_ANSWERS 16U
#define GAME_MEDAL_SENT 17U

#define GAME_REWARD_RANK 0x40U
#define GAME_REWARD_NONE 0xFFU

/** Right answers in a row, and the points of the last answer. */
extern MEM_XDATA uint8_t game_streak;
extern MEM_XDATA uint8_t game_points;

void game_init(void);
/** Starts a session: the streak goes on, the session points start at 0. */
void game_begin(void);
uint16_t game_session_points(void);
/** Counts one answer. A keyed answer is worth more than a choice. */
void game_answer(bool is_right, MEM_XDATA bool is_keyed);
void game_award(uint8_t medal);
bool game_has_medal(uint8_t medal);
uint8_t game_medal_count(void);
/** Marks the country with index @p index of content_countries as worked. */
void game_add_country(uint8_t index);
uint8_t game_country_count(void);
/** Different countries in the content. */
uint8_t game_country_total(void);
/** Awards every medal whose condition is met now. */
void game_evaluate(void);
/** Next medal (GAME_MEDAL_*) or GAME_REWARD_RANK to show, or GAME_REWARD_NONE. */
uint8_t game_pop_reward(void);
uint8_t game_rank(void);
/** Percent of the way to the next rank; 100 at the last one. */
uint8_t game_rank_percent(void);
/** 0 for an open lesson, else 1 to 3 by the best listening result. */
uint8_t game_stars(uint8_t lesson);

#endif /* APP_GAME_H */
