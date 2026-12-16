#ifndef GRIT_H
#define GRIT_H

#include <cstddef>
#include <cstdint>

#include "GritParams.h"
#include "Utils.h"

class Grit {

    public:

    Grit();

    MODULE_ERROR grit_Set(uint16_t ParamID, size_t data_length, void* data);
    MODULE_ERROR grit_Get(uint16_t ParamID, size_t data_length, void* data);
    MODULE_ERROR grit_Process(float *pIn, float *pOut, size_t nspc);

    private:

    MODULE_ERROR grit_do_set(uint16_t ParamID, size_t data_length, void* data);
    MODULE_ERROR set_enable(size_t data_length, void* data);

    MODULE_ERROR grit_do_get(uint16_t ParamID, size_t data_length, void* data);
    MODULE_ERROR get_enable(size_t data_length, void* data);

    bool enabled;
};

#endif //GRIT_H
