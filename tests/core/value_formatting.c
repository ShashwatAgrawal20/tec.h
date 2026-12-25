#include "meta.h"

/*
 * Regression tests: failure messages must show the actual values.
 * Previously, types without an exact _Generic match (long, long long, char,
 * bool, pointers, ...) printed the address of a temporary instead, e.g.
 * "Expected x == 6L, got 0x16dd666f0 != 0x16dd666e8".
 * Output is identical in C and C++.
 */

enum value_formatting_color { VF_RED, VF_GREEN };

TEC(value_formatting, builtin_integers) {
    short s = -3;
    unsigned short us = 65535;
    int i = -42;
    unsigned int ui = 42u;
    long l = -5L;
    unsigned long ul = 7UL;
    long long ll = -9000000000LL;
    unsigned long long ull = 18446744073709551615ULL;
    size_t sz = 42;

    META_FMT_IS(s, "-3");
    META_FMT_IS(us, "65535");
    META_FMT_IS(i, "-42");
    META_FMT_IS(ui, "42");
    META_FMT_IS(l, "-5");
    META_FMT_IS(ul, "7");
    META_FMT_IS(ll, "-9000000000");
    META_FMT_IS(ull, "18446744073709551615");
    META_FMT_IS(sz, "42");
}

TEC(value_formatting, fixed_width_integers) {
    int8_t i8 = INT8_MIN;
    uint8_t u8 = 200; /* a number, not a character */
    int64_t i64 = INT64_MIN;
    uint64_t u64 = UINT64_MAX;

    META_FMT_IS(i8, "-128");
    META_FMT_IS(u8, "200");
    META_FMT_IS(i64, "-9223372036854775808");
    META_FMT_IS(u64, "18446744073709551615");
}

TEC(value_formatting, chars_bools_enums) {
    char c = 'a';
    char nl = '\n';
    bool t = true;
    bool f = false;
    enum value_formatting_color e = VF_GREEN;

    META_FMT_IS(c, "'a' (97)");
    META_FMT_IS(nl, "'\\x0a' (10)");
    META_FMT_IS(t, "true");
    META_FMT_IS(f, "false");
    META_FMT_IS(e, "1");
}

TEC(value_formatting, floating_point_round_trips) {
    float f = 0.1f;
    double d = 0.1;
    double third = 1.0 / 3.0;

    META_FMT_IS(f, "0.100000001");
    META_FMT_IS(d, "0.10000000000000001");
    META_FMT_IS(third, "0.33333333333333331");
}

TEC(value_formatting, pointers_print_their_value) {
    int x = 0;
    int *p = &x;
    int *np = NULL;
    char expected[64];

    snprintf(expected, sizeof(expected), "0x%" PRIxPTR, (uintptr_t)p);
    META_FMT_IS(p, expected);
    META_FMT_IS(np, "NULL");
}

TEC(value_formatting, strings) {
    const char *s = "hi";
    const char *ns = NULL;

    META_FMT_IS(s, "\"hi\"");
    META_FMT_IS(ns, "NULL");
}

TEC(value_formatting, failure_messages_show_values) {
    long l = 5;
    char c = 'a';
    unsigned long long u = 1;
    int a = 0, b = 0;
    int *pa = &a, *pb = &b;
    char expected[128];

    META_EXPECT_FAILS_WITH(TEC_EXPECT_EQ(l, 6L), "got 5 != 6");
    /* 'b' is an int in C and a char in C++, so only the lhs is checked. */
    META_EXPECT_FAILS_WITH(TEC_EXPECT_EQ(c, 'b'), "got 'a' (97) != ");
    META_EXPECT_FAILS_WITH(TEC_EXPECT_EQ(u, 2ULL), "got 1 != 2");
    META_EXPECT_FAILS_WITH(TEC_EXPECT_NE(l, 5L), "Expected l != 5L, got 5 == 5");
    META_EXPECT_FAILS_WITH(TEC_EXPECT_GT(l, 9L), "got 5 <= 9");

    snprintf(expected, sizeof(expected), "got 0x%" PRIxPTR " != 0x%" PRIxPTR,
             (uintptr_t)pa, (uintptr_t)pb);
    META_EXPECT_FAILS_WITH(TEC_EXPECT_EQ(pa, pb), expected);
}

TEC(value_formatting, expressions_are_shown_as_written) {
    int value = 1;
#define VALUE_FORMATTING_LIMIT 2
    /* The macro name must appear, not its expansion. */
    META_EXPECT_FAILS_WITH(TEC_EXPECT_EQ(value, VALUE_FORMATTING_LIMIT),
                           "Expected value == VALUE_FORMATTING_LIMIT");
    META_EXPECT_FAILS_WITH(TEC_EXPECT(value == VALUE_FORMATTING_LIMIT),
                           "value == VALUE_FORMATTING_LIMIT");
#undef VALUE_FORMATTING_LIMIT
}

TEC(value_formatting, bit_fields_can_be_compared) {
    struct {
        unsigned int flag : 3;
    } bits = {5};
    TEC_ASSERT_EQ(bits.flag, 5u);
}

TEC(value_formatting, operand_names_do_not_collide) {
    /* Users' variables must not clash with names used inside the macros. */
    int _a = 1, _b = 2;
    TEC_ASSERT_EQ(_b, 2);
    TEC_ASSERT_EQ(_a, 1);
    TEC_ASSERT_LT(_a, _b);
}
