/* F4.1 shared/FFI contract smoke with opaque handles and copied strings.
 * It is a native C program, not a Python or R binding.
 */
#include "vmar_ml/ffi.h"
#include "vmar_ml/version.h"

#include <stdio.h>

int main(void) {
    if (vmar_ml_ffi_abi_version() != VMAR_ML_FFI_ABI_VERSION ||
        vmar_ml_ffi_kernel_api_version() != VMAR_ML_API_VERSION ||
        vmar_ml_ffi_record_size(VMAR_ML_FFI_REC_TRACE_CONFIG) !=
            sizeof(vmar_ml_ffi_trace_config)) return 1;

    vmar_ml_ffi_trace_config cfg = {
        .struct_size = sizeof(cfg), .api_version = VMAR_ML_API_VERSION,
        .parameter_count = 1, .state_capacity = 1,
        .run_id = "ffi-demo", .variable_id = "y",
        .dataset_id = "demo", .source_engine = "example",
        .source_revision = "F4.1", .loss_definition = "mse"
    };
    uint64_t handle = 0;
    if (vmar_ml_ffi_trace_create(&cfg, &handle) != 0) return 1;
    vmar_ml_ffi_state first = {
        .struct_size = sizeof(first), .present = 1, .loss = 0.0
    };
    int32_t status = vmar_ml_ffi_trace_append_state(handle, &first, NULL);
    if (status == 0) status = vmar_ml_ffi_trace_seal(handle);

    char run_id[32] = {0};
    uint64_t required = 0, states = 0, attempts = 0, parameters = 0;
    if (status == 0)
        status = vmar_ml_ffi_trace_copy_metadata(handle, "run_id", run_id,
                                                sizeof(run_id), &required);
    if (status == 0)
        status = vmar_ml_ffi_trace_counts(handle, &states, &attempts,
                                         &parameters);
    if (status == 0)
        printf("ffi_abi=%u.%u features=%llu run=%s states=%llu\n",
               VMAR_ML_FFI_ABI_MAJOR, VMAR_ML_FFI_ABI_MINOR,
               (unsigned long long)vmar_ml_ffi_features(), run_id,
               (unsigned long long)states);
    int32_t release_status = vmar_ml_ffi_trace_release(handle);
    return status == 0 && release_status == 0 ? 0 : 1;
}
