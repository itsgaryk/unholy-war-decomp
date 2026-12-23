#include "common.h"
#include "u_8005A098.h"
#include "u_8004CF94.h"
#include "u_80037384.h"
#include "u_8009D798.h"
#include "u_800386AC.h"
#include "u_80098270.h"
#include "u_8007EC44.h"
#include "u_8005E2E4.h"

s8 D_800DE77C;
SoundEmitter *D_800DE780;
s16 D_800DE784;
s16 D_800DE786;
u8 D_800DE9BC;

void func_8005A098(Object *object, s32 time, Object *by)
{
    PickupSlot *slot = &D_800DE904->pickups[object->unkC2];
    ObjectNode *part;

    if (by->flags & 0x10) {
        func_8005CBDC(D_800DE950, 1);
    }
    if ((object->timer = time) != 0) {
        if (by->unk92 == 1) {
            part = (ObjectNode *)by;
        } else {
            for (part = by->children; part != NULL; part = part->next) {
                if ((*(s32 *)&part->kind & 0x81FF) == 6) {
                    break;
                }
            }
        }
        object->unk92 = 0;
        func_80051EFC(object, by, part, 0);
        if (object->unkC8 != NULL) {
            object->unkC8->flags |= NODE_VISIBLE;
        }
    }
    slot->timer = (slot->delay + func_8005BAE0() % slot->spread) * 30;
    D_8011DCC4[D_800DE8C4++] = func_8005A37C('0', object->unkC2 + '0') | 0x4000;
}

void func_8005A21C(Object *object)
{
    Object *holder = object->unk4C;

    if (holder != NULL && holder->unk93 == 1) {
        object->timer = 0;
    } else if (!(g_flags & 0x80) || object->unkC2 == -1) {
        object->timer--;
    }
    if (object->timer <= 0 || (g_flags & 0x1200)
        || ((g_flags & 0x80) && func_80038850())) {
        object->unk91 = 0;
        object->nodeFlags |= NODE_DELETE;
    }
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005A098", func_8005A2F0);
#else
/* What is left: 12 of 14 words, registers only: the original copies the second argument to $a2 and builds its constant in $a1. */
s32 func_8005A2F0(s32 unused, Object *object)
{
    if (object->unk50 != 3 || object->unk53 != 0x13) {
        return 0;
    }
    return (s32)object->unk60 >> 31;
}
#endif

void func_8005A328(s32 a, s32 b, s32 c)
{
    if (D_800DE77C < 40) {
        D_800E03F4[D_800DE77C++] = a | ((b + 1) << 12) | (c << 24);
    }
}

/* Turns a letter or digit into its place among the 62 of them. */
static __inline__ s32 ToDigit(u32 *c)
{
    if (*c - '0' < 10) {
        *c -= '0';
    } else if (*c - 'a' < 26) {
        *c -= 'a' - 10;
    } else if (*c - 'A' < 26) {
        *c -= 'A' - 36;
    } else {
        return -1;
    }
    return 0;
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005A098", func_8005A37C);
#else
/* What is left: the original keeps both arguments on the stack (an address is taken, probably by an inline function converting one character in place), and shares one return -1. */
s32 func_8005A37C(u32 first, u32 second)
{
    if (first == '_' || second == '_') {
        return 0;
    }
    if (ToDigit(&first) == -1 || ToDigit(&second) == -1) {
        return -1;
    }
    return first * 62 + second + 1;
}
#endif

s8 func_8005A444(s32 *ids, s32 count)
{
    s8 known = D_800DE77C;
    s8 result;
    s32 i;
    s32 left;
    s32 id;
    s32 found;
    s32 *entry;

    if (known != 0) {
        result = 0;
        for (i = 0; i < count; i++, ids++) {
            id = *ids & 0xFFF;
            if (id != 0) {
                *ids = id;
                left = known;
                entry = D_800E03F4;
                do {
                    found = *entry++;
                    if (id == (found & 0xFFF)) {
                        *ids = found;
                        result = 1;
                        break;
                    }
                } while (--left != 0);
            }
        }
        return result;
    }
    return 0;
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005A098", func_8005A4E4);
#else
/* What is left: registers only. */
void func_8005A4E4(SoundEmitter *emitter)
{
    SfxSample *sample = SoundSample(emitter);
    s32 voice = emitter->voice;

    emitter->voice = (func_8005C72C(sample, (voice >> 16) & 0x3FFF, (voice >> 8) & 0xFF, sample->frequency,
                          &emitter->position, emitter->unk5A << 5, voice & 0xFF, 1, 1) & 0xFF) | (emitter->voice & ~0xFF);
}
#endif

__inline__ void func_8005A5A4(SoundEmitter *emitter)
{
    u32 voice = (u8)emitter->voice;

    if ((s8)func_8005C32C(SoundSample(emitter), voice)) {
        func_8009D450(voice);
    }
    emitter->voice |= 0xFF;
}

void func_8005A640(void)
{
    SoundEmitter *emitter;
    SoundEmitter *next;
    s32 voice;

    for (emitter = D_800DE780; emitter != NULL; emitter = next) {
        next = emitter->next;
        do {
        if (emitter->unk53 == 10 && ((emitter->sound >> 16) & 0xFF) == 0 && (emitter->sound + 0x1000000) >> 24 == 1) {
            voice = (u8)emitter->voice;
            if (voice < 8) {
                func_8005A5A4(emitter);
            }
        }
        D_800DE780 = emitter->next;
        emitter->next = NOT_LISTED;
        } while (0);
    }
}

void func_8005A74C(SoundEmitter *emitter, s32 time)
{
    if (time == 0) {
        emitter->unk5C = 0;
        if (emitter->next == NOT_LISTED) {
            emitter->next = D_800DE780;
            D_800DE780 = emitter;
        }
    } else if (time < 0) {
        if (emitter->unk53 != 10 || ((emitter->voice >> 16) & 0x3FFF)) {
            emitter->unk52 &= ~1;
        }
        if (((emitter->sound >> 12) & 0xF) != 1 || (emitter->flags & 0x81) || (emitter->unk52 & 1)) {
            emitter->unk5C = 0xFFFF0000;
        } else if (D_800DE988->unk52 & 1) {
            emitter->unk5C = 0;
            if (emitter->next == NOT_LISTED) {
                emitter->next = D_800DE780;
                D_800DE780 = emitter;
            }
        }
        emitter->unk52 &= ~0x40;
    } else {
        func_8004CF94((s32)emitter, time);
    }
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005A098", func_8005A864);

void func_8005AFEC(s32 colour)
{
    D_800DE9BD = FADE_STEPS;
    D_800DE9C0 = colour;
    D_800DE9BC = 2;
}

void func_8005B010(void)
{
    if (D_800DE9BD != 0) {
        D_800DE9BD--;
        D_800DE9BE = (D_800DE9BD << 12) / FADE_STEPS;
        if (D_800DE9C0 == 0) {
            func_80098B2C(0, 0xF00140, D_800DE9BE | 0x30000, 0xFFFFFF);
        } else {
            func_80098B2C(0, 0xF00140, D_800DE9BE | 0x20000, D_800DE9C0);
        }
    } else {
        D_800DE9BC = 0;
    }
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005A098", func_8005B0D4);

void func_8005B718(void)
{
    s32 x;

    func_80098D6C(0);
    if (D_800DE784 == 0) {
        D_800DE786 = func_8005CF68(D_800DE8BC, 2, -1, -1);
    }
    if (++D_800DE784 < 30) {
        x = D_800DE784 * 260 / 30 - 100;
    } else {
        x = 160;
    }
    func_8009D7E8();
    func_800986F0((x & 0xFFFF) | 0x780000, (s32)D_800DDCF4, 1, (s32)D_8011BF38);
    if (D_800DE784 >= 31) {
        if (D_800DE784 < 60) {
            x = -((D_800DE784 - 30) * 260) / 30 + 420;
        } else {
            x = 160;
        }
        func_800986F0((x & 0xFFFF) | 0x840000, func_80038504(D_800DE9AC), 1, (s32)D_8011BF38);
    }
}

void func_8005B874(void)
{
    s32 i;
    Camera *window;

    for (i = 0, window = D_80124764; i < 1; i++, window++) {
        D_800DDD58 = (TextWindow *)window;
        if (D_800DE9BC == 3) {
            func_80099834(D_800DE9BE);
        } else if (window->unkD0 != NULL) {
            window->unkD0(window);
        }
        if (g_flags & 0x10000) {
            if (!(g_flags & 0x40000)) {
                func_8005B718();
            }
        } else {
            if (!(g_flags & 0x40000)) {
                D_800DE784 = 0;
                if (D_800DE786 != -1) {
                    func_8005D0C8(D_800DE8BC, 2, D_800DE786);
                    D_800DE786 = -1;
                }
            }
            if (window->unkCC != NULL) {
                window->unkCC(window);
            }
        }
        if (D_800DE9BC == 2) {
            if (D_800DE9BD != 0) {
                D_800DE9BD--;
                D_800DE9BE = (D_800DE9BD << 12) / FADE_STEPS;
                if (D_800DE9C0 == 0) {
                    func_80098B2C(0, 240 << 16 | 320, D_800DE9BE | 0x30000, 0xFFFFFF);
                } else {
                    func_80098B2C(0, 240 << 16 | 320, D_800DE9BE | 0x20000, D_800DE9C0);
                }
            } else {
                D_800DE9BC = 0;
            }
        }
    }
}

void func_8005BA58(void)
{
    s32 first;

    func_800394C8(0, 0, -1, -1, 0);
    first = func_80038CA0(&D_800DE988->unkA8);
    func_80098E50(first, func_80038CA0(&D_800DE988->unkB0));
}

void func_8005BAC0(void)
{
    func_8005DFAC();
}
