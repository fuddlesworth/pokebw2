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

static void PokemonTradeDemoUp_FreeEffects(PokemonTradeWork *wk);
static void PokemonTradeDemoUp_SetUpScene(PokemonTradeWork *wk);
static void PokemonTradeDemoUp_StateRun(PokemonTradeWork *wk);

void PokemonTradeDemoUp_Start(PokemonTradeWork *wk) {
    PokemonTrade_DeleteAllResources(wk);
    ClActSys_Delete();
    PokemonTrade2D_InitCellActorSystemMain(wk);
    wk->clactUnit = ClActUnit_Create(3, 0, wk->heapId);
    wk->work3D = GFL_HeapAllocate(wk->heapId, sizeof(PokemonTrade3DWork), TRUE, "pokemontrade_demo_up.c", 152);
    wk->work3D->heapId = wk->heapId;
    PokemonTrade2D_SetupSummaryBgs(wk, FALSE);
    *(vu16 *)REG_DB_BLDCNT_ADDR = 0;
    *(vu16 *)REG_BLDCNT_ADDR = 0;
    PokemonTrade3D_AddUnitAndInit(wk, 3);
    PokemonTrade3D_AddPokemonMultiCellSpritePlain(wk, 1, FALSE, PokemonTrade_GetPkm(wk, 1), TRUE);
    PokemonTrade3D_AddPokemonMultiCellSpritePlain(wk, 2, FALSE, PokemonTrade_GetPkm(wk, 0), TRUE);
    PokemonTrade3D_AddPokemonMultiCellSpritePlain(wk, 3, TRUE, PokemonTrade_GetPkm(wk, 1), TRUE);
    MCSS_Hide(wk->mcss[1]);
    MCSS_Hide(wk->mcss[2]);
    MCSS_Hide(wk->mcss[3]);
    PokemonTrade3D_InitParticleSystems(wk->work3D);
    PokemonTrade3D_SetupParticleSystemsLow(wk->work3D);
    PokemonTrade3D_CreateIcaStreamsForMode(wk->work3D, TRUE);
    PokemonTradeDemo_SetTimer(wk, 0);
    PokemonTrade_SetState(wk, PokemonTradeDemoUp_FreeEffects);
}

static void PokemonTradeDemoUp_FreeEffects(PokemonTradeWork *wk) {
    PokemonTrade3D_SetupParticleSystemsHigh(wk->work3D);
    PokemonTrade_SetState(wk, PokemonTradeDemoUp_SetUpScene);
}

static void PokemonTradeDemoUp_SetUpScene(PokemonTradeWork *wk) {
    PokemonTrade3D_RemoveCurrentUnit(wk);
    PokemonTrade3D_AddUnitAndInit(wk, 3);
    PokemonTrade_SetState(wk, PokemonTradeDemoUp_StateRun);
}

static void PokemonTradeDemoUp_StateRun(PokemonTradeWork *wk) {
    VecFx32 pos1;
    VecFx32 pos2;
    VecFx32 pos3;
    VecFx32 position4;
    VecFx32 position5;
    VecFx32 position6;
    VecFx32 position7;
    VecFx32 position8;

    PokemonTradeNegotiation_PlaySeByKeyA(wk->timer);
    if (wk->timer == PokemonTradeDemo_Frames(1)) {
        MCSS_StartFade(wk->mcss[0], 8, 8, 0, 0xffff);
    }
    if (wk->timer == PokemonTradeDemo_Frames(2)) {
        MCSS_StartFade(wk->mcss[0], 16, 16, 0, 0xffff);
    }
    if (wk->timer == PokemonTradeDemo_Frames(3)) {
        PokemonTradeDemo_LoadResources(wk);
        PokemonTradeDemo_ShowActor(wk);
    }
    if (wk->timer == PokemonTradeDemo_Frames(4)) {
        PokemonTrade2D_ScheduleMainPlaneVisible(wk, 0x11);
        PokemonTrade2D_ScheduleSubPlaneVisible(wk, 0x18);
    }
    if (wk->timer == PokemonTradeDemo_Frames(4)) {
        MCSS_Hide(wk->mcss[0]);
    }
    if (wk->timer == PokemonTradeDemo_Frames(854)) {
        Particle_CreateEmitterWithCallback(wk->work3D->systems[0], 10, NULL, wk);
    }
    if (wk->timer == PokemonTradeDemo_Frames(101)) {
        Particle_CreateEmitterWithCallback(wk->work3D->systems[1], 1, NULL, wk);
    }
    if (wk->timer == PokemonTradeDemo_Frames(154)) {
        Particle_CreateEmitterWithCallback(wk->work3D->systems[2], 2, NULL, wk);
    }
    if (wk->timer == PokemonTradeDemo_Frames(854)) {
        Particle_CreateEmitterWithCallback(wk->work3D->systems[8], 2, NULL, wk);
    }
    if (wk->timer == PokemonTradeDemo_Frames(14)) {
        Particle_CreateEmitterWithCallback(wk->work3D->systems[3], 3, NULL, wk);
    }
    if (wk->timer == PokemonTradeDemo_Frames(1155)) {
        Particle_CreateEmitterWithCallback(wk->work3D->systems[7], 3, NULL, wk);
    }
    if (wk->timer == PokemonTradeDemo_Frames(154)) {
        Particle_CreateEmitterWithCallback(wk->work3D->systems[4], 4, PokemonTradeDemo_InitEmitter0, wk);
    }
    if (wk->timer == PokemonTradeDemo_Frames(338)) {
        Particle_CreateEmitterWithCallback(wk->work3D->systems[5], 5, NULL, wk);
    }
    if (wk->timer == PokemonTradeDemo_Frames(700)) {
        Particle_CreateEmitterWithCallback(wk->work3D->systems[6], 6, PokemonTradeDemo_InitEmitter1, wk);
    }
    if (wk->timer == PokemonTradeDemo_Frames(1151)) {
        PokemonTradeDemo_ShowActor(wk);
    }
    if (wk->timer == PokemonTradeDemo_Frames(266)) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0x7fff, PokemonTradeDemo_Frames(20), 1,
                    wk->heapId);
    }
    if (wk->timer == PokemonTradeDemo_Frames(301) - 2) {
        if (wk->multiCellSpriteMoves[0] != NULL) {
            GFL_HeapFree(wk->multiCellSpriteMoves[0]);
            wk->multiCellSpriteMoves[0] = NULL;
        }
        if (wk->multiCellSpriteMoves[1] != NULL) {
            GFL_HeapFree(wk->multiCellSpriteMoves[1]);
            wk->multiCellSpriteMoves[1] = NULL;
        }
        PokemonTrade3D_RemoveCurrentUnit(wk);
        PokemonTrade_SetState(wk, PokemonTradeDemo_Finish);
    }
    if (wk->timer == PokemonTradeDemo_Frames(330)) {
        MCSS_Show(wk->mcss[2]);
        pos1.x = FX32_CONST(-50);
        pos1.y = FX32_CONST(-150);
        pos1.z = FX32_CONST(10);
        MCSS_SetPosition(wk->mcss[2], &pos1);
        pos1.x = FX32_CONST(-50);
        pos1.y = FX32_CONST(-55);
        pos1.z = FX32_CONST(10);
        TradeMultiCellSpriteMove_Free(wk->multiCellSpriteMoves[0]);
        wk->multiCellSpriteMoves[0] =
            TradeMultiCellSpriteMove_Create(wk->mcss[2], PokemonTradeDemo_Frames(15), &pos1, wk->heapId);
        MCSS_PauseAnimation(wk->mcss[2]);
        MCSS_GetScale(wk->mcss[2], &pos1);
        pos1.x *= 1.2;
        pos1.y *= 1.2;
        MCSS_SetScale(wk->mcss[2], &pos1);
    }
    if (wk->timer == PokemonTradeDemo_Frames(331)) {
        MCSS_Show(wk->mcss[3]);
        pos2.x = FX32_CONST(60);
        pos2.y = FX32_CONST(80);
        pos2.z = FX32_CONST(-10);
        MCSS_SetPosition(wk->mcss[3], &pos2);
        pos2.y = FX32_CONST(5);
        pos2.x = FX32_CONST(60);
        pos2.z = FX32_CONST(-10);
        TradeMultiCellSpriteMove_Free(wk->multiCellSpriteMoves[1]);
        wk->multiCellSpriteMoves[1] =
            TradeMultiCellSpriteMove_Create(wk->mcss[3], PokemonTradeDemo_Frames(15), &pos2, wk->heapId);
        MCSS_PauseAnimation(wk->mcss[3]);
        MCSS_GetScale(wk->mcss[3], &pos2);
        pos2.x *= 1.2;
        pos2.y *= 1.2;
        MCSS_SetScale(wk->mcss[3], &pos2);
    }
    if (wk->timer == PokemonTradeDemo_Frames(340)) {
        pos3.x = FX32_CONST(-50);
        pos3.y = FX32_CONST(-55);
        pos3.z = FX32_CONST(10);
        TradeMultiCellSpriteMove_Start(wk->multiCellSpriteMoves[0], PokemonTradeDemo_Frames(28), &pos3);
        pos3.x = FX32_CONST(60);
        pos3.y = FX32_CONST(5);
        pos3.z = FX32_CONST(-10);
        TradeMultiCellSpriteMove_Start(wk->multiCellSpriteMoves[1], PokemonTradeDemo_Frames(28), &pos3);
    }
    if (wk->timer == PokemonTradeDemo_Frames(368)) {
        GFL_HeapFree(wk->multiCellSpriteMoves[0]);
        wk->multiCellSpriteMoves[0] = NULL;
        GFL_HeapFree(wk->multiCellSpriteMoves[1]);
        wk->multiCellSpriteMoves[1] = NULL;
        position4.x = FX32_CONST(-150);
        position4.y = FX32_CONST(-55);
        position4.z = 0;
        TradeMultiCellSpriteMove_Free(wk->multiCellSpriteMoves[0]);
        wk->multiCellSpriteMoves[0] =
            TradeMultiCellSpriteMove_Create(wk->mcss[2], PokemonTradeDemo_Frames(46), &position4, wk->heapId);
        position4.x = FX32_CONST(150);
        position4.y = FX32_CONST(5);
        position4.z = 0;
        TradeMultiCellSpriteMove_Free(wk->multiCellSpriteMoves[1]);
        wk->multiCellSpriteMoves[1] =
            TradeMultiCellSpriteMove_Create(wk->mcss[3], PokemonTradeDemo_Frames(46), &position4, wk->heapId);
        wk->multiCellSpriteMoves[0]->bounce = 1;
        wk->multiCellSpriteMoves[1]->bounce = 1;
    }
    if (wk->timer == PokemonTradeDemo_Frames(434)) {
        GFL_HeapFree(wk->multiCellSpriteMoves[0]);
        wk->multiCellSpriteMoves[0] = NULL;
        MCSS_Show(wk->mcss[0]);
        MCSS_StartFade(wk->mcss[0], 0, 0, 0, 0x7fff);
        position5.x = FX32_CONST(-150);
        position5.y = FX32_CONST(5);
        position5.z = FX32_CONST(-10);
        MCSS_SetPosition(wk->mcss[0], &position5);
        position5.x = FX32_CONST(60);
        position5.y = FX32_CONST(5);
        position5.z = FX32_CONST(-10);
        TradeMultiCellSpriteMove_Free(wk->multiCellSpriteMoves[0]);
        wk->multiCellSpriteMoves[0] =
            TradeMultiCellSpriteMove_Create(wk->mcss[0], PokemonTradeDemo_Frames(103), &position5, wk->heapId);
        MCSS_GetScale(wk->mcss[0], &position5);
        position5.x *= 1.2;
        position5.y *= 1.2;
        MCSS_SetScale(wk->mcss[0], &position5);
        GFL_HeapFree(wk->multiCellSpriteMoves[1]);
        wk->multiCellSpriteMoves[1] = NULL;
        MCSS_Show(wk->mcss[1]);
        position6.x = FX32_CONST(150);
        position6.y = FX32_CONST(-55);
        position6.z = FX32_CONST(10);
        MCSS_SetPosition(wk->mcss[1], &position6);
        position6.x = FX32_CONST(-45);
        position6.y = FX32_CONST(-55);
        position6.z = FX32_CONST(10);
        TradeMultiCellSpriteMove_Free(wk->multiCellSpriteMoves[1]);
        wk->multiCellSpriteMoves[1] =
            TradeMultiCellSpriteMove_Create(wk->mcss[1], PokemonTradeDemo_Frames(103), &position6, wk->heapId);
        MCSS_GetScale(wk->mcss[1], &position6);
        position6.x *= 1.2;
        position6.y *= 1.2;
        MCSS_SetScale(wk->mcss[1], &position6);
        wk->multiCellSpriteMoves[0]->bounce = 1;
        wk->multiCellSpriteMoves[1]->bounce = 1;
    }
    if (wk->timer == PokemonTradeDemo_Frames(504)) {
        TradeMultiCellSpriteMove_Start(wk->multiCellSpriteMoves[0], PokemonTradeDemo_Frames(128),
                                       &wk->multiCellSpriteMoves[0]->end);
        TradeMultiCellSpriteMove_Start(wk->multiCellSpriteMoves[1], PokemonTradeDemo_Frames(128),
                                       &wk->multiCellSpriteMoves[1]->end);
    }
    if (wk->timer == PokemonTradeDemo_Frames(637)) {
        GFL_HeapFree(wk->multiCellSpriteMoves[0]);
        wk->multiCellSpriteMoves[0] = NULL;
        GFL_HeapFree(wk->multiCellSpriteMoves[1]);
        wk->multiCellSpriteMoves[1] = NULL;
        position7.x = FX32_CONST(60);
        position7.z = FX32_CONST(-10);
        position7.y = FX32_CONST(100);
        TradeMultiCellSpriteMove_Free(wk->multiCellSpriteMoves[0]);
        wk->multiCellSpriteMoves[0] =
            TradeMultiCellSpriteMove_Create(wk->mcss[0], PokemonTradeDemo_Frames(7), &position7, wk->heapId);
        position7.x = FX32_CONST(-45);
        position7.y = FX32_CONST(-160);
        position7.z = FX32_CONST(10);
        TradeMultiCellSpriteMove_Free(wk->multiCellSpriteMoves[1]);
        wk->multiCellSpriteMoves[1] =
            TradeMultiCellSpriteMove_Create(wk->mcss[1], PokemonTradeDemo_Frames(7), &position7, wk->heapId);
    }
    PokemonTradeDemo_Frames(1163);
    if (wk->timer == PokemonTradeDemo_Frames(1166)) {
        MCSS_Show(wk->mcss[3]);
        position8.x = 0;
        position8.y = FX32_CONST(-23);
        position8.z = FX32_CONST(10);
        MCSS_SetPosition(wk->mcss[3], &position8);
        MCSS_PauseAnimation(wk->mcss[3]);
        MCSS_StartFade(wk->mcss[3], 16, 16, 0, 0x7fff);
    }
    if (wk->timer == PokemonTradeDemo_Frames(1167)) {
        MCSS_StartFade(wk->mcss[3], 8, 8, 0, 0x7fff);
    }
    if (wk->timer == PokemonTradeDemo_Frames(1168)) {
        MCSS_StartFade(wk->mcss[3], 0, 0, 0, 0x7fff);
    }
    if (wk->timer == PokemonTradeDemo_Frames(651)) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0x7fff, PokemonTradeDemo_Frames(10), 1,
                    wk->heapId);
    }
    if (wk->timer == PokemonTradeDemo_Frames(693)) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0x7fff, PokemonTradeDemo_Frames(25), 1,
                    wk->heapId);
    }
    if (wk->timer == PokemonTradeDemo_Frames(896)) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0x7fff, PokemonTradeDemo_Frames(30), 1,
                    wk->heapId);
    }
    if (wk->timer == PokemonTradeDemo_Frames(970)) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0x7fff, PokemonTradeDemo_Frames(30), 1,
                    wk->heapId);
    }
    if (wk->timer == PokemonTradeDemo_Frames(1217)) {
        GFL_HeapFree(wk->multiCellSpriteMoves[0]);
        wk->multiCellSpriteMoves[0] = NULL;
        GFL_HeapFree(wk->multiCellSpriteMoves[1]);
        wk->multiCellSpriteMoves[1] = NULL;
        PokemonTrade3D_RemoveCurrentUnit(wk);
        PokemonTrade_SetState(wk, PokemonTradeDemo_Finish);
    }
    TradeMultiCellSpriteMove_Update(wk->multiCellSpriteMoves[0], wk);
    TradeMultiCellSpriteMove_Update(wk->multiCellSpriteMoves[1], wk);
}
