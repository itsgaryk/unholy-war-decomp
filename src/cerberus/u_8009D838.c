#include "common.h"
#include "gte.h"
#include "scratch.h"
#include "strategy.h"
#include "render.h"
#include "u_80034748.h"
#include "map_board.h"
#include "u_800539F8.h"
#include "u_8005E2E4.h"
#include "u_80071BFC.h"
#include "u_800634F0.h"
#include "map_powers.h"
#include "u_80083BBC.h"
#include "swapper_burrower.h"
#include "u_8009D838.h"
#include "computer_player.h"

void NormalizeToScratch(s32 x, s32 y, s32 z)
{
    s32 zeros;
    s32 least = 18;

    gte_ldlzc(x);
    gte_nop();
    gte_nop();
    gte_stlzc(&zeros);
    if (zeros < least) {
        least = zeros;
    }
    gte_ldlzc(y);
    gte_nop();
    gte_nop();
    gte_stlzc(&zeros);
    if (zeros < least) {
        least = zeros;
    }
    gte_ldlzc(z);
    gte_nop();
    gte_nop();
    gte_stlzc(&zeros);
    if (zeros < least) {
        least = zeros;
    }
    if (least < 18) {
        zeros = 18 - least;
    } else {
        zeros = 0;
    }
    g_scratch.normal.vx = x >> zeros;
    g_scratch.normal.vy = y >> zeros;
    g_scratch.normal.vz = z >> zeros;
    VectorNormalSS(&g_scratch.normal, &g_scratch.normal);
}

/* Multiplies the matrix by a turn around the x axis. It ends up in the coprocessor. */
void TurnByX(MATRIX *m, s16 angle)
{
    s32 cosine = Sine(0x400 - angle) >> 2;
    s32 sine = Sine(angle) >> 2;

    SET_ROTATION_X(&g_rotationX, cosine, sine);
    MUL_MATRIX0(&g_rotationX, m);
}

/* The same around the y axis, */
void TurnByY(MATRIX *m, s16 angle)
{
    s32 cosine = Sine(0x400 - angle) >> 2;
    s32 sine = Sine(angle) >> 2;

    SET_ROTATION_Y(&g_rotationY, cosine, sine);
    MUL_MATRIX0(&g_rotationY, m);
}

/* and around the z axis. */
void TurnByZ(MATRIX *m, s16 angle)
{
    s32 cosine = Sine(0x400 - angle) >> 2;
    s32 sine = Sine(angle) >> 2;

    SET_ROTATION_Z(&g_rotationZ, cosine, sine);
    MUL_MATRIX0(&g_rotationZ, m);
}

void TurnByYX(MATRIX *m, s16 angleX, s16 angleY)
{
    s32 cosine;
    s32 sine;

    cosine = Sine(0x400 - angleY) >> 2;
    sine = Sine(angleY) >> 2;
    SET_ROTATION_Y(&g_rotationY, cosine, sine);
    cosine = Sine(0x400 - angleX) >> 2;
    sine = Sine(angleX) >> 2;
    SET_ROTATION_X(&g_rotationX, cosine, sine);
    MUL_MATRIX(&g_rotationY);
    MUL_MATRIX0(&g_rotationX, m);
}

void TurnLoadedMatrixYX(RotMatrix *rotation, s16 angleX, s16 angleY)
{
    RotMatrix product;
    s32 cosine;
    s32 sine;

    cosine = Sine(0x400 - angleX) >> 2;
    sine = Sine(angleX) >> 2;
    SET_ROTATION_X(&g_rotationX, cosine, sine);
    cosine = Sine(0x400 - angleY) >> 2;
    sine = Sine(angleY) >> 2;
    SET_ROTATION_Y(&g_rotationY, cosine, sine);
    MulRotMatrix0((MATRIX *)&g_rotationY, (MATRIX *)&product);
    gte_MulMatrix0(&product, &g_rotationX, rotation);
    gte_SetRotMatrix(rotation);
}

/* Turns around the x, y and z axis in one, which also ends up in the coprocessor. */
void TurnLoadedMatrixXYZ(RotMatrix *rotation, s16 angleX, s16 angleY, s16 angleZ)
{
    RotMatrix product;
    s32 cosine;
    s32 sine;

    cosine = Sine(0x400 - angleX) >> 2;
    sine = Sine(angleX) >> 2;
    SET_ROTATION_X(&g_rotationX, cosine, sine);
    MulRotMatrix0((MATRIX *)&g_rotationX, (MATRIX *)&product);
    cosine = Sine(0x400 - angleY) >> 2;
    sine = Sine(angleY) >> 2;
    SET_ROTATION_Y(&g_rotationY, cosine, sine);
    if (angleZ == 0) {
        gte_MulMatrix0(&product, &g_rotationY, rotation);
        gte_SetRotMatrix(rotation);
    } else {
        RotMatrix both;

        gte_MulMatrix0(&product, &g_rotationY, &both);
        cosine = Sine(0x400 - angleZ) >> 2;
        sine = Sine(angleZ) >> 2;
        SET_ROTATION_Z(&g_rotationZ, cosine, sine);
        gte_MulMatrix0(&g_rotationZ, &both, rotation);
        gte_SetRotMatrix(rotation);
    }
}

/* Multiplies the matrix in the coprocessor by a turn. The product also goes to m.
 * Both parts were macros in a do-while, which decides the registers. */
void ApplyTurn(MATRIX *m, Turn *turn)
{
    s32 w = turn->w;

    if (w == 0x4000) {
        gte_ReadRotMatrix(m);
    } else {
        s32 x;
        s32 y;
        s32 z;
        s32 xx;
        s32 yy;
        s32 zz;
        s32 xy;
        s32 xz;
        s32 yz;
        s32 wx;
        s32 wy;
        s32 wz;
        s32 *words = (s32 *)m;

        do {
            x = turn->x;
            y = turn->y;
            z = turn->z;
            xx = x * x;
            yy = y * y;
            zz = z * z;
            xy = x * y;
            xz = x * z;
            yz = y * z;
            wx = w * x;
            wy = w * y;
            wz = w * z;
            do {
                words[0] = (((0x8000000 - (yy + zz)) >> 15) & 0xFFFF) | (((xy + wz) >> 15) << 16);
                words[1] = (((xz - wy) >> 15) & 0xFFFF) | (((xy - wz) >> 15) << 16);
                words[2] = (((0x8000000 - (xx + zz)) >> 15) & 0xFFFF) | (((yz + wx) >> 15) << 16);
                words[3] = (((xz + wy) >> 15) & 0xFFFF) | (((yz - wx) >> 15) << 16);
                m->m[2][2] = (0x8000000 - (xx + yy)) >> 15;
            } while (0);
        } while (0);
        gte_SetRotMatrix(MulRotMatrix(m));
    }
}

void MultiplyRotationZ(RotMatrix *to, RotMatrix *from, s16 angle)
{
    s32 cosine = Sine(0x400 - angle) >> 2;
    s32 sine = Sine(angle) >> 2;

    SET_ROTATION_Z(&g_rotationZ, cosine, sine);
    gte_MulMatrix0(from, &g_rotationZ, to);
}

void MultiplyRotationX(RotMatrix *to, RotMatrix *from, s16 angle)
{
    s32 cosine = Sine(0x400 - angle) >> 2;
    s32 sine = Sine(angle) >> 2;

    SET_ROTATION_X(&g_rotationX, cosine, sine);
    gte_MulMatrix0(from, &g_rotationX, to);
}

void MultiplyRotationYX(RotMatrix *to, RotMatrix *from, s16 angleX, s16 angleY)
{
    RotMatrix product;
    s32 cosine;
    s32 sine;

    cosine = Sine(0x400 - angleY) >> 2;
    sine = Sine(angleY) >> 2;
    SET_ROTATION_Y(&g_rotationY, cosine, sine);
    cosine = Sine(0x400 - angleX) >> 2;
    sine = Sine(angleX) >> 2;
    SET_ROTATION_X(&g_rotationX, cosine, sine);
    gte_MulMatrix0(from, &g_rotationY, &product);
    gte_MulMatrix0(&product, &g_rotationX, to);
}

void MakeRotationX(RotMatrix *rotation, s16 angle)
{
    s32 cosine = Sine(0x400 - angle) >> 2;
    s32 sine = Sine(angle) >> 2;

    SET_ROTATION_X(&g_rotationX, cosine, sine);
    *rotation = g_rotationX;
}

void MakeRotationY(RotMatrix *rotation, s16 angle)
{
    s32 cosine = Sine(0x400 - angle) >> 2;
    s32 sine = Sine(angle) >> 2;

    SET_ROTATION_Y(&g_rotationY, cosine, sine);
    *rotation = g_rotationY;
}

void MakeRotationZ(RotMatrix *rotation, s32 angle)
{
    s32 cosine = Sine(0x400 - angle) >> 2;
    s32 sine = Sine(angle) >> 2;

    SET_ROTATION_Z(&g_rotationZ, cosine, sine);
    *rotation = g_rotationZ;
}

void MakeRotationYX(RotMatrix *rotation, s16 angleX, s16 angleY)
{
    s32 cosine;
    s32 sine;

    cosine = Sine(0x400 - angleY) >> 2;
    sine = Sine(angleY) >> 2;
    SET_ROTATION_Y(&g_rotationY, cosine, sine);
    cosine = Sine(0x400 - angleX) >> 2;
    sine = Sine(angleX) >> 2;
    SET_ROTATION_X(&g_rotationX, cosine, sine);
    gte_MulMatrix0(&g_rotationY, &g_rotationX, rotation);
}

void MakeRotationXY(RotMatrix *rotation, s16 angleX, s16 angleY)
{
    s32 cosine;
    s32 sine;

    cosine = Sine(0x400 - angleX) >> 2;
    sine = Sine(angleX) >> 2;
    SET_ROTATION_X(&g_rotationX, cosine, sine);
    cosine = Sine(0x400 - angleY) >> 2;
    sine = Sine(angleY) >> 2;
    SET_ROTATION_Y(&g_rotationY, cosine, sine);
    gte_MulMatrix0(&g_rotationX, &g_rotationY, rotation);
}

void MakeRotationXYZ(RotMatrix *rotation, s16 angleX, s16 angleY, s16 angleZ)
{
    s32 cosine;
    s32 sine;

    cosine = Sine(0x400 - angleX) >> 2;
    sine = Sine(angleX) >> 2;
    SET_ROTATION_X(&g_rotationX, cosine, sine);
    cosine = Sine(0x400 - angleY) >> 2;
    sine = Sine(angleY) >> 2;
    SET_ROTATION_Y(&g_rotationY, cosine, sine);
    if (angleZ == 0) {
        gte_MulMatrix0(&g_rotationX, &g_rotationY, rotation);
    } else {
        RotMatrix both;

        gte_MulMatrix0(&g_rotationX, &g_rotationY, &both);
        cosine = Sine(0x400 - angleZ) >> 2;
        sine = Sine(angleZ) >> 2;
        SET_ROTATION_Z(&g_rotationZ, cosine, sine);
        gte_MulMatrix0(&g_rotationZ, &both, rotation);
    }
}

/* The turn that a rotation matrix makes. */
void MatrixToTurn(RotMatrix *rotation, Turn *turn)
{
    s32 trace = rotation->m[0][0] + rotation->m[1][1] + rotation->m[2][2];
    s32 root;

    if (trace > 0) {
        s32 inverse;

        root = FixedSqrt(trace * 4 + 0x4000);
        inverse = 0x40000000 / root;
        turn->w = root >> 1;
        root = FixedMul(0x2000, inverse, 16);
        turn->x = (((rotation->m[1][2] - rotation->m[2][1]) << 2) * root) >> 14;
        turn->y = (((rotation->m[2][0] - rotation->m[0][2]) << 2) * root) >> 14;
        turn->z = (((rotation->m[0][1] - rotation->m[1][0]) << 2) * root) >> 14;
    } else {
        s32 inverse;
        s32 i = rotation->m[0][0] < rotation->m[1][1];
        s32 j;
        s32 k;

        if (rotation->m[i][i] < rotation->m[2][2]) {
            i = 2;
        }
        j = i + 1;
        if (j == 3) {
            j = 0;
        }
        k = j + 1;
        if (k == 3) {
            k = 0;
        }
        trace = rotation->m[i][i] - (rotation->m[j][j] + rotation->m[k][k]);
        root = FixedSqrt(trace * 4 + 0x4000);
        inverse = 0x40000000 / root;
        (&turn->x)[i] = root >> 1;
        root = FixedMul(0x2000, inverse, 16);
        turn->w = (((rotation->m[j][k] - rotation->m[k][j]) << 2) * root) >> 14;
        (&turn->x)[j] = (((rotation->m[i][j] + rotation->m[j][i]) << 2) * root) >> 14;
        (&turn->x)[k] = (((rotation->m[i][k] + rotation->m[k][i]) << 2) * root) >> 14;
    }
}

/* Name guessed. */
s32 NextTick(void)
{
    return ++SCRATCHPAD->ticks;
}

/* A corner of a face that is cut into four: like an SVECTOR, with texture coordinates in the
 * pad. */
typedef struct {
    s16 x;
    s16 y;
    s16 z;
    union {
        u16 both;
        struct {
            u8 u;
            u8 v;
        } part;
    } uv;
} SplitCorner;

/* A place on the screen, as the coprocessor gives it. */
typedef union {
    u32 word;
    struct {
        s16 x;
        s16 y;
    } at;
} ScreenPoint;

#define MAX_SPLITS 6

/* The macros in a do-while were loops in the original too: no instruction moves into or out of
 * them. */
/* The point halfway between two corners. */
#define SET_HALFWAY(to, a, b)              \
    (to)->x = ((a)->x + (b)->x) >> 1;      \
    (to)->y = ((a)->y + (b)->y) >> 1;      \
    (to)->z = ((a)->z + (b)->z) >> 1

#define SET_HALFWAY_UV(to, a, b)                                     \
    do {                                                             \
        (to)->uv.both = ((a)->uv.part.u + (b)->uv.part.u) >> 1 |     \
                        ((a)->uv.part.v + (b)->uv.part.v) >> 1 << 8; \
    } while (0)

#define SET_HALFWAY_COLOR(to, a, b)                      \
    do {                                                 \
        to = (((a) & 0xFEFEFE) + ((b) & 0xFEFEFE)) >> 1; \
    } while (0)

/* True when a face with these corners may be on the screen. */
#define IS_ON_SCREEN(p0, p1, p2, p3)                                                              \
    (((p0).x < 320 || (p1).x < 320 || (p2).x < 320 || (p3).x < 320) &&                            \
     ((p0).x >= 0 || (p1).x >= 0 || (p2).x >= 0 || (p3).x >= 0) &&                                \
     ((p0).y < 240 || (p1).y < 240 || (p2).y < 240 || (p3).y < 240) &&                            \
     ((p0).y >= 0 || (p1).y >= 0 || (p2).y >= 0 || (p3).y >= 0))

/* The hardware leaves out faces wider or higher than this. */
#define MAX_FACE_WIDTH 1024
#define MAX_FACE_HEIGHT 512

/* The distance between the smallest and the largest of four numbers. A block with a value (GCC). */
#define GET_SPAN(a, b, c, d)         \
    ({                               \
        s32 most_ = (a);             \
        s32 next_ = (b);             \
        s32 least_;                  \
                                     \
        if (next_ < most_) {         \
            least_ = next_;          \
        } else {                     \
            least_ = most_;          \
            most_ = next_;           \
        }                            \
        next_ = (c);                 \
        if (most_ < next_) {         \
            most_ = next_;           \
        } else if (next_ < least_) { \
            least_ = next_;          \
        }                            \
        next_ = (d);                 \
        if (most_ < next_) {         \
            most_ = next_;           \
        } else if (next_ < least_) { \
            least_ = next_;          \
        }                            \
        most_ - least_;              \
    })

/* Projects a quarter of a face. The pauses of the coprocessor are filled with other work. */
#define PROJECT_QUARTER(corners)                                   \
    do {                                                           \
        gte_ldv3(&(corners)[0], &(corners)[1], &(corners)[2]);     \
        gte_rtpt();                                                \
    } while (0)

#define PROJECT_LAST_CORNER(corners, screen, flag)                 \
    do {                                                           \
        gte_stsxy3(&(screen)[0], &(screen)[1], &(screen)[2]);      \
        gte_stflg(&flag);                                          \
        flag &= 0x20000;                                           \
        gte_ldv0(&(corners)[3]);                                   \
        gte_rtps();                                                \
    } while (0)

/* Draws a quarter that is far enough away and not too large, or cuts it again. */
#define DRAW_QUARTER(screen, flag, cut, draw)                                                      \
    gte_stsxy(&(screen)[3]);                                                                       \
    if (IS_ON_SCREEN((screen)[0].at, (screen)[1].at, (screen)[2].at, (screen)[3].at)) {            \
        if (flag == 0) {                                                                           \
            gte_stflg(&flag);                                                                      \
            flag &= 0x20000;                                                                       \
        }                                                                                          \
        if (flag != 0 ||                                                                           \
            GET_SPAN((screen)[0].at.x, (screen)[1].at.x, (screen)[2].at.x, (screen)[3].at.x) >= \
                MAX_FACE_WIDTH ||                                                                  \
            GET_SPAN((screen)[0].at.y, (screen)[1].at.y, (screen)[2].at.y, (screen)[3].at.y) >= \
                MAX_FACE_HEIGHT) {                                                                 \
            if (SCRATCHPAD->splits < MAX_SPLITS) {                                                 \
                cut;                                                                               \
            }                                                                                      \
        } else {                                                                                   \
            draw;                                                                                  \
        }                                                                                          \
    }

/* Packets in the order of the list: the next one starts where this one ends. */
#define END_PACKET(packet, words)                                                                  \
    (packet)->tag = ((u32)((packet) + 1) & 0xFFFFFF) | (words) << 24;                              \
    SCRATCHPAD->nextPrim = (packet) + 1

#define ADD_SHADED_TEXTURED_QUARTER(corners, colors, screen)                                       \
    do {                                                                                           \
        ShadedTexturedQuad *packet = SCRATCHPAD->nextPrim;                                         \
                                                                                                   \
        packet->color0 = (colors)[0] | SCRATCHPAD->code;                                           \
        packet->color1 = (colors)[1];                                                              \
        packet->color2 = (colors)[2];                                                              \
        packet->color3 = (colors)[3];                                                              \
        packet->uv0 = (corners)[0].uv.both | SCRATCHPAD->firstUv;                                  \
        packet->uv1 = (corners)[1].uv.both | SCRATCHPAD->lastUv;                                   \
        packet->uv2 = (corners)[2].uv.both;                                                        \
        packet->uv3 = (corners)[3].uv.both;                                                        \
        packet->xy0 = (screen)[0].word;                                                            \
        packet->xy1 = (screen)[1].word;                                                            \
        packet->xy2 = (screen)[2].word;                                                            \
        packet->xy3 = (screen)[3].word;                                                            \
        COPY_POINT(&packet->xy0, &(screen)[0], &(screen)[0]);                                      \
        COPY_POINT(&packet->xy1, &(screen)[1], &(screen)[1]);                                      \
        COPY_POINT(&packet->xy2, &(screen)[2], &(screen)[2]);                                      \
        COPY_POINT(&packet->xy3, &(screen)[3], &(screen)[3]);                                      \
        END_PACKET(packet, 12);                                                                    \
    } while (0)

/* Cuts a face into quarters and draws them: for a face with a texture and a colour at each
 * corner. */
void SubdivideShadedTexturedFace(SplitCorner *from, u32 *colors, ScreenPoint *points)
{
    SplitCorner corners[4];
    ScreenPoint *screen;
    u32 halves[4];
    u32 flag;

    g_scratch.splits++;

    corners[0] = from[0];
    SET_HALFWAY(&corners[1], &from[1], &from[0]);
    SET_HALFWAY(&corners[2], &from[2], &from[0]);
    SET_HALFWAY(&corners[3], &from[3], &from[0]);
    screen = points; /* only here in the original */
    PROJECT_QUARTER(corners);
    halves[0] = colors[0];
    SET_HALFWAY_COLOR(halves[1], colors[1], colors[0]);
    SET_HALFWAY_COLOR(halves[2], colors[2], colors[0]);
    SET_HALFWAY_COLOR(halves[3], colors[3], colors[0]);
    PROJECT_LAST_CORNER(corners, screen, flag);
    SET_HALFWAY_UV(&corners[1], &from[1], &from[0]);
    SET_HALFWAY_UV(&corners[2], &from[2], &from[0]);
    SET_HALFWAY_UV(&corners[3], &from[3], &from[0]);
    DRAW_QUARTER(screen, flag, SubdivideShadedTexturedFace(corners, halves, screen),
                 ADD_SHADED_TEXTURED_QUARTER(corners, halves, screen));

    corners[0] = corners[1];
    corners[2] = corners[3];
    corners[1] = from[1];
    SET_HALFWAY(&corners[3], &from[3], &from[1]);
    PROJECT_QUARTER(corners);
    halves[0] = halves[1];
    halves[2] = halves[3];
    halves[1] = colors[1];
    SET_HALFWAY_COLOR(halves[3], colors[3], colors[1]);
    PROJECT_LAST_CORNER(corners, screen, flag);
    SET_HALFWAY_UV(&corners[3], &from[3], &from[1]);
    DRAW_QUARTER(screen, flag, SubdivideShadedTexturedFace(corners, halves, screen),
                 ADD_SHADED_TEXTURED_QUARTER(corners, halves, screen));

    corners[0] = corners[2];
    corners[1] = corners[3];
    SET_HALFWAY(&corners[2], &from[3], &from[2]);
    corners[3] = from[3];
    PROJECT_QUARTER(corners);
    halves[0] = halves[2];
    halves[1] = halves[3];
    SET_HALFWAY_COLOR(halves[2], colors[3], colors[2]);
    halves[3] = colors[3];
    PROJECT_LAST_CORNER(corners, screen, flag);
    SET_HALFWAY_UV(&corners[2], &from[3], &from[2]);
    DRAW_QUARTER(screen, flag, SubdivideShadedTexturedFace(corners, halves, screen),
                 ADD_SHADED_TEXTURED_QUARTER(corners, halves, screen));

    corners[1] = corners[0];
    corners[3] = corners[2];
    SET_HALFWAY(&corners[0], &from[2], &from[0]);
    corners[2] = from[2];
    PROJECT_QUARTER(corners);
    halves[1] = halves[0];
    halves[3] = halves[2];
    SET_HALFWAY_COLOR(halves[0], colors[2], colors[0]);
    halves[2] = colors[2];
    PROJECT_LAST_CORNER(corners, screen, flag);
    SET_HALFWAY_UV(&corners[0], &from[2], &from[0]);
    DRAW_QUARTER(screen, flag, SubdivideShadedTexturedFace(corners, halves, screen),
                 ADD_SHADED_TEXTURED_QUARTER(corners, halves, screen));

    g_scratch.splits--;
}

#define ADD_TEXTURED_QUARTER(corners, colors, screen)                                              \
    do {                                                                                           \
        TexturedQuad *packet = SCRATCHPAD->nextPrim;                                               \
                                                                                                   \
        packet->color = (colors)[0] | SCRATCHPAD->code;                                            \
        packet->uv0 = (corners)[0].uv.both | SCRATCHPAD->firstUv;                                  \
        packet->uv1 = (corners)[1].uv.both | SCRATCHPAD->lastUv;                                   \
        packet->uv2 = (corners)[2].uv.both;                                                        \
        packet->uv3 = (corners)[3].uv.both;                                                        \
        packet->xy0 = (screen)[0].word;                                                            \
        packet->xy1 = (screen)[1].word;                                                            \
        packet->xy2 = (screen)[2].word;                                                            \
        packet->xy3 = (screen)[3].word;                                                            \
        COPY_POINT(&packet->xy0, &(screen)[0], &(screen)[0]);                                      \
        COPY_POINT(&packet->xy1, &(screen)[1], &(screen)[1]);                                      \
        COPY_POINT(&packet->xy2, &(screen)[2], &(screen)[2]);                                      \
        COPY_POINT(&packet->xy3, &(screen)[3], &(screen)[3]);                                      \
        END_PACKET(packet, 9);                                                                     \
    } while (0)

/* Cuts a face into quarters and draws them: the same with one colour. */
void SubdivideTexturedFace(SplitCorner *from, u32 *colors, ScreenPoint *points)
{
    SplitCorner corners[4];
    ScreenPoint *screen;
    u32 flag;

    g_scratch.splits++;

    corners[0] = from[0];
    SET_HALFWAY(&corners[1], &from[1], &from[0]);
    SET_HALFWAY(&corners[2], &from[2], &from[0]);
    SET_HALFWAY(&corners[3], &from[3], &from[0]);
    screen = points; /* only here in the original */
    PROJECT_QUARTER(corners);
    PROJECT_LAST_CORNER(corners, screen, flag);
    SET_HALFWAY_UV(&corners[1], &from[1], &from[0]);
    SET_HALFWAY_UV(&corners[2], &from[2], &from[0]);
    SET_HALFWAY_UV(&corners[3], &from[3], &from[0]);
    DRAW_QUARTER(screen, flag, SubdivideTexturedFace(corners, colors, screen),
                 ADD_TEXTURED_QUARTER(corners, colors, screen));

    corners[0] = corners[1];
    corners[2] = corners[3];
    corners[1] = from[1];
    SET_HALFWAY(&corners[3], &from[3], &from[1]);
    PROJECT_QUARTER(corners);
    PROJECT_LAST_CORNER(corners, screen, flag);
    SET_HALFWAY_UV(&corners[3], &from[3], &from[1]);
    DRAW_QUARTER(screen, flag, SubdivideTexturedFace(corners, colors, screen),
                 ADD_TEXTURED_QUARTER(corners, colors, screen));

    corners[0] = corners[2];
    corners[1] = corners[3];
    SET_HALFWAY(&corners[2], &from[3], &from[2]);
    corners[3] = from[3];
    PROJECT_QUARTER(corners);
    PROJECT_LAST_CORNER(corners, screen, flag);
    SET_HALFWAY_UV(&corners[2], &from[3], &from[2]);
    DRAW_QUARTER(screen, flag, SubdivideTexturedFace(corners, colors, screen),
                 ADD_TEXTURED_QUARTER(corners, colors, screen));

    corners[1] = corners[0];
    corners[3] = corners[2];
    SET_HALFWAY(&corners[0], &from[2], &from[0]);
    corners[2] = from[2];
    PROJECT_QUARTER(corners);
    PROJECT_LAST_CORNER(corners, screen, flag);
    SET_HALFWAY_UV(&corners[0], &from[2], &from[0]);
    DRAW_QUARTER(screen, flag, SubdivideTexturedFace(corners, colors, screen),
                 ADD_TEXTURED_QUARTER(corners, colors, screen));

    g_scratch.splits--;
}

#define ADD_SHADED_QUARTER(corners, colors, screen)                                                \
    do {                                                                                           \
        ShadedQuad *packet = SCRATCHPAD->nextPrim;                                                 \
                                                                                                   \
        packet->color0 = (colors)[0] | SCRATCHPAD->code;                                           \
        packet->color1 = (colors)[1];                                                              \
        packet->color2 = (colors)[2];                                                              \
        packet->color3 = (colors)[3];                                                              \
        packet->xy0 = (screen)[0].word;                                                            \
        packet->xy1 = (screen)[1].word;                                                            \
        packet->xy2 = (screen)[2].word;                                                            \
        packet->xy3 = (screen)[3].word;                                                            \
        COPY_POINT(&packet->xy0, &(screen)[0], &(screen)[0]);                                      \
        COPY_POINT(&packet->xy1, &(screen)[1], &(screen)[1]);                                      \
        COPY_POINT(&packet->xy2, &(screen)[2], &(screen)[2]);                                      \
        COPY_POINT(&packet->xy3, &(screen)[3], &(screen)[3]);                                      \
        END_PACKET(packet, 8);                                                                     \
    } while (0)

/* Cuts a face into quarters and draws them: the same with a colour at each corner, without a
 * texture. */
void SubdivideShadedFace(SplitCorner *from, u32 *colors, ScreenPoint *points)
{
    SplitCorner corners[4];
    ScreenPoint *screen;
    u32 halves[4];
    u32 flag;

    g_scratch.splits++;

    corners[0] = from[0];
    SET_HALFWAY(&corners[1], &from[1], &from[0]);
    SET_HALFWAY(&corners[2], &from[2], &from[0]);
    SET_HALFWAY(&corners[3], &from[3], &from[0]);
    screen = points; /* only here in the original */
    PROJECT_QUARTER(corners);
    halves[0] = colors[0];
    SET_HALFWAY_COLOR(halves[1], colors[1], colors[0]);
    SET_HALFWAY_COLOR(halves[2], colors[2], colors[0]);
    SET_HALFWAY_COLOR(halves[3], colors[3], colors[0]);
    PROJECT_LAST_CORNER(corners, screen, flag);
    DRAW_QUARTER(screen, flag, SubdivideShadedFace(corners, halves, screen),
                 ADD_SHADED_QUARTER(corners, halves, screen));

    corners[0] = corners[1];
    corners[2] = corners[3];
    corners[1] = from[1];
    SET_HALFWAY(&corners[3], &from[3], &from[1]);
    PROJECT_QUARTER(corners);
    halves[0] = halves[1];
    halves[2] = halves[3];
    halves[1] = colors[1];
    SET_HALFWAY_COLOR(halves[3], colors[3], colors[1]);
    PROJECT_LAST_CORNER(corners, screen, flag);
    DRAW_QUARTER(screen, flag, SubdivideShadedFace(corners, halves, screen),
                 ADD_SHADED_QUARTER(corners, halves, screen));

    corners[0] = corners[2];
    corners[1] = corners[3];
    SET_HALFWAY(&corners[2], &from[3], &from[2]);
    corners[3] = from[3];
    PROJECT_QUARTER(corners);
    halves[0] = halves[2];
    halves[1] = halves[3];
    SET_HALFWAY_COLOR(halves[2], colors[3], colors[2]);
    halves[3] = colors[3];
    PROJECT_LAST_CORNER(corners, screen, flag);
    DRAW_QUARTER(screen, flag, SubdivideShadedFace(corners, halves, screen),
                 ADD_SHADED_QUARTER(corners, halves, screen));

    corners[1] = corners[0];
    corners[3] = corners[2];
    SET_HALFWAY(&corners[0], &from[2], &from[0]);
    corners[2] = from[2];
    PROJECT_QUARTER(corners);
    halves[1] = halves[0];
    halves[3] = halves[2];
    SET_HALFWAY_COLOR(halves[0], colors[2], colors[0]);
    halves[2] = colors[2];
    PROJECT_LAST_CORNER(corners, screen, flag);
    DRAW_QUARTER(screen, flag, SubdivideShadedFace(corners, halves, screen),
                 ADD_SHADED_QUARTER(corners, halves, screen));

    g_scratch.splits--;
}

#define ADD_FLAT_QUARTER(corners, colors, screen)                                                  \
    do {                                                                                           \
        FlatQuad *packet = SCRATCHPAD->nextPrim;                                                   \
                                                                                                   \
        packet->color = (colors)[0] | SCRATCHPAD->code;                                            \
        packet->xy0 = (screen)[0].word;                                                            \
        packet->xy1 = (screen)[1].word;                                                            \
        packet->xy2 = (screen)[2].word;                                                            \
        packet->xy3 = (screen)[3].word;                                                            \
        COPY_POINT(&packet->xy0, &(screen)[0], &(screen)[0]);                                      \
        COPY_POINT(&packet->xy1, &(screen)[1], &(screen)[1]);                                      \
        COPY_POINT(&packet->xy2, &(screen)[2], &(screen)[2]);                                      \
        COPY_POINT(&packet->xy3, &(screen)[3], &(screen)[3]);                                      \
        END_PACKET(packet, 5);                                                                     \
    } while (0)

/* Cuts a face into quarters and draws them: the same with one colour, without a texture. */
void SubdivideFlatFace(SplitCorner *from, u32 *colors, ScreenPoint *points)
{
    SplitCorner corners[4];
    ScreenPoint *screen;
    u32 flag;

    g_scratch.splits++;

    corners[0] = from[0];
    SET_HALFWAY(&corners[1], &from[1], &from[0]);
    SET_HALFWAY(&corners[2], &from[2], &from[0]);
    SET_HALFWAY(&corners[3], &from[3], &from[0]);
    screen = points; /* only here in the original */
    PROJECT_QUARTER(corners);
    PROJECT_LAST_CORNER(corners, screen, flag);
    DRAW_QUARTER(screen, flag, SubdivideFlatFace(corners, colors, screen),
                 ADD_FLAT_QUARTER(corners, colors, screen));

    corners[0] = corners[1];
    corners[2] = corners[3];
    corners[1] = from[1];
    SET_HALFWAY(&corners[3], &from[3], &from[1]);
    PROJECT_QUARTER(corners);
    PROJECT_LAST_CORNER(corners, screen, flag);
    DRAW_QUARTER(screen, flag, SubdivideFlatFace(corners, colors, screen),
                 ADD_FLAT_QUARTER(corners, colors, screen));

    corners[0] = corners[2];
    corners[1] = corners[3];
    SET_HALFWAY(&corners[2], &from[3], &from[2]);
    corners[3] = from[3];
    PROJECT_QUARTER(corners);
    PROJECT_LAST_CORNER(corners, screen, flag);
    DRAW_QUARTER(screen, flag, SubdivideFlatFace(corners, colors, screen),
                 ADD_FLAT_QUARTER(corners, colors, screen));

    corners[1] = corners[0];
    corners[3] = corners[2];
    SET_HALFWAY(&corners[0], &from[2], &from[0]);
    corners[2] = from[2];
    PROJECT_QUARTER(corners);
    PROJECT_LAST_CORNER(corners, screen, flag);
    DRAW_QUARTER(screen, flag, SubdivideFlatFace(corners, colors, screen),
                 ADD_FLAT_QUARTER(corners, colors, screen));

    g_scratch.splits--;
}

/* True when a packet may be on the screen. */
#define IS_PACKET_ON_SCREEN(p)                                                                    \
    (((p)->x0 < 320 || (p)->x1 < 320 || (p)->x2 < 320 || (p)->x3 < 320) &&                        \
     ((p)->x0 >= 0 || (p)->x1 >= 0 || (p)->x2 >= 0 || (p)->x3 >= 0) &&                            \
     ((p)->y0 < 240 || (p)->y1 < 240 || (p)->y2 < 240 || (p)->y3 < 240) &&                        \
     ((p)->y0 >= 0 || (p)->y1 >= 0 || (p)->y2 >= 0 || (p)->y3 >= 0))

#define IS_PACKET_TOO_LARGE(p)                                                                    \
    (GET_SPAN((p)->x0, (p)->x1, (p)->x2, (p)->x3) >= MAX_FACE_WIDTH ||                         \
     GET_SPAN((p)->y0, (p)->y1, (p)->y2, (p)->y3) >= MAX_FACE_HEIGHT)

/* The corners and the points on the screen are put below the stack that was in use before. */
#define SPLIT_CORNERS ((SplitCorner *)SCRATCHPAD->savedStack - 4)
#define SPLIT_POINTS ((ScreenPoint *)SPLIT_CORNERS - 4)
#define FACE_CORNER(i) (*(SplitCorner *)&((ModelVertex **)SCRATCHPAD->corners)[i]->position)

/* The colour of a corner of a packet without the code, and its texture coordinates as one
 * number. */
#define PACKET_COLOR(r) (*(u32 *)&(r) & 0xFFFFFF)
#define PACKET_UV(u) (*(u16 *)&(u))

/* Takes back the last packet. */
#define REMOVE_PACKET(packet)                                   \
    g_scratch.nextTag = (packet)->tag;                          \
    SCRATCHPAD->nextPrim = (packet);                            \
    SCRATCHPAD->code = *(u32 *)&(packet)->r0 & 0xFF000000

/* The corners go around the face, those of a packet from side to side. */
#define COPY_CORNERS()                     \
    SPLIT_CORNERS[0] = FACE_CORNER(0);     \
    SPLIT_CORNERS[1] = FACE_CORNER(1);     \
    SPLIT_CORNERS[2] = FACE_CORNER(3);     \
    SPLIT_CORNERS[3] = FACE_CORNER(2)

#define COPY_UVS(packet)                                  \
    SPLIT_CORNERS[0].uv.both = PACKET_UV((packet)->u0);   \
    SPLIT_CORNERS[1].uv.both = PACKET_UV((packet)->u1);   \
    SPLIT_CORNERS[2].uv.both = PACKET_UV((packet)->u2);   \
    SPLIT_CORNERS[3].uv.both = PACKET_UV((packet)->u3)

/* The last of the packets that took its place goes on where it did. */
#define LINK_LAST_PACKET(type, packet)                                    \
    if (SCRATCHPAD->nextPrim != (packet)) {                               \
        ((type *)SCRATCHPAD->nextPrim)[-1].tag = g_scratch.nextTag;       \
        SCRATCHPAD->done = 1;                                             \
    }

/* Looks at the packet that was made last, for a face near the camera. Cuts the face into smaller
 * ones if a corner is too near or if it is too large for the hardware. */
void SubdivideNearFace(void)
{
    SCRATCHPAD->done = 0;
    switch (SCRATCHPAD->code) {
        case 0x3C000000: {
            POLY_GT4 *packet = (POLY_GT4 *)SCRATCHPAD->nextPrim - 1;
            u32 colors[4];

            if (IS_PACKET_ON_SCREEN(packet)) {
                if (SCRATCHPAD->flags != 0 || IS_PACKET_TOO_LARGE(packet)) {
                    REMOVE_PACKET(packet);
                    SCRATCHPAD->lastUv = packet->tpage << 16;
                    SCRATCHPAD->firstUv = packet->clut << 16;
                    COPY_CORNERS();
                    colors[0] = PACKET_COLOR(packet->r0);
                    colors[1] = PACKET_COLOR(packet->r1);
                    colors[2] = PACKET_COLOR(packet->r2);
                    colors[3] = PACKET_COLOR(packet->r3);
                    COPY_UVS(packet);
                    SubdivideShadedTexturedFace(SPLIT_CORNERS, colors, SPLIT_POINTS);
                    LINK_LAST_PACKET(POLY_GT4, packet);
                } else {
                    SCRATCHPAD->done = 1;
                }
            }
            break;
        }
        case 0x2C000000: {
            POLY_FT4 *packet = (POLY_FT4 *)SCRATCHPAD->nextPrim - 1;
            u32 colors[1];

            if (IS_PACKET_ON_SCREEN(packet)) {
                if (SCRATCHPAD->flags != 0 || IS_PACKET_TOO_LARGE(packet)) {
                    REMOVE_PACKET(packet);
                    SCRATCHPAD->lastUv = packet->tpage << 16;
                    SCRATCHPAD->firstUv = packet->clut << 16;
                    COPY_CORNERS();
                    colors[0] = PACKET_COLOR(packet->r0);
                    COPY_UVS(packet);
                    SubdivideTexturedFace(SPLIT_CORNERS, colors, SPLIT_POINTS);
                    LINK_LAST_PACKET(POLY_FT4, packet);
                } else {
                    SCRATCHPAD->done = 1;
                }
            }
            break;
        }
        case 0x38000000: {
            POLY_G4 *packet = (POLY_G4 *)SCRATCHPAD->nextPrim - 1;
            u32 colors[4];

            if (IS_PACKET_ON_SCREEN(packet)) {
                if (SCRATCHPAD->flags != 0 || IS_PACKET_TOO_LARGE(packet)) {
                    REMOVE_PACKET(packet);
                    COPY_CORNERS();
                    colors[0] = PACKET_COLOR(packet->r0);
                    colors[1] = PACKET_COLOR(packet->r1);
                    colors[2] = PACKET_COLOR(packet->r2);
                    colors[3] = PACKET_COLOR(packet->r3);
                    SubdivideShadedFace(SPLIT_CORNERS, colors, SPLIT_POINTS);
                    LINK_LAST_PACKET(POLY_G4, packet);
                } else {
                    SCRATCHPAD->done = 1;
                }
            }
            break;
        }
        case 0x28000000: {
            POLY_F4 *packet = (POLY_F4 *)SCRATCHPAD->nextPrim - 1;
            u32 colors[1];

            if (IS_PACKET_ON_SCREEN(packet)) {
                if (SCRATCHPAD->flags != 0 || IS_PACKET_TOO_LARGE(packet)) {
                    REMOVE_PACKET(packet);
                    COPY_CORNERS();
                    colors[0] = PACKET_COLOR(packet->r0);
                    SubdivideFlatFace(SPLIT_CORNERS, colors, SPLIT_POINTS);
                    LINK_LAST_PACKET(POLY_F4, packet);
                } else {
                    SCRATCHPAD->done = 1;
                }
            }
            break;
        }
        default:
            SCRATCHPAD->done = 1;
            break;
    }
}


void SetComputerButtons(s32 index, s32 value)
{
    g_computerButtons[index] = value;
}

/* Turns the strengths of two pieces into the health (0x1000 is 1) that each loses. The stronger one
 * may still have too little health left to finish the other. */
#define GET_LOSSES(a, b, strength, weakness)                                                      \
    {                                                                                             \
        s32 lost = FixedMul(strength, 0x40000000 / (weakness), 18) * (a)->health;                 \
                                                                                                  \
        if (lost >> 12 < (b)->health) {                                                           \
            weakness = (a)->health << 12;                                                         \
        } else {                                                                                  \
            weakness = FixedMul(weakness, 0x40000000 / (strength), 18) * (b)->health;             \
            if ((a)->health < weakness >> 12) {                                                   \
                weakness = (a)->health << 12;                                                     \
            }                                                                                     \
            lost = (b)->health << 12;                                                             \
        }                                                                                         \
        strength = lost;                                                                          \
    }


/* Works out a fight between two pieces that the computer thinks about, and takes the health that it
 * costs from both. Returns what the first one's side gains in AUR (0x1000 is 1), less than 0 for a
 * loss. */
s32 SimulateAiFight(s32 side, TeamUnit *unit, TeamUnit *enemy, s32 terrain)
{
    s32 ours = g_winOdds[unit->character][enemy->character];
    s32 theirs = 0x1000 - ours; /* then how much better the enemy is, then what the unit loses */
    s32 loss;                   /* of the enemy. First what makes ours and theirs 0x1000 together */
    s32 gain;

    ours += g_terrainOdds[terrain][unit->character];
    theirs += g_terrainOdds[terrain][enemy->character];
    if (ours + theirs != 0x1000) {
        loss = 0x1000000 / (ours + theirs);
        ours = FixedMul(ours, loss, 12);
        theirs = FixedMul(theirs, loss, 12);
    }
    theirs -= ours;
    loss = (0x1000 - theirs) * g_characters[enemy->character].maxHealth;
    theirs = (theirs + 0x1000) * g_characters[unit->character].maxHealth;
    if (loss >= theirs) {
        GET_LOSSES(unit, enemy, loss, theirs);
    } else {
        GET_LOSSES(enemy, unit, theirs, loss);
    }
    unit->health -= theirs >> 12;
    enemy->health -= loss >> 12;
    gain = loss / g_characters[enemy->character].maxHealth * g_characters[enemy->character].unk3E;
    if (enemy->health <= 0) {
        gain += 0x14000;
    }
    gain -= theirs / g_characters[unit->character].maxHealth * g_characters[unit->character].unk3E;
    if (unit->health <= 0) {
        gain -= 0x14000;
    }
    return gain;
}

/* Looks ahead at the fights of a piece on one kind of terrain, each named by its entry in the
 * menus. With a piece (entry): what its side gains when it fights the given enemy and then, as long
 * as it has health, the enemy that costs it most. Without one: tries all pieces that are left.
 * Returns the best gain, or the entry of the best piece if there is an enemy: -1 if none
 * of them gains. */
s32 RateTerrainFights(s32 side, s32 entry, s32 enemy, s32 terrain)
{
    MapPos pos;
    MapPos *home;
    PieceEntry *piece;
    TeamUnit *unit;
    TeamUnit *foe;
    s32 best;
    s32 least;
    s32 gain;
    s32 total;
    s32 health;
    s32 foeHealth;
    s32 left;
    u32 tried;
    s32 i;

    if (entry < 0 ||
        (unit = &g_teams[side].units[g_sidePieces[side][entry].unit])->health == 0) {
        home = &pos;
        if (!GetBaseCell(home, side)) {
            home = NULL;
        }
        best = NO_SCORE;
        i = entry;
        if (i > 0) {
            i = 0;
        }
        piece = &g_sidePieces[side][i];
        for (piece++, i++; piece->unit != -1; i++, piece++) {
            unit = &g_teams[side].units[piece->unit];
            if (unit->health > 0 && (home == NULL || !SAME_CELL(&piece->pos, home))) {
                gain = RateTerrainFights(side, i, enemy, terrain);
                if (best < gain) {
                    best = gain;
                    entry = i;
                }
            }
        }
        if (enemy < 0) {
            return best;
        }
        if (best > 0 || (home != NULL && SAME_CELL(&g_battleCell, home))) {
            return entry;
        }
        return -1;
    }
    home = &pos;
    health = unit->health;
    if (!GetBaseCell(home, 1 - side)) {
        home = NULL;
    }
    if (enemy < 0 ||
        (foe = &g_teams[1 - side].units[g_sidePieces[1 - side][enemy].unit])->health == 0) {
        total = 0;
    } else {
        foeHealth = foe->health;
        total = SimulateAiFight(side, unit, foe, terrain);
        foe->health = foeHealth;
    }
    tried = 0;
    while (unit->health > 0) {
        least = NO_DISTANCE;
        i = enemy;
        if (i >= 0) {
            tried |= 1 << i;
            i = 0;
        }
        piece = &g_sidePieces[1 - side][i];
        for (piece++, i++; piece->unit != -1; i++, piece++) {
            foe = &g_teams[1 - side].units[piece->unit];
            if (foe->health > 0 && !(tried & (1u << i)) &&
                (home == NULL || !SAME_CELL(&piece->pos, home))) {
                s32 oldHealth;
                s32 result;

                foeHealth = foe->health;
                oldHealth = unit->health;
                result = SimulateAiFight(side, unit, foe, terrain);
                foe->health = foeHealth;
                if (result < least) {
                    left = unit->health;
                    least = result;
                    enemy = i;
                }
                unit->health = oldHealth;
            }
        }
        if (least == NO_DISTANCE) {
            break;
        }
        unit->health = left;
        total += least;
    }
    unit->health = health;
    return total;
}

/* What a cell is to a side: 0x04 held by it, 0x10 held by the other, 0x08 its home, 0x20 the home
 * of the other, 0x80 next to its home, 0x40 a source of income. Name guessed. */
s32 GetCellStanding(s32 side, MapPos *pos)
{
    MapPos home;
    s32 owner;
    s32 unit;
    s32 flags = 0;
    s32 i;

    GET_CELL_OWNER(pos, &owner, &unit);
    if ((u32)owner < 2 && unit < NO_UNIT) {
        flags = 0x10;
        if (owner == side) {
            flags = 4;
        }
    }
    if (GetBaseCell(&home, 1 - side) && home.x == pos->x && home.y == pos->y) {
        flags |= 0x20;
    } else if (GetBaseCell(&home, side)) {
        if (home.x == pos->x && home.y == pos->y) {
            flags |= 8;
        } else {
            for (i = 0; i < 6; i++) {
                MapPos next;

                next.x = pos->x + g_neighbourSteps[i].x;
                next.y = pos->y + g_neighbourSteps[i].y;
                if (home.x == next.x && home.y == next.y) {
                    flags |= 0x80;
                    break;
                }
            }
        }
    }
    for (i = 0; i < TEAM_UNITS; i++) {
        MapPos *source = &g_match.state.aurSites[i];

        if (source->x != -1 && source->x == pos->x && source->y == pos->y) {
            flags |= 0x40;
            break;
        }
    }
    return flags;
}

/* Adds up what the pieces of a side from an entry on are worth, less for those that take several
 * turns to get to the cell. The health of the first one, known, already takes that into account. */
#define ADD_WORTH(entry, team, known, piece)                                                       \
    do {                                                                                           \
        s32 part;                                                                                  \
        u8 steps;                                                                                  \
                                                                                                   \
        piece = &g_teams[team].units[(entry)->unit];                                            \
        part = (piece->health << 12) / g_characters[piece->character].maxHealth;                     \
        if (piece != known) {                                                                      \
            steps = cell->steps[team][(entry)->unit];                                              \
            if (steps >= 2) {                                                                      \
                time = (steps - 2) / g_pieceInfo[piece->character].movement;                           \
                if (time > 0) {                                                                    \
                    part /= time + 1;                                                              \
                }                                                                                  \
            }                                                                                      \
        }                                                                                          \
        worth += part * g_characters[piece->character].unk3E;                                        \
        (entry)++;                                                                                 \
    } while ((entry)->unit != -1)

/* Looks ahead at the fights over a cell when a piece goes there: the pieces of both sides that can
 * be there in time come one after the other, the nearest first. Returns what the piece's side gains
 * in AUR (0x1000 is 1), or NO_SCORE if the piece needs more than five turns. */
s32 SimulateCellFights(MapPos *pos, Mover *mover)
{
    MapPos home;
    MapPos at;
    u8 oldSteps;
    s32 turns;
    MapCell *cell;
    PieceEntry *ours;
    PieceEntry *theirs;
    TeamUnit *unit;
    TeamUnit *foe;
    s32 health;
    s32 foeHealth;
    s32 total;
    s32 worth;
    s32 time; /* turns to get to the cell. First with 0x1000 as 1 */
    s32 side;
    s32 i;

    if ((u32)mover->distance >= 50 << 12) {
        return NO_SCORE;
    }
    cell = MAP_CELL(pos);
    oldSteps = cell->steps[mover->side][mover->index];
    cell->steps[mover->side][mover->index] = mover->distance >> 12;
    if (mover->flags & 1) {
        if (cell->steps[mover->side][mover->index] <= mover->info->movement) {
            cell->steps[mover->side][mover->index] = 0;
        } else {
            cell->steps[mover->side][mover->index] -= mover->info->movement;
            if (mover->unk16 & 0x10) {
                cell->steps[mover->side][mover->index]--;
            }
        }
    }
    turns = cell->steps[mover->side][mover->index] / mover->info->movement + 1;
    if (turns >= 6) {
        cell->steps[mover->side][mover->index] = oldSteps;
        return NO_SCORE;
    }
    if (turns < 2) {
        turns = 2;
    }
    for (side = 0; side < 2; side++) {
        g_sidePieces[side][0].unit = -1;
        /* BUG: only the first TEAM_UNITS pieces have steps. The others read the next side's, or
         * what comes after the cell. */
        for (i = 0, unit = g_teams[side].units; i < TEAM_SLOTS; i++, unit++) {
            if (unit->health > 0 && unit->object != NULL) {
                time = cell->steps[side][i] << 12;
                if (time == 0 ||
                    ((!GetBaseCell(&home, side) || SAME_CELL(pos, &home) ||
                      (PositionToCell(&unit->position, &at), !SAME_CELL(&home, &at))) &&
                     (unit->insaneTurns < 2 || time <= 0x1000))) {
                    time /= g_pieceInfo[unit->character].movement;
                    if (side == mover->side && unit->object != (Object *)-1 &&
                        (g_match.state.movedUnits >> i & 1)) {
                        time += 0x1000;
                    }
                    if (time >> 12 <= turns) {
                        PieceEntry *entry = g_sidePieces[side];

                        while (entry->unit != -1 &&
                               (cell->steps[side][entry->unit] << 12) /
                                       g_pieceInfo[g_teams[side].units[entry->unit].character]
                                           .movement <
                                   time) {
                            entry++;
                        }
                        MoveData((u8 *)(entry + 1), (u8 *)entry,
                                      (11 - (entry - g_sidePieces[side])) * sizeof(PieceEntry));
                        entry->unit = i;
                    }
                }
            }
        }
    }
    foe = NULL;
    unit = NULL;
    ours = &g_sidePieces[mover->side][-1];
    theirs = &g_sidePieces[1 - mover->side][-1];
    total = mover->unit->bias << 5;
    while (1) {
        u8 steps;

        if (unit == NULL || unit->health <= 0) {
            if (unit != NULL) {
                unit->health = health;
            }
            ours++;
            if (ours->unit == -1) {
                unit = NULL;
                if (foe == NULL) {
                    theirs++;
                    if (theirs->unit != -1) {
                        foe = &g_teams[1 - mover->side].units[theirs->unit];
                        foeHealth = foe->health;
                    }
                }
                break;
            }
            unit = &g_teams[mover->side].units[ours->unit];
            steps = cell->steps[mover->side][ours->unit];
            health = unit->health;
            if (steps >= 2) {
                if (mover->unk16 & 8) {
                    unit = NULL;
                    break;
                }
                time = (steps - 2) / g_pieceInfo[unit->character].movement;
                if (time > 0) {
                    unit->health = health / (time + 1);
                    if (unit->health == 0) {
                        unit->health = 1;
                    }
                }
            }
        }
        if (foe == NULL || foe->health <= 0) {
            if (foe != NULL) {
                foe->health = foeHealth;
            }
            theirs++;
            if (theirs->unit == -1) {
                foe = NULL;
                break;
            }
            foe = &g_teams[1 - mover->side].units[theirs->unit];
            steps = cell->steps[1 - mover->side][theirs->unit];
            foeHealth = foe->health;
            if (steps >= 2) {
                if (mover->unk16 & 0x20) {
                    foe = NULL;
                    break;
                }
                time = (steps - 2) / g_pieceInfo[foe->character].movement;
                if (time > 0) {
                    foe->health = foeHealth / (time + 1);
                    if (foe->health == 0) {
                        foe->health = 1;
                    }
                }
            }
        }
        total += SimulateAiFight(mover->side, unit, foe, MAP_CELL(pos)->terrain - 1);
    }
    worth = 0;
    if (unit != NULL) {
        /* foe is free here: it points to each piece in turn, as unit does below. */
        ADD_WORTH(ours, mover->side, unit, foe);
        unit->health = health;
        total += worth;
        if (mover->unk16 & 8) {
            if (worth < 50 << 12) {
                total = -100 << 12;
            }
        } else if (mover->unk16 & 0x20) {
            total = 100 << 12;
        }
    } else if (foe != NULL) {
        ADD_WORTH(theirs, 1 - mover->side, foe, unit);
        foe->health = foeHealth;
        total -= worth;
        if (mover->unk16 & 0x20) {
            if (worth < 20 << 12) {
                total = 100 << 12;
            }
        } else if (mover->unk16 & 8) {
            total = -100 << 12;
        }
    }
    cell->steps[mover->side][mover->index] = oldSteps;
    return total;
}

/* True when a piece can't end its turn on a cell because of what is there: ground it may not enter,
 * or a cell next to it that GetCellRefusal finds something on. */
#define IS_CELL_BLOCKED(mover, pos)                                                                \
    ((mover)->info->terrain[MAP_CELL(pos)->terrain].effect == 7 ||                                 \
     ((u32)MAP_CELL(pos)->distance < 0x1000 &&                                                     \
      GetCellRefusal((CellRef *)(pos), (mover)->leader->info,                                       \
                    (mover)->leader->unit->character) >= 0))

/* Follows the way of a piece back from a cell, to the farthest cell on it where its turn can end.
 * Puts that cell in found and the one after it in last. Without last, all cells but those that are
 * blocked will do. Returns the distance of the cell. */
s32 FindTurnStopCell(MapPos *to, Mover *mover, MapPos *found, MapPos *last)
{
    s32 owner;
    s32 unit;
    s32 distance = MAP_CELL(to)->distance;
    s32 power;
    s32 step;
    s32 i;

    *found = *to;
    if (last == NULL) {
        power = 49;
        owner = 0;
    } else {
        *last = *found;
        GET_CELL_OWNER(found, &owner, &unit);
        power = mover->info->movement;
    }
    while (distance >> 12 > power || (power == 0 && (u32)distance >= 2) ||
           (distance != 0 && ((u32)owner < 2 || IS_CELL_BLOCKED(mover, found)))) {
        MapPos from;

        if (last != NULL) {
            *last = *found;
        }
        from = *found;
        for (i = 0; i < 6; i++) {
            MapPos next;

            next.x = from.x + g_neighbourSteps[i].x;
            next.y = from.y + g_neighbourSteps[i].y;
            if (!IsCellOnMap(&next)) {
                continue;
            }
            step = MAP_CELL(&next)->distance;
            if (((step == 0 && (u32)distance >= 0x1000) || step >= 0x1000) &&
                !AreCellsAdjacent(&next, (CellRef *)&from)) {
                continue;
            }
            if (step == distance && (u32)step < (u32)MAP_CELL(found)->distance) {
                GET_CELL_OWNER(&next, &owner, &unit);
                if ((u32)owner >= 2 && !IS_CELL_BLOCKED(mover, &next)) {
                    GET_CELL_OWNER(found, &owner, &unit);
                    if ((u32)owner < 2 || IS_CELL_BLOCKED(mover, found)) {
                        distance = step;
                        *found = next;
                    }
                }
            } else if ((u32)step < (u32)distance) {
                distance = step;
                *found = next;
            }
        }
        GET_CELL_OWNER(found, &owner, &unit);
    }
    return MAP_CELL(found)->distance;
}

/* What a source of income is worth to a side: more when it has little AUR. */
#define INCOME_WORTH(side) ((400 - g_match.teams[side].aur) << 12 >> 3)

/* For these two characters it counts twice. */
#define GAINS_FROM_SOURCES(unit) ((unit)->character == 3 || (unit)->character == 10)

/* Keeps a plan for a piece if it is better than the ones there are: to go towards pos, for what is
 * at the target of the mover. Each piece has PLANS plans, at most one for each target. */
void AddPlan(Mover *mover, MapPos *pos, s32 distance, s32 flags, s32 score)
{
    MapPos home;
    MapPos stop; /* the last cell of this turn */
    MapPos next; /* and the one after it */
    Plan *plan;
    Plan *same;
    Plan *worst;
    Plan *worstIncome;
    s32 incomes;
    s32 factor;
    s32 income;
    s32 missing;
    s32 kind;
    s32 old; /* a member of the mover while it is changed. First the way from a cell next to pos */
    s16 cost;
    s16 price;
    s16 total;
    s32 turns;
    s32 i;

    if (score <= NO_SCORE || distance >= 0x32000) {
        return;
    }
    if (distance <= 0) {
        if (mover != mover->leader) {
            return;
        }
        distance = 0;
    }
    cost = mover->cost;
    price = mover->unit->object == NULL ? g_characters[mover->unit->character].unk3E : 0;
    if (mover == mover->leader) {
        flags &= ~0x80;
    } else {
        flags |= 0x80;
        cost += mover->leader->cost;
        price += mover->unit != mover->leader->unit && mover->leader->unit->object == NULL
                     ? g_characters[mover->leader->unit->character].unk3E
                     : 0;
    }
    total = cost + price;
    turns = (distance - 0xFFF) >> 12;
    if (turns <= 0) {
        turns = 0;
    } else {
        turns /= mover->info->movement;
    }
    if (g_match.teams[mover->side].aur < total) {
        income = GetSideIncome(mover->side);
        if (income == 0) {
            return;
        }
        missing = total - g_match.teams[mover->side].aur - 1;
        turns += (missing + income) / income;
    }
    factor = 0x1000 - (turns << 10);
    if (factor <= 0) {
        factor = 0x200;
    }
    score = FixedMul(score, factor, 12);
    if (cost != 0) {
        score -= (cost >> 2) << 12;
    }
    if (!(mover->flags & 1) || distance == 0) {
        flags &= ~1;
    }
    if ((distance != 0 || (flags & 0x80)) && GetBaseCell(&home, mover->side)) {
        if (mover->flags & 8) {
            if ((flags & 0x50) == 0x40) {
                return;
            }
            score -= (mover->unit->health << 12) / mover->unit->maxHealth *
                     g_characters[mover->unit->character].unk3E;
        } else if (mover->flags & 0x40) {
            s32 bonus = INCOME_WORTH(mover->side);

            if (bonus > 0) {
                if (GAINS_FROM_SOURCES(mover->unit)) {
                    bonus *= 2;
                }
                score -= bonus + mover->unk18;
            }
        }
    }
    incomes = 0;
    same = NULL;
    worstIncome = NULL;
    worst = NULL;
    for (i = 0, plan = g_unitPlans[mover->leader->index]; i < PLANS; i++, plan++) {
        if (plan->score == NO_SCORE) {
            worst = plan;
            break;
        }
        if (SAME_CELL(mover->to, &plan->target)) {
            same = plan;
            if (distance == 0 && SAME_CELL(&same->spawnCell, &same->to) &&
                ((flags | same->flags) & 2)) {
                if (flags & 2) {
                    if (score >= 0) {
                        score += plan->score;
                    }
                } else if (plan->score >= 0 && score >= 0) {
                    plan->score += score;
                }
            }
            if (plan->score >= score) {
                return;
            }
        }
        if (worst == NULL || plan->score < worst->score) {
            worst = plan;
        }
        if ((plan->flags & 0x50) == 0x40) {
            if (worstIncome == NULL || plan->score < worstIncome->score) {
                worstIncome = plan;
            }
            incomes++;
        }
    }
    plan = same;
    if (plan == NULL) {
        plan = worst;
        if (plan == NULL) {
            return;
        }
    }
    kind = flags & 0x50;
    if (kind == 0x40 && incomes == 2 && (plan->flags & 0x50) != kind) {
        plan = worstIncome;
    }
    if (plan->score >= score) {
        return;
    }
    if (same != NULL && plan != same) {
        same->score = NO_SCORE;
    }
    if (!(flags & 0x81)) {
        stop = *mover->from;
        next = *pos;
    } else {
        if (FindTurnStopCell(pos, mover, &stop, &next) >> 12 < mover->info->movement &&
            !SAME_CELL(&stop, pos) && !SAME_CELL(&next, pos)) {
            s32 least = NO_DISTANCE;
            s32 j;

            for (j = 0; j < 6; j++) {
                MapPos near;
                MapPos nearStop;
                MapPos nearNext;

                near.x = pos->x + g_neighbourSteps[j].x;
                near.y = pos->y + g_neighbourSteps[j].y;
                if (IsCellOnMap(&near) && AreCellsAdjacent(&near, (CellRef *)pos)) {
                    old = FindTurnStopCell(&near, mover, &nearStop, &nearNext);
                    if (old != 0 && old < least) {
                        if (SAME_CELL(&nearStop, &near)) {
                            stop = nearStop;
                            next = *pos;
                            least = old;
                        } else if (!SAME_CELL(&nearNext, pos) && old < least - 0x32000) {
                            least = old + 0x32000;
                            stop = nearStop;
                            next = nearNext;
                        }
                    }
                }
            }
        }
        if ((flags & 2) && !SAME_CELL(mover->to, &stop) && !SAME_CELL(mover->to, &next)) {
            next = stop;
            flags &= ~2;
        }
        if (SAME_CELL(mover->from, &stop)) {
            if (flags & 0x80) {
                return;
            }
            if (GetCellUnit(1 - mover->side, &next) == NO_UNIT ||
                GetBarrierTurns((CellRef *)&next, mover->unit->character) != 0) {
                flags &= ~1;
            }
        }
    }
    if (mover->leader->unit->object == NULL) {
        old = mover->info->movement;
        mover->info->movement = 0;
        while ((u32)FindTurnStopCell(&stop, mover, &stop, &next) >= 2) {
        }
        mover->info->movement = old;
        if (SAME_CELL(mover->from, &stop) && GetCellUnit(mover->side, &stop) != NO_UNIT) {
            s32 start;
            s32 j;

            if (!FindSummonCells(mover->side)) {
                return;
            }
            if (SAME_CELL(&stop, pos) || CountCellSteps(&stop, pos) >= 2) {
                start = g_targetCellCount;
            } else {
                for (start = 0; start < g_targetCellCount; start++) {
                    for (j = 0; j < 6; j++) {
                        next.x = g_targetCells[start].x + g_neighbourSteps[j].x;
                        next.y = g_targetCells[start].y + g_neighbourSteps[j].y;
                        if (SAME_CELL(&next, pos)) {
                            break;
                        }
                    }
                    if (j < 6) {
                        break;
                    }
                }
            }
            if (start < g_targetCellCount) {
                stop = g_targetCells[start];
            } else {
                s32 most = NO_SCORE;

                old = mover->distance;
                mover->distance = 0;
                while (start-- != 0) {
                    MapPos *cell = &g_targetCells[start];
                    s32 before;
                    s32 gain;

                    if (func_8003A648(mover->side, mover->unit->character, (CellRef *)cell) == 0) {
                        before = SimulateCellFights(cell, mover);
                        if (before == NO_SCORE) {
                            before = 0;
                        }
                        mover->leader->unit->object = (Object *)-1;
                        gain = SimulateCellFights(cell, mover);
                        mover->leader->unit->object = NULL;
                        gain -= before;
                        if (gain > most) {
                            most = gain;
                            i = start;
                        }
                    }
                }
                mover->distance = old;
                next = g_targetCells[i];
                stop = next;
            }
        }
    }
    plan->spawnCell = stop;
    plan->unk14 = next;
    plan->score = score;
    plan->cost = total;
    if (distance == 0) {
        plan->unk05 = 0;
    } else {
        plan->unk05 = turns + 1;
        if (!(flags & 3)) {
            plan->unk05 = turns + 2;
        }
    }
    if (mover->leader->unit->object == NULL) {
        flags &= ~1;
        flags |= 2;
    }
    plan->flags = flags;
    plan->to = *mover->leader->from;
    plan->target = *(MapPos *)mover->to;
}

/* Rates a move towards the target of a mover, to a cell from where the target can be reached. */
void RateAttackMove(Mover *mover, s32 score)
{
    MapPos found;
    MapPos pos;
    MapPos *at;
    s32 reach = (u16)mover->powerResult;
    s32 best;
    s32 distance;
    s32 loss;
    s32 flags;

    if (reach == 0) {
        reach = 1;
    }
    if (CountCellSteps(mover->from, (MapPos *)mover->to) <= reach) {
        distance = 0;
        at = (MapPos *)mover->to;
    } else {
        best = -1;
        pos = *(MapPos *)mover->to;
        do {
            distance = FindTurnStopCell(&pos, mover, &pos, NULL);
            if (CountCellSteps(&pos, (MapPos *)mover->to) <= reach) {
                found = pos;
                best = distance;
            }
        } while (distance != 0 && reach >= 2);
        distance = best;
        if (distance == -1) {
            return;
        }
        at = &found;
        if (CountCellSteps(at, (MapPos *)mover->to) == 1) {
            at = (MapPos *)mover->to;
        }
    }
    if (distance == 0) {
        flags = 2;
    } else {
        mover->distance = distance;
        loss = SimulateCellFights(at, mover);
        if (loss < 0) {
            score += loss;
        }
        flags = mover->flags & 1;
        if (flags && mover->info->movement >= distance >> 12 && at == (MapPos *)mover->to) {
            flags |= 2;
        }
    }
    AddPlan(mover, at, distance, flags | (mover->unk16 & 0x14), score);
}

/* Rates the use of a cell's effect by a piece that goes there. Mover.unk16 says what for (see
 * GetCellStanding) and loses the bits that turn out not to matter. Returns NO_SCORE if it is of
 * no use. */
s32 RateCellEffect(Mover *mover)
{
    Object *object;
    s32 risk;
    s32 gain;
    s32 bonus;

    if (mover->unk16 == 0) {
        return NO_SCORE;
    }
    object = mover->unit->object;
    mover->unit->object = NULL;
    risk = SimulateCellFights((MapPos *)mover->to, mover);
    if (risk == NO_SCORE) {
        mover->unit->object = object;
        return NO_SCORE;
    }
    mover->unit->object = (Object *)-1;
    gain = SimulateCellFights((MapPos *)mover->to, mover);
    mover->unit->object = object;
    bonus = 0;
    if ((mover->unk16 & 0x68) == 0x40) {
        if (!(mover->unk16 & 0x14)) {
            bonus = INCOME_WORTH(mover->side);
            if (bonus <= 0) {
                return NO_SCORE;
            }
            if (GAINS_FROM_SOURCES(mover->unit)) {
                bonus *= 2;
            }
            if (gain > 0) {
                gain = 0;
            }
            return bonus + gain;
        }
        if (mover->distance == 0) {
            return 0;
        }
        mover->unk16 &= ~0x40;
    }
    if (mover->unk16 & 0x10) {
        s32 owner;
        s32 unit;

        if (mover->unit->overloadTurns != 0) {
            bonus = 200 << 12;
        }
        GET_CELL_OWNER(mover->to, &owner, &unit);
        unit = (&g_match.teams[owner].units[unit])->insaneTurns;
        if (unit > 0) {
            bonus = bonus >= 0 ? bonus >> unit : bonus << unit;
        }
    } else if (mover->unk16 & 0xC) {
        s32 owner;
        s32 unit;

        GET_CELL_OWNER(mover->to, &owner, &unit);
        if (mover->unit->health == mover->unit->maxHealth || mover->unk16 == 8 ||
            (g_match.teams[owner].units[unit].character != 6 &&
             g_match.teams[owner].units[unit].character != 13 &&
             (!(mover->unk16 & 8) ||
              !(g_match.teams[mover->side].characters & (1 << 6 | 1 << 13))))) {
            if (mover->unk16 & 4) {
                if (risk > 0 || (mover->unit->object != NULL && !(mover->unk16 & 8) &&
                                 gain > 20 << 12)) {
                    if (mover->unk18 >= 0 || (mover->flags & 8) || mover->distance == 0) {
                        return NO_SCORE;
                    }
                    gain = -mover->unk18 >> 1;
                    mover->unk16 &= ~8;
                }
                mover->unk16 &= ~0x40;
            }
            if (mover->unk16 & 8) {
                bonus = 500 << 12;
            }
        } else {
            bonus = ((mover->unit->maxHealth - mover->unit->health * 2) << 12) /
                    mover->unit->maxHealth * g_characters[mover->unit->character].unk3E >> 1;
            if (bonus < 0 || mover->distance == 0) {
                return NO_SCORE;
            }
            mover->unk16 &= ~0x48;
            if (gain > 0) {
                gain = 0;
            }
        }
    }
    return bonus + gain;
}
