#include <cstring>
#include "Grit.h"
#include "GritParams.h"

Grit::Grit() : enabled(false)
{
}

MODULE_ERROR Grit::grit_Set(uint16_t ParamID, size_t data_length, void* data)
{
    MODULE_ERROR ret = MODULE_ERROR::NO_ERROR;

    if (data == nullptr)
    {
        ret = MODULE_ERROR::NULL_PTR_ERROR;
    }
    else
    {
        ret = grit_do_set(ParamID, data_length, data);
    }

    return ret;
}

MODULE_ERROR Grit::grit_do_set(uint16_t ParamID, size_t data_length, void* data)
{
    MODULE_ERROR ret = MODULE_ERROR::NO_ERROR;
    switch (ParamID)
    {
        case REFCODE_gritParam::ENABLE:
            ret = set_enable(data_length, data);
            break;

        default:
            ret = MODULE_ERROR::PARAMID_ERROR;
            break;
    }
    return ret;
}

MODULE_ERROR Grit::set_enable(size_t data_length, void* data)
{
    MODULE_ERROR ret = MODULE_ERROR::NO_ERROR;
    if (data_length != sizeof(uint32_t))
    {
        ret = MODULE_ERROR::SIZE_ERROR;
    }
    else if (data == nullptr)
    {
        ret = MODULE_ERROR::NULL_PTR_ERROR;
    }
    else
    {
        enabled = (*static_cast<const uint32_t*>(data) != 0);
    }
    return ret;
}

MODULE_ERROR Grit::grit_Get(uint16_t ParamID, size_t data_length, void* data)
{
    MODULE_ERROR ret = MODULE_ERROR::NO_ERROR;

    if (data == nullptr)
    {
        ret = MODULE_ERROR::NULL_PTR_ERROR;
    }
    else
    {
        ret = grit_do_get(ParamID, data_length, data);
    }

    return ret;
}

MODULE_ERROR Grit::grit_do_get(uint16_t ParamID, size_t data_length, void* data)
{
    MODULE_ERROR ret = MODULE_ERROR::NO_ERROR;
    switch (ParamID)
    {
        case REFCODE_gritParam::ENABLE:
            ret = get_enable(data_length, data);
            break;

        default:
            ret = MODULE_ERROR::PARAMID_ERROR;
            break;
    }
    return ret;
}

MODULE_ERROR Grit::get_enable(size_t data_length, void* data)
{
    MODULE_ERROR ret = MODULE_ERROR::NO_ERROR;
    if (data_length != sizeof(uint32_t))
    {
        ret = MODULE_ERROR::SIZE_ERROR;
    }
    else if (data == nullptr)
    {
        ret = MODULE_ERROR::NULL_PTR_ERROR;
    }
    else
    {
        *static_cast<uint32_t*>(data) = enabled ? 1u : 0u;
    }
    return ret;
}

MODULE_ERROR Grit::grit_Process(float *pIn, float *pOut, size_t nspc)
{
    MODULE_ERROR ret = MODULE_ERROR::NO_ERROR;
    if (pIn == nullptr || pOut == nullptr)
    {
        ret = MODULE_ERROR::NULL_PTR_ERROR;
    }
    else
    {
        // pass-through (memmove: pIn may equal pOut)
        std::memmove(pOut, pIn, sizeof(float) * nspc);
    }
    return ret;
}
