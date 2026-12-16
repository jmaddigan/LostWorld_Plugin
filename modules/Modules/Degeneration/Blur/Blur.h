#ifndef BLUR_H
#define BLUR_H

#include <cstddef>
#include <cstdint>

#include "BlurParams.h"
#include "Utils.h"

class Blur {

    public:

    Blur();

    MODULE_ERROR blur_Set(uint16_t ParamID, size_t data_length, void* data);
    MODULE_ERROR blur_Get(uint16_t ParamID, size_t data_length, void* data);
    MODULE_ERROR blur_Process(float *pIn, float *pOut, size_t nspc);

    private:

    MODULE_ERROR blur_do_set(uint16_t ParamID, size_t data_length, void* data);
    MODULE_ERROR set_enable(size_t data_length, void* data);

    MODULE_ERROR blur_do_get(uint16_t ParamID, size_t data_length, void* data);
    MODULE_ERROR get_enable(size_t data_length, void* data);

    bool enabled;
};

#endif //BLUR_H
