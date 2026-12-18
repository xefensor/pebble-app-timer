#pragma once

#include "timer_collection.h"
#include <pebble-xoce-ui/metrics.h>
#include "timer_ui_motion.h"

typedef enum {
  SCREEN_LIST, SCREEN_EDITOR, SCREEN_DETAIL, SCREEN_ALARM, SCREEN_OPTIONS,
  SCREEN_CONFIRM, SCREEN_APPEARANCE, SCREEN_SORT, SCREEN_COUNT
} Screen;

typedef struct {
  Screen screen;
  const TimerCollection *collection;
  unsigned menu, selected, edit_field, option, confirm_choice;
  const uint32_t *edit;
  bool editing_new, editing_ready;
  bool dark, appearance_issue, accent_save_failed;
  uint8_t accent, accent_choice;
  TimerSortOrder sort_order, sort_choice;
  bool sort_save_failed;
  /* Emery Small/Medium/Large resolved once from preferred_content_size(). */
  unsigned text_size;
  bool context_above;
  uint8_t visible_slots;
  uint32_t now;
  const char *status, *issue;
  bool hourglass_transition;
  int16_t hourglass_angle;
  bool selection_transition;
  TimerMotionRect selection_rect;
  TimerValueMotion editor_motion;
  uint32_t editor_previous_value;
  int8_t action_offset[3];
} TimerUiView;

enum { TIMER_OPTION_APPEARANCE = 3, TIMER_OPTION_SORT, TIMER_OPTION_COUNT };

#define TIMER_OPTION_TOP 68
#define TIMER_OPTION_HEIGHT 38
#define TIMER_OPTION_STRIDE 44
#define TIMER_CONFIRM_TOP 160
#define TIMER_CONFIRM_HEIGHT XOCE_UI_CHOICE_HEIGHT
#define TIMER_CONFIRM_STRIDE XOCE_UI_CHOICE_STRIDE
static inline int timer_ui_option_top(const TimerUiView *view) {
  return view->issue&&view->issue[0]?94:TIMER_OPTION_TOP;
}

/* Native viewport membership includes partially visible rows during motion. */
unsigned timer_ui_ordered_menu_for_slot(const TimerCollection *collection, TimerSortOrder order, unsigned slot);
unsigned timer_ui_menu_for_slot(const TimerCollection *collection, unsigned slot);
/* Ordinary destinations own real windows; alarm attention replaces that path. */
unsigned timer_ui_window_path(Screen screen,Screen edit_return,Screen appearance_return,Screen path[4]);
/* Accumulated elapsed can exceed 24h after editing the remaining time. */
unsigned timer_ui_elapsed_pixels(uint32_t remaining, uint32_t duration, uint8_t width);
/* A compact neighbour may show both state glyph and countdown, or just the
 * clock when the visible circular chord becomes too narrow near an edge. */
enum { TIMER_COMPACT_GLYPH=16, TIMER_COMPACT_GAP=6 };
int timer_ui_compact_marker_left(int band_width,int clock_width);
bool timer_ui_needs_tick(const TimerUiView *view);
/* Transport state only appears in Options; critical issues appear everywhere. */
bool timer_ui_chrome_changed(const TimerUiView *view, Screen previous_screen,
                             const char *previous_issue, const char *previous_status);
