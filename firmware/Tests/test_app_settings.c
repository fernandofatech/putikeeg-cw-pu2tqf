/*
 * SPDX-FileCopyrightText: 2026 Fernando Azevedo PU2TQF
 * SPDX-License-Identifier: BSD-3-Clause
 */

/* Defaults, ranges and storage of the settings in this firmware. */
#include <string.h>

#include "fake_iap.h"
#include "settings/settings.h"
#include "test_assert.h"
#include "util/crc8.h"

static const uint16_t defaults[] = {600, 20, 8, 12, 12, 3, 1, 5, 8, 32, 0, 2, 6, 0, 0, 0, 0};
static const uint16_t mins[] = {400, 5, 5, 5, 5, 0, 0, 4, 0, 0, 0, 0, 4, 0, 0, 0, 0};
static const uint16_t maxes[] = {1000, 50, 50, 50, 50, 3, 1, 8, 10, 63, 1, 2, 12, 1, 1, 1, 1};
_Static_assert(sizeof(defaults) == SETTINGS_ID_COUNT * sizeof(uint16_t), "one default per setting");

static void test_defaults_and_ranges(void) {
  fake_iap_reset();
  TEST_ASSERT_EQUAL(SETTINGS_LOAD_NO_RECORD, settings_load());
  for (uint8_t id = 0; id < SETTINGS_ID_COUNT; ++id) TEST_ASSERT_EQUAL(defaults[id], settings_get(id));
  (void)settings_set(SETTINGS_ID_RX_WPM, 50U);
  (void)settings_set(SETTINGS_ID_TX_WPM, 50U);
  for (uint8_t id = 0; id < SETTINGS_ID_COUNT; ++id) {
    (void)settings_set(id, 0xFFFFU);
    TEST_ASSERT_EQUAL(maxes[id], settings_get(id));
  }
  for (uint8_t id = 0; id < SETTINGS_ID_COUNT; ++id) {
    (void)settings_set(id, 0U);
    TEST_ASSERT_EQUAL(mins[id], settings_get(id));
  }
}

/* Each setting alone survives a restart and changes no other setting. */
static void test_storage(void) {
  for (uint8_t id = 0; id < SETTINGS_ID_COUNT; ++id) {
    uint16_t before[SETTINGS_ID_COUNT];
    fake_iap_reset();
    (void)settings_load();
    if (!settings_set(id, mins[id])) TEST_ASSERT(settings_set(id, maxes[id]));
    for (uint8_t n = 0; n < SETTINGS_ID_COUNT; ++n) before[n] = settings_get(n);
    TEST_ASSERT_EQUAL(SETTINGS_SAVE_OK, settings_save_if_changed());
    TEST_ASSERT_EQUAL(SETTINGS_LOAD_OK, settings_load());
    for (uint8_t n = 0; n < SETTINGS_ID_COUNT; ++n) TEST_ASSERT_EQUAL(before[n], settings_get(n));
  }
}

/* Every single-bit error of the record is found and gives the defaults. */
static void test_bad_record(void) {
  fake_iap_reset();
  (void)settings_load();
  (void)settings_set(SETTINGS_ID_LANGUAGE, 1U);
  (void)settings_save_if_changed();
  for (unsigned bit = 0; bit < 8U * SETTINGS_RECORD_SIZE; ++bit) {
    fake_iap_memory()[bit / 8U] ^= (uint8_t)(1U << (bit % 8U));
    TEST_ASSERT(settings_load() != SETTINGS_LOAD_OK);
    TEST_ASSERT_EQUAL(0U, settings_get(SETTINGS_ID_LANGUAGE));
    fake_iap_memory()[bit / 8U] ^= (uint8_t)(1U << (bit % 8U));
  }
  TEST_ASSERT_EQUAL(SETTINGS_LOAD_OK, settings_load());
}

/* A power loss at any operation of a save leaves the old or the new record, or none: never a mix. */
static void test_power_loss(void) {
  for (size_t operation = 1; operation < 40U; ++operation) {
    fake_iap_reset();
    (void)settings_load();
    (void)settings_set(SETTINGS_ID_TONE_HZ, 700U);
    (void)settings_save_if_changed();
    (void)settings_set(SETTINGS_ID_TONE_HZ, 800U);
    fake_iap_clear_counters();
    fake_iap_set_power_loss_after(operation);
    (void)settings_save_if_changed();
    fake_iap_clear_counters();
    (void)settings_load();
    const uint16_t tone = settings_get(SETTINGS_ID_TONE_HZ);
    TEST_ASSERT(tone == 600U || tone == 800U);
  }
}

/* The records of the earlier UT2UBM firmware (versions 1 to 4, all at its defaults) still load. */
static void test_old_records(void) {
  static const uint8_t records[4][SETTINGS_RECORD_SIZE] = {
      {0x43, 0x57, 0x01, 0x58, 0x02, 0x20, 0x20, 0x14, 0x14, 0x02, 0x01, 0x05, 0x08, 0x20, 0x54, 0xFF},
      {0x43, 0x57, 0x02, 0x58, 0x02, 0x20, 0x20, 0x14, 0x14, 0x02, 0x09, 0x05, 0x08, 0x20, 0x03, 0xFF},
      {0x43, 0x57, 0x03, 0x58, 0x02, 0x20, 0x20, 0x14, 0x14, 0x02, 0x69, 0x05, 0x08, 0x20, 0x0B, 0xFF},
      {0x43, 0x57, 0x04, 0x58, 0x02, 0x20, 0x20, 0x14, 0x14, 0x02, 0x69, 0x05, 0x08, 0x20, 0x00, 0xD4}};
  for (unsigned n = 0; n < 4U; ++n) {
    fake_iap_reset();
    memcpy(fake_iap_memory(), records[n], SETTINGS_RECORD_SIZE);
    TEST_ASSERT_EQUAL(SETTINGS_LOAD_OK, settings_load());
    TEST_ASSERT_EQUAL(600U, settings_get(SETTINGS_ID_TONE_HZ));
    TEST_ASSERT_EQUAL(32U, settings_get(SETTINGS_ID_RX_WPM));
    TEST_ASSERT_EQUAL(20U, settings_get(SETTINGS_ID_TX_WPM));
    TEST_ASSERT_EQUAL(2U, settings_get(SETTINGS_ID_KEY_TYPE));
    TEST_ASSERT_EQUAL(32U, settings_get(SETTINGS_ID_CONTRAST));
    TEST_ASSERT_EQUAL(6U, settings_get(SETTINGS_ID_RAMP_MS));
  }
}

int main(void) {
  TEST_RUN(test_defaults_and_ranges);
  TEST_RUN(test_storage);
  TEST_RUN(test_bad_record);
  TEST_RUN(test_power_loss);
  TEST_RUN(test_old_records);
  return TEST_FINISH();
}
