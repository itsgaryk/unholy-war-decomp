#ifndef U_8004CF94_H
#define U_8004CF94_H

#include "types.h"

#define PAIR_LIST_LENGTH 12

typedef struct {
    s32 first;
    s32 second;
} Pair;

extern Pair D_800E01C4[PAIR_LIST_LENGTH];
extern s32 D_800DE770; /* entries in D_800E01C4 */

void func_8004CF94(s32 first, s32 second);

#endif
