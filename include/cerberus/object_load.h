#ifndef OBJECT_LOAD_H
#define OBJECT_LOAD_H

#include "object.h"
#include "types.h"
#include "image_sheets.h"

/* One part of a model. */
typedef struct {
    u8 unk0[0xC];
    s32 data; /* offset from the model in the file; 0 and -1 mean none */
} ModelPart;

/* A model as loaded: six lists of parts, their offsets turned into addresses in place. */
typedef struct {
    s8 counts[6];
    u8 unk6[6];
    s32 groups[6];
} Model;

extern s32 g_imageBankKind;

void RelocateImageBankAs(s32 arg0, s32 arg1);
void RelocateObjectFile(Object *object, ImageBank *bank);
void RelocateModels(s32 *offsets, Model **models, s32 count);
Object *LoadNextObject(void);

#endif
