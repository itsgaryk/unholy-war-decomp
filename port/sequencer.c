/* libsnd: music in Sony's SEQ format, played through the voices of mixer.c. DECOMP-304. */
#include "port.h"
#include "sdk.h"

void Sequencer_Tick(void)
{
}

void SsInit(void)
{
    PORT_TODO();
}

void SsEnd(void)
{
    PORT_TODO();
}

void SsQuit(void)
{
    PORT_TODO();
}

void SsStart(void)
{
    PORT_TODO();
}

void SsSetTickMode(s32 tick_mode)
{
    PORT_TODO();
}

void SsSetTableSize(char *table, s16 s_max, s16 t_max)
{
    PORT_TODO();
}

void SsSetMono(void)
{
    PORT_TODO();
}

void SsSetStereo(void)
{
    PORT_TODO();
}

char SsSetReservedVoice(unsigned char voices)
{
    PORT_TODO();
    return 0;
}

s16 SsVabFakeHead(u8 *addr, s16 vabid, u32 sbaddr)
{
    PORT_TODO();
    return 0;
}

s16 SsVabFakeBody(s16 vabid)
{
    PORT_TODO();
    return 0;
}

void SsVabClose(s16 vabid)
{
    PORT_TODO();
}

s16 SsSeqOpen(u32 *addr, s16 vabid)
{
    PORT_TODO();
    return 0;
}

void SsSeqClose(s16 seq_access_num)
{
    PORT_TODO();
}

void SsSeqPlay(s16 seq_access_num, char play_mode, s16 l_count)
{
    PORT_TODO();
}

void SsSeqStop(s16 seq_access_num)
{
    PORT_TODO();
}

void SsSeqPause(s16 seq_access_num)
{
    PORT_TODO();
}

void SsSeqReplay(s16 seq_access_num)
{
    PORT_TODO();
}

void SsSeqSetVol(s16 seq_access_num, s16 voll, s16 volr)
{
    PORT_TODO();
}

s16 SsUtSetReverbType(s16 type)
{
    PORT_TODO();
    return 0;
}

void SsUtSetReverbDepth(s16 ldepth, s16 rdepth)
{
    PORT_TODO();
}
