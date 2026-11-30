#ifndef TEST_COMMON_H
#define TEST_COMMON_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "errors.h"
#define BREAK_IF_ACTION(condition, action) { if((condition)) { {action;} break; } }
#define BREAK_IF(condition) { if((condition)) { break; } }
#define MIN(a,b) ((a) < (b) ? (a) : (b))
#endif
