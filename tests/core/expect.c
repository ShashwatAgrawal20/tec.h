#include "meta.h"

/*
 * TEC_EXPECT_* records a failure and keeps going; TEC_ASSERT_* aborts.
 * Every failure in a test is reported, not just the last one.
 */

static volatile int expect_reached_end = 0;
static bool expect_reported_all = false;

TEC_XFAIL(expect, failures_do_not_abort_the_test) {
    TEC_EXPECT_EQ(1, 2);
    TEC_EXPECT_TRUE(0);
    TEC_EXPECT_STR_EQ("a", "b");
    expect_reached_end = 1;
    expect_reported_all =
        tec_context.current_failed == 3 &&
        strstr(tec_context.failure_message, "Expected 1 == 2") != NULL &&
        strstr(tec_context.failure_message, "Expected 0 to be true") != NULL &&
        strstr(tec_context.failure_message, "\"a\" != \"b\"") != NULL;
}

TEC(expect, previous_test_ran_to_completion) {
    TEC_ASSERT_EQ(expect_reached_end, 1);
}

TEC(expect, previous_test_reported_every_failure) {
    TEC_ASSERT_TRUE(expect_reported_all);
}

TEC(expect, passing_expectations_count_as_passed) {
    const char *null_str = NULL;
    char buffer[4] = "abc";
    size_t before = tec_context.stats.passed_assertions;
    TEC_EXPECT_EQ(2, 2);
    TEC_EXPECT_NE(2, 3);
    TEC_EXPECT_NEAR(1.0, 1.05, 0.1);
    TEC_EXPECT_FLOAT_EQ(0.5, 0.5);
    TEC_EXPECT_STR_EQ("x", "x");
    TEC_EXPECT_NULL(null_str);
    TEC_EXPECT_NOT_NULL(buffer); /* arrays: no -Wnonnull-compare noise */
    TEC_EXPECT(1);
    TEC_EXPECT_FALSE(0);
    TEC_ASSERT_EQ(tec_context.stats.passed_assertions, before + 9);
}

TEC(expect, every_expect_variant_detects_failure) {
    const char *s = "x";
    const char *null_str = NULL;
    META_EXPECT_FAILS(TEC_EXPECT(0));
    META_EXPECT_FAILS(TEC_EXPECT_TRUE(0));
    META_EXPECT_FAILS(TEC_EXPECT_FALSE(1));
    META_EXPECT_FAILS(TEC_EXPECT_EQ(1, 2));
    META_EXPECT_FAILS(TEC_EXPECT_NE(1, 1));
    META_EXPECT_FAILS(TEC_EXPECT_GT(1, 2));
    META_EXPECT_FAILS(TEC_EXPECT_GE(1, 2));
    META_EXPECT_FAILS(TEC_EXPECT_LT(2, 1));
    META_EXPECT_FAILS(TEC_EXPECT_LE(2, 1));
    META_EXPECT_FAILS(TEC_EXPECT_NEAR(1.0, 2.0, 0.5));
    META_EXPECT_FAILS(TEC_EXPECT_FLOAT_EQ(1.0, 2.0));
    META_EXPECT_FAILS(TEC_EXPECT_STR_EQ("a", "b"));
    META_EXPECT_FAILS_WITH(TEC_EXPECT_NULL(s), "Expected s to be NULL, got \"x\"");
    META_EXPECT_FAILS(TEC_EXPECT_NOT_NULL(null_str));
}

static volatile int expect_assert_reached_end = 0;

TEC_XFAIL(expect, assert_still_aborts) {
    TEC_ASSERT_EQ(1, 2);
    expect_assert_reached_end = 1;
}

TEC(expect, previous_assert_aborted) {
    TEC_ASSERT_EQ(expect_assert_reached_end, 0);
}
