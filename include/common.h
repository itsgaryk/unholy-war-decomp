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

/* A text that the game changes in place. Today's compilers put texts where that is not allowed. */
#ifdef PORT
#define WRITABLE_TEXT(text) ({ static char text_[] = text; text_; })
#else
#define WRITABLE_TEXT(text) (text)
#endif

#endif
