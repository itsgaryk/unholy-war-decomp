#ifndef COMPARE_H
#define COMPARE_H

/* Two copies of the game's memory side by side, and names for addresses. */
#include "reference.h"

typedef struct {
    const u8 *ram;
    const u8 *scratchpad;
} Memory;

/* What the original's stack has used in the two memories. The port has its own stack. */
typedef struct {
    u32 stack;
    u32 stackEnd;
    u32 scratch;
    u32 scratchEnd;
} StackRange;

typedef struct {
    u32 address; /* of the word */
    u32 original;
    u32 port;
} Difference;

/* Finds the words that differ, up to max, and returns how many there are. Leaves out the stack, and
 * words that mean the same thing. */
s32 Compare_Memory(Memory original, Memory port, const StackRange *ranges, Difference *found, s32 max);
void Compare_Show(const Difference *difference);

/* Two different numbers may still be addresses of the same function, text or stack variable. */
s32 IsSameThing(u32 original, u32 port, u32 stack, u32 scratchStack, const u8 *originalRam);

#endif
