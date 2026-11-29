// The ROM names this file pokemontrade_demo_common.c.
#include "types.h"
#include "communication/pokemon_trade/pokemon_trade_demo_common.h"
#include "communication/pokemon_trade/pokemon_trade_demo_up.h"
#include "communication/pokemon_trade/pokemon_trade_local.h"
#include "constants/arc.h"
#include "constants/pokemon.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/g3d/g3d_particle.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_handle.h"
#include "gfl/text/text_message_data.h"
#include "nitro/fx.h"
#include "nitro/hw.h"
#include "pml/pml_multi_cell_sprite.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_pokemon_personal.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_word_set.h"
#include "text/system/pokemon_trade.h"

// A guessed name: the part of the trade demo's scenes that the three overlay-193 files share

static const VecFx32 sTradeDemoCommonPositionFirst = { 0, -0x17000, 0xa000 };
static const VecFx32 sTradeDemoCommonPositionEnd = { 0, -0x17000, 0xa000 };
static const VecFx32 sTradeDemoCommonPositionSecond = { 0, -0x17000, -0xa000 };

static void PokemonTradeDemoCommon_UpdateFade(TradeFade *fade);
static void PokemonTradeDemoCommon_InitSide(PokemonTradeWork *wk, u8 *ownedByPlayer, u8 *noBounce, PlayerInfo *player,
                                            BOOL partner);
static void PokemonTradeDemoCommon_FreeSprite(PokemonTradeWork *wk);
static void PokemonTradeDemoCommon_StartBgmTimer(PokemonTradeWork *wk);
static void PokemonTradeDemoCommon_StateWaitDemo(PokemonTradeWork *wk);
static void PokemonTradeDemoCommon_StateWaitSync(PokemonTradeWork *wk);
static void PokemonTradeDemoCommon_StateSetUpMoves(PokemonTradeWork *wk);
static void PokemonTradeDemoCommon_StateMoves(PokemonTradeWork *wk);
static void PokemonTradeDemoCommon_ShowMessage(PokemonTradeWork *wk);
static void PokemonTradeDemoCommon_StateMessage(PokemonTradeWork *wk);
static void PokemonTradeDemoCommon_FollowPath0(SPLEmitter *emitter, u32 type);
static void PokemonTradeDemoCommon_FollowPath1(SPLEmitter *emitter, u32 type);

// The hops of a Pokémon's sprite, as offsets from its place: one hop of 18 frames, or two of 40
// clang-format off
static VecFx32 sTradeDemoCommonHopPath[18] = {
    { 0, 0, 0 },         { 0, 15901, 0 },     { 0, 30720, 0 },     { 0, 43444, 0 },     { 0, 53208, 0 },
    { 0, 59346, 0 },     { 0, 61440, 0 },     { 0, 59346, 0 },     { 0, 53208, 0 },     { 0, 43444, 0 },
    { 0, 30720, 0 },     { 0, 15901, 0 },     { 0, 0, 0 },         { 0, 0, 0 },         { 0, 0, 0 },
    { 0, 0, 0 },         { 0, 0, 0 },         { 0, 0, 0 },
};

// clang-format on

static VecFx32 sTradeDemoCommonLongHopPath[40] = {
    { 0, 0, 0 },     { 0, 10601, 0 }, { 0, 20480, 0 }, { 0, 28963, 0 }, { 0, 35472, 0 }, { 0, 39564, 0 },
    { 0, 40960, 0 }, { 0, 39564, 0 }, { 0, 35472, 0 }, { 0, 28963, 0 }, { 0, 20480, 0 }, { 0, 10601, 0 },
    { 0, 0, 0 },     { 0, 0, 0 },     { 0, 10601, 0 }, { 0, 20480, 0 }, { 0, 28963, 0 }, { 0, 35472, 0 },
    { 0, 39564, 0 }, { 0, 40960, 0 }, { 0, 39564, 0 }, { 0, 35472, 0 }, { 0, 28963, 0 }, { 0, 20480, 0 },
    { 0, 10601, 0 }, { 0, 0, 0 },     { 0, 0, 0 },     { 0, 10601, 0 }, { 0, 20480, 0 }, { 0, 28963, 0 },
    { 0, 35472, 0 }, { 0, 39564, 0 }, { 0, 40960, 0 }, { 0, 39564, 0 }, { 0, 35472, 0 }, { 0, 28963, 0 },
    { 0, 20480, 0 }, { 0, 10601, 0 }, { 0, 0, 0 },     { 0, 0, 0 },
};

// The path that the sprites follow in the other scenes, which they fill
static VecFx32 sTradeDemoCommonScenePath[20];

static void PokemonTradeDemoCommon_UpdateFade(TradeFade *fade) {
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

// The side of the trade whose Pokémon is shown as the partner's or the player's: a nego trade swaps them
static inline int PokemonTradeDemoCommon_GetSide(PokemonTradeWork *wk, BOOL partner) {
    if (partner) {
        if (PokemonTrade_IsNegotiationType(wk)) {
            return 1;
        }
        return 0;
    }
    if (PokemonTrade_IsNegotiationType(wk)) {
        return 0;
    }
    return 1;
}

// Works out, for a side of the trade, whether its Pokémon was caught by the player and whether its sprite doesn't hop
static void PokemonTradeDemoCommon_InitSide(PokemonTradeWork *wk, u8 *ownedByPlayer, u8 *noBounce, PlayerInfo *player,
                                            BOOL partner) {
    PartyPkm *pkm;
    u32 species;
    u32 form;
    BOOL isEgg;
    u32 noHop;

    pkm = PokemonTrade_GetPkm(wk, PokemonTradeDemoCommon_GetSide(wk, partner));
    PokemonParty_GetParam(pkm, PKM_PARAM_ID, NULL);
    species = PokemonParty_GetParam(pkm, PKM_PARAM_LEGAL_SPECIES, NULL);
    form = PokemonParty_GetParam(pkm, PKM_PARAM_FORM, NULL);
    isEgg = PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL);
    if (isEgg == FALSE) {
        PersonalData *personal = PML_PersonalLoad(species, form, wk->heapId);

        noHop = PML_PersonalGetParam(personal, PERSONAL_NO_BOUNCE);
        PML_PersonalFree(personal);
    }
    if (isEgg) {
        *noBounce = TRUE;
    } else if (noHop) {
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

void PokemonTradeDemo_ShowActor(PokemonTradeWork *wk) {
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

void PokemonTradeDemo_LoadResources(PokemonTradeWork *wk) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEMONTRADE_DEMO, wk->heapId);

    wk->objResource[TRADE_OBJRES_CHAR_DEMO] =
        CellActorSystem_LoadChars(arc, 2, FALSE, CELL_ACTOR_VRAM_MAIN, wk->heapId);
    wk->objResource[TRADE_OBJRES_PLTT_DEMO] =
        CellActorSystem_LoadPlttRange(arc, 3, CELL_ACTOR_VRAM_MAIN, 0xe0, 0, 1, wk->heapId);
    wk->objResource[TRADE_OBJRES_CELL_DEMO] = CellActorSystem_LoadCellAnims(arc, 1, 0, wk->heapId);
    GFL_ArcToolFree(arc);
    wk->work3D->actor = NULL;
}

static void PokemonTradeDemoCommon_FreeSprite(PokemonTradeWork *wk) {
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

int PokemonTradeDemo_Frames(int frame) {
    return frame;
}

void PokemonTradeDemo_SetTimer(PokemonTradeWork *wk, int timer) {
    wk->timer = timer;
}

static void PokemonTradeDemoCommon_StartBgmTimer(PokemonTradeWork *wk) {
    wk->bgmTimer = 1;
}

static void PokemonTradeDemoCommon_StateWaitDemo(PokemonTradeWork *wk) {
    PokemonTrade3D_FadeTexturePalette(wk);
    if (wk->demoAnimDone == 1) {
        PokemonTradeDemoCommon_InitSide(wk, &wk->sentPkmReturns, &wk->sentPkmNoBounce, wk->partnerInfo, TRUE);
        PokemonTradeDemoCommon_InitSide(wk, &wk->recvPkmReturns, &wk->recvPkmNoBounce[0], wk->myInfo, FALSE);
        PokemonTrade3D_RemoveCurrentUnit(wk);
        if (PokemonTrade_IsNetwork(wk)) {
            NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x11, 8);
            PokemonTrade_SetState(wk, PokemonTradeDemoCommon_StateWaitSync);
        } else {
            PokemonTrade_SetState(wk, PokemonTradeDemoCommon_StateSetUpMoves);
        }
    }
}

static void PokemonTradeDemoCommon_StateWaitSync(PokemonTradeWork *wk) {
    if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0x11, 8)) {
        PokemonTrade_SetState(wk, PokemonTradeDemoCommon_StateSetUpMoves);
    }
}

static void PokemonTradeDemoCommon_StateSetUpMoves(PokemonTradeWork *wk) {
    VecFx32 first;
    VecFx32 second;

    PokemonTradeDemo_SetTimer(wk, 0);
    wk->fade = GFL_HeapAllocate(wk->heapId, sizeof(TradeFade), TRUE, "pokemontrade_demo_common.c", 246);
    wk->fade->frames = PokemonTradeDemo_Frames(14);
    wk->fade->frame = 0;
    wk->fade->start = 0;
    wk->fade->end = -16;
    first = sTradeDemoCommonPositionFirst;
    TradeMultiCellSpriteMove_Free(wk->multiCellSpriteMoves[0]);
    wk->multiCellSpriteMoves[0] =
        TradeMultiCellSpriteMove_Create(wk->multiCellSprite[0], PokemonTradeDemo_Frames(42), &first, wk->heapId);
    second = sTradeDemoCommonPositionSecond;
    TradeMultiCellSpriteMove_Free(wk->multiCellSpriteMoves[1]);
    wk->multiCellSpriteMoves[1] =
        TradeMultiCellSpriteMove_Create(wk->multiCellSprite[1], PokemonTradeDemo_Frames(84), &second, wk->heapId);
    MultiCellSprite_SetAnimationEndCallback(wk->multiCellSprite[0], (u32)wk,
                                            (MultiCellSpriteAnimationCallback)TradeMultiCellSpriteMove_StopAnimation,
                                            TRUE);
    MultiCellSprite_StartFade(wk->multiCellSprite[1], 0, 16, (s8)(PokemonTradeDemo_Frames(14) / 16), 0);
    PokemonTradeSave_CloseMessageWindow(wk);
    GFL_BGSystemResetStdPalette(1, 0);
    GFL_BGSystemResetStdPalette(5, 0);
    PokemonTradeDemo_SetTimer(wk, 0);
    PokemonTrade_SetState(wk, PokemonTradeDemoCommon_StateMoves);
}

static void PokemonTradeDemoCommon_StateMoves(PokemonTradeWork *wk) {
    PokemonTradeDemoCommon_UpdateFade(wk->fade);
    TradeMultiCellSpriteMove_Update(wk->multiCellSpriteMoves[0], wk);
    TradeMultiCellSpriteMove_Update(wk->multiCellSpriteMoves[1], wk);
    if (wk->timer > PokemonTradeDemo_Frames(42)) {
        PartyPkm *pkm;

        PokemonTrade2D_ScheduleMainPlaneVisible(wk, 0x11);
        PokemonTrade2D_ScheduleSubPlaneVisible(wk, 0);
        PokemonTrade2D_DeleteAllOfferIconActors(wk);
        PokemonTrade2D_DeleteAllBoxIcons(wk);
        PokemonTradeSave_DeleteOfferListWindows(wk);
        PokemonTradeDemo_SetTimer(wk, 0);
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
                    wk->multiCellSprite[0], 20, &pos, sTradeDemoCommonScenePath, wk->heapId);
            } else {
                wk->multiCellSpriteMoves[0] = TradeMultiCellSpriteMove_CreateWithPath(
                    wk->multiCellSprite[0], 18, &pos, sTradeDemoCommonHopPath, wk->heapId);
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
                    wk->multiCellSprite[0], 20, &pos, sTradeDemoCommonScenePath, wk->heapId);
            } else {
                wk->multiCellSpriteMoves[0] = TradeMultiCellSpriteMove_CreateWithPath(
                    wk->multiCellSprite[0], 40, &pos, sTradeDemoCommonLongHopPath, wk->heapId);
            }
        }
        PokemonTrade_SetState(wk, PokemonTradeDemoCommon_StateMessage);
    }
}

static void PokemonTradeDemoCommon_ShowMessage(PokemonTradeWork *wk) {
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

static void PokemonTradeDemoCommon_StateMessage(PokemonTradeWork *wk) {
    if (wk->timer == 10) {
        PokemonTradeDemoCommon_ShowMessage(wk);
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
        PokemonTrade_SetState(wk, PokemonTradeDemoUp_Start);
    }
    TradeMultiCellSpriteMove_Update(wk->multiCellSpriteMoves[0], wk);
}

void PokemonTradeDemo_Finish(PokemonTradeWork *wk) {
    PokemonTradeDemoCommon_FreeSprite(wk);
    PokemonTrade3D_ExitParticleManager(wk->work3D, 6);
    PokemonTrade3D_FreeParticleResources(wk->work3D);
    GFL_HeapFree(wk->work3D);
    wk->work3D = NULL;
    PokemonTrade_SetState(wk, PokemonTradeSave_ResetCellActorAndBeginEvent);
}

static void PokemonTradeDemoCommon_FollowPath0(SPLEmitter *emitter, u32 type) {
    PokemonTradeWork *wk;

    if (type != 0 && emitter != NULL) {
        wk = ParticleEmitter_GetUserData(emitter);
        if (wk->work3D->emitterPaths[0] != NULL) {
            VecFx32 pos = { 0, 0, 0 };

            GFL_G3DCurveGetNowTranslation(wk->work3D->emitterPaths[0], &pos);
            ParticleEmitter_SetPosition(emitter, &pos);
        }
    }
}

void PokemonTradeDemo_InitEmitter0(SPLEmitter *emitter) {
    ParticleEmitter_SetUserData(emitter, Particle_GetCallbackParam());
    ParticleEmitter_SetUpdateCallback(emitter, PokemonTradeDemoCommon_FollowPath0);
}

static void PokemonTradeDemoCommon_FollowPath1(SPLEmitter *emitter, u32 type) {
    PokemonTradeWork *wk;

    if (type != 0 && emitter != NULL) {
        wk = ParticleEmitter_GetUserData(emitter);
        if (wk->work3D->emitterPaths[1] != NULL) {
            VecFx32 pos = { 0, 0, 0 };

            GFL_G3DCurveGetNowTranslation(wk->work3D->emitterPaths[1], &pos);
            ParticleEmitter_SetPosition(emitter, &pos);
        }
    }
}

void PokemonTradeDemo_InitEmitter1(SPLEmitter *emitter) {
    ParticleEmitter_SetUserData(emitter, Particle_GetCallbackParam());
    ParticleEmitter_SetUpdateCallback(emitter, PokemonTradeDemoCommon_FollowPath1);
}

void PokemonTradeDemoCommon_Start(PokemonTradeWork *wk) {
    VecFx32 pos;

    PokemonTradeDemoCommon_StartBgmTimer(wk);
    wk->demoAnimDone = 1;
    MultiCellSprite_SetAnimation(wk->multiCellSprite[0], 0);
    if (wk->type == TRADE_TYPE_GTS_DEPOSIT) {
        pos = sTradeDemoCommonPositionEnd;
        MultiCellSprite_SetPosition(wk->multiCellSprite[0], &pos);
    }
    PokemonTradeDemo_SetTimer(wk, 0);
    PokemonTrade_SetState(wk, PokemonTradeDemoCommon_StateWaitDemo);
}
