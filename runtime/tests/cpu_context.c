#include "asc_runtime.h"

#include <assert.h>
#include <stddef.h>

int main(void)
{
    assert(asc_init(0) == NULL);
    assert(asc_init(-1) == NULL);

    asc_context *ctx = asc_init(4);
    assert(ctx != NULL);
    assert(asc_count_responders(ctx) == 4);
    assert(asc_any_responders(ctx) == 1);

    asc_activate_all(ctx);
    assert(asc_count_responders(ctx) == 4);

    asc_field *field = asc_alloc_i64(ctx);
    asc_field *other = asc_alloc_i64(ctx);
    assert(field != NULL);
    assert(other != NULL);
    asc_free_field(ctx, field);

    asc_search_gt_i64(ctx, other, -1);
    assert(asc_count_responders(ctx) == 4);
    asc_broadcast_i64(ctx, other, 10);
    asc_search_gt_i64(ctx, other, 9);
    assert(asc_count_responders(ctx) == 4);

    asc_search_gt_i64(ctx, other, 10);
    assert(asc_count_responders(ctx) == 0);
    assert(asc_any_responders(ctx) == 0);
    asc_broadcast_i64(ctx, other, 0);
    asc_search_gt_i64(ctx, other, -1);
    assert(asc_count_responders(ctx) == 0);

    asc_activate_all(ctx);
    asc_search_gt_i64(ctx, other, 9);
    assert(asc_count_responders(ctx) == 4);

    asc_finalize(ctx);
    return 0;
}
