/*
 * SPDX-FileCopyrightText: 2026 Fernando Azevedo PU2TQF
 * SPDX-License-Identifier: BSD-3-Clause
 */

/* Prints the course of the firmware as JSON, so the site and the trainer always teach the same. */
#include <stdio.h>

#include "app/content.h"
#include "cw/morse.h"

/* The prosign codes are below 0x20: JSON takes them as \u00XX. */
static void text(const char* value) {
  putchar('"');
  for (; *value != '\0'; ++value) {
    if ((unsigned char)*value < 0x20U) {
      printf("\\u%04x", (unsigned)*value);
    } else {
      putchar(*value);
    }
  }
  putchar('"');
}
static void pair(const char* key, const char* en, const char* pt) {
  printf("\"%s\":{\"en\":", key);
  text(en);
  printf(",\"pt\":");
  text(pt);
  putchar('}');
}
static void entries(const char* key, const content_entry_t* table, unsigned count) {
  printf(",\n\"%s\":[", key);
  for (unsigned n = 0; n < count; ++n) {
    printf("%s{\"code\":", (n != 0U) ? "," : "");
    text(table[n].code);
    putchar(',');
    pair("meaning", table[n].en, table[n].pt);
    putchar('}');
  }
  putchar(']');
}

int main(void) {
  printf("{\"morse\":{");
  for (unsigned n = 0; n < CONTENT_CHAR_COUNT; ++n) {
    const char one[2] = {content_chars[n], '\0'};
    unsigned pattern = morse_encode(one[0]);
    unsigned mask = 0x80U;
    if (n != 0U) putchar(',');
    text(one);
    printf(":\"");
    while ((pattern & mask) == 0U) mask >>= 1;
    for (mask >>= 1; mask != 0U; mask >>= 1) putchar((pattern & mask) != 0U ? '-' : '.');
    putchar('"');
  }
  printf("},\n\"lessons\":[");
  for (unsigned n = 0; n < CONTENT_LESSON_COUNT; ++n) {
    printf("%s{", (n != 0U) ? ",\n" : "");
    pair("title", content_lessons[n].en, content_lessons[n].pt);
    printf(",\"chars\":");
    text((content_lessons[n].chars != NULL) ? content_lessons[n].chars : "");
    printf(",\"items\":");
    text(content_lessons[n].items);
    putchar('}');
  }
  printf("],\n\"phonetic\":[");
  for (unsigned n = 0; n < 26U; ++n) {
    if (n != 0U) putchar(',');
    text(content_phonetic[n]);
  }
  putchar(']');
  entries("abbr", content_abbr, CONTENT_ABBR_COUNT);
  entries("qcodes", content_qcodes, CONTENT_QCODE_COUNT);
  entries("countries", content_countries, CONTENT_COUNTRY_COUNT);
  entries("world", content_world, CONTENT_WORLD_COUNT);
  printf(",\n\"medals\":[");
  for (unsigned n = 0; n < CONTENT_MEDAL_COUNT; ++n) {
    printf("%s{", (n != 0U) ? "," : "");
    pair("name", content_medals[n].en, content_medals[n].pt);
    putchar(',');
    pair("how", content_medals[n].how_en, content_medals[n].how_pt);
    putchar('}');
  }
  printf("],\n\"ranks\":[");
  for (unsigned n = 0; n < CONTENT_RANK_COUNT; ++n) {
    printf("%s{", (n != 0U) ? "," : "");
    pair("name", content_ranks[n][0], content_ranks[n][1]);
    putchar('}');
  }
  printf("]}\n");
  return 0;
}
