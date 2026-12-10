#pragma once

#include <stdbool.h>
#include <stdint.h>

enum { TIMER_ACCENT_DEFAULT=0, TIMER_ACCENT_COUNT=11 };
uint8_t timer_accent_load(void);
bool timer_accent_save(uint8_t accent);
