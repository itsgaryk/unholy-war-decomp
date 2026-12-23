#include "common.h"
#include "game_turn.h"
#include "hit_test.h"
#include "ui_common.h"
#include "u_8009D798.h"
#include "u_800386AC.h"
#include "draw_2d.h"
#include "menu_screen.h"
#include "u_8005E2E4.h"
#include "question.h"
#include "music_and_relocate.h"
#include "scene_load.h"
#include "message_screens.h"
#include "menu_control.h"
#include "character_select.h"
#include "u_800539F8.h"
#include "turn.h"
#include "pickups.h"
#include "level_load.h"
#include "lighting.h"
#include "camera.h"

/* The three functions before this file, from the address in its name on, are in pickups.c: they
 * do not reach g_pendingEventCount through $gp. */
s8 g_eventCount;
s8 g_pendingEventCount;
SoundEmitter *g_activeEmitters;
s16 g_titleFrames;
s16 g_titleSound;
u8 g_fadeState;

__inline__ void PostEvent(s32 a, s32 b, s32 c)
{
    if (g_eventCount < 40) {
        g_events[g_eventCount++] = a | ((b + 1) << 12) | (c << 24);
    }
}

/* Turns a letter or digit into its place among the 62 of them. c is the address of a variable. */
#define TO_DIGIT(c) \
    do { \
        if (*(c) - '0' < 10) { \
            *(c) -= '0'; \
        } else if (*(c) - 'a' < 26) { \
            *(c) -= 'a' - 10; \
        } else if (*(c) - 'A' < 26) { \
            *(c) -= 'A' - 36; \
        } else { \
            return -1; \
        } \
    } while (0)

s32 TwoCharId(u32 first, u32 second)
{
    if (first == '_' || second == '_') {
        return 0;
    }
    TO_DIGIT(&first);
    TO_DIGIT(&second);
    return first * 62 + second + 1;
}

s8 MatchEvents(s32 *ids, s32 count)
{
    s8 known = g_eventCount;
    s8 result;
    s32 i;
    s32 left;
    s32 id;
    s32 found;
    s32 *entry;

    if (known != 0) {
        result = 0;
        for (i = 0; i < count; i++, ids++) {
            id = *ids & 0xFFF;
            if (id != 0) {
                *ids = id;
                left = known;
                entry = g_events;
                do {
                    found = *entry++;
                    if (id == (found & 0xFFF)) {
                        *ids = found;
                        result = 1;
                        break;
                    }
                } while (--left != 0);
            }
        }
        return result;
    }
    return 0;
}

__inline__ void PlayEmitterSound(SoundEmitter *emitter)
{
    SfxSample *sample = SoundSample(emitter);
    s32 voice = emitter->voice;
    s32 channel;

    channel = PlaySfxAt(sample, (voice >> 16) & 0x3FFF, (voice >> 8) & 0xFF, sample->frequency,
                            &emitter->position, emitter->unk5A << 5, voice & 0xFF, 1, 1) &
              0xFF;
    emitter->voice = (emitter->voice & ~0xFF) | channel;
}

__inline__ void StopEmitterSound(SoundEmitter *emitter)
{
    u32 voice = (u8)emitter->voice;

    if ((s8)IsSamplePlaying(SoundSample(emitter), voice)) {
        KeyOffVoice(voice);
    }
    emitter->voice |= 0xFF;
}

void func_8005A640(void)
{
    SoundEmitter *emitter;
    SoundEmitter *next;
    s32 voice;

    for (emitter = g_activeEmitters; emitter != NULL; emitter = next) {
        next = emitter->next;
        /* The match needs this loop: perhaps a macro. */
        do {
            if (emitter->unk53 == 10 && ((emitter->sound >> 16) & 0xFF) == 0 &&
                (emitter->sound + 0x1000000) >> 24 == 1) {
                voice = (u8)emitter->voice;
                if (voice < 8) {
                    StopEmitterSound(emitter);
                }
            }
            g_activeEmitters = emitter->next;
            emitter->next = NOT_LISTED;
        } while (0);
    }
}

void TriggerEmitter(SoundEmitter *emitter, s32 time)
{
    if (time == 0) {
        emitter->unk5C = 0;
        if (emitter->next == NOT_LISTED) {
            emitter->next = g_activeEmitters;
            g_activeEmitters = emitter;
        }
    } else if (time < 0) {
        if (emitter->unk53 != 10 || ((emitter->voice >> 16) & 0x3FFF)) {
            emitter->unk52 &= ~1;
        }
        if (((emitter->sound >> 12) & 0xF) != 1 || (emitter->flags & 0x81) || (emitter->unk52 & 1)) {
            emitter->unk5C = 0xFFFF0000;
        } else if (g_world->sceneStarted & 1) {
            emitter->unk5C = 0;
            if (emitter->next == NOT_LISTED) {
                emitter->next = g_activeEmitters;
                g_activeEmitters = emitter;
            }
        }
        emitter->unk52 &= ~0x40;
    } else {
        AddHitPair((s32)emitter, time);
    }
}

void UpdateEmitters(void)
{
    SoundEmitter *emitter;
    SoundEmitter *next;
    SoundEmitter *previous;

    if (g_pendingEventCount != 0) {
        s32 *id = g_pendingEvents;
        s32 count = g_pendingEventCount;

        do {
            g_events[g_eventCount++] = *id++;
        } while (--count != 0);
        g_pendingEventCount = 0;
    }
    for (emitter = (SoundEmitter *)g_world->unk84; emitter != NULL; emitter = next) {
        HitSphere sphere;
        SoundEmitter *other;
        s8 changed;

        next = emitter->unk00;
        if (!(!(emitter->flags & 0x81) && !(emitter->unk52 & 1))) {
            continue;
        }
        while (next != NULL && (next->flags & 0x81) && (next->unk52 & 1)) {
            next = next->unk00;
        }
        changed = (emitter->unk52 >> 6) & 1;
        emitter->unk52 &= ~0x40;
        sphere.position = emitter->position;
        sphere.radius = emitter->unk5A << 5;
        for (other = g_world->places[4]; other != NULL; other = other->unk00) {
            if (other->flags & 0x81) {
                continue;
            }
            if (!(other->unk52 & 1)) {
                s8 otherChanged = (other->unk52 >> 6) & 1;

                if (next == NULL) {
                    other->unk52 &= ~0x40;
                }
                if (changed || otherChanged) {
                    s32 reach = sphere.radius + (other->unk5A << 5) + 0x5000;

                    if (IS_WITHIN(&sphere.position, &other->position, reach)) {
                        Vec3 step;

                        step.x = emitter->unk40.x - other->unk40.x;
                        step.y = emitter->unk40.y - other->unk40.y;
                        step.z = emitter->unk40.z - other->unk40.z;
                        if (SweepSphere(&sphere, (Object *)other, &step, &reach, NULL)) {
                            other->unk5C = 0;
                            if (other->next == NOT_LISTED) {
                                other->next = g_activeEmitters;
                                g_activeEmitters = other;
                            }
                            other->unk52 &= ~0x40;
                        }
                    }
                }
            }
        }
    }
    previous = NULL;
    for (emitter = g_activeEmitters; emitter != NULL; emitter = next) {
        s32 wait = emitter->unk5C;
        s32 repeats = wait >> 16;

        next = emitter->next;
        if (repeats < 0) {
            /* The match needs this loop: perhaps a macro. */
            do {
                if (emitter->unk53 == 10 && ((emitter->sound >> 16) & 0xFF) == 0 &&
                    (emitter->sound + 0x1000000) >> 24 == 1) {
                    s32 voice = (u8)emitter->voice;

                    if (voice < 8) {
                        StopEmitterSound(emitter);
                    }
                }
            } while (0);
            if (previous == NULL) {
                g_activeEmitters = emitter->next;
            } else {
                previous->next = emitter->next;
            }
            emitter->next = NOT_LISTED;
        } else {
            if (repeats-- != 0) {
finish:
                if (repeats == 0 && (emitter->unk52 & 1)) {
                    if (((emitter->sound >> 12) & 0xF) != 1 || (emitter->flags & 1)) {
                        repeats = -1;
                        emitter->unk52 |= 0x40;
                    }
                    emitter->unk52 &= ~1;
                }
                emitter->unk5C = repeats << 16;
            } else {
                if (!(emitter->unk52 & 1)) {
                    wait = (emitter->sound >> 16) & 0xFF;
                    if ((emitter->unk52 & 2) && wait != 0) {
                        wait = NextRandom() % (wait * 15);
                        if (wait != 0) {
                            repeats = 0;
                            goto finish;
                        }
                    }
                    emitter->unk52 |= 1;
                }
                if (wait-- != 0) {
                    emitter->unk5C = wait;
                } else {
                    u32 sound = emitter->sound;

                    repeats = ((sound + 0x1000000) >> 24) - 1;
                    if (emitter->unk53 != 10) {
                        PostEvent(sound & 0xFFF, emitter->unk53, ((sound >> 12) & 0xF) - 1);
                    } else if (repeats == 0 && ((sound >> 16) & 0xFF) == 0) {
                        PlayEmitterSound(emitter);
                    } else {
                        s32 volume = (emitter->voice >> 16) & 0x3FFF;

                        if (volume != 0) {
                            s32 level;
                            s32 pan;

                            if (emitter->voice & 0x40000000) {
                                s32 half = ((volume - 1) & 0xFFF) >> 1;

                                if (half != 0) {
                                    volume -= NextRandom() % half;
                                }
                            }
                            pan = (emitter->voice >> 8) & 0xFF;
                            if (pan == 0) {
                                /* The loop, probably a macro, is needed for the match. */
                                do {
                                    GetSfxVolumeAndPan(&emitter->position, emitter->unk5A << 5,
                                                  volume > 0x1000 ? &level : NULL, &pan);
                                } while (0);
                                if (volume > 0x1000) {
                                    if (volume > 0x2000) {
                                        volume -= 0x1000;
                                        pan = 5;
                                    }
                                    volume = (level * (volume - 0x1000)) >> 12;
                                }
                            }
                            volume = (volume * g_sfxVolume) >> 12;
                            if (volume != 0) {
                                SfxSample *sample = SoundSample(emitter);
                                u32 frequency = 0;

                                if (emitter->voice < 0) {
                                    u32 quarter;

                                    frequency = sample->frequency;
                                    quarter = frequency >> 2;
                                    if (quarter != 0) {
                                        frequency += NextRandom() % quarter - (frequency >> 3);
                                    }
                                }
                                QueueSfx(sample, NULL, frequency, volume, pan, 1);
                            }
                        }
                    }
                    goto finish;
                }
            }
            previous = emitter;
        }
    }
}

void StartScreenFade(s32 colour)
{
    g_fadeFrames = FADE_STEPS;
    g_fadeColor = colour;
    g_fadeState = 2;
}

void UpdateFade(void)
{
    if (g_fadeFrames != 0) {
        g_fadeFrames--;
        g_fadeLevel = (g_fadeFrames << 12) / FADE_STEPS;
        if (g_fadeColor == 0) {
            DrawRect(0, 0xF00140, g_fadeLevel | 0x30000, 0xFFFFFF);
        } else {
            DrawRect(0, 0xF00140, g_fadeLevel | 0x20000, g_fadeColor);
        }
    } else {
        g_fadeState = 0;
    }
}

/* One turn of the main loop: runs what the game's flags ask for, or a frame of the fight. */
void RunGameTurn(void)
{
    if ((s8)UpdatePauseMenu()) {
        FlushSfxQueue();
        return;
    }
    g_eventCount = 0;
    if (g_flags2 & 0x100000) {
        AskRetry();
        return;
    }
    if ((g_flags2 & 0x280000) == 0x80000) {
        AskSaveProgress();
        return;
    }
    if (g_flags2 & 0x180000C) {
        if (g_flags2 & 0x800004) {
            UpdateSaveGameScreen();
        } else if (g_flags2 & 0x1000008) {
            UpdateLoadGameScreen();
        }
        g_flags2 &= ~0x1800000;
        return;
    }
    if (g_flags2 & 0x1800) {
        UpdatePictureChoice(2);
        g_flags2 &= ~0x1000;
        return;
    }
    if (g_flags & 0x10000000) {
        FadeOutMusic();
        FadeOutScreen(0);
        g_flags &= ~0x10000000;
        ResetSceneLoad();
        g_flags |= 0x10040;
    }
    if (g_flags & 0x400000) {
        UpdateFightTransition();
    } else if (g_flags & 0x800000) {
        UpdateFightIntro();
    }
    if (g_fadeState == 1) {
        BeginFrame();
        CopyShownFrame(0x1000);
        if (g_fadeColor == 0) {
            DrawRect(0, 0xF00140, g_fadeLevel | 0x30000, 0xFFFFFF);
        } else {
            DrawRect(0, 0xF00140, g_fadeLevel | 0x20000, g_fadeColor);
        }
        EndFrame();
        return;
    }
    if (g_flags & 0x40) {
        EndScene();
        g_flags &= 0xDDFFFFBD;
        ResetWorld();
        if (g_flags & 0x8000) {
            FadeOutScreen(0);
            func_8005DB14();
        }
    }
    if (g_flags2 & 0x200000) {
        UpdateIntroScreen();
        return;
    }
    if (g_flags2 & 0x60000) {
        UpdateBriefingScreen();
    } else if ((g_flags & 0x8000) && (s8)RunMenuFrame()) {
        return;
    }
    if ((g_flags & 0x8000000) && (s8)UpdateDemo()) {
        return;
    }
    if (g_flags & 0x10000) {
        ResetWorld();
        if ((s8)LoadScene(g_levelId) && !(g_flags & 0x400000)) {
            if (g_levelId >= 200) {
                g_flags = (g_flags | 2) & ~0x40000;
            } else if (g_levelId >= 100 && g_levelId < 200) {
                g_flags |= 0x2000000;
            }
            g_flags = (g_flags | 0x1020) & 0xFFFEDFFF;
            g_levelPackage->sceneStarted &= ~1;
            if (g_sideCount != 0 && !(g_flags & 0x40002)) {
                SetCameraWait(0);
                g_fadeFrames = FADE_STEPS;
                g_fadeColor = 0;
                g_fadeState = 2;
            }
            if (g_flags & 0x8000000) {
                PickRandomFighters();
            }
        }
    } else if ((g_flags & 0x1000000) && (s8)LoadNextFighter()) {
        SetCameraWait(0);
        g_flags = (g_flags & ~0x1000000) | 0x20;
    }
    if (g_flags & 0x20) {
        g_world = g_levelPackage;
        StartScene();
        g_drawPromptsCallback = func_8005BAC0;
        g_drawMenuCallback = DrawBackground;
        g_flags &= ~0x20;
    }
    STACK_TO_SCRATCHPAD();
    UpdateCamera();
    STACK_FROM_SCRATCHPAD();
    UpdateEmitters();
    UpdateLights();
    FlushSfxQueue();
    DrawScene();
    g_time++;
    if (!(g_flags & 0x49C1BEE0) && !(g_flags2 & 0x7C0000)) {
        if (g_flags & 2) {
            UpdateTurn();
        } else if (!(g_flags & 0x4000) && g_sideCount != 0) {
            UpdatePickupSpawns();
            if (g_unkBA >= -1) {
                g_unkBA--;
            }
        }
    }
}

void DrawLevelTitle(void)
{
    s32 x;

    FillScreen(0);
    if (g_titleFrames == 0) {
        g_titleSound = StartBankSfx(g_titleSounds, 2, -1, -1);
    }
    if (++g_titleFrames < 30) {
        x = g_titleFrames * 260 / 30 - 100;
    } else {
        x = 160;
    }
    func_8009D7E8();
    DrawString((x & 0xFFFF) | 0x780000, (s32)g_levelTitlePrefix, 1, (s32)g_fontSheets);
    if (g_titleFrames >= 31) {
        if (g_titleFrames < 60) {
            x = -((g_titleFrames - 30) * 260) / 30 + 420;
        } else {
            x = 160;
        }
        DrawString((x & 0xFFFF) | 0x840000, FindText(g_levelId), 1, (s32)g_fontSheets);
    }
}

void DrawGameFrame(void)
{
    s32 i;
    Camera *window;

    for (i = 0, window = g_cameras; i < 1; i++, window++) {
        g_drawCamera = window;
        if (g_fadeState == 3) {
            CopyShownFrame(g_fadeLevel);
        } else if (window->unkD0 != NULL) {
            window->unkD0(window);
        }
        if (g_flags & 0x10000) {
            if (!(g_flags & 0x40000)) {
                DrawLevelTitle();
            }
        } else {
            if (!(g_flags & 0x40000)) {
                g_titleFrames = 0;
                if (g_titleSound != -1) {
                    StopSfx(g_titleSounds, 2, g_titleSound);
                    g_titleSound = -1;
                }
            }
            if (window->unkCC != NULL) {
                window->unkCC(window);
            }
        }
        if (g_fadeState == 2) {
            if (g_fadeFrames != 0) {
                g_fadeFrames--;
                g_fadeLevel = (g_fadeFrames << 12) / FADE_STEPS;
                if (g_fadeColor == 0) {
                    DrawRect(0, 240 << 16 | 320, g_fadeLevel | 0x30000, 0xFFFFFF);
                } else {
                    DrawRect(0, 240 << 16 | 320, g_fadeLevel | 0x20000, g_fadeColor);
                }
            } else {
                g_fadeState = 0;
            }
        }
    }
}

void DrawBackground(void)
{
    s32 first;

    SetLightLevels(NULL, 0, -1, -1, NULL);
    first = GetFlatLitColor(&g_world->backgroundTop);
    DrawViewportGradient(first, GetFlatLitColor(&g_world->backgroundBottom));
}

void func_8005BAC0(void)
{
    UpdateFightFrame();
}
