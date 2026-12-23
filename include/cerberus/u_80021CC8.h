#ifndef U_80021CC8_H
#define U_80021CC8_H

#include "world.h"

/* A way from one sector to another? */
typedef struct {
    u8 unk00[8];
    u8 sector; /* the one that it leads to, 0xFF for none */
} Passage;

/* A place that a path over the ground comes through: an edge between two faces. */
typedef struct {
    s16 unk00;
    u8 sector; /* 0xFF for none? */
    s8 kind;   /* negative at the end? */
    Passage *unk04;
    void *unk08;
    Vec3 *left; /* the ends of the edge */
    Vec3 *right;
} PathStep;

/* What a path becomes: the points where it has to turn or where something happens. */
typedef struct {
    Vec3 position;
    u8 flags;
    u8 sector;
} Waypoint;

/* Waypoint.flags, and the last argument of func_800221E0 */
#define WAYPOINT_LAST 0x10
#define WAYPOINT_SECTOR 0x20
#define WAYPOINT_END 0x40
#define WAYPOINT_REPEAT 0x80

/* The end of a path while it is followed. */
typedef struct {
    s16 unk00;
    u8 step;  /* the first one that has not been passed */
    u8 count; /* of g_waypoints */
    s32 length;
    Vec3 position;
} PathTracer;

extern PathStep D_800DF010[];
extern Waypoint D_800DE9D0[];

void func_80021CC8(void);
void func_800221E0(PathTracer *tracer, s32 last, Vec3 *move, s32 flags);

/* Functions of other areas that no header declares yet. */
void func_8005B874(void);

#endif
