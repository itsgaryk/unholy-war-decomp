#ifndef PICTURE_CHOICE_H
#define PICTURE_CHOICE_H

#include "types.h"

extern s8 g_choiceOffersAll;
extern s8 g_choicePort;
extern s8 g_choiceIndex;
extern u8 *g_choicePicture;

void StartPictureChoice(s32 index, s32 next);

#endif
