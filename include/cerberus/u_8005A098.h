#ifndef U_8005A098_H
#define U_8005A098_H

#include "object.h"

#include "u_8005C068.h"
#include "u_8009D0BC.h"

#define FADE_STEPS 15

extern u8 D_800DE9BD; /* steps left of the fade */
extern s16 D_800DE9BE;
extern s32 D_800DE9C0; /* colour faded to, 0 for none */
extern s32 D_800E03F4[];

/* Functions of other areas that no header declares yet. */
s32 func_80038CA0(void *text);
void func_800394C8(s32 a, s32 b, s32 c, s32 d, s32 e);
void func_8005DFAC(void);

void func_8005A21C(Object *object);
void func_8005A328(s32 a, s32 b, s32 c);
s32 func_8005A37C(u32 first, u32 second);
void func_8005AFEC(s32 colour);
void func_8005B010(void);
void func_8005BA58(void);
void func_8005BAC0(void);

/* A sound bank as loaded: the count, then the samples. */
typedef struct {
    u32 count;
    SfxSample samples[1];
} SampleTable;

extern SampleTable *D_800DE918;

/* The sample of a sound id, the first one if the id is out of range. */
static __inline__ SfxSample *SoundSample(Object *object)
{
    SampleTable *table = D_800DE918;

    if (table != NULL) {
        u32 id = (u32)object->unk60 & 0xFFF;

        if (id < table->count) {
            return &table->samples[id];
        }
        return &table->samples[0];
    }
    return NULL;
}

extern u8 D_800DDCF4[];
extern u8 D_8011BF38[];
extern s16 D_800DE9AC;

void func_8005B718(void);

#endif
