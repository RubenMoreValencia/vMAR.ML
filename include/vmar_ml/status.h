#ifndef VMAR_ML_STATUS_H
#define VMAR_ML_STATUS_H

#ifdef __cplusplus
extern "C" {
#endif

/* Independently versioned vMAR.ML status domain. No vMAR dependency. */
typedef enum vmar_ml_status {
    VMAR_ML_OK = 0,
    VMAR_ML_ERR_ARGUMENT = 1,
    VMAR_ML_ERR_DIMENSION = 2,
    VMAR_ML_ERR_NUMERIC = 3,
    VMAR_ML_ERR_ORDER = 4,
    VMAR_ML_ERR_CAPACITY = 5,
    VMAR_ML_ERR_SEALED = 6,
    VMAR_ML_ERR_ALLOC = 7,
    VMAR_ML_ERR_STATE = 8,
    VMAR_ML_ERR_ABI = 9,
    VMAR_ML_ERR_DUPLICATE = 10,
    VMAR_ML_ERR_NOT_FOUND = 11
} vmar_ml_status;

const char *vmar_ml_status_string(vmar_ml_status status);

#ifdef __cplusplus
}
#endif
#endif
