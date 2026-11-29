#include "vmar_ml/status.h"

const char *vmar_ml_status_string(vmar_ml_status status) {
    switch (status) {
        case VMAR_ML_OK: return "ok";
        case VMAR_ML_ERR_ARGUMENT: return "invalid argument";
        case VMAR_ML_ERR_DIMENSION: return "invalid dimension";
        case VMAR_ML_ERR_NUMERIC: return "numeric error";
        case VMAR_ML_ERR_ORDER: return "invalid event order or clock";
        case VMAR_ML_ERR_CAPACITY: return "capacity exceeded";
        case VMAR_ML_ERR_SEALED: return "trace is sealed";
        case VMAR_ML_ERR_ALLOC: return "allocation failure";
        case VMAR_ML_ERR_STATE: return "invalid trace state";
        case VMAR_ML_ERR_ABI: return "incompatible API or structure";
        case VMAR_ML_ERR_DUPLICATE: return "duplicate variable identity";
        case VMAR_ML_ERR_NOT_FOUND: return "variable not found";
        default: return "unknown status";
    }
}
