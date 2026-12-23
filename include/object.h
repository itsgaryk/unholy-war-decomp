#ifndef OBJECT_H
#define OBJECT_H

#include "sdk.h"
#include "fixed.h"
#include "scratch.h"

/*
 * The objects of a scene and the data behind them: warriors, projectiles, pick-ups and effects.
 *
 * An Object is allocated in one block with everything it owns behind it, and is made by cloning a
 * loaded one (func_800518CC). `data` points to what the kind of object needs: MoverData for
 * whatever moves by itself (WarriorData for a warrior), ProjectileData for a projectile.
 *
 * Names are guesses from use unless a comment gives the evidence. Unknown members are named after
 * their offset, and ranges that nobody has looked at yet are byte arrays.
 */

typedef struct Object Object;
typedef struct ObjectNode ObjectNode;
typedef struct WarriorData WarriorData;

/* A part in the tree below an object. Links are to the next part and the first child. */
struct ObjectNode {
    ObjectNode *unk00;
    ObjectNode *next;
    ObjectNode *child;
    u8 unk0C[0x14];
    RotMatrix rotation;
    Vec3 position;
    u8 unk40[0x10];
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
    s32 unk60;
    u8 unk64[0xC];
    s32 unk70;
};

/* Kinds of Object.unk92, from the functions that test it. */
enum {
    OBJECT_WARRIOR = 1,
    OBJECT_PROJECTILE = 2,
    OBJECT_SUMMONED = 3
};

/* Object.nodeFlags */
#define NODE_VISIBLE 0x01
#define NODE_FREE 0x08 /* the block may be cloned into again */
#define NODE_DELETE 0x20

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

typedef struct {
    s32 unk00;
    s16 unk04;
    s16 unk06;
    u8 unk08[0x18];
    void *unk20;
} ObjectChannel;

struct Object {
    Object *next;
    ObjectNode *unk04;
    ObjectNode *children;
    u8 unk0C[0x14];
    RotMatrix rotation;
    Vec3 position;
    Vec3 unk40;
    Object *unk4C; /* the warrior that holds this one? */
    u8 unk50;
    u8 nodeFlags; /* NODE_ */
    u8 unk52;
    u8 unk53;
    u8 unk54[8];
    u16 unk5C;
    u16 unk5E;
    void *unk60;
    s32 flags;
    Vec3 lastPosition;
    s16 unk74;
    s16 unk76;
    s16 unk78;
    s16 unk7A;
    void *unk7C;
    s32 unk80;
    s16 unk84;
    u8 trackCount;
    u8 channelCount;
    ObjectTrack *tracks;
    ObjectChannel *channels;
    s8 unk90;
    s8 unk91;
    s8 unk92; /* OBJECT_ */
    s8 unk93;
    s32 unk94;
    u8 unk98[8];
    s16 timer;
    s16 unkA2;
    /* A pointer to an array, or with bit 0 set the one element itself. */
    union {
        s32 value;
        s32 *array;
    } unkA4;
    Vec3 velocity;
    s16 heading;       /* 0x1000 is a full turn */
    s16 targetHeading; /* what heading turns towards (func_800525D4) */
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
    u32 unk00_0 : 3;
    u32 unk00_3 : 1;
    u32 unk00_4 : 2;
    u32 unk00_6 : 1;
    u32 unk00_7 : 1;
    u32 unk00_8 : 1;
    u32 kind : 4;
    u32 unk00_13 : 7;
    u32 unk00_20 : 1;
    u32 unk00_21 : 1;
    u32 unk00_22 : 1;
    u32 unk00_23 : 7;
    u32 unk00_30 : 1;
    u32 unk00_31 : 1;
    s16 unk04; /* bits for whom it can hit, see func_800407A4 */
    s16 unk06;
    u8 unk08[0xC];
    s32 unk14;
    u8 unk18[8];
    s16 unk20;
    s16 unk22;
    u8 unk24[0xA];
    s16 unk2E;
    u8 unk30[2];
    u8 unk32;
    u8 unk33;
    u8 unk34[8];
    s16 damage;
    s16 cost; /* energy taken from WarriorData.energy (func_80056DDC) */
    u8 unk40[4];
} Attack;

typedef struct {
    u8 unk00[0x64];
    s16 unk64;
    s16 unk66;
} WeaponLimit;

typedef struct {
    s32 unk00; /* a bit for each of limits */
    s8 unk04;
    u8 unk05;
    u8 unk06[3];
    s8 unk09;
    s8 unk0A;
    s8 level; /* index into attacks */
    s16 unk0C;
    s16 unk0E;
    u8 unk10[0xC];
    WeaponLimit *limits[3];
    u8 unk28[0x18];
    s16 unk40;
    u8 unk42[0xE];
    Attack attacks[1]; /* as many as the weapon has levels */
} Weapon;

#define WEAPON_ATTACK(weapon) (&(weapon)->attacks[(weapon)->level])

typedef struct {
    Object *owner;
    Weapon *weapon;
    u8 unk08[8];
    s32 unk10;
    u8 unk14[8];
    u16 unk1C; /* the low four bits are the level of the weapon when it fired */
    u8 unk1E[2];
    u8 unk20;
    u8 unk21;
    u8 unk22;
    u8 unk23;
    s32 unk24;
    u8 unk28[0x60];
    Object *hits[6];
    u16 hitTimes[6];
    u8 unkAC[0x48];
    u8 hitCount;
} ProjectileData;

#define PROJECTILE_ATTACK(data) (&(data)->weapon->attacks[(data)->unk1C & 0xF])

/* How something moves. Copied as a whole. */
typedef struct {
    s32 speed;
    s32 unk04;
    s32 unk08;
    s32 unk0C;
    s32 unk10;
    s32 unk14;
    s32 unk18;
    u8 unk1C[4];
    s32 unk20;
    u8 unk24[4];
    s32 unk28;
    s32 unk2C;
    s32 unk30;
} MoveParams;

typedef struct {
    void *unk00;
    s16 unk04;
    u8 unk06[2];
} MoverEffect;

typedef struct {
    Object *object;
    u8 unk04[0xC];
    Vec3 unk10;
    s32 unk1C;
    s32 unk20;
    s32 unk24; /* a time, compared with that of the scratchpad (func_8004DEB4) */
} Contact;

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
    u8 unk98[0x10];
    s32 unkA8;
    s32 unkAC;
    s32 unkB0;
    s32 unkB4;
    s32 unkB8;
    s32 unkBC;
    s32 unkC0;
    u8 unkC4[0xA0];
    Contact contacts[15];
} MoverData;

typedef struct {
    Weapon *weapon;
    u16 unk04;
    u16 unk06;
    s32 unk08;
    s32 unk0C;
    s32 unk10;
    s32 unk14;
} WeaponSlot;

/* One side of a fight. */
typedef struct {
    u16 flags;
    s8 side;
    s8 character; /* index into the character functions at 800C9170 */
    MoveParams move;
    u8 unk38[6];
    s16 unk3E;
    u8 unk40[0x44];
    Object *object;
    u8 unk88[0xC];
    void *sounds;
    u8 unk98[4];
    s16 unk9C; /* WarriorData.unk3D0 starts at one of these (func_80056C10) */
    s16 unk9E;
    Weapon *weapons[3];
    Weapon *unkAC;
    Weapon *unkB0[1];
    s32 unkB4;
    s32 unkB8;
    u8 unkBC[2];
    s16 unkBE;
    u8 unkC0[2];
    s16 unkC2;
    u8 unkC4[0x1C];
} Side;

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
    s16 unk3D4;
    s16 unk3D6;
    ObjectNode *unk3D8;
    s16 unk3DC;
    s16 unk3DE;
    Vec3 unk3E0;
    Vec3 unk3EC;
    s16 unk3F8;
    s16 unk3FA;
    s32 unk3FC;
    s32 unk400;
    u8 unk404[4];
    s32 unk408;
    s32 unk40C;
    s32 unk410;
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
    u8 unk4B8[8];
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
    u8 unk03;
    s16 unk04;
    s16 damage;
    s16 unk08;
    s16 unk0A;
    Object *model;
    s32 unk10;
    s16 unk14;
    s16 unk16;
    MoveParams move;
    void *unk4C[4];
    s32 sound;
    u8 unk60[4];
    s16 count;
    s16 maxCount;
} Summon;

typedef struct {
    MoverData mover;
    Summon *kind;
    u8 unk3C0[4];
    s16 unk3C4;
    s16 unk3C6;
    s32 unk3C8;
    s32 unk3CC;
    s32 unk3D0;
    u8 unk3D4[0x10];
    void *unk3E4;
} SummonData;

#endif
