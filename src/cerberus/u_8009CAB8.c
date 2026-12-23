#include "common.h"
#include "u_8009CAB8.h"
#include "u_8009A3DC.h"
#include "u_80040028.h"
#include "u_8005CCB0.h"
#include "u_8009CC78.h"

s32 D_800DE870;

void func_8009CAB8(s32 arg0, s32 arg1)
{
    if (arg1 == -1) {
        arg1 = D_800DE870;
    } else {
        D_800DE870 = arg1;
    }
    func_8009B4E0(arg0, arg0, arg1);
}

void func_8009CAF4(Object *object, ImageBank *bank)
{
    func_8009B180(object, bank);
}

/* Turns the offsets in a file of models into addresses. */
void func_8009CB14(s32 *offsets, Model **models, s32 count)
{
    s32 *offset = offsets;
    Model *model;
    ModelPart *part;
    s32 i;
    s32 n;

    do {
        if (*offset != 0) {
            model = (Model *)((u8 *)offsets + *offset);
            for (i = 0; i < 6; i++) {
                n = model->counts[i];
                if (n != 0) {
                    part = (ModelPart *)((u8 *)model + model->groups[i]);
                    model->groups[i] = (s32)part;
                    do {
                        if (part->data != 0) {
                            if (part->data != -1) {
                                part->data = (s32)model + part->data;
                            }
                        }
                        part++;
                    } while (--n != 0);
                }
            }
        } else {
            model = NULL;
        }
        *models = model;
        models++;
        offset++;
    } while (--count != 0);
}

/* Loads the next object of the package, if it has one. */
Object *func_8009CBC0(void)
{
    Object *object;

    if (func_8009CEB8(D_800DE91C) > 0) {
        object = (Object *)(D_800DE944 + func_8009CED0(D_800DE91C));
        object->nodeFlags |= 0x88;
        object->flags |= 6;
        func_8009B180(object, D_800DE920);
        if (object->unkC8 != NULL) {
            object->unkC8->unk54.word = D_8011D62C[0].id;
        }
    } else {
        object = NULL;
    }
    D_800DE91C++;
    return object;
}
