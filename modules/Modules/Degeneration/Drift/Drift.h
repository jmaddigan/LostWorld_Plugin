#ifndef DRIFT_H
#define DRIFT_H

#include <cstddef>
#include <cstdint>

#include "DriftParams.h"
#include "Utils.h"

class Drift {

    public:

    Drift();

    MODULE_ERROR drift_Set(uint16_t ParamID, size_t data_length, void* data);
    MODULE_ERROR drift_Get(uint16_t ParamID, size_t data_length, void* data);
    MODULE_ERROR drift_Process(float *pIn, float *pOut, size_t nspc);

    private:

    MODULE_ERROR drift_do_set(uint16_t ParamID, size_t data_length, void* data);
    MODULE_ERROR set_enable(size_t data_length, void* data);

    MODULE_ERROR drift_do_get(uint16_t ParamID, size_t data_length, void* data);
    MODULE_ERROR get_enable(size_t data_length, void* data);

    bool enabled;
};

#endif //DRIFT_H
