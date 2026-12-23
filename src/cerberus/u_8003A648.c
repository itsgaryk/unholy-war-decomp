#include "common.h"
#include "u_80034748.h"
#include "u_80038CA0.h"
#include "u_8003A648.h"
#include "u_8004D55C.h"
#include "u_8005242C.h"
#include "u_800539F8.h"
#include "u_8005CCB0.h"
#include "u_8007E290.h"
#include "u_8005A098.h"
#include "u_80038560.h"
#include "u_80098270.h"
#include "u_8006082C.h"
#include "u_80079138.h"
#include "u_8009A3DC.h"
#include "u_800A8698.h"
#include "u_8002F7F4.h"
#include "u_800821EC.h"
#include "u_800634F0.h"
#include "u_80099C40.h"
#include "settings.h"
#include "gte.h"

MapPos D_800DE8CC;
MapPos D_800DE924;
s32 D_800DE750;
s32 D_800DE754;
s32 D_800DE758;
Map *D_800DE958;
MapSetup *D_800DE990;
MapColumn *D_800DE97C;
s16 D_800DE8D8;
Ground *D_800DE984;
s32 D_800DE9C4;
PieceInfo *D_800DE980;
s32 D_800DE90C;
s16 D_800DE75C;

s32 func_8003A648(s32 unused, s32 character, CellRef *cell)
{
    PieceInfo *info = &D_800DE980[character];

    if (info->terrain[MAP_CELL(cell)->terrain].effect != 7) {
        return func_80078604(cell, character) != 0;
    }
    return -1;
}

void func_8003A700(MapPos *pos, Vec3 *position)
{
    GroundFace *faces[2];
    s32 i;
    s32 j;

    GET_CELL_FACES(pos->x, pos->y, faces);
    position->x = position->y = position->z = 0;
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 2; j++) {
            VEC_ADD(position, position, &D_800DE984->vertices[faces[j]->vertices[i]]);
        }
    }
    position->x = (position->x >> 3) << 5;
    position->y = (position->y >> 3) << 5;
    position->z = (position->z >> 3) << 5;
    VEC_ADD(position, position, &D_800DE984->position);
    if (!func_80035F58(D_800DE984, faces[0], position)) {
        faces[0] = faces[1];
    }
    func_800353B4(D_800DE984, faces[0] - D_800DE984->faces, position, position);
}

void func_8003A934(s32 level)
{
    s32 side;
    s32 i;
    s32 flags;
    TeamUnit *unit;

    func_80098F48((u8 *)&D_8011DFB0, 0, 0x18);
    D_800DDD30 = 2;
    flags = g_flags | 0x1040;
    g_flags = flags;
    if (level != 0) {
        g_unkBA = level;
        D_800DE9AC = MAP_CELL(&D_800DE924)->terrain - 1;
        func_80038560();
        g_flags |= 0x50000;
    } else {
        flags = (flags | 0x8000) & ~0x40000;
        D_800DE9C0 = 0;
        g_flags = flags;
    }
    for (side = 0; side < 2; side++) {
        unit = D_8011C1C8.teams[side].units;
        for (i = TEAM_UNITS; i != 0; i--, unit++) {
            if (unit->health > 0 && unit->object != NULL) {
                unit->object->nodeFlags |= NODE_DELETE;
            }
        }
    }
    D_8011B704[0]->nodeFlags |= NODE_DELETE;
    D_8011B704[1]->nodeFlags |= NODE_DELETE;
}

static __inline__ void ClearCell(MapCell *cell)
{
    cell->terrain = 16;
    cell->next = OFF_LIST;
    cell->faces[1] = NULL;
    cell->faces[0] = NULL;
}

void func_8003AAE0(void)
{
    s32 column;
    s32 row;
    MapPos pos;
    Object search;

    for (column = 0; column < D_800DE958->width; column++) {
        for (row = 0; row < D_800DE958->height; row++) {
            s32 terrain = D_800DE97C[column][row].terrain;

            ClearCell(&D_800DE97C[column][row]);
            if (g_flags & 0x200000) {
                D_8011C1C8.state.owners[column][row].side = D_8011C1C8.state.owners[column][row].unit = -1;
            }
            pos.x = column;
            pos.y = row - (column >> 1) - (column & 1);
            if (func_8003D2F4(&pos)) {
                D_800DE984 = NULL;
                func_8003C4FC(&pos, &search.position);
                search.flags = 0;
                search.ground = NULL;
                func_8003697C(&search);
                if (search.ground != NULL) {
                    D_800DE984 = search.ground;
                    func_8003A264(search.ground, search.groundIndex, D_800DE97C[column][row].faces);
                }
            }
            D_800DE97C[column][row].terrain = terrain;
        }
    }
}

void func_8003ACA0(TeamUnit *unit, s32 side)
{
    Object *object = func_800518CC(D_8011B728[unit->character]);

    if (object != NULL) {
        u16 heading;

        object->flags |= 0x100;
        heading = unit->heading;
        object->targetHeading = heading;
        object->heading = heading;
        func_8009EB70(&object->rotation, heading + 0x800);
        object->position = unit->position;
        object->lastPosition = object->position;
        object->unk74 = object->unk76 = object->unk78 = object->unk7A = D_800DE958->unk04 >> 5;
    }
    unit->object = object;
}

/* Takes the pieces that are gone after a fight off the map, and puts the one that won on the cell
 * of the fight. Returns that one, NULL without one. */
TeamUnit *func_8003AD84(void)
{
    MapPos pos;
    s32 winnerSide;
    s32 winner;
    TeamUnit *unit;
    PieceEntry *entry;
    MapView *view;
    s32 side;
    s32 i;

    unit = NULL;
    func_8006085C(&winnerSide, &winner);
    for (side = 0; side < 2; side++) {
        for (entry = D_8011DCF4[side], i = 0; entry->unit != -1; entry++, i++) {
            if (func_800607A8(side, i)) {
                D_8011C1C8.teams[1 - side].totals[TOTAL_KILLS]++;
                D_8011C1C8.teams[side].units[entry->unit].health = 0;
                func_8003C8F4(&D_8011C1C8.teams[side].units[entry->unit].position, &pos);
                if (pos.x != D_800DE924.x || pos.y != D_800DE924.y) {
                    SET_CELL_OWNER(&pos, -1, -1);
                }
            } else if (side == winnerSide && i == winner) {
                s32 index = D_8011DCF4[side][i].unit;

                unit = &D_8011C1C8.teams[side].units[index];
                D_8011C1C8.teams[side].current = index;
                func_8003C8F4(&unit->position, &pos);
                SET_CELL_OWNER(&pos, -1, -1);
                SET_CELL_OWNER(&D_800DE924, side, index);
                func_8003A700(&D_800DE924, &unit->position);
                func_8003E424(side, index, 30);
                func_800583FC(side, unit->heading);
                g_flags |= 0x800000;
            }
        }
    }
    if (unit == NULL) {
        SET_CELL_OWNER(&D_800DE924, -1, -1);
    }
    D_800DE9BC = 0;
    view = (MapView *)func_8003C714(D_8011C1C8.state.side);
    D_800DE94C = D_8011C1C8.state.side;
    if (!(g_flags & 0x800000)) {
        D_80124764[0].view.unk00 = view->height & 0xFFF;
        D_80124764[0].view.heading = view->pitch & 0xFFF;
        func_8003A700(&D_800DE924, &D_80124764[0].view.to);
        func_80030C04(&D_80124764[0].view, view->distance, 0x1000, 0x1000);
    }
    func_8005CBDC(D_800DE9B0, 11);
    D_80124764[0].flags |= 1;
    return unit;
}

void func_8003B1B4(void)
{
    s32 side;
    s32 i;

    for (side = 0; side < 2; side++) {
        TeamUnit *unit;

        D_8011BEEC[side].timer = 0;
        for (i = 0, unit = D_8011C1C8.teams[side].units; i < TEAM_UNITS; i++, unit++) {
            if (unit->health > 0) {
                Object *object = func_800518CC(D_8011B728[unit->character]);

                if (object != NULL) {
                    u16 heading;

                    object->flags |= 0x100;
                    heading = unit->heading;
                    object->targetHeading = heading;
                    object->heading = heading;
                    func_8009EB70(&object->rotation, heading + 0x800);
                    object->position = unit->position;
                    object->lastPosition = object->position;
                    object->unk74 = object->unk76 = object->unk78 = object->unk7A =
                        (u32)D_800DE958->unk04 >> 5;
                }
                unit->object = object;
                func_80077E70(unit, side, i);
            }
        }
    }
}

__inline__ void func_8003B33C(Team *team)
{
    TeamUnit *unit;
    s32 i;

    if (team->current == TEAM_UNITS || team->units[team->current].health <= 0) {
        unit = team->units;
        for (i = 0; i < TEAM_UNITS; i++, unit++) {
            if (unit->health > 0) {
                break;
            }
        }
        team->current = i;
    }
}

/* Sets how a side looks at the map: how near, how steep and how high. */
static __inline__ void SetView(MapView *view, s16 distanceStep, s16 pitchStep, s16 heightStep)
{
    view->pitchStep = pitchStep;
    view->pitch = D_800C5DA4[view->pitchStep];
    view->distanceStep = distanceStep;
    view->distance = g_flags & 2 ? distanceStep * (20 << 12) + (40 << 12)
                                 : distanceStep * (20 << 12) + (20 << 12);
    view->heightStep = heightStep;
    view->height = heightStep == 2 ? 0x400 : heightStep == 1 ? 0x200 : 0x155;
}

/* Makes everything for the map: a new match, one that was loaded, or the one that a fight
 * interrupted. */
void func_8003B394(void)
{
    s32 i;
    MapView *view;
    TeamUnit *winner;

    func_800825E8();
    func_800AAC14();
    D_800DE758 = 0;
    D_800DE754 = 0;
    if (g_flags & 0x200000) {
        func_80098F48((u8 *)&D_8011C1C8, 0, sizeof(Match));
    }
    if (g_flags & 0x4200000) {
        func_80098F48((u8 *)&D_8011BE5C, 0, sizeof(TurnState));
    }
    func_8003AAE0();
    func_80098F48((u8 *)D_8011BDAC, 0, sizeof(D_8011BDAC));
    func_80098F48((u8 *)D_8011B7B8, 0, sizeof(D_8011B7B8));
    D_800DE990 = (MapSetup *)(D_800DE958 + 1) + D_800C9FA4.unk03;
    if (g_flags & 0x200000) {
        g_flags &= ~0x200000;
        D_8011C1C8.state.highlight = 0;
        switch (D_800C9FA4.unk03) {
        case 0:
            i = func_8005BAE0() & 1;
            break;
        case 2:
            i = D_800DE9AC & 1;
            break;
        case 5:
            i = ~(u16)D_800DE9AC & 1;
            break;
        case 1:
        case 6:
            i = 0;
            break;
        case 3:
        case 4:
            i = 1;
            break;
        }
        D_8011C1C8.state.side = 1 - i;
        D_8011C1C8.state.unk02 = 0;
        D_8011C1C8.state.first = 0;
        D_8011C1C8.state.unk06 = D_800C9FA4.unk03;
        for (i = 0; i < TEAM_UNITS; i++) {
            D_8011BF10[i] = NULL;
            D_8011C1C8.state.sources[i] = D_800DE990->sources[i].pos;
        }
        D_8011C1C8.state.second = 0;
        for (i = 0; i < 20; i++) {
            D_80123738[i] = NULL;
            D_8011C1C8.state.effects[i].turns = 0;
        }
        D_800DE924.x = D_800DE958->width + 1;
        D_8011BE5C.state = TURN_START;
        for (i = 0; i < 2; i++) {
            Team *team = &D_8011C5B4[i];
            s32 j;
            SetupPiece *piece;

            team->totals[TOTAL_AUR] = team->unk04 = D_800DE990->sides[i].aur;
            team->characters = D_800DE990->sides[i].characters;
            team->home.pos = D_800DE990->sides[i].home;
            j = 10;
            piece = D_800DE990->sides[i].pieces;
            do {
                if (piece->character != 0 &&
                    func_80079318(&piece->pos, i, piece->character - 1) != -1) {
                    team->totals[TOTAL_WARRIORS]++;
                }
                piece++;
            } while (--j != 0);
            func_8003B33C(team);
            view = (MapView *)D_8011C1C8.state.unk32C[i];
            SetView(view, 1, 3 - i * 3, 1);
        }
        {
            MapPos pos;

            i = 1 - D_8011C1C8.state.side;
            if (g_flags & (4 << i)) {
                func_8003C8F4(&D_8011C1C8.teams[1 - i].units[0].position, &pos);
            } else {
                func_8003C8F4(&D_8011C1C8.teams[i].units[0].position, &pos);
            }
            func_8003A700(&pos, &D_80124764[0].view.to);
            view = (MapView *)func_8003C714(i);
            D_800DE94C = (s32(*)[4])view - D_8011C1C8.state.unk32C;
            D_80124764[0].view.heading = view->pitch;
            D_80124764[0].view.unk00 = view->height;
            func_80030C04(&D_80124764[0].view, 0xFA000, 0x1000, 0x1000);
            view->distance = 0xFA000;
            g_flags &= ~0x1000;
            func_8005AFEC(0);
        }
    } else {
        for (i = TEAM_UNITS - 1; i >= 0; i--) {
            D_8011BF10[i] = NULL;
        }
        for (i = 19; i >= 0; i--) {
            D_80123738[i] = NULL;
        }
        if (g_flags & 0x4000000) {
            MapPos pos;
            s32 goal;
            s32 unused[8]; /* the original has room on the stack that nothing uses */

            func_8003B1B4();
            g_flags &= ~0x4000000;
            D_800DE924.x = D_800DE958->width + 1;
            D_8011BE5C.state = TURN_START;
            D_800DE94C = D_8011C1C8.state.side;
            view = (MapView *)func_8003C714(D_8011C1C8.state.side);
            view->pitch = D_800C5DA4[view->pitchStep];
            if (g_flags & 2) {
                goal = view->distanceStep * (20 << 12) + (40 << 12);
            } else {
                goal = view->distanceStep * (20 << 12) + (20 << 12);
            }
            view->distance = goal;
            if (view->heightStep != 2) {
                goal = view->heightStep == 1 ? 0x200 : 0x155;
            } else {
                goal = 0x400;
            }
            view->height = goal;
            D_80124764[0].view.heading = view->pitch;
            D_80124764[0].view.unk00 = view->height;
            if (D_8011C5B4[D_8011C1C8.state.side].current == NO_UNIT) {
                func_8003B33C(&D_8011C1C8.teams[D_8011C1C8.state.side]);
            }
            func_8003C8F4(&D_8011C1C8.teams[D_8011C1C8.state.side]
                               .units[D_8011C5B4[D_8011C1C8.state.side].current]
                               .position,
                          &pos);
            func_8003A700(&pos, &D_80124764[0].view.to);
            func_80030C04(&D_80124764[0].view, 0xFA000, 0x1000, 0x1000);
            view->distance = 0xFA000;
            g_flags &= ~0x1000;
            func_8005AFEC(0);
        } else {
            if (func_8003D2F4(&D_800DE924)) {
                winner = func_8003AD84();
                if (winner == NULL) {
                    D_8011BE5C.state = TURN_START;
                }
                D_800DE924.x = D_800DE958->width + 1;
            } else {
                winner = NULL;
            }
            if (D_8011BE5C.state != TURN_START) {
                func_8003E0E8();
            }
            func_8003B1B4();
            if (winner != NULL) {
                winner->object->nodeFlags |= NODE_VISIBLE;
            }
        }
    }
    D_8011C1C8.state.unk04 = D_800DE9AC;
    D_800DDD30 = 1;
    D_800DE8CC.x = D_800DE958->width + 1;
    func_800782DC();
    func_8007871C();
    for (i = 0; i < 2; i++) {
        Home *home = &D_8011C1C8.teams[i].home;

        if (home->pos.x != -1) {
            home->object = func_8003C678(&home->pos, i + 5);
        }
    }
    D_800DE9C4 = 0;
    D_8011BE5C.unk01 = 0;
    D_8011BE5C.unk03 = 0;
    D_8011BF0C[0] =
        &D_8011C1C8.teams[D_8011C1C8.state.side].units[D_8011C5B4[D_8011C1C8.state.side].current];
    for (i = 0; i < 2; i++) {
        Object *object = func_800518CC(D_8011B704[i]);

        if (object != NULL) {
            object->flags |= 0x500;
            object->nodeFlags |= NODE_VISIBLE;
        }
    }
}

void func_8003BCD0(s32 index)
{
    g_flags |= 0x200;
    func_8006082C(index);
}

s32 func_8003BD04(s32 side, Vec3 *position, u16 *heading)
{
    TeamUnit *unit;

    if (D_8011BE5C.state == 2) {
        return 0;
    }
    unit = &D_8011C1C8.teams[side].units[D_8011C1C8.teams[side].current];
    *position = unit->position;
    *heading = unit->heading;
    return 1;
}

s8 func_8003BD90(MapPos *from, CellRef *to)
{
    GroundFace *toFaces[2];
    GroundFace *fromFaces[2];
    s32 edge;
    s32 i;
    s32 j;
    s32 k;
    GroundFace *face;

    GET_CELL_FACES(from->x, from->y, fromFaces);
    GET_CELL_FACES(to->x, to->y, toFaces);
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 4; j++) {
            edge = j;
            face = func_800362A8(D_800DE984, fromFaces[i], &edge);
            if (face != NULL) {
                for (k = 0; k < 2; k++) {
                    if (face == toFaces[k]) {
                        return 1;
                    }
                }
            }
        }
    }
    return 0;
}

void func_8003BF1C(void)
{
    Object *object = func_800572CC(D_8011C1C8.state.side);

    if (object != NULL) {
        WarriorData *data = object->data;

        data->unk3D6 = 2;
    }
}

/* True if the side being played has no warrior, or one that is busy. */
static __inline__ s8 IsSideBusy(void)
{
    Object *warrior = func_800572CC(D_8011C1C8.state.side);
    s32 busy = 0;

    if (warrior == NULL || ((WarriorData *)warrior->data)->unk3D6 != 0) {
        busy = 1;
    }
    return busy;
}

s32 func_8003BF58(CellRef *cell)
{
    GroundFace *pieces[2];

    if (func_8003D2F4(cell)) {
        GET_CELL_FACES(cell->x, cell->y, pieces);
        if (!IsSideBusy() || (pieces[0]->flags & 4)) {
            return MAP_CELL(cell)->distance;
        }
    }
    return 0x7FFFF000;
}

void func_8003C0A8(GroundFace *face, Vec3 *centre)
{
    s32 i;

    centre->x = centre->y = centre->z = 0;
    for (i = 0; i < 4; i++) {
        VEC_ADD(centre, centre, &D_800DE984->vertices[face->vertices[i]]);
    }
    centre->x = centre->x >> 2 << 5;
    centre->y = centre->y >> 2 << 5;
    centre->z = centre->z >> 2 << 5;
    VEC_ADD(centre, centre, &D_800DE984->position);
}

/* How far a cell is, or NO_DISTANCE off the map. */
static __inline__ s32 CellDistance(MapPos *cell)
{
    if (func_8003D2F4(cell)) {
        return MAP_CELL(cell)->distance;
    }
    return NO_DISTANCE;
}

/* Finds the way of the piece that moves, from a position back to where it stands. */
void func_8003C1AC(Vec3 *position)
{
    MapPos cell;
    MapPos next;
    s32 distance;
    s32 nextDistance;
    s32 count;
    s32 i;

    if (g_flags & 0xC00000) {
        return;
    }
    func_8003C8F4(position, &cell);
    if (cell.x == (D_8011D670 + D_800DE90C)->x && cell.y == (D_8011D670 + D_800DE90C)->y) {
        return;
    }
    if (D_800DE90C != 0 && cell.x == (D_8011D670 + D_800DE90C - 1)->x
        && cell.y == (D_8011D670 + D_800DE90C - 1)->y) {
        D_800DE90C--;
        return;
    }
    D_800DE90C = 0;
    distance = CellDistance(&cell);
    if ((u32)distance >= NO_DISTANCE) {
        return;
    }
    count = 0;
    D_80123798[0] = cell;
    for (;;) {
        count++;
        for (i = 0; i < 6; i++) {
            next.x = cell.x + D_800C5F64[i].x;
            next.y = cell.y + D_800C5F64[i].y;
            if (func_8003D2F4(&next) && func_8003BD90(&next, (CellRef *)&cell)) {
                if (next.x == D_8011D670->x && next.y == D_8011D670->y) {
                    do {
                        D_8011D670[++D_800DE90C] = D_80123798[--count];
                    } while (count != 0);
                    return;
                }
                nextDistance = CellDistance(&next);
                if ((u32)nextDistance < (u32)distance) {
                    D_80123798[count] = next;
                    if (nextDistance == 0) {
                        return;
                    }
                    distance = nextDistance;
                }
            }
        }
        cell = D_80123798[count];
    }
}

void func_8003C4FC(MapPos *pos, Vec3 *position)
{
    GroundFace *faces[2];

    position->x = pos->x * (D_800DE958->right - D_800DE958->left) / (D_800DE958->width - 1) + D_800DE958->left;
    position->y = 0;
    position->z = pos->y * D_800DE958->unk04 + D_800DE958->top + ((s32)(pos->x * D_800DE958->unk04) >> 1);

    if (func_8003D2F4(pos)) {
        GET_CELL_FACES(pos->x, pos->y, faces);
        if (faces[0] != NULL) {
            func_800353B4(D_800DE984, faces[0] - D_800DE984->faces, position, position);
        }
    }
}

__inline__ Object *func_8003C678(MapPos *pos, s32 kind)
{
    Object *object = func_800518CC(D_8011B6F8[kind]);

    if (object != NULL) {
        func_8003A700(pos, &object->position);
        object->lastPosition = object->position;
        object->unk74 = object->unk76 = object->unk78 = object->unk7A = (u32)D_800DE958->unk04 >> 5;
    }
    return object;
}

s32 *func_8003C714(s32 side)
{
    if (!(g_flags & (4 << side)) || g_flags & (8 >> side)) {
        return D_8011C1C8.state.unk32C[side];
    }
    return D_8011C1C8.state.unk32C[1 - side];
}

s16 func_8003C768(void)
{
    return D_8011C1C8.state.unk04;
}

void func_8003C778(s16 value)
{
    D_8011C1C8.state.unk04 = value;
}

s32 func_8003C788(Vec3 *position)
{
    if (IsSideBusy()) {
        Team *team = &D_8011C1C8.teams[D_8011C1C8.state.side];

        if (D_8011BEEC[D_8011C1C8.state.side].timer != 0) {
            *position = team->units[D_8011BEEC[D_8011C1C8.state.side].unit].object->position;
        } else if (g_flags & 0x2000 && team->current != TEAM_UNITS) {
            *position = D_8011BF0C[0]->position;
        } else {
            *position = D_80124764[0].view.to;
        }
        return 1;
    }
    return 0;
}

/* The cell of the map that holds a position. */
s8 func_8003C8F4(Vec3 *position, MapPos *cell)
{
    GroundFace *faces[2];
    MapPos next;
    s32 i;
    s32 j;

    cell->x = FixedMul(position->x - D_800DE958->left, 0x1279, 12) / (s32)D_800DE958->unk04;
    cell->y = (position->z - D_800DE958->top) / (s32)D_800DE958->unk04 - (cell->x >> 1);
    if ((g_flags & 0x40002) == 2) {
        if (func_8003D2F4(cell)) {
            GET_CELL_FACES(cell->x, cell->y, faces);
            for (i = 0; i < 2; i++) {
                if (func_80035F58(D_800DE984, faces[i], position)) {
                    return 1;
                }
            }
        }
        for (i = 0; i < 6; i++) {
            next.x = cell->x + D_800C5F64[i].x;
            next.y = cell->y + D_800C5F64[i].y;
            if (func_8003D2F4(&next)) {
                GET_CELL_FACES(next.x, next.y, faces);
                for (j = 0; j < 2; j++) {
                    if (func_80035F58(D_800DE984, faces[j], position)) {
                        *cell = next;
                        return 1;
                    }
                }
            }
        }
    }
    return 0;
}

__inline__ s32 func_8003CBEC(s32 side, MapPos *cell)
{
    s32 found[2];

    GET_CELL_OWNER(cell, &found[0], &found[1]);
    if (side == found[0]) {
        return found[1];
    }
    return NO_UNIT;
}

s32 func_8003CC64(s32 mask, s32 side)
{
    s32 heading;

    func_8003CE9C();
    heading = func_8003CD50();
    if (mask & 1) {
        D_8011BDFE[side][0] = heading;
    }
    if (mask & 2) {
        D_8011BE12[side][0] = heading;
    }
    return heading;
}

void func_8003CCF0(void)
{
    D_8011BDFE[0][0] = D_8011BE12[0][0] = 0x1002;
    D_8011BDFE[1][0] = D_8011BE12[1][0] = 0x1002;
}

void func_8003CD1C(void)
{
    D_800DE8CC.x = D_800DE958->width + 1;
    func_8003DE30();
}

static __inline__ s32 UnitAt(s32 side, MapPos *cell)
{
    s32 found[2];
    s32 unit;

    GET_CELL_OWNER(cell, &found[0], &found[1]);
    unit = NO_UNIT;
    if (side == found[0]) {
        unit = found[1];
    }
    return unit;
}

s32 func_8003CD50(void)
{
    s32 found = 0;
    s32 unit = 0;
    s32 owner;
    s32 side;
    s32 base;

    if (!func_8003D2F4(&D_800DE8CC)) {
        return 0x1002;
    }
    for (side = 0; side < 2; side++) {
        owner = UnitAt(side, &D_800DE8CC);
        if (owner != NO_UNIT) {
            found = 1;
            unit = owner;
            break;
        }
    }
    for (base = 0; base < 2; base++) {
        MapPos *pos = &D_8011C1C8.teams[base].home.pos;

        if (pos->x != -1 && D_800DE8CC.x == pos->x && D_800DE8CC.y == pos->y) {
            break;
        }
    }
    return (found << 8) | (unit << 2) | side | (base << 11);
}

/* Moves the marked cell with the pad, and the view of the map with it. */
void func_8003CE9C(void)
{
    Vec3 step;
    MapPos pos;
    GroundFace *faces[2];
    s32 buttons;
    s32 row;
    s32 i;
    s8 found;

    found = func_8003C8F4(&D_80124764[0].view.to, &pos);
    buttons = D_800DDD00[D_8011C1C8.state.side];
    if (buttons & (PAD_UP | PAD_RIGHT | PAD_DOWN | PAD_LEFT)) {
        func_80054F5C(&step, buttons);
        if (!(D_800DDD08[D_8011C1C8.state.side] & (PAD_UP | PAD_RIGHT | PAD_DOWN | PAD_LEFT))) {
            D_800DE750 = 0x333;
        } else if ((D_800DE750 += 0x333) > 0x3000) {
            D_800DE750 = 0x3000;
        }
        VEC_SCALE(&step, &step, D_800DE750, 12);
        if (!func_8003D2F4(&pos)) {
            if (pos.x < 0 && step.x < 0) {
                step.x = 0;
            } else if (pos.x >= D_800DE958->width && step.x > 0) {
                step.x = 0;
            }
            row = pos.y + (pos.x >> 1);
            if (((pos.x & 1 ? row < -1 : row < 0) && step.z < 0) ||
                (row >= D_800DE958->height - 1 && step.z > 0)) {
                step.z = 0;
            }
        }
        VEC_ADD(&D_80124764[0].view.to, &D_80124764[0].view.to, &step);
        found = func_8003C8F4(&D_80124764[0].view.to, &pos);
    }
    if (found && func_8003D2F4(&pos)) {
        if (pos.x != D_800DE8CC.x || pos.y != D_800DE8CC.y) {
            func_8005CBDC(D_800DE9B0, 3);
        }
        D_800DE8CC = pos;
        func_8003DE30();
        func_8003DC94(&D_800DE8CC);
        GET_CELL_FACES(D_800DE8CC.x, D_800DE8CC.y, faces);
        for (i = 0; i < 2; i++) {
            if (!func_80035F58(D_800DE984, faces[0], &D_80124764[0].view.to)) {
                faces[0] = faces[1];
            }
        }
        func_800353B4(D_800DE984, faces[0] - D_800DE984->faces, &D_80124764[0].view.to, &step);
        D_8011BE5C.unk0C = step.y;
    } else {
        D_800DE8CC.x = D_800DE958->width + 1;
        func_8003DE30();
    }
    step.y = D_8011BE5C.unk0C - D_80124764[0].view.to.y;
    if (step.y != 0) {
        if ((u32)(step.y + 0x2000) <= 0x4000) {
            D_80124764[0].view.to.y = D_8011BE5C.unk0C;
        } else {
            D_80124764[0].view.to.y += step.y > 0 ? 0x2000 : -0x2000;
        }
    }
}

s8 func_8003D2F4(MapPos *cell)
{
    s32 row;

    if (cell->x < 0) {
        return 0;
    }
    if (cell->x >= D_800DE958->width) {
        return 0;
    }
    row = cell->y + (cell->x >> 1);
    if (row >= D_800DE958->height - 1) {
        return 0;
    }
    if (cell->x & 1) {
        if (row < -1) {
            return 0;
        }
    } else if (row < 0) {
        return 0;
    }
    return MAP_CELL(cell)->terrain != 0;
}

void func_8003D3C8(s32 side, s32 index)
{
    Team *team = &D_8011C1C8.teams[side];
    TeamUnit *unit = &team->units[index];

    unit->heading = side << 11;
    func_8009EB70(&unit->object->rotation, (side << 11) + 0x800);
}

/* Sends a piece of the side being played to another place. */
void func_8003D438(s32 index, Vec3 *place)
{
    Team *team = &D_8011C1C8.teams[D_8011C1C8.state.side];
    TeamUnit *unit = &team->units[index];
    UnitMove *move;
    MapPos pos;
    s32 length; /* then the part of the way that one frame takes */

    unit->object->position = *place;
    move = &D_8011BEEC[D_8011C1C8.state.side];
    func_8003C8F4(&unit->position, &pos);
    SET_CELL_OWNER(&pos, -1, -1);
    func_8003C8F4(place, &pos);
    func_8003A700(&pos, &unit->position);
    move->step.x = unit->position.x - unit->object->position.x;
    move->step.y = unit->position.y - unit->object->position.y;
    move->step.z = unit->position.z - unit->object->position.z;
    length = VEC_LENGTH_LONG(&move->step);
    if (length < 0x1001) {
        move->timer = 2;
        length = 0x800;
    } else if (length >= 0x14000) {
        move->timer = 7;
        length = 0x249;
    } else {
        length = FixedMul(length - 0x1000, 0x35E5, 18);
        move->timer = ((length * 5) >> 12) + 2;
        length = 0x1000000 / (move->timer << 12);
    }
    VEC_SCALE(&move->step, &move->step, length, 12);
    move->unit = index;
}

s32 func_8003D828(Object *object, GroundFace *from, GroundFace *to)
{
    Vec3 centre;
    MapPos target;
    MapPos start;
    GroundFace *faces[2];
    s32 power;
    u32 distance;
    s32 i;

    if (g_flags & 0xC00000) {
        return 0;
    }
    i = ((WarriorData *)object->data)->side->character;
    power = D_800DE980[i].power;
    if (power == 0) {
        return 0;
    }
    func_8003C0A8(to, &centre);
    func_8003C8F4(&centre, &target);
    if (!func_8003D2F4(&target)) {
        goto fail;
    }
    GET_CELL_FACES(target.x, target.y, faces);
    for (i = 0; i < 2; i++) {
        if (faces[i] == to) {
            break;
        }
    }
    if (i == 2) {
        goto fail;
    }
    func_8003C0A8(from, &centre);
    func_8003C8F4(&centre, &start);
    if (!func_8003BD90(&start, (CellRef *)&target)) {
        return -1;
    }
    distance = func_8003BF58((CellRef *)&target);
    if (distance > (power << 12) + 0xFFF) {
fail:
        return -1;
    }
    return func_8003BF58((CellRef *)&start) == distance;
}

s32 func_8003D9F4(MapPos *from, MapPos *to)
{
    s32 dx = to->x - from->x;
    s32 dy = to->y - from->y;
    s32 ax = dx;
    s32 ay = dy;
    s32 total;

    if (ax < 0) {
        ax = -ax;
    }
    if (ay < 0) {
        ay = -ay;
    }
    total = ax + ay;
    if (ax < ay) {
        if ((dx ^ dy) < 0) {
            total -= ax;
        }
    } else if ((dx ^ dy) < 0) {
        total -= ay;
    }
    return total;
}

#ifndef NON_MATCHING
INCLUDE_ASM("build/cerberus/asm/nonmatchings/u_8003A648", func_8003DA60);
#else
/* What is left: 2 words: one register in the address of the unit. */
void func_8003DA60(void)
{
    s32 side;

    for (side = 0; side < 2; side++) {
        Object *warrior = func_800572CC(side);
        UnitMove *move = &D_8011BEEC[side];
        Team *team = &D_8011C1C8.teams[side];

        if (move->timer > 0) {
            TeamUnit *unit = &team->units[move->unit];

            if (unit->health > 0) {
                if (--move->timer == 0) {
                    unit->object->position = unit->position;
                } else {
                    unit->object->position.x += move->step.x;
                    unit->object->position.y += move->step.y;
                    unit->object->position.z += move->step.z;
                }
                unit->object->lastPosition = unit->object->position;
                unit->object->unk74 = unit->object->unk76 = unit->object->unk78 =
                    unit->object->unk7A = (u32)D_800DE958->unk04 >> 5;
                if (warrior != NULL) {
                    warrior->position = unit->object->position;
                }
                func_800781D4(unit->object, side, move->unit);
            }
        }
    }
}
#endif

s8 func_8003DBEC(s32 side)
{
    TeamUnit *unit = D_8011C1C8.teams[side].units;
    s32 i = TEAM_UNITS;

    do {
        i--;
        if (unit->health > 0) {
            return 0;
        }
        unit++;
    } while (i != 0);
    return 1;
}

Object *func_8003DC44(s32 index)
{
    Object *object = func_80035204(D_8011B6F8[index]);

    if (object != NULL) {
        object->flags &= ~0x800000;
    }
    return object;
}

void func_8003DC94(MapPos *pos)
{
    Object *object;
    GroundFace *faces[2];
    s32 i;
    u32 size;

    if (func_8003D2F4(pos) && !(g_flags & (4 << D_8011C1C8.state.side))) {
        *(MapPos *)&D_800DE8D8 = *pos;
        object = D_8011B704[D_8011C1C8.state.side];
        func_8003A700(pos, &object->position);
        object->lastPosition = object->position;
        size = D_800DE958->unk04 >> 5;
        object->nodeFlags &= ~NODE_VISIBLE;
        object->unk74 = object->unk76 = object->unk78 = object->unk7A = size;
        if (D_8011C1C8.state.side == 0) {
            D_800DE8D0 = 0xFF3F3F;
        } else {
            D_800DE8D0 = 0x3F3FFF;
        }
        GET_CELL_FACES(pos->x, pos->y, faces);
        for (i = 0; i < 2; i++) {
            faces[i]->flags |= 8;
        }
    }
}

void func_8003DE30(void)
{
    GroundFace *pieces[2];
    s32 i;

    if (D_800DE8D8 != -1) {
        GET_CELL_FACES(D_800DE8D8, D_800DE8DA, pieces);
        D_800DE8D8 = -1;
        D_8011B704[0]->nodeFlags |= NODE_VISIBLE;
        D_8011B704[1]->nodeFlags |= NODE_VISIBLE;
        for (i = 0; i < 2; i++) {
            pieces[i]->flags &= ~8;
        }
    }
}

void func_8003DF18(TeamUnit *unit, s32 side, s32 index, s8 taken)
{
    MapPos pos;

    if (unit == D_8011BF0C[0]) {
        D_8011BF0C[0] = NULL;
    }
    func_8003C8F4(&unit->position, &pos);
    unit->health = 0;
    do {
        CellOwner *owner = &D_8011C1C8.state.owners[pos.x][MAP_ROW(&pos)];

        owner->side = -1;
        owner->unit = -1;
    } while (0);
    if (unit->object != NULL) {
        unit->object->nodeFlags |= NODE_DELETE;
    }
    func_80077E70(unit, side, index);
    if (taken) {
        Object *object = func_8003C678(&pos, 11);

        if (object != NULL) {
            object->flags |= 0x800000;
        }
        func_8005CBDC(D_800DE9B0, 20);
        func_80031220(0, 30);
        D_8011C1C8.teams[1 - side].totals[TOTAL_KILLS]++;
    }
}

void func_8003E0E8(void)
{
    D_8011BE5C.unk04 = D_8011BE5C.unk05 = -1;
    D_8011BE5C.unk06 = 0;
    if (!(g_flags & 0x800000)) {
        func_8005904C(0);
        func_8005904C(1);
    }
    D_8011BE5C.state = 1;
    D_8011BE5C.unk01 = 0;
}

__inline__ void func_8003E158(void)
{
    if (D_8011BE7C.unit != NULL) {
        if (D_8011BE7C.colour.cd == 0) {
            D_8011BE7C.unit->object->flags &= ~0x100000;
        } else {
            D_8011BE7C.unit->object->flags |= 0x100000;
            D_8011BE7C.colour.cd = 0;
            *(CVECTOR *)&D_8011BE7C.unit->object->red = D_8011BE7C.colour;
        }
        D_8011BE7C.unit = NULL;
    }
}

void func_8003E210(s32 side, s32 index)
{
    TeamUnit *unit = &D_8011C1C8.teams[side].units[index];

    if (unit != D_8011BE7C.unit) {
        func_8003E158();
        D_8011BE7C.unit = unit;
        D_8011BE7C.side = side;
        func_8005E9FC(&D_8011BE7C.pulse, 2, 0x30003, 0x7F0000);
        D_8011BE7C.colour = *(CVECTOR *)&D_8011BE7C.unit->object->red;
        D_8011BE7C.colour.cd = (unit->object->flags & 0x100000) != 0;
    }
    if (D_8011BE7C.unit != NULL) {
        s32 shade;
        s32 signedShade;

        D_8011BE7C.unit->object->flags |= 0x100000;
        shade = func_8005EA70(&D_8011BE7C.pulse);
        signedShade = (1 - D_8011BE7C.side * 2) * shade;
        D_8011BE7C.unit->object->red = 0x7F - signedShade;
        D_8011BE7C.unit->object->green = 0x7F - shade;
        D_8011BE7C.unit->object->blue = signedShade + 0x7F;
    }
}

void func_8003E424(s32 side, s32 other, s16 time)
{
    D_8011BE90.side = side;
    D_8011BE90.other = other;
    D_8011BE90.time = time;
    D_8011BE90.unk04 = side == D_8011C1C8.state.side;
    if (D_8011BE90.unk04) {
        func_80057E64(side, 1);
    }
    func_80038EB0(0, 0);
}

/* Where the view is, as the object sees it. */
void func_8003E488(Object *object, s32 event)
{
    Vec3 offset;
    RotMatrix inverse;
    RotMatrix saved;

    D_8011BE90.heading = event;
    D_800DE75C = object->heading - D_80124764[0].view.heading;
    TRANSPOSE_MATRIX(&object->rotation, &inverse);
    VEC_SUB(&offset, &D_80124764[0].view.from, &object->position);
    ROTATE_VECTOR(&inverse, &offset, &D_8011BE90.from, &saved);
    VEC_SUB(&offset, &D_80124764[0].view.to, &object->position);
    ROTATE_VECTOR(&inverse, &offset, &D_8011BE90.to, &saved);
}

void func_8003E730(void)
{
    if (D_8011BE90.unk04) {
        if (func_80057E64(D_8011BE90.side, 1)) {
            D_8011BE90.unk04 = 0;
        } else if (D_8011BE90.time == 0) {
            D_8011BE90.time = 1;
        }
    }
    if (D_8011BE90.time != 0) {
        s32 part;

        if (--D_8011BE90.time == 29) {
            Object *warrior = func_800572CC(D_8011BE90.side);
            Vec3 offset;
            RotMatrix saved;

            warrior->velocity.x = warrior->velocity.y = warrior->velocity.z = 0;
            D_80124764[0].view.heading = D_8011BE90.heading;
            warrior->heading = (D_8011BE90.heading + D_800DE75C) & 0xFFF;
            warrior->targetHeading = D_8011BE90.heading;
            func_8009EB70(&warrior->rotation, warrior->heading + 0x800);
            ROTATE_VECTOR(&warrior->rotation, &D_8011BE90.from, &offset, &saved);
            VEC_ADD(&D_80124764[0].view.from, &warrior->position, &offset);
            ROTATE_VECTOR(&warrior->rotation, &D_8011BE90.to, &offset, &saved);
            VEC_ADD(&D_80124764[0].view.to, &warrior->position, &offset);
            D_80124764[0].flags &= ~1;
        }
        part = ((30 - D_8011BE90.time) << 12) / 30;
        func_80038EB0(part, part);
        func_80054604(0x89);
    } else {
        s32 side = D_8011BE90.side;
        Team *team;

        g_flags &= ~0x800000;
        team = &D_8011C1C8.teams[side];
        team->units[D_8011BE90.other].object->nodeFlags &= ~NODE_VISIBLE;
        func_800572CC(side)->flags &= ~0x1000;
        D_8011BF0C[0] = NULL;
        func_8003F524(side, 1);
        D_8011BE5C.state = 5;
    }
}

void func_8003EAFC(MapPos *pos, s32 side, s32 index)
{
    Team *teams = D_8011C1C8.teams;

    teams[1 - side].current = index;
    func_800572F0(1 - side, teams[1 - side].units[index].character);
    D_8011BE90.unk04 = 1;
    func_8009A58C();
    func_80057E64(side, 0);
    D_800DE924 = *pos;
    func_800796A8(side, &D_800DE924);
    D_8011BE90.time = 150;
}

/* Moves a height towards another, by 0x400 at most. */
#define MOVE_HEIGHT(y, goal)                                                  \
    {                                                                         \
        change = (goal) - *(y);                                               \
        if (change < -0x400) {                                                \
            *(y) -= 0x400;                                                    \
        } else if (change > 0x400) {                                          \
            *(y) += 0x400;                                                    \
        } else {                                                              \
            *(y) = (goal);                                                    \
        }                                                                     \
    }

/* The picture fades to a colour. The loop is needed for the match. */
static __inline__ void StartFade(s32 colour)
{
    do {
        D_800DE9BC = 1;
        D_800DE9C0 = colour;
        D_800DE9BE = 0x19A;
        D_800DE9BD = 0;
    } while (0);
}

/* Brings the two fighters to the same height, while the picture is dark. */
static __inline__ void LevelFighters(Object *model, s32 other)
{
    Object *object;
    s32 *y;
    s32 *otherY;
    s32 middle;
    s32 change; /* for MOVE_HEIGHT */

    object = func_800572CC(D_8011C1C8.state.side);
    y = &object->position.y;
    object->ground = NULL;
    object->flags |= 0x100;
    if ((g_flags & 2) && !(model->nodeFlags & NODE_VISIBLE)) {
        otherY = &model->position.y;
    } else {
        object = func_800572CC(other);
        otherY = &object->position.y;
        object->ground = NULL;
        object->flags |= 0x100;
    }
    middle = (*y + *otherY) >> 1;
    MOVE_HEIGHT(y, middle);
    MOVE_HEIGHT(otherY, middle);
    func_80038EB0(0, 0);
}

/* The change from the map to a fight: moves it on by one frame. */
void func_8003EBC8(void)
{
    s32 other = 1 - D_8011C1C8.state.side;
    Object *model;
    Object *object;
    s32 i; /* a side, an angle and the light */

    if (D_800DE9BC == 1) {
        if (D_8011BE90.time != 0) {
            D_8011BE90.time--;
            return;
        }
        func_80031210(0);
        func_8005AFEC(D_800DE9C0);
        func_80038EB0(0x1000, 0x1000);
        g_flags &= ~0x400000;
        func_800572CC(D_8011C1C8.state.side)->flags &= ~0x100;
        func_800572CC(other)->flags &= ~0x100;
    } else {
        Team *team = &D_8011C1C8.teams[other];

        if (D_8011BE90.time != 0) {
            if (g_flags & 2) {
                model = team->units[team->current].object;
                model->flags |= 0x8000;
            }
            if (D_8011BE90.time == 150) {
                Vec3 delta;
                View view;

                object = func_800572CC(D_8011C1C8.state.side);
                VEC_SUB(&delta, &model->position, &object->position);
                model->targetHeading = (object->targetHeading + 0x800) & 0xFFF;
                object->flags |= 0x1000;
                model->flags |= 0x1000;
                func_800545F8(0);
                {
                    s32 turn;

                    i = func_8005BD64(delta.z, delta.x);
                    turn = (1 - other) * 0x800 + 0x400;
                    i += turn;
                    i &= 0xFFF;
                }
                do {
                    view.to.x =
                        (model->position.x + func_800572CC(D_8011C1C8.state.side)->position.x) >> 1;
                    view.to.y =
                        (model->position.y + func_800572CC(D_8011C1C8.state.side)->position.y) >> 1;
                    view.to.z =
                        (model->position.z + func_800572CC(D_8011C1C8.state.side)->position.z) >> 1;
                } while (0);
                view.to.y += 0x2000;
                view.unk00 = 0;
                view.heading = i;
                view.unk04 = 0;
                view.screen = 0;
                view.from.x = 20 << 12;
                func_80031220(&view, 60);
            } else if (D_8011BE90.time == 90) {
                func_80031210(-1);
            }
            D_8011BE90.time--;
            if (g_flags & 2) {
                if (D_8011BE90.unk04) {
                    if (func_80057E64(D_8011C1C8.state.side, 0)) {
                        D_8011BE90.unk04 = 0;
                        func_80058DD8(other, 0);
                    }
                } else if (!(model->nodeFlags & NODE_VISIBLE) && func_80058DD8(other, 1)) {
                    func_80058DD8(other, 2);
                    object = func_800572CC(other);
                    object->flags |= 0x9000;
                    object->heading = model->targetHeading;
                    func_8009EB70(&object->rotation, (s16)(object->heading + 0x800));
                    object->targetHeading = model->targetHeading;
                    object->position = model->position;
                    model->nodeFlags |= NODE_VISIBLE;
                }
            }
            if (D_8011BE90.time >= 90) {
                func_800525D4(model, &model->velocity, 0x88);
                if (model->nodeFlags & NODE_VISIBLE) {
                    func_800572CC(other)->targetHeading = model->targetHeading;
                }
                if (D_8011BE90.time >= 120) {
                    func_80054604(-0x88);
                    i = ((D_8011BE90.time - 120) << 12) / 30;
                    func_80038EB0(i, i);
                    if (D_8011BE90.time == 120) {
                        for (i = 0; i < 2; i++) {
                            func_8007809C(func_800572CC(i), i, D_8011C5B4[i].current);
                        }
                    }
                } else {
                    LevelFighters(model, other);
                }
            } else {
                LevelFighters(model, other);
                if ((g_flags & 2) && (model->nodeFlags & NODE_VISIBLE)) {
                    object = func_800572CC(other);
                    do {
                        ((WarriorData *)object->data)->flags |= 0x200000;
                        object->ground = NULL;
                        object->flags |= 0x100;
                    } while (0);
                    object = func_800572CC(D_8011C1C8.state.side);
                    do {
                        ((WarriorData *)object->data)->flags |= 0x200000;
                        object->ground = NULL;
                        object->flags |= 0x100;
                    } while (0);
                    D_8011BE90.time = 89;
                    D_800DE9BC = 3;
                    D_800DE9BE = 0xE66;
                    func_8003A934(-1);
                }
            }
            if (D_8011BE90.time == 0 && ((g_flags & 2) || !(s8)func_8009C55C())) {
                D_8011BE90.time = 1;
            }
        } else {
            func_800572CC(other)->flags &= ~0x9000;
            func_800572CC(D_8011C1C8.state.side)->flags &= ~0x9000;
            D_8011BE90.time = 10;
            StartFade(0xFFFFFF);
        }
    }
}

void func_8003F3FC(void)
{
    s32 i;
    TeamUnit *unit;

    func_8003DA60();
    unit = D_8011C1C8.teams[D_8011C1C8.state.side].units;
    for (i = 0; i < TEAM_UNITS; i++, unit++) {
        if (unit->health > 0 && unit->object != NULL) {
            if (D_8011C1C8.state.highlight != 0 && (D_8011C1C8.state.first >> i) & 1
                && (D_8011C1C8.state.second >> i) & 1) {
                unit->object->flags |= 0x100000;
                unit->object->red = unit->object->green = unit->object->blue = 0x3F;
            } else {
                unit->object->nodeFlags |= 0x40;
                unit->object->flags &= ~0x100000;
            }
        }
    }
}

void func_8003F524(s32 side, s8 done)
{
    Team *team = &D_8011C1C8.teams[side];
    TeamUnit *unit;
    s16 heading;

    if (func_800572CC(side) != NULL) {
        unit = &team->units[team->current];
        heading = side << 11;
        unit->heading = heading;
        func_8009EB70(&unit->object->rotation, heading + 0x800);
        func_8005904C(side);
    }
    if (D_8011BF0C[0] != NULL) {
        D_8011BF0C[0]->object->nodeFlags &= ~NODE_VISIBLE;
        D_8011BF0C[0]->object->flags |= 4;
    }
    if (!done) {
        if (D_8011BF0C[0] != NULL) {
            func_800781D4(D_8011BF0C[0]->object, side, team->current);
        }
    } else {
        func_8007992C(side);
        func_8003F3FC();
    }
    D_8011BE5C.unk05 = -1;
    D_8011BE5C.unk04 = -1;
    D_8011BE5C.unk06 = 0;
    if (!(g_flags & 0x800000)) {
        func_8005904C(0);
        func_8005904C(1);
    }
    D_8011BE5C.state = 1;
    D_8011BE5C.unk01 = 0;
}

__inline__ s32 func_8003F6CC(void)
{
    if (g_flags & (4 << D_8011C1C8.state.side)) {
        func_800AAC54(D_800DE754, &D_800DE758);
    }
    if ((D_800DE758 & 3) == 1) {
        D_800DE758 &= ~1;
        if (D_800DE754 == 2) {
            D_800DE754 = 0;
        } else if (D_800DE754 == 1) {
            D_800DE754 = -1;
        }
    }
    return D_800DE754;
}

void func_8003F760(void)
{
    D_800DE758 |= 1;
}

/* Puts a cell in front of the list of func_8003F778, with all its steps still to take. */
#define ADD_TO_LIST(list, cell, following) \
    do {                                   \
        (cell)->unk04 |= 0x3F;             \
        (cell)->distance = NO_DISTANCE;    \
        (cell)->next = (following);        \
        (list) = (cell);                   \
    } while (0)

/* Works out how far each cell is from one, by what `cost` says about each step. The cells still to
 * look at are in a list, and each round takes out those that are at most `reached` away. */
void func_8003F778(MapPos *from, u32 (*cost)(), s32 arg)
{
    MapPos pos;
    MapPos next;
    MapCell *list;
    MapCell *cell;
    MapCell *previous;
    MapCell *following;
    u32 nearest;
    u32 reached;
    s32 i;
    s32 column;

    if (D_800DE754 != -1 && D_800DE754 != 1) {
        D_800DE754 = 1;
        cell = MAP_CELL(from);
        ADD_TO_LIST(list, cell, NULL);
        nearest = cost(from, from, arg);
        list->distance = nearest;
        do {
            reached = nearest;
            nearest = NO_DISTANCE;
            cell = list;
            previous = NULL;
            do {
                following = cell->next;
                if ((u32)cell->distance > reached) {
                    previous = cell;
                    if ((u32)cell->distance < nearest) {
                        nearest = cell->distance;
                    }
                } else {
                    if (previous == NULL) {
                        list = following;
                    } else {
                        previous->next = following;
                    }
                    cell->next = OFF_LIST;
                    i = cell - D_800DE97C[0];
                    column = i / MAP_SIZE;
                    pos.x = column;
                    pos.y = i - column * MAP_SIZE - (pos.x >> 1) - (pos.x & 1);
                    for (i = 0; i < 6; i++) {
                        if ((cell->unk04 >> i) & 1) {
                            next.x = pos.x + D_800C5F64[i].x;
                            next.y = pos.y + D_800C5F64[i].y;
                            if (func_8003D2F4(&next)) {
                                MapCell *other = MAP_CELL(&next);
                                s32 back;
                                u32 distance;

                                if (other->next == OFF_LIST) {
                                    ADD_TO_LIST(list, other, list);
                                    if (previous == NULL) {
                                        previous = list;
                                    }
                                }
                                back = i + 3;
                                if (back >= 6) {
                                    back = i - 3;
                                }
                                other->unk04 &= ~(1 << back);
                                distance = cost(&pos, &next, arg);
                                if (distance < NO_DISTANCE) {
                                    distance += reached;
                                    if (distance < (u32)other->distance) {
                                        other->distance = distance;
                                        if (distance < nearest) {
                                            nearest = distance;
                                        }
                                    }
                                }
                            }
                        }
                    }
                    if (reached == NO_DISTANCE || cost(&pos, NULL, arg) == NO_DISTANCE) {
                        cost = (u32 (*)())func_8004001C;
                    }
                }
            } while ((cell = following) != NULL);
        } while (list != NULL);
        D_800DE754 = 2;
    }
}

s32 func_8003FB30(MapPos *from, MapPos *to, PieceInfo *info)
{
    s16 *here;
    s32 there;
    s32 cost;
    s32 count;

    if (to == from) {
        return 0;
    }
    if (!func_8003BD90(from, (CellRef *)to)) {
        return NO_DISTANCE;
    }
    here = &info->terrain[MAP_CELL(from)->terrain].effect;
    if (*here == 3 && MAP_CELL(from)->distance != 0) {
        return -1;
    }
    there = (info->terrain + MAP_CELL(to)->terrain)->effect;
    if (there == 7) {
        s32 entry = 0x1000;

        if (info->unk06 == 0) {
            entry = NO_DISTANCE;
        }
        return entry;
    }
    cost = 0x1000;
    if (there == 4 && *here == there) {
        cost = 1;
    }
    count = func_80078604((CellRef *)to, info - D_800DE980);
    if (count != 0) {
        cost += (info->power << 12) * ((count + 1) >> 1);
    }
    return cost;
}

static __inline__ s32 UnitOf(s32 side, MapPos *cell)
{
    s32 found[2];

    GET_CELL_OWNER(cell, &found[0], &found[1]);
    if (side == found[0]) {
        return found[1];
    }
    return NO_UNIT;
}

s32 func_8003FD08(MapPos *from, MapPos *to, PieceInfo *info)
{
    s32 cost;

    if (to == NULL) {
        return 0;
    }
    cost = func_8003FB30(from, to, info);
    if (cost != NO_DISTANCE) {
        if (cost != 0 && (cost < 0 || (u32)(MAP_CELL(from)->distance + cost) >= (u32)((info->power + 1) << 12)
            || (UnitOf(1 - D_8011C1C8.state.side, to) != NO_UNIT && info->unk06 == 0))) {
            cost = NO_DISTANCE;
        } else if (MAP_CELL(to)->distance == NO_DISTANCE) {
            D_8011CFEC[D_800DE9C4++] = *to;
        }
    }
    return cost;
}

void func_8003FF34(s32 arg0)
{
    s32 state = func_8003F6CC();

    if (arg0 != 0 && (state == 0 || (state == 2 && D_800DE9C4 == 0))) {
        func_80078F34();
        func_8003F778(D_8011D670, (u32 (*)())func_8003FD08, arg0);
    }
}

s32 func_8004001C(void)
{
    return 0x7FFFF000;
}

INCLUDE_RODATA("build/cerberus/asm/nonmatchings/u_8003A648", D_800189AC);
