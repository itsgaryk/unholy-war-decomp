#include "common.h"
#include "ground_marks.h"
#include "frontend_imports.h"

s32 g_fadingMarkColour;
s32 g_pulsingMarkColour;

/* Marks the ground faces of the listed cells with flag 4, and those of every other cell of the map
 * with flag 2. */
void MarkGroundCells(void)
{
    GroundFace *faces[2];
    MapPos pos;
    MapPos *cell;
    s32 count;
    s32 x;
    s32 y;

    /* count and x are used again as loop counters over the two faces of a cell: needed to match. */
    count = D_800DE9C4;
    if (count != 0) {
        g_fadingMarkColour = g_pulsingMarkColour = 0x808080;
        InitPingPong(&g_markPulse, 7, 0x50005, 0x3F0000);
        for (cell = D_8011CFEC; count != 0; count--, cell++) {
            GET_CELL_FACES(cell->x, cell->y, faces);
            for (x = 0; x < 2; x++) {
                faces[x]->flags |= 4;
            }
        }
        for (x = 0; x < D_800DE958->width; x++) {
            for (y = 0; y < D_800DE958->height; y++) {
                pos.x = x;
                pos.y = y - (x >> 1) - (x & 1);
                if (func_8003D2F4(&pos) != 0) {
                    GET_CELL_FACES(pos.x, pos.y, faces);
                    if (!(faces[0]->flags & 4)) {
                        for (count = 0; count < 2; count++) {
                            faces[count]->flags |= 2;
                        }
                    }
                }
            }
        }
    }
}

/* Removes both marks. */
void ClearGroundCellMarks(void)
{
    CellRef ref;
    s32 x;
    s32 y;
    s32 i;

    if (D_800DE9C4 != 0) {
        D_800DE9C4 = 0;
        for (x = 0; x < D_800DE958->width; x++) {
            for (y = 0; y < D_800DE958->height; y++) {
                ref.x = x;
                ref.y = y - (x >> 1) - (x & 1);
                if (func_8003D2F4(&ref) != 0) {
                    GET_CELL_FACES(ref.x, ref.y, ref.faces);
                    for (i = 0; i < 2; i++) {
                        ref.faces[i]->flags &= ~6;
                    }
                }
            }
        }
    }
}

/* Pulses the grey of one mark and fades that of the other. */
void PulseGroundCellMarks(void)
{
    s32 pulse;
    s32 level;

    if (D_800DE9C4 != 0) {
        pulse = StepPingPong(&g_markPulse) + 0x7F;
        g_pulsingMarkColour = ((u8)pulse << 16) | ((u8)pulse << 8) | pulse;
        level = (u8)g_fadingMarkColour;
        if (level >= 0x40) {
            level -= 9;
            if (level < 0x3F) {
                level = 0x3F;
            }
            g_fadingMarkColour = ((u8)level << 16) | ((u8)level << 8) | level;
        }
    }
}
