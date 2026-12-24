/*
 * SPDX-FileCopyrightText: 2026 Fernando Azevedo PU2TQF
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "app/say.h"

#include "cw/player.h"
#include "cw/timing.h"
#include "tick/tick.h"

#define SAY_WORD_GAP_UNITS 7U
#define SAY_TICKS_PER_MS (CW_TIMING_TICKS_HZ / TICK_HZ)

static const char MEM_XDATA* MEM_XDATA say_next;
static MEM_XDATA char say_word[PLAYER_TEXT_MAX];
static MEM_XDATA uint8_t say_length;
static MEM_XDATA uint8_t say_wpm;
static MEM_XDATA uint8_t say_eff_wpm;
static MEM_XDATA uint16_t say_gap_start;
static MEM_XDATA uint16_t say_gap_ms;
static MEM_XDATA bool say_is_active;
static MEM_XDATA bool say_is_gap;

static void say_play_word(void) {
  while (*say_next == ' ') {
    ++say_next;
  }
  say_length = 0U;
  while ((*say_next != '\0') && (*say_next != ' ') && (say_length < PLAYER_TEXT_MAX)) {
    say_word[say_length] = *say_next;
    ++say_length;
    ++say_next;
  }
  say_is_gap = false;
  if ((say_length == 0U) || !player_start(say_word, say_length, say_wpm, say_eff_wpm)) {
    say_is_active = false;
    return;
  }
  /* 7 units of at most 2370 calls fit in 16 bits. */
  say_gap_ms = (uint16_t)((uint16_t)(SAY_WORD_GAP_UNITS * cw_timing_unit_ticks) / SAY_TICKS_PER_MS);
}

void say_start(const char MEM_XDATA* text, MEM_XDATA uint8_t wpm, MEM_XDATA uint8_t eff_wpm) {
  say_next = text;
  say_wpm = wpm;
  say_eff_wpm = eff_wpm;
  say_is_active = true;
  say_play_word();
}

void say_poll(void) {
  if (!say_is_active || player_is_busy()) {
    return;
  }
  if (!say_is_gap) {
    if (*say_next == '\0') {
      say_is_active = false;
      return;
    }
    say_is_gap = true;
    say_gap_start = tick_now();
    return;
  }
  if (tick_elapsed_since(say_gap_start) >= say_gap_ms) {
    say_play_word();
  }
}

bool say_is_busy(void) { return say_is_active; }

void say_stop(void) {
  say_is_active = false;
  player_stop();
}
