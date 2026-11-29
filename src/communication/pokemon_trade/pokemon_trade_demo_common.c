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
static void PokemonTradeDemoCommon_InitSide(PokemonTradeWork *work, u8 *ownedByPlayer, u8 *noBounce, PlayerInfo *player,
                                            BOOL partner);
static void PokemonTradeDemoCommon_FreeSprite(PokemonTradeWork *work);
static void PokemonTradeDemoCommon_StartBgmTimer(PokemonTradeWork *work);
static void PokemonTradeDemoCommon_StateWaitDemo(PokemonTradeWork *work);
static void PokemonTradeDemoCommon_StateWaitSync(PokemonTradeWork *work);
static void PokemonTradeDemoCommon_StateSetUpMoves(PokemonTradeWork *work);
static void PokemonTradeDemoCommon_StateMoves(PokemonTradeWork *work);
static void PokemonTradeDemoCommon_ShowMessage(PokemonTradeWork *work);
static void PokemonTradeDemoCommon_StateMessage(PokemonTradeWork *work);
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
static inline int PokemonTradeDemoCommon_GetSide(PokemonTradeWork *work, BOOL partner) {
    if (partner) {
        if (PokemonTrade_IsNegotiationType(work)) {
            return 1;
        }
        return 0;
    }
    if (PokemonTrade_IsNegotiationType(work)) {
        return 0;
    }
    return 1;
}

// Works out, for a side of the trade, whether its Pokémon was caught by the player and whether its sprite doesn't hop
static void PokemonTradeDemoCommon_InitSide(PokemonTradeWork *work, u8 *ownedByPlayer, u8 *noBounce, PlayerInfo *player,
                                            BOOL partner) {
    PartyPkm *pkm;
    u32 species;
    u32 form;
    BOOL isEgg;
    u32 noHop;

    pkm = PokemonTrade_GetPkm(work, PokemonTradeDemoCommon_GetSide(work, partner));
    PokemonParty_GetParam(pkm, PKM_PARAM_ID, NULL);
    species = PokemonParty_GetParam(pkm, PKM_PARAM_LEGAL_SPECIES, NULL);
    form = PokemonParty_GetParam(pkm, PKM_PARAM_FORM, NULL);
    isEgg = PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL);
    if (isEgg == FALSE) {
        PersonalData *personal = PML_PersonalLoad(species, form, work->heapId);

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

void PokemonTradeDemo_ShowActor(PokemonTradeWork *work) {
    if (work->work3D->actor == NULL) {
        CellActorSetup setup;

        setup.x = 128;
        setup.y = 99;
        setup.sequence = 0;
        setup.priority = 0;
        setup.bgPriority = 0;
        work->work3D->actor = CellActor_Create(work->cellActorUnit, work->objResource[TRADE_OBJRES_CHAR_DEMO],
                                               work->objResource[TRADE_OBJRES_PLTT_DEMO],
                                               work->objResource[TRADE_OBJRES_CELL_DEMO], &setup, 0, work->heapId);
        CellActor_SetAutoAnim(work->work3D->actor, TRUE);
        CellActor_SetVisible(work->work3D->actor, TRUE);
    } else {
        CellActor_RestartAnim(work->work3D->actor);
    }
}

void PokemonTradeDemo_LoadResources(PokemonTradeWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEMONTRADE_DEMO, work->heapId);

    work->objResource[TRADE_OBJRES_CHAR_DEMO] =
        CellActorSystem_LoadChars(arc, 2, FALSE, CELL_ACTOR_VRAM_MAIN, work->heapId);
    work->objResource[TRADE_OBJRES_PLTT_DEMO] =
        CellActorSystem_LoadPlttRange(arc, 3, CELL_ACTOR_VRAM_MAIN, 0xe0, 0, 1, work->heapId);
    work->objResource[TRADE_OBJRES_CELL_DEMO] = CellActorSystem_LoadCellAnims(arc, 1, 0, work->heapId);
    GFL_ArcToolFree(arc);
    work->work3D->actor = NULL;
}

static void PokemonTradeDemoCommon_FreeSprite(PokemonTradeWork *work) {
    if (work->work3D->actor != NULL) {
        CellActor_Delete(work->work3D->actor);
    }
    if (work->objResource[TRADE_OBJRES_CHAR_DEMO] != 0) {
        CellActorSystem_FreeChars(work->objResource[TRADE_OBJRES_CHAR_DEMO]);
        CellActorSystem_FreePltt(work->objResource[TRADE_OBJRES_PLTT_DEMO]);
        CellActorSystem_FreeCellAnims(work->objResource[TRADE_OBJRES_CELL_DEMO]);
    }
    work->objResource[TRADE_OBJRES_CHAR_DEMO] = 0;
    work->objResource[TRADE_OBJRES_PLTT_DEMO] = 0;
    work->objResource[TRADE_OBJRES_CELL_DEMO] = 0;
    work->work3D->actor = NULL;
}

int PokemonTradeDemo_Frames(int frame) {
    return frame;
}

void PokemonTradeDemo_SetTimer(PokemonTradeWork *work, int timer) {
    work->timer = timer;
}

static void PokemonTradeDemoCommon_StartBgmTimer(PokemonTradeWork *work) {
    work->bgmTimer = 1;
}

static void PokemonTradeDemoCommon_StateWaitDemo(PokemonTradeWork *work) {
    PokemonTrade3D_FadeTexturePalette(work);
    if (work->demoAnimDone == 1) {
        PokemonTradeDemoCommon_InitSide(work, &work->sentPkmReturns, &work->sentPkmNoBounce, work->partnerInfo, TRUE);
        PokemonTradeDemoCommon_InitSide(work, &work->recvPkmReturns, &work->recvPkmNoBounce[0], work->myInfo, FALSE);
        PokemonTrade3D_RemoveCurrentUnit(work);
        if (PokemonTrade_IsNetwork(work)) {
            NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x11, 8);
            PokemonTrade_SetState(work, PokemonTradeDemoCommon_StateWaitSync);
        } else {
            PokemonTrade_SetState(work, PokemonTradeDemoCommon_StateSetUpMoves);
        }
    }
}

static void PokemonTradeDemoCommon_StateWaitSync(PokemonTradeWork *work) {
    if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0x11, 8)) {
        PokemonTrade_SetState(work, PokemonTradeDemoCommon_StateSetUpMoves);
    }
}

static void PokemonTradeDemoCommon_StateSetUpMoves(PokemonTradeWork *work) {
    VecFx32 first;
    VecFx32 second;

    PokemonTradeDemo_SetTimer(work, 0);
    work->fade = GFL_HeapAllocate(work->heapId, sizeof(TradeFade), TRUE, "pokemontrade_demo_common.c", 246);
    work->fade->frames = PokemonTradeDemo_Frames(14);
    work->fade->frame = 0;
    work->fade->start = 0;
    work->fade->end = -16;
    first = sTradeDemoCommonPositionFirst;
    TradeMultiCellSpriteMove_Free(work->multiCellSpriteMoves[0]);
    work->multiCellSpriteMoves[0] =
        TradeMultiCellSpriteMove_Create(work->multiCellSprite[0], PokemonTradeDemo_Frames(42), &first, work->heapId);
    second = sTradeDemoCommonPositionSecond;
    TradeMultiCellSpriteMove_Free(work->multiCellSpriteMoves[1]);
    work->multiCellSpriteMoves[1] =
        TradeMultiCellSpriteMove_Create(work->multiCellSprite[1], PokemonTradeDemo_Frames(84), &second, work->heapId);
    MultiCellSprite_SetAnimationEndCallback(work->multiCellSprite[0], (u32)work,
                                            (MultiCellSpriteAnimationCallback)TradeMultiCellSpriteMove_StopAnimation,
                                            TRUE);
    MultiCellSprite_StartFade(work->multiCellSprite[1], 0, 16, (s8)(PokemonTradeDemo_Frames(14) / 16), 0);
    PokemonTradeSave_CloseMessageWindow(work);
    GFL_BGSystemResetStdPalette(1, 0);
    GFL_BGSystemResetStdPalette(5, 0);
    PokemonTradeDemo_SetTimer(work, 0);
    PokemonTrade_SetState(work, PokemonTradeDemoCommon_StateMoves);
}

static void PokemonTradeDemoCommon_StateMoves(PokemonTradeWork *work) {
    PokemonTradeDemoCommon_UpdateFade(work->fade);
    TradeMultiCellSpriteMove_Update(work->multiCellSpriteMoves[0], work);
    TradeMultiCellSpriteMove_Update(work->multiCellSpriteMoves[1], work);
    if (work->timer > PokemonTradeDemo_Frames(42)) {
        PartyPkm *pkm;

        PokemonTrade2D_ScheduleMainPlaneVisible(work, 0x11);
        PokemonTrade2D_ScheduleSubPlaneVisible(work, 0);
        PokemonTrade2D_DeleteAllOfferIconActors(work);
        PokemonTrade2D_DeleteAllBoxIcons(work);
        PokemonTradeSave_DeleteOfferListWindows(work);
        PokemonTradeDemo_SetTimer(work, 0);
        pkm = PokemonTrade_GetPkm(work, PokemonTrade_IsNegotiationType(work));
        PokemonParty_GetParam(pkm, PKM_PARAM_ID, NULL);
        if (PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL) == 0) {
            u32 species = PokemonParty_GetParam(pkm, PKM_PARAM_LEGAL_SPECIES, NULL);
            u32 form = PokemonParty_GetParam(pkm, PKM_PARAM_FORM, NULL);
            PokemonVoiceChatterInfo info;

            PokemonVoice_CreateChatterInfo(&info);
            PokemonVoice_Play(species, form, 64, 0, 0, 0, 0, &info);
        }
        if (work->multiCellSpriteMoves[0] != NULL) {
            GFL_HeapFree(work->multiCellSpriteMoves[0]);
            work->multiCellSpriteMoves[0] = NULL;
        }
        if (work->sentPkmReturns == 0) {
            VecFx32 pos;

            MultiCellSprite_GetPosition(work->multiCellSprite[0], &pos);
            TradeMultiCellSpriteMove_Free(work->multiCellSpriteMoves[0]);
            if (work->sentPkmNoBounce != 0) {
                work->multiCellSpriteMoves[0] = TradeMultiCellSpriteMove_CreateWithPath(
                    work->multiCellSprite[0], 20, &pos, sTradeDemoCommonScenePath, work->heapId);
            } else {
                work->multiCellSpriteMoves[0] = TradeMultiCellSpriteMove_CreateWithPath(
                    work->multiCellSprite[0], 18, &pos, sTradeDemoCommonHopPath, work->heapId);
            }
            PokemonTrade3D_AddPokemonMultiCellSpritePlain(
                work, 2, FALSE, PokemonTrade_GetPkm(work, PokemonTrade_IsNegotiationType(work)), TRUE);
            MultiCellSprite_PauseAnimation(work->multiCellSprite[2]);
            MultiCellSprite_Hide(work->multiCellSprite[2]);
        } else {
            VecFx32 pos;

            MultiCellSprite_GetPosition(work->multiCellSprite[0], &pos);
            TradeMultiCellSpriteMove_Free(work->multiCellSpriteMoves[0]);
            if (work->sentPkmNoBounce != 0) {
                work->multiCellSpriteMoves[0] = TradeMultiCellSpriteMove_CreateWithPath(
                    work->multiCellSprite[0], 20, &pos, sTradeDemoCommonScenePath, work->heapId);
            } else {
                work->multiCellSpriteMoves[0] = TradeMultiCellSpriteMove_CreateWithPath(
                    work->multiCellSprite[0], 40, &pos, sTradeDemoCommonLongHopPath, work->heapId);
            }
        }
        PokemonTrade_SetState(work, PokemonTradeDemoCommon_StateMessage);
    }
}

static void PokemonTradeDemoCommon_ShowMessage(PokemonTradeWork *work) {
    GFL_NetSetIconScreen(FALSE, work->heapId);
    if (work->type == TRADE_TYPE_GTS_DEPOSIT) {
        GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_WillOffered, work->stringBufferTemplate);
    } else if (work->type == TRADE_TYPE_GTS_TRADE) {
        GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_WillSent, work->stringBufferTemplate);
    } else if (work->sentPkmReturns != 0) {
        GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_ReturningGoodBye,
                                        work->stringBufferTemplate);
    } else {
        GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_SendingGoodBye,
                                        work->stringBufferTemplate);
    }
    loadPokemonNicknameToStringBuffer(work->wordSet, 0,
                                      PokemonTrade_GetPkm(work, PokemonTrade_IsNegotiationType(work)));
    copyVarForText(work->wordSet, 1, work->partnerInfo);
    GFL_WordSetFormatStringBuffer(work->wordSet, work->stringBuffer, work->stringBufferTemplate);
    GFL_BGSystemFillScriptArea(4, 0, 0, 0, 32, 24, 0x11);
    PokemonTradeSave_OpenMessageWindowAtPosition(work, TRUE, FALSE);
    PokemonTrade2D_ScheduleSubPlaneVisible(work, 0x14);
    *(vu16 *)REG_DB_BLDCNT_ADDR = 0;
}

static void PokemonTradeDemoCommon_StateMessage(PokemonTradeWork *work) {
    if (work->timer == 10) {
        PokemonTradeDemoCommon_ShowMessage(work);
    }
    if (work->sentPkmReturns == 0 && work->timer == 6) {
        VecFx32 pos;

        MultiCellSprite_GetPosition(work->multiCellSprite[0], &pos);
        MultiCellSprite_SetPosition(work->multiCellSprite[2], &pos);
        MultiCellSprite_Show(work->multiCellSprite[2]);
        MultiCellSprite_Hide(work->multiCellSprite[0]);
        MultiCellSprite_ResumeAnimation(work->multiCellSprite[2]);
        work->multiCellSpriteMoves[0]->multiCellSprite = work->multiCellSprite[2];
    }
    if (work->timer > 200 && PokemonTradeSave_IsMessagePrintDone(work)) {
        PokemonTradeSave_CloseMessageWindowClear(work);
        if (work->sentPkmReturns == 0) {
            PokemonTrade3D_DeleteMultiCellSpriteSlot(work, 0);
            work->multiCellSprite[0] = work->multiCellSprite[2];
            work->multiCellSprite[2] = NULL;
        }
        if (work->multiCellSpriteMoves[0] != NULL) {
            GFL_HeapFree(work->multiCellSpriteMoves[0]);
            work->multiCellSpriteMoves[0] = NULL;
        }
        PokemonTrade_SetState(work, PokemonTradeDemoUp_Start);
    }
    TradeMultiCellSpriteMove_Update(work->multiCellSpriteMoves[0], work);
}

void PokemonTradeDemo_Finish(PokemonTradeWork *work) {
    PokemonTradeDemoCommon_FreeSprite(work);
    PokemonTrade3D_ExitParticleManager(work->work3D, 6);
    PokemonTrade3D_FreeParticleResources(work->work3D);
    GFL_HeapFree(work->work3D);
    work->work3D = NULL;
    PokemonTrade_SetState(work, PokemonTradeSave_ResetCellActorAndBeginEvent);
}

static void PokemonTradeDemoCommon_FollowPath0(SPLEmitter *emitter, u32 type) {
    PokemonTradeWork *work;

    if (type != 0 && emitter != NULL) {
        work = ParticleEmitter_GetUserData(emitter);
        if (work->work3D->emitterPaths[0] != NULL) {
            VecFx32 pos = { 0, 0, 0 };

            GFL_G3DCurveGetNowTranslation(work->work3D->emitterPaths[0], &pos);
            ParticleEmitter_SetPosition(emitter, &pos);
        }
    }
}

void PokemonTradeDemo_InitEmitter0(SPLEmitter *emitter) {
    ParticleEmitter_SetUserData(emitter, Particle_GetCallbackParam());
    ParticleEmitter_SetUpdateCallback(emitter, PokemonTradeDemoCommon_FollowPath0);
}

static void PokemonTradeDemoCommon_FollowPath1(SPLEmitter *emitter, u32 type) {
    PokemonTradeWork *work;

    if (type != 0 && emitter != NULL) {
        work = ParticleEmitter_GetUserData(emitter);
        if (work->work3D->emitterPaths[1] != NULL) {
            VecFx32 pos = { 0, 0, 0 };

            GFL_G3DCurveGetNowTranslation(work->work3D->emitterPaths[1], &pos);
            ParticleEmitter_SetPosition(emitter, &pos);
        }
    }
}

void PokemonTradeDemo_InitEmitter1(SPLEmitter *emitter) {
    ParticleEmitter_SetUserData(emitter, Particle_GetCallbackParam());
    ParticleEmitter_SetUpdateCallback(emitter, PokemonTradeDemoCommon_FollowPath1);
}

void PokemonTradeDemoCommon_Start(PokemonTradeWork *work) {
    VecFx32 pos;

    PokemonTradeDemoCommon_StartBgmTimer(work);
    work->demoAnimDone = 1;
    MultiCellSprite_SetAnimation(work->multiCellSprite[0], 0);
    if (work->type == TRADE_TYPE_GTS_DEPOSIT) {
        pos = sTradeDemoCommonPositionEnd;
        MultiCellSprite_SetPosition(work->multiCellSprite[0], &pos);
    }
    PokemonTradeDemo_SetTimer(work, 0);
    PokemonTrade_SetState(work, PokemonTradeDemoCommon_StateWaitDemo);
}
