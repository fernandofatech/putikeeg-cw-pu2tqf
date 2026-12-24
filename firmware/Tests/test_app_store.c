/*
 * SPDX-FileCopyrightText: 2026 Fernando Azevedo PU2TQF
 * SPDX-License-Identifier: BSD-3-Clause
 */

/* The progress has two copies: a power loss at any moment of a save must keep the last good progress. */
#include <string.h>

#include "app/store.h"
#include "fake_iap.h"
#include "test_assert.h"

static void test_power_loss(void) {
  for (size_t operation = 1; operation < 260U; ++operation) {
    fake_iap_reset();
    store_load();
    for (uint8_t n = 1; n <= 3U; ++n) {
      store.best[0] = n;
      TEST_ASSERT(store_save());
    }
    store.best[0] = 4U;
    fake_iap_clear_counters();
    fake_iap_set_power_loss_after(operation);
    (void)store_save();
    fake_iap_clear_counters();
    store_load();
    TEST_ASSERT(store.best[0] == 3U || store.best[0] == 4U);
    TEST_ASSERT(strcmp(store.call, "PU2TQF") == 0);
  }
}

static void test_sequence_wraps(void) {
  fake_iap_reset();
  store_load();
  for (unsigned n = 0; n < 600U; ++n) {
    store.top_speed = (uint8_t)n;
    TEST_ASSERT(store_save());
    store.top_speed = 0xEEU;
    store_load();
    TEST_ASSERT_EQUAL((uint8_t)n, store.top_speed);
  }
}

int main(void) {
  TEST_RUN(test_power_loss);
  TEST_RUN(test_sequence_wraps);
  return TEST_FINISH();
}
