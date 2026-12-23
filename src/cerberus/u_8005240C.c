#include "common.h"
#include "u_8005240C.h"

Object *g_objectList;

void func_8005240C(Object *object)
{
    object->nodeFlags &= ~NODE_FREE;
    object->next = g_objectList;
    g_objectList = object;
}
