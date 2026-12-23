#include "common.h"
#include "u_8005240C.h"

Object *D_800DE8F0;

void func_8005240C(Object *object)
{
    object->nodeFlags &= ~NODE_FREE;
    object->next = D_800DE8F0;
    D_800DE8F0 = object;
}
