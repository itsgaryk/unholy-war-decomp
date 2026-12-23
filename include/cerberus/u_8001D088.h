#ifndef U_8001D088_H
#define U_8001D088_H

#include "fixed.h"
#include "sdk.h"
#include "strategy.h"
#include "types.h"

/* A side of the space that a camera sees. The normal points inwards. */
typedef struct {
    s32 distance;
    s16 x;
    s16 y;
    s16 z;
    s16 pad;
} Plane;

/* From where to where the map is looked at (func_80031220). */
typedef struct {
    s16 unk00;
    s16 heading;
    s16 unk04; /* taken off the heading where the pad is read (func_80054F5C) */
    s16 unk06;
    s32 screen; /* the distance for gte_SetGeomScreen */
    Vec3 from;  /* x alone is the distance, in a view that moves to another place */
    Vec3 to;
} View;

/* The names of the planes are a guess. */
typedef struct {
    u8 flags; /* 2: the thing tested last is in view */
    u8 unk01;
    s16 unk02;
    View view;
    u16 x; /* what it covers of the screen */
    s16 y;
    u16 width;
    s16 height;
    u8 unk30[0x28];
    Plane front;
    Plane left;
    Plane top;
    Plane right;
    Plane bottom;
    u8 unk94[0x20];
    u32 range; /* how far it sees from the front plane */
    s32 unkB8;
    u8 unkBC[0x10];
    void (*unkCC)(void *window); /* called each frame by func_8005B874, */
    void (*unkD0)(void *window); /* this one first */
} Camera;

/* One step of a trail: where the thing was, and two points of it. */
typedef struct {
    MATRIX matrix;
    SVECTOR start; /* pad is 1 while the step is shown */
    SVECTOR end;
} TrailStep;

typedef struct {
    u8 unk00[8];
    u8 length; /* number of steps */
    u8 unk09;
    u8 left; /* steps that are still shown after the thing stopped */
    u8 flags;
    u8 unk0C[8];
    s16 next; /* negative for a trail that starts */
    s16 current;
    TrailStep *steps;
} Trail;

typedef struct {
    SVECTOR position;
    SVECTOR normal;
} ModelVertex;

/* Which two vertices of the model leave the trail. */
typedef struct {
    u16 unk00[2];
    u16 start;
    u16 unk06[2];
    u16 end;
} TrailEnds;

extern Camera D_80124764[1];
extern s32 D_8011DFC0;
extern s32 D_8011DFC4;
extern Camera *D_800DDD58; /* the one that is drawn for */

s32 func_8001D090(Vec3 *position, s32 reach);
s32 func_8001D2BC(Trail *trail, ModelVertex *vertices, TrailEnds *ends, s8 active);

#endif
