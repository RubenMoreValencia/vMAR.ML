#include "m04_fixture.h"

#include "vmar_ml/metrics.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { if (!(condition)) { \
    fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #condition); \
    return 1; \
} } while (0)

static int test_clone_provenance_and_attempt_order(void) {
    vmar_ml_trace *t = m04_make_trace(0);
    CHECK(t != NULL);
    CHECK(vmar_ml_trace_state_count(t) == 3);
    CHECK(vmar_ml_trace_attempt_count(t) == 3);
    vmar_ml_trace *copy = NULL;
    CHECK(vmar_ml_trace_clone(t, &copy) == VMAR_ML_OK);
    CHECK(copy != t);
    CHECK(vmar_ml_trace_is_sealed(copy));
    CHECK(vmar_ml_trace_state_count(copy) == 3);
    CHECK(vmar_ml_trace_attempt_count(copy) == 3);
    CHECK(!strcmp(vmar_ml_trace_metadata(copy, "variable_id"), "temperatura"));
    CHECK(vmar_ml_trace_metadata(copy, "run_id") !=
          vmar_ml_trace_metadata(t, "run_id"));
    vmar_ml_state_view original = { .struct_size = sizeof(original) };
    vmar_ml_state_view cloned = { .struct_size = sizeof(cloned) };
    CHECK(vmar_ml_trace_get_state(t, 1, &original) == VMAR_ML_OK);
    CHECK(vmar_ml_trace_get_state(copy, 1, &cloned) == VMAR_ML_OK);
    CHECK(original.theta != cloned.theta);
    CHECK(fabs(original.theta[0]-cloned.theta[0]) < 1e-14);
    vmar_ml_attempt_summary a = { .struct_size = sizeof(a) };
    CHECK(vmar_ml_trace_get_attempt(copy, 0, &a) == VMAR_ML_OK);
    CHECK(!a.accepted && a.rejected == 1 && a.base_k == 0);
    CHECK(vmar_ml_trace_get_attempt(copy, 1, &a) == VMAR_ML_OK);
    CHECK(a.accepted && a.proposal_id == 2 && a.base_k == 0);
    CHECK(vmar_ml_trace_get_attempt(copy, 2, &a) == VMAR_ML_OK);
    CHECK(a.accepted && a.proposal_id == 3 && a.base_k == 1);

    vmar_ml_trace_free(t);
    vmar_ml_metrics m = { .struct_size = sizeof(m) };
    CHECK(vmar_ml_metrics_compute(copy, 2, .1, &m) == VMAR_ML_OK);
    CHECK(m.available & VMAR_ML_METRIC_THETA_DISPLACEMENT);
    CHECK(fabs(m.theta_displacement-.1) < 1e-12);
    vmar_ml_trace_free(copy);

    t = m04_make_trace(1);
    CHECK(t != NULL);
    CHECK(vmar_ml_trace_clone(t, &copy) == VMAR_ML_OK);
    CHECK(vmar_ml_trace_get_state(copy, 0, &cloned) == VMAR_ML_OK);
    CHECK(cloned.present & VMAR_ML_HAS_THETA);
    CHECK(cloned.theta_length == 2);
    CHECK(vmar_ml_trace_get_state(copy, 1, &cloned) == VMAR_ML_OK);
    CHECK(!(cloned.present & VMAR_ML_HAS_THETA));
    CHECK(!(cloned.present & VMAR_ML_HAS_GRAD_NORM));
    CHECK(cloned.theta == NULL && cloned.theta_length == 0);
    CHECK(vmar_ml_metrics_compute(copy, 1, .1, &m) == VMAR_ML_OK);
    CHECK(!(m.available & VMAR_ML_METRIC_THETA_DISPLACEMENT));
    vmar_ml_trace_free(t);
    vmar_ml_trace_free(copy);
    return 0;
}

static int test_heterogeneous_base_and_atomicity(void) {
    vmar_ml_base_config cfg = {
        .struct_size = sizeof(cfg), .variable_capacity = 2,
        .system_id = "sistema_piura", .description = "BO/BA heterogeneos"
    };
    vmar_ml_base *b = NULL;
    CHECK(vmar_ml_base_create(&cfg, &b) == VMAR_ML_OK);
    CHECK(!vmar_ml_base_is_sealed(b));
    CHECK(vmar_ml_base_count(b) == 0);
    CHECK(!strcmp(vmar_ml_base_system_id(b), "sistema_piura"));
    vmar_ml_trace *a = m04_make_trace(0);
    vmar_ml_trace *z = m04_make_trace(1);
    CHECK(a != NULL && z != NULL);

    char mutable_unit[] = "C";
    vmar_ml_base_variable_input in = m04_entry(a, 0);
    in.observed_units = mutable_unit;
    CHECK(vmar_ml_base_add(b, &in) == VMAR_ML_OK);
    mutable_unit[0] = 'K';
    CHECK(vmar_ml_base_count(b) == 1);
    CHECK(vmar_ml_base_add(b, &in) == VMAR_ML_ERR_DUPLICATE);
    CHECK(vmar_ml_base_count(b) == 1);

    in = m04_entry(z, 1);
    CHECK(vmar_ml_base_add(b, &in) == VMAR_ML_OK);
    CHECK(vmar_ml_base_count(b) == 2);
    CHECK(vmar_ml_base_add(b, &in) == VMAR_ML_ERR_DUPLICATE);
    vmar_ml_trace_free(a);
    vmar_ml_trace_free(z);

    vmar_ml_base_variable_view first = { .struct_size = sizeof(first) };
    vmar_ml_base_variable_view second = { .struct_size = sizeof(second) };
    CHECK(vmar_ml_base_get(b, 0, &first) == VMAR_ML_OK);
    CHECK(vmar_ml_base_get(b, 1, &second) == VMAR_ML_OK);
    CHECK(!strcmp(first.variable_id, "temperatura"));
    CHECK(!strcmp(first.observed_units, "C"));
    CHECK(!strcmp(first.observed_base_id, "BO_PIURA"));
    CHECK(!strcmp(first.observed_clock_id, "segundos"));
    CHECK(!strcmp(first.learning_clock_id, "k_iter"));
    CHECK(!strcmp(first.diagnostic_reference,
                  "M03:legacy_r_0_1_0:run-temp"));
    CHECK(first.parameter_count == 1 && first.state_count == 3);
    CHECK(first.attempt_count == 3);
    CHECK((first.present_any & VMAR_ML_HAS_THETA) != 0);
    CHECK((first.present_all & VMAR_ML_HAS_THETA) != 0);
    CHECK((first.present_all & VMAR_ML_HAS_OBSERVED_TIME) != 0);
    CHECK(!strcmp(second.variable_id, "demanda"));
    CHECK(second.parameter_count == 2 && second.state_count == 2);
    CHECK(second.attempt_count == 1);
    CHECK(!strcmp(second.observed_units, "operaciones"));
    CHECK(!strcmp(second.observed_clock_id, "dias"));
    CHECK(!strcmp(second.learning_clock_id, "tiempo_optimizer"));
    CHECK(second.diagnostic_reference == NULL);
    CHECK(second.present_any & VMAR_ML_HAS_THETA);
    CHECK(!(second.present_all & VMAR_ML_HAS_THETA));
    CHECK(second.present_any & VMAR_ML_HAS_GRAD_NORM);
    CHECK(!(second.present_all & VMAR_ML_HAS_GRAD_NORM));
    CHECK(second.present_all & VMAR_ML_HAS_LOSS);
    CHECK(second.present_all & VMAR_ML_HAS_LEARNING_TIME);

    size_t index = 999;
    CHECK(vmar_ml_base_find(b, "demanda", &index) == VMAR_ML_OK);
    CHECK(index == 1);
    CHECK(vmar_ml_base_find(b, "desconocida", &index) == VMAR_ML_ERR_NOT_FOUND);
    CHECK(index == 1);
    first.parameter_count = 777;
    CHECK(vmar_ml_base_get(b, 3, &first) == VMAR_ML_ERR_DIMENSION);
    CHECK(first.parameter_count == 777);
    first.struct_size = 0;
    CHECK(vmar_ml_base_get(b, 0, &first) == VMAR_ML_ERR_ABI);
    CHECK(first.parameter_count == 777);

    CHECK(vmar_ml_base_seal(b) == VMAR_ML_OK);
    CHECK(vmar_ml_base_is_sealed(b));
    CHECK(vmar_ml_base_seal(b) == VMAR_ML_ERR_SEALED);
    CHECK(vmar_ml_base_add(b, &in) == VMAR_ML_ERR_SEALED);
    CHECK(vmar_ml_base_count(b) == 2);
    vmar_ml_base_free(b);
    return 0;
}

static int test_invalid_inputs_and_empty_base(void) {
    vmar_ml_base *b = NULL;
    vmar_ml_base_config cfg = {
        .struct_size = sizeof(cfg), .variable_capacity = 1,
        .system_id = "x"
    };
    CHECK(vmar_ml_base_create(NULL, &b) == VMAR_ML_ERR_ARGUMENT);
    cfg.struct_size = 0;
    CHECK(vmar_ml_base_create(&cfg, &b) == VMAR_ML_ERR_ABI);
    cfg.struct_size = sizeof(cfg);
    cfg.variable_capacity = 0;
    CHECK(vmar_ml_base_create(&cfg, &b) == VMAR_ML_ERR_DIMENSION);
    cfg.variable_capacity = 1;
    cfg.system_id = "";
    CHECK(vmar_ml_base_create(&cfg, &b) == VMAR_ML_ERR_ARGUMENT);
    cfg.system_id = "x";
    CHECK(vmar_ml_base_create(&cfg, &b) == VMAR_ML_OK);
    CHECK(vmar_ml_base_count(b) == 0);
    CHECK(vmar_ml_base_description(b) == NULL);
    CHECK(vmar_ml_base_seal(b) == VMAR_ML_OK);
    vmar_ml_base_free(b);

    cfg.system_id = "sistema_piura";
    CHECK(vmar_ml_base_create(&cfg, &b) == VMAR_ML_OK);
    vmar_ml_trace_config trace_cfg = {
        .struct_size = sizeof(trace_cfg), .api_version = VMAR_ML_API_VERSION,
        .parameter_count = 1, .state_capacity = 1, .theta_capture = VMAR_ML_THETA_NONE,
        .run_id = "unsealed", .variable_id = "pendiente",
        .dataset_id = "BO_PIURA", .source_engine = "test",
        .source_revision = "F3.3", .loss_definition = "test"
    };
    vmar_ml_trace *unsealed = NULL;
    CHECK(vmar_ml_trace_create(&trace_cfg, &unsealed) == VMAR_ML_OK);
    vmar_ml_trace *cloned_sentinel = unsealed;
    CHECK(vmar_ml_trace_clone(unsealed, &cloned_sentinel) == VMAR_ML_ERR_STATE);
    CHECK(cloned_sentinel == unsealed);
    vmar_ml_base_variable_input pending = m04_entry(unsealed, 0);
    CHECK(vmar_ml_base_add(b, &pending) == VMAR_ML_ERR_STATE);
    CHECK(vmar_ml_base_count(b) == 0);
    vmar_ml_trace_free(unsealed);
    vmar_ml_trace *t = m04_make_trace(0);
    CHECK(t != NULL);
    vmar_ml_base_variable_input in = m04_entry(t, 0);
    in.observed_clock_id = NULL;
    CHECK(vmar_ml_base_add(b, &in) == VMAR_ML_ERR_ARGUMENT);
    CHECK(vmar_ml_base_count(b) == 0);
    in = m04_entry(t, 0);
    in.struct_size = 0;
    CHECK(vmar_ml_base_add(b, &in) == VMAR_ML_ERR_ABI);
    CHECK(vmar_ml_base_count(b) == 0);
    in = m04_entry(t, 0);
    CHECK(vmar_ml_base_add(b, &in) == VMAR_ML_OK);
    vmar_ml_trace *other = m04_make_trace(1);
    CHECK(other != NULL);
    vmar_ml_base_variable_input another = m04_entry(other, 1);
    CHECK(vmar_ml_base_add(b, &another) == VMAR_ML_ERR_CAPACITY);
    CHECK(vmar_ml_base_count(b) == 1);
    vmar_ml_trace_free(other);
    vmar_ml_trace_free(t);
    vmar_ml_base_free(b);
    return 0;
}

int main(void) {
    if (test_clone_provenance_and_attempt_order()) return 1;
    if (test_heterogeneous_base_and_atomicity()) return 1;
    if (test_invalid_inputs_and_empty_base()) return 1;
    puts("test_base PASS");
    return 0;
}
