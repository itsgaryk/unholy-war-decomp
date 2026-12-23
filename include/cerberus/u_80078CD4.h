#ifndef U_80078CD4_H
#define U_80078CD4_H

#include "types.h"
#include "u_8005E2E4.h"

/* Guess: one cell of the strategy map. */
typedef struct {
    u8 unk00[0x16];
    s16 flags;
} MapPiece;

typedef struct {
    u8 unk00[5];
    s8 terrain;
    u8 unk06[2];
    s32 unk08;
    MapPiece *pieces[2];
    u8 unk14[0x14];
} MapCell;

typedef struct {
    u8 unk00[4];
    u32 unk04; /* shifted right by 5 it goes into Object.unk74 to unk7A */
    u8 unk08[0x14];
    s32 width;
    s32 height;
} Map;

/* A position on the map, with what stands there. */
typedef struct CellRef {
    s16 x;
    s16 y;
    s32 unk04;
    MapPiece *pieces[2];
} CellRef;

typedef MapCell MapColumn[20];

extern Map *D_800DE958;
extern MapColumn *D_800DE97C;
extern PingPong D_800DE7BC;

void func_80078F34(void);
void func_800790B0(void);

#endif
