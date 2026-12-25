#include "../../tec.h"

/*
 * Tests run in the order they are defined (previously alphabetical).
 * Names are deliberately in reverse alphabetical order.
 */

static int ordering_step = 0;

TEC(source_order, zz_defined_first) {
    TEC_ASSERT_EQ(ordering_step, 0);
    ordering_step = 1;
}

TEC(source_order, mm_defined_second) {
    TEC_ASSERT_EQ(ordering_step, 1);
    ordering_step = 2;
}

TEC(source_order, aa_defined_third) { TEC_ASSERT_EQ(ordering_step, 2); }
