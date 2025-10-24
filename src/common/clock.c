#include "clock.h"
#include "platform.h"

void clock_set(clock* clk) {
    clk->start = platform_get_time();
    clk->elapsed = 0;
}

void clock_update(clock* clk) {
    clk->elapsed = platform_get_time() - clk->start;
}