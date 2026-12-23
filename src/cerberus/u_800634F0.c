#include "common.h"
#include "u_80034748.h"
#include "u_80038CA0.h"
#include "u_8003A648.h"
#include "u_8005BAE0.h"
#include "u_8005CCB0.h"
#include "u_80083BBC.h"
#include "u_80098270.h"
#include "u_800821EC.h"
#include "u_8009CC78.h"
#include "u_800539F8.h"
#include "u_800634F0.h"

/* Tells the player of one side which button picks a piece? */
static __inline__ void DrawHint(s32 side, s32 picture)
{
    if (side == 0) {
        func_80098270(XY(16, 16), 0, picture, 0);
    } else {
        func_80098270(XY(264, 16), 0, picture, 0);
    }
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800634F0", func_800634F0);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800634F0", func_8006409C);

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800634F0", func_80064680);
#else
/* What is left: the order of two instructions before the call at the end (2 words), and a local
 * that is not used. */
void func_80064680(SelectPanel *panel)
{
    SelectState *state = &D_800E06FC[panel->side];
    MapPos unused;

    if (state->unk02 == 0) {
        if (g_flags & 0xC00) {
            if (state->unk05 != 0) {
                DrawHint(panel->side, D_800E0600[0].id);
                return;
            }
        } else {
            state->unk05 = 0;
        }
        if (panel->visible > 0 || state->unk07 != 0) {
            panel->picture = D_800E0600[panel->portrait + 4].id;
            panel->value = state->values[state->current];
            func_8006409C(panel, state->unk07, 0, 0);
            if (panel->visible <= 0) {
                state->unk07--;
            } else if (state->unk07 < 20) {
                state->unk07++;
            }
        }
    }
}
#endif

__inline__ void func_800647E4(void)
{
    func_800401DC(D_800E07EC, 16);
    func_800401DC(D_800E086C, 16);
}

void func_8006481C(void)
{
    func_80040028(D_800E07EC, 16, (s32)D_800DE904->unkAC);
    func_80040028(D_800E086C, 16, (s32)D_800DE904->unkB0);
}

void func_80064870(void)
{
    func_800401DC(D_800E0600, 20);
    func_800401DC(D_800E06BC, 8);
    func_800351FC(D_800E06A0, 7);
    FREE_SOUNDS(D_800DE950);
    func_800647E4();
}

void func_800648F0(void)
{
    func_80040028(D_800E0600, 20, (s32)D_800DE904->unkA4);
    if (D_800E0600[2].id != 0) {
        ((Picture *)D_800E0600[2].id)->flags |= 0x400;
    }
    func_80040028(D_800E06BC, 8, (s32)D_800DE904->unkA8);
    func_80040028(D_800E07EC, 16, (s32)D_800DE904->unkAC);
    func_80040028(D_800E086C, 16, (s32)D_800DE904->unkB0);
    func_8003517C(D_800E06A0, 7, 0);
    D_800DE950 = func_8009D5A0((SfxBank *)(D_800DE944 + func_8009CED0(D_800DE91C++)));
}

Object *func_800649F4(s32 index)
{
    return func_80035204(D_800E06A0[index]);
}

s32 func_80064A28(void)
{
    return D_800E0600[2].id;
}

void func_80064A38(Object *object)
{
    WarriorData *data = object->data;
    Dasher *own = data->unk4C0;

    func_80056108(object, data);
    if (data->unk3F8 == 0) {
        if (own->state == 0) {
            func_80056DDC(object, data);
            if (data->unk474[2] != NULL) {
                own->object = data->unk474[2];
                own->state = 1;
                object->velocity.x = object->velocity.y = object->velocity.z = 0;
                data->mover.unk04 = -1;
                data->mover.unk10 = ~data->mover.unk10;
                if (data->mover.unk48 >= 0) {
                    data->mover.unk48 = 0;
                }
                data->mover.move = data->side->move;
                SET_MOVER_STEP(&data->mover);
                data->flags |= 0x100;
                data->mover.move.unk08 <<= 4;
                data->mover.move.unk10 <<= 4;
            }
        } else if (own->state == 1) {
            data->unk3D6 = 2;
            if ((object->flags & 0x40) || (data->flags & 0x20000) ||
                data->mover.effects[5].unk00 != NULL || data->mover.effects[2].unk00 != NULL) {
                own->object->timer = 1;
                own->object = NULL;
                own->state = 2;
                data->mover.unk10 = ~data->mover.unk10;
                data->mover.move.unk08 >>= 4;
                data->mover.move.unk10 >>= 4;
                data->flags &= ~0x100;
            }
        } else if (own->state == 2 && data->unk3D6 == 0) {
            own->state = 0;
        }
    }
    func_80056C10(object, data);
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800634F0", func_80064C80);

s32 func_80065754(Object *object, s32 event, void *arg)
{
    WarriorData *data;
    Dasher *own;

    if (object != NULL) {
        data = object->data;
        own = data->unk4C0;
    }
    switch (event) {
    case 0:
        if (arg == NULL) {
            func_800539F8(object, event, 0);
            D_801246DC[data->side->side] = func_80064A38;
            func_80098F48((u8 *)own, 0, 0x2C);
        } else {
            LinkedNode *node = arg;

            if (node->unk5D == 0) {
                node->next = own->nodes;
                own->nodes = node;
                own->nodeCount++;
            }
        }
        break;
    case 3:
    case 5:
        func_800539F8(object, event, arg);
        if (own->state == 1) {
            data->unk3D6 = 0;
            data->flags &= ~0x100;
            data->mover.move.unk08 >>= 4;
            data->mover.move.unk10 >>= 4;
            data->mover.unk10 = ~data->mover.unk10;
            own->object->timer = 1;
            own->object = NULL;
        }
        own->state = 0;
        break;
    case 6:
        if (own->state == 1) {
            return 0xFFFF0007;
        }
        if (own->state == 2) {
            return 0xFFFF000E;
        }
        return func_800539F8(object, event, arg);
    case 18:
        if (arg != NULL) {
            s32 sector;

            *(s32 *)arg = !(object->flags & 0x20) && object->ground != NULL &&
                                  (sector = OBJECT_SECTOR(object)) >= 0 &&
                                  (D_800DE988->level->sectors + sector)->flags << 24 < 0
                              ? 0
                              : 6;
        } else {
            return func_80064C80(object, data);
        }
        break;
    case 19:
        break;
    default:
        return func_800539F8(object, event, arg);
    }
    return -1;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800634F0", func_800659C0);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800634F0", func_80065D70);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800634F0", func_80066214);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800634F0", func_80067438);

void func_800678AC(WarriorData *data)
{
    Shrinker *own = data->unk4C0;
    Shrink *shrink = own->shrinks;
    s32 i;

    for (i = 0; i < 3; i++, shrink++) {
        s32 scale;

        switch (shrink->state) {
        case 0:
            if (data->unk474[1] != NULL) {
                shrink->total = data->unk474[1]->timer;
                data->unk474[1] = NULL;
                shrink->state = 1;
                shrink->time = shrink->total;
            }
            break;
        case 1:
            shrink->time--;
            scale = (shrink->time << 12) / shrink->total;
            scale = FixedMul(scale, scale, 12);
            scale = FixedMul(0xAAB, scale, 12) + 0x555;
            func_80038EB0(scale, scale);
            if (shrink->time == 0) {
                shrink->state = 2;
                shrink->time = shrink->total;
            }
            break;
        case 2:
            shrink->time--;
            scale = (shrink->time << 12) / shrink->total;
            scale = FixedMul(scale, scale, 12);
            scale = 0x1000 - scale;
            scale = FixedMul(0xAAB, scale, 12) + 0x555;
            func_80038EB0(scale, scale);
            if (shrink->time == 0) {
                shrink->state = 0;
            }
            break;
        }
    }
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800634F0", func_80067AC8);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800634F0", func_80068A44);

void func_80068F38(Object *object)
{
    WarriorData *data = object->data;

    func_80056108(object, data);
    func_80056DDC(object, data);
    func_800678AC(data);
    func_80056C10(object, data);
}

s32 func_80068F90(Object *object, Object *other)
{
    if (other->flags & 0x04000000) {
        if (object->ground != NULL) {
            s32 sector = OBJECT_SECTOR(object);

            if (sector >= 0 && other->ground != NULL) {
                s32 otherSector = OBJECT_SECTOR(other);

                if (otherSector >= 0) {
                    if (((D_800DE988->level->sectors + otherSector)->flags >> 3) == 0) {
                        if (D_800DE988->level->sectors[sector].unk00 ==
                                D_800DE988->level->sectors[otherSector].unk00 &&
                            ((object->flags & 0x20) ||
                             (u32)(object->position.y - other->position.y + 0x3000) <= 0x6000)) {
                            return 1;
                        }
                        return -1;
                    }
                }
            }
        }
    }
    return 0;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800634F0", func_80069148);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800634F0", func_8006A03C);

void func_8006A98C(Object *object)
{
    WarriorData *data = object->data;
    Carrier *own = data->unk4C0;

    func_80056108(object, data);
    if (data->unk3F8 == 0) {
        if (own->state == 0) {
            func_80056DDC(object, data);
            if (data->unk474[1] != NULL) {
                own->object = data->unk474[1];
                own->state = 1;
                object->velocity.x = object->velocity.y = object->velocity.z = 0;
                data->mover.unk04 = -1;
                data->mover.unk10 = ~data->mover.unk10;
                if (data->mover.unk48 >= 0) {
                    data->mover.unk48 = 0;
                }
                data->mover.move = data->side->move;
                SET_MOVER_STEP(&data->mover);
                data->flags |= 0x100;
                data->mover.move.unk08 <<= 4;
                data->mover.move.unk10 <<= 4;
            }
        } else if (own->state == 1) {
            data->unk3D6 = 2;
            if ((object->flags & 0x40) || (data->flags & 0x20000) ||
                data->mover.effects[5].unk00 != NULL || data->mover.effects[2].unk00 != NULL) {
                own->object->timer = 1;
                own->object = NULL;
                own->state = 2;
                data->unk3D6 = 60;
                data->mover.unk10 = ~data->mover.unk10;
                data->mover.move.unk08 >>= 4;
                data->mover.move.unk10 >>= 4;
                data->flags &= ~0x100;
            }
        } else if (own->state == 2 && data->unk3D6 == 0) {
            own->state = 0;
        }
    }
    func_80056C10(object, data);
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800634F0", func_8006ABDC);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800634F0", func_8006B7DC);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_800634F0", func_8006BC14);

void func_8006C1E8(void)
{
    if (D_8011BEB4.marks[0] != NULL || D_800DE914 == 0) {
        if (D_8011BEB0 != -1) {
            return;
        }
    } else {
        s32 i;

        for (i = 0; i < D_800DE914; i++) {
            Object *mark = func_8003DC44(D_8011C1C8.state.side + 1);

            if (mark != NULL) {
                Vec3 delta;
                s32 pitch;

                mark->flags |= 0x100;
                func_8003A700(&D_80123E3C[i], &delta);
                VEC_MIDDLE(&mark->position, &D_8011BEB4.from, &delta);
                VEC_SUBTRACT(&delta, &D_8011BEB4.from);
                pitch = -func_8005BE40(delta.y, D_800DE958->unk04) & 0xFFF;
                func_8009ED08(&mark->rotation, pitch, func_8005BD64(delta.z, delta.x));
                D_8011BEB4.marks[i] = mark;
            }
        }
    }
    D_8011BEB0 = func_8005CF68(D_800DE9B0, 15, -1, -1);
}

s32 func_8006C3CC(MapPos *from)
{
    s32 i;

    func_8003A700(from, &D_8011BEB4.from);
    D_800DE914 = 0;
    for (i = 0; i < 6; i++) {
        MapPos to;

        to.x = from->x + D_800C5F64[i].x;
        to.y = from->y + D_800C5F64[i].y;
        if (func_8003D2F4(&to) && func_8003BD90(from, (CellRef *)&to) &&
            func_8003CBEC(1 - D_8011C1C8.state.side, &to) != NO_UNIT &&
            func_8003A648(D_8011C1C8.state.side, D_8011BF0C[0]->character, (CellRef *)&to) == 0) {
            D_80123E3C[D_800DE914++] = to;
        }
    }
    return D_800DE914;
}
