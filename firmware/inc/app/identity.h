/*
 * SPDX-FileCopyrightText: 2026 Fernando Azevedo PU2TQF
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef APP_IDENTITY_H
#define APP_IDENTITY_H

/*
 * Who owns the trainer. The site installer finds IDENTITY_MAGIC in the image and writes the values of the user over
 * this block, so the layout is a contract with site/assets/firmware.js: change IDENTITY_MAGIC with the layout.
 * To build your own image, edit src/app/identity.c.
 */

#include <stdint.h>

#include "mcu/compiler.h"

#define IDENTITY_MAGIC "CWTRNID1"
#define IDENTITY_MAGIC_SIZE 8U

typedef struct {
  char magic[IDENTITY_MAGIC_SIZE];
  uint8_t language; /* 0 Portuguese, 1 English */
  char call[11];    /* each text ends with a 0 byte */
  char name[9];
  char state[5]; /* short place for a quick report */
  char qth[17];
  char zone[3]; /* CQ zone */
  char rig[9];
  char antenna[11];
} identity_t;

/* Not visible as a constant to other files, so the compiler always reads the block. */
extern const identity_t MEM_CODE identity;

#endif /* APP_IDENTITY_H */
