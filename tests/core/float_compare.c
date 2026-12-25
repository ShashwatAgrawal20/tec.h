#include "meta.h"

#include <math.h>

/*
 * TEC_ASSERT_FLOAT_EQ uses a relative tolerance (4 epsilons scaled by the
 * operands' magnitude) at the precision of the least precise operand.
 * Previously it used a fixed absolute tolerance of 4 * DBL_EPSILON, which
 * rejected nearly-equal large values and was meaningless for floats.
 */

TEC(float_compare, scales_with_magnitude) {
    double big = 1e10;
    double tiny = 1e-10;
    TEC_ASSERT_FLOAT_EQ(big * 3.0 / 3.0 + 1e-6, big);
    TEC_ASSERT_FLOAT_EQ(tiny * 3.0, 3e-10);
}

TEC(float_compare, float_precision) {
    float a = 0.1f;
    float sum = a + 0.2f;
    float third = 1.0f / 3.0f;
    TEC_ASSERT_FLOAT_EQ(sum, 0.3f);
    TEC_ASSERT_FLOAT_EQ(third * 3.0f, 1.0f);
}

TEC(float_compare, float_vs_double_uses_float_precision) {
    float f = 3.14f;
    TEC_ASSERT_FLOAT_EQ(f, 3.14);
}

TEC(float_compare, double_arithmetic) { TEC_ASSERT_FLOAT_EQ(0.1 + 0.2, 0.3); }

TEC(float_compare, equal_infinities) {
    double inf = INFINITY;
    TEC_ASSERT_FLOAT_EQ(inf, inf);
    TEC_ASSERT_FLOAT_EQ(-inf, -inf);
}

TEC(float_compare, rejects_real_differences) {
    double inf = INFINITY;
    double nan_value = NAN;
    float f = 1.0f;
    META_EXPECT_FAILS_WITH(TEC_EXPECT_FLOAT_EQ(1.0, 1.0001),
                           "Floating point equality failed");
    META_EXPECT_FAILS(TEC_EXPECT_FLOAT_EQ(1e10, 1e10 + 1e3));
    META_EXPECT_FAILS(TEC_EXPECT_FLOAT_EQ(f, 1.001f));
    META_EXPECT_FAILS(TEC_EXPECT_FLOAT_EQ(inf, 1.0));
    META_EXPECT_FAILS(TEC_EXPECT_FLOAT_EQ(inf, -inf));
    META_EXPECT_FAILS(TEC_EXPECT_FLOAT_EQ(nan_value, nan_value));
    META_EXPECT_FAILS(TEC_EXPECT_FLOAT_EQ(nan_value, 1.0));
}

TEC(float_compare, near_rejects_nan) {
    double nan_value = NAN;
    /* Previously `diff > tol` was false for NaN, so NaN always passed. */
    META_EXPECT_FAILS(TEC_EXPECT_NEAR(nan_value, 1.0, 1e9));
    META_EXPECT_FAILS(TEC_EXPECT_NEAR(1.0, nan_value, 1e9));
}

TEC(float_compare, near_still_works) {
    TEC_ASSERT_NEAR(3.1415, 3.141, 0.01);
    META_EXPECT_FAILS_WITH(TEC_EXPECT_NEAR(3.1415, 3.2, 0.01),
                           "Nearness assertion failed");
}
