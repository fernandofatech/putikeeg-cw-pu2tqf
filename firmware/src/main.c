/*
 * SPDX-FileCopyrightText: 2026 Vadym Zakovinko
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <8051.h>
#include <stdint.h>

#include "app/app.h"
#include "app/identity.h"
#include "app/store.h"
#include "backlight/backlight.h"
#include "buttons/buttons.h"
#include "cw/keyer.h"
#include "eeprom/eeprom.h"
#include "gfx/gfx.h"
#include "lcd/lcd.h"
#include "settings/settings.h"
#include "sidetone/sidetone.h"
#include "tick/tick.h"

/* Repeats that came due during a slow redraw take effect before the next redraw; the limit keeps a pass short. */
#define MAIN_EVENTS_PER_PASS 4U

void main(void) {
  uint8_t event_count;
  button_event_t event;

  tick_init();
  /* The only place that enables interrupts. delay_ms() in buttons_init() and lcd_init() needs the tick. */
  EA = 1;
  eeprom_init();
  /* The buttons are sampled first, so a recovery start never shows the stored contrast and backlight. */
  buttons_init();
  if (settings_load() != SETTINGS_LOAD_OK) {
    (void)settings_set(SETTINGS_ID_LANGUAGE, identity.language);
  }
  store_load();
  if (buttons_is_recovery_start()) {
    settings_use_display_defaults();
  }
  sidetone_init(settings_get(SETTINGS_ID_TONE_HZ), (uint8_t)settings_get(SETTINGS_ID_RAMP_MS));
  keyer_init();
  lcd_init();
  lcd_set_contrast((uint8_t)settings_get(SETTINGS_ID_CONTRAST));
  backlight_init((uint8_t)settings_get(SETTINGS_ID_BACKLIGHT));
  gfx_init();
  app_init();

  for (;;) {
    for (event_count = 0U; event_count < MAIN_EVENTS_PER_PASS; ++event_count) {
      event = buttons_poll();
      if (event == BUTTON_EVENT_NONE) {
        break;
      }
      app_handle(event);
    }
    app_poll();
    sidetone_poll();
    if (app_needs_redraw()) {
      app_render();
    }
    lcd_flush_step();
  }
}
