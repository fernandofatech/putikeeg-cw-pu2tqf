/*
 * SPDX-FileCopyrightText: 2026 Fernando Azevedo PU2TQF
 * SPDX-License-Identifier: BSD-3-Clause
 */

/*
 * The complete firmware in the browser: the real main loop, keyer, CW player, envelope, screens and EEPROM code,
 * over the port models of the host tests. sim_run() advances time by whole milliseconds.
 */
#include <stdint.h>
#include <string.h>

#include "sidetone/sidetone.h"

#define KEYER_SIDETONE_ON() sidetone_set_on(true)
#define KEYER_SIDETONE_OFF() sidetone_set_on(false)
#define PLAYER_SIDETONE_ON() sidetone_set_on(true)
#define PLAYER_SIDETONE_OFF() sidetone_set_on(false)

#include "app/app.h"
#include "app/identity.h"
#include "app/store.h"
#include "backlight/backlight.h"
#include "board/button_pins.h"
#include "buttons/buttons.h"
#include "cw/keyer.h"
#include "cw/keyer_service.h"
#include "cw/player_service.h"
#include "fake_button_pins.h"
#include "fake_iap.h"
#include "fake_paddle_pins.h"
#include "fake_tick.h"
#include "gfx/gfx.h"
#include "lcd/lcd_fb.h"
#include "settings/settings.h"
#include "util/rng.h"

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#define API EMSCRIPTEN_KEEPALIVE
#else
#define API
#endif

#define SERVICES_PER_MS 4U
#define EVENTS_PER_PASS 4U
#define EDGE_MAX 256U

static uint16_t now_ms;
static uint8_t pixels[128 * 64];
static uint32_t edges[EDGE_MAX]; /* millisecond of the run * 2 + tone on */
static uint32_t edge_count;
static bool was_on;
static uint8_t button_mask; /* BUTTON_BIT_* of menu, prev and next */
static bool is_enter_down;
static bool is_tip_down;

API uint8_t* sim_eeprom(void) { return fake_iap_memory(); }
API uint8_t* sim_pixels(void) { return pixels; }
API uint32_t* sim_edges(void) { return edges; }
API uint32_t sim_edge_count(void) { return edge_count; }
API int sim_tone_hz(void) { return settings_get(SETTINGS_ID_TONE_HZ); }
API int sim_ramp_ms(void) { return settings_get(SETTINGS_ID_RAMP_MS); }

/* Call it after sim_reset() and after the copy of the saved EEPROM. */
API void sim_start(int language, uint32_t seed) {
  buttons_init();
  if (settings_load() != SETTINGS_LOAD_OK) {
    (void)settings_set(SETTINGS_ID_LANGUAGE, (uint16_t)language);
  }
  store_load();
  sidetone_init(settings_get(SETTINGS_ID_TONE_HZ), (uint8_t)settings_get(SETTINGS_ID_RAMP_MS));
  keyer_init();
  backlight_init((uint8_t)settings_get(SETTINGS_ID_BACKLIGHT));
  gfx_init();
  rng_seed((uint16_t)seed);
  app_init();
}

API void sim_reset(void) {
  now_ms = 0U;
  edge_count = 0U;
  was_on = false;
  button_mask = 0U;
  is_enter_down = false;
  is_tip_down = false;
  fake_tick_reset(0U);
  fake_iap_reset();
  fake_paddle_pins_reset();
  fake_button_pins_reset();
}

/* The enter button and the tip of the key jack are the same contact. */
static void update_shared_contact(void) {
  fake_paddle_pins_set_tip_closed(is_tip_down || is_enter_down);
  fake_button_pins_set((uint8_t)(button_mask | ((is_tip_down || is_enter_down) ? BUTTON_BIT_ENTER : 0U)));
}

/* Buttons 0 to 3 from left to right: menu, prev, next, enter. */
API void sim_button(int index, int is_down) {
  static const uint8_t bits[3] = {BUTTON_BIT_MENU, BUTTON_BIT_PREV, BUTTON_BIT_NEXT};

  if (index == 3) {
    is_enter_down = is_down != 0;
  } else if (is_down != 0) {
    button_mask |= bits[index];
  } else {
    button_mask &= (uint8_t)~bits[index];
  }
  update_shared_contact();
}

API void sim_key(int is_ring, int is_down) {
  if (is_ring != 0) {
    fake_paddle_pins_set_ring_closed(is_down != 0);
  } else {
    is_tip_down = is_down != 0;
    update_shared_contact();
  }
}

/* Runs @p ms milliseconds. Returns 1 when the screen changed. */
API int sim_run(int ms) {
  int is_drawn = 0;

  edge_count = 0U;
  for (int at = 0; at < ms; ++at) {
    fake_tick_set_now(++now_ms);
    for (unsigned n = 0U; n < SERVICES_PER_MS; ++n) {
      keyer_service();
      player_service();
      sidetone_service();
    }
    const bool is_on = (sidetone_state() == SIDETONE_STATE_RISING) || (sidetone_state() == SIDETONE_STATE_STEADY);
    if ((is_on != was_on) && (edge_count < EDGE_MAX)) {
      edges[edge_count++] = ((uint32_t)at << 1) | (is_on ? 1U : 0U);
      was_on = is_on;
    }
    for (unsigned n = 0U; n < EVENTS_PER_PASS; ++n) {
      const button_event_t event = buttons_poll();
      if (event == BUTTON_EVENT_NONE) {
        break;
      }
      app_handle(event);
    }
    app_poll();
    sidetone_poll();
    if (app_needs_redraw()) {
      app_render();
      is_drawn = 1;
    }
  }
  if (is_drawn != 0) {
    for (int y = 0; y < 64; ++y) {
      for (int x = 0; x < 128; ++x) {
        pixels[(y * 128) + x] = lcd_fb_get_pixel((int16_t)x, (int16_t)y) ? 1U : 0U;
      }
    }
  }
  return is_drawn;
}
