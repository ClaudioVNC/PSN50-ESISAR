#include "filter_select.h"

filter_selection_t filter_select_from_switches(uint32_t switches) {
    if (switches & UINT32_C(0x01)) {
        return FILTER_1;
    }
    if (switches & UINT32_C(0x02)) {
        return FILTER_2;
    }
    if (switches & UINT32_C(0x04)) {
        return FILTER_3;
    }
    if (switches & UINT32_C(0x08)) {
        return FILTER_4;
    }
    return FILTER_ORIGINAL;
}
