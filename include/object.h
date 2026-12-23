#ifndef OBJECT_H
#define OBJECT_H

#include "sdk.h"
#include "fixed.h"
#include "scratch.h"
#include "cerberus/sound_memory.h"

/*
 * The objects of a scene and the data behind them: warriors, projectiles, pick-ups and effects.
 *
 * An Object is allocated in one block with everything it owns behind it, and is made by cloning a
 * loaded one (CloneObject). `data` points to what the kind of object needs: MoverData for
 * whatever moves by itself (WarriorData for a warrior), ProjectileData for a projectile.
 *
 * Names are guesses from use unless a comment gives the evidence. Unknown members are named after
 * their offset, and ranges that nobody has looked at yet are byte arrays.
 */

typedef struct Object Object;
typedef struct ObjectNode ObjectNode;
typedef struct WarriorData WarriorData;

/* Something animated by a list of keys. Times are in the upper 12 bits of a word, see KEY_TIME. */
typedef struct {
    u32 length;
    u32 time;
    u8 unk08;
    u8 unk09;
    u8 keyCount;
    u8 flags; /* 0x02: start again at the end */
    u32 *keys; /* -1 for none */
} KeyTrack;

#define NO_TRACK ((void *)-1)
#define KEY_TIME(key) (((key) >> 20) << 7)

/* A part in the tree below an object. Links are to the next part and the first child. */
struct ObjectNode {
    ObjectNode *unk00;
    ObjectNode *next;
    ObjectNode *child;
    Vec3 offset; /* from its parent, turned with it */
    Turn turn;   /* the same way, or relative to the parent */
    RotMatrix rotation;
    Vec3 position;
    Vec3 unk40;
    union {
        KeyTrack *track; /* moves the texture (ScrollNodeTexture) */
        s8 indices[4];   /* as loaded: into the first of Anim.tracks (BindAnimTracks) */
    } anim;
    u8 kind; /* 0 is an unused part */
    u8 flags;
    u8 unk52;
    u8 unk53;
    union {
        s32 word;
        s16 half[2];
    } unk54;
    void *unk58;
    u16 unk5C;
    u16 unk5E;
    union {
        s32 word;
        s16 half[2];
    } unk60;
    u8 unk64[0xC];
    s32 unk70;
};

/* Kinds of Object.kind, from the functions that test it. */
enum {
    OBJECT_WARRIOR = 1,
    OBJECT_PROJECTILE = 2,
    OBJECT_SUMMONED = 3
};

/* Object.nodeFlags */
#define NODE_HIDDEN 0x01
#define NODE_FREE 0x08 /* the block may be cloned into again */
#define NODE_DELETE 0x20
#define NODE_RELIGHT 0x40 /* the light on it has changed (MarkLitByLight), or a light itself has */

typedef struct {
    s32 unk00;
    s32 unk04;
    u8 unk08;
    u8 unk09;
    u8 unk0A;
    u8 unk0B;
    s32 unk0C;
    void *unk10;
    s16 unk14;
    s16 unk16;
    void *unk18;
} ObjectTrack;

/* A place on an object where a shot comes out. Its turns are added to those of the attack. */
typedef struct {
    s16 maxTurn;
    s16 maxTilt;
    s16 turn;
    s16 tilt;
    s16 unk08; /* unk0A, slowed down with the object (UpdateVelocity) */
    s16 unk0A;
    RotMatrix rotation;
    ObjectNode *node;
} ObjectChannel;

/* One of the spheres that an object can be hit in. */
typedef struct HitSphere {
    struct HitSphere *next;
    u8 unk04[0x30];
    Vec3 position;
    Vec3 step; /* how far it has moved */
    u8 unk4C[5];
    u8 flags; /* 0x40, of the first: new, so its object has no bounds yet (MoveSpheres) */
    u8 unk52[2];
    s32 radius;
} HitSphere;

struct Object {
    Object *next;
    ObjectNode *unk04;
    ObjectNode *children;
    Vec3 offset; /* from its parent, turned with it */
    Turn turn;   /* the same way, or relative to the parent */
    RotMatrix rotation;
    Vec3 position;
    Vec3 lastStep;
    Object *holder; /* the warrior that holds this one. Name guessed. */
    u8 unk50;
    u8 nodeFlags; /* NODE_ */
    u8 unk52;
    u8 unk53;
    u8 unk54[4];
    void *faces;    /* of the model: ModelFace, */
    void *vertices; /* and GroundVertex */
    void *unk60;
    s32 flags;
    Vec3 lastPosition;
    s16 unk74;
    s16 unk76;
    s16 unk78;
    s16 unk7A;
    void *animData;
    s32 unk80;
    s16 animSpeed;
    u8 trackCount;
    u8 channelCount;
    ObjectTrack *tracks;
    ObjectChannel *channels;
    s8 controlIndex; /* into g_controlHandlers */
    s8 updateIndex;  /* into g_updateHandlers */
    s8 kind; /* OBJECT_ */
    s8 overrideIndex; /* into g_overrideHandlers, instead of updateIndex when above 0 */
    HitSphere *spheres;
    SVECTOR unk98;
    s16 timer;
    s16 hitTime;
    /* A pointer to an array, or with bit 0 set the one element itself. */
    union {
        s32 value;
        s32 *array;
    } unkA4;
    Vec3 velocity;
    s16 heading;       /* 0x1000 is a full turn */
    s16 targetHeading; /* what heading turns towards (FaceVelocity) */
    s16 unkB8;
    s16 unkBA;
    struct Ground *ground; /* see world.h */
    s16 groundIndex;
    s16 unkC2;
    void *data;
    ObjectNode *unkC8;
    u8 red;
    u8 green;
    u8 blue;
    u8 unkCF;
    s32 size; /* bytes to clone, with everything the object owns */
};

/* One of the ways a weapon can be used. */
typedef struct {
    u32 unk00_0 : 1;
    u32 unk00_1 : 1; /* needs somebody to hit, and moves on to them (SpawnHitEffect) */
    u32 unk00_2 : 1;
    u32 unk00_3 : 1;
    u32 unk00_4 : 1;
    u32 unk00_5 : 1; /* flies up or down too (LaunchShot) */
    u32 unk00_6 : 1;
    u32 unk00_7 : 1;
    u32 unk00_8 : 1;
    u32 kind : 4;
    u32 trail : 3; /* frames between two of its puffs of smoke, 0: one in each (StepShot) */
    u32 unk00_16 : 2;
    u32 unk00_18 : 1; /* the model does not tilt */
    u32 unk00_19 : 1;
    u32 unk00_20 : 1;
    u32 unk00_21 : 1;
    u32 unk00_22 : 1;
    u32 unk00_23 : 1;
    u32 unk00_24 : 1;
    u32 unk00_25 : 1;
    u32 unk00_26 : 1;
    u32 unk00_27 : 1;
    u32 unk00_28 : 1;
    u32 unk00_29 : 1;
    u32 unk00_30 : 1;
    u32 unk00_31 : 1;
    u16 unk04; /* bits for whom it can't hit, and for whom it can: see TestAttackOnTarget */
    u16 unk06;
    s8 minCount; /* a random number in ProjectileData.unk1C: at least minCount, and up to */
    s8 spread;   /* spread more (InitShot) */
    s16 scatter; /* how far a shot may go off to a side */
    s16 unk0C;
    s16 maxTurn; /* towards its target (HomeShot) */
    s16 turn;    /* added to the heading of a shot, */
    s16 tilt;    /* and to its pitch */
    s32 unk14;
    s32 unk18;
    s32 push; /* added to the speed of a shot that is steered (SteerShot) */
    s16 unk20;
    s16 unk22;
    s32 gravity;
    s32 bounce; /* what is left of the speed upwards of a shot when it hits the ground */
    s16 delay; /* frames between two shots (FireWeaponShots) */
    s16 unk2E;
    s8 shotCount;
    s8 unk31; /* how many of the shots come with the model 0 of the weapon */
    u8 unk32;
    u8 unk33;
    s16 changeFrames; /* how long the MoverChange lasts that it makes, 0 for none, */
    s16 changeAmount; /* and its amount. Its kind is that of the attack (SpawnHitEffect) */
    s16 pitch; /* below 0: aimed so that it falls on its target (AimShot) */
    s16 unk3A;
    s16 damage;
    s16 cost; /* energy taken from WarriorData.energy (UpdateWarriorWeapons) */
    u8 unk40[2];
    u16 unk42;
} Attack;

typedef struct {
    u16 unk00; /* a bit for each of parts: 0x01 for a Summon, 0x08 for a Weapon */
    u16 unk02;
    s8 side; /* -1 for none */
    u8 unk05;
    u16 unk06;
    s8 sheet; /* index into g_gameSheets */
    s8 unk09;
    s8 unk0A;
    s8 level; /* index into attacks */
    u16 unk0C;
    s16 unk0E;
    u16 unk10;
    u16 unk12;
    s16 unk14; /* where a shot starts: how far ahead, */
    s16 unk16; /* and how high (InitShot) */
    SfxBank *sounds;
    void *parts[3]; /* each a Summon or a Weapon */
    Object *models[4]; /* the last one is optional? */
    s32 soundRange;
    s32 unk3C;
    s16 unk40;
    s16 delay; /* frames before the first shot */
    s16 unk44; /* for ShakeCamera */
    s16 unk46;
    u8 chances[8]; /* of each attack, for a shot that is over: the first at least as high as a
                    * random number (UpdateShot) */
    Attack attacks[1]; /* as many as the weapon has levels */
} Weapon;

#define WEAPON_ATTACK(weapon) (&(weapon)->attacks[(weapon)->level])

/* A weapon in use. */
typedef struct {
    Weapon *weapon;
    u16 key; /* names the slot in calls (GetSlotTarget) */
    u16 unk06;
    ObjectNode *unk08; /* where the shot starts, NULL for the object itself */
    Object *target;
    s32 unk10;
    s32 unk14;
} WeaponSlot;

/* Another shot that a shot has met. */
typedef struct {
    Object *object;
    u32 time;
    u32 until; /* it does not count again before */
} ShotContact;

typedef struct {
    Object *owner;
    WeaponSlot slot;
    u16 unk1C; /* the low four bits are the level of the weapon when it fired */
    u16 unk1E;
    u8 unk20;
    u8 unk21;
    u8 unk22;
    s8 voice; /* of the sound that it makes, -1 for none */
    u32 firedTime; /* the time when it was fired */
    ShotContact contacts[8];
    Object *hits[6];
    u16 hitTimes[6];
    Vec3 pushes[6]; /* what each hit does to the speed (GetContactPush) */
    u8 hitCount;
    u8 unkF5;
    s16 unkF6[3];
    s16 unkFC; /* unkF6 has been set */
    s16 unkFE;
    s16 unk100;
} ProjectileData;

#define PROJECTILE_ATTACK(data) (&(data)->slot.weapon->attacks[(data)->unk1C & 0xF])

/* How something moves. Copied as a whole. */
typedef struct {
    s32 speed;
    s32 unk04;
    s32 unk08;
    s32 unk0C;
    s32 unk10;
    s32 unk14;
    s32 unk18;
    s32 unk1C;
    s32 unk20;
    s32 unk24;
    s32 unk28;
    s32 unk2C;
    s32 unk30;
} MoveParams;

typedef struct {
    void *unk00;
    s32 time;
} MoverEffect;

typedef struct {
    Object *object;
    Vec3 unk04;
    Vec3 unk10;
    s32 unk1C;
    u32 unk20;
    u32 unk24; /* a time, compared with that of the scratchpad (CanAddContact) */
} Contact;

/* Something that changes how an object moves for a while. */
typedef struct {
    s8 kind; /* index into MoverData.totals */
    u8 frames; /* left. 0: not used */
    s16 amount;
    Object *source;
} MoverChange;

/* The data of a warrior starts with the same members. */
typedef struct {
    s32 input;
    s8 unk04;
    u8 unk05;
    s16 unk06;
    u16 unk08;
    u16 unk0A;
    u16 unk0C;
    s16 unk0E;
    s16 unk10;
    s16 unk12;
    MoveParams move;
    s32 unk48;
    s32 unk4C;
    Vec3 unk50;
    MoverEffect effects[7];
    s32 unk94;
    s32 totals[11]; /* of the changes, by kind. For kinds 5 and 7 the source */
    MoverChange changes[20];
    Contact contacts[15];
} MoverData;

/* One side of a fight. */
typedef struct {
    s16 flags;
    s8 side;
    s8 character; /* index into the character functions at 800C9170 */
    MoveParams move;
    u16 unk38;
    u16 unk3A;
    u8 sheet; /* index into g_gameSheets */
    u8 unk3D;
    s16 unk3E;
    s16 unk40; /* how far the model may lean over when it turns, */
    s16 unk42; /* and how much of that at a time (UpdateVelocity) */
    struct Anim *anims[16];
    Object *object;
    Object *objects[3]; /* the first is the fighter itself */
    void *sounds;
    s16 maxHealth;
    s16 maxEnergy;
    s16 unk9C; /* energy won back at a time, */
    s16 unk9E; /* and the frames between two times (UpdateWarriorEnergy) */
    Weapon *weapons[3];
    Weapon *unkAC;
    Weapon *unkB0[1];
    s16 unkB4;
    s16 unkB6;
    s32 unkB8;
    s16 unkBC;
    s16 unkBE;
    s16 shotCosts[3]; /* the energy that each weapon takes, -1 without one */
    u8 tints[2][4];   /* added to the colours of the character, for each side */
    char name[0x12];
} Side;

/* How a warrior comes into the fight: at a place, after some frames (SteerEnteringWarrior). */
typedef struct {
    ObjectNode *unk00;
    s16 delay; /* frames left */
    s16 unk06;
    Vec3 position;
    Vec3 velocity;
} Entry;

struct WarriorData {
    MoverData mover;
    s32 flags;
    s16 health;
    s16 maxHealth;
    s16 energy;
    s16 maxEnergy;
    s16 unk3C8;
    s16 unk3CA;
    s32 unk3CC;
    s16 unk3D0;
    s8 unk3D2;
    s8 unk3D3;
    u16 fullEnergyFrames; /* frames left with full energy (UpdateWarriorEnergy) */
    s16 unk3D6;
    Entry entry;
    s16 unk3F8;
    u16 unk3FA;
    s32 opponentDistance; /* how far unk400 is, */
    Object *opponent; /* an opponent (ChooseDefence) */
    s32 otherDistance;     /* how far unk408 is, */
    Object *other; /* something else of interest, with unk92 == 5 (SenseNearby) */
    s32 threatDistance; /* how far unk410 is, */
    Object *threat; /* a projectile or creature that comes near */
    WeaponSlot weapons[3];
    WeaponSlot unk45C;
    Object *unk474[3];
    Object *unk480[3];
    Object *unk48C[3];
    u32 unk498[3];
    Object *unk4A4;
    Object *unk4A8;
    Side *side;
    void *unk4B0;
    void *unk4B4;
    Object *unk4B8; /* what holds the warrior, */
    Weapon *unk4BC; /* and the weapon it came from (CatchShot) */
    void *unk4C0;
};

/* What some characters keep in WarriorData.unk4C0. */
typedef struct {
    u8 unk00[0x30];
    Object *object;
} HeldObject;

/* What a warrior can summon or drop. */
typedef struct {
    u8 unk00;
    s8 side; /* -1 for none */
    u8 unk02;
    s8 sheet; /* index into g_gameSheets */
    s16 unk04;
    s16 damage;
    s16 unk08;
    s16 unk0A;
    Object *model;
    u16 unk10;
    u8 delay; /* frames before the next one: at least delay, and less than delay + spread */
    u8 spread; /* 0: only one */
    s16 unk14;
    s16 unk16;
    MoveParams move;
    void *unk4C[4];
    SfxBank *sound;
    s16 soundRange;
    u16 unk62; /* how rarely it makes its sound, 0: all the time */
    s16 count;
    s16 maxCount;
} Summon;

typedef struct {
    MoverData mover;
    Summon *kind;
    u8 unk3C0; /* frames until it turns another way */
    u8 unk3C1;
    u16 frequency; /* of the sound it makes, */
    s16 voice;     /* the voice that plays it, -1 for none, */
    s16 unk3C6;
    SfxSample *sound; /* and the sound itself */
    s32 unk3CC;
    s32 unk3D0;
    Object *unk3D4; /* the nearest one hit, */
    s32 unk3D8;     /* and how far it is */
    WeaponSlot slot;
} SummonData;

#endif
