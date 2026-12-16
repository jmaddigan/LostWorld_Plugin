#include "LostWorld.h"

// ================================================================================================
// Size / Init / Reset
// ================================================================================================

size_t LostWorld::lostWorld_GetBufferSize(float Fs, size_t maxNspc)
{
    size_t bytes = 0u;

    (void)maxNspc;
    // Add each module's GetBufferSize here (Gain needs none)
    bytes += LOSTWORLD_NB_CHANNELS_MAX * Delay::delay_GetBufferSize(Fs);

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
        enable    = 0u;
        m_maxNspc = maxNspc;

        ret = m_headroom.gain_Init(Fs, nullptr, 0u);
        if(ret == MODULE_ERROR::NO_ERROR)
        {
            uint8_t* mem = static_cast<uint8_t*>(pMem);
            const size_t delayBytes = Delay::delay_GetBufferSize(Fs);

            //per Channel module inits below
            for (size_t ch = 0u; (ch < LOSTWORLD_NB_CHANNELS_MAX); ++ch)
            {
                const size_t offset = ch * delayBytes;   // start of this channel's section
                ret = m_delay[ch].delay_Init(Fs, mem + offset, delayBytes);
                if(ret != MODULE_ERROR::NO_ERROR)
                {
                    break;
                }
            }
        }
    }
    return ret;
}

MODULE_ERROR LostWorld::lostworld_Reset()
{
    MODULE_ERROR ret = MODULE_ERROR::NO_ERROR;

    if (m_initialised == 0u)
    {
        ret = MODULE_ERROR::CONFIG_ERROR;
    }
    else
    {
        ret = m_headroom.gain_Reset();
        for (size_t ch = 0u; (ch < LOSTWORLD_NB_CHANNELS_MAX) && (ret == MODULE_ERROR::NO_ERROR); ++ch)
        {
            ret = m_delay[ch].delay_Reset();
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
            ret = m_headroom.gain_Set(ParamID, data_length, data);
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
        case REFCODE_lostworldParam::ENABLE:
            ret = set_enable(data_length, data);
            break;

        default:
            ret = MODULE_ERROR::PARAMID_ERROR;
            break;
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

// The effect is only a gain for now, so its ENABLE is Gain's: off ramps smoothly back to the dry input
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
            for (size_t ch = 0u; (ch < LOSTWORLD_NB_CHANNELS_MAX) && (ret == MODULE_ERROR::NO_ERROR); ++ch)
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
            ret = m_headroom.gain_Get(ParamID, data_length, data);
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
        case REFCODE_lostworldParam::ENABLE:
            ret = get_enable(data_length, data);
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
        for (size_t ch = 0u; (ch < nbChannels) && (ret == MODULE_ERROR::NO_ERROR); ++ch)
        {
            ret = m_headroom.gain_Process(ppIn[ch], ppOut[ch], nspc);   // checks the channel pointers
            if(ret != MODULE_ERROR::NO_ERROR)
            {
                break;
            }

            ret = m_delay[ch].delay_Process(ppOut[ch], ppOut[ch], nspc);   // in place on the headroom's output
            if(ret != MODULE_ERROR::NO_ERROR)
            {
                break;
            }
        }
    }

    return ret;
}
