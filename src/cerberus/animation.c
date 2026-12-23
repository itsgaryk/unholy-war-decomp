#include "common.h"
#include "animation.h"

s32 g_animEventCount;

void QueueAnimEvent(s32 value)
{
    g_animEvents[g_animEventCount++] = value;
}

/* The frame and the animation of the first part. */
#define FIRST_FRAME(object)                                  \
    ((object)->unkA4.value & 1 ? (object)->unkA4.value >> 12 \
                               : (object)->unkA4.array[0] >> 12)
#define FIRST_ANIM_BITS(object)                                \
    ((object)->unkA4.value & 1 ? (object)->unkA4.value & 0xFF0 \
                               : (object)->unkA4.array[0] & 0xFF0)

/* Moves the animations of an object on by its speed (unk84) and starts what waits in the list. */
void AdvanceAnimation(Object *object)
{
    s32 frame;
    Anim *anim;
    s32 count;
    s32 channel;
    s32 i;
    u32 length;

    object->flags &= ~0x200000;
    anim = object->animData;
    if (anim == NULL) {
        object->flags |= 0x200000;
    } else if (!(object->nodeFlags & (NODE_DELETE | NODE_HIDDEN)) && !(object->flags & 4)) {
        count = 1;
        if (!(object->unkA4.value & 1)) {
            count = ((Anim **)anim)[0]->counts[1];
        }
        for (channel = 0; channel < count; channel++) {
            GET_ANIM_PLACE(object, channel, &frame, &anim);
            for (i = 0; i < g_animEventCount; i++) {
                s32 id = g_animEvents[i];
                Anim *next = ((Anim **)object->animData)[id];

                if (next != NULL && ((next->tracks[1][channel].flags & 8) ||
                                     (!(next->flags & 1) && !(anim->flags & 1)))) {
                    anim = next;
                    frame = next->flags & 2 ? -object->animSpeed : -0x180;
                    SET_CHANNEL(object, channel, 0xFFF, frame << 12);
                    SET_CHANNEL(object, channel, ~0xFF0, id << 4);
                    break;
                }
            }
            length = anim->frameCount << 7;
            frame += object->animSpeed;
            if ((u32)frame >= length) {
                if (frame < 0) {
                    if (object->animSpeed < 0) {
                        if (!(anim->flags & 1)) {
                            frame += length;
                            if (channel == 0) {
                                object->flags |= 0x200000;
                            }
                            if (object->flags & 0x800000) {
                                frame = 0;
                                object->nodeFlags |= NODE_DELETE;
                            } else if (object->flags & 0x400000) {
                                frame = 0;
                            }
                        } else {
                            frame = FIRST_FRAME(object);
                            SET_CHANNEL(object, channel, ~0xFF0, FIRST_ANIM_BITS(object));
                        }
                    }
                } else if (!(anim->flags & 1)) {
                    frame -= length;
                    if (channel == 0) {
                        object->flags |= 0x200000;
                    }
                    if (object->flags & 0x800000) {
                        frame = length;
                        object->nodeFlags |= NODE_DELETE;
                    } else if (object->flags & 0x400000) {
                        frame = length;
                    }
                } else {
                    frame = FIRST_FRAME(object);
                    SET_CHANNEL(object, channel, ~0xFF0, FIRST_ANIM_BITS(object));
                }
            }
            SET_CHANNEL(object, channel, 0xFFF, frame << 12);
        }
    }
    g_animEventCount = 0;
}
