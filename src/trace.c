#include "vmar_ml/trace.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

struct vmar_ml_trace {
    size_t dimension, state_capacity, attempt_capacity;
    size_t state_count, attempt_count;
    vmar_ml_theta_capture capture;
    size_t stride;
    int pending_acceptance, sealed;
    vmar_ml_state_view *states;
    vmar_ml_attempt_summary *attempts;
    char *run_id, *variable_id, *dataset_id;
    char *source_engine, *source_revision, *loss_definition;
};

static char *copy_name(const char *s) {
    if (!s || !*s) return NULL;
    size_t n = strlen(s);
    if (n > 1024 || n == SIZE_MAX) return NULL;
    char *result = malloc(n + 1);
    if (result) memcpy(result, s, n + 1);
    return result;
}

static int can_allocate(size_t n, size_t item_size) {
    return item_size && n <= SIZE_MAX/item_size;
}

vmar_ml_status vmar_ml_trace_create(const vmar_ml_trace_config *c,
                                    vmar_ml_trace **out) {
    if (!c || !out) return VMAR_ML_ERR_ARGUMENT;
    if (c->struct_size != sizeof(*c) || c->api_version != VMAR_ML_API_VERSION)
        return VMAR_ML_ERR_ABI;
    if (!c->parameter_count || !c->state_capacity ||
        c->theta_capture < VMAR_ML_THETA_NONE ||
        c->theta_capture > VMAR_ML_THETA_STRIDED ||
        (c->theta_capture == VMAR_ML_THETA_STRIDED && c->theta_stride < 2) ||
        (c->theta_capture != VMAR_ML_THETA_STRIDED && c->theta_stride != 0))
        return VMAR_ML_ERR_ARGUMENT;
    if (!can_allocate(c->state_capacity, sizeof(vmar_ml_state_view)) ||
        !can_allocate(c->attempt_capacity, sizeof(vmar_ml_attempt_summary)) ||
        !can_allocate(c->parameter_count, sizeof(double)))
        return VMAR_ML_ERR_DIMENSION;
    if (!c->run_id || !*c->run_id || !c->variable_id || !*c->variable_id ||
        !c->dataset_id || !*c->dataset_id || !c->source_engine ||
        !*c->source_engine || !c->source_revision || !*c->source_revision ||
        !c->loss_definition || !*c->loss_definition) return VMAR_ML_ERR_ARGUMENT;

    vmar_ml_trace *t = calloc(1, sizeof(*t));
    if (!t) return VMAR_ML_ERR_ALLOC;
    t->dimension = c->parameter_count;
    t->state_capacity = c->state_capacity;
    t->attempt_capacity = c->attempt_capacity;
    t->capture = c->theta_capture;
    t->stride = c->theta_stride;
    t->states = calloc(c->state_capacity, sizeof(*t->states));
    if (c->attempt_capacity)
        t->attempts = calloc(c->attempt_capacity, sizeof(*t->attempts));
    t->run_id = copy_name(c->run_id);
    t->variable_id = copy_name(c->variable_id);
    t->dataset_id = copy_name(c->dataset_id);
    t->source_engine = copy_name(c->source_engine);
    t->source_revision = copy_name(c->source_revision);
    t->loss_definition = copy_name(c->loss_definition);
    if (!t->states || (c->attempt_capacity && !t->attempts) ||
        !t->run_id || !t->variable_id || !t->dataset_id ||
        !t->source_engine || !t->source_revision || !t->loss_definition) {
        vmar_ml_trace_free(t);
        return VMAR_ML_ERR_ALLOC;
    }
    *out = t;
    return VMAR_ML_OK;
}

void vmar_ml_trace_free(vmar_ml_trace *t) {
    if (!t) return;
    if (t->states) {
        for (size_t i = 0; i < t->state_count; ++i)
            free((void *)t->states[i].theta);
    }
    free(t->states);
    free(t->attempts);
    free(t->run_id);
    free(t->variable_id);
    free(t->dataset_id);
    free(t->source_engine);
    free(t->source_revision);
    free(t->loss_definition);
    free(t);
}

vmar_ml_status vmar_ml_trace_clone(const vmar_ml_trace *source,
                                   vmar_ml_trace **out) {
    if (!source || !out) return VMAR_ML_ERR_ARGUMENT;
    if (!source->sealed) return VMAR_ML_ERR_STATE;
    vmar_ml_trace_config c = {
        .struct_size = sizeof(c), .api_version = VMAR_ML_API_VERSION,
        .parameter_count = source->dimension,
        .state_capacity = source->state_count,
        .attempt_capacity = source->attempt_count,
        .theta_capture = source->capture,
        .theta_stride = source->stride,
        .run_id = source->run_id, .variable_id = source->variable_id,
        .dataset_id = source->dataset_id,
        .source_engine = source->source_engine,
        .source_revision = source->source_revision,
        .loss_definition = source->loss_definition
    };
    vmar_ml_trace *copy = NULL;
    vmar_ml_status s = vmar_ml_trace_create(&c, &copy);
    if (s != VMAR_ML_OK) return s;

    /* Replay the event order: a rejected proposal leaves k unchanged,
     * an accepted proposal must precede the next confirmed state.
     * This preserves every proposal without merging it into a state.
     */
    s = vmar_ml_trace_append_state(copy, &source->states[0]);
    if (s != VMAR_ML_OK) goto fail;
    size_t next_state = 1;
    for (size_t i = 0; i < source->attempt_count; ++i) {
        const vmar_ml_attempt_summary *a = &source->attempts[i];
        s = vmar_ml_trace_append_attempt(copy, a);
        if (s != VMAR_ML_OK) goto fail;
        if (a->accepted) {
            if (next_state >= source->state_count) {
                s = VMAR_ML_ERR_STATE;
                goto fail;
            }
            s = vmar_ml_trace_append_state(copy, &source->states[next_state++]);
            if (s != VMAR_ML_OK) goto fail;
        }
    }
    if (next_state != source->state_count) {
        s = VMAR_ML_ERR_STATE;
        goto fail;
    }
    s = vmar_ml_trace_seal(copy);
    if (s != VMAR_ML_OK) goto fail;
    *out = copy;
    return VMAR_ML_OK;
fail:
    vmar_ml_trace_free(copy);
    return s;
}

static vmar_ml_status validate_state_values(const vmar_ml_trace *t,
                                             const vmar_ml_state_input *s,
                                             int store_theta) {
    if (s->present & ~VMAR_ML_ALL_CHANNELS) return VMAR_ML_ERR_ARGUMENT;
    if ((s->present & VMAR_ML_HAS_LOSS) && !isfinite(s->loss))
        return VMAR_ML_ERR_NUMERIC;
    if ((s->present & VMAR_ML_HAS_GRAD_NORM) &&
        (!isfinite(s->gradient_norm) || s->gradient_norm < 0))
        return VMAR_ML_ERR_NUMERIC;
    if ((s->present & VMAR_ML_HAS_ETA) &&
        (!isfinite(s->eta) || s->eta <= 0)) return VMAR_ML_ERR_NUMERIC;
    if ((s->present & VMAR_ML_HAS_INTEGRATOR_STEP) &&
        (!isfinite(s->integrator_step) ||
         (s->k == 0 ? s->integrator_step != 0 : s->integrator_step <= 0)))
        return VMAR_ML_ERR_NUMERIC;
    if ((s->present & VMAR_ML_HAS_MEMORY_NORM) &&
        (!isfinite(s->memory_norm) || s->memory_norm < 0))
        return VMAR_ML_ERR_NUMERIC;
    if ((s->present & VMAR_ML_HAS_LEARNING_TIME) &&
        !isfinite(s->learning_time)) return VMAR_ML_ERR_NUMERIC;
    if ((s->present & VMAR_ML_HAS_OBSERVED_TIME) &&
        !isfinite(s->observed_time)) return VMAR_ML_ERR_NUMERIC;
    if (s->present & VMAR_ML_HAS_THETA) {
        if (!s->theta || s->theta_length != t->dimension)
            return VMAR_ML_ERR_DIMENSION;
        if (store_theta) {
            for (size_t i = 0; i < t->dimension; ++i)
                if (!isfinite(s->theta[i])) return VMAR_ML_ERR_NUMERIC;
        }
    } else if (store_theta) return VMAR_ML_ERR_STATE;
    return VMAR_ML_OK;
}

vmar_ml_status vmar_ml_trace_append_state(vmar_ml_trace *t,
                                          const vmar_ml_state_input *s) {
    if (!t || !s) return VMAR_ML_ERR_ARGUMENT;
    if (s->struct_size != sizeof(*s)) return VMAR_ML_ERR_ABI;
    if (t->sealed) return VMAR_ML_ERR_SEALED;
    if (t->state_count >= t->state_capacity) return VMAR_ML_ERR_CAPACITY;
    if (t->state_count == 0) {
        if (s->k != 0 || t->pending_acceptance) return VMAR_ML_ERR_ORDER;
    } else {
        const vmar_ml_state_view *last = &t->states[t->state_count-1];
        if (!t->pending_acceptance || last->k == SIZE_MAX ||
            s->k != last->k + 1) return VMAR_ML_ERR_ORDER;
        if ((last->present & VMAR_ML_HAS_LEARNING_TIME) &&
            (s->present & VMAR_ML_HAS_LEARNING_TIME)) {
            if (!isfinite(s->learning_time) ||
                s->learning_time <= last->learning_time)
                return VMAR_ML_ERR_ORDER;
            if (s->present & VMAR_ML_HAS_INTEGRATOR_STEP) {
                double elapsed = s->learning_time - last->learning_time;
                double tolerance = 64.0 * 2.2204460492503131e-16 *
                                   fmax(1.0, fmax(fabs(elapsed),
                                                  fabs(s->integrator_step)));
                if (fabs(elapsed-s->integrator_step) > tolerance)
                    return VMAR_ML_ERR_ORDER;
            }
        }
    }

    int store_theta = t->capture == VMAR_ML_THETA_FULL ||
         (t->capture == VMAR_ML_THETA_STRIDED && s->k % t->stride == 0);
    vmar_ml_status status = validate_state_values(t, s, store_theta);
    if (status != VMAR_ML_OK) return status;

    double *theta_copy = NULL;
    if (store_theta) {
        theta_copy = malloc(t->dimension * sizeof(double));
        if (!theta_copy) return VMAR_ML_ERR_ALLOC;
        memcpy(theta_copy, s->theta, t->dimension * sizeof(double));
    }
    vmar_ml_state_view record = *s;
    record.struct_size = sizeof(record);
    record.theta = theta_copy;
    record.theta_length = store_theta ? t->dimension : 0;
    if (!store_theta) record.present &= ~VMAR_ML_HAS_THETA;
    t->states[t->state_count++] = record;
    t->pending_acceptance = 0;
    return VMAR_ML_OK;
}

vmar_ml_status vmar_ml_trace_append_attempt(vmar_ml_trace *t,
                                            const vmar_ml_attempt_summary *a) {
    if (!t || !a) return VMAR_ML_ERR_ARGUMENT;
    if (a->struct_size != sizeof(*a)) return VMAR_ML_ERR_ABI;
    if (t->sealed) return VMAR_ML_ERR_SEALED;
    if (!t->state_count || t->pending_acceptance) return VMAR_ML_ERR_STATE;
    if (t->attempt_count >= t->attempt_capacity) return VMAR_ML_ERR_CAPACITY;
    if (t->attempt_count == SIZE_MAX ||
        a->proposal_id != t->attempt_count + 1 ||
        a->base_k != t->states[t->state_count-1].k)
        return VMAR_ML_ERR_ORDER;
    if (a->accepted != 0 && a->accepted != 1) return VMAR_ML_ERR_ARGUMENT;
    if (a->attempts == 0 || a->rejected > a->attempts ||
        a->rejected != a->attempts - (size_t)a->accepted)
        return VMAR_ML_ERR_ARGUMENT;
    /* Do not commit an accepted proposal that can never be followed by its
     * confirmed state. This protects the sealable state machine. */
    if (a->accepted && (t->state_count >= t->state_capacity ||
                        t->states[t->state_count-1].k == SIZE_MAX))
        return VMAR_ML_ERR_CAPACITY;
    if (!isfinite(a->requested_step) || a->requested_step <= 0 ||
        !isfinite(a->effective_step) || a->effective_step <= 0)
        return VMAR_ML_ERR_NUMERIC;
    t->attempts[t->attempt_count++] = *a;
    t->pending_acceptance = a->accepted;
    return VMAR_ML_OK;
}

vmar_ml_status vmar_ml_trace_seal(vmar_ml_trace *t) {
    if (!t) return VMAR_ML_ERR_ARGUMENT;
    if (t->sealed) return VMAR_ML_ERR_SEALED;
    if (!t->state_count || t->pending_acceptance) return VMAR_ML_ERR_STATE;
    t->sealed = 1;
    return VMAR_ML_OK;
}

size_t vmar_ml_trace_state_count(const vmar_ml_trace *t) {
    return t ? t->state_count : 0;
}
size_t vmar_ml_trace_attempt_count(const vmar_ml_trace *t) {
    return t ? t->attempt_count : 0;
}
size_t vmar_ml_trace_parameter_count(const vmar_ml_trace *t) {
    return t ? t->dimension : 0;
}
int vmar_ml_trace_is_sealed(const vmar_ml_trace *t) {
    return t ? t->sealed : 0;
}

vmar_ml_status vmar_ml_trace_get_state(const vmar_ml_trace *t, size_t index,
                                       vmar_ml_state_view *out) {
    if (!t || !out) return VMAR_ML_ERR_ARGUMENT;
    if (out->struct_size != sizeof(*out)) return VMAR_ML_ERR_ABI;
    if (index >= t->state_count) return VMAR_ML_ERR_DIMENSION;
    *out = t->states[index];
    return VMAR_ML_OK;
}

vmar_ml_status vmar_ml_trace_get_attempt(const vmar_ml_trace *t, size_t index,
                                         vmar_ml_attempt_summary *out) {
    if (!t || !out) return VMAR_ML_ERR_ARGUMENT;
    if (out->struct_size != sizeof(*out)) return VMAR_ML_ERR_ABI;
    if (index >= t->attempt_count) return VMAR_ML_ERR_DIMENSION;
    *out = t->attempts[index];
    return VMAR_ML_OK;
}

const char *vmar_ml_trace_metadata(const vmar_ml_trace *t, const char *key) {
    if (!t || !key) return NULL;
    if (!strcmp(key, "run_id")) return t->run_id;
    if (!strcmp(key, "variable_id")) return t->variable_id;
    if (!strcmp(key, "dataset_id")) return t->dataset_id;
    if (!strcmp(key, "source_engine")) return t->source_engine;
    if (!strcmp(key, "source_revision")) return t->source_revision;
    if (!strcmp(key, "loss_definition")) return t->loss_definition;
    return NULL;
}
