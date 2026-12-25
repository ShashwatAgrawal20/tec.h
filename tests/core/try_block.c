#include "../../tec.h"

/*
 * In C (and C++ without exceptions), TEC_TRY_BLOCK used to overwrite the
 * runner's jump target, so every fatal assertion *after* the block silently
 * stopped aborting the test.
 */

static volatile int try_block_after_reached = 0;

TEC_XFAIL(try_block, fatal_assert_after_block_still_aborts) {
    TEC_TRY_BLOCK({ TEC_ASSERT_EQ(1, 2); });
    TEC_ASSERT_EQ(3, 4);
    try_block_after_reached = 1;
}

TEC(try_block, previous_test_aborted_after_the_block) {
    TEC_ASSERT_EQ(try_block_after_reached, 0);
}

static volatile int try_block_inner_reached = 0;

TEC_XFAIL(try_block, failure_jumps_to_end_of_block) {
    TEC_TRY_BLOCK({
        TEC_ASSERT_EQ(1, 2);
        try_block_inner_reached = 1;
    });
    try_block_inner_reached = 2;
}

TEC(try_block, previous_test_continued_after_the_block) {
    TEC_ASSERT_EQ(try_block_inner_reached, 2);
}

TEC(try_block, commas_inside_the_block) {
    int a = 1, b = 2;
    TEC_TRY_BLOCK(int c = 3, d = 4; TEC_ASSERT_EQ(a + b, c);
                  TEC_ASSERT_EQ(d, 4););
}
