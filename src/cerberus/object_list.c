#include "common.h"
#include "object_list.h"

Object *g_objectList;

void LinkObject(Object *object)
{
    object->nodeFlags &= ~NODE_FREE;
    object->next = g_objectList;
    g_objectList = object;
}
