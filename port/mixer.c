/*
 * libspu: the 24 voices of the sound chip. DECOMP-304 owns this file with sequencer.c and xa.c.
 *
 * Everything runs in the main thread. Mixer_Update makes sound until enough of it waits in the host's
 * queue (Host_QueueSound), or with --headless as much as time has passed. For each 1/60 second of
 * sound it calls Sequencer_Tick.
 */
#include "port.h"
#include "host.h"
#include "sdk.h"

void Mixer_Update(void)
{
}

/* SpuRead is SpuWrite: the game uploads its samples with it. */
u32 SpuRead(u8 *addr, u32 size)
{
    PORT_TODO();
    return size;
}

u32 SpuSetTransferStartAddr(u32 addr)
{
    PORT_TODO();
    return addr;
}

s32 SpuIsTransferCompleted(s32 flag)
{
    PORT_TODO();
    return 1;
}

void SpuInit(void)
{
    PORT_TODO();
}

void SpuInitHot(void)
{
    PORT_TODO();
}

void _SpuInit(s32 hot)
{
    PORT_TODO();
}

void SpuQuit(void)
{
    PORT_TODO();
}

void SpuSetKey(s32 on_off, u32 voice_bit)
{
    PORT_TODO();
}

void SpuSetKeyOnWithAttr(SpuVoiceAttr *attr)
{
    PORT_TODO();
}

s32 SpuGetKeyStatus(u32 voice_bit)
{
    PORT_TODO();
    return 0;
}

void SpuSetVoiceAttr(SpuVoiceAttr *attr)
{
    PORT_TODO();
}

s32 SpuSetReverbModeParam(SpuReverbAttr *attr)
{
    PORT_TODO();
    return 0;
}

s32 SpuClearReverbWorkArea(s32 mode)
{
    PORT_TODO();
    return 0;
}

s32 SpuSetTransferMode(s32 mode)
{
    PORT_TODO();
    return 0;
}
