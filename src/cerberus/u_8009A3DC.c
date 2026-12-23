#include "common.h"
#include "settings.h"
#include "u_8009A3DC.h"
#include "sdk.h"
#include "u_8009AE98.h"
#include "u_8009B4E0.h"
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
        if (func_8009CEE8(&file, name)) {
            *(u8 *)&music->track.seq = channel;
            sector = CdPosToInt(&file.pos);
            music->track.start = sector;
            music->track.end = sector + D_800CA0E8[data * 4 + channel];
            music->type = 0;
        }
    } else {
        music->track.vab = SsVabFakeBody(SsVabFakeHead((u8 *)header, -1, D_800DE92C + channel));
        music->track.seq = SsSeqOpen((u32 *)data, music->track.vab);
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
            CdIntToPos(D_80117C44.track.position, &loc);
            CdControlF(0x1B, (u8 *)&loc);
        } else if (D_80117C44.flags & 2) {
            SsSeqReplay(D_80117C44.track.seq);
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

#define SET_ATTENUATOR(mix, straight, crossed)          \
    do {                                                \
        (mix).val0 = (mix).val2 = (straight);           \
        (mix).val1 = (mix).val3 = (crossed);            \
    } while (0)

/* Sends the drive to the start of the streamed track. */
static inline void StartTrack(void)
{
    CdlLOC loc;

    CdIntToPos(D_80117C44.track.start, &loc);
    CdControlF(0x1B, (u8 *)&loc);
    D_80117C44.track.position = D_80117C44.track.start;
}

/* Starts a piece of music at volume 0; func_8009A9D4 then fades it in. */
void func_8009A5B8(MusicHandle *music)
{
    s32 volume;

    if (!(D_80117C44.flags & 0x20)) {
        D_80117C44.flags |= 0x20;
        volume = (D_800C9FA4.musicVolume * 0x7F) >> 12;
        if (volume < 0) {
            volume = 0;
        } else if (volume > 0x7F) {
            volume = 0x7F;
        }
        D_80117C44.fullVolume = volume;
    }
    D_80117C44.track = music->track;
    D_80117C44.fadeVolume = 0;
    D_80117C44.volume = D_80117C44.fullVolume;
    D_80117C44.flags |= 0x40;
    if (music->flags & 1) {
        D_80117C44.flags |= 0x80;
    } else {
        D_80117C44.flags &= 0xFF7F;
    }
    if (music->type == 0) {
        u8 filter[4];
        u8 param[4];

        D_80117C44.flags |= 1;
        param[0] = 0x48;
        CdControlB(0xE, param, NULL);
        D_80117C44.track.position = D_80117C44.track.start;
        filter[0] = 1;
        filter[1] = *(u8 *)&D_80117C44.track.seq;
        CdControlF(0xD, filter);
        if (D_80117C44.flags & 0x40) {
            CdlATV mix;

            SET_ATTENUATOR(mix, 0, 0);
            CdMix(&mix);
        }
        StartTrack();
    } else if (music->type == 1) {
        D_80117C44.flags |= 2;
        SpuInit();
        SpuClearReverbWorkArea(1);
        SsUtSetReverbType(1);
        SsUtSetReverbDepth(0x24, 0x24);
        SpuInitHot();
        if (D_80117C44.flags & 0x40) {
            SsSeqSetVol(D_80117C44.track.seq, 0, 0);
        }
        SsSeqPlay(D_80117C44.track.seq, 1, 0);
    }
    D_80117C44.flags &= 0xFEA3;
}

void func_8009A814(s32 seq)
{
    SsSeqSetVol(seq, D_80117C44.fadeVolume, D_80117C44.fadeVolume);
    SsSeqStop(D_80117C44.track.seq);
    D_80117C44.track.seq = seq;
    SsSeqPlay(seq, 1, 0);
}

inline void func_8009A884(void)
{
    if (!(D_80117C44.flags & 8)) {
        D_80117C44.flags |= 8;
        if (D_80117C44.flags & 1) {
            CdControlF(9, 0);
        } else if (D_80117C44.flags & 2) {
            SsSeqStop(D_80117C44.track.seq);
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
        SsSeqClose(music->track.seq);
        SsVabClose(music->track.vab);
    }
}

void func_8009A978(s16 volume)
{
    s16 level;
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

s32 func_8009A9C4(void)
{
    return D_80117C44.flags & 8;
}

/* Called every frame: fades the music, and starts a streamed track again at its end. */
void func_8009A9D4(void)
{
    u8 result[8];
    s32 status;

    if ((D_80117C44.flags & 0x18) || !(D_80117C44.flags & 3)) {
        return;
    }
    if (D_80117C44.fadeVolume != D_80117C44.volume) {
        if (D_80117C44.volume - D_80117C44.fadeVolume > 0) {
            D_80117C44.fadeVolume++;
        } else {
            D_80117C44.fadeVolume -= 2;
            if (D_80117C44.fadeVolume < D_80117C44.volume) {
                D_80117C44.fadeVolume = D_80117C44.volume;
            }
        }
    }
    if (D_80117C44.fadeVolume == 0) {
        if (D_80117C44.flags & 0x100) {
            func_8009A884();
            return;
        }
        if (D_80117C44.flags & 4) {
            D_80117C44.flags &= 0xFFFB;
            D_80117C44.flags |= 0x10;
            if (D_80117C44.flags & 1) {
                CdControlF(9, NULL);
            } else if (D_80117C44.flags & 2) {
                SsSeqPause(D_80117C44.track.seq);
            }
            return;
        }
    }
    if (D_80117C44.fadeVolume != D_80117C44.lastVolume) {
        D_80117C44.lastVolume = D_80117C44.fadeVolume;
        D_80117C44.flags |= 0x40;
    }
    if (D_80117C44.flags & 1) {
        status = CdSync(1, result);
            if (status == 5) {
                StartTrack();
            } else if (status == 2) {
                if (D_80117C44.track.position < D_80117C44.track.start) {
                    StartTrack();
                } else if (D_80117C44.track.position >= D_80117C44.track.end) {
                    if (D_80117C44.flags & 0x80) {
                        func_8009A884();
                    } else {
                        StartTrack();
                    }
                } else {
                    if (CdLastCom() == 0x11) {
                        status = CdPosToInt((CdlLOC *)&result[5]);
                        if (status != 0) {
                            D_80117C44.track.position = status;
                        }
                    }
                    CdControlF(0x11, NULL);
                }
            }
        if (D_80117C44.flags & 0x40) {
            CdlATV mix;

            mix.val0 = mix.val2 = D_80117C44.fadeVolume;
            if (D_800C9FA4.mono == 0) {
                mix.val1 = mix.val3 = 0;
            } else {
                mix.val1 = mix.val3 = D_80117C44.fadeVolume;
            }
            CdMix(&mix);
        }
    } else if (D_80117C44.flags & 2) {
        if (D_80117C44.flags & 0x40) {
            SsSeqSetVol(D_80117C44.track.seq, D_80117C44.fadeVolume, D_80117C44.fadeVolume);
        }
    }
    D_80117C44.flags &= 0xFFBF;
}

void func_8009ADD4(s32 stereo)
{
    if (stereo) {
        SsSetStereo();
    } else {
        SsSetMono();
    }
    D_80117C44.flags |= 0x40;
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
    SsQuit();
}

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
                    part = ((u32)*frame >> 3) & 0x1FF;
                    entry = &bank->entries[part];
                    for (slot = 0; slot < 5; slot++) {
                        if (D_800DE920 == D_8011DDB4[slot]) {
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

/* Does the same for a part of an object, and for the tree of parts below it. */
void func_8009AFD4(PackedNode *node, s32 base, ImageBank *bank)
{
    s32 *frame;
    s32 frames;
    s32 part;
    s32 slot;
    s32 value;
    s32 offset;
    BankEntry *entry;

    if (node->child != 0) {
        node->child = base + node->child;
    }
    if (node->next != 0) {
        node->next = base + node->next;
    }
    if (node->kind == 7) {
        node->sheet = bank->unk1C + node->sheet * 0x18;
        offset = node->frames;
        if (offset != 0) {
            node->frames = base + offset;
            frame = (s32 *)node->frames;
            frames = *((u8 *)frame - 4);
            while (frames-- != 0) {
                if (*frame != -1) {
                    part = ((u32)*frame >> 3) & 0x1FF;
                    entry = &bank->entries[part];
                    for (slot = 0; slot < 5; slot++) {
                        if (D_800DE920 == D_8011DDB4[slot]) {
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
    }
    node = (PackedNode *)node->child;
    while (node != NULL) {
        func_8009AFD4(node, base, bank);
        node = (PackedNode *)node->next;
    }
}

/* Turns the offsets in an object of a file into addresses, with everything it owns. */
void func_8009B180(PackedObject *object, ImageBank *bank)
{
    PackedNode *node;
    PackedSprite *sprite;
    PackedChannel *channel;
    PackedModel *model;
    PackedPart *part;
    BankEntry *entry;
    s32 *frame;
    s32 *link;
    s32 frames;
    s32 slot;
    s32 value;
    s32 offset;
    s32 i;
    s32 index;
    s32 count;
    s32 channels;
    s32 sprites;

    if (object->unk5C != 0) {
        object->unk5C = (s32)object + object->unk5C;
    }
    if (object->sprites != 0) {
        object->sprites = (s32)object + object->sprites;
        if ((object->flags & 0x12) != 0x10) {
            sprite = (PackedSprite *)object->sprites;
            sprites = object->spriteCount;
            do {
                sprite->sheet = bank->unk1C + sprite->sheet * 0x18;
                sprite++;
            } while (--sprites != 0);
        }
    }
    if (object->children != 0) {
        object->children = (s32)object + object->children;
    }
    if (object->unk04 != 0) {
        object->unk04 = (s32)object + object->unk04;
    }
    if (object->unkC8 != 0) {
        object->unkC8 = (s32)object + object->unkC8;
    }
    node = (PackedNode *)object->children;
    while (node != NULL) {
        func_8009AFD4(node, (s32)object, bank);
        node = (PackedNode *)node->next;
    }
    offset = object->frames;
    if (offset != 0) {
        object->frames = (s32)object + offset;
        frame = (s32 *)object->frames;
        frames = *((u8 *)frame - 4);
        while (frames-- != 0) {
            if (*frame != -1) {
                index = ((u32)*frame >> 3) & 0x1FF;
                entry = &bank->entries[index];
                for (slot = 0; slot < 5; slot++) {
                    if (D_800DE920 == D_8011DDB4[slot]) {
                        break;
                    }
                }
                switch (entry->part) {
                case 3:
                    value = *frame;
                    *frame = slot | (index << 3) | (value & 0xFF000) | (value & 0xFF00000)
                             | (((u32)value >> 28) << 28);
                    break;
                case 0:
                default:
                    *frame = slot | (index << 3);
                    break;
                }
            }
            frame++;
        }
    }
    if (object->unkA4 != 0 && !(object->unkA4 & 1)) {
        object->unkA4 = (s32)object + object->unkA4;
    }
    if (object->sequences != 0) {
        func_8009AE98((AnimFile *)object, (s32)object, bank);
    }
    if (object->channels != 0) {
        object->channels = (s32)object + object->channels;
        channel = (PackedChannel *)object->channels;
        channels = object->channelCount;
        do {
            if (channel->data != 0) {
                channel->data = (s32)object + channel->data;
            }
            channel++;
        } while (--channels != 0);
    }
    if (object->unkC4 != 0) {
        object->unkC4 = (s32)object + object->unkC4;
    }
    if (object->unk80 != 0) {
        object->unk80 = (s32)object + object->unk80;
        link = (s32 *)object->unk80;
        while (*link != 0) {
            *link = object->unk80 + *link;
            link++;
        }
    }
    if (object->model != 0) {
        object->model = (s32)object + object->model;
        model = (PackedModel *)object->model;
        for (i = 0; i < 6; i++) {
            count = model->counts[i];
            if (count != 0) {
                part = (PackedPart *)((s32)model + model->groups[i]);
                model->groups[i] = (s32)part;
                do {
                    if (part->data != 0) {
                        if (part->data != -1) {
                            part->data = (s32)model + part->data;
                        }
                    }
                    part++;
                } while (--count != 0);
            }
        }
    }
}

/* Adds the tint to the colour of an image. */
#define TINT_CHANNEL(image, tint, channel)              \
    value_ = (image)->channel + (tint)->channel;        \
    if (value_ < 0) {                                   \
        (image)->channel = 0;                           \
    } else if (value_ > 255) {                          \
        (image)->channel = 255;                         \
    } else {                                            \
        (image)->channel = value_;                      \
    }

#define TINT_IMAGE(image, tint)                         \
    do {                                                \
        s32 value_;                                     \
                                                        \
        TINT_CHANNEL(image, tint, red)                  \
        TINT_CHANNEL(image, tint, green)                \
        TINT_CHANNEL(image, tint, blue)                 \
    } while (0)

/* Turns the offsets in an image bank into addresses. Images that share a page or a palette with
 * another get a copy of its place, and a bank of kind 3 is moved down to its own rows of memory. */
void func_8009B4E0(LoadedBank *bank, s32 base, s32 kind)
{
    BankImage *image;
    BankImage *source;
    BankPart *part;
    BankFrame *frame;
    s32 clutOffset;
    s32 i;
    s32 n;
    u16 clut;
    s32 row;

    if (kind == 3) {
        row = D_800C90FE;
        clutOffset = row << 6;
    } else {
        row = 0;
        clutOffset = 0;
    }
    if (bank->unk14 != 0) {
        bank->unk14 = base + bank->unk14;
    }
    if (bank->imageCount != 0) {
        bank->images = (BankImage *)(base + (s32)bank->images);
        i = bank->imageCount;
        image = bank->images;
        do {
            if (D_800DE8DC != NULL) {
                TINT_IMAGE(image, D_800DE8DC);
            }
            if (image->flags & 4) {
                if (!(image->flags & 0x800)) {
                    image->v0 += row;
                    image->v1 += row;
                }
                if (!(image->flags & 0x20000)) {
                    image->clut += clutOffset;
                }
            } else if (image->flags & 0x400) {
                image->flags |= 4;
            }
            image->unk10 = image->unk14;
            image++;
        } while (--i != 0);
        image = bank->images;
        i = bank->imageCount;
        do {
            if (image->flags & 4) {
                if (image->flags & 0x800) {
                    source = &bank->images[image->page];
                    if (source < image) {
                        image->flags &= ~0x800;
                        image->page = source->page;
                        image->u0 = source->u0;
                        image->v0 = source->v0;
                        image->u1 = source->u1;
                        image->v1 = source->v1;
                    }
                }
                if (image->flags & 0x20000) {
                    source = &bank->images[image->clut];
                    if (source < image) {
                        image->flags &= ~0x20000;
                        image->clut = source->clut;
                    }
                }
            }
            image++;
        } while (--i != 0);
        image = bank->images;
        i = bank->imageCount;
        do {
            if (image->flags & 4) {
                if (image->flags & 0x800) {
                    source = &bank->images[image->page];
                    image->flags &= ~0x800;
                    image->page = source->page;
                    image->u0 = source->u0;
                    image->v0 = source->v0;
                    image->u1 = source->u1;
                    image->v1 = source->v1;
                }
                if (image->flags & 0x20000) {
                    source = &bank->images[image->clut];
                    image->flags &= ~0x20000;
                    image->clut = source->clut;
                }
            }
            image++;
        } while (--i != 0);
    }
    if (bank->unk0C != 0) {
        bank->unk0C = base + bank->unk0C;
    }
    if (bank->parts != NULL) {
        bank->parts = (BankPart *)(base + (s32)bank->parts);
        part = bank->parts;
        i = bank->count;
        do {
            if (part->image != NULL) {
                part->image = (BankImage *)(base + (s32)part->image);
            }
            if (part->unk08 != NULL) {
                part->unk08 = (BankFrames *)(base + (s32)part->unk08);
            }
            if (part->kind == 0) {
                part->frames = (BankFrame *)(base + (s32)part->frames);
            } else if (part->kind == 3) {
                part->frames = (BankFrame *)(base + (s32)part->frames);
                if (!(part->flags & 0x80)) {
                    clut = 0;
                    if (part->image->flags & 0x20000) {
                        clut = part->image->clut;
                    }
                    frame = part->frames;
                    n = part->unk08->last + 1;
                    do {
                        frame->page = frame->page;
                        if (clut != 0) {
                            frame->clut = clut;
                        } else {
                            frame->clut += clutOffset;
                        }
                        frame->v0 += row;
                        frame->v1 += row;
                        frame++;
                    } while (--n != 0);
                }
            }
            part++;
        } while (--i != 0);
    }
    if (bank->imageCount != 0) {
        BankImage *image;

        i = bank->imageCount;
        image = bank->images;
        do {
            if ((image->flags & 0x1F404) == 4) {
                func_80040348(image);
            }
            image++;
        } while (--i != 0);
    }
}

#define RELOCATE(member, base)              \
    if ((member) != 0) {                    \
        (member) = (base) + (member);       \
    }

/* What every kind of node starts with. */
#define RELOCATE_LINKS(node, base)          \
    RELOCATE((node)->next, base)            \
    RELOCATE((node)->unk04, base)           \
    RELOCATE((node)->child, base)

#define RELOCATE_OBJECT(object, base)       \
    do {                                    \
        RELOCATE((object)->unk00, base)     \
        RELOCATE((object)->unk04, base)     \
        RELOCATE((object)->children, base)  \
        RELOCATE((object)->unk5C, base)     \
    } while (0)

#define SET_IDENTITY(matrix)                    \
    do {                                        \
        *(s32 *)&(matrix)->m[0][0] = 0x1000;    \
        *(s32 *)&(matrix)->m[1][1] = 0x1000;    \
        *(s32 *)&(matrix)->m[0][2] = 0;         \
        *(s32 *)&(matrix)->m[2][0] = 0;         \
        (matrix)->m[2][2] = 0x1000;             \
    } while (0)

/* Turns the offsets of an object in a package into addresses. */
void func_8009BA04(PackedObject *object, Package *package, ImageBank *bank)
{
    PackedSprite *sprite;
    PackedChannel *channel;
    PackedModel *model;
    PackedPart *part;
    PackedExtra *extra;
    s32 *link;
    s32 base;
    s32 i;
    s32 count;
    s32 channels;
    s32 sprites;

    RELOCATE_OBJECT(object, package->base);
    if (object->sprites != 0) {
        object->sprites = package->base + object->sprites;
        if ((object->flags & 0x12) != 0x10) {
            sprite = (PackedSprite *)object->sprites;
            sprites = object->spriteCount;
            do {
                sprite->sheet = bank->unk1C + sprite->sheet * 0x18;
                sprite++;
            } while (--sprites != 0);
        }
    }
    if (object->model != 0) {
        object->model = package->base + object->model;
        base = package->base;
        model = (PackedModel *)object->model;
        for (i = 0; i < 6; i++) {
            count = model->counts[i];
            if (count != 0) {
                part = (PackedPart *)(base + model->groups[i]);
                model->groups[i] = (s32)part;
                do {
                    if (part->data != 0) {
                        if (part->data != -1) {
                            part->data = base + part->data;
                        }
                    }
                    part++;
                } while (--count != 0);
            }
        }
    }
    if (object->sequences != 0) {
        func_8009AE98((AnimFile *)object, package->base, bank);
    }
    if (object->channels != 0) {
        s32 base = package->base;
        object->channels = base + object->channels;
        channel = (PackedChannel *)object->channels;
        channels = object->channelCount;
        do {
            if (channel->data != 0) {
                channel->data = base + channel->data;
            }
            channel++;
        } while (--channels != 0);
    }
    RELOCATE(object->frames, package->base);
    if (object->unk80 != 0) {
        object->unk80 = package->base + object->unk80;
        link = (s32 *)object->unk80;
        while (*link != 0) {
            *link = object->unk80 + *link;
            link++;
        }
    }
    if (object->kind == 7) {
        object->unkB0 = package->base + object->unkB0;
    } else if (object->kind == 6) {
        object->unkB4 = package->base + object->unkB4;
        extra = (PackedExtra *)object->unkB4;
        if (extra->data != 0) {
            extra->data = package->base + extra->data;
        }
    }
}

/* Turns the offsets of a loaded level into addresses, those of its objects included. */
void func_8009BCDC(Package *package, ImageBank *bank)
{
    PackedLevel *level;
    PackedSector *sector;
    PackedObject *object;
    PackedGround *ground;
    PackedItem *box;
    PackedItem *image;
    PackedEmitter *emitter;
    PackedSprite *sprite;
    PackedPath *path;
    s32 *entry;
    s32 address; /* what the entries count from, then an item of a list */
    s32 i;
    s32 j;

    package->x = package->y = package->z = 0;
    SET_IDENTITY(&package->rotation);
    RELOCATE(package->child, package->base);
    RELOCATE(package->objects, package->base);
    RELOCATE(package->ground, package->base);
    for (i = 0; i < 7; i++) {
        RELOCATE(package->emitters[i], package->base);
    }
    RELOCATE(package->boxes, package->base);
    RELOCATE(package->images, package->base);
    RELOCATE(package->unk8C, package->base);
    RELOCATE(package->unk90, package->base);
    RELOCATE(package->unk94, package->base);
    RELOCATE(package->unk98, package->base);
    if (package->level != 0) {
        package->level = package->base + package->level;
        level = (PackedLevel *)package->level;
        if (level->heads != 0) {
            level->heads = package->base + level->heads;
            if (level->middles != 0) {
                level->middles = package->base + level->middles;
                i = level->middleCount;
                address = level->heads + level->headCount * 16;
                entry = (s32 *)level->middles;
                do {
                    *entry = address + *entry * 2;
                    entry++;
                } while (--i != 0);
            }
            if (level->lasts != 0) {
                level->lasts = package->base + level->lasts;
                i = level->lastCount;
                address = level->middles + level->middleCount * 4;
                entry = (s32 *)level->lasts;
                do {
                    *entry = address + *entry * 2;
                    entry++;
                } while (--i != 0);
            }
        }
        sector = level->sectors;
        i = level->count;
        do {
            sector->unk04 = package->base + sector->unk04;
            sector->unk08 = package->base + sector->unk08;
            sector->unk0C = package->base + sector->unk0C;
            sector->unk10 = package->base + sector->unk10;
            sector++;
        } while (--i != 0);
        RELOCATE(level->unk04, package->base);
        RELOCATE(level->unk08, package->base);
    }
    package->unk9C = 0;
    object = (PackedObject *)package->objects;
    while (object != NULL) {
        func_8009BA04(object, package, bank);
        object = (PackedObject *)object->unk00;
    }
    ground = (PackedGround *)package->ground;
    while (ground != NULL) {
        RELOCATE_LINKS(ground, package->base);
        RELOCATE(ground->unk5C, package->base);
        if (ground->sprites != 0) {
            ground->sprites = package->base + ground->sprites;
            if (ground->unk56 > 0 && (ground->flags & 0x12) != 0x10) {
                sprite = (PackedSprite *)ground->sprites;
                j = ground->spriteCount;
                do {
                    sprite->sheet = bank->unk1C + sprite->sheet * 0x18;
                    sprite++;
                } while (--j != 0);
            }
        }
        RELOCATE(ground->unk60, package->base);
        ground = (PackedGround *)ground->next;
    }
    box = (PackedItem *)package->boxes;
    while (box != NULL) {
        RELOCATE_LINKS(box, package->base);
        box = (PackedItem *)box->next;
    }
    for (j = 0; j < 7; j++) {
        emitter = (PackedEmitter *)package->emitters[j];
        while (emitter != NULL) {
            RELOCATE_LINKS(emitter, package->base);
            if (emitter->kind == 15 || emitter->kind == 25) {
                RELOCATE(emitter->unk5C, package->base);
                RELOCATE(emitter->unk68, package->base);
            }
            emitter = (PackedEmitter *)emitter->next;
        }
    }
    image = (PackedItem *)package->images;
    while (image != NULL) {
        image->image = bank->unk1C + image->image * 0x18;
        RELOCATE(image->unk58, package->base);
        RELOCATE_LINKS(image, package->base);
        if (image->flags & 0x8000) {
            if (image->path != -1) {
                image->path = package->base + image->path;
                path = (PackedPath *)image->path;
                RELOCATE(path->data, package->base);
            }
        }
        image = (PackedItem *)image->next;
    }
    address = package->unk8C;
    while (address != 0) {
        RELOCATE_LINKS((PackedItem *)address, package->base);
        address = ((PackedItem *)address)->next;
    }
    address = package->unk94;
    while (address != 0) {
        RELOCATE_LINKS((PackedItem *)address, package->base);
        address = ((PackedItem *)address)->next;
    }
    address = package->unk90;
    while (address != 0) {
        RELOCATE_LINKS((PackedItem *)address, package->base);
        address = ((PackedItem *)address)->next;
    }
}
