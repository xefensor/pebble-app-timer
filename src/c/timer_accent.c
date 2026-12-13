#include <pebble.h>
#include "timer_accent.h"

#define TIMER_ACCENT_KEY 2108

uint8_t timer_accent_load(void) {
  if(!persist_exists(TIMER_ACCENT_KEY)||persist_get_size(TIMER_ACCENT_KEY)!=(int)sizeof(int32_t))
    return TIMER_ACCENT_DEFAULT;
  const int32_t saved=persist_read_int(TIMER_ACCENT_KEY);
  return saved>=0&&saved<TIMER_ACCENT_COUNT?(uint8_t)saved:TIMER_ACCENT_DEFAULT;
}

bool timer_accent_save(uint8_t accent) {
  if(accent>=TIMER_ACCENT_COUNT)return false;
  if(timer_accent_load()==accent)return true;
  return persist_write_int(TIMER_ACCENT_KEY,accent)==(int)sizeof(int32_t)&&
      persist_get_size(TIMER_ACCENT_KEY)==(int)sizeof(int32_t)&&persist_read_int(TIMER_ACCENT_KEY)==accent;
}
