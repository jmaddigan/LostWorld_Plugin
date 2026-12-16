#ifndef FADE_H
#define FADE_H

#include <cstddef>
#include <cstdint>

#include "FadeParams.h"
#include "Utils.h"

class Fade {

    public:

    Fade();

    MODULE_ERROR fade_Set(uint16_t ParamID, size_t data_length, void* data);
    MODULE_ERROR fade_Get(uint16_t ParamID, size_t data_length, void* data);
    MODULE_ERROR fade_Process(float *pIn, float *pOut, size_t nspc);

    private:

    MODULE_ERROR fade_do_set(uint16_t ParamID, size_t data_length, void* data);
    MODULE_ERROR set_enable(size_t data_length, void* data);

    MODULE_ERROR fade_do_get(uint16_t ParamID, size_t data_length, void* data);
    MODULE_ERROR get_enable(size_t data_length, void* data);

    bool enabled;
};

#endif //FADE_H
