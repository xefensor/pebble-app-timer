#include "../src/c/timer_sort.h"
#include <assert.h>
#include <stdio.h>

static int32_t saved;
static int size, writes, fail;
bool persist_exists(uint32_t key){assert(key==2109);return size>0;}
int persist_get_size(uint32_t key){assert(key==2109);return size;}
int32_t persist_read_int(uint32_t key){assert(key==2109);return saved;}
int persist_write_int(uint32_t key,int32_t value){
  assert(key==2109);writes++;
  if(fail)return -1;
  saved=value;size=sizeof(value);return size;
}
int main(void) {
  assert(timer_sort_load()==TIMER_SORT_DEFAULT);
  assert(timer_sort_save(TIMER_SORT_DEFAULT)&&!writes);
  assert(timer_sort_save(TIMER_SORT_DURATION)&&writes==1);
  assert(timer_sort_load()==TIMER_SORT_DURATION);
  assert(timer_sort_save(TIMER_SORT_DURATION)&&writes==1);
  fail=1;
  assert(!timer_sort_save(TIMER_SORT_DEFAULT));
  assert(timer_sort_load()==TIMER_SORT_DURATION);
  fail=0;
  assert(timer_sort_save(TIMER_SORT_DEFAULT));
  assert(timer_sort_load()==TIMER_SORT_DEFAULT);
  assert(!timer_sort_save((TimerSortOrder)2));
  saved=-1;
  assert(timer_sort_load()==TIMER_SORT_DEFAULT);
  saved=TIMER_SORT_DURATION;size=2;
  assert(timer_sort_load()==TIMER_SORT_DEFAULT);
  puts("Timer sort: persistent preference, fallback and save failure passed");
}
