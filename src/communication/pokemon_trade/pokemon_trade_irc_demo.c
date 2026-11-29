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

static void PokemonTradeIrcDemo_Run(PokemonTradeWork *work);

void PokemonTradeIrcDemo_Init(PokemonTradeWork *work) {
    PokemonTrade_DeleteAllResources(work);
    CellActorSystem_Delete();
    PokemonTrade2D_InitCellActorSystemMain(work);
    work->cellActorUnit = CellActorUnit_Create(3, 0, work->heapId);
    work->work3D = GFL_HeapAllocate(work->heapId, sizeof(PokemonTrade3DWork), TRUE, "pokemontrade_ircdemo.c", 101);
    work->work3D->heapId = work->heapId;
    PokemonTrade2D_SetupSummaryBgs(work, TRUE);
    reg_G2S_DB_BLDCNT = 0;
    reg_G2_BLDCNT = 0;
    PokemonTrade3D_AddUnitAndInit(work, 2);
    PokemonTrade3D_AddPokemonMultiCellSpritePlain(work, 1, FALSE, PokemonTrade_GetPkm(work, 1), TRUE);
    PokemonTrade3D_AddPokemonMultiCellSpritePlain(work, 2, FALSE, PokemonTrade_GetPkm(work, 0), TRUE);
    PokemonTrade3D_AddPokemonMultiCellSpritePlain(work, 3, TRUE, PokemonTrade_GetPkm(work, 1), TRUE);
    MultiCellSprite_GetScale(work->multiCellSprite[3], &work->work3D->ircSpriteSizes[1]);
    MultiCellSprite_Hide(work->multiCellSprite[1]);
    MultiCellSprite_Hide(work->multiCellSprite[2]);
    MultiCellSprite_Hide(work->multiCellSprite[3]);
    PokemonTrade3D_InitTradeParticleSet(work->work3D);
    PokemonTrade3D_CreateIcaStreamsEnding(work->work3D);
    PokemonTradeIrcDemo_SetTimer(work, 0);
    PokemonTrade_SetState(work, PokemonTradeIrcDemo_Run);
}

// The scene, a step for each frame of the timeline
static void PokemonTradeIrcDemo_Run(PokemonTradeWork *work) {
    VecFx32 position1;
    VecFx32 pos2;
    VecFx32 size;
    VecFx32 position3;

    if (work->timer == PokemonTradeIrcDemo_Frames(1)) {
        MultiCellSprite_StartFade(work->multiCellSprite[0], 8, 8, 0, 0xffff);
    }
    if (work->timer == PokemonTradeIrcDemo_Frames(2)) {
        MultiCellSprite_StartFade(work->multiCellSprite[0], 16, 16, 0, 0xffff);
    }
    if (work->timer == PokemonTradeIrcDemo_Frames(3)) {
        PokemonTradeIrcDemo_LoadResources(work);
        PokemonTradeIrcDemo_ShowActor(work);
    }
    if (work->timer == PokemonTradeIrcDemo_Frames(4)) {
        PokemonTrade2D_ScheduleMainPlaneVisible(work, 0x11);
        PokemonTrade2D_ScheduleSubPlaneVisible(work, 0x18);
    }
    if (work->timer == PokemonTradeIrcDemo_Frames(4)) {
        MultiCellSprite_Hide(work->multiCellSprite[0]);
    }
    if (work->timer == PokemonTradeIrcDemo_Frames(-1)) {
        Particle_CreateEmitterWithCallback(work->work3D->systems[0], 0, NULL, work);
    }
    if (work->timer == PokemonTradeIrcDemo_Frames(0x15e)) {
        Particle_CreateEmitterWithCallback(work->work3D->systems[1], 0, NULL, work);
    }
    if (work->timer == PokemonTradeIrcDemo_Frames(0xc8)) {
        Particle_CreateEmitterWithCallback(work->work3D->systems[2], 1, NULL, work);
    }
    if (work->timer == PokemonTradeIrcDemo_Frames(0x14)) {
        Particle_CreateEmitterWithCallback(work->work3D->systems[3], 2, NULL, work);
    }
    if (work->timer == PokemonTradeIrcDemo_Frames(0x258)) {
        Particle_CreateEmitterWithCallback(work->work3D->systems[4], 2, NULL, work);
    }
    if (work->timer == PokemonTradeIrcDemo_Frames(-1)) {
        Particle_CreateEmitterWithCallback(work->work3D->systems[5], 3, NULL, work);
    }
    if (work->timer == PokemonTradeIrcDemo_Frames(0x256)) {
        PokemonTradeIrcDemo_ShowActor(work);
    }
    if (work->timer == PokemonTradeIrcDemo_Frames(0x82)) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0x7fff, PokemonTradeIrcDemo_Frames(20),
                    TRUE, work->heapId);
    }
    if (work->timer == PokemonTradeIrcDemo_Frames(0xb4)) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0x7fff, PokemonTradeIrcDemo_Frames(25), TRUE,
                    work->heapId);
    }
    if (work->timer == PokemonTradeIrcDemo_Frames(0xfa)) {
        MultiCellSprite_Show(work->multiCellSprite[2]);
        position1.x = FX32_CONST(-50);
        position1.y = FX32_CONST(-500);
        position1.z = FX32_CONST(10);
        MultiCellSprite_SetPosition(work->multiCellSprite[2], &position1);
        position1.y = FX32_CONST(300);
        position1.x = FX32_CONST(-50);
        position1.z = FX32_CONST(10);
        TradeMultiCellSpriteMove_Free(work->multiCellSpriteMoves[0]);
        work->multiCellSpriteMoves[0] = TradeMultiCellSpriteMove_Create(
            work->multiCellSprite[2], PokemonTradeIrcDemo_Frames(150), &position1, work->heapId);
        MultiCellSprite_GetScale(work->multiCellSprite[2], &position1);
        position1.x *= 2;
        position1.y *= 2;
        MultiCellSprite_SetScale(work->multiCellSprite[2], &position1);
    }
    if (work->timer == PokemonTradeIrcDemo_Frames(0xfb)) {
        MultiCellSprite_Show(work->multiCellSprite[3]);
        pos2.x = FX32_CONST(60);
        pos2.y = FX32_CONST(300);
        pos2.z = FX32_CONST(-10);
        MultiCellSprite_SetPosition(work->multiCellSprite[3], &pos2);
        pos2.x = FX32_CONST(60);
        pos2.y = FX32_CONST(-370);
        pos2.z = FX32_CONST(-10);
        TradeMultiCellSpriteMove_Free(work->multiCellSpriteMoves[1]);
        work->multiCellSpriteMoves[1] = TradeMultiCellSpriteMove_Create(
            work->multiCellSprite[3], PokemonTradeIrcDemo_Frames(150), &pos2, work->heapId);
        MultiCellSprite_SetScale(work->multiCellSprite[3], &work->work3D->ircSpriteSizes[1]);
        MultiCellSprite_GetScale(work->multiCellSprite[3], &pos2);
        work->work3D->ircSpriteSizes[0].x = pos2.x;
        work->work3D->ircSpriteSizes[0].y = pos2.y;
        work->work3D->ircSpriteSizes[0].z = pos2.z;
        MultiCellSprite_GetScale(work->multiCellSprite[3], &size);
    }
    PokemonTradeIrcDemo_Frames(0xfc);
    if (work->timer == PokemonTradeIrcDemo_Frames(0x267)) {
        MULTI_CELL_SPRITE *shown;

        if (work->recvPkmReturns == 0) {
            shown = work->multiCellSprite[3];
        } else {
            PokemonTradeIrcDemo_ShowSprite(work->multiCellSprite[3], work);
            MultiCellSprite_Hide(work->multiCellSprite[3]);
            shown = work->multiCellSprite[1];
        }
        PokemonTradeIrcDemo_ShowSprite(shown, work);
        PokemonTradeIrcDemo_StartMove(work, 3);
    }
    if (work->timer == PokemonTradeIrcDemo_Frames(0x268)) {
        MultiCellSprite_StartFade(work->multiCellSprite[3], 8, 8, 0, 0x7fff);
        MultiCellSprite_StartFade(work->multiCellSprite[1], 8, 8, 0, 0x7fff);
    }
    if (work->timer == PokemonTradeIrcDemo_Frames(0x269)) {
        MultiCellSprite_StartFade(work->multiCellSprite[3], 0, 0, 0, 0x7fff);
        MultiCellSprite_StartFade(work->multiCellSprite[1], 0, 0, 0, 0x7fff);
    }
    if (PokemonTradeIrcDemo_Frames(0x267) < work->timer && work->recvPkmReturns != 0 &&
        work->multiCellSpriteMoves[3] != NULL && work->multiCellSpriteMoves[3]->frame == 9) {
        MultiCellSprite_GetPosition(work->multiCellSprite[1], &position3);
        MultiCellSprite_SetPosition(work->multiCellSprite[3], &position3);
        MultiCellSprite_Show(work->multiCellSprite[3]);
        MultiCellSprite_Hide(work->multiCellSprite[1]);
        work->multiCellSpriteMoves[3]->multiCellSprite = work->multiCellSprite[3];
    }
    if (work->timer == PokemonTradeIrcDemo_Frames(0x279)) {
        MultiCellSprite_ResumeAnimation(work->multiCellSprite[3]);
    }
    PokemonTradeNegotiation_PlaySeByKeyB(work->timer);
    if (work->timer == PokemonTradeIrcDemo_Frames(0x199)) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0x7fff, PokemonTradeIrcDemo_Frames(10),
                    TRUE, work->heapId);
    }
    if (work->timer == PokemonTradeIrcDemo_Frames(0x1a4)) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0x7fff, PokemonTradeIrcDemo_Frames(25), TRUE,
                    work->heapId);
    }
    if (work->timer == PokemonTradeIrcDemo_Frames(0x293)) {
        GFL_HeapFree(work->multiCellSpriteMoves[0]);
        work->multiCellSpriteMoves[0] = NULL;
        GFL_HeapFree(work->multiCellSpriteMoves[1]);
        work->multiCellSpriteMoves[1] = NULL;
        PokemonTrade3D_RemoveCurrentUnit(work);
        PokemonTrade_SetState(work, PokemonTradeIrcDemo_Finish);
    }
    TradeMultiCellSpriteMove_Update(work->multiCellSpriteMoves[0], work);
    TradeMultiCellSpriteMove_Update(work->multiCellSpriteMoves[1], work);
    TradeMultiCellSpriteMove_Update(work->multiCellSpriteMoves[2], work);
    TradeMultiCellSpriteMove_Update(work->multiCellSpriteMoves[3], work);
}
