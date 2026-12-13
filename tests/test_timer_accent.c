#include "../src/c/timer_accent.h"
#include <assert.h>
#include <stdio.h>

static int32_t saved;
static int size, writes, fail;
bool persist_exists(uint32_t key){assert(key==2108);return size>0;}
int persist_get_size(uint32_t key){assert(key==2108);return size;}
int32_t persist_read_int(uint32_t key){assert(key==2108);return saved;}
int persist_write_int(uint32_t key,int32_t value){
  assert(key==2108);writes++;
  if(fail)return -1;
  saved=value;size=sizeof(value);return size;
}
int main(void){
  assert(timer_accent_load()==TIMER_ACCENT_DEFAULT);
  assert(timer_accent_save(TIMER_ACCENT_DEFAULT)&&!writes);
  for(unsigned i=1;i<TIMER_ACCENT_COUNT;++i){
    assert(timer_accent_save(i)&&timer_accent_load()==i);
    assert(timer_accent_save(i)&&writes==(int)i);
  }
  fail=1;assert(!timer_accent_save(1));
  assert(timer_accent_load()==10);
  fail=0;assert(timer_accent_save(0)&&timer_accent_load()==0);
  assert(!timer_accent_save(TIMER_ACCENT_COUNT));
  saved=-1;assert(timer_accent_load()==0);
  saved=1;size=2;assert(timer_accent_load()==0);
  puts("Timer accent: IDs, old storage fallback, verified setting commits and failed save passed");
}
