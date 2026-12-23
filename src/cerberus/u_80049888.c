#include "common.h"
#include "u_80049888.h"
#include "u_8004D55C.h"

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80049888", func_80049888);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80049888", func_80049C44);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80049888", func_8004B644);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80049888", func_8004BAA8);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80049888", func_8004C084);

void func_8004C7E8(Object *object, Vec3 *step)
{
    HitSphere *sphere = object->spheres;
    Vec3 size;
    Vec3 offset;
    s8 flat;

    if (sphere == NULL) {
        object->lastPosition = object->position;
        return;
    }
    if (!(sphere->flags & 0x40)) {
        do {
            sphere->step = *step;
            VEC_ADD(&sphere->position, &sphere->position, &sphere->step);
            sphere = sphere->next;
        } while (sphere != NULL);
        VEC_ADD(&object->lastPosition, &object->lastPosition, step);
        return;
    }
    flat = 1;
    sphere->flags &= ~0x40;
    size.x = size.y = size.z = 0;
    do {
        VEC_ADD(&sphere->step, &sphere->step, step);
        VEC_ADD(&sphere->position, &sphere->position, step);
        offset.x = sphere->position.x - object->position.x;
        offset.y = sphere->position.y - object->position.y;
        offset.z = sphere->position.z - object->position.z;
        if (offset.x < 0) {
            offset.x = -offset.x;
        }
        offset.x += sphere->radius;
        if (offset.x > size.x) {
            size.x = offset.x;
        }
        if (offset.y != 0) {
            flat = 0;
            if (offset.y < 0) {
                offset.y = -offset.y;
            }
        }
        offset.y += sphere->radius;
        if (offset.y > size.y) {
            size.y = offset.y;
        }
        if (offset.z < 0) {
            offset.z = -offset.z;
        }
        offset.z += sphere->radius;
        if (offset.z > size.z) {
            size.z = offset.z;
        }
        sphere = sphere->next;
    } while (sphere != NULL);
    object->lastPosition = object->position;
    object->unk74 = size.x >> 5;
    if (!flat) {
        size.y >>= 1;
        object->lastPosition.y += size.y;
    }
    object->unk76 = size.y >> 5;
    object->unk78 = size.z >> 5;
    object->unk7A = func_8003524C(size.x, size.y, size.z) >> 5;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_80049888", func_8004CAE8);
