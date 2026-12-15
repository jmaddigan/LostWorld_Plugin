#include <cmath>
#include <cstring>
#include "Gain.h"
#include "GainParams.h"

size_t Gain::REFCODE_Gain_GetMemSize()
{
    size_t ret = sizeof(Gain);
    return ret;
}

size_t Gain::REFCODE_Gain_GetScratchSize()
{
    size_t ret = 0; // Gain works sample-to-sample, no working buffer
    return ret;
}

REFCODE_ERROR Gain::gain_Init(float Fs, void* pMem, size_t memSize)
{
    REFCODE_ERROR ret = REFCODE_ERROR::NO_ERROR;

    (void)pMem;     // Gain needs no buffers
    (void)memSize;

    if (Fs <= 0.0f)
    {
        ret = REFCODE_ERROR::PARAMETER_ERROR;
    }
    else
    {
        m_sampleRate = Fs;
        enable = 0;
        m_gain = 1.0f;
        y_1    = 1.0f; // matches the disabled target (unity) - no bogus fade-in from silence on first enable
        smoothingType = GainSmoothingType::GAIN_DB_RAMP_SMOOTHING;
        ret = msToAttackRelease(GAIN_ALPHA_DEFAULT_MS, static_cast<unsigned int>(m_sampleRate + 0.5f), &alpha);
    }

    return ret;
}

REFCODE_ERROR Gain::gain_Reset()
{
    REFCODE_ERROR ret = REFCODE_ERROR::NO_ERROR;

    // The smoothing's target: the gain while enabled, unity while not (as gain_Process)
    float target = 1.0f;
    if (enable != 0)
    {
        target = m_gain;
    }
    y_1 = target;

    return ret;
}

REFCODE_ERROR Gain::gain_Set(uint16_t ParamID, size_t data_length, void* data)
{
    REFCODE_ERROR ret = REFCODE_ERROR::NO_ERROR;

    if (data == nullptr)
    {
        ret = REFCODE_ERROR::NULL_PTR_ERROR;
    }
    else
    {
        ret = gain_do_set(ParamID, data_length, data);
    }

    return ret;
}

REFCODE_ERROR Gain::gain_do_set(uint16_t ParamID, size_t data_length, void* data)
{
    REFCODE_ERROR ret = REFCODE_ERROR::NO_ERROR;
    switch (ParamID)
    {
        case REFCODE_gainParam::ENABLE:
            ret = set_enable(data_length, data);
            break;

        case REFCODE_gainParam::GAIN:
            ret = set_gain(data_length, data);
            break;

        case REFCODE_gainParam::ALPHA:
            ret = set_alpha(data_length, data);
            break;

        case REFCODE_gainParam::SMOOTHING_TYPE:
            ret = set_smoothingType(data_length, data);
            break;

        default:
            ret = REFCODE_ERROR::PARAMID_ERROR;
            break;
    }
    return ret;
}

REFCODE_ERROR Gain::set_enable(size_t data_length, void* data)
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
        enable = *static_cast<const uint32_t*>(data);
    }
    return ret;
}

REFCODE_ERROR Gain::set_gain(size_t data_length, void* data)
{
    REFCODE_ERROR ret = REFCODE_ERROR::NO_ERROR;
    if (data_length != sizeof(float))
    {
        ret = REFCODE_ERROR::SIZE_ERROR;
    }
    else if (data == nullptr)
    {
        ret = REFCODE_ERROR::NULL_PTR_ERROR;
    }
    else
    {
        float db = *static_cast<const float*>(data);
        // isfinite first: NaN fails both range comparisons, so on its own the range check let it through
        if (!std::isfinite(db) || db < GAIN_MIN_DB || db > GAIN_MAX_DB)
        {
            ret = REFCODE_ERROR::PARAMETER_ERROR;
        }
        else
        {
            m_gain = std::pow(10.0f, db / 20.0f);
        }
    }
    return ret;
}

REFCODE_ERROR Gain::set_alpha(size_t data_length, void* data)
{
    REFCODE_ERROR ret = REFCODE_ERROR::NO_ERROR;
    if (data_length != sizeof(alpha))
    {
        ret = REFCODE_ERROR::SIZE_ERROR;
    }
    else if (data == nullptr)
    {
        ret = REFCODE_ERROR::NULL_PTR_ERROR;
    }
    else
    {
        float ms = *static_cast<const float*>(data);
        ret = msToAttackRelease(ms, static_cast<unsigned int>(m_sampleRate + 0.5f), &alpha);
    }
    return ret;
}

REFCODE_ERROR Gain::set_smoothingType(size_t data_length, void* data)
{
    REFCODE_ERROR ret = REFCODE_ERROR::NO_ERROR;
    if (data_length != sizeof(smoothingType))
    {
        ret = REFCODE_ERROR::SIZE_ERROR;
    }
    else if (data == nullptr)
    {
        ret = REFCODE_ERROR::NULL_PTR_ERROR;
    }
    else
    {
        GainSmoothingType value = *static_cast<const GainSmoothingType*>(data);
        if (value >= GainSmoothingType::GAIN_NB_SMOOTHING_TYPES)
        {
            ret = REFCODE_ERROR::PARAMETER_ERROR;
        }
        else
        {
            smoothingType = value;
        }
    }
    return ret;
}

REFCODE_ERROR Gain::gain_Get(uint16_t ParamID, size_t data_length, void* data)
{
    REFCODE_ERROR ret = REFCODE_ERROR::NO_ERROR;

    if (data == nullptr)
    {
        ret = REFCODE_ERROR::NULL_PTR_ERROR;
    }
    else
    {
        ret = gain_do_get(ParamID, data_length, data);
    }

    return ret;
}

REFCODE_ERROR Gain::gain_do_get(uint16_t ParamID, size_t data_length, void* data)
{
    REFCODE_ERROR ret = REFCODE_ERROR::NO_ERROR;
    switch (ParamID)
    {
        case REFCODE_gainParam::ENABLE:
            ret = get_enable(data_length, data);
            break;

        case REFCODE_gainParam::GAIN:
            ret = get_gain(data_length, data);
            break;

        case REFCODE_gainParam::ALPHA:
            ret = get_alpha(data_length, data);
            break;

        case REFCODE_gainParam::SMOOTHING_TYPE:
            ret = get_smoothingType(data_length, data);
            break;

        default:
            ret = REFCODE_ERROR::PARAMID_ERROR;
            break;
    }
    return ret;
}

REFCODE_ERROR Gain::get_enable(size_t data_length, void* data)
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

REFCODE_ERROR Gain::get_gain(size_t data_length, void* data)
{
    REFCODE_ERROR ret = REFCODE_ERROR::NO_ERROR;
    if (data_length != sizeof(float))
    {
        ret = REFCODE_ERROR::SIZE_ERROR;
    }
    else if (data == nullptr)
    {
        ret = REFCODE_ERROR::NULL_PTR_ERROR;
    }
    else
    {
        *static_cast<float*>(data) = 20.0f * std::log10(m_gain);
    }
    return ret;
}

REFCODE_ERROR Gain::get_alpha(size_t data_length, void* data)
{
    REFCODE_ERROR ret = REFCODE_ERROR::NO_ERROR;
    if (data_length != sizeof(alpha))
    {
        ret = REFCODE_ERROR::SIZE_ERROR;
    }
    else if (data == nullptr)
    {
        ret = REFCODE_ERROR::NULL_PTR_ERROR;
    }
    else
    {
        // Report back in milliseconds, matching what set_alpha accepts.
        float ms = 0.0f;
        ret = attackReleaseToMs(alpha, static_cast<unsigned int>(m_sampleRate + 0.5f), &ms);
        if (ret == REFCODE_ERROR::NO_ERROR)
        {
            *static_cast<float*>(data) = ms;
        }
    }
    return ret;
}

REFCODE_ERROR Gain::get_smoothingType(size_t data_length, void* data)
{
    REFCODE_ERROR ret = REFCODE_ERROR::NO_ERROR;
    if (data_length != sizeof(smoothingType))
    {
        ret = REFCODE_ERROR::SIZE_ERROR;
    }
    else if (data == nullptr)
    {
        ret = REFCODE_ERROR::NULL_PTR_ERROR;
    }
    else
    {
        *static_cast<GainSmoothingType*>(data) = smoothingType;
    }
    return ret;
}

REFCODE_ERROR Gain::gain_Process(float *pIn, float *pOut, size_t nspc)
{
    REFCODE_ERROR ret = REFCODE_ERROR::NO_ERROR;

    if (pIn == nullptr || pOut == nullptr)
    {
        ret = REFCODE_ERROR::NULL_PTR_ERROR;
    }
    else if (enable == 0 && (smoothingType == GainSmoothingType::GAIN_NO_SMOOTHING || y_1 == 1.0f))
    {
        // memmove, not memcpy: in-place calls (pIn == pOut) are allowed, and memcpy on overlapping buffers is undefined
        std::memmove(pOut, pIn, sizeof(float) * nspc);
    }
    else if (smoothingType == GainSmoothingType::GAIN_NO_SMOOTHING)
    {
        for (size_t sample = 0; sample < nspc; ++sample)
        {
            pOut[sample] = pIn[sample] * m_gain;
        }
    }
    else
    {
        float target = 1.0f;
        if (enable != 0)
        {
            target = m_gain;
        }

        for (size_t sample = 0; sample < nspc; ++sample)
        {
            y_1 = y_1 + (target - y_1) * alpha;
            pOut[sample] = pIn[sample] * y_1;
        }
    }

    return ret;
}

