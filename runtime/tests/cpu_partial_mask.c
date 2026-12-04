/* Include the CPU implementation to seed and inspect individual PE values. */
#include "../cpu/asc_runtime.c"

#include <assert.h>

int main(void)
{
    asc_context *ctx = asc_init(4);
    assert(ctx != NULL);
    asc_field *field = asc_alloc_i64(ctx);
    assert(field != NULL);

    const int64_t initial[] = {5, 20, 10, 30};
    memcpy(field->values, initial, sizeof(initial));
    asc_save_responders(ctx);
    asc_search_gt_i64(ctx, field, 10);
    assert(asc_count_responders(ctx) == 2);

    asc_broadcast_i64(ctx, field, 42);
    const int64_t expected[] = {5, 42, 10, 42};
    assert(memcmp(field->values, expected, sizeof(expected)) == 0);

    asc_field *increment = asc_alloc_i64(ctx);
    assert(increment != NULL);
    asc_broadcast_i64(ctx, increment, INT64_MAX);

    asc_save_responders(ctx);
    asc_search_gt_i64(ctx, field, 42);
    assert(asc_count_responders(ctx) == 0);
    asc_add_i64(ctx, field, field, increment);
    assert(memcmp(field->values, expected, sizeof(expected)) == 0);
    asc_restore_responders(ctx);
    assert(asc_count_responders(ctx) == 2);

    asc_add_i64(ctx, field, field, increment);
    asc_restore_responders(ctx);
    assert(asc_count_responders(ctx) == 4);
    const int64_t expected_sum[] = {5, INT64_MIN + 41, 10, INT64_MIN + 41};
    assert(memcmp(field->values, expected_sum, sizeof(expected_sum)) == 0);

    asc_save_responders(ctx);
    asc_finalize(ctx);
    return 0;
}
