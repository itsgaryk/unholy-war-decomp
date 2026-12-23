#ifndef FONT_H
#define FONT_H

#include "image_sheets.h"
#include "u_8009B4E0.h"

/* Has the image of a font show a character, the first one for those the font doesn't have. */
#define SET_CHARACTER(image, characters, c)                 \
    if ((c) - ' ' < 0x5BU) {                                \
        (image)->at.frame = (characters)[(c) - ' '];        \
    } else {                                                \
        (image)->at.frame = (characters)[0];                \
    }                                                       \
    MakeImageSprite((BankImage *)(image))

/* Finds the image that a sheet draws with and the frames of its last part. The do-while is needed
 * to match DrawString; the original was probably a macro here. */
static inline void GetFont(SheetRef *sheet, DrawnImage **image, BankFrame **frames)
{
    s32 part;

    do {
        *image = (DrawnImage *)sheet->id;
        part = sheet->parts[*(u8 *)&sheet->parts[-1] - 1];
        *frames = g_imageBanks[part & 7]->entries[(part >> 3) & 0x1FF].frames;
    } while (0);
}

#endif
