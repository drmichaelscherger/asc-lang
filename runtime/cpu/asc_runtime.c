#include "asc_runtime.h"

#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct asc_string {
    char *data;
    size_t length;
};

struct asc_field {
    struct asc_field *next;
    struct asc_string *strings;
    int64_t values[];
};

struct asc_saved_mask {
    struct asc_saved_mask *next;
    uint8_t responders[];
};

struct asc_context {
    size_t num_pes;
    int64_t *row_indices;
    uint64_t next_generation;
    asc_field *fields;
    struct asc_saved_mask *saved_masks;
    uint8_t responders[];
};

asc_context *asc_init_empty(int64_t num_pes)
{
    if (num_pes <= 0 || (uint64_t)num_pes > SIZE_MAX / sizeof(int64_t) ||
        (uint64_t)num_pes > SIZE_MAX - sizeof(asc_context)) {
        return NULL;
    }

    asc_context *ctx = malloc(sizeof(*ctx) + (size_t)num_pes);
    if (ctx == NULL) {
        return NULL;
    }

    ctx->num_pes = (size_t)num_pes;
    ctx->fields = NULL;
    ctx->saved_masks = NULL;
    ctx->row_indices = malloc(ctx->num_pes * sizeof(*ctx->row_indices));
    if (ctx->row_indices == NULL) {
        free(ctx);
        return NULL;
    }
    for (size_t pe = 0; pe < ctx->num_pes; ++pe) {
        ctx->row_indices[pe] = -1;
    }
    ctx->next_generation = 1;
    memset(ctx->responders, 0, ctx->num_pes);
    return ctx;
}

asc_context *asc_init(int64_t num_pes)
{
    asc_context *ctx = asc_init_empty(num_pes);
    if (ctx != NULL) {
        for (size_t pe = 0; pe < ctx->num_pes; ++pe) {
            ctx->row_indices[pe] = (int64_t)pe;
        }
        asc_activate_all(ctx);
    }
    return ctx;
}

int64_t asc_allocate_row(asc_context *ctx)
{
    size_t pe = 0;
    while (pe < ctx->num_pes && ctx->row_indices[pe] >= 0) {
        ++pe;
    }
    if (pe == ctx->num_pes) {
        fputs("ASC runtime error: association capacity exhausted\n", stderr);
        exit(EXIT_FAILURE);
    }

    int64_t capacity = (int64_t)ctx->num_pes;
    if (ctx->next_generation > (uint64_t)((INT64_MAX - (int64_t)pe) / capacity)) {
        fputs("ASC runtime error: association indices exhausted\n", stderr);
        exit(EXIT_FAILURE);
    }
    /* Encode the generation and slot so a reused slot gets a different index. */
    int64_t index = (int64_t)ctx->next_generation * capacity + (int64_t)pe;
    ++ctx->next_generation;
    for (asc_field *field = ctx->fields; field != NULL; field = field->next) {
        if (field->strings != NULL) {
            free(field->strings[pe].data);
            field->strings[pe] = (struct asc_string){0};
        } else {
            field->values[pe] = 0;
        }
    }
    ctx->row_indices[pe] = index;
    return index;
}

void asc_finalize(asc_context *ctx)
{
    if (ctx == NULL) {
        return;
    }
    while (ctx->fields != NULL) {
        asc_free_field(ctx, ctx->fields);
    }
    while (ctx->saved_masks != NULL) {
        struct asc_saved_mask *saved = ctx->saved_masks;
        ctx->saved_masks = saved->next;
        free(saved);
    }
    free(ctx->row_indices);
    free(ctx);
}

asc_field *asc_alloc_i64(asc_context *ctx)
{
    if (ctx->num_pes > (SIZE_MAX - sizeof(asc_field)) / sizeof(int64_t)) {
        return NULL;
    }

    asc_field *field = calloc(1, sizeof(*field) + ctx->num_pes * sizeof(int64_t));
    if (field == NULL) {
        return NULL;
    }

    field->next = ctx->fields;
    ctx->fields = field;
    return field;
}

void asc_free_field(asc_context *ctx, asc_field *field)
{
    asc_field **link = &ctx->fields;
    while (*link != NULL && *link != field) {
        link = &(*link)->next;
    }
    if (*link != NULL) {
        *link = field->next;
        if (field->strings != NULL) {
            for (size_t pe = 0; pe < ctx->num_pes; ++pe) {
                free(field->strings[pe].data);
            }
            free(field->strings);
        }
        free(field);
    }
}

void asc_activate_all(asc_context *ctx)
{
    for (size_t pe = 0; pe < ctx->num_pes; ++pe) {
        ctx->responders[pe] = ctx->row_indices[pe] >= 0;
    }
}

void asc_save_responders(asc_context *ctx)
{
    struct asc_saved_mask *saved = NULL;
    if (ctx->num_pes <= SIZE_MAX - sizeof(*saved)) {
        saved = malloc(sizeof(*saved) + ctx->num_pes);
    }
    if (saved == NULL) {
        fputs("ASC runtime error: unable to save responder set\n", stderr);
        exit(EXIT_FAILURE);
    }

    memcpy(saved->responders, ctx->responders, ctx->num_pes);
    saved->next = ctx->saved_masks;
    ctx->saved_masks = saved;
}

void asc_restore_responders(asc_context *ctx)
{
    struct asc_saved_mask *saved = ctx->saved_masks;
    if (saved == NULL) {
        fputs("ASC runtime error: no saved responder set to restore\n", stderr);
        exit(EXIT_FAILURE);
    }

    memcpy(ctx->responders, saved->responders, ctx->num_pes);
    ctx->saved_masks = saved->next;
    free(saved);
}

void asc_save_nonresponders(asc_context *ctx)
{
    const struct asc_saved_mask *incoming = ctx->saved_masks;
    if (incoming == NULL) {
        fputs("ASC runtime error: no incoming responder set saved\n", stderr);
        exit(EXIT_FAILURE);
    }

    asc_save_responders(ctx);
    for (size_t pe = 0; pe < ctx->num_pes; ++pe) {
        ctx->saved_masks->responders[pe] =
            incoming->responders[pe] && !ctx->responders[pe];
    }
}

int64_t asc_count_responders(const asc_context *ctx)
{
    int64_t count = 0;
    for (size_t pe = 0; pe < ctx->num_pes; ++pe) {
        count += ctx->responders[pe] != 0;
    }
    return count;
}

int32_t asc_any_responders(const asc_context *ctx)
{
    for (size_t pe = 0; pe < ctx->num_pes; ++pe) {
        if (ctx->responders[pe] != 0) {
            return 1;
        }
    }
    return 0;
}

void asc_broadcast_i64(asc_context *ctx, asc_field *dst, int64_t value)
{
    for (size_t pe = 0; pe < ctx->num_pes; ++pe) {
        if (ctx->responders[pe]) {
            dst->values[pe] = value;
        }
    }
}

void asc_store_i64(asc_context *ctx, asc_field *dst, int64_t pe, int64_t value)
{
    (void)ctx;
    dst->values[pe] = value;
}

static _Noreturn void runtime_error(const char *message)
{
    fprintf(stderr, "ASC runtime error: %s\n", message);
    exit(EXIT_FAILURE);
}

static struct asc_saved_mask *saved_top(const asc_context *ctx)
{
    if (ctx->saved_masks == NULL) {
        runtime_error("no incoming responder set saved");
    }
    return ctx->saved_masks;
}

void asc_swap_responders(asc_context *ctx)
{
    struct asc_saved_mask *saved = saved_top(ctx);
    for (size_t pe = 0; pe < ctx->num_pes; ++pe) {
        uint8_t current = ctx->responders[pe];
        ctx->responders[pe] = saved->responders[pe];
        saved->responders[pe] = current;
    }
}

void asc_prepare_or_rhs(asc_context *ctx)
{
    struct asc_saved_mask *saved = saved_top(ctx);
    for (size_t pe = 0; pe < ctx->num_pes; ++pe) {
        uint8_t current = ctx->responders[pe];
        ctx->responders[pe] = saved->responders[pe] && !current;
        saved->responders[pe] = current;
    }
}

void asc_complement_responders(asc_context *ctx)
{
    struct asc_saved_mask *saved = saved_top(ctx);
    for (size_t pe = 0; pe < ctx->num_pes; ++pe) {
        saved->responders[pe] = saved->responders[pe] && !ctx->responders[pe];
    }
    asc_restore_responders(ctx);
}

void asc_union_responders(asc_context *ctx)
{
    struct asc_saved_mask *saved = saved_top(ctx);
    for (size_t pe = 0; pe < ctx->num_pes; ++pe) {
        saved->responders[pe] |= ctx->responders[pe];
    }
    asc_restore_responders(ctx);
}

void asc_xor_responders(asc_context *ctx)
{
    struct asc_saved_mask *saved = saved_top(ctx);
    for (size_t pe = 0; pe < ctx->num_pes; ++pe) {
        saved->responders[pe] ^= ctx->responders[pe];
    }
    asc_restore_responders(ctx);
}

static size_t checked_slot(const asc_context *ctx, int64_t index)
{
    if (index >= 0) {
        size_t pe = (size_t)(index % (int64_t)ctx->num_pes);
        if (ctx->row_indices[pe] == index) {
            return pe;
        }
    }
    runtime_error("invalid association index");
}

void asc_store_index_i64(asc_context *ctx, asc_field *dst, int64_t index, int64_t value)
{
    dst->values[checked_slot(ctx, index)] = value;
}

int64_t asc_load_index_i64(const asc_context *ctx, const asc_field *field, int64_t index)
{
    return field->values[checked_slot(ctx, index)];
}

static int64_t signed_bits(uint64_t bits)
{
    int64_t value;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

static int64_t integer_binary(int64_t lhs, int64_t rhs, asc_integer_op op)
{
    switch (op) {
    case ASC_ADD: return signed_bits((uint64_t)lhs + (uint64_t)rhs);
    case ASC_SUB: return signed_bits((uint64_t)lhs - (uint64_t)rhs);
    case ASC_MUL: return signed_bits((uint64_t)lhs * (uint64_t)rhs);
    case ASC_BIT_AND: return lhs & rhs;
    case ASC_BIT_XOR: return lhs ^ rhs;
    case ASC_BIT_OR: return lhs | rhs;
    case ASC_DIV:
    case ASC_REM:
        if (rhs == 0) {
            runtime_error(op == ASC_DIV ? "division by zero" : "remainder by zero");
        }
        if (lhs == INT64_MIN && rhs == -1) {
            return op == ASC_DIV ? INT64_MIN : 0;
        }
        return op == ASC_DIV ? lhs / rhs : lhs % rhs;
    }
    runtime_error("invalid integer operation");
    return 0;
}

void asc_binary_i64(asc_context *ctx, asc_field *dst, const asc_field *lhs,
                    const asc_field *rhs, asc_integer_op op)
{
    for (size_t pe = 0; pe < ctx->num_pes; ++pe) {
        if (ctx->responders[pe]) {
            dst->values[pe] = integer_binary(lhs->values[pe], rhs->values[pe], op);
        }
    }
}

void asc_add_i64(asc_context *ctx, asc_field *dst,
                 const asc_field *lhs, const asc_field *rhs)
{
    asc_binary_i64(ctx, dst, lhs, rhs, ASC_ADD);
}

void asc_assign_i64(asc_context *ctx, asc_field *dst, const asc_field *src)
{
    for (size_t pe = 0; pe < ctx->num_pes; ++pe) {
        if (ctx->responders[pe]) {
            dst->values[pe] = src->values[pe];
        }
    }
}

/* Use the C comparisons directly so real NaNs retain unordered semantics. */
#define DEFINE_COMPARE(name, type)                                     \
    static int name(type lhs, type rhs, asc_relation relation)           \
    {                                                                   \
        switch (relation) {                                             \
        case ASC_EQ: return lhs == rhs;                                  \
        case ASC_NE: return lhs != rhs;                                  \
        case ASC_LT: return lhs < rhs;                                   \
        case ASC_LE: return lhs <= rhs;                                  \
        case ASC_GT: return lhs > rhs;                                   \
        case ASC_GE: return lhs >= rhs;                                  \
        }                                                               \
        runtime_error("invalid relation");                               \
        return 0;                                                       \
    }
DEFINE_COMPARE(compare_i64, int64_t)
DEFINE_COMPARE(compare_f64, double)
#undef DEFINE_COMPARE

void asc_compare_i64(asc_context *ctx, const asc_field *lhs, const asc_field *rhs,
                     asc_relation relation)
{
    for (size_t pe = 0; pe < ctx->num_pes; ++pe) {
        ctx->responders[pe] = ctx->responders[pe] &&
            compare_i64(lhs->values[pe], rhs->values[pe], relation);
    }
}

void asc_compare_scalar_i64(asc_context *ctx, const asc_field *lhs, int64_t rhs,
                            asc_relation relation)
{
    for (size_t pe = 0; pe < ctx->num_pes; ++pe) {
        ctx->responders[pe] = ctx->responders[pe] &&
            compare_i64(lhs->values[pe], rhs, relation);
    }
}

void asc_search_gt_i64(asc_context *ctx, const asc_field *field, int64_t threshold)
{
    asc_compare_scalar_i64(ctx, field, threshold, ASC_GT);
}

void asc_search_fields_gt_i64(asc_context *ctx, const asc_field *lhs,
                              const asc_field *rhs)
{
    asc_compare_i64(ctx, lhs, rhs, ASC_GT);
}

static void release_slot(asc_context *ctx, size_t pe)
{
    ctx->row_indices[pe] = -1;
    ctx->responders[pe] = 0;
    for (asc_field *field = ctx->fields; field != NULL; field = field->next) {
        if (field->strings != NULL) {
            free(field->strings[pe].data);
            field->strings[pe] = (struct asc_string){0};
        }
    }
    for (struct asc_saved_mask *saved = ctx->saved_masks; saved != NULL;
         saved = saved->next) {
        saved->responders[pe] = 0;
    }
}

void asc_release_gt_i64(asc_context *ctx, const asc_field *field, int64_t threshold)
{
    for (size_t pe = 0; pe < ctx->num_pes; ++pe) {
        if (ctx->responders[pe] && field->values[pe] > threshold) {
            release_slot(ctx, pe);
        }
    }
}

void asc_release_responders(asc_context *ctx)
{
    for (size_t pe = 0; pe < ctx->num_pes; ++pe) {
        if (ctx->responders[pe]) {
            release_slot(ctx, pe);
        }
    }
}

int64_t asc_get_responder(const asc_context *ctx)
{
    for (size_t pe = 0; pe < ctx->num_pes; ++pe) {
        if (ctx->responders[pe]) {
            return ctx->row_indices[pe];
        }
    }
    return -1;
}

int64_t asc_take_responder(asc_context *ctx)
{
    int64_t index = asc_get_responder(ctx);
    if (index >= 0) {
        ctx->responders[checked_slot(ctx, index)] = 0;
    }
    return index;
}

_Static_assert(sizeof(double) == sizeof(int64_t) && FLT_RADIX == 2 &&
               DBL_MANT_DIG == 53 && DBL_MAX_EXP == 1024, "ASC needs binary64 double");

static double as_real(int64_t bits)
{
    double value;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

static int64_t real_bits(double value)
{
    if (isnan(value)) {
        return signed_bits(UINT64_C(0x7ff8000000000000));
    }
    int64_t bits;
    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

asc_field *asc_alloc_f64(asc_context *ctx)
{
    return asc_alloc_i64(ctx);
}

void asc_store_index_f64(asc_context *ctx, asc_field *field, int64_t index, double value)
{
    asc_store_index_i64(ctx, field, index, real_bits(value));
}

double asc_load_index_f64(const asc_context *ctx, const asc_field *field, int64_t index)
{
    return as_real(asc_load_index_i64(ctx, field, index));
}

void asc_broadcast_f64(asc_context *ctx, asc_field *dst, double value)
{
    asc_broadcast_i64(ctx, dst, real_bits(value));
}

void asc_convert_i64_f64(asc_context *ctx, asc_field *dst, const asc_field *src)
{
    for (size_t pe = 0; pe < ctx->num_pes; ++pe) {
        if (ctx->responders[pe]) {
            dst->values[pe] = real_bits((double)src->values[pe]);
        }
    }
}

static double real_binary(double lhs, double rhs, asc_integer_op op)
{
    switch (op) {
    case ASC_ADD: return lhs + rhs;
    case ASC_SUB: return lhs - rhs;
    case ASC_MUL: return lhs * rhs;
    case ASC_DIV:
        if (rhs == 0.0) {
            runtime_error("division by zero");
        }
        return lhs / rhs;
    default:
        runtime_error("invalid real operation");
        return 0.0;
    }
}

void asc_binary_f64(asc_context *ctx, asc_field *dst, const asc_field *lhs,
                    const asc_field *rhs, asc_integer_op op)
{
    for (size_t pe = 0; pe < ctx->num_pes; ++pe) {
        if (ctx->responders[pe]) {
            dst->values[pe] = real_bits(real_binary(as_real(lhs->values[pe]), as_real(rhs->values[pe]), op));
        }
    }
}

void asc_compare_f64(asc_context *ctx, const asc_field *lhs, const asc_field *rhs,
                     asc_relation relation)
{
    for (size_t pe = 0; pe < ctx->num_pes; ++pe) {
        ctx->responders[pe] = ctx->responders[pe] &&
            compare_f64(as_real(lhs->values[pe]), as_real(rhs->values[pe]), relation);
    }
}

struct reduction_entry {
    int64_t bits;
    int64_t index;
};

static int order_i64(const void *left, const void *right)
{
    const struct reduction_entry *lhs = left;
    const struct reduction_entry *rhs = right;
    return (lhs->bits > rhs->bits) - (lhs->bits < rhs->bits);
}

static int order_f64(const void *left, const void *right)
{
    const struct reduction_entry *lhs = left;
    const struct reduction_entry *rhs = right;
    double a = as_real(lhs->bits);
    double b = as_real(rhs->bits);
    if (a == 0.0 && b == 0.0) {
        return !!signbit(b) - !!signbit(a);
    }
    return (a > b) - (a < b);
}

static struct reduction_entry reduce_field(const asc_context *ctx, const asc_field *field,
                                           asc_reduction reduction, int64_t position, int real)
{
    size_t count = (size_t)asc_count_responders(ctx);
    if (count == 0) {
        runtime_error("empty responder set in reduction");
    }
    if (count > SIZE_MAX / sizeof(struct reduction_entry)) {
        runtime_error("unable to allocate reduction workspace");
    }
    struct reduction_entry *entries = malloc(count * sizeof(*entries));
    if (entries == NULL) {
        runtime_error("unable to allocate reduction workspace");
    }

    struct reduction_entry nan_entry = {0};
    size_t ordered = 0;
    for (size_t pe = 0; pe < ctx->num_pes; ++pe) {
        if (!ctx->responders[pe]) {
            continue;
        }
        struct reduction_entry entry = {field->values[pe], ctx->row_indices[pe]};
        if (real && isnan(as_real(entry.bits))) {
            nan_entry = entry;
        } else {
            entries[ordered++] = entry;
        }
    }

    size_t candidates = ordered != 0 ? ordered : count;
    if (reduction == ASC_NTH && (position < 1 || (uint64_t)position > candidates)) {
        free(entries);
        runtime_error("reduction position out of range");
    }
    struct reduction_entry result = nan_entry;
    if (ordered != 0) {
        qsort(entries, ordered, sizeof(*entries), real ? order_f64 : order_i64);
        size_t selected = 0;
        if (reduction == ASC_MAXIMUM) {
            selected = ordered - 1;
        } else if (reduction == ASC_NTH) {
            selected = (size_t)position - 1;
        }
        result = entries[selected];
    }
    free(entries);
    return result;
}

int64_t asc_reduce_i64(const asc_context *ctx, const asc_field *field,
                       asc_reduction reduction, int64_t position)
{
    return reduce_field(ctx, field, reduction, position, 0).bits;
}

int64_t asc_reduce_index_i64(const asc_context *ctx, const asc_field *field,
                             asc_reduction reduction, int64_t position)
{
    return reduce_field(ctx, field, reduction, position, 0).index;
}

double asc_reduce_f64(const asc_context *ctx, const asc_field *field,
                      asc_reduction reduction, int64_t position)
{
    return as_real(reduce_field(ctx, field, reduction, position, 1).bits);
}

int64_t asc_reduce_index_f64(const asc_context *ctx, const asc_field *field,
                             asc_reduction reduction, int64_t position)
{
    return reduce_field(ctx, field, reduction, position, 1).index;
}

asc_field *asc_alloc_string(asc_context *ctx)
{
    asc_field *field = malloc(sizeof(*field));
    if (field == NULL) {
        return NULL;
    }
    field->strings = calloc(ctx->num_pes, sizeof(*field->strings));
    if (field->strings == NULL) {
        free(field);
        return NULL;
    }
    field->next = ctx->fields;
    ctx->fields = field;
    return field;
}

static asc_string_view string_view(struct asc_string string)
{
    return (asc_string_view){string.data, string.length};
}

static struct asc_string copy_string(asc_string_view value)
{
    struct asc_string result = {NULL, value.length};
    if (value.length != 0) {
        result.data = malloc(value.length);
        if (result.data == NULL) {
            runtime_error("unable to allocate string");
        }
        memcpy(result.data, value.data, value.length);
    }
    return result;
}

static void store_string(struct asc_string *destination, asc_string_view value)
{
    struct asc_string copy = copy_string(value);
    free(destination->data);
    *destination = copy;
}

void asc_store_index_string(asc_context *ctx, asc_field *field, int64_t index,
                             asc_string_view value)
{
    store_string(&field->strings[checked_slot(ctx, index)], value);
}

asc_string_view asc_load_index_string(const asc_context *ctx, const asc_field *field,
                                       int64_t index)
{
    return string_view(field->strings[checked_slot(ctx, index)]);
}

void asc_assign_string(asc_context *ctx, asc_field *dst, const asc_field *src)
{
    if (dst == src) {
        return;
    }
    for (size_t pe = 0; pe < ctx->num_pes; ++pe) {
        if (ctx->responders[pe]) {
            store_string(&dst->strings[pe], string_view(src->strings[pe]));
        }
    }
}

void asc_broadcast_string(asc_context *ctx, asc_field *dst, asc_string_view value)
{
    if (!asc_any_responders(ctx)) {
        return;
    }
    /* The supplied view may borrow storage from the destination field. */
    struct asc_string snapshot = copy_string(value);
    for (size_t pe = 0; pe < ctx->num_pes; ++pe) {
        if (ctx->responders[pe]) {
            store_string(&dst->strings[pe], string_view(snapshot));
        }
    }
    free(snapshot.data);
}

static int order_strings(asc_string_view lhs, asc_string_view rhs)
{
    size_t common = lhs.length < rhs.length ? lhs.length : rhs.length;
    int order = common == 0 ? 0 : memcmp(lhs.data, rhs.data, common);
    return order != 0 ? order : (lhs.length > rhs.length) - (lhs.length < rhs.length);
}

void asc_compare_string(asc_context *ctx, const asc_field *lhs, const asc_field *rhs,
                        asc_relation relation)
{
    for (size_t pe = 0; pe < ctx->num_pes; ++pe) {
        if (ctx->responders[pe]) {
            int order = order_strings(string_view(lhs->strings[pe]), string_view(rhs->strings[pe]));
            ctx->responders[pe] = compare_i64(order, 0, relation);
        }
    }
}

struct string_reduction_entry {
    asc_string_view value;
    int64_t index;
};

static int order_string_entries(const void *left, const void *right)
{
    const struct string_reduction_entry *lhs = left;
    const struct string_reduction_entry *rhs = right;
    return order_strings(lhs->value, rhs->value);
}

static struct string_reduction_entry reduce_strings(const asc_context *ctx, const asc_field *field,
                                                     asc_reduction reduction, int64_t position)
{
    size_t count = (size_t)asc_count_responders(ctx);
    if (count == 0) {
        runtime_error("empty responder set in reduction");
    }
    if (reduction == ASC_NTH && (position < 1 || (uint64_t)position > count)) {
        runtime_error("reduction position out of range");
    }
    if (count > SIZE_MAX / sizeof(struct string_reduction_entry)) {
        runtime_error("unable to allocate reduction workspace");
    }
    struct string_reduction_entry *entries = malloc(count * sizeof(*entries));
    if (entries == NULL) {
        runtime_error("unable to allocate reduction workspace");
    }

    size_t used = 0;
    for (size_t pe = 0; pe < ctx->num_pes; ++pe) {
        if (ctx->responders[pe]) {
            asc_string_view value = string_view(field->strings[pe]);
            for (size_t byte = 0; byte < value.length; ++byte) {
                if ((unsigned char)value.data[byte] > 127) {
                    free(entries);
                    runtime_error("non-ASCII string in ordering reduction");
                }
            }
            entries[used++] = (struct string_reduction_entry){value, ctx->row_indices[pe]};
        }
    }
    qsort(entries, count, sizeof(*entries), order_string_entries);
    size_t selected = 0;
    if (reduction == ASC_MAXIMUM) {
        selected = count - 1;
    } else if (reduction == ASC_NTH) {
        selected = (size_t)position - 1;
    }
    struct string_reduction_entry result = entries[selected];
    free(entries);
    return result;
}

asc_string_view asc_reduce_string(const asc_context *ctx, const asc_field *field,
                                   asc_reduction reduction, int64_t position)
{
    return reduce_strings(ctx, field, reduction, position).value;
}

int64_t asc_reduce_index_string(const asc_context *ctx, const asc_field *field,
                                asc_reduction reduction, int64_t position)
{
    return reduce_strings(ctx, field, reduction, position).index;
}
