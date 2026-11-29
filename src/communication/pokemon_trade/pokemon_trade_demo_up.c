// The ROM names this file pokemontrade_demo_up.c.
#include "types.h"
#include "communication/pokemon_trade/pokemon_trade_demo_common.h"
#include "communication/pokemon_trade/pokemon_trade_demo_up.h"
#include "communication/pokemon_trade/pokemon_trade_local.h"
#include "gfl/g3d/g3d_particle.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "nitro/hw.h"
#include "pml/pml_multi_cell_sprite.h"
#include "system/ui/ui_wipe.h"

// A guessed name: the scene of the trade demo whose steps the other two files copy

static void PokemonTradeDemoUp_FreeEffects(PokemonTradeWork *work);
static void PokemonTradeDemoUp_SetUpScene(PokemonTradeWork *work);
static void PokemonTradeDemoUp_StateRun(PokemonTradeWork *work);

void PokemonTradeDemoUp_Start(PokemonTradeWork *work) {
    PokemonTrade_DeleteAllResources(work);
    CellActorSystem_Delete();
    PokemonTrade2D_InitCellActorSystemMain(work);
    work->cellActorUnit = CellActorUnit_Create(3, 0, work->heapId);
    work->work3D = GFL_HeapAllocate(work->heapId, sizeof(PokemonTrade3DWork), TRUE, "pokemontrade_demo_up.c", 152);
    work->work3D->heapId = work->heapId;
    PokemonTrade2D_SetupSummaryBgs(work, FALSE);
    *(vu16 *)REG_DB_BLDCNT_ADDR = 0;
    *(vu16 *)REG_BLDCNT_ADDR = 0;
    PokemonTrade3D_AddUnitAndInit(work, 3);
    PokemonTrade3D_AddPokemonMultiCellSpritePlain(work, 1, FALSE, PokemonTrade_GetPkm(work, 1), TRUE);
    PokemonTrade3D_AddPokemonMultiCellSpritePlain(work, 2, FALSE, PokemonTrade_GetPkm(work, 0), TRUE);
    PokemonTrade3D_AddPokemonMultiCellSpritePlain(work, 3, TRUE, PokemonTrade_GetPkm(work, 1), TRUE);
    MultiCellSprite_Hide(work->multiCellSprite[1]);
    MultiCellSprite_Hide(work->multiCellSprite[2]);
    MultiCellSprite_Hide(work->multiCellSprite[3]);
    PokemonTrade3D_InitParticleSystems(work->work3D);
    PokemonTrade3D_SetupParticleSystemsLow(work->work3D);
    PokemonTrade3D_CreateIcaStreamsForMode(work->work3D, TRUE);
    PokemonTradeDemo_SetTimer(work, 0);
    PokemonTrade_SetState(work, PokemonTradeDemoUp_FreeEffects);
}

static void PokemonTradeDemoUp_FreeEffects(PokemonTradeWork *work) {
    PokemonTrade3D_SetupParticleSystemsHigh(work->work3D);
    PokemonTrade_SetState(work, PokemonTradeDemoUp_SetUpScene);
}

static void PokemonTradeDemoUp_SetUpScene(PokemonTradeWork *work) {
    PokemonTrade3D_RemoveCurrentUnit(work);
    PokemonTrade3D_AddUnitAndInit(work, 3);
    PokemonTrade_SetState(work, PokemonTradeDemoUp_StateRun);
}

static void PokemonTradeDemoUp_StateRun(PokemonTradeWork *work) {
    VecFx32 position1;
    VecFx32 pos2;
    VecFx32 position3;
    VecFx32 position4;
    VecFx32 position5;
    VecFx32 position6;
    VecFx32 position7;
    VecFx32 position8;

    PokemonTradeNegotiation_PlaySeByKeyA(work->timer);
    if (work->timer == PokemonTradeDemo_Frames(1)) {
        MultiCellSprite_StartFade(work->multiCellSprite[0], 8, 8, 0, 0xffff);
    }
    if (work->timer == PokemonTradeDemo_Frames(2)) {
        MultiCellSprite_StartFade(work->multiCellSprite[0], 16, 16, 0, 0xffff);
    }
    if (work->timer == PokemonTradeDemo_Frames(3)) {
        PokemonTradeDemo_LoadResources(work);
        PokemonTradeDemo_ShowActor(work);
    }
    if (work->timer == PokemonTradeDemo_Frames(4)) {
        PokemonTrade2D_ScheduleMainPlaneVisible(work, 0x11);
        PokemonTrade2D_ScheduleSubPlaneVisible(work, 0x18);
    }
    if (work->timer == PokemonTradeDemo_Frames(4)) {
        MultiCellSprite_Hide(work->multiCellSprite[0]);
    }
    if (work->timer == PokemonTradeDemo_Frames(854)) {
        Particle_CreateEmitterWithCallback(work->work3D->systems[0], 10, NULL, work);
    }
    if (work->timer == PokemonTradeDemo_Frames(101)) {
        Particle_CreateEmitterWithCallback(work->work3D->systems[1], 1, NULL, work);
    }
    if (work->timer == PokemonTradeDemo_Frames(154)) {
        Particle_CreateEmitterWithCallback(work->work3D->systems[2], 2, NULL, work);
    }
    if (work->timer == PokemonTradeDemo_Frames(854)) {
        Particle_CreateEmitterWithCallback(work->work3D->systems[8], 2, NULL, work);
    }
    if (work->timer == PokemonTradeDemo_Frames(14)) {
        Particle_CreateEmitterWithCallback(work->work3D->systems[3], 3, NULL, work);
    }
    if (work->timer == PokemonTradeDemo_Frames(1155)) {
        Particle_CreateEmitterWithCallback(work->work3D->systems[7], 3, NULL, work);
    }
    if (work->timer == PokemonTradeDemo_Frames(154)) {
        Particle_CreateEmitterWithCallback(work->work3D->systems[4], 4, PokemonTradeDemo_InitEmitter0, work);
    }
    if (work->timer == PokemonTradeDemo_Frames(338)) {
        Particle_CreateEmitterWithCallback(work->work3D->systems[5], 5, NULL, work);
    }
    if (work->timer == PokemonTradeDemo_Frames(700)) {
        Particle_CreateEmitterWithCallback(work->work3D->systems[6], 6, PokemonTradeDemo_InitEmitter1, work);
    }
    if (work->timer == PokemonTradeDemo_Frames(1151)) {
        PokemonTradeDemo_ShowActor(work);
    }
    if (work->timer == PokemonTradeDemo_Frames(266)) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0x7fff, PokemonTradeDemo_Frames(20), 1,
                    work->heapId);
    }
    if (work->timer == PokemonTradeDemo_Frames(301) - 2) {
        if (work->multiCellSpriteMoves[0] != NULL) {
            GFL_HeapFree(work->multiCellSpriteMoves[0]);
            work->multiCellSpriteMoves[0] = NULL;
        }
        if (work->multiCellSpriteMoves[1] != NULL) {
            GFL_HeapFree(work->multiCellSpriteMoves[1]);
            work->multiCellSpriteMoves[1] = NULL;
        }
        PokemonTrade3D_RemoveCurrentUnit(work);
        PokemonTrade_SetState(work, PokemonTradeDemo_Finish);
    }
    if (work->timer == PokemonTradeDemo_Frames(330)) {
        MultiCellSprite_Show(work->multiCellSprite[2]);
        position1.x = FX32_CONST(-50);
        position1.y = FX32_CONST(-150);
        position1.z = FX32_CONST(10);
        MultiCellSprite_SetPosition(work->multiCellSprite[2], &position1);
        position1.x = FX32_CONST(-50);
        position1.y = FX32_CONST(-55);
        position1.z = FX32_CONST(10);
        TradeMultiCellSpriteMove_Free(work->multiCellSpriteMoves[0]);
        work->multiCellSpriteMoves[0] = TradeMultiCellSpriteMove_Create(
            work->multiCellSprite[2], PokemonTradeDemo_Frames(15), &position1, work->heapId);
        MultiCellSprite_PauseAnimation(work->multiCellSprite[2]);
        MultiCellSprite_GetScale(work->multiCellSprite[2], &position1);
        position1.x *= 1.2;
        position1.y *= 1.2;
        MultiCellSprite_SetScale(work->multiCellSprite[2], &position1);
    }
    if (work->timer == PokemonTradeDemo_Frames(331)) {
        MultiCellSprite_Show(work->multiCellSprite[3]);
        pos2.x = FX32_CONST(60);
        pos2.y = FX32_CONST(80);
        pos2.z = FX32_CONST(-10);
        MultiCellSprite_SetPosition(work->multiCellSprite[3], &pos2);
        pos2.y = FX32_CONST(5);
        pos2.x = FX32_CONST(60);
        pos2.z = FX32_CONST(-10);
        TradeMultiCellSpriteMove_Free(work->multiCellSpriteMoves[1]);
        work->multiCellSpriteMoves[1] =
            TradeMultiCellSpriteMove_Create(work->multiCellSprite[3], PokemonTradeDemo_Frames(15), &pos2, work->heapId);
        MultiCellSprite_PauseAnimation(work->multiCellSprite[3]);
        MultiCellSprite_GetScale(work->multiCellSprite[3], &pos2);
        pos2.x *= 1.2;
        pos2.y *= 1.2;
        MultiCellSprite_SetScale(work->multiCellSprite[3], &pos2);
    }
    if (work->timer == PokemonTradeDemo_Frames(340)) {
        position3.x = FX32_CONST(-50);
        position3.y = FX32_CONST(-55);
        position3.z = FX32_CONST(10);
        TradeMultiCellSpriteMove_Start(work->multiCellSpriteMoves[0], PokemonTradeDemo_Frames(28), &position3);
        position3.x = FX32_CONST(60);
        position3.y = FX32_CONST(5);
        position3.z = FX32_CONST(-10);
        TradeMultiCellSpriteMove_Start(work->multiCellSpriteMoves[1], PokemonTradeDemo_Frames(28), &position3);
    }
    if (work->timer == PokemonTradeDemo_Frames(368)) {
        GFL_HeapFree(work->multiCellSpriteMoves[0]);
        work->multiCellSpriteMoves[0] = NULL;
        GFL_HeapFree(work->multiCellSpriteMoves[1]);
        work->multiCellSpriteMoves[1] = NULL;
        position4.x = FX32_CONST(-150);
        position4.y = FX32_CONST(-55);
        position4.z = 0;
        TradeMultiCellSpriteMove_Free(work->multiCellSpriteMoves[0]);
        work->multiCellSpriteMoves[0] = TradeMultiCellSpriteMove_Create(
            work->multiCellSprite[2], PokemonTradeDemo_Frames(46), &position4, work->heapId);
        position4.x = FX32_CONST(150);
        position4.y = FX32_CONST(5);
        position4.z = 0;
        TradeMultiCellSpriteMove_Free(work->multiCellSpriteMoves[1]);
        work->multiCellSpriteMoves[1] = TradeMultiCellSpriteMove_Create(
            work->multiCellSprite[3], PokemonTradeDemo_Frames(46), &position4, work->heapId);
        work->multiCellSpriteMoves[0]->bounce = 1;
        work->multiCellSpriteMoves[1]->bounce = 1;
    }
    if (work->timer == PokemonTradeDemo_Frames(434)) {
        GFL_HeapFree(work->multiCellSpriteMoves[0]);
        work->multiCellSpriteMoves[0] = NULL;
        MultiCellSprite_Show(work->multiCellSprite[0]);
        MultiCellSprite_StartFade(work->multiCellSprite[0], 0, 0, 0, 0x7fff);
        position5.x = FX32_CONST(-150);
        position5.y = FX32_CONST(5);
        position5.z = FX32_CONST(-10);
        MultiCellSprite_SetPosition(work->multiCellSprite[0], &position5);
        position5.x = FX32_CONST(60);
        position5.y = FX32_CONST(5);
        position5.z = FX32_CONST(-10);
        TradeMultiCellSpriteMove_Free(work->multiCellSpriteMoves[0]);
        work->multiCellSpriteMoves[0] = TradeMultiCellSpriteMove_Create(
            work->multiCellSprite[0], PokemonTradeDemo_Frames(103), &position5, work->heapId);
        MultiCellSprite_GetScale(work->multiCellSprite[0], &position5);
        position5.x *= 1.2;
        position5.y *= 1.2;
        MultiCellSprite_SetScale(work->multiCellSprite[0], &position5);
        GFL_HeapFree(work->multiCellSpriteMoves[1]);
        work->multiCellSpriteMoves[1] = NULL;
        MultiCellSprite_Show(work->multiCellSprite[1]);
        position6.x = FX32_CONST(150);
        position6.y = FX32_CONST(-55);
        position6.z = FX32_CONST(10);
        MultiCellSprite_SetPosition(work->multiCellSprite[1], &position6);
        position6.x = FX32_CONST(-45);
        position6.y = FX32_CONST(-55);
        position6.z = FX32_CONST(10);
        TradeMultiCellSpriteMove_Free(work->multiCellSpriteMoves[1]);
        work->multiCellSpriteMoves[1] = TradeMultiCellSpriteMove_Create(
            work->multiCellSprite[1], PokemonTradeDemo_Frames(103), &position6, work->heapId);
        MultiCellSprite_GetScale(work->multiCellSprite[1], &position6);
        position6.x *= 1.2;
        position6.y *= 1.2;
        MultiCellSprite_SetScale(work->multiCellSprite[1], &position6);
        work->multiCellSpriteMoves[0]->bounce = 1;
        work->multiCellSpriteMoves[1]->bounce = 1;
    }
    if (work->timer == PokemonTradeDemo_Frames(504)) {
        TradeMultiCellSpriteMove_Start(work->multiCellSpriteMoves[0], PokemonTradeDemo_Frames(128),
                                       &work->multiCellSpriteMoves[0]->end);
        TradeMultiCellSpriteMove_Start(work->multiCellSpriteMoves[1], PokemonTradeDemo_Frames(128),
                                       &work->multiCellSpriteMoves[1]->end);
    }
    if (work->timer == PokemonTradeDemo_Frames(637)) {
        GFL_HeapFree(work->multiCellSpriteMoves[0]);
        work->multiCellSpriteMoves[0] = NULL;
        GFL_HeapFree(work->multiCellSpriteMoves[1]);
        work->multiCellSpriteMoves[1] = NULL;
        position7.x = FX32_CONST(60);
        position7.z = FX32_CONST(-10);
        position7.y = FX32_CONST(100);
        TradeMultiCellSpriteMove_Free(work->multiCellSpriteMoves[0]);
        work->multiCellSpriteMoves[0] = TradeMultiCellSpriteMove_Create(
            work->multiCellSprite[0], PokemonTradeDemo_Frames(7), &position7, work->heapId);
        position7.x = FX32_CONST(-45);
        position7.y = FX32_CONST(-160);
        position7.z = FX32_CONST(10);
        TradeMultiCellSpriteMove_Free(work->multiCellSpriteMoves[1]);
        work->multiCellSpriteMoves[1] = TradeMultiCellSpriteMove_Create(
            work->multiCellSprite[1], PokemonTradeDemo_Frames(7), &position7, work->heapId);
    }
    PokemonTradeDemo_Frames(1163);
    if (work->timer == PokemonTradeDemo_Frames(1166)) {
        MultiCellSprite_Show(work->multiCellSprite[3]);
        position8.x = 0;
        position8.y = FX32_CONST(-23);
        position8.z = FX32_CONST(10);
        MultiCellSprite_SetPosition(work->multiCellSprite[3], &position8);
        MultiCellSprite_PauseAnimation(work->multiCellSprite[3]);
        MultiCellSprite_StartFade(work->multiCellSprite[3], 16, 16, 0, 0x7fff);
    }
    if (work->timer == PokemonTradeDemo_Frames(1167)) {
        MultiCellSprite_StartFade(work->multiCellSprite[3], 8, 8, 0, 0x7fff);
    }
    if (work->timer == PokemonTradeDemo_Frames(1168)) {
        MultiCellSprite_StartFade(work->multiCellSprite[3], 0, 0, 0, 0x7fff);
    }
    if (work->timer == PokemonTradeDemo_Frames(651)) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0x7fff, PokemonTradeDemo_Frames(10), 1,
                    work->heapId);
    }
    if (work->timer == PokemonTradeDemo_Frames(693)) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0x7fff, PokemonTradeDemo_Frames(25), 1,
                    work->heapId);
    }
    if (work->timer == PokemonTradeDemo_Frames(896)) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0x7fff, PokemonTradeDemo_Frames(30), 1,
                    work->heapId);
    }
    if (work->timer == PokemonTradeDemo_Frames(970)) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0x7fff, PokemonTradeDemo_Frames(30), 1,
                    work->heapId);
    }
    if (work->timer == PokemonTradeDemo_Frames(1217)) {
        GFL_HeapFree(work->multiCellSpriteMoves[0]);
        work->multiCellSpriteMoves[0] = NULL;
        GFL_HeapFree(work->multiCellSpriteMoves[1]);
        work->multiCellSpriteMoves[1] = NULL;
        PokemonTrade3D_RemoveCurrentUnit(work);
        PokemonTrade_SetState(work, PokemonTradeDemo_Finish);
    }
    TradeMultiCellSpriteMove_Update(work->multiCellSpriteMoves[0], work);
    TradeMultiCellSpriteMove_Update(work->multiCellSpriteMoves[1], work);
}
