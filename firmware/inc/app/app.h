/*
 * SPDX-FileCopyrightText: 2026 Fernando Azevedo PU2TQF
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef APP_APP_H
#define APP_APP_H

/* Screens of the trainer. Main loop only. */

#include <stdbool.h>

#include "buttons/buttons.h"

void app_init(void);
void app_handle(button_event_t event);
void app_poll(void);
bool app_needs_redraw(void);
void app_render(void);

#endif /* APP_APP_H */
