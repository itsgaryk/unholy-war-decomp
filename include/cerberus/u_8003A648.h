#ifndef U_8003A648_H
#define U_8003A648_H

#include "object.h"
#include "ground_marks.h"
#include "u_8005E2E4.h"

/* A piece moving on its own, one for each side. */
typedef struct {
    s8 timer; /* frames left */
    s8 unit;
    u8 unk02[2];
    Vec3 step;
} UnitMove;

extern UnitMove g_unitMoves[2];
extern Object *g_mapObjectModels[];
extern Object *g_unitModels[];
extern s16 D_8011BDFE[2][5];
extern s16 D_8011BE12[2][5];

/* The unit that is highlighted. */
typedef struct {
    s8 side;
    PingPong pulse; /* of its colour */
    CVECTOR colour; /* what it had before. cd: set while there is something to restore */
    TeamUnit *unit;
} Highlight;

extern Highlight g_highlight;
/* The change from the map to a fight and back. */
typedef struct {
    s8 side;
    s8 other;
    s16 time; /* frames left */
    s8 unk04; /* the files of the fighter are still being loaded (LoadBorrowedCharacter) */
    s16 heading;
    Vec3 from; /* the view as the fighter sees it */
    Vec3 to;
} Handover;

extern Handover g_fightIntro;

extern s32 D_800DE750; /* how fast the view of the map moves */
extern s32 g_searchState;
extern s32 g_markedCellColor; /* colour of the marked cell */
extern s32 g_searchFlags;

/* Functions of other areas that no header declares yet. */
s32 LoadBorrowedCharacter(s32 side, s32 second);
void UpdateStatusMarks(TeamUnit *unit, s32 side, s32 index);
void MoveStatusMarks(Object *object, s32 side, s32 index);
void UpdateComputer(s32 mode, s32 *flags);

void SpawnUnitObject(TeamUnit *unit, s32 side);
void SelectLivingUnit(Team *team);
s32 *func_8003C714(s32 side);
void UpdateTeamDisplay(void);
s32 GetFocusPosition(Vec3 *position);

extern TeamUnit *D_8011BF0C[];
extern Object *D_8011B724;
extern void *g_strategySounds; /* also in message_box.h */
s8 PositionToCell(Vec3 *position, MapPos *cell);
s8 AreCellsAdjacent(MapPos *from, CellRef *to);
void SnapToGround();
void SpawnTeamObjects(void);
s32 GetCurrentUnitPlace(s32 side, Vec3 *position, u16 *heading);
void func_8003BF1C(void);
void ClearCursorTargets(void);
void FaceUnitForward(s32 side, s32 index);
void UpdateUnitMoves(void);
s8 IsTeamWiped(s32 side);
Object *CreateMapObject(s32 index);
void ReturnToMap(void);
void ClearUnitHighlight(void);
void BeginFightIntro(s32 side, s32 other, s16 time);
s32 UpdateComputerSearch(void);
void func_8003F760(void);
s16 func_8003C768(void);
void func_8003C778(s16 value);
s32 func_8004001C(void);
s32 GetStepCost(MapPos *from, MapPos *to, PieceInfo *info);
void TrimMovePath(Vec3 *position);
s32 GetCellUnit(s32 side, MapPos *pos);
extern MapPos D_80123798[]; /* where TrimMovePath puts the way it finds */
extern MapPos g_neighbourSteps[6]; /* the steps to the cells around one */
s8 IsCellOnMap(MapPos *pos);

void GetCellCentre(MapPos *pos, Vec3 *position);
s32 StoreCursorTarget(s32 mask, s32 side);
void MoveCursor();
s32 GetCursorContents();

s32 func_8003A648(s32 unused, s32 side, CellRef *cell);

extern s32 g_movePathLength; /* which one of g_movePath is next */
extern s16 g_markedCellY;
extern MapPos g_movePath[]; /* the way of the piece that moves (TrimMovePath) */

s32 UpdateComputerSearch(void);
void SpreadCellDistances(MapPos *from, u32 (*cost)(), s32 arg);
s32 AddReachableCell(MapPos *from, MapPos *to, PieceInfo *info);
void FindReachableCells(s32 arg0);
void UnmarkCell(void);
void GetFaceCentre(GroundFace *face, Vec3 *centre);

s32 GetCellDistance(CellRef *cell);
Object *SpawnCellMarker(MapPos *pos, s32 kind);
void CellToPosition(MapPos *pos, Vec3 *position);

#endif
