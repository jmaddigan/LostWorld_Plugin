#ifndef REFCODE_UTILS_H
#define REFCODE_UTILS_H

#include <cstdint>

#define REFCODE_VERSION_MAJOR 0
#define REFCODE_VERSION_MINOR 0
#define REFCODE_VERSION_PATCH 1

enum class MODULE_ERROR : std::uint32_t {
    NO_ERROR = 0,
    SIZE_ERROR,
    CONFIG_ERROR,
    MODULEID_ERROR,
    PARAMID_ERROR,
    PARAMETER_ERROR,
    NULL_PTR_ERROR,
    INPUT_WAV_ERROR,
    OUTPUT_WAV_ERROR,
    SCRATCH_BUFFER_ERROR
    // Make full list of error codes
};

#define LEFT_CHANNEL  0
#define RIGHT_CHANNEL 1

#define ON        1
#define OFF       0

#if ! defined (TRUE)
#define TRUE  1
#endif
#if ! defined (FALSE)
#define FALSE  0
#endif

#endif //REFCODE_UTILS_H