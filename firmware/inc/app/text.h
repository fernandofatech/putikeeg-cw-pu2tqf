/*
 * SPDX-FileCopyrightText: 2026 Fernando Azevedo PU2TQF
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef APP_TEXT_H
#define APP_TEXT_H

#include <stdint.h>

/* Interface texts in the language of SETTINGS_ID_LANGUAGE. */
enum {
#define X(id, en, pt) TXT_##id,
#include "../../src/app/text_table.h"
#undef X
  TXT_COUNT
};

#define TEXT_LANGUAGE_PT 0U
#define TEXT_LANGUAGE_EN 1U

/** Returns text @p id in the current language. */
const char* text_get(uint8_t id);
/** Picks one of two texts by the current language. */
const char* text_pick(const char* en, const char* pt);

#endif /* APP_TEXT_H */
