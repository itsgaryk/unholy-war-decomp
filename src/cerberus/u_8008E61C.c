#include "common.h"
#include "u_8008E61C.h"

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_8008E61C", D_8001BF1C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8008E61C", func_8008E61C);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8008E61C", func_8008EB34);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8008E61C", func_8008FA38);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8008E61C", func_800907B0);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8008E61C", func_80091AAC);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8008E61C", func_80092010);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8008E61C", func_800929C4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8008E61C", func_80092FD4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8008E61C", func_80093278);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8008E61C", func_800942EC);

#define SCREEN_XY(x, y) (((x) & 0xFFFF) | ((y) << 16))

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8008E61C", func_800957C4);
#else
/* What is left: the end of the two arms is shared here and separate in the original. Tried
 * continue, the arms the other way round, one store after both, and an unprototyped call. */
/* Lists the four slots of the save file, two by two. */
void func_800957C4(s32 colour)
{
    char text[0x20];
    char *names[2];
    s32 x;
    s32 y;
    s32 i;

    for (i = 0; i < SAVE_SLOTS; i++) {
        x = i & 1 ? 231 : 84;
        y = i < 2 ? 66 : 137;
        if (D_800E0AF8.choice == i) {
            D_800DE994 = colour;
        } else {
            D_800DE994 = 0x55;
        }
        if (D_800E0AF8.labels[i].unk00 != -1) {
            sprintf(text, D_800DE6D4, D_800E0AF8.labels[i].unk00 - 199,
                    func_80038504(D_800E0AF8.labels[i].unk00));
            func_800986F0(SCREEN_XY(x, y), text, 1, D_8011BF48);
            if (D_800E0AF8.labels[i].round < 0) {
                sprintf(text, "Completed");
            } else {
                sprintf(text, "Turn: %d", D_800E0AF8.labels[i].round);
            }
            y += 10;
            func_800986F0(SCREEN_XY(x, y), text, 1, D_8011BF48);
            func_80060A04(D_800E0AF8.labels[i].unk04, (s32 *)names);
            y += 10;
            D_800DE994 = 0x80803C3C;
            func_800986F0(SCREEN_XY(x, y), names[0], 1, D_8011BF48);
            y += 10;
            D_800DE994 = 0x803C3C80;
            func_800986F0(SCREEN_XY(x, y), names[1], 1, D_8011BF48);
            D_800DE994 = 0;
        } else {
            y += 15;
            func_800986F0(SCREEN_XY(x, y), "(UNUSED)", 1, D_8011BF48);
            D_800DE994 = 0;
        }
    }
}
#endif

/* Closes the memory card's screen. */
void func_800959F4(void)
{
    func_80037624();
    if ((g_flags2 & 4) && (g_flags2 & 0x440000)) {
        g_flags |= 0x40;
    }
    if (g_flags2 & 0x400000) {
        if (!(g_flags & 0x8000)) {
            g_flags |= 0x8040;
        }
    } else {
        if (g_flags & 0x8000) {
            func_80037600(0x21, D_800DE9A4 + 0x26800);
        }
        if (!(g_flags2 & 0x40000)) {
            func_80037710(0);
        }
        func_8005AFEC(0);
        if (g_flags & 0x8000) {
            while (!func_8009CDA0()) {
            }
            D_800DE9A8 = D_800DE998 + func_8009CED0(0);
            func_8005D1B4(1);
        }
    }
    D_800E0AF8.buffer = NULL;
    g_flags2 &= ~0xC;
}

/* Plays the sound for what the menu has just done. */
void func_80095B5C(void)
{
    SfxBank *bank;
    s32 program;

    if (D_800E0AF8.unk08 != D_800E0AF8.unk09) {
        D_800E0AF8.unk09 = D_800E0AF8.unk08;
        switch (D_800E0AF8.unk08) {
        case 0:
            if (g_flags & 0x8000) {
                func_8005CBDC(D_800DE8E0, 3);
            } else {
                func_8005CBDC(D_800DE9B0, 0x1A);
            }
            break;
        case 3:
            if (g_flags & 0x8000) {
                func_8005CBDC(D_800DE8E0, 1);
            } else {
                func_8005CBDC(D_800DE9B0, 0x19);
            }
            break;
        case 1:
            if (g_flags & 0x8000) {
                func_8005CBDC(D_800DE8E0, 0);
            } else {
                func_8005CBDC(D_800DE9B0, 0x18);
            }
            break;
        case 2:
            func_8005CBDC(D_800DE9B0, 0x17);
            break;
        }
    }
    func_8005CA00();
}

/* Opens the screen to load a match. */
void func_80095C98(s32 player)
{
    if (g_flags & 0xC) {
        player = 0;
    }
    D_800E0AF8.player = player;
    g_flags2 |= 0x1000000;
}

/* Opens the screen to save the match. */
void func_80095CDC(s32 player)
{
    if (g_flags & 0xC) {
        player = 0;
    }
    D_800E0AF8.player = player;
    g_flags2 |= 0x800000;
}
