#include "common.h"
#include "u_8009A3DC.h"
#include "sdk.h"
#include "u_8009AE98.h"
#include "u_8009CC78.h"
#include "u_8009D0BC.h"

/* Readies a piece of music: with no sound bank header it is channel `channel` of XA file number
 * `data`, otherwise `data` is the address of a sequence. */
void func_8009A3DC(s32 header, s32 data, s32 channel, MusicHandle *music)
{
    CdlFILE file;
    char name[24];
    s32 sector;

    if (header == 0) {
        sprintf(name, "\\TRACK%02d.XA;1", data);
        if ((s8)func_8009CEE8(&file, name)) {
            *(u8 *)&music->seq = channel;
            sector = CdPosToInt(&file.pos);
            music->start = sector;
            music->end = sector + D_800CA0E8[data * 4 + channel];
            music->type = 0;
        }
    } else {
        music->vab = SsVabFakeBody(SsVabFakeHead((u8 *)header, -1, D_800DE92C + channel));
        music->seq = SsSeqOpen((u32 *)data, music->vab);
        music->type = 1;
    }
}

void func_8009A4CC(void)
{
    if (!(D_80117C44.flags & 0x118)) {
        D_80117C44.volume = 0;
        D_80117C44.flags |= 4;
    }
}

void func_8009A4FC(void)
{
    CdlLOC loc;

    if (!(D_80117C44.flags & 0x108)) {
        D_80117C44.flags &= 0xFFEB;
        D_80117C44.volume = D_80117C44.fullVolume;
        if (D_80117C44.flags & 1) {
            CdIntToPos(D_80117C44.position, &loc);
            CdControlF(0x1B, (u8 *)&loc);
        } else if (D_80117C44.flags & 2) {
            SsSeqReplay(D_80117C44.seq);
        }
    }
}

void func_8009A58C(void)
{
    D_80117C44.volume = 0;
    if (D_80117C44.flags & 1) {
        D_80117C44.flags |= 0x100;
    }
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009A3DC", func_8009A5B8);

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009A3DC", func_8009A814);
#else
/* What is left: the original loads fadeVolume before moving the stack pointer. */
void func_8009A814(s32 seq)
{
    SsSeqSetVol(seq, D_80117C44.fadeVolume, D_80117C44.fadeVolume);
    SsSeqStop(D_80117C44.seq);
    D_80117C44.seq = seq;
    SsSeqPlay(seq, 1, 0);
}
#endif

void func_8009A884(void)
{
    if (!(D_80117C44.flags & 8)) {
        D_80117C44.flags |= 8;
        if (D_80117C44.flags & 1) {
            CdControlF(9, 0);
        } else if (D_80117C44.flags & 2) {
            SsSeqStop(D_80117C44.seq);
            SpuInit();
            SpuClearReverbWorkArea(1);
            SsUtSetReverbType(0);
            SsUtSetReverbDepth(0, 0);
        }
    }
    D_80117C44.flags &= 0xFEE8;
}

void func_8009A92C(MusicHandle *music)
{
    if (music->type == 1) {
        SsSeqClose(music->seq);
        SsVabClose(music->vab);
    }
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009A3DC", func_8009A978);
#else
/* What is left: register allocation of the clamp. */
void func_8009A978(s16 volume)
{
    s32 level;
    s32 scaled;

    scaled = (volume * 0x7F) >> 12;
    level = scaled;
    if (scaled < 0) {
        level = 0;
    } else if (scaled > 0x7F) {
        level = 0x7F;
    }
    D_80117C44.fullVolume = level;
    D_80117C44.volume = level;
}
#endif

s32 func_8009A9C4(void)
{
    return D_80117C44.flags & 8;
}

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009A3DC", func_8009A9D4);

void func_8009ADD4(s32 stereo)
{
    if (stereo) {
        SsSetStereo();
    } else {
        SsSetMono();
    }
    D_80117C44.flags |= 0x40;
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009A3DC", func_8009AE1C);
#else
/* What is left: the voice count is zero-extended, but sdk.h declares SsSetReservedVoice with a signed char. */
void func_8009AE1C(u8 voices)
{
    SsInit();
    SsSetTableSize(D_801178D4, 5, 1);
    SsSetTickMode(1);
    SsSetReservedVoice(voices);
    SsStart();
}
#endif

void func_8009AE70(void)
{
    SsEnd();
    SsQuit();
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009A3DC", func_8009AE98);
#else
/* What is left: the frame list pointer is loaded after the sheet address is stored, which shifts
 * two registers. */
/* Turns the offsets in an animation file into addresses and points its frames at the current
 * image bank. */
void func_8009AE98(AnimFile *file, s32 base, ImageBank *bank)
{
    AnimSequence *sequence;
    s32 *frame;
    s32 count;
    s32 frames;
    s32 part;
    s32 slot;
    s32 value;
    s32 offset;
    ImageBank *current;
    BankEntry *entry;

    file->sequences = base + file->sequences;
    sequence = (AnimSequence *)file->sequences;
    count = file->sequenceCount;
    do {
        sequence->sheet = bank->unk1C + sequence->sheet * 0x18;
        offset = sequence->frames;
        if (offset != 0) {
            sequence->frames = base + offset;
            frame = (s32 *)sequence->frames;
            frames = *((u8 *)frame - 4);
            while (frames-- != 0) {
                if (*frame != -1) {
                    current = D_800DE920;
                    part = ((u32)*frame >> 3) & 0x1FF;
                    entry = &bank->entries[part];
                    for (slot = 0; slot < 5; slot++) {
                        if (current == D_8011DDB4[slot]) {
                            break;
                        }
                    }
                    switch (entry->part) {
                    case 3:
                        value = *frame;
                        *frame = slot | (part << 3) | (value & 0xFF000) | (value & 0xFF00000)
                                 | (((u32)value >> 28) << 28);
                        break;
                    case 0:
                    default:
                        *frame = slot | (part << 3);
                        break;
                    }
                }
                frame++;
            }
        }
        sequence->unk18 = base + sequence->unk18;
        sequence++;
    } while (--count != 0);
}
#endif

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009A3DC", func_8009AFD4);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009A3DC", func_8009B180);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009A3DC", func_8009B4E0);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009A3DC", func_8009BA04);

INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8009A3DC", func_8009BCDC);
