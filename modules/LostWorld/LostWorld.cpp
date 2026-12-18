#include <cmath>
#include <cstring>

#include "LostWorld.h"

// ================================================================================================
// Size / Init / Reset
// ================================================================================================

// Block layout: [delay ch0][delay ch1][dry ch0][dry ch1]
size_t LostWorld::lostWorld_GetBufferSize(float Fs, size_t maxNspc)
{
    size_t bytes = 0u;

    // Add each module's GetBufferSize here (Gain needs none)
    bytes += LOSTWORLD_NB_CHANNELS_MAX * Delay::delay_GetBufferSize(Fs);
    bytes += LOSTWORLD_NB_CHANNELS_MAX * maxNspc * sizeof(float);   // the dry copy, for MIX

    return bytes;
}

MODULE_ERROR LostWorld::lostworld_Init(float Fs, size_t maxNspc, void* pMem, size_t memSize)
{
    MODULE_ERROR ret = MODULE_ERROR::NO_ERROR;
    const size_t needed = lostWorld_GetBufferSize(Fs, maxNspc);

    if (!(Fs > 0.0f))
    {
        ret = MODULE_ERROR::CONFIG_ERROR;
    }
    else if ((maxNspc == 0u) || (memSize < needed)) // TODO: Check if memSize check is needed
    {
        ret = MODULE_ERROR::SIZE_ERROR;
    }
    else if ((needed > 0u) && (pMem == nullptr))
    {
        ret = MODULE_ERROR::NULL_PTR_ERROR;
    }
    else
    {
        enable       = 0u;
        m_maxNspc    = maxNspc;
        m_mix        = 1.0f;
        m_mixCurrent = 0.0f;   // disabled: dry

        // msToAttackRelease gives the share that moves each sample; stepResponse's alpha is the share kept
        float mixCoeff = 0.0f;
        ret = msToAttackRelease(MIX_SMOOTHING_MS, static_cast<unsigned int>(Fs + 0.5f), &mixCoeff);
        m_mixAlpha = 1.0f - mixCoeff;

        uint8_t* mem = static_cast<uint8_t*>(pMem);
        const size_t delayBytes = Delay::delay_GetBufferSize(Fs);
        const size_t dryBytes   = maxNspc * sizeof(float);
        uint8_t* dryMem = mem + (LOSTWORLD_NB_CHANNELS_MAX * delayBytes);   // after every delay line

        //per Channel module inits below
        for (size_t ch = 0u; (ch < LOSTWORLD_NB_CHANNELS_MAX) && (ret == MODULE_ERROR::NO_ERROR); ++ch)
        {
            ret = m_headroom[ch].gain_Init(Fs, nullptr, 0u);
            if(ret == MODULE_ERROR::NO_ERROR)
            {
                // Headroom is always in the path (gain_Init leaves it off = unity); ENABLE bypasses via the mix
                uint32_t headroomOn = ON;
                ret = m_headroom[ch].gain_Set(REFCODE_gainParam::ENABLE, sizeof(headroomOn), &headroomOn);
            }
            if(ret == MODULE_ERROR::NO_ERROR)
            {
                const size_t offset = ch * delayBytes;   // start of this channel's section
                ret = m_delay[ch].delay_Init(Fs, mem + offset, delayBytes);
            }

            m_dry[ch] = reinterpret_cast<float*>(dryMem + (ch * dryBytes));
        }
    }
    return ret;
}

MODULE_ERROR LostWorld::lostworld_Reset()
{
    MODULE_ERROR ret = MODULE_ERROR::NO_ERROR;

    if (m_maxNspc == 0u)   // 0 until lostworld_Init
    {
        ret = MODULE_ERROR::CONFIG_ERROR;
    }
    else
    {
        // Settle the mix: no ramp after a reset
        if (enable != 0u)
        {
            m_mixCurrent = m_mix;
        }
        else
        {
            m_mixCurrent = 0.0f;
        }

        for (size_t ch = 0u; (ch < LOSTWORLD_NB_CHANNELS_MAX) && (ret == MODULE_ERROR::NO_ERROR); ++ch)
        {
            ret = m_headroom[ch].gain_Reset();
            // TODO: m_delay[ch].delay_Reset() once Delay has one (clear the line, settle the smoothing)
        }
    }

    return ret;
}

MODULE_ERROR LostWorld::lostworld_DeInit()
{
    //TODO Complete DeInit

    MODULE_ERROR ret = MODULE_ERROR::NO_ERROR;
    return ret;
}

// ================================================================================================
// Set
// ================================================================================================

MODULE_ERROR LostWorld::lostworld_Set(uint16_t ModuleID, uint16_t subModuleID, uint16_t ParamID, size_t data_length, void* data)
{
    MODULE_ERROR ret = MODULE_ERROR::NO_ERROR;

    if (data == nullptr)
    {
        ret = MODULE_ERROR::NULL_PTR_ERROR;
    }
    else
    {
        ret = lostworld_do_set(ModuleID, subModuleID, ParamID, data_length, data);
    }

    return ret;
}

// One case per module: ParamID goes on to that module, which checks the value
MODULE_ERROR LostWorld::lostworld_do_set(uint16_t ModuleID,
                                            uint16_t SubModuleID,
                                            uint16_t ParamID,
                                            size_t data_length,
                                            void* data)
{
    MODULE_ERROR ret = MODULE_ERROR::NO_ERROR;

    switch (ModuleID)
    {
        case REFCODE_lostworldModule::LOSTWORLD:
            ret = lostworldParam_set(ParamID, data_length, data);
            break;

        case REFCODE_lostworldModule::HEADROOM:
            ret = headroomParam_set(ParamID, data_length, data);
            break;

        case REFCODE_lostworldModule::DELAY:
            ret = delayParam_set(SubModuleID, ParamID, data_length, data);
            break;

        default:
            ret = MODULE_ERROR::MODULEID_ERROR;
            break;
    }

    return ret;
}

MODULE_ERROR LostWorld::lostworldParam_set(uint16_t ParamID, size_t data_length, void* data)
{
    MODULE_ERROR ret = MODULE_ERROR::NO_ERROR;

    switch (ParamID)
    {
        case LostWorldParam::ENABLE:
            ret = set_enable(data_length, data);
            break;

        case LostWorldParam::MIX:
            ret = set_mix(data_length, data);
            break;

        default:
            ret = MODULE_ERROR::PARAMID_ERROR;
            break;
    }

    return ret;
}

MODULE_ERROR LostWorld::headroomParam_set(uint16_t ParamID, size_t data_length, void* data)
{
    MODULE_ERROR ret = MODULE_ERROR::NO_ERROR;

    for (size_t ch = 0u; (ch < LOSTWORLD_NB_CHANNELS_MAX) && (ret == MODULE_ERROR::NO_ERROR); ++ch)
    {
        ret = m_headroom[ch].gain_Set(ParamID, data_length, data);
    }
    return ret;
}

MODULE_ERROR LostWorld::delayParam_set(uint16_t subModuleID, uint16_t ParamID, size_t data_length, void* data)
{
    MODULE_ERROR ret = MODULE_ERROR::NO_ERROR;

    for (size_t ch = 0u; (ch < LOSTWORLD_NB_CHANNELS_MAX) && (ret == MODULE_ERROR::NO_ERROR); ++ch)
    {
        ret = m_delay[ch].delay_Set(subModuleID, ParamID, data_length, data);
    }
    return ret;
}

// Off ramps the mix smoothly to the dry input (lostworld_Process): the modules keep running
MODULE_ERROR LostWorld::set_enable(size_t data_length, void* data)
{
    MODULE_ERROR ret = MODULE_ERROR::NO_ERROR;

    if (data_length != sizeof(enable))
    {
        ret = MODULE_ERROR::SIZE_ERROR;
    }
    else if (data == nullptr)
    {
        ret = MODULE_ERROR::NULL_PTR_ERROR;
    }
    else
    {
        uint32_t value = *static_cast<const uint32_t*>(data);
        if (value > 1u)
        {
            ret = MODULE_ERROR::PARAMETER_ERROR;
        }
        else
        {
            enable = value;
        }
    }

    return ret;
}

MODULE_ERROR LostWorld::set_mix(size_t data_length, void* data)
{
    MODULE_ERROR ret = MODULE_ERROR::NO_ERROR;

    if (data_length != sizeof(m_mix))
    {
        ret = MODULE_ERROR::SIZE_ERROR;
    }
    else if (data == nullptr)
    {
        ret = MODULE_ERROR::NULL_PTR_ERROR;
    }
    else
    {
        float value = *static_cast<const float*>(data);
        if (!std::isfinite(value) || value < 0.0f || value > 1.0f)
        {
            ret = MODULE_ERROR::PARAMETER_ERROR;
        }
        else
        {
            m_mix = value;
        }
    }

    return ret;
}

// ================================================================================================
// Get
// ================================================================================================

MODULE_ERROR LostWorld::lostworld_Get(uint16_t ModuleID, uint16_t subModuleID, uint16_t ParamID, size_t data_length, void* data)
{
    MODULE_ERROR ret = MODULE_ERROR::NO_ERROR;

    if (data == nullptr)
    {
        ret = MODULE_ERROR::NULL_PTR_ERROR;
    }
    else
    {
        ret = lostworld_do_get(ModuleID, subModuleID, ParamID, data_length, data);
    }

    return ret;
}

// One case per module, as lostworld_do_set
MODULE_ERROR LostWorld::lostworld_do_get(uint16_t ModuleID,
                                            uint16_t subModuleID,
                                            uint16_t ParamID,
                                            size_t data_length,
                                            void* data)
{
    MODULE_ERROR ret = MODULE_ERROR::NO_ERROR;

    switch (ModuleID)
    {
        case REFCODE_lostworldModule::LOSTWORLD:
            ret = lostworldParam_get(ParamID, data_length, data);
            break;

        case REFCODE_lostworldModule::HEADROOM:
            ret = m_headroom[0].gain_Get(ParamID, data_length, data);   // every channel has the same settings
            break;

        case REFCODE_lostworldModule::DELAY:
            ret = delayParam_get(subModuleID, ParamID, data_length, data);
            break;

        default:
            ret = MODULE_ERROR::MODULEID_ERROR;
            break;
    }

    return ret;
}

MODULE_ERROR LostWorld::lostworldParam_get(uint16_t ParamID, size_t data_length, void* data)
{
    MODULE_ERROR ret = MODULE_ERROR::NO_ERROR;

    switch (ParamID)
    {
        case LostWorldParam::ENABLE:
            ret = get_enable(data_length, data);
            break;

        case LostWorldParam::MIX:
            ret = get_mix(data_length, data);
            break;

        default:
            ret = MODULE_ERROR::PARAMID_ERROR;
            break;
    }

    return ret;
}

MODULE_ERROR LostWorld::delayParam_get(uint16_t subModuleID, uint16_t ParamID, size_t data_length, void* data)
{
    MODULE_ERROR ret = MODULE_ERROR::NO_ERROR;

    ret = m_delay[0].delay_Get(subModuleID, ParamID, data_length, data);   // every channel has the same settings

    return ret;
}

MODULE_ERROR LostWorld::get_enable(size_t data_length, void* data)
{
    MODULE_ERROR ret = MODULE_ERROR::NO_ERROR;

    if (data_length != sizeof(enable))
    {
        ret = MODULE_ERROR::SIZE_ERROR;
    }
    else if (data == nullptr)
    {
        ret = MODULE_ERROR::NULL_PTR_ERROR;
    }
    else
    {
        *static_cast<uint32_t*>(data) = enable;
    }

    return ret;
}

MODULE_ERROR LostWorld::get_mix(size_t data_length, void* data)
{
    MODULE_ERROR ret = MODULE_ERROR::NO_ERROR;

    if (data_length != sizeof(m_mix))
    {
        ret = MODULE_ERROR::SIZE_ERROR;
    }
    else if (data == nullptr)
    {
        ret = MODULE_ERROR::NULL_PTR_ERROR;
    }
    else
    {
        *static_cast<float*>(data) = m_mix;
    }

    return ret;
}

// ================================================================================================
// Process
// ================================================================================================

MODULE_ERROR LostWorld::lostworld_Process(float **ppIn, float **ppOut, size_t nspc, size_t nbChannels)
{
    MODULE_ERROR ret = MODULE_ERROR::NO_ERROR;

    // m_maxNspc is 0 until lostworld_Init, so this also catches a missing init
    if ((nbChannels == 0u) || (nbChannels > LOSTWORLD_NB_CHANNELS_MAX) || (nspc > m_maxNspc))
    {
        ret = MODULE_ERROR::SIZE_ERROR;
    }
    else if ((ppIn == nullptr) || (ppOut == nullptr))
    {
        ret = MODULE_ERROR::NULL_PTR_ERROR;
    }
    else
    {
        // ---- Wet: every channel through the modules, keeping a copy of its dry input ----
        for (size_t ch = 0u; (ch < nbChannels) && (ret == MODULE_ERROR::NO_ERROR); ++ch)
        {
            float* pIn  = ppIn[ch];
            float* pOut = ppOut[ch];

            if ((pIn == nullptr) || (pOut == nullptr))
            {
                ret = MODULE_ERROR::NULL_PTR_ERROR;
                break;
            }

            // Copy the dry input first: in place, the headroom would overwrite it
            std::memcpy(m_dry[ch], pIn, nspc * sizeof(float));

            ret = m_headroom[ch].gain_Process(pIn, pOut, nspc);
            if(ret != MODULE_ERROR::NO_ERROR)
            {
                break;
            }

            ret = m_delay[ch].delay_Process(pOut, pOut, nspc);   // in place on the headroom's output
            if(ret != MODULE_ERROR::NO_ERROR)
            {
                break;
            }
        }

        // ---- Mix: out = dry + mix * (wet - dry) ----
        // The mix glides to its target (stepResponse) so moving it, or ENABLE, does not click.
        // Samples outside, channels inside: one smoother, so every channel gets the same mix.
        if (ret == MODULE_ERROR::NO_ERROR)
        {
            float mixTarget = 0.0f;   // disabled: dry
            if (enable == ON)
            {
                mixTarget = m_mix;
            }

            for (size_t n = 0u; n < nspc; ++n)
            {
                m_mixCurrent = stepResponse(mixTarget, m_mixCurrent, m_mixAlpha);

                for (size_t ch = 0u; ch < nbChannels; ++ch)
                {
                    const float dry = m_dry[ch][n];
                    ppOut[ch][n] = dry + (m_mixCurrent * (ppOut[ch][n] - dry));
                }
            }
        }
    }

    return ret;
}
