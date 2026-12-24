/*
 * SPDX-FileCopyrightText: 2026 Fernando Azevedo PU2TQF
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "app/keyin.h"

#include "app/store.h"
#include "board/paddle_pins.h"
#include "buttons/buttons.h"
#include "cw/keyer.h"
#include "cw/morse.h"
#include "mcu/compiler.h"
#include "settings/settings.h"
#include "sidetone/sidetone.h"
#include "tick/tick.h"

#define CONTACT_TIP 1U
#define CONTACT_RING 2U
#define DEBOUNCE_MS 12U
#define MONO_PLUG_MS 400U /* a ring that stays closed this long is the sleeve of a mono plug */

static MEM_XDATA uint8_t keyin_code;
static MEM_XDATA char keyin_last;
static MEM_XDATA uint8_t keyin_type;
static MEM_XDATA bool keyin_was_ring_open;
static MEM_XDATA bool keyin_is_auto;
static MEM_XDATA uint16_t keyin_ring_start;

static MEM_XDATA uint8_t detect_step;
static MEM_XDATA bool detect_is_armed; /* the press of the enter button that led here is over */
static MEM_XDATA uint8_t detect_first;
static MEM_XDATA uint8_t detect_contacts; /* debounced */
static MEM_XDATA uint8_t detect_sample;
static MEM_XDATA uint8_t detect_pressed; /* all contacts of this press */
static MEM_XDATA uint16_t detect_since;
static MEM_XDATA uint16_t detect_press_start;
static MEM_XDATA uint16_t detect_first_ms;

static uint8_t read_contacts(void) {
  uint8_t contacts = 0U;
  if (PADDLE_PINS_IS_TIP_CLOSED()) {
    contacts |= CONTACT_TIP;
  }
  if (PADDLE_PINS_IS_RING_CLOSED()) {
    contacts |= CONTACT_RING;
  }
  return contacts;
}

static void start_keyer(void) {
  static MEM_XDATA bool is_swapped;
  static MEM_XDATA uint8_t wpm;
  static MEM_XDATA uint8_t eff_wpm;

  is_swapped = false;
  if (keyin_is_auto) {
    if (store.key == STORE_KEY_PADDLE_SWAPPED) {
      is_swapped = true;
    }
  } else if (settings_get(SETTINGS_ID_PADDLE_SWAP) != 0U) {
    is_swapped = true;
  }
  wpm = (uint8_t)settings_get(SETTINGS_ID_TX_WPM);
  eff_wpm = (uint8_t)settings_get(SETTINGS_ID_TX_EFF_WPM);
  keyin_flush();
  keyer_start(keyin_type, is_swapped, wpm, eff_wpm);
}

void keyin_start(void) {
  buttons_set_enter_enabled(false);
  sidetone_set_tone_hz(settings_get(SETTINGS_ID_TONE_HZ));
  keyin_type = (uint8_t)settings_get(SETTINGS_ID_KEY_TYPE);
  keyin_is_auto = false;
  if (keyin_type == SETTINGS_KEY_AUTO) {
    keyin_is_auto = true;
    keyin_type = (store.key == STORE_KEY_STRAIGHT) ? KEYER_KEY_STRAIGHT : KEYER_KEY_IAMBIC_B;
  }
  keyin_was_ring_open = true;
  if (PADDLE_PINS_IS_RING_CLOSED()) {
    keyin_was_ring_open = false;
  }
  keyin_ring_start = tick_now();
  start_keyer();
}

void keyin_stop(void) {
  keyer_stop();
  buttons_set_enter_enabled(true);
}

void keyin_flush(void) { keyin_code = MORSE_PATTERN_EMPTY; }

char keyin_char(void) { return keyin_last; }

uint8_t keyin_pattern(void) { return keyin_code; }

bool keyin_needs_detection(void) {
  return (store.key == STORE_KEY_UNKNOWN) && (settings_get(SETTINGS_ID_KEY_TYPE) == SETTINGS_KEY_AUTO);
}

/*
 * Auto follows a plug change. A ring closed from the start is a mono plug: straight key. A ring that closes after it
 * was open is a dah of a paddle.
 */
static void follow_plug(void) {
  if (!PADDLE_PINS_IS_RING_CLOSED()) {
    keyin_was_ring_open = true;
    return;
  }
  if (keyin_was_ring_open) {
    if ((keyin_type == KEYER_KEY_STRAIGHT) && !PADDLE_PINS_IS_TIP_CLOSED()) {
      keyin_type = KEYER_KEY_IAMBIC_B;
      start_keyer();
    }
  } else if ((keyin_type != KEYER_KEY_STRAIGHT) && (tick_elapsed_since(keyin_ring_start) >= MONO_PLUG_MS)) {
    keyin_type = KEYER_KEY_STRAIGHT;
    start_keyer();
  }
}

uint8_t keyin_poll(void) {
  const keyer_event_t event = keyer_read_event();

  if ((event == KEYER_EVENT_DIT) || (event == KEYER_EVENT_DAH)) {
    keyin_code = morse_add_element(keyin_code, event == KEYER_EVENT_DAH);
    return KEYIN_ELEMENT;
  }
  if (event == KEYER_EVENT_CHAR_GAP) {
    keyin_last = morse_decode(keyin_code);
    keyin_flush();
    return KEYIN_CHAR;
  }
  if (event == KEYER_EVENT_WORD_GAP) {
    return KEYIN_WORD;
  }
  if (event == KEYER_EVENT_OVERFLOW) {
    keyin_code = MORSE_PATTERN_INVALID;
  } else if (keyin_is_auto) {
    follow_plug();
  }
  return KEYIN_NONE;
}

void keyin_detect_start(void) {
  buttons_set_enter_enabled(false);
  sidetone_set_tone_hz(settings_get(SETTINGS_ID_TONE_HZ));
  detect_step = KEYIN_DETECT_DIT;
  detect_contacts = 0U;
  detect_sample = 0U;
  detect_pressed = 0U;
  detect_is_armed = false;
  detect_since = tick_now();
}

void keyin_detect_stop(void) {
  sidetone_set_on(false);
  buttons_set_enter_enabled(true);
}

static void detect_finish_press(void) {
  static MEM_XDATA uint16_t length;

  length = (uint16_t)(detect_since - detect_press_start);
  if (detect_step != KEYIN_DETECT_DAH) {
    detect_first = detect_pressed;
    detect_first_ms = length;
    detect_step =
        ((detect_pressed == CONTACT_TIP) || (detect_pressed == CONTACT_RING)) ? KEYIN_DETECT_DAH : KEYIN_DETECT_RETRY;
  } else if ((detect_first | detect_pressed) == (CONTACT_TIP | CONTACT_RING)) {
    /* Two contacts, one after the other: a paddle. The dit side came first. */
    if (detect_pressed == (CONTACT_TIP | CONTACT_RING)) {
      detect_step = KEYIN_DETECT_RETRY;
    } else {
      store.key = (detect_first == CONTACT_TIP) ? STORE_KEY_PADDLE : STORE_KEY_PADDLE_SWAPPED;
      detect_step = KEYIN_DETECT_DONE;
    }
  } else if ((detect_first == CONTACT_TIP) && (length > (uint16_t)(detect_first_ms + (detect_first_ms / 2U)))) {
    /* The same contact, short and then long: a straight key. */
    store.key = STORE_KEY_STRAIGHT;
    detect_step = KEYIN_DETECT_DONE;
  } else {
    detect_step = KEYIN_DETECT_RETRY;
  }
}

uint8_t keyin_detect_poll(void) {
  const uint8_t contacts = read_contacts();

  if (detect_step == KEYIN_DETECT_DONE) {
    return detect_step;
  }
  if (!detect_is_armed) {
    /* The enter button is the tip contact, so its own release must not count as a dit. */
    if ((contacts & CONTACT_TIP) != 0U) {
      detect_since = tick_now();
    } else if (tick_elapsed_since(detect_since) >= DEBOUNCE_MS) {
      detect_is_armed = true;
    }
    return detect_step;
  }
  if (contacts != detect_sample) {
    detect_sample = contacts;
    detect_since = tick_now();
    return detect_step;
  }
  if (contacts == detect_contacts) {
    if ((contacts == CONTACT_RING) && (detect_step != KEYIN_DETECT_DAH) &&
        (tick_elapsed_since(detect_press_start) >= (3U * MONO_PLUG_MS))) {
      /* Nobody holds a dit this long: the sleeve of a mono plug closes the ring. */
      store.key = STORE_KEY_STRAIGHT;
      detect_step = KEYIN_DETECT_DONE;
      sidetone_set_on(false);
    }
    return detect_step;
  }
  if (tick_elapsed_since(detect_since) < DEBOUNCE_MS) {
    return detect_step;
  }
  if (detect_contacts == 0U) {
    detect_press_start = detect_since;
    detect_pressed = 0U;
    sidetone_set_on(true);
  }
  detect_contacts = contacts;
  detect_pressed |= contacts;
  if (contacts == 0U) {
    sidetone_set_on(false);
    detect_finish_press();
  }
  return detect_step;
}
