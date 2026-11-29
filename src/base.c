#include "vmar_ml/base.h"

#include <stdlib.h>
#include <string.h>

typedef struct vmar_ml_base_entry {
    vmar_ml_trace *trace;
    char *observed_base_id, *observed_source_id, *observed_units;
    char *observed_clock_id, *learning_clock_id, *diagnostic_reference;
    size_t parameter_count, state_count, attempt_count;
    uint64_t present_any, present_all;
} vmar_ml_base_entry;

struct vmar_ml_base {
    char *system_id, *description;
    size_t capacity, count;
    int sealed;
    vmar_ml_base_entry *entries;
};

static int valid_name(const char *s) {
    return s && *s && strlen(s) <= 1024;
}

static char *copy_name(const char *s) {
    if (!s) return NULL;
    size_t n = strlen(s);
    char *p = malloc(n + 1);
    if (p) memcpy(p, s, n + 1);
    return p;
}

static void free_entry(vmar_ml_base_entry *e) {
    vmar_ml_trace_free(e->trace);
    free(e->observed_base_id);
    free(e->observed_source_id);
    free(e->observed_units);
    free(e->observed_clock_id);
    free(e->learning_clock_id);
    free(e->diagnostic_reference);
    *e = (vmar_ml_base_entry){0};
}

vmar_ml_status vmar_ml_base_create(const vmar_ml_base_config *c,
                                   vmar_ml_base **out) {
    if (!c || !out) return VMAR_ML_ERR_ARGUMENT;
    if (c->struct_size != sizeof(*c)) return VMAR_ML_ERR_ABI;
    if (!valid_name(c->system_id) ||
        (c->description && strlen(c->description) > 1024))
        return VMAR_ML_ERR_ARGUMENT;
    if (!c->variable_capacity ||
        c->variable_capacity > SIZE_MAX/sizeof(vmar_ml_base_entry))
        return VMAR_ML_ERR_DIMENSION;
    vmar_ml_base *b = calloc(1, sizeof(*b));
    if (!b) return VMAR_ML_ERR_ALLOC;
    b->capacity = c->variable_capacity;
    b->entries = calloc(b->capacity, sizeof(*b->entries));
    b->system_id = copy_name(c->system_id);
    if (c->description) b->description = copy_name(c->description);
    if (!b->entries || !b->system_id || (c->description && !b->description)) {
        vmar_ml_base_free(b);
        return VMAR_ML_ERR_ALLOC;
    }
    *out = b;
    return VMAR_ML_OK;
}

void vmar_ml_base_free(vmar_ml_base *b) {
    if (!b) return;
    for (size_t i = 0; i < b->count; ++i)
        free_entry(&b->entries[i]);
    free(b->entries);
    free(b->system_id);
    free(b->description);
    free(b);
}

vmar_ml_status vmar_ml_base_add(vmar_ml_base *b,
                                const vmar_ml_base_variable_input *v) {
    if (!b || !v) return VMAR_ML_ERR_ARGUMENT;
    if (v->struct_size != sizeof(*v)) return VMAR_ML_ERR_ABI;
    if (b->sealed) return VMAR_ML_ERR_SEALED;
    if (!v->trace || !vmar_ml_trace_is_sealed(v->trace))
        return VMAR_ML_ERR_STATE;
    if (!valid_name(v->observed_base_id) ||
        !valid_name(v->observed_source_id) ||
        !valid_name(v->observed_units) ||
        !valid_name(v->observed_clock_id) ||
        !valid_name(v->learning_clock_id) ||
        (v->diagnostic_reference && !valid_name(v->diagnostic_reference)))
        return VMAR_ML_ERR_ARGUMENT;
    const char *variable_id = vmar_ml_trace_metadata(v->trace, "variable_id");
    if (!valid_name(variable_id)) return VMAR_ML_ERR_STATE;
    for (size_t i = 0; i < b->count; ++i) {
        const char *existing = vmar_ml_trace_metadata(b->entries[i].trace,
                                                       "variable_id");
        if (strcmp(existing, variable_id) == 0)
            return VMAR_ML_ERR_DUPLICATE;
    }
    if (b->count >= b->capacity) return VMAR_ML_ERR_CAPACITY;

    vmar_ml_base_entry e = {0};
    vmar_ml_status s = vmar_ml_trace_clone(v->trace, &e.trace);
    if (s != VMAR_ML_OK) return s;
    e.observed_base_id = copy_name(v->observed_base_id);
    e.observed_source_id = copy_name(v->observed_source_id);
    e.observed_units = copy_name(v->observed_units);
    e.observed_clock_id = copy_name(v->observed_clock_id);
    e.learning_clock_id = copy_name(v->learning_clock_id);
    if (v->diagnostic_reference)
        e.diagnostic_reference = copy_name(v->diagnostic_reference);
    if (!e.observed_base_id || !e.observed_source_id || !e.observed_units ||
        !e.observed_clock_id || !e.learning_clock_id ||
        (v->diagnostic_reference && !e.diagnostic_reference)) {
        free_entry(&e);
        return VMAR_ML_ERR_ALLOC;
    }
    e.parameter_count = vmar_ml_trace_parameter_count(e.trace);
    e.state_count = vmar_ml_trace_state_count(e.trace);
    e.attempt_count = vmar_ml_trace_attempt_count(e.trace);
    e.present_all = VMAR_ML_ALL_CHANNELS;
    for (size_t i = 0; i < e.state_count; ++i) {
        vmar_ml_state_view state = { .struct_size = sizeof(state) };
        s = vmar_ml_trace_get_state(e.trace, i, &state);
        if (s != VMAR_ML_OK) {
            free_entry(&e);
            return s;
        }
        e.present_any |= state.present;
        e.present_all &= state.present;
    }
    b->entries[b->count++] = e;
    return VMAR_ML_OK;
}

vmar_ml_status vmar_ml_base_seal(vmar_ml_base *b) {
    if (!b) return VMAR_ML_ERR_ARGUMENT;
    if (b->sealed) return VMAR_ML_ERR_SEALED;
    b->sealed = 1;
    return VMAR_ML_OK;
}

size_t vmar_ml_base_count(const vmar_ml_base *b) {
    return b ? b->count : 0;
}
int vmar_ml_base_is_sealed(const vmar_ml_base *b) {
    return b ? b->sealed : 0;
}
const char *vmar_ml_base_system_id(const vmar_ml_base *b) {
    return b ? b->system_id : NULL;
}
const char *vmar_ml_base_description(const vmar_ml_base *b) {
    return b ? b->description : NULL;
}

vmar_ml_status vmar_ml_base_get(const vmar_ml_base *b, size_t index,
                                vmar_ml_base_variable_view *out) {
    if (!b || !out) return VMAR_ML_ERR_ARGUMENT;
    if (out->struct_size != sizeof(*out)) return VMAR_ML_ERR_ABI;
    if (index >= b->count) return VMAR_ML_ERR_DIMENSION;
    const vmar_ml_base_entry *e = &b->entries[index];
    *out = (vmar_ml_base_variable_view) {
        .struct_size = sizeof(*out),
        .variable_id = vmar_ml_trace_metadata(e->trace, "variable_id"),
        .observed_base_id = e->observed_base_id,
        .observed_source_id = e->observed_source_id,
        .observed_units = e->observed_units,
        .observed_clock_id = e->observed_clock_id,
        .learning_clock_id = e->learning_clock_id,
        .diagnostic_reference = e->diagnostic_reference,
        .trace = e->trace,
        .parameter_count = e->parameter_count,
        .state_count = e->state_count,
        .attempt_count = e->attempt_count,
        .present_any = e->present_any,
        .present_all = e->present_all
    };
    return VMAR_ML_OK;
}

vmar_ml_status vmar_ml_base_find(const vmar_ml_base *b,
                                 const char *variable_id, size_t *out) {
    if (!b || !valid_name(variable_id) || !out)
        return VMAR_ML_ERR_ARGUMENT;
    for (size_t i = 0; i < b->count; ++i) {
        if (!strcmp(variable_id,
                    vmar_ml_trace_metadata(b->entries[i].trace, "variable_id"))) {
            *out = i;
            return VMAR_ML_OK;
        }
    }
    return VMAR_ML_ERR_NOT_FOUND;
}
