#include "asc_runtime.h"

#include <assert.h>
#include <math.h>
#include <string.h>

int main(int argc, char **argv)
{
    asc_context *ctx = asc_init(4);
    assert(ctx != NULL);
    asc_field *lhs = asc_alloc_i64(ctx);
    asc_field *rhs = asc_alloc_i64(ctx);
    asc_field *out = asc_alloc_i64(ctx);
    asc_field *real = asc_alloc_f64(ctx);
    asc_field *real_rhs = asc_alloc_f64(ctx);
    asc_field *text = asc_alloc_string(ctx);
    assert(lhs && rhs && out && real && real_rhs && text);

    if (argc == 2) {
        if (strcmp(argv[1], "divide") == 0) {
            asc_binary_i64(ctx, out, lhs, rhs, ASC_DIV);
        } else if (strcmp(argv[1], "remainder") == 0) {
            asc_binary_i64(ctx, out, lhs, rhs, ASC_REM);
        } else if (strcmp(argv[1], "real-divide") == 0) {
            asc_broadcast_f64(ctx, real_rhs, -0.0);
            asc_binary_f64(ctx, real, real, real_rhs, ASC_DIV);
        } else if (strcmp(argv[1], "empty") == 0) {
            asc_compare_scalar_i64(ctx, lhs, 1, ASC_EQ);
            (void)asc_reduce_i64(ctx, lhs, ASC_MINIMUM, 0);
        } else if (strcmp(argv[1], "nth") == 0) {
            (void)asc_reduce_i64(ctx, lhs, ASC_NTH, 5);
        } else if (strcmp(argv[1], "nth-real") == 0) {
            asc_broadcast_f64(ctx, real, NAN);
            asc_store_index_f64(ctx, real, 0, 1.0);
            (void)asc_reduce_f64(ctx, real, ASC_NTH, 2);
        } else if (strcmp(argv[1], "non-ascii") == 0) {
            asc_store_index_string(ctx, text, 0, (asc_string_view){"\xc3\xa9", 2});
            (void)asc_reduce_string(ctx, text, ASC_MINIMUM, 0);
        } else if (strcmp(argv[1], "stale") == 0) {
            asc_context *one = asc_init(1);
            assert(one != NULL);
            asc_field *field = asc_alloc_i64(one);
            assert(field != NULL);
            asc_release_responders(one);
            int64_t replacement = asc_allocate_row(one);
            assert(replacement != 0);
            (void)asc_load_index_i64(one, field, 0);
        }
        asc_finalize(ctx);
        return 2;
    }

    asc_store_index_i64(ctx, lhs, 0, INT64_MIN);
    asc_store_index_i64(ctx, lhs, 1, -4);
    asc_store_index_i64(ctx, lhs, 2, 8);
    asc_store_index_i64(ctx, lhs, 3, 8);
    asc_store_index_i64(ctx, rhs, 0, -1);
    asc_store_index_i64(ctx, rhs, 1, 3);
    asc_broadcast_i64(ctx, out, 91);

    asc_save_responders(ctx);
    asc_compare_scalar_i64(ctx, rhs, 0, ASC_NE);
    asc_binary_i64(ctx, out, lhs, rhs, ASC_DIV);
    assert(asc_load_index_i64(ctx, out, 0) == INT64_MIN);
    assert(asc_load_index_i64(ctx, out, 1) == -1);
    assert(asc_load_index_i64(ctx, out, 2) == 91);
    asc_binary_i64(ctx, out, lhs, rhs, ASC_REM);
    assert(asc_load_index_i64(ctx, out, 0) == 0);
    assert(asc_load_index_i64(ctx, out, 1) == -1);
    asc_restore_responders(ctx);
    const struct {
        asc_integer_op op;
        int64_t expected;
    } ops[] = {
        {ASC_ADD, -1}, {ASC_SUB, -7}, {ASC_MUL, -12},
        {ASC_BIT_AND, 0}, {ASC_BIT_XOR, -1}, {ASC_BIT_OR, -1},
    };
    for (size_t i = 0; i < sizeof(ops) / sizeof(ops[0]); ++i) {
        asc_binary_i64(ctx, out, lhs, rhs, ops[i].op);
        assert(asc_load_index_i64(ctx, out, 1) == ops[i].expected);
    }
    assert(asc_reduce_i64(ctx, lhs, ASC_MINIMUM, 0) == INT64_MIN);
    assert(asc_reduce_i64(ctx, lhs, ASC_NTH, 2) == -4);
    assert(asc_reduce_i64(ctx, lhs, ASC_MAXIMUM, 0) == 8);
    int64_t max_index = asc_reduce_index_i64(ctx, lhs, ASC_MAXIMUM, 0);
    assert(asc_load_index_i64(ctx, lhs, max_index) == 8);
    int64_t first = asc_get_responder(ctx);
    assert(first == asc_get_responder(ctx));
    assert(first == asc_take_responder(ctx));
    assert(first != asc_get_responder(ctx));
    assert(asc_count_responders(ctx) == 3);
    asc_activate_all(ctx);

    asc_convert_i64_f64(ctx, real, lhs);
    assert(asc_load_index_f64(ctx, real, 1) == -4.0);
    asc_broadcast_f64(ctx, real_rhs, 2.0);
    asc_binary_f64(ctx, real, real, real_rhs, ASC_DIV);
    assert(asc_load_index_f64(ctx, real, 1) == -2.0);
    asc_store_index_f64(ctx, real, 0, NAN);
    asc_store_index_f64(ctx, real, 1, 0.0);
    asc_store_index_f64(ctx, real, 2, -0.0);
    asc_store_index_f64(ctx, real, 3, NAN);
    assert(signbit(asc_reduce_f64(ctx, real, ASC_MINIMUM, 0)));
    assert(!signbit(asc_reduce_f64(ctx, real, ASC_MAXIMUM, 0)));
    assert(asc_reduce_index_f64(ctx, real, ASC_NTH, 1) == 2);
    asc_compare_f64(ctx, real, real, ASC_NE);
    assert(asc_count_responders(ctx) == 2);
    double nan = asc_reduce_f64(ctx, real, ASC_NTH, 2);
    uint64_t bits;
    memcpy(&bits, &nan, sizeof(bits));
    assert(bits == UINT64_C(0x7ff8000000000000));
    asc_activate_all(ctx);
    asc_store_index_string(ctx, text, 0, (asc_string_view){"a\0z", 3});
    asc_store_index_string(ctx, text, 1, (asc_string_view){"ab", 2});
    asc_string_view nth = asc_reduce_string(ctx, text, ASC_NTH, 3);
    assert(nth.length == 3 && memcmp(nth.data, "a\0z", 3) == 0);
    assert(asc_reduce_index_string(ctx, text, ASC_MAXIMUM, 0) == 1);
    asc_broadcast_string(ctx, text, nth);
    asc_string_view copied = asc_load_index_string(ctx, text, 3);
    assert(copied.length == 3 && memcmp(copied.data, "a\0z", 3) == 0);
    asc_release_responders(ctx);
    int64_t replacement = asc_allocate_row(ctx);
    assert(asc_load_index_string(ctx, text, replacement).length == 0);
    asc_finalize(ctx);
    return 0;
}
