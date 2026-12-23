#ifndef MODEL_DRAW_H
#define MODEL_DRAW_H

#include "card_menu.h"
#include "scratch.h"
#include "render.h"
#include "sound_memory.h"

extern char g_slotTitleFormat[]; /* Name guessed. The format of a slot's title */
extern SfxBank *g_menuScreenSounds;
extern u8 *g_loadBuffer;

void OpenLoadMatchScreen(s32 player);
void OpenSaveMatchScreen(s32 player);

/* Functions of other areas. Their own headers give some of these other types. */
void ForgetLoadedFile(void);
s32 FindText(s32 key);
void FlushSfxQueue(void);
void QueueBankSfx(SfxBank *bank, s32 program);
void ReadControllers(s32 a);
void GetOpponentNames(s32 index, s32 *out);
s8 IsReadDone(void);
s32 GetFileOffset(s32 index);
s32 DrawString(s32 position, char *text, u32 style, SheetRef *sheet);

/* The members of ObjectNode for a sprite. */
typedef struct {
    u8 unk00[0x20];
    RotMatrix rotation;
    Vec3 position;
    u8 unk40[0x12];
    u16 flags;
    Material *material;
    s32 model;
    s16 width;
    s16 height;
    SVECTOR place; /* of its middle, in halves of its size */
} SpriteNode;

/* SpriteNode.flags; 0x180 is how many quarters it is turned */
#define SPRITE_FLAT_LIGHT 0x01 /* one colour for all of it */
#define SPRITE_TILTED 0x02

extern u32 g_spriteLight[4]; /* the light on a white sprite, the same for all in a scene */

#endif
