#include <pebble.h>
#include "timer_sort.h"

// Display preference only: never changes timer collection storage or wakeups.
#define TIMER_SORT_KEY 2109

TimerSortOrder timer_sort_load(void) {
  return persist_exists(TIMER_SORT_KEY) &&
      persist_get_size(TIMER_SORT_KEY) == (int)sizeof(int32_t) &&
      persist_read_int(TIMER_SORT_KEY) == TIMER_SORT_DURATION ?
      TIMER_SORT_DURATION : TIMER_SORT_DEFAULT;
}

bool timer_sort_save(TimerSortOrder order) {
  if (order != TIMER_SORT_DEFAULT && order != TIMER_SORT_DURATION) return false;
  if (timer_sort_load() == order) return true;
  return persist_write_int(TIMER_SORT_KEY, order) == (int)sizeof(int32_t) &&
      persist_get_size(TIMER_SORT_KEY) == (int)sizeof(int32_t) &&
      persist_read_int(TIMER_SORT_KEY) == (int32_t)order;
}
