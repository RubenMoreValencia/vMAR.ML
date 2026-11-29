#include "m04_fixture.h"

#include <stdio.h>

int main(void) {
    vmar_ml_trace *temp = m04_make_trace(0);
    vmar_ml_trace *demand = m04_make_trace(1);
    if (!temp || !demand) goto fail;
    vmar_ml_base_config c = {
        .struct_size = sizeof(c), .variable_capacity = 2,
        .system_id = "sistema_piura", .description = "BO/BA heterogeneos"
    };
    vmar_ml_base *base = NULL;
    if (vmar_ml_base_create(&c, &base) != VMAR_ML_OK) goto fail;
    vmar_ml_base_variable_input a = m04_entry(temp, 0);
    vmar_ml_base_variable_input b = m04_entry(demand, 1);
    if (vmar_ml_base_add(base, &a) != VMAR_ML_OK ||
        vmar_ml_base_add(base, &b) != VMAR_ML_OK ||
        vmar_ml_base_seal(base) != VMAR_ML_OK) {
        vmar_ml_base_free(base);
        goto fail;
    }
    vmar_ml_trace_free(temp);
    vmar_ml_trace_free(demand);

    puts("index,system_id,variable,p,states,attempts,observed_base,source,units,observed_clock,learning_clock,diagnostic,mask_any,mask_all");
    for (size_t i = 0; i < vmar_ml_base_count(base); ++i) {
        vmar_ml_base_variable_view v = { .struct_size = sizeof(v) };
        if (vmar_ml_base_get(base, i, &v) != VMAR_ML_OK) {
            vmar_ml_base_free(base);
            return 1;
        }
        printf("%zu,%s,%s,%zu,%zu,%zu,%s,%s,%s,%s,%s,%s,%llu,%llu\n",
               i, vmar_ml_base_system_id(base), v.variable_id,
               v.parameter_count, v.state_count, v.attempt_count,
               v.observed_base_id, v.observed_source_id, v.observed_units,
               v.observed_clock_id, v.learning_clock_id,
               v.diagnostic_reference ? v.diagnostic_reference : "NONE",
               (unsigned long long)v.present_any,
               (unsigned long long)v.present_all);
    }
    vmar_ml_base_free(base);
    return 0;
fail:
    vmar_ml_trace_free(temp);
    vmar_ml_trace_free(demand);
    return 1;
}
