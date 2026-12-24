/*
 * SPDX-FileCopyrightText: 2026 Fernando Azevedo PU2TQF
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef APP_SAY_H
#define APP_SAY_H

/* Plays a text of several words on the CW player, one word at a time with the Farnsworth word gap. */

#include <stdbool.h>
#include <stdint.h>

#include "mcu/compiler.h"

/** Plays @p text (kept by the caller, in xdata) at @p wpm with the overall speed @p eff_wpm. Stop the keyer first. */
void say_start(const char MEM_XDATA* text, MEM_XDATA uint8_t wpm, MEM_XDATA uint8_t eff_wpm);
/** Starts the next word when it is due. Main loop, each pass. */
void say_poll(void);
bool say_is_busy(void);
void say_stop(void);

#endif /* APP_SAY_H */
