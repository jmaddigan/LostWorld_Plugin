#ifndef SOFTEN_H
#define SOFTEN_H

#include <cstddef>
#include <cstdint>

#include "SoftenParams.h"
#include "Utils.h"

class Soften {

    public:

    Soften();

    MODULE_ERROR soften_Set(uint16_t ParamID, size_t data_length, void* data);
    MODULE_ERROR soften_Get(uint16_t ParamID, size_t data_length, void* data);
    MODULE_ERROR soften_Process(float *pIn, float *pOut, size_t nspc);

    private:

    MODULE_ERROR soften_do_set(uint16_t ParamID, size_t data_length, void* data);
    MODULE_ERROR set_enable(size_t data_length, void* data);

    MODULE_ERROR soften_do_get(uint16_t ParamID, size_t data_length, void* data);
    MODULE_ERROR get_enable(size_t data_length, void* data);

    bool enabled;
};

#endif //SOFTEN_H
