#include "common.h"
#include "u_8005240C.h"

Object *g_objects;

void LinkObject(Object *object)
{
    object->nodeFlags &= ~NODE_FREE;
    object->next = g_objects;
    g_objects = object;
}
