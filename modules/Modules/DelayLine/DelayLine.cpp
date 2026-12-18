#include <cmath>
#include <cstring>
#include "DelayLine.h"
#include "DelayLineParams.h"

size_t Delay::delay_GetBufferSize(float Fs)
{
    size_t ret = (static_cast<size_t>(Fs) + 1) * MAX_DELAY_SECONDS * sizeof(float); // the delay line
    return ret;
}

size_t Delay::delay_GetMemSize(float Fs)
{
    size_t ret = sizeof(Delay) + delay_GetBufferSize(Fs);
    return ret;
}

size_t Delay::delay_GetScratchSize()
{
    size_t ret = 0; // no working buffer
    return ret;
}

MODULE_ERROR Delay::delay_Init(float Fs, void* pMem, size_t memSize)
{
    MODULE_ERROR ret = MODULE_ERROR::NO_ERROR;

    const size_t lineBytes = delay_GetBufferSize(Fs);

    if (Fs <= 0.0f)
    {
        ret = MODULE_ERROR::PARAMETER_ERROR;
    }
    else if (pMem == nullptr)
    {
        ret = MODULE_ERROR::NULL_PTR_ERROR;
    }
    else if (memSize < lineBytes)
    {
        ret = MODULE_ERROR::SIZE_ERROR;
    }
    else
    {
        // The whole block is the delay line
        delayBuffer = static_cast<float*>(pMem);
        m_sampleRate = Fs;
        m_bufferLength = lineBytes / sizeof(float);
        enable = 0;

        // clear circular buffer
        for (size_t i = 0; i < m_bufferLength; i++)
        {
            delayBuffer[i] = 0.f;
        }
        writeIndex = 0;
        currentDelaySamples = 0.0f;

        // Init keeps DELAY, INTERPOLATION_TYPE and ALPHA; a delay set for a higher sample rate
        // may not fit the new line, so it is clamped to the new maximum
        if (delaySamples > maxDelaySamples())
        {
            delaySamples = maxDelaySamples();
        }
    }

    return ret;
}

MODULE_ERROR Delay::delay_Set(uint16_t SubModuleID, uint16_t ParamID, size_t data_length, void* data)
{
    MODULE_ERROR ret = MODULE_ERROR::NO_ERROR;

    if (data == nullptr)
    {
        ret = MODULE_ERROR::NULL_PTR_ERROR;
    }
    else
    {
        ret = delay_do_set(SubModuleID, ParamID, data_length, data);
    }

    return ret;
}

// One case per sub-module: ParamID goes on to that sub-module, which checks the value
MODULE_ERROR Delay::delay_do_set(uint16_t SubModuleID, uint16_t ParamID, size_t data_length, void* data)
{
    MODULE_ERROR ret = MODULE_ERROR::NO_ERROR;

    switch (SubModuleID)
    {
        case DelaySubModule::DELAY_LINE:
            ret = delayLineParam_set(ParamID, data_length, data);
            break;

        case DelaySubModule::SOFTEN:
            ret = m_soften.soften_Set(ParamID, data_length, data);
            break;

        case DelaySubModule::DRIFT:
            ret = m_drift.drift_Set(ParamID, data_length, data);
            break;

        case DelaySubModule::BLUR:
            ret = m_blur.blur_Set(ParamID, data_length, data);
            break;

        case DelaySubModule::FADE:
            ret = m_fade.fade_Set(ParamID, data_length, data);
            break;

        case DelaySubModule::GRIT:
            ret = m_grit.grit_Set(ParamID, data_length, data);
            break;

        default:
            ret = MODULE_ERROR::MODULEID_ERROR;
            break;
    }

    return ret;
}

MODULE_ERROR Delay::delayLineParam_set(uint16_t ParamID, size_t data_length, void* data)
{
    MODULE_ERROR ret = MODULE_ERROR::NO_ERROR;
    switch (ParamID)
    {
        case DelayParam::ENABLE:
            ret = set_enable(data_length, data);
            break;

        case DelayParam::DELAY_MS:
            ret = set_delay_ms(data_length, data);
            break;

        case DelayParam::DELAY_SAMPLES:
            ret = set_delay_samples(data_length, data);
            break;

        // TODO: INTERPOLATION_TYPE has no setter yet (falls to PARAMID_ERROR)

        case DelayParam::FEEDBACK:
            ret = set_feedback(data_length, data);
            break;

        case DelayParam::ALPHA:
            ret = set_alpha(data_length, data);
            break;

        case DelayParam::DEGENERATE_INPUT:
            ret = set_degenerate_input(data_length, data);
            break;

        default:
            ret = MODULE_ERROR::PARAMID_ERROR;
            break;
    }
    return ret;
}

MODULE_ERROR Delay::set_enable(size_t data_length, void* data)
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
        enable = *static_cast<const uint32_t*>(data);
    }
    return ret;
}

MODULE_ERROR Delay::set_delay_ms(size_t data_length, void* data)
{
    MODULE_ERROR ret = MODULE_ERROR::NO_ERROR;
    if (data_length != sizeof(float))
    {
        ret = MODULE_ERROR::SIZE_ERROR;
    }
    else if (data == nullptr)
    {
        ret = MODULE_ERROR::NULL_PTR_ERROR;
    }
    else
    {
        float delay_ms = *static_cast<const float*>(data);
        float samples  = (delay_ms * m_sampleRate) / 1000.0f;

        // isfinite first: a NaN delay fails both range comparisons and would give a NaN read index
        if (!std::isfinite(samples) || samples < DELAY_SAMPLES_MIN_FLOAT || samples > maxDelaySamples())
        {
            ret = MODULE_ERROR::PARAMETER_ERROR;
        }
        else
        {
            delaySamples = samples;
        }
    }
    return ret;
}

MODULE_ERROR Delay::set_delay_samples(size_t data_length, void* data)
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
        uint32_t samples = *static_cast<const uint32_t*>(data);

        if (static_cast<float>(samples) > maxDelaySamples())
        {
            ret = MODULE_ERROR::PARAMETER_ERROR;
        }
        else
        {
            delaySamples = samples;
        }
    }
    return ret;
}

MODULE_ERROR Delay::set_alpha(size_t data_length, void* data)
{
    MODULE_ERROR ret = MODULE_ERROR::NO_ERROR;
    if (data_length != sizeof(alpha))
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

        if (value < DELAY_ALPHA_MIN_FLOAT || value > DELAY_ALPHA_MAX_FLOAT)
        {
            ret = MODULE_ERROR::PARAMETER_ERROR;
        }
        else
        {
            alpha = value;
        }
    }
    return ret;
}

MODULE_ERROR Delay::set_feedback(size_t data_length, void* data)
{
    MODULE_ERROR ret = MODULE_ERROR::NO_ERROR;
    if (data_length != sizeof(feedback))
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

        // isfinite first: NaN fails both comparisons. Above MAX_DELAY_FEEDBACK would be unstable
        if (!std::isfinite(value) || value < 0.0f || value > MAX_DELAY_FEEDBACK)
        {
            ret = MODULE_ERROR::PARAMETER_ERROR;
        }
        else
        {
            feedback = value;
        }
    }
    return ret;
}

MODULE_ERROR Delay::set_degenerate_input(size_t data_length, void* data)
{
    MODULE_ERROR ret = MODULE_ERROR::NO_ERROR;
    if (data_length != sizeof(degenerateInput))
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
            degenerateInput = value;
        }
    }
    return ret;
}

MODULE_ERROR Delay::delay_Get(uint16_t SubModuleID, uint16_t ParamID, size_t data_length, void* data)
{
    MODULE_ERROR ret = MODULE_ERROR::NO_ERROR;

    if (data == nullptr)
    {
        ret = MODULE_ERROR::NULL_PTR_ERROR;
    }
    else
    {
        ret = delay_do_get(SubModuleID, ParamID, data_length, data);
    }

    return ret;
}

// One case per sub-module, as delay_do_set
MODULE_ERROR Delay::delay_do_get(uint16_t SubModuleID, uint16_t ParamID, size_t data_length, void* data)
{
    MODULE_ERROR ret = MODULE_ERROR::NO_ERROR;

    switch (SubModuleID)
    {
        case DelaySubModule::DELAY_LINE:
            ret = delayLineParam_get(ParamID, data_length, data);
            break;

        case DelaySubModule::SOFTEN:
            ret = m_soften.soften_Get(ParamID, data_length, data);
            break;

        case DelaySubModule::DRIFT:
            ret = m_drift.drift_Get(ParamID, data_length, data);
            break;

        case DelaySubModule::BLUR:
            ret = m_blur.blur_Get(ParamID, data_length, data);
            break;

        case DelaySubModule::FADE:
            ret = m_fade.fade_Get(ParamID, data_length, data);
            break;

        case DelaySubModule::GRIT:
            ret = m_grit.grit_Get(ParamID, data_length, data);
            break;

        default:
            ret = MODULE_ERROR::MODULEID_ERROR;
            break;
    }

    return ret;
}

MODULE_ERROR Delay::delayLineParam_get(uint16_t ParamID, size_t data_length, void* data)
{
    MODULE_ERROR ret = MODULE_ERROR::NO_ERROR;
    switch (ParamID)
    {
        case DelayParam::ENABLE:
            ret = get_enable(data_length, data);
            break;

        case DelayParam::DELAY_MS:
            ret = get_delay_ms(data_length, data);
            break;

        case DelayParam::DELAY_SAMPLES:
            ret = get_delay_samples(data_length, data);
            break;

        case DelayParam::FEEDBACK:
            ret = get_feedback(data_length, data);
            break;

        case DelayParam::ALPHA:
            ret = get_alpha(data_length, data);
            break;

        case DelayParam::DEGENERATE_INPUT:
            ret = get_degenerate_input(data_length, data);
            break;

        default:
            ret = MODULE_ERROR::PARAMID_ERROR;
            break;
    }
    return ret;
}

MODULE_ERROR Delay::get_enable(size_t data_length, void* data)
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

MODULE_ERROR Delay::get_delay_ms(size_t data_length, void* data)
{
    MODULE_ERROR ret = MODULE_ERROR::NO_ERROR;
    if (data_length != sizeof(float))
    {
        ret = MODULE_ERROR::SIZE_ERROR;
    }
    else if (data == nullptr)
    {
        ret = MODULE_ERROR::NULL_PTR_ERROR;
    }
    else
    {
        *static_cast<float*>(data) = (delaySamples * 1000.0f) / m_sampleRate;
    }
    return ret;
}

MODULE_ERROR Delay::get_delay_samples(size_t data_length, void* data)
{
    MODULE_ERROR ret = MODULE_ERROR::NO_ERROR;
    if (data_length != sizeof(float))
    {
        ret = MODULE_ERROR::SIZE_ERROR;
    }
    else if (data == nullptr)
    {
        ret = MODULE_ERROR::NULL_PTR_ERROR;
    }
    else
    {
        *static_cast<float*>(data) = delaySamples;
    }
    return ret;
}

MODULE_ERROR Delay::get_alpha(size_t data_length, void* data)
{
    MODULE_ERROR ret = MODULE_ERROR::NO_ERROR;
    if (data_length != sizeof(alpha))
    {
        ret = MODULE_ERROR::SIZE_ERROR;
    }
    else if (data == nullptr)
    {
        ret = MODULE_ERROR::NULL_PTR_ERROR;
    }
    else
    {
        *static_cast<float*>(data) = alpha;
    }
    return ret;
}

MODULE_ERROR Delay::get_feedback(size_t data_length, void* data)
{
    MODULE_ERROR ret = MODULE_ERROR::NO_ERROR;
    if (data_length != sizeof(feedback))
    {
        ret = MODULE_ERROR::SIZE_ERROR;
    }
    else if (data == nullptr)
    {
        ret = MODULE_ERROR::NULL_PTR_ERROR;
    }
    else
    {
        *static_cast<float*>(data) = feedback;
    }
    return ret;
}

MODULE_ERROR Delay::get_degenerate_input(size_t data_length, void* data)
{
    MODULE_ERROR ret = MODULE_ERROR::NO_ERROR;
    if (data_length != sizeof(degenerateInput))
    {
        ret = MODULE_ERROR::SIZE_ERROR;
    }
    else if (data == nullptr)
    {
        ret = MODULE_ERROR::NULL_PTR_ERROR;
    }
    else
    {
        *static_cast<uint32_t*>(data) = degenerateInput;
    }
    return ret;
}

float Delay::maxDelaySamples() const
{
    float maxDelay = 0.0f;
    if (m_bufferLength > DELAY_LINE_GUARD_SAMPLES)
    {
        maxDelay = static_cast<float>(m_bufferLength - DELAY_LINE_GUARD_SAMPLES);
    }
    return maxDelay;
}

float Delay::delay_Degenerate(float x)
{
    uint32_t stageEnable = 0;

    m_soften.soften_Get(REFCODE_softenParam::ENABLE, sizeof(stageEnable), &stageEnable);
    if (stageEnable != 0)
    {
        m_soften.soften_Process(&x, &x, 1);
    }

    m_drift.drift_Get(REFCODE_driftParam::ENABLE, sizeof(stageEnable), &stageEnable);
    if (stageEnable != 0)
    {
        m_drift.drift_Process(&x, &x, 1);
    }

    m_blur.blur_Get(REFCODE_blurParam::ENABLE, sizeof(stageEnable), &stageEnable);
    if (stageEnable != 0)
    {
        m_blur.blur_Process(&x, &x, 1);
    }

    m_fade.fade_Get(REFCODE_fadeParam::ENABLE, sizeof(stageEnable), &stageEnable);
    if (stageEnable != 0)
    {
        m_fade.fade_Process(&x, &x, 1);
    }

    m_grit.grit_Get(REFCODE_gritParam::ENABLE, sizeof(stageEnable), &stageEnable);
    if (stageEnable != 0)
    {
        m_grit.grit_Process(&x, &x, 1);
    }

    return x;
}

MODULE_ERROR Delay::delay_Process(float *pIn, float *pOut, size_t nspc)
{
    MODULE_ERROR ret = MODULE_ERROR::NO_ERROR;
    if (pIn == nullptr || pOut == nullptr)
    {
        ret = MODULE_ERROR::NULL_PTR_ERROR;
    }
    else if (delayBuffer == nullptr)
    {
        ret = MODULE_ERROR::SCRATCH_BUFFER_ERROR;   // delay_Init has not given the delay line
    }
    else if (enable == 0)
    {
        std::memcpy(pOut, pIn, sizeof(float) * nspc);
    }
    else
    {
        for (size_t sample = 0; sample < nspc; ++sample)
        {
            currentDelaySamples = stepResponse(delaySamples, currentDelaySamples, alpha);

            // Write before reading so a delay of 0 (or sub-1-sample) can reach this sample -
            // reading first would only see last lap's stale content at readIndex == writeIndex.
            //delayBuffer[writeIndex] = pIn[sample];

            // TODO (loss chain, latency): read at (currentDelaySamples - chainLatency), the Blur STFT's latency
            // in samples, so the delay time stays the same. The shortest delay is then chainLatency + 2.
            float readIndex = static_cast<float>(writeIndex) - currentDelaySamples;

            if (readIndex < 0.0f)
            {
                readIndex += static_cast<float>(m_bufferLength);
            }
            // writeIndex 0 minus a tiny delay rounds to exactly L in float, one slot past the line
            if (readIndex >= static_cast<float>(m_bufferLength))
            {
                readIndex -= static_cast<float>(m_bufferLength);
            }

            const float delayed = cubicInterpolation(readIndex, delayBuffer, m_bufferLength);   // y[n-D]
            const float x = pIn[sample];
            float y = 0.0f;

            // TODO (loss chain): switching can click. A smoothed inputSend (0 to 1) would avoid it:
            //   y = (1 - inputSend) * x + chain(inputSend * x + feedback * delayed)
            if (degenerateInput == 0)
            {
                y = x + delay_Degenerate(feedback * delayed);   // live input clean, every repeat degenerated
            }
            else if (degenerateInput == 1)
            {
                y = delay_Degenerate(x + (feedback * delayed)); // live input and every repeat degenerated
            }

            delayBuffer[writeIndex] = y;   // store the output, not the input
            pOut[sample] = y;              // live input + repeats

            writeIndex = (writeIndex + 1) % m_bufferLength;
        }
    }
    return ret;
}