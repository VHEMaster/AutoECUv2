#ifndef TEST_TIME_H
#define TEST_TIME_H
#include <stdint.h>
#define TIME_US_IN_MS 1000u
#define TIME_US_IN_S 1000000u
typedef uint32_t time_us_t;
extern time_us_t test_time;
static inline time_us_t time_now_us(void) { return test_time; }
static inline time_us_t time_diff(time_us_t a, time_us_t b) { return (a - b) & 0x03FFFFFFu; }
#endif
