#ifndef TEC_TESTS_META_H
#define TEC_TESTS_META_H

#include "../../tec.h"

/*
 * Helpers for testing tec.h itself.
 *
 * META_EXPECT_FAILS_WITH(check, text) runs `check`, which must be a single
 * non-fatal TEC_EXPECT_* that is supposed to FAIL, and asserts that it did
 * fail and that its failure message contains `text`. The failure is then
 * erased from the test's record, so the enclosing test passes. This lets us
 * verify failure detection and failure output precisely, instead of relying
 * on TEC_XFAIL (which passes on *any* failure).
 */
#define META_EXPECT_FAILS_WITH(check, text) META_CHECK_FAILS(text, check)
/* Variadic so an already-expanded check (which contains commas) can be
 * forwarded. */
#define META_EXPECT_FAILS(...) META_CHECK_FAILS("", __VA_ARGS__)

#define META_CHECK_FAILS(text, ...)                                            \
    do {                                                                       \
        size_t meta_failed_ = tec_context.current_failed;                      \
        size_t meta_stat_ = tec_context.stats.failed_assertions;               \
        size_t meta_len_ = tec_context.failure_message_len;                    \
        __VA_ARGS__;                                                           \
        bool meta_did_fail_ = tec_context.current_failed == meta_failed_ + 1;  \
        bool meta_has_text_ =                                                  \
            strstr(tec_context.failure_message + meta_len_, (text)) != NULL;   \
        if (!meta_has_text_) {                                                 \
            printf("    [meta] expected failure text: %s\n    [meta] got: %s", \
                   (text), tec_context.failure_message + meta_len_);           \
        }                                                                      \
        tec_context.current_failed = meta_failed_;                             \
        tec_context.stats.failed_assertions = meta_stat_;                      \
        tec_context.failure_message_len = meta_len_;                           \
        tec_context.failure_message[meta_len_] = '\0';                         \
        TEC_ASSERT_TRUE(meta_did_fail_);                                       \
        TEC_ASSERT_TRUE(meta_has_text_);                                       \
    } while (0)

/* Formats `var` (an lvalue) with TEC_FMT and checks the exact output. */
#define META_FMT_IS(var, expected)                                             \
    do {                                                                       \
        char meta_buf_[TEC_FMT_SLOT_SIZE];                                     \
        TEC_FMT(var, meta_buf_);                                               \
        TEC_EXPECT_STR_EQ(meta_buf_, (expected));                              \
    } while (0)

#endif
