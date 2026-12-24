/*
 * SPDX-FileCopyrightText: 2026 Fernando Azevedo PU2TQF
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "app/text.h"

#include "mcu/compiler.h"
#include "settings/settings.h"

typedef const char MEM_CODE* text_code_t;

static const text_code_t MEM_CODE text_en[TXT_COUNT] = {
#define X(id, en, pt) en,
#include "text_table.h"
#undef X
};
static const text_code_t MEM_CODE text_pt[TXT_COUNT] = {
#define X(id, en, pt) pt,
#include "text_table.h"
#undef X
};

const char* text_get(uint8_t id) {
  if (id >= TXT_COUNT) {
    return "";
  }
  if (settings_get(SETTINGS_ID_LANGUAGE) == TEXT_LANGUAGE_EN) {
    return text_en[id];
  }
  return text_pt[id];
}

const char* text_pick(const char* en, const char* pt) {
  return (settings_get(SETTINGS_ID_LANGUAGE) == TEXT_LANGUAGE_EN) ? en : pt;
}
