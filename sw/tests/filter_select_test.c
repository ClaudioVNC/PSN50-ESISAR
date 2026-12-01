#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "filter_select.h"

int main(void) {
    static const filter_selection_t expected[16] = {
        FILTER_ORIGINAL, FILTER_1, FILTER_2, FILTER_1,
        FILTER_3, FILTER_1, FILTER_2, FILTER_1,
        FILTER_4, FILTER_1, FILTER_2, FILTER_1,
        FILTER_3, FILTER_1, FILTER_2, FILTER_1
    };
    uint32_t switches;

    for (switches = 0; switches < 16; ++switches) {
        filter_selection_t actual = filter_select_from_switches(switches);
        filter_selection_t with_upper_bits =
            filter_select_from_switches(switches | UINT32_C(0xFFFFFFF0));

        if (actual != expected[switches] ||
            with_upper_bits != expected[switches]) {
            fprintf(stderr, "FAIL: switch mask 0x%lX: expected %d, got %d "
                    "(upper bits: %d).\n", (unsigned long)switches,
                    (int)expected[switches], (int)actual, (int)with_upper_bits);
            return EXIT_FAILURE;
        }
    }

    puts("PASS: all 16 switch combinations and ignored upper bits.");
    return EXIT_SUCCESS;
}
