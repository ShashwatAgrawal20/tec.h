/*
 * MIT License
 *
 * Copyright (c) 2025 Shashwat Agrawal
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

#ifndef TEC_H
#define TEC_H

#include <float.h>
#include <inttypes.h>
#include <setjmp.h>
#include <signal.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef __cplusplus
#include <cstddef>
#include <limits>
#include <memory>
#include <ostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#endif

#if defined(__cplusplus) && (defined(__cpp_exceptions) ||                      \
                             defined(__EXCEPTIONS) || defined(_CPPUNWIND))
#define TEC_EXCEPTIONS_ENABLED
/* MSVC (/EHsc) just assumes extern "C" functions never throw, because of
 * course it does. ours do, so we have to spell it out for the damn thing. */
#define TEC_FUCK_MSVC_EH noexcept(false)
#else
#define TEC_FUCK_MSVC_EH
#endif

/*
 * Crash recovery: when a test crashes (SIGSEGV, SIGABRT, ...), the runner
 * reports it as a failed test and moves on to the next one. This needs POSIX
 * sigaction/sigsetjmp. SA_NOCLDSTOP is defined exactly when <signal.h> exposes
 * the POSIX API (it is hidden under e.g. strict -std=c11 on glibc). Without
 * it, crashes are still reported (test name + signal) before the process
 * dies, so output is never silently lost.
 * Define TEC_NO_CRASH_HANDLER to disable signal handling entirely.
 */
#ifndef TEC_CRASH_RECOVERY
#if !defined(TEC_NO_CRASH_HANDLER) && !defined(_WIN32) && defined(SA_NOCLDSTOP)
#define TEC_CRASH_RECOVERY 1
#else
#define TEC_CRASH_RECOVERY 0
#endif
#endif

#if defined(__GNUC__) || defined(__clang__)
#if defined(__MINGW32__) && !defined(__clang__)
#define TEC_INTERNAL_PRINTF(fmt_idx, args_idx)                                 \
    __attribute__((format(gnu_printf, fmt_idx, args_idx)))
#else
#define TEC_INTERNAL_PRINTF(fmt_idx, args_idx)                                 \
    __attribute__((format(printf, fmt_idx, args_idx)))
#endif
#else
#define TEC_INTERNAL_PRINTF(fmt_idx, args_idx)
#endif

#ifdef __cplusplus
extern "C" {
#endif
#define TEC_RED (tec_context.options.no_color ? "" : "\033[31m")
#define TEC_GREEN (tec_context.options.no_color ? "" : "\033[32m")
#define TEC_YELLOW (tec_context.options.no_color ? "" : "\033[33m")
#define TEC_BLUE (tec_context.options.no_color ? "" : "\033[34m")
#define TEC_MAGENTA (tec_context.options.no_color ? "" : "\033[35m")
#define TEC_CYAN (tec_context.options.no_color ? "" : "\033[36m")
#define TEC_GRAY (tec_context.options.no_color ? "" : "\033[90m")
#define TEC_RESET (tec_context.options.no_color ? "" : "\033[0m")

#define TEC_PRE_SPACE "    "
#define TEC_PRE_SPACE_SHORT "  "

#ifndef TEC_MAX_FAILURE_MESSAGE_LEN
#define TEC_MAX_FAILURE_MESSAGE_LEN 4096
#endif
#define TEC_TMP_STRBUF_LEN 256
#define TEC_FMT_SLOTS 2
#define TEC_FMT_SLOT_SIZE TEC_TMP_STRBUF_LEN
#define TEC_PREFIX_SIZE 64

#define TEC_INTERNAL_FABS(x) ((x) < 0 ? -(x) : (x))

typedef enum {
    TEC_JUMP_INITIAL = 0,
    TEC_JUMP_FAIL,
    TEC_JUMP_SKIP,
    TEC_JUMP_CRASH
} tec_jump_code;

typedef enum {
    TEC_SUITE_SETUP,
    TEC_SUITE_TEARDOWN,
    TEC_TEST_SETUP,
    TEC_TEST_TEARDOWN
} tec_fixture_type;

typedef void (*tec_func_t)(void);
typedef void (*tec_fixture_func_t)(void);

typedef struct {
    const char *suite;
    const char *name;
    const char *file;
    tec_func_t func;
    bool xfail;
    size_t order;       /* registration (= source) order */
    size_t suite_order; /* order of the suite's first registered test */
} tec_entry_t;

typedef struct {
    const char *name;
    tec_fixture_func_t setup;
    tec_fixture_func_t teardown;
    tec_fixture_func_t test_setup;
    tec_fixture_func_t test_teardown;
} tec_suite_t;

typedef struct {
    /* Where a fatal assertion longjmps to (C / C++ without exceptions). */
    jmp_buf *jump_target;
    char failure_message[TEC_MAX_FAILURE_MESSAGE_LEN];
    size_t failure_message_len;
    char format_bufs[TEC_FMT_SLOTS][TEC_FMT_SLOT_SIZE];
    struct {
        size_t ran_tests;
        size_t passed_tests;
        size_t failed_tests;
        size_t xfailed_tests;
        size_t xpassed_tests;
        size_t skipped_tests;
        size_t filtered_tests;
        size_t crashed_tests;
        size_t total_assertions;
        size_t passed_assertions;
        size_t failed_assertions;
    } stats;
    struct {
        tec_entry_t *entries;
        tec_suite_t *suites;
        size_t tec_count;
        size_t tec_capacity;
        size_t suite_count;
        size_t suite_capacity;
    } registry;
    struct {
        char **filters;
        size_t filter_count;
        bool filter_by_filename;
        bool fail_fast;
        bool no_color;
        bool use_ascii;
    } options;
    size_t current_passed;
    size_t current_failed;
    const tec_entry_t *current_test;
    const char *last_file; /* location of the last assertion reached */
    int last_line;
} tec_context_t;

void tec_register(const char *suite, const char *name, const char *file,
                  tec_func_t func, bool xfail);
void tec_register_fixture(const char *suite_name, tec_fixture_func_t func,
                          tec_fixture_type fixture_type);
int tec_run_all(int argc, char **argv);

/* Internal API used by the assertion macros. */
void tec_assert_begin(const char *file, int line);
void tec_assert_pass(void);
void tec_fail_appendf(const char *fmt, ...) TEC_INTERNAL_PRINTF(1, 2);
void tec_post_fail(int fatal) TEC_FUCK_MSVC_EH;
void tec_skip_impl(const char *reason, int line) TEC_FUCK_MSVC_EH;
int tec_float_eq(long double a, long double b, long double eps,
                 double *out_diff, double *out_tol);

/* Value formatters: write a printable form of the object at `p` (of size
 * `size`) into `buf`. Shared by the C and C++ front-ends so both print values
 * identically. */
void tec_fmt_bool(char *buf, size_t n, const void *p, size_t size);
void tec_fmt_char(char *buf, size_t n, const void *p, size_t size);
void tec_fmt_signed(char *buf, size_t n, const void *p, size_t size);
void tec_fmt_unsigned(char *buf, size_t n, const void *p, size_t size);
void tec_fmt_float(char *buf, size_t n, const void *p, size_t size);
void tec_fmt_str(char *buf, size_t n, const void *p, size_t size);
void tec_fmt_ptr(char *buf, size_t n, const void *p, size_t size);
void tec_fmt_bytes(char *buf, size_t n, const void *p, size_t size);

extern tec_context_t tec_context;
extern char tec_fail_prefix[TEC_PREFIX_SIZE];
extern char tec_pass_prefix[TEC_PREFIX_SIZE];
extern char tec_skip_prefix[TEC_PREFIX_SIZE];
extern char tec_line_prefix[TEC_PREFIX_SIZE];

#ifdef __cplusplus
} // extern "C"
#endif

#if defined(__cplusplus) && defined(TEC_EXCEPTIONS_ENABLED)
class tec_assertion_failure : public std::runtime_error {
  public:
    tec_assertion_failure(const char *msg) : std::runtime_error(msg) {}
};
class tec_skip_test : public std::runtime_error {
  public:
    tec_skip_test(const char *msg) : std::runtime_error(msg) {}
};
#endif

#ifdef __cplusplus
/* Operands are captured by const reference: no copies (move-only types work),
 * and bit-fields bind to a temporary. */
#define TEC_AUTO_REF const auto &

/* FUCK STRINGSTREAM.
 * We know the "right" way to do this is with std::format from C++20.
 * BUT, that would force every poor bastard using this library to add
 * `-std=c++20`, since most compilers still default to older standards.
 * So, for maximum drop-in compatibility, we're stuck with this slow-ass thing.
 * It's a shit trade-off, but it makes the library easier to use.
 * (at least it's only hit for types we can't print ourselves now.)
 */
namespace tec_detail {
template <int N> struct rank : rank<N - 1> {};
template <> struct rank<0> {};

typedef void (*fmt_fn)(char *, size_t, const void *, size_t);
inline std::string from_fmt(fmt_fn fn, const void *p, size_t size) {
    char buf[TEC_FMT_SLOT_SIZE];
    fn(buf, sizeof(buf), p, size);
    return std::string(buf);
}

template <typename P> std::string pointer_str(P p, std::true_type) {
    const char *s = (const char *)p; /* char pointer: print as a string */
    return from_fmt(tec_fmt_str, &s, sizeof(s));
}
template <typename P> std::string pointer_str(P p, std::false_type) {
    return from_fmt(tec_fmt_ptr, &p, sizeof(p));
}

/* Overloads are tried from rank<3> down to rank<0>. */
template <typename T>
auto print(const T &v, rank<3>) -> typename std::enable_if<
    std::is_pointer<typename std::decay<T>::type>::value, std::string>::type {
    typedef typename std::decay<T>::type P;
    typedef typename std::remove_cv<typename std::remove_pointer<P>::type>::type
        E;
    P p = v;
    return pointer_str(
        p, std::integral_constant<bool, std::is_same<E, char>::value>());
}

template <typename T>
auto print(const T &v, rank<2>) ->
    typename std::enable_if<std::is_enum<T>::value, std::string>::type {
    std::ostringstream ss;
    ss << +static_cast<typename std::underlying_type<T>::type>(v);
    return ss.str();
}

template <typename T>
auto print(const T &v, rank<1>)
    -> decltype((void)(std::declval<std::ostream &>() << v), std::string()) {
    std::ostringstream ss;
    ss << v;
    return ss.str();
}

/* Not printable: dump the object representation. */
template <typename T> std::string print(const T &v, rank<0>) {
    return from_fmt(tec_fmt_bytes, static_cast<const void *>(std::addressof(v)),
                    sizeof(T));
}

/* NULL is often an integer constant (`__null`, `0`); once captured it's an
 * integer, which can't be compared with nullptr. */
template <typename T, size_t N> bool is_null(const T (&)[N], rank<2>) {
    return false; /* arrays are never null */
}
template <typename T>
auto is_null(const T &p, rank<1>) -> decltype((void)(p == nullptr), bool()) {
    return p == nullptr;
}
template <typename T> bool is_null(const T &p, rank<0>) { return p == 0; }

template <typename T> long double epsilon_of(const T &) {
    typedef typename std::conditional<std::is_floating_point<T>::value, T,
                                      double>::type F;
    return (long double)std::numeric_limits<F>::epsilon();
}

/* Accepts const char* (including NULL) and std::string. Owns a copy of
 * std::string arguments so temporaries don't dangle. */
struct str_arg {
    std::string own;
    const char *p;
    str_arg(const char *s) : own(), p(s) {}
    str_arg(const std::string &s) : own(s), p(own.c_str()) {}
    str_arg(const str_arg &) = delete;
    str_arg &operator=(const str_arg &) = delete;
};
} // namespace tec_detail

template <typename T> std::string tec_to_string(const T &value) {
    return tec_detail::print(value, tec_detail::rank<3>());
}
inline std::string tec_to_string(bool v) {
    return tec_detail::from_fmt(tec_fmt_bool, &v, sizeof(v));
}
inline std::string tec_to_string(char v) {
    return tec_detail::from_fmt(tec_fmt_char, &v, sizeof(v));
}
inline std::string tec_to_string(signed char v) {
    return tec_detail::from_fmt(tec_fmt_signed, &v, sizeof(v));
}
inline std::string tec_to_string(unsigned char v) {
    return tec_detail::from_fmt(tec_fmt_unsigned, &v, sizeof(v));
}
inline std::string tec_to_string(float v) {
    return tec_detail::from_fmt(tec_fmt_float, &v, sizeof(v));
}
inline std::string tec_to_string(double v) {
    return tec_detail::from_fmt(tec_fmt_float, &v, sizeof(v));
}
inline std::string tec_to_string(long double v) {
    return tec_detail::from_fmt(tec_fmt_float, &v, sizeof(v));
}
inline std::string tec_to_string(const char *v) {
    return tec_detail::from_fmt(tec_fmt_str, &v, sizeof(v));
}
inline std::string tec_to_string(char *v) {
    return tec_to_string(const_cast<const char *>(v));
}
inline std::string tec_to_string(const std::string &v) {
    return tec_to_string(v.c_str());
}
inline std::string tec_to_string(std::nullptr_t) { return "nullptr"; }

#define TEC_FMT(x, buf)                                                        \
    snprintf((buf), TEC_FMT_SLOT_SIZE, "%s", tec_to_string(x).c_str())

#define TEC_INTERNAL_EPS(x) tec_detail::epsilon_of(x)
#define TEC_INTERNAL_STR_DECL(name, expr)                                      \
    tec_detail::str_arg name##arg_((expr));                                    \
    const char *name = name##arg_.p
#define TEC_INTERNAL_IS_NULL(p) tec_detail::is_null(p, tec_detail::rank<2>())
#define TEC_INTERNAL_CAPTURE(x) (x)
#else
#define TEC_AUTO_REF __extension__ __auto_type
/* The comma operator yields a plain value, so bit-fields can be captured
 * (`__auto_type` rejects them) without promoting char to int. */
#define TEC_INTERNAL_CAPTURE(x) ((void)0, (x))

/*
 * don't fuck with this.
 * dispatch on the BUILTIN types, not the intN_t typedefs. int64_t is `long`
 * on one platform and `long long` on the next, so the old typedef-based
 * version silently fell through to `default` and printed garbage addresses.
 * anything else that can be compared with == is a pointer and is printed by
 * value. every formatter has the same signature, so no -Wformat/LSP noise.
 */
#define TEC_INTERNAL_FMT_FN(x)                                                 \
    _Generic((x),                                                              \
        _Bool: tec_fmt_bool,                                                   \
        char: tec_fmt_char,                                                    \
        signed char: tec_fmt_signed,                                           \
        unsigned char: tec_fmt_unsigned,                                       \
        short: tec_fmt_signed,                                                 \
        unsigned short: tec_fmt_unsigned,                                      \
        int: tec_fmt_signed,                                                   \
        unsigned int: tec_fmt_unsigned,                                        \
        long: tec_fmt_signed, /* fuck this. lp64 vs llp64; portable C my ass */ \
        unsigned long: tec_fmt_unsigned,                                       \
        long long: tec_fmt_signed,                                             \
        unsigned long long: tec_fmt_unsigned,                                  \
        float: tec_fmt_float,                                                  \
        double: tec_fmt_float,                                                 \
        long double: tec_fmt_float,                                            \
        char *: tec_fmt_str,                                                   \
        const char *: tec_fmt_str,                                             \
        default: tec_fmt_ptr)

/* `x` must be an lvalue. */
#define TEC_FMT(x, buf)                                                        \
    TEC_INTERNAL_FMT_FN(x)((buf), TEC_FMT_SLOT_SIZE, (const void *)&(x),       \
                           sizeof(x))

#define TEC_INTERNAL_EPS(x)                                                    \
    ((long double)_Generic((x),                                                \
        float: FLT_EPSILON,                                                    \
        long double: LDBL_EPSILON,                                             \
        default: DBL_EPSILON))
#define TEC_INTERNAL_STR_DECL(name, expr) const char *name = (expr)
#define TEC_INTERNAL_IS_NULL(p) ((p) == NULL)
#endif

#if defined(__cplusplus) && defined(TEC_EXCEPTIONS_ENABLED)
#define TEC_TRY_BLOCK(...)                                                     \
    try {                                                                      \
        __VA_ARGS__                                                            \
    } catch (const tec_assertion_failure &) {                                  \
    } catch (const tec_skip_test &) {                                          \
    }
#else
/* Saves and restores the enclosing jump target, so fatal assertions after
 * the block still abort the test. */
#define TEC_TRY_BLOCK(...)                                                     \
    do {                                                                       \
        jmp_buf tec_try_jb_;                                                   \
        jmp_buf *tec_try_prev_ = tec_context.jump_target;                      \
        tec_context.jump_target = &tec_try_jb_;                                \
        if (setjmp(tec_try_jb_) == 0) {                                        \
            __VA_ARGS__                                                        \
        }                                                                      \
        tec_context.jump_target = tec_try_prev_;                               \
    } while (0)
#endif

#define TEC_SKIP(reason) tec_skip_impl(reason, __LINE__)

/*
 * Assertions.
 *   TEC_ASSERT_* : on failure, record it and abort the current test.
 *   TEC_EXPECT_* : on failure, record it and keep running the test.
 * Expressions are stringified here, in the public macros, so that macro
 * arguments are shown as written rather than after expansion.
 */
#define TEC_INTERNAL_BOOL(fatal, cond, cond_str, what)                         \
    do {                                                                       \
        tec_assert_begin(__FILE__, __LINE__);                                  \
        if (cond) {                                                            \
            tec_assert_pass();                                                 \
        } else {                                                               \
            tec_fail_appendf(TEC_PRE_SPACE "%s" what " (line %d)\n",           \
                             tec_fail_prefix, cond_str, __LINE__);             \
            tec_post_fail(fatal);                                              \
        }                                                                      \
    } while (0)

#define TEC_ASSERT(c) TEC_INTERNAL_BOOL(1, c, #c, "Assertion failed: %s")
#define TEC_EXPECT(c) TEC_INTERNAL_BOOL(0, c, #c, "Assertion failed: %s")
#define TEC_ASSERT_TRUE(c)                                                     \
    TEC_INTERNAL_BOOL(1, c, #c, "Expected %s to be true")
#define TEC_EXPECT_TRUE(c)                                                     \
    TEC_INTERNAL_BOOL(0, c, #c, "Expected %s to be true")
#define TEC_ASSERT_FALSE(c)                                                    \
    TEC_INTERNAL_BOOL(1, !(c), #c, "Expected %s to be false")
#define TEC_EXPECT_FALSE(c)                                                    \
    TEC_INTERNAL_BOOL(0, !(c), #c, "Expected %s to be false")

#define TEC_INTERNAL_CMP(fatal, a, b, op, inv_op, a_str, b_str)                \
    do {                                                                       \
        tec_assert_begin(__FILE__, __LINE__);                                  \
        TEC_AUTO_REF tec_l_ = TEC_INTERNAL_CAPTURE(a);                         \
        TEC_AUTO_REF tec_r_ = TEC_INTERNAL_CAPTURE(b);                         \
        if (tec_l_ op tec_r_) {                                                \
            tec_assert_pass();                                                 \
        } else {                                                               \
            TEC_FMT(tec_l_, tec_context.format_bufs[0]);                       \
            TEC_FMT(tec_r_, tec_context.format_bufs[1]);                       \
            tec_fail_appendf(TEC_PRE_SPACE                                     \
                             "%sExpected %s %s %s, got %s %s %s (line %d)\n",  \
                             tec_fail_prefix, a_str, #op, b_str,               \
                             tec_context.format_bufs[0], inv_op,               \
                             tec_context.format_bufs[1], __LINE__);            \
            tec_post_fail(fatal);                                              \
        }                                                                      \
    } while (0)

#define TEC_ASSERT_EQ(a, b) TEC_INTERNAL_CMP(1, a, b, ==, "!=", #a, #b)
#define TEC_EXPECT_EQ(a, b) TEC_INTERNAL_CMP(0, a, b, ==, "!=", #a, #b)
#define TEC_ASSERT_NE(a, b) TEC_INTERNAL_CMP(1, a, b, !=, "==", #a, #b)
#define TEC_EXPECT_NE(a, b) TEC_INTERNAL_CMP(0, a, b, !=, "==", #a, #b)
#define TEC_ASSERT_GT(a, b) TEC_INTERNAL_CMP(1, a, b, >, "<=", #a, #b)
#define TEC_EXPECT_GT(a, b) TEC_INTERNAL_CMP(0, a, b, >, "<=", #a, #b)
#define TEC_ASSERT_GE(a, b) TEC_INTERNAL_CMP(1, a, b, >=, "<", #a, #b)
#define TEC_EXPECT_GE(a, b) TEC_INTERNAL_CMP(0, a, b, >=, "<", #a, #b)
#define TEC_ASSERT_LT(a, b) TEC_INTERNAL_CMP(1, a, b, <, ">=", #a, #b)
#define TEC_EXPECT_LT(a, b) TEC_INTERNAL_CMP(0, a, b, <, ">=", #a, #b)
#define TEC_ASSERT_LE(a, b) TEC_INTERNAL_CMP(1, a, b, <=, ">", #a, #b)
#define TEC_EXPECT_LE(a, b) TEC_INTERNAL_CMP(0, a, b, <=, ">", #a, #b)

#define TEC_INTERNAL_NEAR(fatal, a, b, tolerance, a_str, b_str)                \
    do {                                                                       \
        tec_assert_begin(__FILE__, __LINE__);                                  \
        double tec_l_ = (double)(a);                                           \
        double tec_r_ = (double)(b);                                           \
        double tec_t_ = (double)(tolerance);                                   \
        double tec_d_ = TEC_INTERNAL_FABS(tec_l_ - tec_r_);                    \
        if (tec_d_ <= tec_t_) { /* false for NaN, which must fail */           \
            tec_assert_pass();                                                 \
        } else {                                                               \
            tec_fail_appendf(                                                  \
                TEC_PRE_SPACE "%sNearness assertion failed (line %d)\n"        \
                TEC_PRE_SPACE "%sExpected: %s and %s to be within %g\n"        \
                TEC_PRE_SPACE "%sActual:   %.17g and %.17g differ by %g\n",    \
                tec_fail_prefix, __LINE__, tec_line_prefix, a_str, b_str,      \
                tec_t_, tec_line_prefix, tec_l_, tec_r_, tec_d_);              \
            tec_post_fail(fatal);                                              \
        }                                                                      \
    } while (0)

#define TEC_ASSERT_NEAR(a, b, tol) TEC_INTERNAL_NEAR(1, a, b, tol, #a, #b)
#define TEC_EXPECT_NEAR(a, b, tol) TEC_INTERNAL_NEAR(0, a, b, tol, #a, #b)

/* Equal within 4 machine epsilons, relative to the operands' magnitude, at
 * the precision of the least precise operand (so float vs double literal
 * compares at float precision). Use TEC_ASSERT_NEAR when comparing to 0. */
#define TEC_INTERNAL_FLOAT_EQ(fatal, a, b, a_str, b_str)                       \
    do {                                                                       \
        tec_assert_begin(__FILE__, __LINE__);                                  \
        TEC_AUTO_REF tec_l_ = TEC_INTERNAL_CAPTURE(a);                         \
        TEC_AUTO_REF tec_r_ = TEC_INTERNAL_CAPTURE(b);                         \
        long double tec_el_ = TEC_INTERNAL_EPS(tec_l_);                        \
        long double tec_er_ = TEC_INTERNAL_EPS(tec_r_);                        \
        double tec_d_ = 0, tec_t_ = 0;                                         \
        if (tec_float_eq((long double)tec_l_, (long double)tec_r_,             \
                         tec_el_ > tec_er_ ? tec_el_ : tec_er_, &tec_d_,       \
                         &tec_t_)) {                                           \
            tec_assert_pass();                                                 \
        } else {                                                               \
            tec_fail_appendf(                                                  \
                TEC_PRE_SPACE "%sFloating point equality failed (line %d)\n"   \
                TEC_PRE_SPACE "%sExpected: %s == %s\n"                         \
                TEC_PRE_SPACE "%sActual:   %s = %.17g\n"                       \
                TEC_PRE_SPACE "%s          %s = %.17g\n"                       \
                TEC_PRE_SPACE "%sDifference: %g (tolerance %g)\n",             \
                tec_fail_prefix, __LINE__, tec_line_prefix, a_str, b_str,      \
                tec_line_prefix, a_str, (double)tec_l_, tec_line_prefix,       \
                b_str, (double)tec_r_, tec_line_prefix, tec_d_, tec_t_);       \
            tec_post_fail(fatal);                                              \
        }                                                                      \
    } while (0)

#define TEC_ASSERT_FLOAT_EQ(a, b) TEC_INTERNAL_FLOAT_EQ(1, a, b, #a, #b)
#define TEC_EXPECT_FLOAT_EQ(a, b) TEC_INTERNAL_FLOAT_EQ(0, a, b, #a, #b)

#define TEC_INTERNAL_STR_EQ(fatal, a, b)                                       \
    do {                                                                       \
        tec_assert_begin(__FILE__, __LINE__);                                  \
        TEC_INTERNAL_STR_DECL(tec_l_, a);                                      \
        TEC_INTERNAL_STR_DECL(tec_r_, b);                                      \
        if ((tec_l_ == NULL && tec_r_ == NULL) ||                              \
            (tec_l_ && tec_r_ && strcmp(tec_l_, tec_r_) == 0)) {               \
            tec_assert_pass();                                                 \
        } else {                                                               \
            tec_fmt_str(tec_context.format_bufs[0], TEC_FMT_SLOT_SIZE,         \
                        &tec_l_, sizeof(tec_l_));                              \
            tec_fmt_str(tec_context.format_bufs[1], TEC_FMT_SLOT_SIZE,         \
                        &tec_r_, sizeof(tec_r_));                              \
            tec_fail_appendf(TEC_PRE_SPACE                                     \
                             "%sExpected strings equal: %s != %s (line %d)\n", \
                             tec_fail_prefix, tec_context.format_bufs[0],      \
                             tec_context.format_bufs[1], __LINE__);            \
            tec_post_fail(fatal);                                              \
        }                                                                      \
    } while (0)

#define TEC_ASSERT_STR_EQ(a, b) TEC_INTERNAL_STR_EQ(1, a, b)
#define TEC_EXPECT_STR_EQ(a, b) TEC_INTERNAL_STR_EQ(0, a, b)

#define TEC_INTERNAL_NULL(fatal, ptr, ptr_str, want_null)                      \
    do {                                                                       \
        tec_assert_begin(__FILE__, __LINE__);                                  \
        TEC_AUTO_REF tec_p_ = TEC_INTERNAL_CAPTURE(ptr);                       \
        if (TEC_INTERNAL_IS_NULL(tec_p_) == (want_null)) {                     \
            tec_assert_pass();                                                 \
        } else if (want_null) {                                                \
            TEC_FMT(tec_p_, tec_context.format_bufs[0]);                       \
            tec_fail_appendf(TEC_PRE_SPACE                                     \
                             "%sExpected %s to be NULL, got %s (line %d)\n",   \
                             tec_fail_prefix, ptr_str,                         \
                             tec_context.format_bufs[0], __LINE__);            \
            tec_post_fail(fatal);                                              \
        } else {                                                               \
            tec_fail_appendf(TEC_PRE_SPACE                                     \
                             "%sExpected %s to not be NULL (line %d)\n",       \
                             tec_fail_prefix, ptr_str, __LINE__);              \
            tec_post_fail(fatal);                                              \
        }                                                                      \
    } while (0)

#define TEC_ASSERT_NULL(p) TEC_INTERNAL_NULL(1, p, #p, 1)
#define TEC_EXPECT_NULL(p) TEC_INTERNAL_NULL(0, p, #p, 1)
#define TEC_ASSERT_NOT_NULL(p) TEC_INTERNAL_NULL(1, p, #p, 0)
#define TEC_EXPECT_NOT_NULL(p) TEC_INTERNAL_NULL(0, p, #p, 0)

#define TEC_INTERNAL_FUNC_NOT_NULL(fatal, fn, fn_str)                          \
    do {                                                                       \
        tec_assert_begin(__FILE__, __LINE__);                                  \
        if ((fn) != NULL) {                                                    \
            tec_assert_pass();                                                 \
        } else {                                                               \
            tec_fail_appendf(TEC_PRE_SPACE                                     \
                             "%sExpected function %s to not be NULL "          \
                             "(line %d)\n",                                    \
                             tec_fail_prefix, fn_str, __LINE__);               \
            tec_post_fail(fatal);                                              \
        }                                                                      \
    } while (0)

#define TEC_ASSERT_FUNC_NOT_NULL(fn) TEC_INTERNAL_FUNC_NOT_NULL(1, fn, #fn)
#define TEC_EXPECT_FUNC_NOT_NULL(fn) TEC_INTERNAL_FUNC_NOT_NULL(0, fn, #fn)

#if defined(__cplusplus) && defined(TEC_EXCEPTIONS_ENABLED)
#define TEC_INTERNAL_THROWS(fatal, statement, exception_type, stmt_str,        \
                            type_str)                                          \
    do {                                                                       \
        tec_assert_begin(__FILE__, __LINE__);                                  \
        bool tec_ok_ = false;                                                  \
        try {                                                                  \
            statement;                                                         \
            tec_fail_appendf(TEC_PRE_SPACE                                     \
                             "%sExpected statement `%s` to throw `%s`, but "   \
                             "it did not (line %d).\n",                        \
                             tec_fail_prefix, stmt_str, type_str, __LINE__);   \
        } catch (const tec_assertion_failure &) {                              \
            throw;                                                             \
        } catch (const tec_skip_test &) {                                      \
            throw;                                                             \
        } catch (const exception_type &) {                                     \
            tec_ok_ = true;                                                    \
        } catch (const std::exception &tec_e_) {                               \
            tec_fail_appendf(TEC_PRE_SPACE                                     \
                             "%sExpected `%s` to throw `%s`, but it threw a "  \
                             "std::exception with what(): %s (line %d)\n",     \
                             tec_fail_prefix, stmt_str, type_str,              \
                             tec_e_.what(), __LINE__);                         \
        } catch (...) {                                                        \
            tec_fail_appendf(TEC_PRE_SPACE                                     \
                             "%sExpected `%s` to throw `%s`, but it threw an " \
                             "unknown exception (line %d).\n",                 \
                             tec_fail_prefix, stmt_str, type_str, __LINE__);   \
        }                                                                      \
        if (tec_ok_) {                                                         \
            tec_assert_pass();                                                 \
        } else {                                                               \
            tec_post_fail(fatal);                                              \
        }                                                                      \
    } while (0)

#define TEC_ASSERT_THROWS(statement, exception_type)                           \
    TEC_INTERNAL_THROWS(1, statement, exception_type, #statement,              \
                        #exception_type)
#define TEC_EXPECT_THROWS(statement, exception_type)                           \
    TEC_INTERNAL_THROWS(0, statement, exception_type, #statement,              \
                        #exception_type)
#endif

#ifdef __cplusplus
struct tec_auto_register {
    tec_auto_register(const char *suite, const char *name, const char *file,
                      tec_func_t func, bool xfail) {
        tec_register(suite, name, file, func, xfail);
    }
};
struct tec_auto_register_fixture {
    tec_auto_register_fixture(const char *suite_name, tec_fixture_func_t func,
                              tec_fixture_type fixture_type) {
        tec_register_fixture(suite_name, func, fixture_type);
    }
};

#define TEC(suite_name, test_name)                                             \
    static void tec_##suite_name##_##test_name(void);                          \
    static tec_auto_register tec_register_##suite_name##_##test_name(          \
        #suite_name, #test_name, __FILE__, tec_##suite_name##_##test_name,     \
        false);                                                                \
    static void tec_##suite_name##_##test_name(void)

#define TEC_XFAIL(suite_name, test_name)                                       \
    static void tec_##suite_name##_##test_name(void);                          \
    static tec_auto_register tec_register_##suite_name##_##test_name(          \
        #suite_name, #test_name, __FILE__, tec_##suite_name##_##test_name,     \
        true);                                                                 \
    static void tec_##suite_name##_##test_name(void)

#define TEC_INTERNAL_FIXTURE(suite_name, fixture_type_token,                   \
                             fixture_type_enum)                                \
    static void tec_##fixture_type_token##_##suite_name(void);                 \
    static tec_auto_register_fixture                                           \
        tec_register_##fixture_type_token##_##suite_name(                      \
            #suite_name, tec_##fixture_type_token##_##suite_name,              \
            fixture_type_enum);                                                \
    static void tec_##fixture_type_token##_##suite_name(void)
#else
#define TEC(suite_name, test_name)                                             \
    static void tec_##suite_name##_##test_name(void);                          \
    static void __attribute__((constructor))                                   \
    tec_register_##suite_name##_##test_name(void) {                            \
        tec_register(#suite_name, #test_name, __FILE__,                        \
                     tec_##suite_name##_##test_name, false);                   \
    }                                                                          \
    static void tec_##suite_name##_##test_name(void)

#define TEC_XFAIL(suite_name, test_name)                                       \
    static void tec_##suite_name##_##test_name(void);                          \
    static void __attribute__((constructor))                                   \
    tec_register_##suite_name##_##test_name(void) {                            \
        tec_register(#suite_name, #test_name, __FILE__,                        \
                     tec_##suite_name##_##test_name, true);                    \
    }                                                                          \
    static void tec_##suite_name##_##test_name(void)

#define TEC_INTERNAL_FIXTURE(suite_name, fixture_type_token,                   \
                             fixture_type_enum)                                \
    static void tec_##fixture_type_token##_##suite_name(void);                 \
    static void __attribute__((constructor))                                   \
    tec_register_##fixture_type_token##_##suite_name(void) {                   \
        tec_register_fixture(#suite_name,                                      \
                             tec_##fixture_type_token##_##suite_name,          \
                             fixture_type_enum);                               \
    }                                                                          \
    static void tec_##fixture_type_token##_##suite_name(void)
#endif

#define TEC_SETUP(suite_name)                                                  \
    TEC_INTERNAL_FIXTURE(suite_name, setup, TEC_SUITE_SETUP)
#define TEC_TEARDOWN(suite_name)                                               \
    TEC_INTERNAL_FIXTURE(suite_name, teardown, TEC_SUITE_TEARDOWN)
#define TEC_TEST_SETUP(suite_name)                                             \
    TEC_INTERNAL_FIXTURE(suite_name, test_setup, TEC_TEST_SETUP)
#define TEC_TEST_TEARDOWN(suite_name)                                          \
    TEC_INTERNAL_FIXTURE(suite_name, test_teardown, TEC_TEST_TEARDOWN)

#define TEC_MAIN()                                                             \
    int main(int argc, char **argv) { return tec_run_all(argc, argv); }

#endif // TEC_H

/*
 * Implementation. Lives outside the include guard so that defining
 * TEC_IMPLEMENTATION works even if tec.h was already included earlier in the
 * same translation unit.
 */
#if defined(TEC_IMPLEMENTATION) && !defined(TEC_IMPLEMENTATION_INCLUDED)
#define TEC_IMPLEMENTATION_INCLUDED

#include <time.h>
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#define TEC_INTERNAL_UNDEF_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#define TEC_INTERNAL_UNDEF_NOMINMAX
#endif
// https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/isatty
#include <io.h>
#include <windows.h>
#ifdef TEC_INTERNAL_UNDEF_LEAN_AND_MEAN
#undef WIN32_LEAN_AND_MEAN
#undef TEC_INTERNAL_UNDEF_LEAN_AND_MEAN
#endif
#ifdef TEC_INTERNAL_UNDEF_NOMINMAX
#undef NOMINMAX
#undef TEC_INTERNAL_UNDEF_NOMINMAX
#endif
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif
#define TEC_INTERNAL_ISATTY _isatty
#define TEC_INTERNAL_STDOUT_FD _fileno(stdout)
#else
#include <unistd.h>
#define TEC_INTERNAL_ISATTY isatty
#define TEC_INTERNAL_STDOUT_FD STDOUT_FILENO
#endif

#ifdef __cplusplus
extern "C" {
#endif

tec_context_t tec_context;

char tec_fail_prefix[TEC_PREFIX_SIZE];
char tec_pass_prefix[TEC_PREFIX_SIZE];
char tec_skip_prefix[TEC_PREFIX_SIZE];
char tec_line_prefix[TEC_PREFIX_SIZE];

#ifdef _WIN32
static double tec_get_time(void) {
    // we don't care if `QueryPerformanceFrequency` or `QueryPerformanceCounter`
    // fails, so we don't care about fallback and proper cleanup if something
    // goes wrong :)
    // we just pretends that everything will always work just fine :)
    static LARGE_INTEGER frequency;
    static int initialized = 0;

    if (!initialized) {
        QueryPerformanceFrequency(&frequency);
        initialized = 1;
    }

    LARGE_INTEGER counter;
    QueryPerformanceCounter(&counter);

    return (double)counter.QuadPart / (double)frequency.QuadPart;
}
#elif defined(CLOCK_MONOTONIC)
static double tec_get_time(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}
#elif defined(TIME_UTC)
/* Strict ISO C mode: POSIX clocks are not declared, use C11 timespec_get. */
static double tec_get_time(void) {
    struct timespec ts;
    timespec_get(&ts, TIME_UTC);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}
#else
static double tec_get_time(void) { return (double)clock() / CLOCKS_PER_SEC; }
#endif

static void tec_format_time(double seconds, char *buf, size_t buf_size) {
    if (seconds >= 1.0) {
        snprintf(buf, buf_size, "%.3f s", seconds);
    } else if (seconds >= 1e-3) {
        snprintf(buf, buf_size, "%.3f ms", seconds * 1e3);
    } else if (seconds >= 1e-6) {
        snprintf(buf, buf_size, "%.3f us", seconds * 1e6);
    } else {
        snprintf(buf, buf_size, "%.3f ns", seconds * 1e9);
    }
}

static void tec_init_prefixes(void) {
    const char *pass;
    const char *fail;
    const char *skip;
    const char *line;
#ifdef _WIN32
    // stick to good old ascii cause windows support for utf-8 is pain in the
    // ass.
    bool default_ascii = true;
#else
    bool default_ascii = false;
#endif
    bool use_ascii = tec_context.options.use_ascii || default_ascii;
    if (use_ascii) {
        pass = "[ OK ]";
        fail = "[FAIL]";
        skip = "[SKIP]";
        line = "   |  ";
    } else {
        pass = "✓";
        fail = "✗";
        skip = "»";
        line = "│";
    }

    if (tec_context.options.no_color) {
        snprintf(tec_fail_prefix, TEC_PREFIX_SIZE, "%s ", fail);
        snprintf(tec_pass_prefix, TEC_PREFIX_SIZE, "%s ", pass);
        snprintf(tec_skip_prefix, TEC_PREFIX_SIZE, "%s ", skip);
        snprintf(tec_line_prefix, TEC_PREFIX_SIZE, "%s ", line);
    } else {
        snprintf(tec_fail_prefix, TEC_PREFIX_SIZE, "\033[31m%s\033[0m ", fail);
        snprintf(tec_pass_prefix, TEC_PREFIX_SIZE, "\033[32m%s\033[0m ", pass);
        snprintf(tec_skip_prefix, TEC_PREFIX_SIZE, "\033[33m%s\033[0m ", skip);
        snprintf(tec_line_prefix, TEC_PREFIX_SIZE, "\033[33m%s\033[0m ", line);
    }
}

static void tec_detect_color_support(void) {
    bool want_color;
    if (getenv("NO_COLOR") != NULL) {
        want_color = false;
    } else if (getenv("FORCE_COLOR") != NULL) {
        want_color = true;
    } else {
        want_color = TEC_INTERNAL_ISATTY(TEC_INTERNAL_STDOUT_FD);
        if (want_color) {
#ifdef _WIN32
            // https://learn.microsoft.com/en-us/windows/console/console-virtual-terminal-sequences#example-of-sgr-terminal-sequences
            HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
            if (hOut == INVALID_HANDLE_VALUE) {
                want_color = false;
            } else {
                DWORD dwMode = 0;
                if (!GetConsoleMode(hOut, &dwMode)) {
                    want_color = false;
                } else {
                    dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
                    if (!SetConsoleMode(hOut, dwMode)) {
                        want_color = false;
                    }
                }
            }
#else
            const char *term = getenv("TERM");
            if (!term || !*term || strcmp(term, "dumb") == 0) {
                want_color = false;
            }
#endif
        }
    }
    tec_context.options.no_color = !want_color;
    tec_context.options.use_ascii = !want_color;
}

/* ---------------------------------------------------------------------------
 * Value formatting
 * ------------------------------------------------------------------------- */

void tec_fmt_bool(char *buf, size_t n, const void *p, size_t size) {
    bool v;
    (void)size;
    memcpy(&v, p, sizeof(v));
    snprintf(buf, n, "%s", v ? "true" : "false");
}

void tec_fmt_char(char *buf, size_t n, const void *p, size_t size) {
    char c;
    (void)size;
    memcpy(&c, p, sizeof(c));
    if (c >= 32 && c < 127 && c != '\'' && c != '\\') {
        snprintf(buf, n, "'%c' (%d)", c, (int)c);
    } else {
        snprintf(buf, n, "'\\x%02x' (%d)", (unsigned)(unsigned char)c, (int)c);
    }
}

void tec_fmt_signed(char *buf, size_t n, const void *p, size_t size) {
    int64_t v = 0;
    switch (size) {
    case 1: {
        int8_t x;
        memcpy(&x, p, 1);
        v = x;
        break;
    }
    case 2: {
        int16_t x;
        memcpy(&x, p, 2);
        v = x;
        break;
    }
    case 4: {
        int32_t x;
        memcpy(&x, p, 4);
        v = x;
        break;
    }
    case 8: {
        memcpy(&v, p, 8);
        break;
    }
    default:
        tec_fmt_bytes(buf, n, p, size);
        return;
    }
    snprintf(buf, n, "%" PRId64, v);
}

void tec_fmt_unsigned(char *buf, size_t n, const void *p, size_t size) {
    uint64_t v = 0;
    switch (size) {
    case 1: {
        uint8_t x;
        memcpy(&x, p, 1);
        v = x;
        break;
    }
    case 2: {
        uint16_t x;
        memcpy(&x, p, 2);
        v = x;
        break;
    }
    case 4: {
        uint32_t x;
        memcpy(&x, p, 4);
        v = x;
        break;
    }
    case 8: {
        memcpy(&v, p, 8);
        break;
    }
    default:
        tec_fmt_bytes(buf, n, p, size);
        return;
    }
    snprintf(buf, n, "%" PRIu64, v);
}

void tec_fmt_float(char *buf, size_t n, const void *p, size_t size) {
    /* Print enough digits to round-trip, so values that differ never print
     * identically. long double goes through double because MinGW's printf
     * can't handle %Lg. fuck windows, fuck mingw/msvc-crt, fuck me. */
    if (size == sizeof(float)) {
        float v;
        memcpy(&v, p, sizeof(v));
        snprintf(buf, n, "%.9g", (double)v);
    } else if (size == sizeof(double)) {
        double v;
        memcpy(&v, p, sizeof(v));
        snprintf(buf, n, "%.17g", v);
    } else {
        long double v;
        memcpy(&v, p, sizeof(v));
        snprintf(buf, n, "%.17g", (double)v);
    }
}

void tec_fmt_str(char *buf, size_t n, const void *p, size_t size) {
    const char *s;
    (void)size;
    memcpy(&s, p, sizeof(s));
    if (s == NULL) {
        snprintf(buf, n, "NULL");
    } else if (strlen(s) + 3 <= n || n < 8) {
        snprintf(buf, n, "\"%s\"", s);
    } else {
        snprintf(buf, n, "\"%.*s...\"", (int)(n - 6), s);
    }
}

void tec_fmt_ptr(char *buf, size_t n, const void *p, size_t size) {
    if (size == sizeof(uintptr_t)) {
        uintptr_t v;
        memcpy(&v, p, sizeof(v));
        if (v == 0) {
            snprintf(buf, n, "NULL");
        } else {
            snprintf(buf, n, "0x%" PRIxPTR, v);
        }
    } else {
        tec_fmt_bytes(buf, n, p, size);
    }
}

void tec_fmt_bytes(char *buf, size_t n, const void *p, size_t size) {
    const unsigned char *bytes = (const unsigned char *)p;
    size_t shown = size > 16 ? 16 : size;
    size_t i;
    int len = snprintf(buf, n, "{%zu-byte object <", size);
    for (i = 0; i < shown && len > 0 && (size_t)len < n; ++i) {
        len += snprintf(buf + len, n - (size_t)len, i ? " %02X" : "%02X",
                        (unsigned)bytes[i]);
    }
    if (len > 0 && (size_t)len < n) {
        snprintf(buf + len, n - (size_t)len, "%s>}",
                 shown < size ? " ..." : "");
    }
}

/* ---------------------------------------------------------------------------
 * Assertion plumbing
 * ------------------------------------------------------------------------- */

void tec_assert_begin(const char *file, int line) {
    tec_context.stats.total_assertions++;
    tec_context.last_file = file;
    tec_context.last_line = line;
}

void tec_assert_pass(void) {
    tec_context.current_passed++;
    tec_context.stats.passed_assertions++;
}

static void tec_reset_failure_state(void) {
    tec_context.failure_message[0] = '\0';
    tec_context.failure_message_len = 0;
    tec_context.last_file = NULL;
    tec_context.last_line = 0;
}

/* Appends to the failure message, so every failure in a test is reported. */
void tec_fail_appendf(const char *fmt, ...) {
    static const char truncated[] = "    ...\n";
    const size_t cap = TEC_MAX_FAILURE_MESSAGE_LEN;
    size_t len = tec_context.failure_message_len;
    va_list args;
    int written;

    if (len + 1 >= cap) {
        return;
    }
    va_start(args, fmt);
    written = vsnprintf(tec_context.failure_message + len, cap - len, fmt,
                        args);
    va_end(args);
    if (written < 0) {
        tec_context.failure_message[len] = '\0';
        return;
    }
    if ((size_t)written >= cap - len) {
        len = cap - 1;
        if (cap > sizeof(truncated)) {
            memcpy(tec_context.failure_message + cap - sizeof(truncated),
                   truncated, sizeof(truncated));
        }
    } else {
        len += (size_t)written;
    }
    tec_context.failure_message_len = len;
}

void tec_post_fail(int fatal) TEC_FUCK_MSVC_EH {
    tec_context.current_failed++;
    tec_context.stats.failed_assertions++;
    if (!fatal) {
        return;
    }
#if defined(__cplusplus) && defined(TEC_EXCEPTIONS_ENABLED)
    throw tec_assertion_failure(tec_context.failure_message);
#else
    if (tec_context.jump_target) {
        longjmp(*tec_context.jump_target, TEC_JUMP_FAIL);
    }
#endif
}

void tec_skip_impl(const char *reason, int line) TEC_FUCK_MSVC_EH {
    tec_fail_appendf(TEC_PRE_SPACE "%sSkipped: %s (line %d)\n",
                     tec_skip_prefix, reason, line);
#if defined(__cplusplus) && defined(TEC_EXCEPTIONS_ENABLED)
    throw tec_skip_test(tec_context.failure_message);
#else
    if (tec_context.jump_target) {
        longjmp(*tec_context.jump_target, TEC_JUMP_SKIP);
    }
#endif
}

int tec_float_eq(long double a, long double b, long double eps,
                 double *out_diff, double *out_tol) {
    long double diff, mag_a, mag_b, tol;
    *out_diff = 0.0;
    *out_tol = 0.0;
    if (a == b) { /* exact, including equal infinities */
        return 1;
    }
    diff = TEC_INTERNAL_FABS(a - b);
    *out_diff = (double)diff;
    /* x - x is NaN for NaN and infinities: unequal non-finite values are
     * never "close" (otherwise inf vs 1.0 would pass: inf <= 4*eps*inf). */
    if (a - a != 0 || b - b != 0) {
        return 0;
    }
    mag_a = TEC_INTERNAL_FABS(a);
    mag_b = TEC_INTERNAL_FABS(b);
    tol = 4 * eps * (mag_a > mag_b ? mag_a : mag_b);
    *out_tol = (double)tol;
    return diff <= tol;
}

/* ---------------------------------------------------------------------------
 * Crash handling
 * ------------------------------------------------------------------------- */

#ifndef TEC_NO_CRASH_HANDLER
static const int tec_crash_signals[] = {SIGSEGV, SIGABRT, SIGFPE, SIGILL,
#ifdef SIGBUS
                                        SIGBUS
#endif
};
#define TEC_INTERNAL_CRASH_SIGNAL_COUNT                                        \
    (sizeof(tec_crash_signals) / sizeof(tec_crash_signals[0]))
static bool tec_crash_installed[TEC_INTERNAL_CRASH_SIGNAL_COUNT];
static volatile sig_atomic_t tec_crash_signal = 0;

#if TEC_CRASH_RECOVERY
#if defined(__cplusplus)
#define TEC_INTERNAL_THREAD_LOCAL thread_local
#elif defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L &&             \
    !defined(__STDC_NO_THREADS__)
#define TEC_INTERNAL_THREAD_LOCAL _Thread_local
#else
#define TEC_INTERNAL_THREAD_LOCAL __thread
#endif
static sigjmp_buf tec_crash_jmp;
static volatile sig_atomic_t tec_crash_armed = 0;
/* Only the thread + process that armed the handler may jump back. A crash in
 * a thread a test spawned, or in a fork()ed child, would otherwise longjmp
 * onto another thread's stack / resume the whole runner inside the child.
 * Holy shit that would be a fun one to debug. */
static TEC_INTERNAL_THREAD_LOCAL volatile sig_atomic_t tec_crash_is_runner = 0;
static pid_t tec_crash_pid = 0;
static struct sigaction tec_crash_old_actions[TEC_INTERNAL_CRASH_SIGNAL_COUNT];
#if defined(SS_DISABLE)
/* Lets the handler run even when the crash was a stack overflow. */
static char tec_crash_altstack[1 << 16];
static bool tec_crash_altstack_installed = false;
#endif
#endif
#endif

static const char *tec_signal_name(int sig) {
    if (sig == SIGSEGV)
        return "SIGSEGV (segmentation fault)";
    if (sig == SIGABRT)
        return "SIGABRT (abort)";
    if (sig == SIGFPE)
        return "SIGFPE (arithmetic error)";
    if (sig == SIGILL)
        return "SIGILL (illegal instruction)";
#ifdef SIGBUS
    if (sig == SIGBUS)
        return "SIGBUS (bus error)";
#endif
    return "unknown signal";
}

#ifndef TEC_NO_CRASH_HANDLER
static void tec_crash_handler(int sig) {
    tec_crash_signal = sig;
#if TEC_CRASH_RECOVERY
    if (tec_crash_armed && tec_crash_is_runner && getpid() == tec_crash_pid) {
        tec_crash_armed = 0;
        siglongjmp(tec_crash_jmp, 1);
    }
#endif
    /* Can't recover: make sure nothing printed so far is lost, say what
     * happened, then die with the original signal. */
    fflush(stdout);
    if (tec_context.current_test) {
        fprintf(stderr, "\nFATAL: test %s.%s crashed with %s.\n",
                tec_context.current_test->suite, tec_context.current_test->name,
                tec_signal_name(sig));
    } else {
        fprintf(stderr, "\nFATAL: crashed with %s outside of a test.\n",
                tec_signal_name(sig));
    }
    if (tec_context.last_file) {
        fprintf(stderr, "Last assertion reached: %s:%d\n",
                tec_context.last_file, tec_context.last_line);
    }
    fprintf(stderr, "Crash recovery is not available here; aborting run.\n");
    fflush(stderr);
    signal(sig, SIG_DFL);
    raise(sig);
}
#endif

static void tec_install_crash_handlers(void) {
#ifndef TEC_NO_CRASH_HANDLER
    size_t i;
#if TEC_CRASH_RECOVERY
#if defined(SS_DISABLE)
    {
        stack_t old_ss;
        /* Don't replace an alternate stack someone else (e.g. ASan) set. */
        if (sigaltstack(NULL, &old_ss) == 0 && (old_ss.ss_flags & SS_DISABLE)) {
            stack_t ss;
            memset(&ss, 0, sizeof(ss));
            ss.ss_sp = tec_crash_altstack;
            ss.ss_size = sizeof(tec_crash_altstack);
            ss.ss_flags = 0;
            tec_crash_altstack_installed = sigaltstack(&ss, NULL) == 0;
        }
    }
#endif
    for (i = 0; i < TEC_INTERNAL_CRASH_SIGNAL_COUNT; ++i) {
        struct sigaction sa;
        struct sigaction *old = &tec_crash_old_actions[i];
        if (sigaction(tec_crash_signals[i], NULL, old) != 0) {
            continue;
        }
        /* Leave handlers installed by sanitizers/debug tooling alone.
         * (sa_handler and sa_sigaction share storage; don't look at
         * SA_SIGINFO, macOS sets it on default dispositions.) */
        if (old->sa_handler != SIG_DFL) {
            continue;
        }
        memset(&sa, 0, sizeof(sa));
        sa.sa_handler = tec_crash_handler;
        sigemptyset(&sa.sa_mask);
#ifdef SA_ONSTACK
        sa.sa_flags = SA_ONSTACK;
#endif
        tec_crash_installed[i] =
            sigaction(tec_crash_signals[i], &sa, NULL) == 0;
    }
#else
    for (i = 0; i < TEC_INTERNAL_CRASH_SIGNAL_COUNT; ++i) {
        void (*old)(int) = signal(tec_crash_signals[i], tec_crash_handler);
        if (old == SIG_ERR) {
            continue;
        }
        if (old != SIG_DFL) {
            signal(tec_crash_signals[i], old);
            continue;
        }
        tec_crash_installed[i] = true;
    }
#endif
#endif
}

static void tec_restore_crash_handlers(void) {
#ifndef TEC_NO_CRASH_HANDLER
    size_t i;
    for (i = 0; i < TEC_INTERNAL_CRASH_SIGNAL_COUNT; ++i) {
        if (!tec_crash_installed[i]) {
            continue;
        }
#if TEC_CRASH_RECOVERY
        sigaction(tec_crash_signals[i], &tec_crash_old_actions[i], NULL);
#else
        signal(tec_crash_signals[i], SIG_DFL);
#endif
        tec_crash_installed[i] = false;
    }
#if TEC_CRASH_RECOVERY && defined(SS_DISABLE)
    if (tec_crash_altstack_installed) {
        stack_t ss;
        memset(&ss, 0, sizeof(ss));
        ss.ss_flags = SS_DISABLE;
        sigaltstack(&ss, NULL);
        tec_crash_altstack_installed = false;
    }
#endif
#endif
}

typedef void (*tec_guarded_fn_t)(void *ctx);

/* Runs fn(ctx). Returns 0 normally, or the signal number if it crashed. */
static int tec_run_guarded(tec_guarded_fn_t fn, void *ctx) {
#if TEC_CRASH_RECOVERY
    if (sigsetjmp(tec_crash_jmp, 1) != 0) {
        tec_context.jump_target = NULL;
        return tec_crash_signal != 0 ? (int)tec_crash_signal : -1;
    }
    tec_crash_signal = 0;
    tec_crash_is_runner = 1;
    tec_crash_pid = getpid();
    tec_crash_armed = 1;
    fn(ctx);
    tec_crash_armed = 0;
    return 0;
#else
    fn(ctx);
    return 0;
#endif
}

static void tec_record_crash(int sig) {
    tec_context.current_failed++;
    tec_fail_appendf(TEC_PRE_SPACE "%sCrashed: %s\n", tec_fail_prefix,
                     tec_signal_name(sig));
    if (tec_context.last_file) {
        tec_fail_appendf(TEC_PRE_SPACE "%sLast assertion reached: %s:%d\n",
                         tec_line_prefix, tec_context.last_file,
                         tec_context.last_line);
    }
}

/* ---------------------------------------------------------------------------
 * Registry
 * ------------------------------------------------------------------------- */

static int tec_compare_by_suite(const void *a, const void *b) {
    const tec_entry_t *entry_a = (const tec_entry_t *)a;
    const tec_entry_t *entry_b = (const tec_entry_t *)b;
    int suite_cmp = strcmp(entry_a->suite, entry_b->suite);
    if (suite_cmp != 0) {
        return suite_cmp;
    }
    return (entry_a->order > entry_b->order) - (entry_a->order < entry_b->order);
}

static int tec_compare_by_suite_order(const void *a, const void *b) {
    const tec_entry_t *entry_a = (const tec_entry_t *)a;
    const tec_entry_t *entry_b = (const tec_entry_t *)b;
    if (entry_a->suite_order != entry_b->suite_order) {
        return entry_a->suite_order < entry_b->suite_order ? -1 : 1;
    }
    return (entry_a->order > entry_b->order) - (entry_a->order < entry_b->order);
}

/* Groups tests by suite while keeping source order: suites appear in the
 * order of their first test, tests within a suite in definition order. */
static void tec_sort_registry(void) {
    tec_entry_t *entries = tec_context.registry.entries;
    size_t count = tec_context.registry.tec_count;
    size_t i, first_order = 0;
    if (count == 0) {
        return;
    }
    qsort(entries, count, sizeof(tec_entry_t), tec_compare_by_suite);
    for (i = 0; i < count; ++i) {
        if (i == 0 || strcmp(entries[i].suite, entries[i - 1].suite) != 0) {
            first_order = entries[i].order;
        }
        entries[i].suite_order = first_order;
    }
    qsort(entries, count, sizeof(tec_entry_t), tec_compare_by_suite_order);
}

void tec_register(const char *suite, const char *name, const char *file,
                  tec_func_t func, bool xfail) {
    if (!suite || !name || !file || !func) {
        fprintf(stderr, "%sError: NULL argument to tec_register%s\n", TEC_RED,
                TEC_RESET);
        return;
    }

    if (tec_context.registry.tec_count >= tec_context.registry.tec_capacity) {
        tec_context.registry.tec_capacity =
            tec_context.registry.tec_capacity == 0
                ? 8
                : tec_context.registry.tec_capacity * 2;
        tec_entry_t *new_registry = (tec_entry_t *)realloc(
            tec_context.registry.entries,
            tec_context.registry.tec_capacity * sizeof(tec_entry_t));

        if (new_registry == NULL) {
            fprintf(stderr,
                    "%sError: Failed to allocate memory for test "
                    "registry%s\n",
                    TEC_RED, TEC_RESET);
            free(tec_context.registry.entries);
            free(tec_context.registry.suites);
            exit(1);
        }

        tec_context.registry.entries = new_registry;
    }

    tec_entry_t *entry =
        &tec_context.registry.entries[tec_context.registry.tec_count];
    entry->suite = suite;
    entry->name = name;
    entry->file = file;
    entry->func = func;
    entry->xfail = xfail;
    entry->order = tec_context.registry.tec_count;
    entry->suite_order = 0;
    tec_context.registry.tec_count++;
}

void tec_register_fixture(const char *suite_name, tec_fixture_func_t func,
                          tec_fixture_type fixture_type) {
    tec_suite_t *suite = NULL;
    for (size_t i = 0; i < tec_context.registry.suite_count; ++i) {
        if (strcmp(tec_context.registry.suites[i].name, suite_name) == 0) {
            suite = &tec_context.registry.suites[i];
            break;
        }
    }
    if (suite == NULL) {
        if (tec_context.registry.suite_count >=
            tec_context.registry.suite_capacity) {
            tec_context.registry.suite_capacity =
                tec_context.registry.suite_capacity == 0
                    ? 4
                    : tec_context.registry.suite_capacity * 2;
            tec_suite_t *new_suites = (tec_suite_t *)realloc(
                tec_context.registry.suites,
                tec_context.registry.suite_capacity * sizeof(tec_suite_t));
            if (!new_suites) {
                fprintf(stderr,
                        "%sError: Failed to allocate memory for suite "
                        "registry%s\n",
                        TEC_RED, TEC_RESET);
                free(tec_context.registry.entries);
                free(tec_context.registry.suites);
                exit(1);
            }
            tec_context.registry.suites = new_suites;
        }
        suite =
            &tec_context.registry.suites[tec_context.registry.suite_count++];
        memset(suite, 0, sizeof(tec_suite_t));
        suite->name = suite_name;
    }

    switch (fixture_type) {
    case TEC_SUITE_SETUP:
        suite->setup = func;
        break;
    case TEC_SUITE_TEARDOWN:
        suite->teardown = func;
        break;
    case TEC_TEST_SETUP:
        suite->test_setup = func;
        break;
    case TEC_TEST_TEARDOWN:
        suite->test_teardown = func;
        break;
    }
}

static tec_suite_t *tec_find_suite(const char *name) {
    if (!name)
        return NULL;
    for (size_t i = 0; i < tec_context.registry.suite_count; ++i) {
        if (strcmp(tec_context.registry.suites[i].name, name) == 0) {
            return &tec_context.registry.suites[i];
        }
    }
    return NULL;
}

/* ---------------------------------------------------------------------------
 * Runner
 * ------------------------------------------------------------------------- */

static void tec_process_test_result(tec_jump_code code, const tec_entry_t *test,
                                    double elapsed) {
    char time_buf[32];
    tec_format_time(elapsed, time_buf, sizeof(time_buf));

    bool crashed = code == TEC_JUMP_CRASH;
    bool has_failed =
        code == TEC_JUMP_FAIL || crashed || tec_context.current_failed > 0;
    if (crashed && !test->xfail) { /* reported as a subset of "failed" */
        tec_context.stats.crashed_tests++;
    }
    if (code == TEC_JUMP_SKIP && !has_failed) {
        tec_context.stats.skipped_tests++;
        printf(TEC_PRE_SPACE_SHORT "%s%s %s(%s)%s\n", tec_skip_prefix,
               test->name, TEC_GRAY, time_buf, TEC_RESET);
        printf("%s", tec_context.failure_message);
    } else if (test->xfail) {
        if (has_failed) {
            tec_context.stats.xfailed_tests++;
            printf(TEC_PRE_SPACE_SHORT "%s%s (expected failure) %s(%s)%s\n",
                   tec_pass_prefix, test->name, TEC_GRAY, time_buf, TEC_RESET);
        } else {
            tec_context.stats.xpassed_tests++;
            printf(TEC_PRE_SPACE_SHORT "%s%s (unexpected success) %s(%s)%s\n",
                   tec_fail_prefix, test->name, TEC_GRAY, time_buf, TEC_RESET);
        }
    } else if (has_failed) {
        tec_context.stats.failed_tests++;
        if (crashed) {
            printf(TEC_PRE_SPACE_SHORT "%s%s - crashed %s(%s)%s\n",
                   tec_fail_prefix, test->name, TEC_GRAY, time_buf, TEC_RESET);
        } else {
            printf(TEC_PRE_SPACE_SHORT
                   "%s%s - %zu assertion(s) failed %s(%s)%s\n",
                   tec_fail_prefix, test->name, tec_context.current_failed,
                   TEC_GRAY, time_buf, TEC_RESET);
        }
        printf("%s", tec_context.failure_message);
    } else {
        tec_context.stats.passed_tests++;
        printf(TEC_PRE_SPACE_SHORT "%s%s %s(%s)%s\n", tec_pass_prefix,
               test->name, TEC_GRAY, time_buf, TEC_RESET);
    }
    /* Flush per test so output survives even an unrecoverable crash. */
    fflush(stdout);
}

static void tec_print_usage(const char *prog_name) {
    printf("Usage: %s [options]\n", prog_name);
    printf("\nOptions:\n");

    printf(
        "  -f, --filter <pattern>  Run tests whose name contains <pattern>.\n"
        "                          Matches against 'suite.test' by default.\n"
        "                          Prefix with '!' to exclude matches.\n");

    printf(
        "  --file                  Apply filters to the test filename instead\n"
        "                          of the test name.\n");

    printf(
        "  --fail-fast             Stop execution after the first failure or\n"
        "                          unexpected success (XPASS).\n");

    printf("  --no-color              Disable colored output.\n");
    printf("  --ascii                 Use ASCII symbols instead of Unicode.\n");

    printf("  -h, --help              Display this help message.\n");

    printf("\nExamples:\n");

    printf("  %s -f math\n"
           "      Run all tests whose suite or name contains 'math'.\n",
           prog_name);

    printf("  %s -f math -f '!division'\n"
           "      Run all math tests except those containing 'division'.\n",
           prog_name);

    printf("  %s --file -f math_utils.c\n"
           "      Run all tests defined in files matching 'math_utils.c'.\n",
           prog_name);

    printf("  %s --fail-fast\n"
           "      Stop as soon as a test fails or unexpectedly passes.\n",
           prog_name);
}

static int tec_parse_args(int argc, char **argv) {
    if (argc < 2) {
        return 0;
    }
    tec_context.options.filters = (char **)calloc(argc, sizeof(char *));
    if (tec_context.options.filters == NULL) {
        fprintf(stderr, "%sFailed to allocate memory for filters%s\n", TEC_RED,
                TEC_RESET);
        return 1;
    }

    for (int i = 1; i < argc; ++i) {
        if ((strcmp(argv[i], "-f") == 0) ||
            (strcmp(argv[i], "--filter") == 0)) {
            if (argc > ++i) {
                tec_context.options
                    .filters[tec_context.options.filter_count++] = argv[i];
            } else {
                fprintf(stderr,
                        "%sError: Filter option requires an "
                        "argument.%s\n",
                        TEC_RED, TEC_RESET);
                return 1;
            }
        } else if (strcmp(argv[i], "--file") == 0) {
            tec_context.options.filter_by_filename = true;
        } else if (strcmp(argv[i], "--fail-fast") == 0) {
            tec_context.options.fail_fast = true;
        } else if (strcmp(argv[i], "--no-color") == 0) {
            tec_context.options.no_color = true;
        } else if (strcmp(argv[i], "--ascii") == 0) {
            tec_context.options.use_ascii = true;
        } else if (strcmp(argv[i], "-h") == 0 ||
                   strcmp(argv[i], "--help") == 0) {
            tec_print_usage(argv[0]);
            return 1;
        } else {
            fprintf(stderr, "%sError: Unknown option '%s'%s\n", TEC_RED,
                    argv[i], TEC_RESET);
            tec_print_usage(argv[0]);
            return 1;
        }
    }
    return 0;
}

static bool tec_should_run(const tec_entry_t *test) {
    char full_name_buffer[TEC_TMP_STRBUF_LEN];
    const char *target_string;

    if (tec_context.options.filter_by_filename) {
        target_string = test->file;
    } else {
        snprintf(full_name_buffer, sizeof(full_name_buffer), "%s.%s",
                 test->suite, test->name);
        target_string = full_name_buffer;
    }

    /* IMPORTANT:
     * Exclusion filters are vetoes and MUST be evaluated before any inclusion
     * decision is made. Never early-return on an inclusion match, doing so
     * allows a later exclusion to be silently ignored depending on filter
     * order. Accepting a test is a conclusion; excluding a test is a hard stop.
     *
     * Historical bug (now fixed):
     *   ./tests/test_runner -f math -f '!division'
     *
     * Target:
     *   mathutils.division
     *
     * A previous implementation returned true as soon as the "math" inclusion
     * matched, skipping evaluation of the "!division" exclusion and incorrectly
     * running the test.
     *
     * All exclusion filters must be checked before deciding to run a test.
     */
    bool has_inclusion_filters = false;
    bool inclusion_matched = false;
    for (size_t i = 0; i < tec_context.options.filter_count; ++i) {
        const char *f = tec_context.options.filters[i];
        if (f[0] == '!' && f[1] != '\0') {
            if (strstr(target_string, f + 1) != NULL) {
                return false;
            }
            continue;
        }
        has_inclusion_filters = true;
        if (strstr(target_string, f) != NULL) {
            inclusion_matched = true;
        }
    }

    // If inclusion filters exist, require a match.
    // Otherwise (only exclusions), allow.
    return has_inclusion_filters ? inclusion_matched : true;
}

typedef struct {
    const tec_entry_t *test;
    tec_jump_code code;
} tec_test_run_t;

static void tec_test_body(void *ctx) {
    tec_test_run_t *run = (tec_test_run_t *)ctx;
#if defined(__cplusplus) && defined(TEC_EXCEPTIONS_ENABLED)
    try {
        run->test->func();
        run->code = TEC_JUMP_INITIAL;
    } catch (const tec_assertion_failure &) {
        run->code = TEC_JUMP_FAIL;
    } catch (const tec_skip_test &) {
        run->code = TEC_JUMP_SKIP;
    } catch (const std::exception &e) {
        tec_context.current_failed++;
        tec_fail_appendf(TEC_PRE_SPACE
                         "%sTest threw an unhandled std::exception: %s\n",
                         tec_fail_prefix, e.what());
        run->code = TEC_JUMP_FAIL;
    } catch (...) {
        tec_context.current_failed++;
        tec_fail_appendf(TEC_PRE_SPACE "%sTest threw an unknown C++ exception.\n",
                         tec_fail_prefix);
        run->code = TEC_JUMP_FAIL;
    }
#else
    jmp_buf jump_buffer;
    tec_context.jump_target = &jump_buffer;
    switch (setjmp(jump_buffer)) {
    case TEC_JUMP_INITIAL:
        run->test->func();
        run->code = TEC_JUMP_INITIAL;
        break;
    case TEC_JUMP_SKIP:
        run->code = TEC_JUMP_SKIP;
        break;
    default:
        run->code = TEC_JUMP_FAIL;
        break;
    }
    tec_context.jump_target = NULL;
#endif
}

typedef struct {
    tec_fixture_func_t func;
    bool aborted;
} tec_fixture_run_t;

static void tec_fixture_body(void *ctx) {
    tec_fixture_run_t *run = (tec_fixture_run_t *)ctx;
#if defined(__cplusplus) && defined(TEC_EXCEPTIONS_ENABLED)
    try {
        run->func();
    } catch (const std::exception &e) {
        if (dynamic_cast<const tec_assertion_failure *>(&e) == NULL &&
            dynamic_cast<const tec_skip_test *>(&e) == NULL) {
            tec_fail_appendf(TEC_PRE_SPACE
                             "%sFixture threw an unhandled std::exception: "
                             "%s\n",
                             tec_fail_prefix, e.what());
        }
        run->aborted = true;
    } catch (...) {
        tec_fail_appendf(TEC_PRE_SPACE
                         "%sFixture threw an unknown C++ exception.\n",
                         tec_fail_prefix);
        run->aborted = true;
    }
#else
    jmp_buf jump_buffer;
    tec_context.jump_target = &jump_buffer;
    if (setjmp(jump_buffer) == 0) {
        run->func();
    } else {
        run->aborted = true;
    }
    tec_context.jump_target = NULL;
#endif
}

/* Runs a fixture. Returns true if it failed (fatal or non-fatal assertion
 * failure, exception, or crash). Prints the failure if `token` is set. */
static bool tec_fixture_exec(tec_fixture_func_t func, const char *token) {
    tec_fixture_run_t run;
    size_t failed_before = tec_context.stats.failed_assertions;
    int sig;
    bool failed;

    run.func = func;
    run.aborted = false;
    tec_reset_failure_state();
    sig = tec_run_guarded(tec_fixture_body, &run);
    if (sig != 0) {
        tec_record_crash(sig);
    }
    failed = sig != 0 || run.aborted ||
             tec_context.stats.failed_assertions > failed_before;
    if (failed && token != NULL) {
        printf(TEC_PRE_SPACE_SHORT "%s%s Failed!\n", tec_fail_prefix, token);
        printf("%s", tec_context.failure_message);
        fflush(stdout);
    }
    return failed;
}

static void tec_print_suite_total(double suite_start) {
    char suite_time_buf[32];
    tec_format_time(tec_get_time() - suite_start, suite_time_buf,
                    sizeof(suite_time_buf));
    printf("%s  Suite total: %s%s\n", TEC_GRAY, suite_time_buf, TEC_RESET);
}

int tec_run_all(int argc, char **argv) {
    int result = 0;
    double suite_start = 0.0;
    double total_start = 0.0;
    double total_elapsed = 0.0;
    const char *current_suite = NULL;
    const tec_suite_t *current_suite_ptr = NULL;
    bool suite_setup_failed = false;
    bool test_setup_failed = false;
    bool has_printed_test_setup_failure = false;

    tec_detect_color_support(); /* This should stay above `tec_parse_args` */
    result = tec_parse_args(argc, argv);
    if (result)
        goto cleanup;
    tec_init_prefixes();
    tec_install_crash_handlers();

    total_start = tec_get_time();

    printf("%s================================\n", TEC_BLUE);
    printf("         C Test Runner          \n");
    printf("================================%s\n", TEC_RESET);

    tec_sort_registry();

    for (size_t i = 0; i < tec_context.registry.tec_count; ++i) {
        tec_entry_t *test = &tec_context.registry.entries[i];

        if (tec_context.options.filter_count != 0 && !tec_should_run(test)) {
            tec_context.stats.filtered_tests++;
            continue;
        }

        if (current_suite == NULL || strcmp(current_suite, test->suite) != 0) {
            if (current_suite != NULL) {
                if (current_suite_ptr && current_suite_ptr->teardown &&
                    !suite_setup_failed) {
                    tec_fixture_exec(current_suite_ptr->teardown,
                                     "Suite Teardown");
                }
                tec_print_suite_total(suite_start);
            }
            current_suite = test->suite;
            suite_start = tec_get_time();
            const char *display_name = strstr(test->file, "tests/");
            if (display_name == NULL) {
                display_name = strstr(test->file, "tests\\");
            }
            if (display_name) {
                display_name = display_name + 6;
            } else {
                const char *f_slash = strrchr(test->file, '/');
                const char *b_slash = strrchr(test->file, '\\');
                const char *last_slash =
                    (f_slash > b_slash) ? f_slash : b_slash;

                display_name = last_slash ? last_slash + 1 : test->file;
            }

            printf("%s\nSUITE: %s%s (%s)\n", TEC_MAGENTA, current_suite,
                   TEC_RESET, display_name);
            fflush(stdout);

            current_suite_ptr = tec_find_suite(current_suite);
            suite_setup_failed = false;
            test_setup_failed = false;
            has_printed_test_setup_failure = false;
            if (current_suite_ptr && current_suite_ptr->setup) {
                suite_setup_failed = tec_fixture_exec(current_suite_ptr->setup,
                                                      "Suite Setup");
            }
        }

        if (suite_setup_failed) {
            tec_context.stats.skipped_tests++;
            printf(TEC_PRE_SPACE_SHORT "%s%s (skipped due to setup failure)\n",
                   tec_skip_prefix, test->name);
            continue;
        }

        tec_context.current_passed = 0;
        tec_context.current_failed = 0;
        tec_context.current_test = test;
        tec_reset_failure_state();
        test_setup_failed = false;

        if (current_suite_ptr && current_suite_ptr->test_setup) {
            test_setup_failed =
                tec_fixture_exec(current_suite_ptr->test_setup, NULL);
        }
        if (test_setup_failed) {
            tec_context.stats.skipped_tests++;
            if (!has_printed_test_setup_failure) {
                printf(TEC_PRE_SPACE_SHORT "%sTest Setup Failed!\n",
                       tec_fail_prefix);
                printf("%s", tec_context.failure_message);
                has_printed_test_setup_failure = true;
            }
            printf(TEC_PRE_SPACE_SHORT
                   "%s%s (skipped due to test setup failure)\n",
                   tec_skip_prefix, test->name);
            fflush(stdout);
        } else {
            tec_test_run_t run;
            int sig;
            run.test = test;
            run.code = TEC_JUMP_INITIAL;
            tec_context.stats.ran_tests++;
            double test_start = tec_get_time();
            sig = tec_run_guarded(tec_test_body, &run);
            double test_elapsed = tec_get_time() - test_start;
            if (sig != 0) {
                tec_record_crash(sig);
                run.code = TEC_JUMP_CRASH;
            }
            tec_process_test_result(run.code, test, test_elapsed);
            if (current_suite_ptr && current_suite_ptr->test_teardown) {
                tec_fixture_exec(current_suite_ptr->test_teardown,
                                 "Test Teardown");
            }
        }
        tec_context.current_test = NULL;
        if (tec_context.options.fail_fast &&
            ((!test->xfail && tec_context.current_failed > 0) ||
             tec_context.stats.xpassed_tests > 0)) {
            break;
        }
    }

    if (current_suite_ptr && current_suite_ptr->teardown &&
        !suite_setup_failed) {
        tec_fixture_exec(current_suite_ptr->teardown, "Suite Teardown");
    }
    if (current_suite != NULL) {
        tec_print_suite_total(suite_start);
    }

    total_elapsed = tec_get_time() - total_start;
    char total_time_buf[32];
    tec_format_time(total_elapsed, total_time_buf, sizeof(total_time_buf));

    printf("\n%s================================%s\n", TEC_BLUE, TEC_RESET);
    printf("Tests:      "
           "%s%zu passed%s",
           TEC_GREEN,
           tec_context.stats.passed_tests + tec_context.stats.xfailed_tests,
           TEC_RESET);
    if (tec_context.stats.xfailed_tests > 0) {
        printf(" (%s%zuP%s, %s%zuXF%s)", TEC_GREEN,
               tec_context.stats.passed_tests, TEC_RESET, TEC_MAGENTA,
               tec_context.stats.xfailed_tests, TEC_RESET);
    }
    printf(", %s%zu failed%s", TEC_RED,
           tec_context.stats.failed_tests + tec_context.stats.xpassed_tests,
           TEC_RESET);
    if (tec_context.stats.xpassed_tests > 0) {
        printf(" (%s%zuF%s, %s%zuXP%s)", TEC_RED,
               tec_context.stats.failed_tests, TEC_RESET, TEC_MAGENTA,
               tec_context.stats.xpassed_tests, TEC_RESET);
    }
    if (tec_context.stats.crashed_tests > 0) {
        printf(" (%s%zu crashed%s)", TEC_RED, tec_context.stats.crashed_tests,
               TEC_RESET);
    }
    if (tec_context.stats.skipped_tests > 0) {
        printf(", %s%zu skipped%s", TEC_YELLOW, tec_context.stats.skipped_tests,
               TEC_RESET);
    }
    if (tec_context.stats.filtered_tests > 0) {
        printf(", %s%zu filtered%s", TEC_CYAN, tec_context.stats.filtered_tests,
               TEC_RESET);
    }
    printf(" (%zu total)\n", tec_context.registry.tec_count);

    printf("Assertions: %s%zu passed%s, %s%zu failed%s (%zu total)\n",
           TEC_GREEN, tec_context.stats.passed_assertions, TEC_RESET, TEC_RED,
           tec_context.stats.failed_assertions, TEC_RESET,
           tec_context.stats.total_assertions);
    printf("Time:       %s%s%s\n", TEC_CYAN, total_time_buf, TEC_RESET);

    if (tec_context.stats.failed_tests > 0 ||
        tec_context.stats.xpassed_tests > 0) {
        printf("\n%sSome tests failed!%s\n", TEC_RED, TEC_RESET);
        result = 1;
    } else if (tec_context.stats.ran_tests == 0) {
        printf("\n%sWarning: No tests were run.%s\n", TEC_YELLOW, TEC_RESET);
        if (tec_context.stats.filtered_tests > 0) {
            printf("%sAll %s%zu%s tests were filtered out by the following "
                   "criteria:\n",
                   tec_skip_prefix, TEC_CYAN, tec_context.stats.filtered_tests,
                   TEC_RESET);

            const char *prefix = tec_context.options.filter_by_filename
                                     ? TEC_PRE_SPACE_SHORT "--file -f"
                                     : TEC_PRE_SPACE_SHORT "-f";
            for (size_t i = 0; i < tec_context.options.filter_count; ++i) {
                printf(TEC_PRE_SPACE_SHORT "%s %s%s%s\n", prefix, TEC_MAGENTA,
                       tec_context.options.filters[i], TEC_RESET);
            }
        }
        result = 1;
    } else if (tec_context.stats.skipped_tests > 0) {
        printf("\n%sTests passed, but some were skipped.%s\n", TEC_YELLOW,
               TEC_RESET);
        result = 0;
    } else {
        printf("\n%sAll tests passed!%s\n", TEC_GREEN, TEC_RESET);
        result = 0;
    }
    fflush(stdout);

cleanup:
    tec_restore_crash_handlers();
    free(tec_context.registry.entries);
    free(tec_context.registry.suites);
    free(tec_context.options.filters);
    memset(&tec_context, 0, sizeof(tec_context_t));
    return result;
}

#ifdef __cplusplus
}
#endif
#endif // TEC_IMPLEMENTATION
