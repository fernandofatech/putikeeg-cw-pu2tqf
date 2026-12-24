/*
 * SPDX-FileCopyrightText: 2026 Fernando Azevedo PU2TQF
 * SPDX-License-Identifier: BSD-3-Clause
 */

/* tick_elapsed_since() over the fake clock. */
#include "tick/tick.h"

uint16_t tick_elapsed_since(uint16_t start_ms) { return (uint16_t)(tick_now() - start_ms); }
