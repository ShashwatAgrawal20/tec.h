#include "meta.h"

/*
 * C++-only regression tests. This file is a .c file so the existing build
 * picks it up; CI compiles all tests as C++ (TEC_FORCE_CPP / MSVC), which is
 * when these run.
 */
#ifdef __cplusplus
#include <memory>
#include <string>

enum class cpp_support_color : unsigned char { red = 1, green = 2 };

struct cpp_support_point {
    int x;
    bool operator==(const cpp_support_point &o) const { return x == o.x; }
    bool operator!=(const cpp_support_point &o) const { return x != o.x; }
};

static std::string cpp_support_make_string() { return "temporary"; }

TEC(cpp_support, enum_class_compares_and_prints) {
    cpp_support_color green = cpp_support_color::green;
    TEC_ASSERT_EQ(cpp_support_color::red, cpp_support_color::red);
    META_FMT_IS(green, "2");
    META_EXPECT_FAILS_WITH(TEC_EXPECT_EQ(green, cpp_support_color::red),
                           "got 2 != 1");
}

TEC(cpp_support, type_without_ostream_operator) {
    cpp_support_point a = {1};
    cpp_support_point b = {1};
    cpp_support_point c = {2};
    TEC_ASSERT_EQ(a, b);
    META_EXPECT_FAILS_WITH(TEC_EXPECT_EQ(a, c), "{4-byte object <");
}

TEC(cpp_support, move_only_types) {
    std::unique_ptr<int> p(new int(1));
    std::unique_ptr<int> q;
    TEC_ASSERT_NE(p, q);
    TEC_ASSERT_NOT_NULL(p);
    TEC_ASSERT_NULL(q);
    TEC_ASSERT_EQ(*p, 1);
}

TEC(cpp_support, std_string_in_str_eq) {
    std::string s = "abc";
    TEC_ASSERT_STR_EQ(s, "abc");
    TEC_ASSERT_STR_EQ(cpp_support_make_string(), "temporary");
    META_EXPECT_FAILS_WITH(TEC_EXPECT_STR_EQ(s, "abd"),
                           "\"abc\" != \"abd\"");
}

TEC(cpp_support, std_string_values_are_quoted) {
    std::string s = "abc";
    META_FMT_IS(s, "\"abc\"");
}

TEC(cpp_support, nullptr_and_small_ints) {
    int *np = nullptr;
    uint8_t u8 = 65; /* a number, not 'A' */
    TEC_ASSERT_EQ(np, nullptr);
    META_FMT_IS(u8, "65");
    META_FMT_IS(np, "NULL");
}

#if defined(TEC_EXCEPTIONS_ENABLED)
static void cpp_support_throws() { throw std::runtime_error("boom"); }

TEC(cpp_support, expect_throws_is_non_fatal) {
    META_EXPECT_FAILS_WITH(TEC_EXPECT_THROWS((void)0, std::runtime_error),
                           "but it did not");
    TEC_EXPECT_THROWS(cpp_support_throws(), std::runtime_error);
}
#endif
#endif
