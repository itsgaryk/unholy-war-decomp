#include "common.h"
#include "u_8009A3DC.h"
#include "system_sdk.h"

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009A3DC", func_8009A3DC);

void func_8009A4CC(void)
{
    if (!(D_80117C44 & 0x118)) {
        D_80117C4A = 0;
        D_80117C44 |= 4;
    }
}

void func_8009A4FC(void)
{
    CdlLOC loc;

    if (!(D_80117C44 & 0x108)) {
        D_80117C44 &= 0xFFEB;
        D_80117C4A = D_80117C4C;
        if (D_80117C44 & 1) {
            CdIntToPos(D_80117C5C, &loc);
            CdControlF(0x1B, (u8 *)&loc);
        } else if (D_80117C44 & 2) {
            SsSeqReplay(D_80117C50);
        }
    }
}

void func_8009A58C(void)
{
    D_80117C4A = 0;
    if (D_80117C44 & 1) {
        D_80117C44 |= 0x100;
    }
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009A3DC", func_8009A5B8);

void func_8009A814(s16 seq)
{
    SsSeqSetVol(seq, D_80117C46, D_80117C46);
    SsSeqStop(D_80117C50);
    D_80117C50 = seq;
    SsSeqPlay(seq, 1, 0);
}

void func_8009A884(void)
{
    if (!(D_80117C44 & 8)) {
        D_80117C44 |= 8;
        if (D_80117C44 & 1) {
            CdControlF(9, 0);
        } else if (D_80117C44 & 2) {
            SsSeqStop(D_80117C50);
            SpuInit();
            SpuClearReverbWorkArea(1);
            SsUtSetReverbType(0);
            SsUtSetReverbDepth(0, 0);
        }
    }
    D_80117C44 &= 0xFEE8;
}

void func_8009A92C(MusicHandle *music)
{
    if (music->type == 1) {
        SsSeqClose(music->seq);
        SsVabClose(music->vab);
    }
}

void func_8009A978(s16 volume)
{
    s32 level;

    level = (volume * 0x7F) >> 12;
    if (level < 0) {
        level = 0;
    } else if (level > 0x7F) {
        level = 0x7F;
    }
    D_80117C4C = level;
    D_80117C4A = level;
}

s32 func_8009A9C4(void)
{
    return D_80117C44 & 8;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009A3DC", func_8009A9D4);

void func_8009ADD4(s32 stereo)
{
    if (stereo) {
        SsSetStereo();
    } else {
        SsSetMono();
    }
    D_80117C44 |= 0x40;
}

void func_8009AE1C(u8 voices)
{
    SsInit();
    SsSetTableSize(D_801178D4, 5, 1);
    SsSetTickMode(1);
    SsSetReservedVoice(voices);
    SsStart();
}

void func_8009AE70(void)
{
    SsEnd();
    GsSetProjection();
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009A3DC", func_8009AE98);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009A3DC", func_8009AFD4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009A3DC", func_8009B180);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009A3DC", func_8009B4E0);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009A3DC", func_8009BA04);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009A3DC", func_8009BCDC);
