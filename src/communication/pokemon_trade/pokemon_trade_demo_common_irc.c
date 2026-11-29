#include "types.h"
#include "communication/pokemon_trade/pokemon_trade_irc_demo.h"
#include "communication/pokemon_trade/pokemon_trade_local.h"
#include "constants/arc.h"
#include "constants/pokemon.h"
#include "gfl/archive/archive_arc_tool.h"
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

// pokemontrade_demo_common.c as the ROM's string has it, the part of the IR trade's demo that its steps share. Overlay
// 193's trade demos are built from the same template; this overlay's copy is the file's first half, and
// pokemontrade_ircdemo.c is the second. Names are descriptive guesses. Overlay 193 also embeds
// "pokemontrade_demo_common.c", for a file of other code (src/ov193/pokemontrade_demo_common.c), and the build can't
// link two files of one name, so this one is named _irc after its overlay's other file

static const VecFx32 sIrcDemoPositionSecond = { 0, -0x17000, -0xa000 };
static const VecFx32 sIrcDemoPositionEnd = { 0, -0x17000, 0xa000 };
static const VecFx32 sIrcDemoPositionFirst = { 0, -0x17000, 0xa000 };

static void PokemonTradeIrcDemo_UpdateFade(TradeFade *fade);
static void PokemonTradeIrcDemo_InitSide(PokemonTradeWork *wk, u8 *ownedByPlayer, u8 *noBounce, PlayerInfo *player,
                                         BOOL partner);
static void PokemonTradeIrcDemo_FreeSprite(PokemonTradeWork *wk);
static void PokemonTradeIrcDemo_StartBgmTimer(PokemonTradeWork *wk);
static void PokemonTradeIrcDemo_StateWaitDemo(PokemonTradeWork *wk);
static void PokemonTradeIrcDemo_StateWaitSync(PokemonTradeWork *wk);
static void PokemonTradeIrcDemo_StateSetUpMoves(PokemonTradeWork *wk);
static void PokemonTradeIrcDemo_StateMoves(PokemonTradeWork *wk);
static void PokemonTradeIrcDemo_ShowMessage(PokemonTradeWork *wk);
static void PokemonTradeIrcDemo_StateMessage(PokemonTradeWork *wk);

// The hops of a Pokémon's sprite, as offsets from its place: one hop of 18 frames, the same three frames later, or
// two of 40
static VecFx32 sIrcDemoHopPath[18] = {
    { 0, 0, 0 },     { 0, 15901, 0 }, { 0, 30720, 0 }, { 0, 43444, 0 }, { 0, 53208, 0 }, { 0, 59346, 0 },
    { 0, 61440, 0 }, { 0, 59346, 0 }, { 0, 53208, 0 }, { 0, 43444, 0 }, { 0, 30720, 0 }, { 0, 15901, 0 },
    { 0, 0, 0 },     { 0, 0, 0 },     { 0, 0, 0 },     { 0, 0, 0 },     { 0, 0, 0 },     { 0, 0, 0 },
};

static VecFx32 sIrcDemoDelayedHopPath[18] = {
    { 0, 0, 0 },     { 0, 0, 0 },     { 0, 0, 0 },     { 0, 0, 0 },     { 0, 15901, 0 }, { 0, 30720, 0 },
    { 0, 43444, 0 }, { 0, 53208, 0 }, { 0, 59346, 0 }, { 0, 61440, 0 }, { 0, 59346, 0 }, { 0, 53208, 0 },
    { 0, 43444, 0 }, { 0, 30720, 0 }, { 0, 15901, 0 }, { 0, 0, 0 },     { 0, 0, 0 },     { 0, 0, 0 },
};

static VecFx32 sIrcDemoLongHopPath[40] = {
    { 0, 0, 0 },     { 0, 10601, 0 }, { 0, 20480, 0 }, { 0, 28963, 0 }, { 0, 35472, 0 }, { 0, 39564, 0 },
    { 0, 40960, 0 }, { 0, 39564, 0 }, { 0, 35472, 0 }, { 0, 28963, 0 }, { 0, 20480, 0 }, { 0, 10601, 0 },
    { 0, 0, 0 },     { 0, 0, 0 },     { 0, 10601, 0 }, { 0, 20480, 0 }, { 0, 28963, 0 }, { 0, 35472, 0 },
    { 0, 39564, 0 }, { 0, 40960, 0 }, { 0, 39564, 0 }, { 0, 35472, 0 }, { 0, 28963, 0 }, { 0, 20480, 0 },
    { 0, 10601, 0 }, { 0, 0, 0 },     { 0, 0, 0 },     { 0, 10601, 0 }, { 0, 20480, 0 }, { 0, 28963, 0 },
    { 0, 35472, 0 }, { 0, 39564, 0 }, { 0, 40960, 0 }, { 0, 39564, 0 }, { 0, 35472, 0 }, { 0, 28963, 0 },
    { 0, 20480, 0 }, { 0, 10601, 0 }, { 0, 0, 0 },     { 0, 0, 0 },
};

// The path that the sprites follow in the other scenes, which they fill
static VecFx32 sIrcDemoScenePath[20];

static void PokemonTradeIrcDemo_UpdateFade(TradeFade *fade) {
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

static void PokemonTradeIrcDemo_InitSide(PokemonTradeWork *wk, u8 *ownedByPlayer, u8 *noBounce, PlayerInfo *player,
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

void PokemonTradeIrcDemo_ShowActor(PokemonTradeWork *wk) {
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

void PokemonTradeIrcDemo_LoadResources(PokemonTradeWork *wk) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEMONTRADE_DEMO, wk->heapId);

    wk->objResource[TRADE_OBJRES_CHAR_DEMO] =
        CellActorSystem_LoadChars(arc, 2, FALSE, CELL_ACTOR_VRAM_MAIN, wk->heapId);
    wk->objResource[TRADE_OBJRES_PLTT_DEMO] =
        CellActorSystem_LoadPlttRange(arc, 3, CELL_ACTOR_VRAM_MAIN, 0xe0, 0, 1, wk->heapId);
    wk->objResource[TRADE_OBJRES_CELL_DEMO] = CellActorSystem_LoadCellAnims(arc, 1, 0, wk->heapId);
    GFL_ArcToolFree(arc);
    wk->work3D->actor = NULL;
}

static void PokemonTradeIrcDemo_FreeSprite(PokemonTradeWork *wk) {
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

int PokemonTradeIrcDemo_Frames(int frame) {
    return frame;
}

void PokemonTradeIrcDemo_SetTimer(PokemonTradeWork *wk, int timer) {
    wk->timer = timer;
}

static void PokemonTradeIrcDemo_StartBgmTimer(PokemonTradeWork *wk) {
    wk->bgmTimer = 1;
}

static void PokemonTradeIrcDemo_StateWaitDemo(PokemonTradeWork *wk) {
    PokemonTrade3D_FadeTexturePalette(wk);
    if (wk->demoAnimDone == 1) {
        PokemonTradeIrcDemo_InitSide(wk, &wk->sentPkmReturns, &wk->sentPkmNoBounce, wk->partnerInfo, TRUE);
        PokemonTradeIrcDemo_InitSide(wk, &wk->recvPkmReturns, &wk->recvPkmNoBounce[0], wk->myInfo, FALSE);
        PokemonTrade3D_RemoveCurrentUnit(wk);
        if (PokemonTrade_IsNetwork(wk)) {
            NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x11, 8);
            PokemonTrade_SetState(wk, PokemonTradeIrcDemo_StateWaitSync);
        } else {
            PokemonTrade_SetState(wk, PokemonTradeIrcDemo_StateSetUpMoves);
        }
    }
}

static void PokemonTradeIrcDemo_StateWaitSync(PokemonTradeWork *wk) {
    if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0x11, 8)) {
        PokemonTrade_SetState(wk, PokemonTradeIrcDemo_StateSetUpMoves);
    }
}

static void PokemonTradeIrcDemo_StateSetUpMoves(PokemonTradeWork *wk) {
    VecFx32 first;
    VecFx32 second;

    PokemonTradeIrcDemo_SetTimer(wk, 0);
    wk->fade = GFL_HeapAllocate(wk->heapId, sizeof(TradeFade), TRUE, "pokemontrade_demo_common.c", 246);
    wk->fade->frames = PokemonTradeIrcDemo_Frames(14);
    wk->fade->frame = 0;
    wk->fade->start = 0;
    wk->fade->end = -16;
    first = sIrcDemoPositionFirst;
    TradeMultiCellSpriteMove_Free(wk->multiCellSpriteMoves[0]);
    wk->multiCellSpriteMoves[0] =
        TradeMultiCellSpriteMove_Create(wk->multiCellSprite[0], PokemonTradeIrcDemo_Frames(42), &first, wk->heapId);
    second = sIrcDemoPositionSecond;
    TradeMultiCellSpriteMove_Free(wk->multiCellSpriteMoves[1]);
    wk->multiCellSpriteMoves[1] =
        TradeMultiCellSpriteMove_Create(wk->multiCellSprite[1], PokemonTradeIrcDemo_Frames(84), &second, wk->heapId);
    MultiCellSprite_SetAnimationEndCallback(wk->multiCellSprite[0], (u32)wk,
                                            (MultiCellSpriteAnimationCallback)TradeMultiCellSpriteMove_StopAnimation,
                                            TRUE);
    MultiCellSprite_StartFade(wk->multiCellSprite[1], 0, 16, (s8)(PokemonTradeIrcDemo_Frames(14) / 16), 0);
    PokemonTradeSave_CloseMessageWindow(wk);
    GFL_BGSystemResetStdPalette(1, 0);
    GFL_BGSystemResetStdPalette(5, 0);
    PokemonTradeIrcDemo_SetTimer(wk, 0);
    PokemonTrade_SetState(wk, PokemonTradeIrcDemo_StateMoves);
}

static void PokemonTradeIrcDemo_StateMoves(PokemonTradeWork *wk) {
    PokemonTradeIrcDemo_UpdateFade(wk->fade);
    TradeMultiCellSpriteMove_Update(wk->multiCellSpriteMoves[0], wk);
    TradeMultiCellSpriteMove_Update(wk->multiCellSpriteMoves[1], wk);
    if (wk->timer > PokemonTradeIrcDemo_Frames(42)) {
        PartyPkm *pkm;

        PokemonTrade2D_ScheduleMainPlaneVisible(wk, 0x11);
        PokemonTrade2D_ScheduleSubPlaneVisible(wk, 0);
        PokemonTrade2D_DeleteAllOfferIconActors(wk);
        PokemonTrade2D_DeleteAllBoxIcons(wk);
        PokemonTradeSave_DeleteOfferListWindows(wk);
        PokemonTradeIrcDemo_SetTimer(wk, 0);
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
                wk->multiCellSpriteMoves[0] = TradeMultiCellSpriteMove_CreateWithPath(wk->multiCellSprite[0], 20, &pos,
                                                                                      sIrcDemoScenePath, wk->heapId);
            } else {
                wk->multiCellSpriteMoves[0] = TradeMultiCellSpriteMove_CreateWithPath(wk->multiCellSprite[0], 18, &pos,
                                                                                      sIrcDemoHopPath, wk->heapId);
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
                wk->multiCellSpriteMoves[0] = TradeMultiCellSpriteMove_CreateWithPath(wk->multiCellSprite[0], 20, &pos,
                                                                                      sIrcDemoScenePath, wk->heapId);
            } else {
                wk->multiCellSpriteMoves[0] = TradeMultiCellSpriteMove_CreateWithPath(wk->multiCellSprite[0], 40, &pos,
                                                                                      sIrcDemoLongHopPath, wk->heapId);
            }
        }
        PokemonTrade_SetState(wk, PokemonTradeIrcDemo_StateMessage);
    }
}

static void PokemonTradeIrcDemo_ShowMessage(PokemonTradeWork *wk) {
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

static void PokemonTradeIrcDemo_StateMessage(PokemonTradeWork *wk) {
    if (wk->timer == 10) {
        PokemonTradeIrcDemo_ShowMessage(wk);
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
        PokemonTrade_SetState(wk, PokemonTradeIrcDemo_Init);
    }
    TradeMultiCellSpriteMove_Update(wk->multiCellSpriteMoves[0], wk);
}

void PokemonTradeIrcDemo_Finish(PokemonTradeWork *wk) {
    PokemonTradeIrcDemo_FreeSprite(wk);
    PokemonTrade3D_ExitParticleManager(wk->work3D, 6);
    PokemonTrade3D_FreeParticleResources(wk->work3D);
    GFL_HeapFree(wk->work3D);
    wk->work3D = NULL;
    PokemonTrade_SetState(wk, PokemonTradeSave_ResetCellActorAndBeginEvent);
}

// Shows a sprite still, in front of the scene, and scales it by its size
void PokemonTradeIrcDemo_ShowSprite(MULTI_CELL_SPRITE *multiCellSprite, PokemonTradeWork *wk) {
    VecFx32 pos;

    MultiCellSprite_SetAlpha(multiCellSprite, 31);
    MultiCellSprite_Show(multiCellSprite);
    pos.x = 0;
    pos.y = FX32_CONST(-23);
    pos.z = FX32_CONST(10);
    MultiCellSprite_SetPosition(multiCellSprite, &pos);
    MultiCellSprite_PauseAnimation(multiCellSprite);
    MultiCellSprite_SetScale(multiCellSprite, &wk->work3D->ircSpriteSizes[0]);
    MultiCellSprite_StartFade(multiCellSprite, 16, 16, 0, 0x7fff);
}

// Plays the voice of the other machine's Pokémon and makes a sprite hop or bounce where it is
void PokemonTradeIrcDemo_StartMove(PokemonTradeWork *wk, int index) {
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
            wk->multiCellSpriteMoves[3] = TradeMultiCellSpriteMove_CreateWithPath(wk->multiCellSprite[index], 20, &pos,
                                                                                  sIrcDemoScenePath, wk->heapId);
        } else {
            wk->multiCellSpriteMoves[3] = TradeMultiCellSpriteMove_CreateWithPath(wk->multiCellSprite[index], 40, &pos,
                                                                                  sIrcDemoLongHopPath, wk->heapId);
        }
    } else {
        u32 pair[4] = { 2, 3, 0, 1 };
        MULTI_CELL_SPRITE *target = wk->multiCellSprite[pair[index]];

        MultiCellSprite_GetPosition(wk->multiCellSprite[index], &pos);
        TradeMultiCellSpriteMove_Free(wk->multiCellSpriteMoves[3]);
        if (wk->recvPkmNoBounce[0] != 0) {
            wk->multiCellSpriteMoves[3] =
                TradeMultiCellSpriteMove_CreateWithPath(target, 20, &pos, sIrcDemoScenePath, wk->heapId);
        } else {
            wk->multiCellSpriteMoves[3] =
                TradeMultiCellSpriteMove_CreateWithPath(target, 18, &pos, sIrcDemoDelayedHopPath, wk->heapId);
        }
    }
}

void PokemonTradeIrcDemo_Start(PokemonTradeWork *wk) {
    PokemonTradeIrcDemo_StartBgmTimer(wk);
    wk->demoAnimDone = TRUE;
    MultiCellSprite_SetAnimation(wk->multiCellSprite[0], 0);
    MultiCellSprite_PauseAnimation(wk->multiCellSprite[0]);
    if (wk->type == TRADE_TYPE_IRCDEMO) {
        VecFx32 pos = sIrcDemoPositionEnd;

        MultiCellSprite_SetPosition(wk->multiCellSprite[0], &pos);
    }
    PokemonTradeIrcDemo_SetTimer(wk, 0);
    PokemonTrade_SetState(wk, PokemonTradeIrcDemo_StateWaitDemo);
}
