// The ROM names this file pokemontrade_demo_middle.c.
#include "types.h"
#include "communication/pokemon_trade/pokemon_trade_local.h"
#include "constants/arc.h"
#include "constants/pokemon.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/g3d/g3d_particle.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_handle.h"
#include "gfl/text/text_message_data.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "pml/pml_multi_cell_sprite.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_pokemon_personal.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_wipe.h"
#include "system/ui/ui_word_set.h"
#include "text/system/pokemon_trade.h"

// pokemontrade_demo_middle.c, a guessed name: one of the trade demo's three scenes, a copy of the template that
// pokemontrade_demo_common.c and pokemontrade_demo_up.c share

static const VecFx32 sPositionFirst = { 0, FX32_CONST(-23), FX32_CONST(10) };
static const VecFx32 sPositionSecond = { 0, FX32_CONST(-23), FX32_CONST(-10) };

static void PokemonTradeDemoMiddle_UpdateFade(TradeFade *fade);
static void PokemonTradeDemoMiddle_InitSide(PokemonTradeWork *wk, u8 *ownedByPlayer, u8 *noBounce, PlayerInfo *player,
                                            BOOL partner);
static void PokemonTradeDemoMiddle_CreateSprite(PokemonTradeWork *wk);
static void PokemonTradeDemoMiddle_LoadSprite(PokemonTradeWork *wk);
static void PokemonTradeDemoMiddle_FreeSprite(PokemonTradeWork *wk);
static int PokemonTradeDemoMiddle_Frame(int frame);
static void PokemonTradeDemoMiddle_SetTimer(PokemonTradeWork *wk, int timer);
static void PokemonTradeDemoMiddle_StartBgmTimer(PokemonTradeWork *wk);
static void PokemonTradeDemoMiddle_StateWaitDemo(PokemonTradeWork *wk);
static void PokemonTradeDemoMiddle_StateWaitSync(PokemonTradeWork *wk);
static void PokemonTradeDemoMiddle_StateSetUpMoves(PokemonTradeWork *wk);
static void PokemonTradeDemoMiddle_StateMoves(PokemonTradeWork *wk);
static void PokemonTradeDemoMiddle_ShowMessage(PokemonTradeWork *wk);
static void PokemonTradeDemoMiddle_StateMessage(PokemonTradeWork *wk);
static void PokemonTradeDemoMiddle_End(PokemonTradeWork *wk);
static void PokemonTradeDemoMiddle_FreeMove(PokemonTradeWork *wk, int index);
static void PokemonTradeDemoMiddle_StartMove(PokemonTradeWork *wk, int index);
static void PokemonTradeDemoMiddle_ShowSprite(PokemonTradeWork *wk, int index);
static void PokemonTradeDemoMiddle_FollowPath0(SPLEmitter *emitter, u32 type);
static void PokemonTradeDemoMiddle_AttachPath0(SPLEmitter *emitter);
static void PokemonTradeDemoMiddle_FollowPath1(SPLEmitter *emitter, u32 type);
static void PokemonTradeDemoMiddle_AttachPath1(SPLEmitter *emitter);
static void PokemonTradeDemoMiddle_Init(PokemonTradeWork *wk);
static void PokemonTradeDemoMiddle_Wait1(PokemonTradeWork *wk);
static void PokemonTradeDemoMiddle_Wait2(PokemonTradeWork *wk);
static void PokemonTradeDemoMiddle_Run(PokemonTradeWork *wk);

// The hops of a Pokémon's sprite, as offsets from its place: one hop of 18 frames, a second copy of it, or two of 40.
// The common file has the same
static VecFx32 sTradeDemoMiddleHopPath[18] = {
    { 0, 0, 0 },      { 0, 0x3e1d, 0 }, { 0, 0x7800, 0 }, { 0, 0xa9b4, 0 }, { 0, 0xcfd8, 0 }, { 0, 0xe7d2, 0 },
    { 0, 0xf000, 0 }, { 0, 0xe7d2, 0 }, { 0, 0xcfd8, 0 }, { 0, 0xa9b4, 0 }, { 0, 0x7800, 0 }, { 0, 0x3e1d, 0 },
    { 0, 0, 0 },      { 0, 0, 0 },      { 0, 0, 0 },      { 0, 0, 0 },      { 0, 0, 0 },      { 0, 0, 0 },
};

static VecFx32 sTradeDemoMiddleMoveHopPath[18] = {
    { 0, 0, 0 },      { 0, 0, 0 },      { 0, 0, 0 },      { 0, 0, 0 },      { 0, 0x3e1d, 0 }, { 0, 0x7800, 0 },
    { 0, 0xa9b4, 0 }, { 0, 0xcfd8, 0 }, { 0, 0xe7d2, 0 }, { 0, 0xf000, 0 }, { 0, 0xe7d2, 0 }, { 0, 0xcfd8, 0 },
    { 0, 0xa9b4, 0 }, { 0, 0x7800, 0 }, { 0, 0x3e1d, 0 }, { 0, 0, 0 },      { 0, 0, 0 },      { 0, 0, 0 },
};

static VecFx32 sTradeDemoMiddleLongHopPath[40] = {
    { 0, 0, 0 },      { 0, 0x2969, 0 }, { 0, 0x5000, 0 }, { 0, 0x7123, 0 }, { 0, 0x8a90, 0 }, { 0, 0x9a8c, 0 },
    { 0, 0xa000, 0 }, { 0, 0x9a8c, 0 }, { 0, 0x8a90, 0 }, { 0, 0x7123, 0 }, { 0, 0x5000, 0 }, { 0, 0x2969, 0 },
    { 0, 0, 0 },      { 0, 0, 0 },      { 0, 0x2969, 0 }, { 0, 0x5000, 0 }, { 0, 0x7123, 0 }, { 0, 0x8a90, 0 },
    { 0, 0x9a8c, 0 }, { 0, 0xa000, 0 }, { 0, 0x9a8c, 0 }, { 0, 0x8a90, 0 }, { 0, 0x7123, 0 }, { 0, 0x5000, 0 },
    { 0, 0x2969, 0 }, { 0, 0, 0 },      { 0, 0, 0 },      { 0, 0x2969, 0 }, { 0, 0x5000, 0 }, { 0, 0x7123, 0 },
    { 0, 0x8a90, 0 }, { 0, 0x9a8c, 0 }, { 0, 0xa000, 0 }, { 0, 0x9a8c, 0 }, { 0, 0x8a90, 0 }, { 0, 0x7123, 0 },
    { 0, 0x5000, 0 }, { 0, 0x2969, 0 }, { 0, 0, 0 },      { 0, 0, 0 },
};

// The path that the sprites follow when they don't hop, which nothing fills
static VecFx32 sTradeDemoMiddleScenePath[20];

static void PokemonTradeDemoMiddle_UpdateFade(TradeFade *fade) {
    if (fade != NULL && fade->frames >= fade->frame) {
        fx32 step;
        int brightness;

        fade->frame++;
        step = ((fade->end - fade->start) << FX32_SHIFT) / fade->frames;
        brightness = step * fade->frame / FX32_ONE;
        G2x_SetBlendBrightness_(REG_BLDCNT_ADDR, 0x1e, brightness);
        G2x_SetBlendBrightness_(REG_DB_BLDCNT_ADDR, 0x1f, brightness);
    }
}

// Works out, for a side of the trade, whether its Pokémon was caught by the player and whether its sprite doesn't hop
static void PokemonTradeDemoMiddle_InitSide(PokemonTradeWork *wk, u8 *ownedByPlayer, u8 *noBounce, PlayerInfo *player,
                                            BOOL partner) {
    PartyPkm *pkm;
    int side;
    u32 egg;
    u32 species;
    u32 form;
    u32 noBounceParam;
    PersonalData *personal;

    if (partner) {
        if (PokemonTrade_IsNegotiationType(wk)) {
            side = 1;
        } else {
            side = 0;
        }
    } else {
        if (PokemonTrade_IsNegotiationType(wk)) {
            side = 0;
        } else {
            side = 1;
        }
    }
    pkm = PokemonTrade_GetPkm(wk, side);
    PokemonParty_GetParam(pkm, PKM_PARAM_ID, NULL);
    species = PokemonParty_GetParam(pkm, PKM_PARAM_LEGAL_SPECIES, NULL);
    form = PokemonParty_GetParam(pkm, PKM_PARAM_FORM, NULL);
    egg = PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL);
    if (egg == 0) {
        personal = PML_PersonalLoad(species, form, wk->heapId);
        noBounceParam = PML_PersonalGetParam(personal, PERSONAL_NO_BOUNCE);
        PML_PersonalFree(personal);
    }
    if (egg != 0) {
        *noBounce = TRUE;
    } else if (noBounceParam != 0) {
        *noBounce = TRUE;
    } else {
        *noBounce = FALSE;
    }
    if (!IsTrainerOT(pkm, player)) {
        *ownedByPlayer = FALSE;
    } else {
        *ownedByPlayer = TRUE;
    }
}

// Creates the effects' sprite, or restarts it
static void PokemonTradeDemoMiddle_CreateSprite(PokemonTradeWork *wk) {
    if (wk->work3D->actor == NULL) {
        CellActorSetup setup;

        setup.x = 128;
        setup.y = 99;
        setup.sequence = 0;
        setup.priority = 0;
        setup.bgPriority = 0;
        wk->work3D->actor = CellActor_Create(wk->cellActorUnit, wk->objResource[TRADE_OBJRES_CHAR_DEMO],
                                             wk->objResource[TRADE_OBJRES_PLTT_DEMO],
                                             wk->objResource[TRADE_OBJRES_CELL_DEMO], &setup, 0, wk->heapId);
        CellActor_SetAutoAnim(wk->work3D->actor, TRUE);
        CellActor_SetVisible(wk->work3D->actor, TRUE);
    } else {
        CellActor_RestartAnim(wk->work3D->actor);
    }
}

// Loads the sprite's resources
static void PokemonTradeDemoMiddle_LoadSprite(PokemonTradeWork *wk) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEMONTRADE_DEMO, wk->heapId);

    wk->objResource[TRADE_OBJRES_CHAR_DEMO] = CellActorSystem_LoadChars(arc, 2, FALSE, 0, wk->heapId);
    wk->objResource[TRADE_OBJRES_PLTT_DEMO] = CellActorSystem_LoadPlttRange(arc, 3, 0, 0xe0, 0, 1, wk->heapId);
    wk->objResource[TRADE_OBJRES_CELL_DEMO] = CellActorSystem_LoadCellAnims(arc, 1, 0, wk->heapId);
    GFL_ArcToolFree(arc);
    wk->work3D->actor = NULL;
}

static void PokemonTradeDemoMiddle_FreeSprite(PokemonTradeWork *wk) {
    if (wk->work3D->actor != NULL) {
        CellActor_Delete(wk->work3D->actor);
    }
    if (wk->objResource[TRADE_OBJRES_CHAR_DEMO] != 0) {
        CellActorSystem_FreeChars(wk->objResource[TRADE_OBJRES_CHAR_DEMO]);
        CellActorSystem_FreePltt(wk->objResource[TRADE_OBJRES_PLTT_DEMO]);
        CellActorSystem_FreeCellAnims(wk->objResource[TRADE_OBJRES_CELL_DEMO]);
    }
    wk->objResource[TRADE_OBJRES_CHAR_DEMO] = 0;
    wk->objResource[TRADE_OBJRES_PLTT_DEMO] = 0;
    wk->objResource[TRADE_OBJRES_CELL_DEMO] = 0;
    wk->work3D->actor = NULL;
}

// Does nothing and returns its argument. The frame that a step happens at goes through it
static int PokemonTradeDemoMiddle_Frame(int frame) {
    return frame;
}

static void PokemonTradeDemoMiddle_SetTimer(PokemonTradeWork *wk, int timer) {
    wk->timer = timer;
}

static void PokemonTradeDemoMiddle_StartBgmTimer(PokemonTradeWork *wk) {
    wk->bgmTimer = 1;
}

static void PokemonTradeDemoMiddle_StateWaitDemo(PokemonTradeWork *wk) {
    PokemonTrade3D_FadeTexturePalette(wk);
    if (wk->demoAnimDone == 1) {
        PokemonTradeDemoMiddle_InitSide(wk, &wk->sentPkmReturns, &wk->sentPkmNoBounce, wk->partnerInfo, TRUE);
        PokemonTradeDemoMiddle_InitSide(wk, &wk->recvPkmReturns, wk->recvPkmNoBounce, wk->myInfo, FALSE);
        PokemonTrade3D_RemoveCurrentUnit(wk);
        if (PokemonTrade_IsNetwork(wk)) {
            NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x11, 8);
            PokemonTrade_SetState(wk, PokemonTradeDemoMiddle_StateWaitSync);
        } else {
            PokemonTrade_SetState(wk, PokemonTradeDemoMiddle_StateSetUpMoves);
        }
    }
}

static void PokemonTradeDemoMiddle_StateWaitSync(PokemonTradeWork *wk) {
    if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0x11, 8)) {
        PokemonTrade_SetState(wk, PokemonTradeDemoMiddle_StateSetUpMoves);
    }
}

static void PokemonTradeDemoMiddle_StateSetUpMoves(PokemonTradeWork *wk) {
    VecFx32 first;
    VecFx32 second;

    PokemonTradeDemoMiddle_SetTimer(wk, 0);
    wk->fade = GFL_HeapAllocate(wk->heapId, sizeof(TradeFade), TRUE, "pokemontrade_demo_common.c", 246);
    wk->fade->frames = PokemonTradeDemoMiddle_Frame(14);
    wk->fade->frame = 0;
    wk->fade->start = 0;
    wk->fade->end = -16;
    first = sPositionFirst;
    TradeMultiCellSpriteMove_Free(wk->multiCellSpriteMoves[0]);
    wk->multiCellSpriteMoves[0] =
        TradeMultiCellSpriteMove_Create(wk->multiCellSprite[0], PokemonTradeDemoMiddle_Frame(42), &first, wk->heapId);
    second = sPositionSecond;
    TradeMultiCellSpriteMove_Free(wk->multiCellSpriteMoves[1]);
    wk->multiCellSpriteMoves[1] =
        TradeMultiCellSpriteMove_Create(wk->multiCellSprite[1], PokemonTradeDemoMiddle_Frame(84), &second, wk->heapId);
    MultiCellSprite_SetAnimationEndCallback(wk->multiCellSprite[0], (u32)wk,
                                            (MultiCellSpriteAnimationCallback)TradeMultiCellSpriteMove_StopAnimation,
                                            TRUE);
    MultiCellSprite_StartFade(wk->multiCellSprite[1], 0, 16, (s8)(PokemonTradeDemoMiddle_Frame(14) / 16), 0);
    PokemonTradeSave_CloseMessageWindow(wk);
    GFL_BGSystemResetStdPalette(1, 0);
    GFL_BGSystemResetStdPalette(5, 0);
    PokemonTradeDemoMiddle_SetTimer(wk, 0);
    PokemonTrade_SetState(wk, PokemonTradeDemoMiddle_StateMoves);
}

static void PokemonTradeDemoMiddle_StateMoves(PokemonTradeWork *wk) {
    PokemonTradeDemoMiddle_UpdateFade(wk->fade);
    TradeMultiCellSpriteMove_Update(wk->multiCellSpriteMoves[0], wk);
    TradeMultiCellSpriteMove_Update(wk->multiCellSpriteMoves[1], wk);
    if (wk->timer > PokemonTradeDemoMiddle_Frame(42)) {
        PartyPkm *pkm;

        PokemonTrade2D_ScheduleMainPlaneVisible(wk, 0x11);
        PokemonTrade2D_ScheduleSubPlaneVisible(wk, 0);
        PokemonTrade2D_DeleteAllOfferIconActors(wk);
        PokemonTrade2D_DeleteAllBoxIcons(wk);
        PokemonTradeSave_DeleteOfferListWindows(wk);
        PokemonTradeDemoMiddle_SetTimer(wk, 0);
        pkm = PokemonTrade_GetPkm(wk, PokemonTrade_IsNegotiationType(wk));
        PokemonParty_GetParam(pkm, PKM_PARAM_ID, NULL);
        if (PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL) == 0) {
            u32 species = PokemonParty_GetParam(pkm, PKM_PARAM_LEGAL_SPECIES, NULL);
            u32 form = PokemonParty_GetParam(pkm, PKM_PARAM_FORM, NULL);
            PokemonVoiceChatterInfo info;

            PokemonVoice_CreateChatterInfo(&info);
            PokemonVoice_Play(species, form, 64, 0, 0, 0, 0, &info);
        }
        if (wk->multiCellSpriteMoves[0] != NULL) {
            GFL_HeapFree(wk->multiCellSpriteMoves[0]);
            wk->multiCellSpriteMoves[0] = NULL;
        }
        if (wk->sentPkmReturns == 0) {
            VecFx32 pos;

            MultiCellSprite_GetPosition(wk->multiCellSprite[0], &pos);
            TradeMultiCellSpriteMove_Free(wk->multiCellSpriteMoves[0]);
            if (wk->sentPkmNoBounce != 0) {
                wk->multiCellSpriteMoves[0] = TradeMultiCellSpriteMove_CreateWithPath(
                    wk->multiCellSprite[0], 20, &pos, sTradeDemoMiddleScenePath, wk->heapId);
            } else {
                wk->multiCellSpriteMoves[0] = TradeMultiCellSpriteMove_CreateWithPath(
                    wk->multiCellSprite[0], 18, &pos, sTradeDemoMiddleHopPath, wk->heapId);
            }
            PokemonTrade3D_AddPokemonMultiCellSpritePlain(
                wk, 2, FALSE, PokemonTrade_GetPkm(wk, PokemonTrade_IsNegotiationType(wk)), TRUE);
            MultiCellSprite_PauseAnimation(wk->multiCellSprite[2]);
            MultiCellSprite_Hide(wk->multiCellSprite[2]);
        } else {
            VecFx32 pos;

            MultiCellSprite_GetPosition(wk->multiCellSprite[0], &pos);
            TradeMultiCellSpriteMove_Free(wk->multiCellSpriteMoves[0]);
            if (wk->sentPkmNoBounce != 0) {
                wk->multiCellSpriteMoves[0] = TradeMultiCellSpriteMove_CreateWithPath(
                    wk->multiCellSprite[0], 20, &pos, sTradeDemoMiddleScenePath, wk->heapId);
            } else {
                wk->multiCellSpriteMoves[0] = TradeMultiCellSpriteMove_CreateWithPath(
                    wk->multiCellSprite[0], 40, &pos, sTradeDemoMiddleLongHopPath, wk->heapId);
            }
        }
        PokemonTrade_SetState(wk, PokemonTradeDemoMiddle_StateMessage);
    }
}

static void PokemonTradeDemoMiddle_ShowMessage(PokemonTradeWork *wk) {
    GFL_NetSetIconScreen(FALSE, wk->heapId);
    if (wk->type == TRADE_TYPE_GTS_DEPOSIT) {
        GFL_MessageDataLoadStringBuffer(wk->msgData, PokemonTrade_Text_WillOffered, wk->stringBufferTemplate);
    } else if (wk->type == TRADE_TYPE_GTS_TRADE) {
        GFL_MessageDataLoadStringBuffer(wk->msgData, PokemonTrade_Text_WillSent, wk->stringBufferTemplate);
    } else if (wk->sentPkmReturns != 0) {
        GFL_MessageDataLoadStringBuffer(wk->msgData, PokemonTrade_Text_ReturningGoodBye, wk->stringBufferTemplate);
    } else {
        GFL_MessageDataLoadStringBuffer(wk->msgData, PokemonTrade_Text_SendingGoodBye, wk->stringBufferTemplate);
    }
    loadPokemonNicknameToStringBuffer(wk->wordSet, 0, PokemonTrade_GetPkm(wk, PokemonTrade_IsNegotiationType(wk)));
    copyVarForText(wk->wordSet, 1, wk->partnerInfo);
    GFL_WordSetFormatStringBuffer(wk->wordSet, wk->stringBuffer, wk->stringBufferTemplate);
    GFL_BGSystemFillScriptArea(4, 0, 0, 0, 32, 24, 0x11);
    PokemonTradeSave_OpenMessageWindowAtPosition(wk, TRUE, FALSE);
    PokemonTrade2D_ScheduleSubPlaneVisible(wk, 0x14);
    *(vu16 *)REG_DB_BLDCNT_ADDR = 0;
}

static void PokemonTradeDemoMiddle_StateMessage(PokemonTradeWork *wk) {
    if (wk->timer == 10) {
        PokemonTradeDemoMiddle_ShowMessage(wk);
    }
    if (wk->sentPkmReturns == 0 && wk->timer == 6) {
        VecFx32 pos;

        MultiCellSprite_GetPosition(wk->multiCellSprite[0], &pos);
        MultiCellSprite_SetPosition(wk->multiCellSprite[2], &pos);
        MultiCellSprite_Show(wk->multiCellSprite[2]);
        MultiCellSprite_Hide(wk->multiCellSprite[0]);
        MultiCellSprite_ResumeAnimation(wk->multiCellSprite[2]);
        wk->multiCellSpriteMoves[0]->multiCellSprite = wk->multiCellSprite[2];
    }
    if (wk->timer > 200 && PokemonTradeSave_IsMessagePrintDone(wk)) {
        PokemonTradeSave_CloseMessageWindowClear(wk);
        if (wk->sentPkmReturns == 0) {
            PokemonTrade3D_DeleteMultiCellSpriteSlot(wk, 0);
            wk->multiCellSprite[0] = wk->multiCellSprite[2];
            wk->multiCellSprite[2] = NULL;
        }
        if (wk->multiCellSpriteMoves[0] != NULL) {
            GFL_HeapFree(wk->multiCellSpriteMoves[0]);
            wk->multiCellSpriteMoves[0] = NULL;
        }
        PokemonTrade_SetState(wk, PokemonTradeDemoMiddle_Init);
    }
    TradeMultiCellSpriteMove_Update(wk->multiCellSpriteMoves[0], wk);
}

// Frees the effects and goes on to the save
static void PokemonTradeDemoMiddle_End(PokemonTradeWork *wk) {
    PokemonTradeDemoMiddle_FreeSprite(wk);
    PokemonTrade3D_ExitParticleManager(wk->work3D, 6);
    PokemonTrade3D_FreeParticleResources(wk->work3D);
    GFL_HeapFree(wk->work3D);
    wk->work3D = NULL;
    PokemonTrade_SetState(wk, PokemonTradeSave_ResetCellActorAndBeginEvent);
}

static void PokemonTradeDemoMiddle_FreeMove(PokemonTradeWork *wk, int index) {
    // BUG: frees the first move whatever the index, so the second call of the scene does nothing
#ifdef BUGFIX
    if (wk->multiCellSpriteMoves[index] != NULL) {
        GFL_HeapFree(wk->multiCellSpriteMoves[index]);
        wk->multiCellSpriteMoves[index] = NULL;
    }
#else
    if (wk->multiCellSpriteMoves[0] != NULL) {
        GFL_HeapFree(wk->multiCellSpriteMoves[0]);
        wk->multiCellSpriteMoves[0] = NULL;
    }
#endif
}

// Plays the voice of the other machine's Pokémon and makes a sprite hop or bounce where it is
static void PokemonTradeDemoMiddle_StartMove(PokemonTradeWork *wk, int index) {
    PartyPkm *pkm;
    VecFx32 pos;

    pkm = PokemonTrade_GetPkm(wk, 1 - PokemonTrade_IsNegotiationType(wk));
    PokemonParty_GetParam(pkm, PKM_PARAM_ID, NULL);
    if (PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL) == 0) {
        u32 species = PokemonParty_GetParam(pkm, PKM_PARAM_LEGAL_SPECIES, NULL);
        u32 form = PokemonParty_GetParam(pkm, PKM_PARAM_FORM, NULL);
        PokemonVoice_Play(species, form, 0x40, 0, 0, 0, 0, NULL);
    }
    if (wk->recvPkmReturns == 0) {
        MultiCellSprite_GetPosition(wk->multiCellSprite[index], &pos);
        TradeMultiCellSpriteMove_Free(wk->multiCellSpriteMoves[3]);
        if (wk->recvPkmNoBounce[0] != 0) {
            wk->multiCellSpriteMoves[3] = TradeMultiCellSpriteMove_CreateWithPath(
                wk->multiCellSprite[index], 20, &pos, sTradeDemoMiddleScenePath, wk->heapId);
        } else {
            wk->multiCellSpriteMoves[3] = TradeMultiCellSpriteMove_CreateWithPath(
                wk->multiCellSprite[index], 40, &pos, sTradeDemoMiddleLongHopPath, wk->heapId);
        }
    } else {
        u32 pair[4] = { 2, 3, 0, 1 };
        MULTI_CELL_SPRITE *target = wk->multiCellSprite[pair[index]];

        MultiCellSprite_GetPosition(wk->multiCellSprite[index], &pos);
        TradeMultiCellSpriteMove_Free(wk->multiCellSpriteMoves[3]);
        if (wk->recvPkmNoBounce[0] != 0) {
            wk->multiCellSpriteMoves[3] =
                TradeMultiCellSpriteMove_CreateWithPath(target, 20, &pos, sTradeDemoMiddleScenePath, wk->heapId);
        } else {
            wk->multiCellSpriteMoves[3] =
                TradeMultiCellSpriteMove_CreateWithPath(target, 18, &pos, sTradeDemoMiddleMoveHopPath, wk->heapId);
        }
    }
}

// Shows a sprite still, at the start of the scene, and scales it by its size
static void PokemonTradeDemoMiddle_ShowSprite(PokemonTradeWork *wk, int index) {
    VecFx32 pos;

    MultiCellSprite_Show(wk->multiCellSprite[index]);
    pos.x = 0;
    pos.y = FX32_CONST(-23);
    pos.z = FX32_CONST(10);
    MultiCellSprite_SetPosition(wk->multiCellSprite[index], &pos);
    MultiCellSprite_PauseAnimation(wk->multiCellSprite[index]);
    MultiCellSprite_GetScale(wk->multiCellSprite[index], &pos);
    if (pos.x < 0) {
        pos.x = -FX32_ONE * 16;
    } else {
        pos.x = FX32_ONE * 16;
    }
    pos.y = FX32_ONE * 16;
    pos.z = FX32_ONE;
    MultiCellSprite_SetScale(wk->multiCellSprite[index], &pos);
}

// The emitter follows the first path of the 3D effects
static void PokemonTradeDemoMiddle_FollowPath0(SPLEmitter *emitter, u32 type) {
    if (type != 0 && emitter != NULL) {
        PokemonTradeWork *wk = ParticleEmitter_GetUserData(emitter);

        if (wk->work3D->emitterPaths[0] != NULL) {
            VecFx32 pos = { 0, 0, 0 };

            GFL_G3DCurveGetNowTranslation(wk->work3D->emitterPaths[0], &pos);
            ParticleEmitter_SetPosition(emitter, &pos);
        }
    }
}

static void PokemonTradeDemoMiddle_AttachPath0(SPLEmitter *emitter) {
    ParticleEmitter_SetUserData(emitter, Particle_GetCallbackParam());
    ParticleEmitter_SetUpdateCallback(emitter, PokemonTradeDemoMiddle_FollowPath0);
}

// The emitter follows the second path
static void PokemonTradeDemoMiddle_FollowPath1(SPLEmitter *emitter, u32 type) {
    if (type != 0 && emitter != NULL) {
        PokemonTradeWork *wk = ParticleEmitter_GetUserData(emitter);

        if (wk->work3D->emitterPaths[1] != NULL) {
            VecFx32 pos = { 0, 0, 0 };

            GFL_G3DCurveGetNowTranslation(wk->work3D->emitterPaths[1], &pos);
            ParticleEmitter_SetPosition(emitter, &pos);
        }
    }
}

static void PokemonTradeDemoMiddle_AttachPath1(SPLEmitter *emitter) {
    ParticleEmitter_SetUserData(emitter, Particle_GetCallbackParam());
    ParticleEmitter_SetUpdateCallback(emitter, PokemonTradeDemoMiddle_FollowPath1);
}

void PokemonTradeDemoMiddle_Start(PokemonTradeWork *wk) {
    MULTI_CELL_SPRITE *tmp;

    PokemonTradeDemoMiddle_StartBgmTimer(wk);
    wk->demoAnimDone = TRUE;
    MultiCellSprite_SetAnimation(wk->multiCellSprite[0], 0);
    wk->unk858 = TRUE;
    MultiCellSprite_SetAnimation(wk->multiCellSprite[1], 0);
    if (PokemonTrade_IsNegotiationType(wk)) {
        tmp = wk->multiCellSprite[0];
        wk->multiCellSprite[0] = wk->multiCellSprite[1];
        wk->multiCellSprite[1] = tmp;
    }
    PokemonTradeDemoMiddle_SetTimer(wk, 0);
    PokemonTrade_SetState(wk, PokemonTradeDemoMiddle_StateWaitDemo);
}

static void PokemonTradeDemoMiddle_Init(PokemonTradeWork *wk) {
    PokemonTrade_DeleteAllResources(wk);
    CellActorSystem_Delete();
    PokemonTrade2D_InitCellActorSystemMain(wk);
    wk->cellActorUnit = CellActorUnit_Create(3, 0, wk->heapId);
    wk->work3D = GFL_HeapAllocate(wk->heapId, sizeof(PokemonTrade3DWork), TRUE, "pokemontrade_demo_middle.c", 157);
    wk->work3D->heapId = wk->heapId;
    PokemonTrade2D_SetupSummaryBgs(wk, FALSE);
    reg_G2S_DB_BLDCNT = 0;
    reg_G2_BLDCNT = 0;
    if (PokemonTrade_IsNegotiationType(wk)) {
        PokemonTrade3D_AddPokemonMultiCellSprite(wk, 1, FALSE, PokemonTrade_GetPkm(wk, 1), FALSE);
        PokemonTrade3D_AddPokemonMultiCellSprite(wk, 2, FALSE, PokemonTrade_GetPkm(wk, 0), FALSE);
        PokemonTrade3D_AddPokemonMultiCellSprite(wk, 3, TRUE, PokemonTrade_GetPkm(wk, 1), FALSE);
    } else {
        PokemonTrade3D_AddPokemonMultiCellSpritePlain(wk, 1, FALSE, PokemonTrade_GetPkm(wk, 1), FALSE);
        PokemonTrade3D_AddPokemonMultiCellSpritePlain(wk, 2, FALSE, PokemonTrade_GetPkm(wk, 0), FALSE);
        PokemonTrade3D_AddPokemonMultiCellSpritePlain(wk, 3, TRUE, PokemonTrade_GetPkm(wk, 1), FALSE);
    }
    MultiCellSprite_GetScale(wk->multiCellSprite[0], &wk->work3D->spriteSizes[0]);
    MultiCellSprite_GetScale(wk->multiCellSprite[1], &wk->work3D->spriteSizes[1]);
    MultiCellSprite_GetScale(wk->multiCellSprite[2], &wk->work3D->spriteSizes[2]);
    MultiCellSprite_GetScale(wk->multiCellSprite[3], &wk->work3D->spriteSizes[3]);
    MultiCellSprite_Hide(wk->multiCellSprite[1]);
    MultiCellSprite_Hide(wk->multiCellSprite[2]);
    MultiCellSprite_Hide(wk->multiCellSprite[3]);
    PokemonTrade3D_InitParticleSystems(wk->work3D);
    PokemonTrade3D_SetupParticleSystemsLow(wk->work3D);
    PokemonTrade3D_CreateIcaStreamsForMode(wk->work3D, 0);
    PokemonTradeDemoMiddle_SetTimer(wk, 0);
    PokemonTrade_SetState(wk, PokemonTradeDemoMiddle_Wait1);
}

static void PokemonTradeDemoMiddle_Wait1(PokemonTradeWork *wk) {
    PokemonTrade3D_SetupParticleSystemsHigh(wk->work3D);
    PokemonTrade_SetState(wk, PokemonTradeDemoMiddle_Wait2);
}

static void PokemonTradeDemoMiddle_Wait2(PokemonTradeWork *wk) {
    PokemonTrade3D_AddUnitAndInit(wk, 3);
    PokemonTrade_SetState(wk, PokemonTradeDemoMiddle_Run);
}

// The scene, a step for each frame of the timeline
static void PokemonTradeDemoMiddle_Run(PokemonTradeWork *wk) {
    VecFx32 position1;
    VecFx32 pos2;
    VecFx32 position3;
    VecFx32 position4;
    VecFx32 position5;
    VecFx32 position6;
    VecFx32 position7;
    int index1;
    int index2;
    int index3;
    int index4;

    PokemonTradeNegotiation_PlaySeByKeyA(wk->timer);
    if (wk->timer == PokemonTradeDemoMiddle_Frame(0x12d)) {
        PokemonTrade3D_RemoveCurrentUnit(wk);
        PokemonTrade3D_AddUnitAndInit(wk, 4);
    }
    if (wk->timer == PokemonTradeDemoMiddle_Frame(0x2b6)) {
        PokemonTrade3D_RemoveCurrentUnit(wk);
        PokemonTrade3D_AddUnitAndInit(wk, 5);
    }
    if (wk->timer == PokemonTradeDemoMiddle_Frame(1)) {
        MultiCellSprite_StartFade(wk->multiCellSprite[0], 8, 8, 0, 0xffff);
    }
    if (wk->timer == PokemonTradeDemoMiddle_Frame(2)) {
        MultiCellSprite_StartFade(wk->multiCellSprite[0], 16, 16, 0, 0xffff);
    }
    if (wk->timer == PokemonTradeDemoMiddle_Frame(3)) {
        PokemonTradeDemoMiddle_LoadSprite(wk);
        PokemonTradeDemoMiddle_CreateSprite(wk);
    }
    if (wk->timer == PokemonTradeDemoMiddle_Frame(4)) {
        PokemonTrade2D_ScheduleMainPlaneVisible(wk, 0x11);
        PokemonTrade2D_ScheduleSubPlaneVisible(wk, 0x18);
    }
    if (wk->timer == PokemonTradeDemoMiddle_Frame(4)) {
        MultiCellSprite_Hide(wk->multiCellSprite[0]);
    }
    if (wk->timer == PokemonTradeDemoMiddle_Frame(0x356)) {
        Particle_CreateEmitterWithCallback(wk->work3D->systems[0], 10, NULL, wk);
    }
    if (wk->timer == PokemonTradeDemoMiddle_Frame(0x65)) {
        Particle_CreateEmitterWithCallback(wk->work3D->systems[1], 1, NULL, wk);
    }
    if (wk->timer == PokemonTradeDemoMiddle_Frame(0x9a)) {
        Particle_CreateEmitterWithCallback(wk->work3D->systems[2], 2, NULL, wk);
    }
    if (wk->timer == PokemonTradeDemoMiddle_Frame(0x356)) {
        Particle_CreateEmitterWithCallback(wk->work3D->systems[8], 2, NULL, wk);
    }
    if (wk->timer == PokemonTradeDemoMiddle_Frame(0xe)) {
        Particle_CreateEmitterWithCallback(wk->work3D->systems[3], 3, NULL, wk);
    }
    if (wk->timer == PokemonTradeDemoMiddle_Frame(0x483)) {
        Particle_CreateEmitterWithCallback(wk->work3D->systems[7], 3, NULL, wk);
    }
    if (wk->timer == PokemonTradeDemoMiddle_Frame(0x9a)) {
        Particle_CreateEmitterWithCallback(wk->work3D->systems[4], 4, PokemonTradeDemoMiddle_AttachPath0, wk);
    }
    if (wk->timer == PokemonTradeDemoMiddle_Frame(0x152)) {
        Particle_CreateEmitterWithCallback(wk->work3D->systems[5], 5, NULL, wk);
    }
    if (wk->timer == PokemonTradeDemoMiddle_Frame(0x2bc)) {
        Particle_CreateEmitterWithCallback(wk->work3D->systems[6], 6, PokemonTradeDemoMiddle_AttachPath1, wk);
    }
    if (wk->timer == PokemonTradeDemoMiddle_Frame(0x47f)) {
        PokemonTradeDemoMiddle_CreateSprite(wk);
    }
    if (wk->timer == PokemonTradeDemoMiddle_Frame(0x10a)) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0x7fff, PokemonTradeDemoMiddle_Frame(20),
                    TRUE, wk->heapId);
    }
    if (wk->timer == PokemonTradeDemoMiddle_Frame(0x130)) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0x7fff, PokemonTradeDemoMiddle_Frame(25),
                    TRUE, wk->heapId);
    }
    if (wk->timer == PokemonTradeDemoMiddle_Frame(0x149)) {
        PokemonTrade3D_DeleteMultiCellSpriteSlot(wk, 0);
        if (PokemonTrade_IsNegotiationType(wk)) {
            PokemonTrade3D_AddPokemonMultiCellSprite(wk, 0, TRUE, PokemonTrade_GetPkm(wk, 0), FALSE);
        } else {
            PokemonTrade3D_AddPokemonMultiCellSpritePlain(wk, 0, TRUE, PokemonTrade_GetPkm(wk, 0), FALSE);
        }
        MultiCellSprite_GetScale(wk->multiCellSprite[0], &wk->work3D->spriteSizes[0]);
        MultiCellSprite_Hide(wk->multiCellSprite[0]);
    }
    if (wk->timer == PokemonTradeDemoMiddle_Frame(0x14a)) {
        index1 = 2;
        if (PokemonTrade_IsNegotiationType(wk)) {
            index1 = 1;
        }
        MultiCellSprite_Show(wk->multiCellSprite[index1]);
        position1.x = FX32_CONST(-50);
        position1.y = FX32_CONST(-150);
        position1.z = FX32_CONST(10);
        MultiCellSprite_SetPosition(wk->multiCellSprite[index1], &position1);
        position1.x = FX32_CONST(-50);
        position1.y = FX32_CONST(-55);
        position1.z = FX32_CONST(10);
        TradeMultiCellSpriteMove_Free(wk->multiCellSpriteMoves[0]);
        wk->multiCellSpriteMoves[0] = TradeMultiCellSpriteMove_Create(
            wk->multiCellSprite[index1], PokemonTradeDemoMiddle_Frame(15), &position1, wk->heapId);
        MultiCellSprite_PauseAnimation(wk->multiCellSprite[index1]);
        position1.x = wk->work3D->spriteSizes[index1].x * 1.2;
        position1.y = wk->work3D->spriteSizes[index1].y * 1.2;
        position1.z = wk->work3D->spriteSizes[index1].z;
        MultiCellSprite_SetScale(wk->multiCellSprite[index1], &position1);
    }
    if (wk->timer == PokemonTradeDemoMiddle_Frame(0x14b)) {
        index2 = 3;
        if (PokemonTrade_IsNegotiationType(wk)) {
            index2 = 0;
        }
        MultiCellSprite_Show(wk->multiCellSprite[index2]);
        pos2.x = FX32_CONST(60);
        pos2.y = FX32_CONST(80);
        pos2.z = FX32_CONST(-10);
        MultiCellSprite_SetPosition(wk->multiCellSprite[index2], &pos2);
        pos2.x = FX32_CONST(60);
        pos2.y = FX32_CONST(5);
        pos2.z = FX32_CONST(-10);
        TradeMultiCellSpriteMove_Free(wk->multiCellSpriteMoves[1]);
        wk->multiCellSpriteMoves[1] = TradeMultiCellSpriteMove_Create(
            wk->multiCellSprite[index2], PokemonTradeDemoMiddle_Frame(15), &pos2, wk->heapId);
        MultiCellSprite_PauseAnimation(wk->multiCellSprite[index2]);
        pos2.x = wk->work3D->spriteSizes[index2].x * 1.2;
        pos2.y = wk->work3D->spriteSizes[index2].y * 1.2;
        pos2.z = wk->work3D->spriteSizes[index2].z;
        MultiCellSprite_SetScale(wk->multiCellSprite[index2], &pos2);
    }
    if (wk->timer == PokemonTradeDemoMiddle_Frame(0x154)) {
        position3.x = FX32_CONST(-50);
        position3.y = FX32_CONST(-55);
        position3.z = FX32_CONST(10);
        TradeMultiCellSpriteMove_Start(wk->multiCellSpriteMoves[0], PokemonTradeDemoMiddle_Frame(28), &position3);
        position3.x = FX32_CONST(60);
        position3.y = FX32_CONST(5);
        position3.z = FX32_CONST(-10);
        TradeMultiCellSpriteMove_Start(wk->multiCellSpriteMoves[1], PokemonTradeDemoMiddle_Frame(28), &position3);
    }
    if (wk->timer == PokemonTradeDemoMiddle_Frame(0x170)) {
        int left;
        int right;

        GFL_HeapFree(wk->multiCellSpriteMoves[0]);
        wk->multiCellSpriteMoves[0] = NULL;
        GFL_HeapFree(wk->multiCellSpriteMoves[1]);
        wk->multiCellSpriteMoves[1] = NULL;
        left = 2;
        right = 3;
        if (PokemonTrade_IsNegotiationType(wk)) {
            right = 0;
        }
        if (PokemonTrade_IsNegotiationType(wk)) {
            left = 1;
        }
        position4.x = FX32_CONST(-150);
        position4.y = FX32_CONST(-55);
        position4.z = 0;
        TradeMultiCellSpriteMove_Free(wk->multiCellSpriteMoves[0]);
        wk->multiCellSpriteMoves[0] = TradeMultiCellSpriteMove_Create(
            wk->multiCellSprite[left], PokemonTradeDemoMiddle_Frame(46), &position4, wk->heapId);
        position4.x = FX32_CONST(150);
        position4.y = FX32_CONST(5);
        position4.z = 0;
        TradeMultiCellSpriteMove_Free(wk->multiCellSpriteMoves[1]);
        wk->multiCellSpriteMoves[1] = TradeMultiCellSpriteMove_Create(
            wk->multiCellSprite[right], PokemonTradeDemoMiddle_Frame(46), &position4, wk->heapId);
        wk->multiCellSpriteMoves[0]->bounce = 1;
        wk->multiCellSpriteMoves[1]->bounce = 1;
    }
    if (wk->timer == PokemonTradeDemoMiddle_Frame(0x1b2)) {
        index3 = 0;
        if (PokemonTrade_IsNegotiationType(wk)) {
            index3 = 3;
        }
        GFL_HeapFree(wk->multiCellSpriteMoves[0]);
        wk->multiCellSpriteMoves[0] = NULL;
        MultiCellSprite_Show(wk->multiCellSprite[index3]);
        MultiCellSprite_StartFade(wk->multiCellSprite[index3], 0, 0, 0, 0x7fff);
        position5.x = FX32_CONST(-150);
        position5.y = FX32_CONST(5);
        position5.z = FX32_CONST(-10);
        MultiCellSprite_SetPosition(wk->multiCellSprite[index3], &position5);
        position5.x = FX32_CONST(60);
        position5.y = FX32_CONST(5);
        position5.z = FX32_CONST(-10);
        TradeMultiCellSpriteMove_Free(wk->multiCellSpriteMoves[0]);
        wk->multiCellSpriteMoves[0] = TradeMultiCellSpriteMove_Create(
            wk->multiCellSprite[index3], PokemonTradeDemoMiddle_Frame(103), &position5, wk->heapId);
        position5.x = wk->work3D->spriteSizes[index3].x * 1.2;
        position5.y = wk->work3D->spriteSizes[index3].y * 1.2;
        position5.z = wk->work3D->spriteSizes[index3].z;
        MultiCellSprite_SetScale(wk->multiCellSprite[index3], &position5);
    }
    if (wk->timer == PokemonTradeDemoMiddle_Frame(0x1b2)) {
        index4 = 1;
        if (PokemonTrade_IsNegotiationType(wk)) {
            index4 = 2;
        }
        GFL_HeapFree(wk->multiCellSpriteMoves[1]);
        wk->multiCellSpriteMoves[1] = NULL;
        MultiCellSprite_Show(wk->multiCellSprite[index4]);
        position6.x = FX32_CONST(150);
        position6.y = FX32_CONST(-55);
        position6.z = FX32_CONST(10);
        MultiCellSprite_SetPosition(wk->multiCellSprite[index4], &position6);
        position6.x = FX32_CONST(-45);
        position6.y = FX32_CONST(-55);
        position6.z = FX32_CONST(10);
        TradeMultiCellSpriteMove_Free(wk->multiCellSpriteMoves[1]);
        wk->multiCellSpriteMoves[1] = TradeMultiCellSpriteMove_Create(
            wk->multiCellSprite[index4], PokemonTradeDemoMiddle_Frame(103), &position6, wk->heapId);
        position6.x = wk->work3D->spriteSizes[index4].x * 1.2;
        position6.y = wk->work3D->spriteSizes[index4].y * 1.2;
        position6.z = wk->work3D->spriteSizes[index4].z;
        MultiCellSprite_SetScale(wk->multiCellSprite[index4], &position6);
        wk->multiCellSpriteMoves[0]->bounce = 1;
        wk->multiCellSpriteMoves[1]->bounce = 1;
    }
    if (wk->timer == PokemonTradeDemoMiddle_Frame(0x1f8)) {
        TradeMultiCellSpriteMove_Start(wk->multiCellSpriteMoves[0], PokemonTradeDemoMiddle_Frame(128),
                                       &wk->multiCellSpriteMoves[0]->end);
        TradeMultiCellSpriteMove_Start(wk->multiCellSpriteMoves[1], PokemonTradeDemoMiddle_Frame(128),
                                       &wk->multiCellSpriteMoves[1]->end);
    }
    if (wk->timer == PokemonTradeDemoMiddle_Frame(0x27d)) {
        int left = 1;
        int right = 0;

        if (PokemonTrade_IsNegotiationType(wk)) {
            right = 3;
        }
        if (PokemonTrade_IsNegotiationType(wk)) {
            left = 2;
        }
        PokemonTradeDemoMiddle_FreeMove(wk, 0);
        PokemonTradeDemoMiddle_FreeMove(wk, 1);
        position7.x = FX32_CONST(60);
        position7.y = FX32_CONST(100);
        position7.z = FX32_CONST(-10);
        TradeMultiCellSpriteMove_Free(wk->multiCellSpriteMoves[0]);
        wk->multiCellSpriteMoves[0] = TradeMultiCellSpriteMove_Create(
            wk->multiCellSprite[right], PokemonTradeDemoMiddle_Frame(7), &position7, wk->heapId);
        position7.x = FX32_CONST(-45);
        position7.y = FX32_CONST(-160);
        position7.z = FX32_CONST(10);
        TradeMultiCellSpriteMove_Free(wk->multiCellSpriteMoves[1]);
        wk->multiCellSpriteMoves[1] = TradeMultiCellSpriteMove_Create(
            wk->multiCellSprite[left], PokemonTradeDemoMiddle_Frame(7), &position7, wk->heapId);
    }
    if (wk->timer == PokemonTradeDemoMiddle_Frame(0x2b5)) {
        MultiCellSprite_Hide(wk->multiCellSprite[0]);
        MultiCellSprite_Hide(wk->multiCellSprite[1]);
        MultiCellSprite_Hide(wk->multiCellSprite[2]);
        MultiCellSprite_Hide(wk->multiCellSprite[3]);
    }
    u32 pair[4] = { 2, 3, 0, 1 };
    int index = 3;
    int other;
    if (PokemonTrade_IsNegotiationType(wk)) {
        index = 0;
    }
    other = pair[index];
    if (wk->timer == PokemonTradeDemoMiddle_Frame(0x48e)) {
        if (wk->recvPkmReturns == 0) {
            PokemonTradeDemoMiddle_ShowSprite(wk, index);
            PokemonTradeDemoMiddle_StartMove(wk, index);
            MultiCellSprite_StartFade(wk->multiCellSprite[index], 16, 16, 0, 0x7fff);
        } else {
            PokemonTradeDemoMiddle_ShowSprite(wk, index);
            MultiCellSprite_Hide(wk->multiCellSprite[index]);
            PokemonTradeDemoMiddle_ShowSprite(wk, other);
            PokemonTradeDemoMiddle_StartMove(wk, index);
            MultiCellSprite_StartFade(wk->multiCellSprite[other], 16, 16, 0, 0x7fff);
        }
    }
    if (wk->timer == PokemonTradeDemoMiddle_Frame(0x48f)) {
        MultiCellSprite_StartFade(wk->multiCellSprite[index], 8, 8, 0, 0x7fff);
    }
    if (wk->timer == PokemonTradeDemoMiddle_Frame(0x490)) {
        MultiCellSprite_StartFade(wk->multiCellSprite[index], 0, 0, 0, 0x7fff);
    }
    if (PokemonTradeDemoMiddle_Frame(0x48e) < wk->timer && wk->recvPkmReturns != 0 &&
        wk->multiCellSpriteMoves[3] != NULL && wk->multiCellSpriteMoves[3]->frame == 9) {
        VecFx32 position8;

        MultiCellSprite_GetPosition(wk->multiCellSprite[other], &position8);
        MultiCellSprite_SetPosition(wk->multiCellSprite[index], &position8);
        MultiCellSprite_Show(wk->multiCellSprite[index]);
        MultiCellSprite_Hide(wk->multiCellSprite[other]);
        wk->multiCellSpriteMoves[3]->multiCellSprite = wk->multiCellSprite[index];
    }
    if (wk->timer == PokemonTradeDemoMiddle_Frame(0x4a0)) {
        MultiCellSprite_ResumeAnimation(wk->multiCellSprite[index]);
    }
    if (wk->timer == PokemonTradeDemoMiddle_Frame(0x28b)) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0x7fff, PokemonTradeDemoMiddle_Frame(10),
                    TRUE, wk->heapId);
    }
    if (wk->timer == PokemonTradeDemoMiddle_Frame(0x2b8)) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0x7fff, PokemonTradeDemoMiddle_Frame(25),
                    TRUE, wk->heapId);
    }
    if (wk->timer == PokemonTradeDemoMiddle_Frame(0x380)) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0x7fff, PokemonTradeDemoMiddle_Frame(30),
                    TRUE, wk->heapId);
    }
    if (wk->timer == PokemonTradeDemoMiddle_Frame(0x3ca)) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0x7fff, PokemonTradeDemoMiddle_Frame(30),
                    TRUE, wk->heapId);
    }
    if (wk->timer == PokemonTradeDemoMiddle_Frame(0x4c1)) {
        PokemonTradeDemoMiddle_FreeMove(wk, 0);
        PokemonTradeDemoMiddle_FreeMove(wk, 1);
        PokemonTrade3D_RemoveCurrentUnit(wk);
        PokemonTrade_SetState(wk, PokemonTradeDemoMiddle_End);
    }
    TradeMultiCellSpriteMove_Update(wk->multiCellSpriteMoves[0], wk);
    TradeMultiCellSpriteMove_Update(wk->multiCellSpriteMoves[1], wk);
    TradeMultiCellSpriteMove_Update(wk->multiCellSpriteMoves[2], wk);
    TradeMultiCellSpriteMove_Update(wk->multiCellSpriteMoves[3], wk);
}
