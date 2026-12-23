#include "common.h"
#include "u_8005A098.h"
#include "u_8004CF94.h"
#include "u_80037384.h"
#include "u_8009D798.h"
#include "u_800386AC.h"
#include "u_80098270.h"
#include "u_8007EC44.h"
#include "u_8005E2E4.h"
#include "u_80087CCC.h"
#include "u_8009A3DC.h"
#include "u_80038560.h"
#include "u_80082498.h"
#include "u_8008ACB0.h"
#include "u_8006082C.h"
#include "u_800539F8.h"
#include "u_8006F3AC.h"
#include "u_8005944C.h"
#include "u_8009C55C.h"
#include "u_80038CA0.h"
#include "u_8002F7F4.h"

/* The three functions before this file, from the address in its name on, are in u_8005944C.c: they
 * do not reach D_800DE8C4 through $gp. */
s8 D_800DE77C;
s8 D_800DE8C4;
SoundEmitter *D_800DE780;
s16 D_800DE784;
s16 D_800DE786;
u8 D_800DE9BC;

__inline__ void func_8005A328(s32 a, s32 b, s32 c)
{
    if (D_800DE77C < 40) {
        D_800E03F4[D_800DE77C++] = a | ((b + 1) << 12) | (c << 24);
    }
}

/* Turns a letter or digit into its place among the 62 of them. c is the address of a variable. */
#define TO_DIGIT(c) \
    do { \
        if (*(c) - '0' < 10) { \
            *(c) -= '0'; \
        } else if (*(c) - 'a' < 26) { \
            *(c) -= 'a' - 10; \
        } else if (*(c) - 'A' < 26) { \
            *(c) -= 'A' - 36; \
        } else { \
            return -1; \
        } \
    } while (0)

s32 func_8005A37C(u32 first, u32 second)
{
    if (first == '_' || second == '_') {
        return 0;
    }
    TO_DIGIT(&first);
    TO_DIGIT(&second);
    return first * 62 + second + 1;
}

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

__inline__ void func_8005A4E4(SoundEmitter *emitter)
{
    SfxSample *sample = SoundSample(emitter);
    s32 voice = emitter->voice;
    s32 channel;

    channel = func_8005C72C(sample, (voice >> 16) & 0x3FFF, (voice >> 8) & 0xFF, sample->frequency,
                            &emitter->position, emitter->unk5A << 5, voice & 0xFF, 1, 1) &
              0xFF;
    emitter->voice = (emitter->voice & ~0xFF) | channel;
}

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

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8005A098", func_8005A864);
#else
/* What is left: 19 words, all one swap: volume should be in $s3 and sample in $s4. In greg.sh volume
 * has 30 references over 70 instructions and sample 10 over 17: volume needs 2 instructions less or
 * sample one more. The `do { } while (0)` around the sound that stops gives the right registers there
 * (a macro shared with func_8005A640?). About 900 forms of the volume and pitch steps were tried. */
void func_8005A864(void)
{
    SoundEmitter *emitter;
    SoundEmitter *next;
    SoundEmitter *previous;

    if (D_800DE8C4 != 0) {
        s32 *id = D_8011DCC4;
        s32 count = D_800DE8C4;

        do {
            D_800E03F4[D_800DE77C++] = *id++;
        } while (--count != 0);
        D_800DE8C4 = 0;
    }
    for (emitter = (SoundEmitter *)D_800DE988->unk84; emitter != NULL; emitter = next) {
        HitSphere sphere;
        SoundEmitter *other;
        s8 changed;

        next = emitter->unk00;
        if (!(!(emitter->flags & 0x81) && !(emitter->unk52 & 1))) {
            continue;
        }
        while (next != NULL && (next->flags & 0x81) && (next->unk52 & 1)) {
            next = next->unk00;
        }
        changed = (emitter->unk52 >> 6) & 1;
        emitter->unk52 &= ~0x40;
        sphere.position = emitter->position;
        sphere.radius = emitter->unk5A << 5;
        for (other = D_800DE988->unk68[4]; other != NULL; other = other->unk00) {
            if (other->flags & 0x81) {
                continue;
            }
            if (!(other->unk52 & 1)) {
                s8 otherChanged = (other->unk52 >> 6) & 1;

                if (next == NULL) {
                    other->unk52 &= ~0x40;
                }
                if (changed || otherChanged) {
                    s32 reach = sphere.radius + (other->unk5A << 5) + 0x5000;

                    if (IS_WITHIN(&sphere.position, &other->position, reach)) {
                        Vec3 step;

                        step.x = emitter->unk40.x - other->unk40.x;
                        step.y = emitter->unk40.y - other->unk40.y;
                        step.z = emitter->unk40.z - other->unk40.z;
                        if (func_80048364(&sphere, (Object *)other, &step, &reach, NULL)) {
                            other->unk5C = 0;
                            if (other->next == NOT_LISTED) {
                                other->next = D_800DE780;
                                D_800DE780 = other;
                            }
                            other->unk52 &= ~0x40;
                        }
                    }
                }
            }
        }
    }
    previous = NULL;
    for (emitter = D_800DE780; emitter != NULL; emitter = next) {
        s32 wait = emitter->unk5C;
        s32 repeats = wait >> 16;

        next = emitter->next;
        if (repeats < 0) {
            do {
                if (emitter->unk53 == 10 && ((emitter->sound >> 16) & 0xFF) == 0 &&
                    (emitter->sound + 0x1000000) >> 24 == 1) {
                    s32 voice = (u8)emitter->voice;

                    if (voice < 8) {
                        func_8005A5A4(emitter);
                    }
                }
            } while (0);
            if (previous == NULL) {
                D_800DE780 = emitter->next;
            } else {
                previous->next = emitter->next;
            }
            emitter->next = NOT_LISTED;
        } else {
            if (repeats-- != 0) {
finish:
                if (repeats == 0 && (emitter->unk52 & 1)) {
                    if (((emitter->sound >> 12) & 0xF) != 1 || (emitter->flags & 1)) {
                        repeats = -1;
                        emitter->unk52 |= 0x40;
                    }
                    emitter->unk52 &= ~1;
                }
                emitter->unk5C = repeats << 16;
            } else {
                if (!(emitter->unk52 & 1)) {
                    wait = (emitter->sound >> 16) & 0xFF;
                    if ((emitter->unk52 & 2) && wait != 0) {
                        wait = func_8005BAE0() % (wait * 15);
                        if (wait != 0) {
                            repeats = 0;
                            goto finish;
                        }
                    }
                    emitter->unk52 |= 1;
                }
                if (wait-- != 0) {
                    emitter->unk5C = wait;
                } else {
                    u32 sound = emitter->sound;

                    repeats = ((sound + 0x1000000) >> 24) - 1;
                    if (emitter->unk53 != 10) {
                        func_8005A328(sound & 0xFFF, emitter->unk53, ((sound >> 12) & 0xF) - 1);
                    } else if (repeats == 0 && ((sound >> 16) & 0xFF) == 0) {
                        func_8005A4E4(emitter);
                    } else {
                        s32 volume = (emitter->voice >> 16) & 0x3FFF;

                        if (volume != 0) {
                            s32 level;
                            s32 pan;

                            if (emitter->voice & 0x40000000) {
                                s32 half = ((volume - 1) & 0xFFF) >> 1;

                                if (half != 0) {
                                    volume -= func_8005BAE0() % half;
                                }
                            }
                            pan = (emitter->voice >> 8) & 0xFF;
                            if (pan == 0) {
                                func_8005C384(&emitter->position, emitter->unk5A << 5,
                                              volume > 0x1000 ? &level : NULL, &pan);
                                if (volume > 0x1000) {
                                    if (volume > 0x2000) {
                                        volume -= 0x1000;
                                        pan = 5;
                                    }
                                    volume = (level * (volume - 0x1000)) >> 12;
                                }
                            }
                            volume = (volume * D_800C9FB0) >> 12;
                            if (volume != 0) {
                                SfxSample *sample = SoundSample(emitter);
                                u32 frequency = 0;

                                if (emitter->voice < 0) {
                                    u32 quarter;

                                    frequency = sample->frequency;
                                    quarter = frequency >> 2;
                                    if (quarter != 0) {
                                        frequency += func_8005BAE0() % quarter - (frequency >> 3);
                                    }
                                }
                                func_8005C068(sample, NULL, frequency, volume, pan, 1);
                            }
                        }
                    }
                    goto finish;
                }
            }
            previous = emitter;
        }
    }
}
#endif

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

/* One turn of the main loop: runs what the game's flags ask for, or a frame of the fight. */
void func_8005B0D4(void)
{
    if ((s8)func_8005E2E4()) {
        func_8005CA00();
        return;
    }
    D_800DE77C = 0;
    if (g_flags2 & 0x100000) {
        func_80088104();
        return;
    }
    if ((g_flags2 & 0x280000) == 0x80000) {
        func_80088050();
        return;
    }
    if (g_flags2 & 0x180000C) {
        if (g_flags2 & 0x800004) {
            func_8009646C();
        } else if (g_flags2 & 0x1000008) {
            func_80095D20();
        }
        g_flags2 &= ~0x1800000;
        return;
    }
    if (g_flags2 & 0x1800) {
        func_8008E360(2);
        g_flags2 &= ~0x1000;
        return;
    }
    if (g_flags & 0x10000000) {
        func_8009A58C();
        func_80037710(0);
        g_flags &= ~0x10000000;
        func_80038560();
        g_flags |= 0x10040;
    }
    if (g_flags & 0x400000) {
        func_8003EBC8();
    } else if (g_flags & 0x800000) {
        func_8003E730();
    }
    if (D_800DE9BC == 1) {
        func_800992E4();
        func_80099834(0x1000);
        if (D_800DE9C0 == 0) {
            func_80098B2C(0, 0xF00140, D_800DE9BE | 0x30000, 0xFFFFFF);
        } else {
            func_80098B2C(0, 0xF00140, D_800DE9BE | 0x20000, D_800DE9C0);
        }
        func_800993E4();
        return;
    }
    if (g_flags & 0x40) {
        func_80034480();
        g_flags &= 0xDDFFFFBD;
        func_8003427C();
        if (g_flags & 0x8000) {
            func_80037710(0);
            func_8005DB14();
        }
    }
    if (g_flags2 & 0x200000) {
        func_80082D90();
        return;
    }
    if (g_flags2 & 0x60000) {
        func_8008310C();
    } else if ((g_flags & 0x8000) && (s8)func_8008DDAC()) {
        return;
    }
    if ((g_flags & 0x8000000) && (s8)func_8008DFC8()) {
        return;
    }
    if (g_flags & 0x10000) {
        func_8003427C();
        if ((s8)func_8003856C(D_800DE9AC) && !(g_flags & 0x400000)) {
            if (D_800DE9AC >= 200) {
                g_flags = (g_flags | 2) & ~0x40000;
            } else if (D_800DE9AC >= 100 && D_800DE9AC < 200) {
                g_flags |= 0x2000000;
            }
            g_flags = (g_flags | 0x1020) & 0xFFFEDFFF;
            D_800DE9B4->unk52 &= ~1;
            if (D_800DDD30 != 0 && !(g_flags & 0x40002)) {
                func_80031210(0);
                D_800DE9BD = FADE_STEPS;
                D_800DE9C0 = 0;
                D_800DE9BC = 2;
            }
            if (g_flags & 0x8000000) {
                func_80060898();
            }
        }
    } else if ((g_flags & 0x1000000) && (s8)func_80058524()) {
        func_80031210(0);
        g_flags = (g_flags & ~0x1000000) | 0x20;
    }
    if (g_flags & 0x20) {
        D_800DE988 = D_800DE9B4;
        func_80034544();
        D_80124830 = func_8005BAC0;
        D_80124834 = func_8005BA58;
        g_flags &= ~0x20;
    }
    STACK_TO_SCRATCHPAD();
    func_80033848();
    STACK_FROM_SCRATCHPAD();
    func_8005A864();
    func_80038F14();
    func_8005CA00();
    func_80021CC8();
    g_time++;
    if (!(g_flags & 0x49C1BEE0) && !(g_flags2 & 0x7C0000)) {
        if (g_flags & 2) {
            func_8006F3AC();
        } else if (!(g_flags & 0x4000) && D_800DDD30 != 0) {
            func_80059F00();
            if (g_unkBA >= -1) {
                g_unkBA--;
            }
        }
    }
}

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
        D_800DDD58 = window;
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

    func_800394C8(NULL, 0, -1, -1, NULL);
    first = func_80038CA0(&D_800DE988->unkA8);
    func_80098E50(first, func_80038CA0(&D_800DE988->unkB0));
}

void func_8005BAC0(void)
{
    func_8005DFAC();
}
