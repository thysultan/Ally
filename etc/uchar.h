// Local stand-in for <uchar.h>, which macOS does not ship.
// Found before the system headers because the build passes -Ietc.
// Provides the char32_t type used by etc/lib.c for U"..." strings.
#ifndef ALLY_UCHAR_H
#define ALLY_UCHAR_H
#include <stdint.h>
typedef uint_least32_t char32_t;
#endif
