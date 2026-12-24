/*
 * SPDX-FileCopyrightText: 2026 Fernando Azevedo PU2TQF
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef APP_KEYIN_H
#define APP_KEYIN_H

/* Key input: starts the keyer for the user's key, finds the key type and decodes the characters. Main loop only. */

#include <stdbool.h>
#include <stdint.h>

#define KEYIN_NONE 0U
#define KEYIN_CHAR 1U /* keyin_char() holds the character, MORSE_CHAR_UNKNOWN for an unknown code */
#define KEYIN_WORD 2U /* a word gap */
#define KEYIN_ELEMENT 3U

#define KEYIN_DETECT_DIT 0U   /* waits for one dit */
#define KEYIN_DETECT_DAH 1U   /* waits for one dah */
#define KEYIN_DETECT_DONE 2U  /* store.key is set */
#define KEYIN_DETECT_RETRY 3U /* not clear; waits for one dit again */

/** Takes the enter button away from the menu (it shares the key contact) and starts the keyer. */
void keyin_start(void);
/** Stops the keyer and gives the enter button back. */
void keyin_stop(void);
/** Returns the next KEYIN_* event. Each call also follows a change from a straight key to a paddle. */
uint8_t keyin_poll(void);
char keyin_char(void);
/** Pattern of the character in progress. */
uint8_t keyin_pattern(void);
/** Drops the character in progress. */
void keyin_flush(void);
/** True when Key is Auto and no key was detected so far. */
bool keyin_needs_detection(void);

void keyin_detect_start(void);
/** Returns the KEYIN_DETECT_* step. */
uint8_t keyin_detect_poll(void);
void keyin_detect_stop(void);

#endif /* APP_KEYIN_H */
