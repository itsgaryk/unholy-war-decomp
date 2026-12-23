/* The port's sequencer and mixer for tools/port/compare_sound.py, which needs to look inside. */
#include "../../port/mixer.c"
#include "../../port/sequencer.c"

Options g_options;
ReverbPreset D_800CAA2C[REVERB_TYPES];
u32 D_800CA9FC[REVERB_TYPES];

void Port_Fail(const char *format, ...)
{
    abort();
}

void Port_Log(const char *format, ...)
{
}

void Port_Update(void)
{
}

u64 Port_GetTime(void)
{
    return 0;
}

void Host_QueueSound(const s16 *samples, s32 count)
{
}

s32 Host_GetQueuedSound(void)
{
    return 0;
}

void Xa_Mix(s16 *samples, s32 count)
{
}

/* The registers as one tick leaves them, and the keys that it changed. */
void Test_Tick(u32 voices[VOICES][6], u32 keys[3])
{
    s32 i;

    keys[1] = g_keysOff;
    keys[0] = g_keysOn & ~g_keysOff;
    Sequencer_Tick();
    keys[2] = g_reverbVoices;
    for (i = 0; i < VOICES; i++) {
        const Voice *voice = &g_voices[i];

        voices[i][0] = (u16)(voice->left / 2);
        voices[i][1] = (u16)(voice->right / 2);
        voices[i][2] = voice->pitch;
        voices[i][3] = voice->start / 8;
        voices[i][4] = voice->adsr1;
        voices[i][5] = voice->adsr2;
    }
}

/* Makes the sound until the next tick. */
void Test_Mix(s16 *samples)
{
    g_untilBlank = 0x7FFFFFFF;
    Mix(samples, HOST_SOUND_RATE / TICK_RATE);
}
