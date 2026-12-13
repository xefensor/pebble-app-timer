"""Inject watch SDK counters into the production tick/viewport functions."""
from pathlib import Path
import os
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
PRELUDE = r'''
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>
typedef unsigned TimeUnits;
typedef void MenuLayer;
typedef void ScrollLayer;
typedef struct {int y;} GPoint;
typedef struct {struct {int h; } size;} GRect;
typedef struct {void *collection; int screen,selected; uint32_t now; unsigned text_size; uint8_t visible_slots;} TimerUiView;
enum {SCREEN_LIST,SCREEN_DETAIL,SCREEN_OPTIONS};
static bool s_focused=true,s_have_drawn=true,finished,running=true;
static unsigned s_alarm_mask,s_selected,s_text_size,s_drawn_minute=30;
static uint32_t now=1801;
static int s_screen=SCREEN_DETAIL;
enum {TIMER_COLLECTION_CAPACITY=8, ACTIVITY_TIMER_RUNNING=2};
static struct {struct {int state;} slots[8];} s_collection;
static MenuLayer *s_list=(MenuLayer *)1;
static void *s_canvas=(void *)1;
static unsigned s_list_count=8,s_list_slots[]={0,1,2,3,4,5,6,7};
static int s_list_heights[]={30,30,30,30,30,30,30,30};
static unsigned owner,feedback,full,paint,probe,font,needed;
static int offset,viewport=200;
static uint8_t visible_seen;
static ScrollLayer *menu_layer_get_scroll_layer(MenuLayer *menu){(void)menu;probe++;return NULL;}
static GPoint scroll_layer_get_content_offset(ScrollLayer *scroll){(void)scroll;return (GPoint){offset};}
static void *menu_layer_get_layer(MenuLayer *menu){return menu;}
static GRect layer_get_frame(void *layer){(void)layer;return (GRect){{viewport}};}
#ifdef PBL_ROUND
static const bool s_list_action=true;
static const unsigned s_menu=2;
enum {TIMER_TYPE_MENU_TITLE};
static int timer_ui_new_row_height(const TimerUiView *view){assert(view->text_size==s_text_size);font++;return 30;}
typedef struct {int h;} TextSize;
static TextSize timer_native_type_measure(const char *text,unsigned size,int role,int width){
    (void)text;(void)size;(void)role;(void)width;font++;
    return (TextSize){18};
}
#endif
static uint32_t prv_now(void){return now;}
static bool prv_finish_at(uint32_t measured){assert(measured==now);owner++;return finished;}
static void timer_alarm_feedback_update(unsigned alarms){assert(alarms==s_alarm_mask);feedback++;}
static bool timer_ui_needs_tick(const TimerUiView *view){
    needed++;visible_seen=view->visible_slots;
    return (view->screen==SCREEN_DETAIL&&running)||(view->screen==SCREEN_LIST&&(visible_seen&1));
}
static void prv_refresh(void){full++;}
static void layer_mark_dirty(void *layer){assert(layer==s_canvas);paint++;}
'''
CASES = r'''
int main(void){
    /* 60 changing detail ticks, including two wall-clock header invalidations. */
    for(unsigned i=0;i<60;++i){now=1801+i;prv_tick(NULL,i?1:0);}
    assert(owner==60&&feedback==60&&paint==60&&!full&&!probe&&!font);
    running=false;now=1859;prv_tick(NULL,1);assert(paint==60);
    now=1860;prv_tick(NULL,1);assert(paint==61&&!full);
    s_drawn_minute=31;
    finished=true;prv_tick(NULL,1);
    finished=false;s_focused=false;prv_tick(NULL,1);
    assert(owner==64&&feedback==64&&paint==61&&!full&&!probe);
    s_focused=true;s_screen=SCREEN_LIST;offset=-90;
    /* An idle list cannot display a moving countdown. Do not query scroll
     * state or the Round 2 row metrics between wall-clock minute updates. */
    for(unsigned i=0;i<60;++i)prv_tick(NULL,1);
    assert(!full&&!probe&&!font&&owner==124&&feedback==124);
    s_collection.slots[0].state=ACTIVITY_TIMER_RUNNING;
    prv_tick(NULL,1);assert(!full&&probe==1&&!(visible_seen&1));
    offset=0;prv_tick(NULL,1);assert(full==1&&probe==2&&(visible_seen&1));
#ifdef PBL_ROUND
    assert(font==4); /* Two fixed native font measurements per viewport. */
#else
    assert(!font);
#endif
    /* Header invalidation can repaint without probing list visibility. */
    offset=-90;prv_tick(NULL,0);assert(full==2&&probe==2&&owner==127);
    puts("tick entry: 60 detail paints, zero full syncs; 60 idle list ticks, zero viewport / font probes; completion always checked");
}
'''

class TickWork(unittest.TestCase):
    def test_watch_entry_point_only_syncs_when_needed(self):
        main = (ROOT / 'src/c/main.c').read_text()
        body = main[main.index('static bool prv_list_has_running('):
                    main.index('static void prv_wakeup', main.index('static bool prv_list_has_running('))]
        with tempfile.TemporaryDirectory() as work:
            source = Path(work) / 'tick.c'
            binary = Path(work) / 'tick'
            source.write_text(PRELUDE + body + CASES)
            for macros in ([], ['-DPBL_ROUND']):
                subprocess.run([os.environ.get('CC', 'cc'), '-std=c99', '-Wall', '-Wextra',
                                '-Werror', '-pedantic', *macros, str(source), '-o', str(binary)], check=True)
                subprocess.run([str(binary)], check=True)
