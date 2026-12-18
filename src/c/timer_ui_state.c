#include "timer_ui_state.h"

#include <string.h>

unsigned timer_ui_window_path(Screen screen,Screen edit_return,Screen appearance_return,Screen path[4]) {
  unsigned count=0;path[count++]=SCREEN_LIST;
  if(screen==SCREEN_LIST)return count;
  if(screen==SCREEN_ALARM){path[count++]=SCREEN_ALARM;return count;}
  if(screen==SCREEN_APPEARANCE) {
    if(appearance_return==SCREEN_OPTIONS) {
      path[count++]=SCREEN_DETAIL;
      path[count++]=SCREEN_OPTIONS;
    }
    path[count++]=SCREEN_APPEARANCE;
    return count;
  }
  if(screen==SCREEN_EDITOR&&edit_return==SCREEN_LIST){path[count++]=SCREEN_EDITOR;return count;}
  path[count++]=SCREEN_DETAIL;
  if(screen==SCREEN_SORT){path[count++]=SCREEN_OPTIONS;path[count++]=screen;return count;}
  if(screen==SCREEN_OPTIONS||screen==SCREEN_CONFIRM||
      (screen==SCREEN_EDITOR&&edit_return==SCREEN_OPTIONS))path[count++]=SCREEN_OPTIONS;
  if(screen==SCREEN_EDITOR||screen==SCREEN_CONFIRM)path[count++]=screen;
  return count;
}

unsigned timer_ui_ordered_menu_for_slot(const TimerCollection *collection,TimerSortOrder order,unsigned slot) {
  unsigned slots[TIMER_COLLECTION_CAPACITY];
  const unsigned count=timer_collection_ordered_slots(collection,order,slots);
  for(unsigned row=0;row<count;++row)if(slots[row]==slot)return row+1;
  return count?1:0;
}

unsigned timer_ui_menu_for_slot(const TimerCollection *collection,unsigned slot) {
  return timer_ui_ordered_menu_for_slot(collection,TIMER_SORT_DEFAULT,slot);
}

unsigned timer_ui_elapsed_pixels(uint32_t remaining, uint32_t duration, uint8_t width) {
  if(!duration||!width||remaining>=duration)return 0;
  const uint32_t elapsed=duration-remaining;
  /* Retain 32-bit math for ordinary countdowns; 24h caps remaining, not the
   * lifetime accumulated through repeated edits. */
  if(elapsed<=UINT32_MAX/UINT8_MAX)return elapsed*width/duration;
  return (unsigned)((uint64_t)elapsed*width/duration);
}

int timer_ui_compact_marker_left(int band_width,int clock_width) {
  const int overhead=TIMER_COMPACT_GLYPH+TIMER_COMPACT_GAP;
  if(band_width<overhead||clock_width<=0||clock_width>band_width-overhead)return -1;
  return (band_width-overhead-clock_width)/2;
}

bool timer_ui_needs_tick(const TimerUiView *view) {
  if (!view || !view->collection) return false;
  if (view->screen == SCREEN_DETAIL && view->selected < TIMER_COLLECTION_CAPACITY)
    return view->collection->slots[view->selected].state == ACTIVITY_TIMER_RUNNING;
  if (view->screen == SCREEN_LIST) {
    for(unsigned slot=0;slot<TIMER_COLLECTION_CAPACITY;++slot)
      if((view->visible_slots&(1u<<slot))&&
          view->collection->slots[slot].state==ACTIVITY_TIMER_RUNNING)return true;
  }
  return false;
}

static bool same(const char *first, const char *second) {
  return !strcmp(first ? first : "", second ? second : "");
}

bool timer_ui_chrome_changed(const TimerUiView *view, Screen previous_screen,
                             const char *previous_issue, const char *previous_status) {
  return view && (view->screen != previous_screen || !same(view->issue, previous_issue) ||
      (view->screen == SCREEN_OPTIONS && !same(view->status, previous_status)));
}
