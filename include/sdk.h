#ifndef SDK_H
#define SDK_H

#include "types.h"

/* The parts of Sony's PSY-Q 4.2 library that the game uses, declared from their documented
 * interfaces. The library itself is linked from the original executable. */

/* libapi */
typedef struct {
    u32 pc0;
    u32 gp0;
    u32 t_addr;
    u32 t_size;
    u32 d_addr;
    u32 d_size;
    u32 b_addr;
    u32 b_size;
    u32 s_addr;
    u32 s_size;
    u32 sp;
    u32 fp;
    u32 gp;
    u32 ret;
    u32 base;
} EXEC;

typedef struct {
    char key[8];
    u32 text;
    u32 data;
    EXEC exec;
    char title[60];
} XF_HDR;

s32 EnterCriticalSection(void);
void ExitCriticalSection(void);
s32 Exec(EXEC *exec, s32 argc, char **argv);
void FlushCache(void);

#define DescSW 0xF4000000
#define DescRC 0xF2000000
#define RCntCNT0 (DescRC | 0x00)
#define RCntCNT1 (DescRC | 0x01)
#define RCntCNT2 (DescRC | 0x02)
#define RCntCNT3 (DescRC | 0x03)

#define EvSpINT 0x0002
#define EvMdINTR 0x1000
#define RCntMdINTR 0x1000

s32 OpenEvent(u32 desc, s32 spec, s32 mode, s32 (*func)());
s32 CloseEvent(s32 event);
s32 EnableEvent(s32 event);
s32 DisableEvent(s32 event);

s32 SetRCnt(u32 spec, u16 target, s32 mode);
s32 GetRCnt(u32 spec);
s32 StartRCnt(u32 spec);
s32 StopRCnt(u32 spec);

s32 InitPAD(char *bufA, s32 lenA, char *bufB, s32 lenB);
s32 StartPAD(void);
void StopPAD(void);
void ChangeClearPAD(s32 val);
void _96_remove(void);

/* libc and libc2 */
typedef s32 jmp_buf[12];

#ifdef PORT /* the system's own needs a larger jmp_buf: port/setjmp.c */
#define setjmp Game_SetJmp
#define longjmp Game_LongJmp
s32 setjmp(jmp_buf env) __attribute__((returns_twice));
void longjmp(jmp_buf env, s32 val) __attribute__((noreturn));
#else
s32 setjmp(jmp_buf env);
void longjmp(jmp_buf env, s32 val);
#endif
s32 printf(const char *format, ...);
s32 sprintf(char *buf, const char *format, ...);
char *strcpy(char *dst, const char *src);
char *strchr(const char *s, s32 c);

void InitHeap3(void *head, u32 size);
void *malloc3(u32 size);
void free3(void *block);

/* libetc */
s32 ResetCallback(void);
s32 StopCallback(void);
s32 VSync(s32 mode);
s32 VSyncCallback(void (*func)(void));

/* libgpu */
typedef struct {
    s16 x;
    s16 y;
    s16 w;
    s16 h;
} RECT;

typedef struct {
    u32 tag;
    u32 code[15];
} DR_ENV;

typedef struct {
    RECT clip;
    s16 ofs[2];
    RECT tw;
    u16 tpage;
    u8 dtd;
    u8 dfe;
    u8 isbg;
    u8 r0;
    u8 g0;
    u8 b0;
    DR_ENV dr_env;
} DRAWENV;

typedef struct {
    RECT disp;
    RECT screen;
    u8 isinter;
    u8 isrgb24;
    u8 pad0;
    u8 pad1;
} DISPENV;

/* The common start of every primitive. */
typedef struct {
    u32 addr : 24;
    u32 len : 8;
    u8 r0;
    u8 g0;
    u8 b0;
    u8 code;
} P_TAG;

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    s16 x1, y1;
    s16 x2, y2;
} POLY_F3;

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    s16 x1, y1;
    s16 x2, y2;
    s16 x3, y3;
} POLY_F4;

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
    s16 x1, y1;
    u8 u1, v1;
    u16 tpage;
    s16 x2, y2;
    u8 u2, v2;
    u16 pad1;
} POLY_FT3;

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
    s16 x1, y1;
    u8 u1, v1;
    u16 tpage;
    s16 x2, y2;
    u8 u2, v2;
    u16 pad1;
    s16 x3, y3;
    u8 u3, v3;
    u16 pad2;
} POLY_FT4;

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 r1, g1, b1, pad1;
    s16 x1, y1;
    u8 r2, g2, b2, pad2;
    s16 x2, y2;
} POLY_G3;

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 r1, g1, b1, pad1;
    s16 x1, y1;
    u8 r2, g2, b2, pad2;
    s16 x2, y2;
    u8 r3, g3, b3, pad3;
    s16 x3, y3;
} POLY_G4;

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
    u8 r1, g1, b1, p1;
    s16 x1, y1;
    u8 u1, v1;
    u16 tpage;
    u8 r2, g2, b2, p2;
    s16 x2, y2;
    u8 u2, v2;
    u16 pad2;
} POLY_GT3;

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
    u8 r1, g1, b1, p1;
    s16 x1, y1;
    u8 u1, v1;
    u16 tpage;
    u8 r2, g2, b2, p2;
    s16 x2, y2;
    u8 u2, v2;
    u16 pad2;
    u8 r3, g3, b3, p3;
    s16 x3, y3;
    u8 u3, v3;
    u16 pad3;
} POLY_GT4;

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    s16 x1, y1;
} LINE_F2;

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 r1, g1, b1, p1;
    s16 x1, y1;
} LINE_G2;

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
    s16 w, h;
} SPRT;

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
} SPRT_16;

typedef SPRT_16 SPRT_8;

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    s16 w, h;
} TILE;

typedef struct {
    u32 tag;
    u32 code[1];
} DR_TPAGE;

typedef struct {
    u32 tag;
    u32 code[2];
} DR_MODE;

#define setlen(p, _len) (((P_TAG *)(p))->len = (u8)(_len))
#define setaddr(p, _addr) (((P_TAG *)(p))->addr = (u32)(_addr))
#define setcode(p, _code) (((P_TAG *)(p))->code = (u8)(_code))
#define getlen(p) (u8)(((P_TAG *)(p))->len)
#define getcode(p) (u8)(((P_TAG *)(p))->code)
#define getaddr(p) (u32)(((P_TAG *)(p))->addr)

#define addPrim(ot, p) setaddr(p, getaddr(ot)), setaddr(ot, p)

#define setPolyF3(p) setlen(p, 4), setcode(p, 0x20)
#define setPolyFT3(p) setlen(p, 7), setcode(p, 0x24)
#define setPolyG3(p) setlen(p, 6), setcode(p, 0x30)
#define setPolyGT3(p) setlen(p, 9), setcode(p, 0x34)
#define setPolyF4(p) setlen(p, 5), setcode(p, 0x28)
#define setPolyFT4(p) setlen(p, 9), setcode(p, 0x2C)
#define setPolyG4(p) setlen(p, 8), setcode(p, 0x38)
#define setPolyGT4(p) setlen(p, 12), setcode(p, 0x3C)
#define setSprt8(p) setlen(p, 3), setcode(p, 0x74)
#define setSprt16(p) setlen(p, 3), setcode(p, 0x7C)
#define setSprt(p) setlen(p, 4), setcode(p, 0x64)
#define setTile(p) setlen(p, 3), setcode(p, 0x60)
#define setLineF2(p) setlen(p, 3), setcode(p, 0x40)
#define setLineG2(p) setlen(p, 4), setcode(p, 0x50)

#define setSemiTrans(p, abe) \
    ((abe) ? setcode(p, getcode(p) | 0x02) : setcode(p, getcode(p) & ~0x02))
#define setShadeTex(p, tge) \
    ((tge) ? setcode(p, getcode(p) | 0x01) : setcode(p, getcode(p) & ~0x01))

#define setRECT(r, _x, _y, _w, _h) \
    (r)->x = (_x), (r)->y = (_y), (r)->w = (_w), (r)->h = (_h)
#define setRGB0(p, _r0, _g0, _b0) (p)->r0 = _r0, (p)->g0 = _g0, (p)->b0 = _b0
#define setXY0(p, _x0, _y0) (p)->x0 = (_x0), (p)->y0 = (_y0)
#define setUV0(p, _u0, _v0) (p)->u0 = (_u0), (p)->v0 = (_v0)
#define setWH(p, _w, _h) (p)->w = _w, (p)->h = _h

#define getTPage(tp, abr, x, y) \
    ((((tp) & 0x3) << 7) | (((abr) & 0x3) << 5) | (((y) & 0x100) >> 4) | \
     (((x) & 0x3FF) >> 6) | (((y) & 0x200) << 2))
#define getClut(x, y) (((y) << 6) | (((x) >> 4) & 0x3F))

s32 ResetGraph(s32 mode);
void SetDispMask(s32 mask);
s32 DrawSync(s32 mode);
u32 DrawSyncCallback(void (*func)(void));
s32 ClearImage(RECT *rect, u8 r, u8 g, u8 b);
s32 LoadImage(RECT *rect, u32 *p);
s32 MoveImage(RECT *rect, s32 x, s32 y);
u32 *ClearOTagR(u32 *ot, s32 n);
void DrawOTag(u32 *p);
DRAWENV *PutDrawEnv(DRAWENV *env);
DISPENV *PutDispEnv(DISPENV *env);
DISPENV *SetDefDispEnv(DISPENV *env, s32 x, s32 y, s32 w, s32 h);

/* libgte. The coprocessor macros are in gte.h. */
typedef struct {
    s16 m[3][3];
    s32 t[3];
} MATRIX;

typedef struct {
    s32 vx;
    s32 vy;
    s32 vz;
    s32 pad;
} VECTOR;

typedef struct {
    s16 vx;
    s16 vy;
    s16 vz;
    s16 pad;
} SVECTOR;

typedef struct {
    u8 r;
    u8 g;
    u8 b;
    u8 cd;
} CVECTOR;

typedef struct {
    s16 vx;
    s16 vy;
} DVECTOR;

void InitGeom(void);
s32 SquareRoot12(s32 a);
MATRIX *MulRotMatrix0(MATRIX *m0, MATRIX *m1);
MATRIX *MulRotMatrix(MATRIX *m0);
VECTOR *ApplyRotMatrixLV(VECTOR *v0, VECTOR *v1);
s32 VectorNormalSS(SVECTOR *v0, SVECTOR *v1);

/* libgs */
void GsSetProjection(s32 h);

/* libcd */
typedef struct {
    u8 minute;
    u8 second;
    u8 sector;
    u8 track;
} CdlLOC;

typedef struct {
    CdlLOC pos;
    u32 size;
    char name[16];
} CdlFILE;

#define CdlSetloc 0x02

#define CdlComplete 0x02
#define CdlDiskError 0x05

#define CdlModeSpeed 0x80

s32 CdInit(void);
s32 CdReset(s32 mode);
s32 CdSync(s32 mode, u8 *result);
s32 CdControl(u8 com, u8 *param, u8 *result);
CdlFILE *CdSearchFile(CdlFILE *file, char *name);
s32 CdRead(s32 sectors, u32 *buf, s32 mode);
s32 CdReadSync(s32 mode, u8 *result);
CdlLOC *CdIntToPos(s32 sector, CdlLOC *pos);
s32 CdPosToInt(CdlLOC *pos);
s32 CdControlB(u8 com, u8 *param, u8 *result);
s32 CdControlF(u8 com, u8 *param);
s32 CdLastCom(void);
s32 CdRead2(s32 mode);

typedef struct {
    u8 val0;
    u8 val1;
    u8 val2;
    u8 val3;
} CdlATV;

s32 CdMix(CdlATV *vol);

typedef struct {
    u16 id;
    u16 type;
    u16 secCount;
    u16 nSectors;
    u32 frameCount;
    u32 frameSize;
    u16 width;
    u16 height;
    u32 dummy1;
    u32 dummy2;
    CdlLOC loc;
} StHEADER;

void StSetRing(u32 *ring_addr, u32 ring_size);
void StUnSetRing(void);
void StSetStream(u32 mode, u32 start_frame, u32 end_frame, s32 (*func1)(), s32 (*func2)());
u32 StFreeRing(u32 *base);
u32 StGetNext(u32 **addr, u32 **header);
void StCdInterrupt(void);

/* libpress */
void DecDCTReset(s32 mode);
void DecDCTin(u32 *buf, s32 mode);
void DecDCTout(u32 *buf, s32 size);
s32 DecDCTvlc(u32 *bs, u32 *buf);
s32 DecDCToutCallback(void (*func)(void));

/* libspu */
#define SPU_ON 1

typedef struct {
    s16 left;
    s16 right;
} SpuVolume;

typedef struct {
    u32 voice;
    u32 mask;
    SpuVolume volume;
    SpuVolume volmode;
    SpuVolume volumex;
    u16 pitch;
    u16 note;
    u16 sample_note;
    s16 envx;
    u32 addr;
    u32 loop_addr;
    s32 a_mode;
    s32 s_mode;
    s32 r_mode;
    u16 ar;
    u16 dr;
    u16 sr;
    u16 rr;
    u16 sl;
    u16 adsr1;
    u16 adsr2;
} SpuVoiceAttr;

typedef struct {
    u32 mask;
    s32 mode;
    SpuVolume depth;
    s32 delay;
    s32 feedback;
} SpuReverbAttr;

void _SpuInit(s32 hot);
void SpuQuit(void);
void SpuSetKey(s32 on_off, u32 voice_bit);
void SpuSetKeyOnWithAttr(SpuVoiceAttr *attr);
s32 SpuGetKeyStatus(u32 voice_bit);
void SpuSetVoiceAttr(SpuVoiceAttr *attr);
s32 SpuSetReverbModeParam(SpuReverbAttr *attr);
s32 SpuClearReverbWorkArea(s32 mode);
s32 SpuSetTransferMode(s32 mode);
u32 SpuSetTransferStartAddr(u32 addr);
u32 SpuWrite(u8 *addr, u32 size);
s32 SpuIsTransferCompleted(s32 flag);

/* libsnd */
void SsInit(void);
void SsEnd(void);
void SsQuit(void);
void SsStart(void);
void SsSetTickMode(s32 tick_mode);
void SsSetTableSize(char *table, s16 s_max, s16 t_max);
void SsSetMono(void);
void SsSetStereo(void);
char SsSetReservedVoice(unsigned char voices);
s16 SsVabFakeHead(u8 *addr, s16 vabid, u32 sbaddr);
s16 SsVabFakeBody(s16 vabid);
void SsVabClose(s16 vabid);
s16 SsSeqOpen(u32 *addr, s16 vabid);
void SsSeqClose(s16 seq_access_num);
void SsSeqPlay(s16 seq_access_num, char play_mode, s16 l_count);
void SsSeqStop(s16 seq_access_num);
void SsSeqPause(s16 seq_access_num);
void SsSeqReplay(s16 seq_access_num);
void SsSeqSetVol(s16 seq_access_num, s16 voll, s16 volr);
void SsUtReverbOff(void);
void SsUtReverbOn(void);
s16 SsUtSetReverbType(s16 type);
void SsUtSetReverbDepth(s16 ldepth, s16 rdepth);

#endif
