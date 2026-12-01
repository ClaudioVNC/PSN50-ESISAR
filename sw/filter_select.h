#ifndef FILTER_SELECT_H
#define FILTER_SELECT_H

#include <stdint.h>

typedef enum {
    FILTER_ORIGINAL = 0,
    FILTER_1 = 1,
    FILTER_2 = 2,
    FILTER_3 = 3,
    FILTER_4 = 4
} filter_selection_t;

filter_selection_t filter_select_from_switches(uint32_t switches);

#endif
