#ifndef CONVERSIONFN_H
#define CONVERSIONFN_H

#include <cmath>  // For pow and log10
#include <cstddef>
#include "Utils.h"

#ifndef PI
#define PI 3.14159265358979323846
#endif

#define NB_BIQUAD_COEFFS 5
#define BIQUAD_NUM_PREVIOUS_STATES  4

#define BIQUAD_INDEX_B0_FLOAT   0
#define BIQUAD_INDEX_B1_FLOAT   1
#define BIQUAD_INDEX_B2_FLOAT   2
#define BIQUAD_INDEX_A1_FLOAT   3
#define BIQUAD_INDEX_A2_FLOAT   4


// LFO RANDOM waveform bit depth bounds - the quantizer uses 2^bits levels
// evenly spaced across [-1, 1], so this is a bit count, not a level count.
static constexpr int SH_RES_MIN = 1;
static constexpr int SH_RES_MAX = 16;

// Generic clamp (C++11+, no std::clamp dependency)
inline float clamp(float value, float minVal, float maxVal)
{
    if (value < minVal) return minVal;
    if (value > maxVal) return maxVal;
    return value;
}

// Convert linear amplitude to decibels (dB)
inline float linearToDB(float linearValue) {
    return (linearValue > 0.0f) ? 20.0f * log10(linearValue) : -INFINITY;
}

// Convert decibels (dB) to linear amplitude
inline float dbToLinear(float dbValue) {
    return pow(10.0f, dbValue / 20.0f);
}

// Convert a compressor ratio (e.g. 4.0 for "4:1") to the negative dB/dB
// compression slope used in gain-computation formulas: -(1 - 1/ratio).
// Ratios <= 1 (no compression) yield a slope of 0.
inline float ratioToCompressionSlope(float ratio) {
    return (ratio > 1.0f) ? -(1.0f - 1.0f / ratio) : 0.0f;
}

inline float stepResponse(float target, float current, float alpha)
{
    return ((1 - alpha) * target + alpha * current);
}

// 2^x from + - * / only - no library maths - so it gives the same bits with every compiler and maths
// library. For values that steer decisions, such as when a grain starts: there a last-bit difference
// between two platforms' pow or exp2 adds up into a different output (clang, for one, turns
// pow(128, x) into exp2(7 * x), which rounds differently). About 1e-15 relative before the final
// rounding to float.
inline float exp2Portable(double x)
{
    const double whole = std::floor(x);
    const double y = (x - whole) * 0.69314718055994530942;   // the fraction of an octave, times ln 2: [0, ln 2)

    // e^y by its Taylor series in Horner form. No product feeds an addition directly (each is divided
    // first), so no compiler can fuse them into a multiply-add that rounds differently.
    double sum = 1.0;
    for (int k = 16; k >= 1; --k)
    {
        sum = 1.0 + sum * y / static_cast<double>(k);
    }

    return static_cast<float>(std::ldexp(sum, static_cast<int>(whole)));
}

// 4-point cubic interpolation at the read position index0 + frac (frac in
// [0, 1)) into a circular buffer of length bufferLength. index0 must already
// be wrapped into [0, bufferLength); only the -1/+1/+2 taps around it are
// wrapped here. A whole index plus a fraction keeps full precision anywhere in
// a long buffer, where a single float position is coarse (1/128 sample at 96000).
inline float cubicInterpolation(int index0, float frac, const float *buffer, int bufferLength)
{
    int indexMinus1  = index0 - 1;
    int indexPlus1   = index0 + 1;
    int indexPlus2   = index0 + 2;

    if (indexMinus1 < 0)            indexMinus1 += bufferLength;
    if (indexPlus1 >= bufferLength) indexPlus1  -= bufferLength;
    if (indexPlus2 >= bufferLength) indexPlus2  -= bufferLength;

    float yMinus1 = buffer[indexMinus1];
    float y0      = buffer[index0];
    float y1      = buffer[indexPlus1];
    float y2      = buffer[indexPlus2];

    float a0 = y2 - y1 - yMinus1 + y0;
    float a1 = yMinus1 - y0 - a0;
    float a2 = y1 - yMinus1;
    float a3 = y0;

    return ((a0 * frac + a1) * frac + a2) * frac + a3;
}

// 4-point cubic interpolation of a fractional read position into a circular
// buffer of length bufferLength. readIndex must already be wrapped into
// [0, bufferLength); only the -1/+1/+2 taps around it are wrapped here.
inline float cubicInterpolation(float readIndex, const float *buffer, int bufferLength)
{
    int index0 = static_cast<int>(floor(readIndex));
    return cubicInterpolation(index0, readIndex - static_cast<float>(index0), buffer, bufferLength);
}

// 2-point linear interpolation of a fractional read position into a circular
// buffer of length bufferLength. readIndex must already be wrapped into
// [0, bufferLength); only the +1 tap around it is wrapped here.
inline float linearInterpolation(float readIndex, const float *buffer, int bufferLength)
{
    int index0     = static_cast<int>(floor(readIndex));
    int indexPlus1 = index0 + 1;

    if (indexPlus1 >= bufferLength) indexPlus1 -= bufferLength;

    float frac = readIndex - static_cast<float>(index0);

    float y0 = buffer[index0];
    float y1 = buffer[indexPlus1];

    return y0 + frac * (y1 - y0);
}

#ifndef EPSILON
#define EPSILON 1e-6f
#endif

// Convert an attack/release TIME CONSTANT in milliseconds to the per-sample
// exponential smoothing coefficient: coeff = 1 - exp(-1 / (ms * Fs / 1000)).
// ms == 0 is the limit case (instantaneous): coeff = 1.
// Non-finite ms is rejected: NaN fails every comparison below and would give a NaN coefficient, and
// +infinity would give coeff = 0, freezing whatever smoother uses it.
inline REFCODE_ERROR msToAttackRelease(float ms, unsigned int Fs, float *res)
{
    REFCODE_ERROR ret = REFCODE_ERROR::NO_ERROR;
    if (res == nullptr)
    {
        ret = REFCODE_ERROR::NULL_PTR_ERROR;
    }
    else if (!std::isfinite(ms))
    {
        ret = REFCODE_ERROR::PARAMETER_ERROR;
    }
    else if (ms < -EPSILON)
    {
        ret = REFCODE_ERROR::PARAMETER_ERROR;

    }
    else if (Fs == 0)
    {
        ret = REFCODE_ERROR::PARAMETER_ERROR;
    }

    else if (fabs(ms) < EPSILON)
    {
        *res = 1.0f;
    }
    else
    {
        *res = 1.0f - static_cast<float>(exp(-1.0 / ((static_cast<double>(ms) * Fs) / 1000.0)));
    }
    return ret;
}

// Inverse of msToAttackRelease: convert a per-sample smoothing coefficient
// back to its equivalent time constant in milliseconds.
inline REFCODE_ERROR attackReleaseToMs(float coeff, unsigned int Fs, float *res)
{
    if (res == nullptr) return REFCODE_ERROR::NULL_PTR_ERROR;
    if (Fs == 0) return REFCODE_ERROR::PARAMETER_ERROR;
    if ((coeff <= 0.0f) || (coeff > 1.0f)) return REFCODE_ERROR::PARAMETER_ERROR;

    if (fabs(coeff - 1.0f) < EPSILON)
    {
        *res = 0.0f;
    }
    else
    {
        *res = -1000.0f / (Fs * logf(1.0f - coeff));
    }
    return REFCODE_ERROR::NO_ERROR;
}

inline bool isPow2(std::size_t n)
{
    return n && ((n & (n-1)) == 0);
}

#endif // CONVERSIONFN_H