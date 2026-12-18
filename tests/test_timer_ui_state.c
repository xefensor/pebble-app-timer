#include "../src/c/timer_ui_state.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void sorting_preserves_identity(void) {
  TimerCollection timers;
  timer_collection_init(&timers, 42, 1000);
  const uint32_t durations[] = {600, 30, 120, 120, 300, 240, 60};
  for (unsigned i = 0; i < sizeof(durations)/sizeof(*durations); ++i) {
    assert(timer_collection_create(&timers, durations[i], 1000) == (int)i);
    assert(timer_collection_reset(&timers, i, 1000));
  }
  // 300s finishes before a 240s timer started sufficiently later.
  assert(timer_collection_restart(&timers, 4, 1000));
  assert(timer_collection_restart(&timers, 5, 1100));
  assert(timer_collection_restart(&timers, 6, 1100));
  assert(timer_collection_pause(&timers, 6, 1110));
  const unsigned expected[] = {4, 5, 6, 1, 2, 3, 0};
  const unsigned default_order[] = {4, 5, 6, 0, 1, 2, 3};
  const TimerCollection before = timers;
  for (unsigned i = 0; i < sizeof(expected)/sizeof(*expected); ++i) {
    assert(timer_collection_ordered_slot(&timers, TIMER_SORT_DURATION, i) == (int)expected[i]);
    assert(timer_collection_ordered_slot(&timers, TIMER_SORT_DEFAULT, i) == (int)default_order[i]);
    assert(timer_ui_ordered_menu_for_slot(&timers, TIMER_SORT_DURATION, expected[i]) == i + 1);
  }
  assert(timer_collection_ordered_slot(&timers, TIMER_SORT_DURATION, 7) == -1);
  assert(!memcmp(&timers, &before, sizeof(timers)));
  assert(timer_collection_edit(&timers, 3, 15, 1110));
  assert(timer_ui_ordered_menu_for_slot(&timers, TIMER_SORT_DURATION, 3) == 4);
  assert(timer_collection_ordered_slot(&timers, TIMER_SORT_DURATION, 3) == 3);
  assert(timer_collection_restart(&timers, 3, 1110));
  assert(timer_collection_ordered_slot(&timers, TIMER_SORT_DURATION, 0) == 3);
  assert(timer_collection_delete(&timers, 3, 1110));
  assert(timer_collection_ordered_slot(&timers, TIMER_SORT_DURATION, 0) == 4);
}

int main(void) {
  sorting_preserves_identity();
  assert(timer_ui_elapsed_pixels(600,600,122)==0);
  assert(timer_ui_elapsed_pixels(480,600,122)==24);
  assert(timer_ui_elapsed_pixels(300,600,176)==88);
  assert(timer_ui_elapsed_pixels(0,600,176)==176);
  assert(timer_ui_elapsed_pixels(0,ACTIVITY_TIMER_MAX_SECONDS,255)==255);
  assert(timer_ui_elapsed_pixels(601,600,122)==0);
  assert(timer_ui_elapsed_pixels(0,0,122)==0);
  assert(timer_ui_elapsed_pixels(0,UINT32_MAX,122)==122);
  assert(timer_ui_elapsed_pixels(60000,120000,122)==61);
  assert(timer_ui_elapsed_pixels(65535,UINT32_MAX,176)==175);
  assert(timer_ui_elapsed_pixels(0,86520,176)==176);
  assert(timer_ui_compact_marker_left(75,54)==-1);
  assert(timer_ui_compact_marker_left(76,54)==0);
  assert(timer_ui_compact_marker_left(120,54)==22);
  assert(timer_ui_compact_marker_left(100,0)==-1);
  Screen path[4];
  assert(timer_ui_window_path(SCREEN_LIST,SCREEN_LIST,SCREEN_LIST,path)==1&&path[0]==SCREEN_LIST);
  assert(timer_ui_window_path(SCREEN_EDITOR,SCREEN_LIST,SCREEN_LIST,path)==2&&path[1]==SCREEN_EDITOR);
  assert(timer_ui_window_path(SCREEN_EDITOR,SCREEN_OPTIONS,SCREEN_LIST,path)==4&&path[1]==SCREEN_DETAIL&&path[2]==SCREEN_OPTIONS&&path[3]==SCREEN_EDITOR);
  assert(timer_ui_window_path(SCREEN_CONFIRM,SCREEN_DETAIL,SCREEN_LIST,path)==4&&path[3]==SCREEN_CONFIRM);
  assert(timer_ui_window_path(SCREEN_ALARM,SCREEN_OPTIONS,SCREEN_LIST,path)==2&&path[1]==SCREEN_ALARM);
  assert(timer_ui_window_path(SCREEN_APPEARANCE,SCREEN_EDITOR,SCREEN_LIST,path)==2&&path[1]==SCREEN_APPEARANCE);
  assert(timer_ui_window_path(SCREEN_APPEARANCE,SCREEN_EDITOR,SCREEN_OPTIONS,path)==4&&path[2]==SCREEN_OPTIONS&&path[3]==SCREEN_APPEARANCE);
  assert(timer_ui_window_path(SCREEN_SORT,SCREEN_EDITOR,SCREEN_LIST,path)==4&&path[2]==SCREEN_OPTIONS&&path[3]==SCREEN_SORT);
  TimerCollection collection;
  timer_collection_init(&collection, 42, 1000);
  for (unsigned i = 0; i < TIMER_COLLECTION_CAPACITY; ++i)
    assert(timer_collection_create(&collection, 60 + i * 60, 1000) == (int)i);
  for (unsigned i = 1; i < TIMER_COLLECTION_CAPACITY; ++i)
    assert(timer_collection_pause(&collection, i, 1010));
  TimerUiView view = {.screen=SCREEN_LIST, .collection=&collection, .menu=1,
      .now=1010,.visible_slots=1};
  assert(timer_ui_needs_tick(&view));
  view.visible_slots=0xfe;
  assert(!timer_ui_needs_tick(&view));
  /* Reordering after an owner action restores by timer slot, never by old
   * row index. A paused timer moves below every running timer. */
  assert(timer_ui_menu_for_slot(&collection,0)==1);
  assert(timer_collection_resume(&collection,7,1010));
  assert(timer_ui_menu_for_slot(&collection,7)==2);
  assert(timer_collection_pause(&collection,0,1011));
  assert(timer_ui_menu_for_slot(&collection,7)==1);
  assert(timer_ui_menu_for_slot(&collection,0)==2);
  view.visible_slots=1u<<7;
  assert(timer_ui_needs_tick(&view));
  view.visible_slots=1;
  assert(!timer_ui_needs_tick(&view));
  /* Due processing still sees a running timer outside the native viewport. */
  assert(timer_collection_has_due(&collection,1480));
  assert(timer_collection_finish_due(&collection,1480)==(1u<<7));
  assert(!timer_collection_has_due(&collection,1480));
  assert(timer_collection_delete(&collection,7,1480));
  assert(timer_ui_menu_for_slot(&collection,7)==1);
  view.issue="Alarm not set";
  for (unsigned screen = SCREEN_EDITOR; screen <= SCREEN_CONFIRM; ++screen) {
    view.screen = (Screen)screen;
    view.selected = 1;
    assert(!timer_ui_needs_tick(&view));
  }
  assert(timer_collection_resume(&collection, 1, 1070));
  view.screen = SCREEN_DETAIL;
  assert(timer_ui_needs_tick(&view));
  view.selected = 2;
  assert(!timer_ui_needs_tick(&view));
  /* Transport state is invisible outside Options; critical warnings remain
   * immediately visible on every screen, including list and alarm. */
  for (unsigned screen = SCREEN_LIST; screen <= SCREEN_CONFIRM; ++screen) {
    view.screen = (Screen)screen;
    view.issue = NULL;
    view.status = "Shared with phone";
    assert(timer_ui_chrome_changed(&view, view.screen, NULL, "Waiting to share") ==
        (view.screen == SCREEN_OPTIONS));
    assert(!timer_ui_chrome_changed(&view, view.screen, NULL, "Shared with phone"));
    view.issue = "Changes not saved";
    assert(timer_ui_chrome_changed(&view, view.screen, NULL, view.status));
    assert(!timer_ui_chrome_changed(&view, view.screen, view.issue, view.status));
  }
  puts("timer UI state: native viewport clocks, selection identity, native completion and visible status invalidation passed");
  return 0;
}
