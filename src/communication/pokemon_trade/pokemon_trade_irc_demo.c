// The ROM names this file pokemontrade_ircdemo.c.
#include "types.h"
#include "communication/pokemon_trade/pokemon_trade_irc_demo.h"
#include "gfl/g3d/g3d_particle.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "pml/pml_multi_cell_sprite.h"
#include "system/ui/ui_wipe.h"

// pokemontrade_ircdemo.c, as the ROM's string has it: the scene of the trade demo of a trade over the infrared port,
// whose sprites appear in front of the effects after the common file's steps

static void PokemonTradeIrcDemo_Run(PokemonTradeWork *wk);

void PokemonTradeIrcDemo_Init(PokemonTradeWork *wk) {
    PokemonTrade_DeleteAllResources(wk);
    CellActorSystem_Delete();
    PokemonTrade2D_InitCellActorSystemMain(wk);
    wk->cellActorUnit = CellActorUnit_Create(3, 0, wk->heapId);
    wk->work3D = GFL_HeapAllocate(wk->heapId, sizeof(PokemonTrade3DWork), TRUE, "pokemontrade_ircdemo.c", 101);
    wk->work3D->heapId = wk->heapId;
    PokemonTrade2D_SetupSummaryBgs(wk, TRUE);
    reg_G2S_DB_BLDCNT = 0;
    reg_G2_BLDCNT = 0;
    PokemonTrade3D_AddUnitAndInit(wk, 2);
    PokemonTrade3D_AddPokemonMultiCellSpritePlain(wk, 1, FALSE, PokemonTrade_GetPkm(wk, 1), TRUE);
    PokemonTrade3D_AddPokemonMultiCellSpritePlain(wk, 2, FALSE, PokemonTrade_GetPkm(wk, 0), TRUE);
    PokemonTrade3D_AddPokemonMultiCellSpritePlain(wk, 3, TRUE, PokemonTrade_GetPkm(wk, 1), TRUE);
    MultiCellSprite_GetScale(wk->multiCellSprite[3], &wk->work3D->ircSpriteSizes[1]);
    MultiCellSprite_Hide(wk->multiCellSprite[1]);
    MultiCellSprite_Hide(wk->multiCellSprite[2]);
    MultiCellSprite_Hide(wk->multiCellSprite[3]);
    PokemonTrade3D_InitTradeParticleSet(wk->work3D);
    PokemonTrade3D_CreateIcaStreamsEnding(wk->work3D);
    PokemonTradeIrcDemo_SetTimer(wk, 0);
    PokemonTrade_SetState(wk, PokemonTradeIrcDemo_Run);
}

// The scene, a step for each frame of the timeline
static void PokemonTradeIrcDemo_Run(PokemonTradeWork *wk) {
    VecFx32 position1;
    VecFx32 pos2;
    VecFx32 size;
    VecFx32 position3;

    if (wk->timer == PokemonTradeIrcDemo_Frames(1)) {
        MultiCellSprite_StartFade(wk->multiCellSprite[0], 8, 8, 0, 0xffff);
    }
    if (wk->timer == PokemonTradeIrcDemo_Frames(2)) {
        MultiCellSprite_StartFade(wk->multiCellSprite[0], 16, 16, 0, 0xffff);
    }
    if (wk->timer == PokemonTradeIrcDemo_Frames(3)) {
        PokemonTradeIrcDemo_LoadResources(wk);
        PokemonTradeIrcDemo_ShowActor(wk);
    }
    if (wk->timer == PokemonTradeIrcDemo_Frames(4)) {
        PokemonTrade2D_ScheduleMainPlaneVisible(wk, 0x11);
        PokemonTrade2D_ScheduleSubPlaneVisible(wk, 0x18);
    }
    if (wk->timer == PokemonTradeIrcDemo_Frames(4)) {
        MultiCellSprite_Hide(wk->multiCellSprite[0]);
    }
    if (wk->timer == PokemonTradeIrcDemo_Frames(-1)) {
        Particle_CreateEmitterWithCallback(wk->work3D->systems[0], 0, NULL, wk);
    }
    if (wk->timer == PokemonTradeIrcDemo_Frames(0x15e)) {
        Particle_CreateEmitterWithCallback(wk->work3D->systems[1], 0, NULL, wk);
    }
    if (wk->timer == PokemonTradeIrcDemo_Frames(0xc8)) {
        Particle_CreateEmitterWithCallback(wk->work3D->systems[2], 1, NULL, wk);
    }
    if (wk->timer == PokemonTradeIrcDemo_Frames(0x14)) {
        Particle_CreateEmitterWithCallback(wk->work3D->systems[3], 2, NULL, wk);
    }
    if (wk->timer == PokemonTradeIrcDemo_Frames(0x258)) {
        Particle_CreateEmitterWithCallback(wk->work3D->systems[4], 2, NULL, wk);
    }
    if (wk->timer == PokemonTradeIrcDemo_Frames(-1)) {
        Particle_CreateEmitterWithCallback(wk->work3D->systems[5], 3, NULL, wk);
    }
    if (wk->timer == PokemonTradeIrcDemo_Frames(0x256)) {
        PokemonTradeIrcDemo_ShowActor(wk);
    }
    if (wk->timer == PokemonTradeIrcDemo_Frames(0x82)) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0x7fff, PokemonTradeIrcDemo_Frames(20),
                    TRUE, wk->heapId);
    }
    if (wk->timer == PokemonTradeIrcDemo_Frames(0xb4)) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0x7fff, PokemonTradeIrcDemo_Frames(25), TRUE,
                    wk->heapId);
    }
    if (wk->timer == PokemonTradeIrcDemo_Frames(0xfa)) {
        MultiCellSprite_Show(wk->multiCellSprite[2]);
        position1.x = FX32_CONST(-50);
        position1.y = FX32_CONST(-500);
        position1.z = FX32_CONST(10);
        MultiCellSprite_SetPosition(wk->multiCellSprite[2], &position1);
        position1.y = FX32_CONST(300);
        position1.x = FX32_CONST(-50);
        position1.z = FX32_CONST(10);
        TradeMultiCellSpriteMove_Free(wk->multiCellSpriteMoves[0]);
        wk->multiCellSpriteMoves[0] = TradeMultiCellSpriteMove_Create(
            wk->multiCellSprite[2], PokemonTradeIrcDemo_Frames(150), &position1, wk->heapId);
        MultiCellSprite_GetScale(wk->multiCellSprite[2], &position1);
        position1.x *= 2;
        position1.y *= 2;
        MultiCellSprite_SetScale(wk->multiCellSprite[2], &position1);
    }
    if (wk->timer == PokemonTradeIrcDemo_Frames(0xfb)) {
        MultiCellSprite_Show(wk->multiCellSprite[3]);
        pos2.x = FX32_CONST(60);
        pos2.y = FX32_CONST(300);
        pos2.z = FX32_CONST(-10);
        MultiCellSprite_SetPosition(wk->multiCellSprite[3], &pos2);
        pos2.x = FX32_CONST(60);
        pos2.y = FX32_CONST(-370);
        pos2.z = FX32_CONST(-10);
        TradeMultiCellSpriteMove_Free(wk->multiCellSpriteMoves[1]);
        wk->multiCellSpriteMoves[1] =
            TradeMultiCellSpriteMove_Create(wk->multiCellSprite[3], PokemonTradeIrcDemo_Frames(150), &pos2, wk->heapId);
        MultiCellSprite_SetScale(wk->multiCellSprite[3], &wk->work3D->ircSpriteSizes[1]);
        MultiCellSprite_GetScale(wk->multiCellSprite[3], &pos2);
        wk->work3D->ircSpriteSizes[0].x = pos2.x;
        wk->work3D->ircSpriteSizes[0].y = pos2.y;
        wk->work3D->ircSpriteSizes[0].z = pos2.z;
        MultiCellSprite_GetScale(wk->multiCellSprite[3], &size);
    }
    PokemonTradeIrcDemo_Frames(0xfc);
    if (wk->timer == PokemonTradeIrcDemo_Frames(0x267)) {
        MULTI_CELL_SPRITE *shown;

        if (wk->recvPkmReturns == 0) {
            shown = wk->multiCellSprite[3];
        } else {
            PokemonTradeIrcDemo_ShowSprite(wk->multiCellSprite[3], wk);
            MultiCellSprite_Hide(wk->multiCellSprite[3]);
            shown = wk->multiCellSprite[1];
        }
        PokemonTradeIrcDemo_ShowSprite(shown, wk);
        PokemonTradeIrcDemo_StartMove(wk, 3);
    }
    if (wk->timer == PokemonTradeIrcDemo_Frames(0x268)) {
        MultiCellSprite_StartFade(wk->multiCellSprite[3], 8, 8, 0, 0x7fff);
        MultiCellSprite_StartFade(wk->multiCellSprite[1], 8, 8, 0, 0x7fff);
    }
    if (wk->timer == PokemonTradeIrcDemo_Frames(0x269)) {
        MultiCellSprite_StartFade(wk->multiCellSprite[3], 0, 0, 0, 0x7fff);
        MultiCellSprite_StartFade(wk->multiCellSprite[1], 0, 0, 0, 0x7fff);
    }
    if (PokemonTradeIrcDemo_Frames(0x267) < wk->timer && wk->recvPkmReturns != 0 &&
        wk->multiCellSpriteMoves[3] != NULL && wk->multiCellSpriteMoves[3]->frame == 9) {
        MultiCellSprite_GetPosition(wk->multiCellSprite[1], &position3);
        MultiCellSprite_SetPosition(wk->multiCellSprite[3], &position3);
        MultiCellSprite_Show(wk->multiCellSprite[3]);
        MultiCellSprite_Hide(wk->multiCellSprite[1]);
        wk->multiCellSpriteMoves[3]->multiCellSprite = wk->multiCellSprite[3];
    }
    if (wk->timer == PokemonTradeIrcDemo_Frames(0x279)) {
        MultiCellSprite_ResumeAnimation(wk->multiCellSprite[3]);
    }
    PokemonTradeNegotiation_PlaySeByKeyB(wk->timer);
    if (wk->timer == PokemonTradeIrcDemo_Frames(0x199)) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0x7fff, PokemonTradeIrcDemo_Frames(10),
                    TRUE, wk->heapId);
    }
    if (wk->timer == PokemonTradeIrcDemo_Frames(0x1a4)) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0x7fff, PokemonTradeIrcDemo_Frames(25), TRUE,
                    wk->heapId);
    }
    if (wk->timer == PokemonTradeIrcDemo_Frames(0x293)) {
        GFL_HeapFree(wk->multiCellSpriteMoves[0]);
        wk->multiCellSpriteMoves[0] = NULL;
        GFL_HeapFree(wk->multiCellSpriteMoves[1]);
        wk->multiCellSpriteMoves[1] = NULL;
        PokemonTrade3D_RemoveCurrentUnit(wk);
        PokemonTrade_SetState(wk, PokemonTradeIrcDemo_Finish);
    }
    TradeMultiCellSpriteMove_Update(wk->multiCellSpriteMoves[0], wk);
    TradeMultiCellSpriteMove_Update(wk->multiCellSpriteMoves[1], wk);
    TradeMultiCellSpriteMove_Update(wk->multiCellSpriteMoves[2], wk);
    TradeMultiCellSpriteMove_Update(wk->multiCellSpriteMoves[3], wk);
}
