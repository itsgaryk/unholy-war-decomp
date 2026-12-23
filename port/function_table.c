/*
 * The places in the game's data that hold the address of a function. The data comes from the disc, so
 * those are addresses of the original's code, and are replaced with the port's functions.
 */
#include "port.h"

/* Only the addresses matter here, not what the functions take. */
void BarrierPower();
void BlastPower();
void DestructPower();
void DrainPower();
void HandleBarrierMakerEvent();
void HandleBlasterEvent();
void HandleBurrowerEvent();
void HandleCarrierEvent();
void HandleChargerEvent();
void HandleDasherEvent();
void HandleDiverEvent();
void HandleHopperEvent();
void HandleLeaperEvent();
void HandleMaddenerEvent();
void HandleOverloaderEvent();
void HandleShrinkerEvent();
void HandleSwallowerEvent();
void HandleSwapperEvent();
void HandleTransporterEvent();
void HealPower();
void MadnessPower();
void OverloadPower();
void PushPower();
void SpawnPower();
void TeleportPower();
void TransportDropPower();
void TransportPickPower();

static const struct {
    u32 place;
    void (*function)();
} g_functionPlaces[] = {
    {0x800C9170, HandleMaddenerEvent},
    {0x800C9174, HandleBurrowerEvent},
    {0x800C9178, HandleLeaperEvent},
    {0x800C917C, HandleBlasterEvent},
    {0x800C9180, HandleOverloaderEvent},
    {0x800C9184, HandleBarrierMakerEvent},
    {0x800C9188, HandleHopperEvent},
    {0x800C918C, HandleShrinkerEvent},
    {0x800C9190, HandleSwallowerEvent},
    {0x800C9194, HandleDiverEvent},
    {0x800C9198, HandleChargerEvent},
    {0x800C919C, HandleCarrierEvent},
    {0x800C91A0, HandleTransporterEvent},
    {0x800C91A4, HandleSwapperEvent},
    {0x800C91A8, HandleDasherEvent},
    {0x800C91AC, HandleSwallowerEvent},
    {0x800C96F4, MadnessPower},
    {0x800C970C, TeleportPower},
    {0x800C9724, DestructPower},
    {0x800C973C, BlastPower},
    {0x800C9754, OverloadPower},
    {0x800C976C, BarrierPower},
    {0x800C9784, HealPower},
    {0x800C979C, DrainPower},
    {0x800C97B4, SpawnPower},
    {0x800C97CC, BlastPower},
    {0x800C97E4, PushPower},
    {0x800C97FC, BarrierPower},
    {0x800C9814, TransportPickPower},
    {0x800C981C, TransportDropPower},
    {0x800C982C, HealPower},
};

void Memory_ReplaceFunctions(void)
{
    u32 i;

    for (i = 0; i < sizeof(g_functionPlaces) / sizeof(g_functionPlaces[0]); i++) {
        *(void (**)())g_functionPlaces[i].place = g_functionPlaces[i].function;
    }
}
