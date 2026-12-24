/*
 * SPDX-FileCopyrightText: 2026 Fernando Azevedo PU2TQF
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef APP_SESSION_H
#define APP_SESSION_H

/* The training screens: meet, listen, send, result and simulated contact. Main loop only. */

#include <stdbool.h>
#include <stdint.h>

#include "buttons/buttons.h"
#include "mcu/compiler.h"

#define SESSION_MEET 0U
#define SESSION_LISTEN 1U
#define SESSION_SEND 2U
#define SESSION_WORDS 3U /* listening to words and phrases of a lesson */
#define SESSION_NO_LESSON 0xFFU

#define SESSION_GAME_LIVES 0U /* three mistakes end it, the speed goes up */
#define SESSION_GAME_BLITZ 1U /* 60 seconds */
#define SESSION_GAME_WORLD 2U /* callsigns; each right one works a country */
#define SESSION_GAME_SPEED 3U
#define SESSION_GAME_NONE 0xFFU

/** Starts stage @p stage (SESSION_*) of @p lesson. */
void session_start_lesson(uint8_t lesson, MEM_XDATA uint8_t stage);
/** Starts free practice with @p source (ITEM_SRC_*). */
void session_start_practice(uint8_t source, MEM_XDATA bool is_send);
/** Starts a game (SESSION_GAME_*). */
void session_start_game(uint8_t game);
void session_start_qso(uint8_t qso);
/** True when the session that comes needs the key. */
bool session_uses_key(void);
/** Runs the prepared session. Call it after the start function, and after the key detection. */
void session_run(void);
/** Returns true when the user leaves. */
bool session_handle(button_event_t event);
/** Returns true when the screen needs a redraw. */
bool session_poll(void);
void session_render(void);
/** Stops the sound and the key. */
void session_leave(void);

#endif /* APP_SESSION_H */
