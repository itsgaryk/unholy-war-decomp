#include "common.h"
#include "object_load.h"
#include "music_and_relocate.h"
#include "image_sheets.h"
#include "u_8005CCB0.h"
#include "package_file.h"

s32 g_imageBankKind;

void RelocateImageBankAs(s32 arg0, s32 arg1)
{
    if (arg1 == -1) {
        arg1 = g_imageBankKind;
    } else {
        g_imageBankKind = arg1;
    }
    RelocateImageBank(arg0, arg0, arg1);
}

void RelocateObjectFile(Object *object, ImageBank *bank)
{
    RelocateObject(object, bank);
}

/* Turns the offsets in a file of models into addresses. */
void RelocateModels(s32 *offsets, Model **models, s32 count)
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
Object *LoadNextObject(void)
{
    Object *object;

    if (GetFileSize(g_nextFile) > 0) {
        object = (Object *)(g_fileData + GetFileOffset(g_nextFile));
        object->nodeFlags |= 0x88;
        object->flags |= 6;
        RelocateObject(object, g_imageBank);
        if (object->unkC8 != NULL) {
            object->unkC8->unk54.word = g_gameSheets[0].id;
        }
    } else {
        object = NULL;
    }
    g_nextFile++;
    return object;
}
