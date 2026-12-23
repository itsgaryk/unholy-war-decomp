#include "common.h"
#include "u_8005240C.h"

Object *g_objectList;

void LinkObject(Object *object)
{
    object->nodeFlags &= ~NODE_FREE;
    object->next = g_objectList;
    g_objectList = object;
}
