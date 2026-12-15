#include "Effect.h"

// ================================================================================================
// Size / Init / Reset
// ================================================================================================

size_t Effect::REFCODE_Effect_GetBufferSize(float Fs, size_t maxNspc)
{
    size_t bytes = 0u;

    (void)Fs;
    (void)maxNspc;
    // Add each module's GetBufferSize here (Gain needs none)

    return bytes;
}

REFCODE_ERROR Effect::effect_Init(float Fs, size_t maxNspc, void* pMem, size_t memSize)
{
    REFCODE_ERROR ret = REFCODE_ERROR::NO_ERROR;
    const size_t needed = REFCODE_Effect_GetBufferSize(Fs, maxNspc);

    // Until this call succeeds the effect is unusable, even if an earlier Init had succeeded
    m_initialised = 0u;

    // "not above 0" so NaN is rejected too
    if (!(Fs > 0.0f))
    {
        ret = REFCODE_ERROR::CONFIG_ERROR;
    }
    else if ((maxNspc == 0u) || (memSize < needed))
    {
        ret = REFCODE_ERROR::SIZE_ERROR;
    }
    else if ((needed > 0u) && (pMem == nullptr))
    {
        ret = REFCODE_ERROR::NULL_PTR_ERROR;
    }
    else
    {
        enable    = 0u;
        m_maxNspc = maxNspc;

        for (size_t ch = 0u; (ch < EFFECT_NB_CHANNELS_MAX) && (ret == REFCODE_ERROR::NO_ERROR); ++ch)
        {
            ret = m_gain[ch].gain_Init(Fs, nullptr, 0u);
        }

        if (ret == REFCODE_ERROR::NO_ERROR)
        {
            m_initialised = 1u;
        }
    }

    return ret;
}

REFCODE_ERROR Effect::effect_Reset()
{
    REFCODE_ERROR ret = REFCODE_ERROR::NO_ERROR;

    if (m_initialised == 0u)
    {
        ret = REFCODE_ERROR::CONFIG_ERROR;
    }
    else
    {
        for (size_t ch = 0u; (ch < EFFECT_NB_CHANNELS_MAX) && (ret == REFCODE_ERROR::NO_ERROR); ++ch)
        {
            ret = m_gain[ch].gain_Reset();
        }
    }

    return ret;
}

REFCODE_ERROR Effect::effect_DeInit()
{
    REFCODE_ERROR ret = REFCODE_ERROR::NO_ERROR;
    m_initialised = 0u;
    return ret;
}

// ================================================================================================
// Set
// ================================================================================================

REFCODE_ERROR Effect::effect_Set(uint16_t ModuleID, uint16_t ParamID, size_t data_length, void* data)
{
    REFCODE_ERROR ret = REFCODE_ERROR::NO_ERROR;

    if (m_initialised == 0u)
    {
        ret = REFCODE_ERROR::CONFIG_ERROR;
    }
    else if (data == nullptr)
    {
        ret = REFCODE_ERROR::NULL_PTR_ERROR;
    }
    else
    {
        ret = effect_do_set(ModuleID, ParamID, data_length, data);
    }

    return ret;
}

// One case per module: ParamID goes on to that module, which checks the value
REFCODE_ERROR Effect::effect_do_set(uint16_t ModuleID, uint16_t ParamID, size_t data_length, void* data)
{
    REFCODE_ERROR ret = REFCODE_ERROR::NO_ERROR;

    switch (ModuleID)
    {
        case REFCODE_effectModule::EFFECT:
            ret = effectParam_set(ParamID, data_length, data);
            break;

        case REFCODE_effectModule::GAIN:
            ret = gainParam_set(ParamID, data_length, data);
            break;

        default:
            ret = REFCODE_ERROR::MODULEID_ERROR;
            break;
    }

    return ret;
}

REFCODE_ERROR Effect::effectParam_set(uint16_t ParamID, size_t data_length, void* data)
{
    REFCODE_ERROR ret = REFCODE_ERROR::NO_ERROR;

    switch (ParamID)
    {
        case REFCODE_effectParam::ENABLE:
            ret = set_enable(data_length, data);
            break;

        default:
            ret = REFCODE_ERROR::PARAMID_ERROR;
            break;
    }

    return ret;
}

REFCODE_ERROR Effect::gainParam_set(uint16_t ParamID, size_t data_length, void* data)
{
    REFCODE_ERROR ret = REFCODE_ERROR::NO_ERROR;

    // Gain's own ENABLE belongs to the effect's (set_enable)
    if (ParamID == REFCODE_gainParam::ENABLE)
    {
        ret = REFCODE_ERROR::PARAMID_ERROR;
    }
    else
    {
        for (size_t ch = 0u; (ch < EFFECT_NB_CHANNELS_MAX) && (ret == REFCODE_ERROR::NO_ERROR); ++ch)
        {
            ret = m_gain[ch].gain_Set(ParamID, data_length, data);
        }
    }

    return ret;
}

// The effect is only a gain for now, so its ENABLE is Gain's: off ramps smoothly back to the dry input
REFCODE_ERROR Effect::set_enable(size_t data_length, void* data)
{
    REFCODE_ERROR ret = REFCODE_ERROR::NO_ERROR;

    if (data_length != sizeof(enable))
    {
        ret = REFCODE_ERROR::SIZE_ERROR;
    }
    else if (data == nullptr)
    {
        ret = REFCODE_ERROR::NULL_PTR_ERROR;
    }
    else
    {
        uint32_t value = *static_cast<const uint32_t*>(data);
        if (value > 1u)
        {
            ret = REFCODE_ERROR::PARAMETER_ERROR;
        }
        else
        {
            enable = value;
            for (size_t ch = 0u; (ch < EFFECT_NB_CHANNELS_MAX) && (ret == REFCODE_ERROR::NO_ERROR); ++ch)
            {
                ret = m_gain[ch].gain_Set(REFCODE_gainParam::ENABLE, sizeof(value), &value);
            }
        }
    }

    return ret;
}

// ================================================================================================
// Get
// ================================================================================================

REFCODE_ERROR Effect::effect_Get(uint16_t ModuleID, uint16_t ParamID, size_t data_length, void* data)
{
    REFCODE_ERROR ret = REFCODE_ERROR::NO_ERROR;

    if (m_initialised == 0u)
    {
        ret = REFCODE_ERROR::CONFIG_ERROR;
    }
    else if (data == nullptr)
    {
        ret = REFCODE_ERROR::NULL_PTR_ERROR;
    }
    else
    {
        ret = effect_do_get(ModuleID, ParamID, data_length, data);
    }

    return ret;
}

REFCODE_ERROR Effect::effect_do_get(uint16_t ModuleID, uint16_t ParamID, size_t data_length, void* data)
{
    REFCODE_ERROR ret = REFCODE_ERROR::NO_ERROR;

    switch (ModuleID)
    {
        case REFCODE_effectModule::EFFECT:
            ret = effectParam_get(ParamID, data_length, data);
            break;

        case REFCODE_effectModule::GAIN:
            ret = gainParam_get(ParamID, data_length, data);
            break;

        default:
            ret = REFCODE_ERROR::MODULEID_ERROR;
            break;
    }

    return ret;
}

REFCODE_ERROR Effect::effectParam_get(uint16_t ParamID, size_t data_length, void* data)
{
    REFCODE_ERROR ret = REFCODE_ERROR::NO_ERROR;

    switch (ParamID)
    {
        case REFCODE_effectParam::ENABLE:
            ret = get_enable(data_length, data);
            break;

        default:
            ret = REFCODE_ERROR::PARAMID_ERROR;
            break;
    }

    return ret;
}

REFCODE_ERROR Effect::gainParam_get(uint16_t ParamID, size_t data_length, void* data)
{
    REFCODE_ERROR ret = REFCODE_ERROR::NO_ERROR;

    if (ParamID == REFCODE_gainParam::ENABLE)
    {
        ret = REFCODE_ERROR::PARAMID_ERROR;
    }
    else
    {
        ret = m_gain[0].gain_Get(ParamID, data_length, data);   // every channel has the same settings
    }

    return ret;
}

REFCODE_ERROR Effect::get_enable(size_t data_length, void* data)
{
    REFCODE_ERROR ret = REFCODE_ERROR::NO_ERROR;

    if (data_length != sizeof(enable))
    {
        ret = REFCODE_ERROR::SIZE_ERROR;
    }
    else if (data == nullptr)
    {
        ret = REFCODE_ERROR::NULL_PTR_ERROR;
    }
    else
    {
        *static_cast<uint32_t*>(data) = enable;
    }

    return ret;
}

// ================================================================================================
// Process
// ================================================================================================

REFCODE_ERROR Effect::effect_Process(float **ppIn, float **ppOut, size_t nspc, size_t nbChannels)
{
    REFCODE_ERROR ret = REFCODE_ERROR::NO_ERROR;

    if (m_initialised == 0u)
    {
        ret = REFCODE_ERROR::CONFIG_ERROR;
    }
    else if ((nbChannels == 0u) || (nbChannels > EFFECT_NB_CHANNELS_MAX) || (nspc > m_maxNspc))
    {
        ret = REFCODE_ERROR::SIZE_ERROR;
    }
    else if ((ppIn == nullptr) || (ppOut == nullptr))
    {
        ret = REFCODE_ERROR::NULL_PTR_ERROR;
    }
    else
    {
        for (size_t ch = 0u; (ch < nbChannels) && (ret == REFCODE_ERROR::NO_ERROR); ++ch)
        {
            ret = m_gain[ch].gain_Process(ppIn[ch], ppOut[ch], nspc);   // checks the channel pointers
        }

        // Next module: the same, in place on ppOut
    }

    return ret;
}
