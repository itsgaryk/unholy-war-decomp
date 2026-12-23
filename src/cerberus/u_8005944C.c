#include "common.h"
#include "strategy.h"
#include "u_800539F8.h"
#include "u_8005944C.h"
#include "gte.h"
#include "u_8005A098.h"
#include "u_8005BAE0.h"
#include "u_8009CAB8.h"

void func_8005944C(void)
{
    s32 side;

    for (side = 0; side < 2; side++) {
        func_8005904C(side);
    }
}

void func_80059488(void)
{
    s32 i;

    for (i = 0; i < 6; i++) {
        if (D_800DE904->pickups[i].source != NULL) {
            D_800DE904->pickups[i].source = func_8009CBC0();
        }
    }
    D_801246FC = func_8005A21C;
    D_8011D66C = func_8005A2F0;
}

/* Throws a pickup from where the camera looks to an object. */
void func_80059524(Object *object)
{
    Object *pickup = func_800518CC(D_800DE904->pickups[0].source);
    s32 speed; /* first the distance to go: the match needs one variable for both */

    if (pickup != NULL) {
        pickup->unkC2 = -1;
        pickup->unk91 = 9;
        pickup->position = D_80124768.to;
        pickup->lastPosition = pickup->position;
        pickup->unk74 = pickup->unk76 = pickup->unk78 = pickup->unk7A = 0x180;
        pickup->velocity.x = object->position.x - pickup->position.x;
        pickup->velocity.y = object->position.y - pickup->position.y;
        pickup->velocity.z = object->position.z - pickup->position.z;
        speed = VEC_LENGTH(&pickup->velocity);
        pickup->timer = FixedMul(speed, 0x1000, 12);
        if (pickup->timer < 10) {
            pickup->timer = 10;
        } else if (pickup->timer > 60) {
            pickup->timer = 60;
        }
        pickup->heading = func_8005BD64(-pickup->velocity.z, -pickup->velocity.x);
        func_8009EB70(&pickup->rotation, pickup->heading + 0x800);
        speed = 0x1000000 / (pickup->timer << 12);
        VEC_SCALE(&pickup->velocity, &pickup->velocity, speed, 12);
        pickup->heading = 0x1000;
        pickup->flags |= 0x400;
    }
}

s32 func_80059800(SoundEmitter *emitter, Vec3 *position, s32 event)
{
    if (event == 0) {
        Vec3 offset;
        RotMatrix saved;

        offset.x = func_8005BAE0() % (emitter->unk54 * 2) - emitter->unk54;
        offset.y = func_8005BAE0() % (emitter->unk56 * 2) - emitter->unk56;
        offset.z = func_8005BAE0() % (emitter->unk58 * 2) - emitter->unk58;
        offset.x <<= 5;
        offset.y <<= 5;
        offset.z <<= 5;
        do {
            gte_ReadRotMatrix(&saved);
        } while (0);
        gte_SetRotMatrix(&emitter->rotation);
        ApplyRotMatrixLV((VECTOR *)&offset, (VECTOR *)position);
        gte_SetRotMatrix(&saved);
        VEC_ADD(position, position, &emitter->position);
    }
    return 1;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005944C", func_800599B8);

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005944C", func_80059DAC);
#else
/* What is left: the order of the last two blocks. */
s32 func_80059DAC(s32 slot)
{
    Object *object = func_800518CC(D_800DE904->pickups[slot].source);

    if (object == NULL) {
        return 0;
    }
        if (object->unkC8 != NULL) {
            object->unkC8->flags &= ~NODE_VISIBLE;
        }
        object->unkC2 = slot;
        object->flags |= 0x520;
        object->timer = D_800DE904->pickups[slot].lifetime * 30;
        object->unk91 = 9;
        object->unk92 = 5;
        if (func_800599B8(object, 0x13, slot)) {
            object->position.y += 0x6000;
            object->lastPosition = object->position;
            object->unk74 = object->unk76 = object->unk78 = object->unk7A = 0x180;
            func_80059524(object);
            func_8005CBDC(D_800DE950, 0);
            return 1;
        }
        object->nodeFlags |= NODE_DELETE | NODE_VISIBLE;
    return 0;
}
#endif

s32 func_80059EF4(Object *object)
{
    return object->unkC2;
}

void func_80059F00(void)
{
    PickupSlot *slot;
    s32 i;
    s32 timer;

    if (D_800DE904 != NULL) {
        slot = &D_800DE904->pickups[1];
        if (D_800DE904->pickups[0].lifetime != 0) {
            i = 5;
            if (g_unkBA == -1) {
                do {
                    if (slot->lifetime != 0) {
                        slot->timer = (slot->delay + func_8005BAE0() % slot->spread) * 30;
                    }
                    slot++;
                } while (--i != 0);
            } else {
                do {
                    if (slot->lifetime != 0 && --slot->timer == 0) {
                        if (!(s8)func_80059DAC(slot - D_800DE904->pickups)) {
                            slot->timer = 1;
                        } else {
                            slot->timer = (slot->delay + func_8005BAE0() % slot->spread + slot->lifetime) * 30;
                        }
                    }
                    slot++;
                } while (--i != 0);
            }
        }
    }
}
