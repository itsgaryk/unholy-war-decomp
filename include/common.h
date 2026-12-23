#ifndef COMMON_H
#define COMMON_H

#include "types.h"
#include "include_asm.h"

/* For a small struct or array that was static in the original. The port links each variable at its
 * original address, for which its name has to be visible. */
#ifdef PORT
#define FILE_STATIC
#else
#define FILE_STATIC static
#endif

#endif
