#ifndef OBJECT_UPDATE_H
#define OBJECT_UPDATE_H

#include "object.h"
#include "game_turn.h"

/* A part that moves the objects on it or near it. It starts like an ObjectNode, and has its
 * sizes at the same place as a SoundEmitter. */
typedef struct {
    u8 unk00[0x20];
    RotMatrix rotation;
    Vec3 position;
    u8 unk40[0x10];
    u8 kind;
    u8 flags;
    u8 unk52;
    u8 unk53;
    s16 sizes[3]; /* 5 bits below the unit of positions */
    s16 unk5A;
    s32 strength;
    s32 limit; /* the greatest speed it gives; for the parts of ApplyPushPart PUSH_ flags */
    u32 damage; /* the low half: how much it hurts. The high half: frames until it does again */
} PushPart;

/* PushPart.limit in ApplyPushPart. With neither, it pushes along its own y axis. */
#define PUSH_FADES 0x02 /* away from its middle, less with the distance */

/* Not declared by any other header yet. */
void StartModelAnimation(void *model, s32 frame);
void RestartModelAnim(Object *object);
void SetObjectFade(Object *object, s32 frames, s32 fadeIn);
Object *CloneObject(Object *model);
s8 RecordContact(Contact *contacts, Object *object, s32 arg2, u32 arg3);
s32 CanUsePart(Object *object, Object *other);
s32 UsePart(Object *object, SoundEmitter *emitter, s32 time);
void AttachNodeObjects(ObjectNode *parent, Object *object);
void ApplyPulls(Object *object, MoverData *data, Vec3 *step);
Object *AttachObject(Object *object, Object *to, Object *part, s32 arg3);
void GetContactPush(Object *object, s32 when, Vec3 *push, Vec3 *place);

/* In game_turn. */
void TriggerEmitter(SoundEmitter *emitter, s32 time);
s32 FadeAwayObject(Object *object, u16 time);
void FreeObject(Object *object);
void DetachObject(Object *object);
void ResetTracks(Object *object);
void ResetChannels(Object *object);

s32 EstimateLength(s32 x, s32 y, s32 z);
s32 GetPullStrength(Object *from, Object *to, Vec3 *delta);

void ResetObject(Object *object);
void CopyNodeTree(ObjectNode *node, u8 *block, u8 *old);

#endif
