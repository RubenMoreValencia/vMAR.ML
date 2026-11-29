#ifndef VMAR_ML_BASE_H
#define VMAR_ML_BASE_H

#include <stddef.h>
#include <stdint.h>
#include "vmar_ml/trace.h"

#ifdef __cplusplus
extern "C" {
#endif

/* M04 is an observational registry, NOT a policy evaluator or controller.
 * Variable identities and source/clock/units are independent across entries.
 * There is no implicit synchronization, truncation, interpolation or ranking.
 */
typedef struct vmar_ml_base vmar_ml_base;

typedef struct vmar_ml_base_config {
    size_t struct_size;
    size_t variable_capacity;
    const char *system_id;
    const char *description; /* nullable; copied */
} vmar_ml_base_config;

/* The source trace must be sealed; it is borrowed during this call only.
 * All string fields are copied. diagnostic_reference may be NULL, meaning
 * no M03 diagnostic artifact is recorded, never an inferred diagnostic.
 */
typedef struct vmar_ml_base_variable_input {
    size_t struct_size;
    const vmar_ml_trace *trace;
    const char *observed_base_id; /* BO identity */
    const char *observed_source_id;
    const char *observed_units;
    const char *observed_clock_id;
    const char *learning_clock_id;
    const char *diagnostic_reference; /* nullable; external immutable ID */
} vmar_ml_base_variable_input;

/* Borrowed read-only view; strings and deep-cloned trace remain owned by
 * the base, valid through base_free (even across other successful adds).
 * present_any/present_all apply to CONFIRMED states only; they distinguish
 * missing channels from numeric zero and preserve heterogeneous layouts.
 */
typedef struct vmar_ml_base_variable_view {
    size_t struct_size;
    const char *variable_id;
    const char *observed_base_id;
    const char *observed_source_id;
    const char *observed_units;
    const char *observed_clock_id;
    const char *learning_clock_id;
    const char *diagnostic_reference;
    const vmar_ml_trace *trace;
    size_t parameter_count;
    size_t state_count;
    size_t attempt_count;
    uint64_t present_any;
    uint64_t present_all;
} vmar_ml_base_variable_view;

vmar_ml_status vmar_ml_base_create(const vmar_ml_base_config *config,
                                   vmar_ml_base **out_base);
void vmar_ml_base_free(vmar_ml_base *base);

/* Duplicate variable names are rejected, preserving provenance. Every add
 * is atomic; failure does not alter base state or the caller's trace.
 */
vmar_ml_status vmar_ml_base_add(vmar_ml_base *base,
                                const vmar_ml_base_variable_input *variable);
vmar_ml_status vmar_ml_base_seal(vmar_ml_base *base);
size_t vmar_ml_base_count(const vmar_ml_base *base);
int vmar_ml_base_is_sealed(const vmar_ml_base *base);
const char *vmar_ml_base_system_id(const vmar_ml_base *base);
const char *vmar_ml_base_description(const vmar_ml_base *base);
vmar_ml_status vmar_ml_base_get(const vmar_ml_base *base, size_t index,
                                vmar_ml_base_variable_view *out);
vmar_ml_status vmar_ml_base_find(const vmar_ml_base *base,
                                 const char *variable_id, size_t *out_index);

#ifdef __cplusplus
}
#endif
#endif
