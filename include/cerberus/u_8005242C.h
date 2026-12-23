#ifndef U_8005242C_H
#define U_8005242C_H

#include "object.h"
#include "u_8004D55C.h"

void func_8005242C(Object *object);
void func_80052454(Object *object, Object **from, Object **to);
void func_800526F0(Object **slot);

/* func_800526F0 inlined, as other units have it. */
static __inline__ void ReleaseObject(Object **slot)
{
    if (*slot != NULL) {
        func_800522EC(*slot, 15);
        (*slot)->unk91 = 11;
        *slot = NULL;
    }
}

#endif
