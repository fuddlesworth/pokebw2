// The ROM names this file pokemontrade_nego.c.
#include "types.h"
#include "app/ui/ui_touch_bar.h"
#include "communication/pokemon_trade/pokemon_trade_2d.h"
#include "communication/pokemon_trade/pokemon_trade_3d.h"
#include "communication/pokemon_trade/pokemon_trade_local.h"
#include "communication/pokemon_trade/pokemon_trade_message.h"
#include "communication/pokemon_trade/pokemon_trade_negotiation.h"
#include "communication/pokemon_trade/pokemon_trade_proc.h"
#include "communication/pokemon_trade/pokemon_trade_touch_bar.h"
#include "constants/arc.h"
#include "constants/pokemon.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_handle.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "pml/pml_item.h"
#include "pml/pml_pokemon_party.h"
#include "system/game/game_data.h"
#include "system/player/player_mail.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_box.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_wipe.h"
#include "system/ui/ui_word_set.h"
#include "text/system/pokemon_trade.h"
#include "wifi/device/device_dwc_wrapper.h"
#include "wifi/device/device_dwc_wrapper_common.h"
#include "wifi/device/device_nhttp_wrapper.h"

// Negotiating a trade: each player offers up to three Pokémon and chooses one of the other's, and a trade over the
// Wi-Fi Club checks the chosen Pokémon with the server first

// The message with the trainer name that a Pokémon gets when the server finds it invalid, which is the version's
#ifdef BLACK2
#define MESSAGE_INVALID_PKM_TRAINER 25
#else
#define MESSAGE_INVALID_PKM_TRAINER 24
#endif

static void PokemonTrade_SetSyncRange(NetHandle *handle, u32 timing, PokemonTradeWork *wk);
static void PokemonTrade_UpdatePickedIcon(PokemonTradeWork *wk);
static BOOL PokemonTrade_TickWifiTimer(PokemonTradeWork *wk);
static int PokemonTradeNegotiation_CountOwnOffers(PokemonTradeWork *wk);
static int PokemonTradeNegotiation_AddOffer(PokemonTradeWork *wk, int side, int slot, int box, PartyPkm *pkm);
static void PokemonTradeNegotiation_StepQuitMenuChoice(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepOpenQuitMenu(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepWaitSync25(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepSendSync25(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepWaitKeyAfterReplies(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepResolveReplies(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepSendReply(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepWaitReplySync(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepSendCancelReply(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepWaitCancelSync(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepShowWaitMessageA(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepShowWaitMessageB(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepConfirmMenuChoice(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepOpenConfirmMenu(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepResolveConfirm(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepSendConfirm(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepBeginConfirm(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_ShowOfferSummary(PokemonTradeWork *wk, int index);
static BOOL PokemonTradeNegotiation_PollOfferCursorKeys(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepReturnFromSummary(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepWaitSelectionDelay(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepBrowseOffers(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepOpenSummaryFromBrowse(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepOfferActionChoice(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepOpenOfferActionMenu(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepSendOfferMon(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepSendOfferIndex(PokemonTradeWork *wk);
static BOOL PokemonTradeNegotiation_TrySelectOffer(PokemonTradeWork *wk, int index);
static void PokemonTradeNegotiation_StepRebuildSceneAfterWipe(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepWaitMessageThenWipe(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepSendDeclineConfirm(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepBeginDeclineConfirm(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepDeclineMenuChoice(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepOpenDeclineMenu(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepBrowseOffersMain(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepWaitInputAfterMessage(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepShowNoOfferMessage(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_SetupWindowRegsOffers(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepWaitWipeBrowse(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepBuildBrowseScene(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepWaitWipeToBrowse(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepWipeToBrowse(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepSendReady(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepWaitReadySync(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepSendCheckResult(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_AbortHttpRequest(void *work, int code, int type, int error);
static void PokemonTradeNegotiation_StepPollMonCheck(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepStartMonCheck(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepRetryMonCheck(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepBeginMonCheckWipe(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepResolveFinalAgree(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepSendFinalAgree(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepSendFinalReady(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepWaitMessageThenContinue(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepBeginFinalReady(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepFinalAgreeMenuChoice(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepOpenFinalAgreeMenu(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepWaitFinalMessage(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepBeginFinalWait(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepCancelMenuChoice(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepOpenCancelMenu(PokemonTradeWork *wk);
static void PokemonTradeNegotiation_StepWaitTouchRelease(PokemonTradeWork *wk);
static BOOL PokemonTradeNegotiation_SendOfferMon(PokemonTradeWork *wk, PartyPkm *pkm, int command);

// The six Pokémon on the screen, the three of each player
static TouchRect sNegotiationPkmRects[] = {
    { 0x18, 0x44, 0x08, 0x78 }, { 0x48, 0x74, 0x08, 0x78 }, { 0x78, 0xa4, 0x08, 0x78 }, { 0x18, 0x44, 0x88, 0xf8 },
    { 0x48, 0x74, 0x88, 0xf8 }, { 0x78, 0xa4, 0x88, 0xf8 }, { TOUCH_RECT_END },
};

static void PokemonTrade_SetSyncRange(NetHandle *handle, u32 timing, PokemonTradeWork *wk) {
    if (PokemonTrade_IsNetwork(wk)) {
        NetHandle_SendTimingPair(handle, timing, 8);
    }
}

static void PokemonTrade_UpdatePickedIcon(PokemonTradeWork *wk) {
    if (GCTX_HIDIsUsingTouch()) {
        PokemonTrade2D_MovePickedIconActor(wk, -1);
    } else if (wk->cursor != -1) {
        PokemonTrade2D_MovePickedIconActor(wk, wk->cursor);
    }
}

BOOL PokemonTrade_CanTradeMon(PokemonTradeWork *wk, BoxPkm *pkm) {
    // The fields of a Pokémon that keep it from a negotiated trade
    static const u32 sBlockedFields[] = {
        0x69, 0x6a, 0x6b, 0x6c, 0x33, 0x34, 0x2c, 0x2f, 0x30, 0x31, 0x32, 0x66, 0x67, 0x68, 0x2e,
    };
    u32 species;
    BOOL wasEncrypted;
    BOOL found;
    u32 i = 0;
    species = PML_PkmGetParam(pkm, PKM_PARAM_SPECIES, NULL);
    if (wk->type == TRADE_TYPE_GTS_NEGOTIATION) {
        wasEncrypted = PML_PkmDecrypt(pkm);
        for (; i < NELEMS(sBlockedFields); i++) {
            found = PML_PkmGetParam(pkm, sBlockedFields[i], NULL);
            if (found == TRUE) {
                break;
            }
        }
        PML_PkmReEncrypt(pkm, wasEncrypted);
        if (found) {
            return TRUE;
        }
        if (PML_PkmIsLegendNational(species)) {
            return TRUE;
        }
        if (hasPokemonChangedForm(pkm)) {
            return TRUE;
        }
    }
    return FALSE;
}

static BOOL PokemonTrade_TickWifiTimer(PokemonTradeWork *wk) {
    if (wk->waitTimer != 0) {
        if (PokemonTrade_IsWifiMode(wk)) {
            wk->waitTimer--;
        } else {
            wk->waitTimer = 0;
        }
    }
    if (wk->waitTimer == 0) {
        return TRUE;
    }
    return FALSE;
}

void PokemonTradeNegotiation_FreeOfferMons(PokemonTradeWork *wk) {
    int side, i;
    for (side = 0; side < 2; side++) {
        for (i = 0; i < 3; i++) {
            if (wk->negotiationPkm[side][i] != NULL) {
                GFL_HeapFree(wk->negotiationPkm[side][i]);
                wk->negotiationPkm[side][i] = NULL;
            }
        }
    }
}

void PokemonTradeNegotiation_ClearOfferSlots(PokemonTradeWork *wk) {
    int side, i;
    for (side = 0; side < 2; side++) {
        for (i = 0; i < 3; i++) {
            wk->negotiationSlot[side][i] = -1;
            wk->negotiationBox[side][i] = -1;
            if (wk->negotiationPkm[side][i] != NULL) {
                MI_CpuFill8(wk->negotiationPkm[side][i], 0, PokemonParty_GetPkmRawSize());
            }
        }
    }
}

// The number of Pokémon this player offers
static int PokemonTradeNegotiation_CountOwnOffers(PokemonTradeWork *wk) {
    int i;
    int count = 0;
    for (i = 0; i < 3; i++) {
        if (wk->negotiationSlot[0][i] != -1 && wk->negotiationBox[0][i] != -1) {
            count++;
        }
    }
    return count;
}

BOOL PokemonTradeNegotiation_CheckCancelTouch(PokemonTradeWork *wk) {
    if (wk->type == TRADE_TYPE_GTS_NEGOTIATION) {
        if (wk->menuWin == NULL) {
            PokemonTradeSave_OpenTaskMenuWindow(wk, PokemonTrade_Text_LogOut);
        }
        if (PokemonTradeSave_IsTouchOutsideArea(wk)) {
            PokemonTrade_ClearNetAutoExit(wk);
            PokemonTrade_SetState(wk, PokemonTrade_FadeOutToEnd);
            return TRUE;
        }
    }
    return FALSE;
}

void PokemonTradeNegotiation_CloseCancelMenu(PokemonTradeWork *wk, u32 showActor, u32 showButton) {
    if (wk->type == TRADE_TYPE_GTS_NEGOTIATION) {
        PokemonTradeSave_CloseTaskMenuWindow(wk, showActor, showButton);
    }
}

BOOL PokemonTradeNegotiation_CanConfirmOffers(PokemonTradeWork *wk) {
    BoxSaveAccessor *boxes = GameData_GetBoxSaveAccessor(wk->gameData);
    int offered = PokemonTradeNegotiation_CountOwnOffers(wk);
    int count = PokemonParty_GetPkmCount(GameData_GetParty(wk->gameData)) + howManyTotalPokesAreInBoxes(boxes);
    if (count == 2 && offered >= 1) {
        return TRUE;
    }
    if (count > 2 && offered >= 2) {
        return TRUE;
    }
    return FALSE;
}

BOOL PokemonTradeNegotiation_HasOffer(PokemonTradeWork *wk) {
    int i;
    if (PokemonTrade_IsNegotiationType(wk)) {
        for (i = 0; i < 3; i++) {
            if (wk->negotiationSlot[0][i] != -1 && wk->negotiationBox[0][i] != -1) {
                return TRUE;
            }
        }
    } else if (wk->selectSlot != -1 && wk->selectBox != -1) {
        return TRUE;
    }
    return FALSE;
}

int PokemonTradeNegotiation_FindOfferIndex(PokemonTradeWork *wk, int box, int slot) {
    int i;
    for (i = 0; i < 3; i++) {
        if (slot == wk->negotiationSlot[0][i] && box == wk->negotiationBox[0][i]) {
            return i;
        }
    }
    return -1;
}

void PokemonTradeNegotiation_StoreRemoteOffer(PokemonTradeWork *wk, int index, PartyPkm *pkm) {
    wk->negotiationSlot[1][index] = index;
    wk->negotiationBox[1][index] = index;
    if (wk->negotiationPkm[1][index] == NULL) {
        wk->negotiationPkm[1][index] =
            GFL_HeapAllocate(wk->heapId, PokemonParty_GetPkmRawSize(), TRUE, "pokemontrade_nego.c", 293);
    }
    MI_CpuCopy8(pkm, wk->negotiationPkm[1][index], PokemonParty_GetPkmRawSize());
}

// The free place among a side's offers for a Pokémon, or -1 if it is offered already
int PokemonTradeNegotiation_FindFreeOfferIndex(PokemonTradeWork *wk, int side, int slot, int box) {
    int i;
    for (i = 0; i < 3; i++) {
        if (slot == wk->negotiationSlot[side][i] && box == wk->negotiationBox[side][i]) {
            return -1;
        }
    }
    for (i = 0; i < 3; i++) {
        if (wk->negotiationSlot[side][i] == -1) {
            return i;
        }
    }
    return 2;
}

static int PokemonTradeNegotiation_AddOffer(PokemonTradeWork *wk, int side, int slot, int box, PartyPkm *pkm) {
    int i;
    for (i = 0; i < 3; i++) {
        if (slot == wk->negotiationSlot[side][i] && box == wk->negotiationBox[side][i]) {
            return -1;
        }
    }
    for (i = 0; i < 3; i++) {
        if (wk->negotiationSlot[side][i] == -1 || i == 2) {
            wk->negotiationSlot[side][i] = slot;
            wk->negotiationBox[side][i] = box;
            if (wk->negotiationPkm[side][i] == NULL) {
                wk->negotiationPkm[side][i] =
                    GFL_HeapAllocate(wk->heapId, PokemonParty_GetPkmRawSize(), TRUE, "pokemontrade_nego.c", 335);
            }
            MI_CpuCopy8(pkm, wk->negotiationPkm[side][i], PokemonParty_GetPkmRawSize());
            PokemonTradeNegotiation_ShowOfferSlotMon(wk, side, pkm);
            return i;
        }
    }
    return -1;
}

void PokemonTradeNegotiation_RemoveOffer(PokemonTradeWork *wk, int side, int index) {
    wk->negotiationSlot[side][index] = -1;
    wk->negotiationBox[side][index] = -1;
    if (wk->negotiationPkm[side][index] != NULL) {
        GFL_HeapFree(wk->negotiationPkm[side][index]);
    }
    wk->negotiationPkm[side][index] = NULL;
}

void PokemonTradeNegotiation_RegisterIconResources(PokemonTradeWork *wk, u32 vram) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(7, wk->heapId);
    u16 offset = vram == 1 ? 0x60 : 0;
    wk->objResource[TRADE_OBJRES_PLTT_NEGOTIATION] =
        CellActorSystem_LoadPlttEx(arc, PokemonIcon_GetPaletteFile(), vram, offset, wk->heapId);
    wk->objResource[TRADE_OBJRES_CELL_NEGOTIATION] =
        CellActorSystem_LoadCellAnims(arc, PokemonIcon_GetCellFile_Sub(), getOBJTileMapping_MainEng(), wk->heapId);
    GFL_ArcToolFree(arc);
}

void PokemonTradeNegotiation_ReleaseIconResources(PokemonTradeWork *wk) {
    if (wk->objResource[TRADE_OBJRES_PLTT_NEGOTIATION] != 0) {
        CellActorSystem_FreePltt(wk->objResource[TRADE_OBJRES_PLTT_NEGOTIATION]);
        wk->objResource[TRADE_OBJRES_PLTT_NEGOTIATION] = 0;
    }
    if (wk->objResource[TRADE_OBJRES_CELL_NEGOTIATION] != 0) {
        CellActorSystem_FreeCellAnims(wk->objResource[TRADE_OBJRES_CELL_NEGOTIATION]);
        wk->objResource[TRADE_OBJRES_CELL_NEGOTIATION] = 0;
    }
}

BOOL PokemonTradeNegotiation_AddSelectedAsOffer(PokemonTradeWork *wk, int slot, int box) {
    PartyPkm *pkm;
    int index;
    NetHandle_GetOwn();
    pkm = PokemonTrade_CopyPartyPkm(wk->boxes, wk->selectBox, wk->selectSlot, wk);
    if (PokemonTrade_IsNetwork(wk)) {
        u32 i = 0;
        index = PokemonTradeNegotiation_AddOffer(wk, 0, slot, box, pkm);
        if (index != -1) {
            if (!PokemonTradeNegotiation_SendOfferMon(wk, wk->negotiationPkm[0][index],
                                                      TRADE_NET_COMMAND_OFFER + index)) {
                PokemonTradeNegotiation_RemoveOffer(wk, 0, index);
                GFL_HeapFree(pkm);
                return FALSE;
            }
            // The data was printed here
            for (i = 0; i < PokemonParty_GetPkmRawSize(); i++) {
            }
        }
    } else {
        index = PokemonTradeNegotiation_AddOffer(wk, 0, slot, box, pkm);
    }
    if (index == -1) {
        GFL_HeapFree(pkm);
        return TRUE;
    }
    PokemonTrade2D_CreateOfferIconActor(wk, 0, index, pkm, 1, 0);
    GFL_HeapFree(pkm);
    return TRUE;
}

void PokemonTradeNegotiation_DrawPlayerNames(PokemonTradeWork *wk) {
    u32 xs[] = { 1, 17 };
    PlayerInfo *infos[2];
    BmpWin *window;
    int i;
    infos[0] = wk->myInfo;
    infos[1] = wk->partnerInfo;
    GFL_BGSystemLoadNCLRDefault(getUINarcIdx(), 31, 0, 0x1a0, 0x20, wk->heapId);
    if (wk->headerWindow != NULL) {
        BmpWindow_Free(wk->headerWindow);
        BmpWindow_Free(wk->nameWindow);
    }
    window = BmpWindow_CreateDynamic(3, 0, 0, 32, 2, 13, FALSE);
    wk->headerWindow = window;
    GFL_TextRndUpdateColorIndexLUT(14, 15, 0);
    if (wk->type == TRADE_TYPE_GTS_NEGOTIATION && wk->wantedLevel[0] != -1) {
        GFL_MessageDataLoadStringBuffer(wk->msgData, PokemonTrade_Text_TradeWanted, wk->drawString);
        GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(window), 8, 2, wk->drawString, wk->font);
        GFL_MessageDataLoadStringBuffer(wk->msgData, wk->wantedLevel[0] + PokemonTrade_Text_Any, wk->drawString);
        GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(window), 136, 2, wk->drawString, wk->font);
    }
    BmpWindow_FlushChar(window);
    BmpWindow_FlushMap(window);
    window = BmpWindow_CreateDynamic(3, 0, 3, 32, 8, 5, FALSE);
    wk->nameWindow = window;
    for (i = 0; i < 2; i++) {
        if (infos[i] != NULL) {
            int x;
            int msg;
            if (wk->type == TRADE_TYPE_GTS_NEGOTIATION && wk->wantedKind[i] != -1) {
                msg = PokemonTrade_Text_PokemonWants;
            } else {
                msg = PokemonTrade_Text_Empty_51;
            }
            GFL_TextRndUpdateColorIndexLUT(1, 2, 0);
            GFL_MessageDataLoadStringBuffer(wk->msgData, msg, wk->drawTemplate);
            copyVarForText(wk->wordSet, 0, infos[i]);
            GFL_WordSetFormatStringBuffer(wk->wordSet, wk->drawString, wk->drawTemplate);
            x = xs[i] * 8;
            GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(window), x, 2, wk->drawString, wk->font);
            if (wk->type == TRADE_TYPE_GTS_NEGOTIATION && wk->wantedKind[i] != -1) {
                GFL_TextRndUpdateColorIndexLUT(3, 4, 0);
                GFL_MessageDataLoadStringBuffer(wk->msgData, wk->wantedKind[i] + PokemonTrade_Text_AnyPokemon,
                                                wk->drawString);
                GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(window), x + 4, 34, wk->drawString, wk->font);
            }
        }
    }
    BmpWindow_FlushChar(window);
    BmpWindow_FlushMap(window);
    GFL_BGSystemQueueScriptLoad(3);
}

void PokemonTradeNegotiation_DrawOfferStatusLabel(PokemonTradeWork *wk, int side, u32 msg, BOOL force) {
    u32 xs[] = { 2, 19 };
    BmpWin *window;
    if (force ||
        (wk->statusLabels[side] != TRADE_STATUS_DRAWN && wk->showStatusLabels && PokemonTrade_IsNegotiationType(wk))) {
        if (wk->sideWindows[side] != NULL) {
            BmpWindow_Free(wk->sideWindows[side]);
        }
        wk->sideWindows[side] = BmpWindow_CreateDynamic(3, xs[side], 16, 12, 2, 5, FALSE);
        window = wk->sideWindows[side];
        GFL_TextRndUpdateColorIndexLUT(5, 6, 0);
        msg += 115;
        GFL_MessageDataLoadStringBuffer(wk->msgData, msg, wk->drawString);
        GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(window), 0, 0, wk->drawString, wk->font);
        BmpWindow_FlushChar(window);
        BmpWindow_FlushMap(window);
        GFL_BGSystemQueueScriptLoad(3);
        wk->statusLabels[side] = TRADE_STATUS_DRAWN;
    }
}

void PokemonTradeNegotiation_DeleteHeaderWindows(PokemonTradeWork *wk) {
    if (wk->sideWindows[0] != NULL) {
        BmpWindow_ClearScreen(wk->sideWindows[0]);
        BmpWindow_Free(wk->sideWindows[0]);
        wk->sideWindows[0] = NULL;
    }
    if (wk->sideWindows[1] != NULL) {
        BmpWindow_ClearScreen(wk->sideWindows[1]);
        BmpWindow_Free(wk->sideWindows[1]);
        wk->sideWindows[1] = NULL;
    }
    if (wk->headerWindow != NULL) {
        BmpWindow_ClearScreen(wk->headerWindow);
        BmpWindow_Free(wk->headerWindow);
        wk->headerWindow = NULL;
    }
    if (wk->nameWindow != NULL) {
        BmpWindow_ClearScreen(wk->nameWindow);
        BmpWindow_Free(wk->nameWindow);
        wk->nameWindow = NULL;
    }
    GFL_BGSystemQueueScriptLoad(3);
}

static void PokemonTradeNegotiation_StepQuitMenuChoice(PokemonTradeWork *wk) {
    if (AppTaskMenu_IsFlashFinished(wk->menu)) {
        u8 choice = AppTaskMenu_GetCursorPosition(wk->menu);
        PokemonTradeSave_CloseTaskMenu(wk);
        PokemonTradeSave_CloseMessageWindowClear(wk);
        wk->menu = NULL;
        switch (choice) {
        case 0:
            GFL_WipeSet(WIPE_MODE_MAIN, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, wk->heapId);
            PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepOpenSummaryFromBrowse);
            break;
        case 1:
            PokemonTrade_ResetTouchbarBackButton(wk);
            PokemonTradeNegotiation_SetupWindowRegsOffers(wk);
            PokemonTrade_UpdatePickedIcon(wk);
            PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepBrowseOffersMain);
            break;
        }
    }
}

static void PokemonTradeNegotiation_StepOpenQuitMenu(PokemonTradeWork *wk) {
    u32 items[] = { PokemonTrade_Text_Summary, PokemonTrade_Text_Cancel };
    PokemonTradeSave_OpenTaskMenu(wk, items, NELEMS(items));
    TouchBar_SetIconVisible(wk->touchBar, TOUCHBAR_ICON_RETURN, FALSE);
    PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepQuitMenuChoice);
}

static void PokemonTradeNegotiation_StepWaitSync25(PokemonTradeWork *wk) {
    NetHandle_GetOwn();
    if (PokemonTrade_IsNetwork(wk) && !NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0x19, 8)) {
        PokemonTradeNegotiation_CheckCancelTouch(wk);
        return;
    }
    PokemonTradeSave_CloseMessageWindowClear(wk);
    PokemonTradeNegotiation_CloseCancelMenu(wk, 0, 0);
    PokemonTrade_ResetTouchbarBackButton(wk);
    PokemonTrade_UpdatePickedIcon(wk);
    PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepBrowseOffersMain);
}

static void PokemonTradeNegotiation_StepSendSync25(PokemonTradeWork *wk) {
    NetHandle_GetOwn();
    if (PokemonTradeSave_IsMessagePrintDone(wk)) {
        PokemonTrade_SetSyncRange(NetHandle_GetOwn(), 0x19, wk);
        PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepWaitSync25);
    }
}

// After the message of why the trade can't go on, waits for a key or the screen before waiting for the other player
static void PokemonTradeNegotiation_StepWaitKeyAfterReplies(PokemonTradeWork *wk) {
    NetHandle_GetOwn();
    if (PokemonTradeSave_IsMessagePrintDone(wk) && (PokemonTrade_GetPressedKeys() || PokemonTrade_GetTouched())) {
        GFL_MessageDataLoadStringBuffer(wk->msgData, PokemonTrade_Text_AwaitingFriendsDecisionPlease, wk->stringBuffer);
        PokemonTradeSave_OpenMessageWindowTop(wk);
        PokemonTradeSave_ShowTimeIcon(wk);
        PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepSendSync25);
    }
}

static void PokemonTradeNegotiation_StepResolveReplies(PokemonTradeWork *wk) {
    int msg;
    int myId = PokemonTrade_GetMyNetId();
    int otherId = 1 - myId;
    int mine, other;
    if (!PokemonTradeSave_IsMessagePrintDone(wk) || !PokemonTrade_TickWifiTimer(wk)) {
        return;
    }
    if (PokemonTrade_IsNetwork(wk) && !NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0x1d, 8)) {
        PokemonTradeNegotiation_CheckCancelTouch(wk);
        return;
    }
    PokemonTradeNegotiation_CloseCancelMenu(wk, 0, 0);
    if (wk->command[myId] == TRADE_SELECT_NEGOTIATION_TRADE && wk->command[otherId] == TRADE_SELECT_NEGOTIATION_TRADE) {
        PokemonTrade_SetSyncRange(NetHandle_GetOwn(), 13, wk);
        PokemonTrade_SetState(wk, PokemonTrade_StepWaitCursorSync);
        return;
    }
    mine = wk->command[myId];
    other = wk->command[otherId];
    if (other == TRADE_SELECT_LAST_PKM) {
        msg = PokemonTrade_Text_TradeHasBeenCanceled;
    } else if (mine == TRADE_SELECT_LAST_PKM) {
        msg = PokemonTrade_Text_NeedPokemonGetThrough;
    } else if (other == TRADE_SELECT_BAD_PKM) {
        msg = PokemonTrade_Text_TherePokemonCannotTraded;
    } else if (mine == TRADE_SELECT_BAD_PKM) {
        msg = PokemonTrade_Text_TherePokemonCannotTraded_2;
    } else if (other == TRADE_SELECT_PARTNER_BAD_PKM) {
        msg = PokemonTrade_Text_TherePokemonCannotTraded_2;
    } else if (mine == TRADE_SELECT_PARTNER_BAD_PKM) {
        msg = PokemonTrade_Text_TherePokemonCannotTraded;
    } else if (other == TRADE_SELECT_MAIL_FULL) {
        msg = PokemonTrade_Text_TradeHasBeenCanceled;
    } else if (mine == TRADE_SELECT_MAIL_FULL) {
        msg = PokemonTrade_Text_OtherTrainerCannotReceive;
    } else if (other == TRADE_SELECT_NEGOTIATION_CANCEL) {
        msg = PokemonTrade_Text_OtherTrainerCanceledTrade_3;
    } else if (mine == TRADE_SELECT_NEGOTIATION_CANCEL) {
        msg = PokemonTrade_Text_TradeCanceledPleaseReselect;
    }
    GFL_MessageDataLoadStringBuffer(wk->msgData, msg, wk->stringBuffer);
    PokemonTradeSave_OpenMessageWindowTop(wk);
    wk->command[0] = TRADE_SELECT_NONE;
    wk->command[1] = TRADE_SELECT_NONE;
    PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepWaitKeyAfterReplies);
}

static void PokemonTradeNegotiation_StepSendReply(PokemonTradeWork *wk) {
    u8 command = TRADE_SELECT_NEGOTIATION_TRADE;
    if (PokemonTrade_IsSelfMonReady(wk)) {
        command = TRADE_SELECT_LAST_PKM;
    } else if (PokemonTrade_IsCurrentSideMonInvalid(wk)) {
        command = TRADE_SELECT_BAD_PKM;
    } else if (PokemonTrade_IsOtherSideMonInvalid(wk)) {
        command = TRADE_SELECT_PARTNER_BAD_PKM;
    } else if (PokemonTrade_IsMonTradeable(wk)) {
        command = TRADE_SELECT_MAIL_FULL;
    }
    if (GFL_NetSendCommand(NetHandle_GetOwn(), TRADE_NET_COMMAND_SELECT, 1, &command)) {
        PokemonTrade_SetSyncRange(NetHandle_GetOwn(), 0x1d, wk);
        PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepResolveReplies);
    }
}

static void PokemonTradeNegotiation_StepWaitReplySync(PokemonTradeWork *wk) {
    if (!PokemonTrade_IsNetwork(wk)) {
        wk->command[0] = TRADE_SELECT_NEGOTIATION_TRADE;
        wk->command[1] = TRADE_SELECT_NEGOTIATION_TRADE;
        PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepResolveReplies);
        return;
    }
    if (!NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0x1e, 8)) {
        PokemonTradeNegotiation_CheckCancelTouch(wk);
        return;
    }
    PokemonTradeNegotiation_CloseCancelMenu(wk, 0, 0);
    PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepSendReply);
}

static void PokemonTradeNegotiation_StepSendCancelReply(PokemonTradeWork *wk) {
    if (PokemonTrade_SendSelect(TRADE_SELECT_NEGOTIATION_CANCEL)) {
        PokemonTrade_SetSyncRange(NetHandle_GetOwn(), 0x1d, wk);
        PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepResolveReplies);
    }
}

static void PokemonTradeNegotiation_StepWaitCancelSync(PokemonTradeWork *wk) {
    if (!PokemonTrade_IsNetwork(wk)) {
        wk->command[0] = TRADE_SELECT_NEGOTIATION_CANCEL;
        wk->command[1] = TRADE_SELECT_NEGOTIATION_CANCEL;
        PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepResolveReplies);
        return;
    }
    if (!NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0x1e, 8)) {
        PokemonTradeNegotiation_CheckCancelTouch(wk);
        return;
    }
    PokemonTradeNegotiation_CloseCancelMenu(wk, 0, 0);
    PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepSendCancelReply);
}

static void PokemonTradeNegotiation_StepShowWaitMessageA(PokemonTradeWork *wk) {
    PokemonTrade_SetSyncRange(NetHandle_GetOwn(), 0x1e, wk);
    GFL_MessageDataLoadStringBuffer(wk->msgData, PokemonTrade_Text_AwaitingFriendsDecisionPlease, wk->stringBuffer);
    PokemonTradeSave_OpenMessageWindowTop(wk);
    PokemonTradeSave_ShowTimeIcon(wk);
    wk->waitTimer = 120;
    PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepWaitReplySync);
}

static void PokemonTradeNegotiation_StepShowWaitMessageB(PokemonTradeWork *wk) {
    PokemonTrade_SetSyncRange(NetHandle_GetOwn(), 0x1e, wk);
    GFL_MessageDataLoadStringBuffer(wk->msgData, PokemonTrade_Text_AwaitingFriendsDecisionPlease, wk->stringBuffer);
    PokemonTradeSave_OpenMessageWindowTop(wk);
    PokemonTradeSave_ShowTimeIcon(wk);
    wk->waitTimer = 120;
    PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepWaitCancelSync);
}

static void PokemonTradeNegotiation_StepConfirmMenuChoice(PokemonTradeWork *wk) {
    if (AppTaskMenu_IsFlashFinished(wk->menu)) {
        u8 choice = AppTaskMenu_GetCursorPosition(wk->menu);
        PokemonTradeSave_CloseTaskMenu(wk);
        PokemonTradeSave_CloseMessageWindowClear(wk);
        wk->menu = NULL;
        switch (choice) {
        case 0:
            PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepShowWaitMessageA);
            break;
        case 1:
            PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepShowWaitMessageB);
            break;
        }
    }
}

static void PokemonTradeNegotiation_StepOpenConfirmMenu(PokemonTradeWork *wk) {
    if (PokemonTradeSave_IsMessagePrintDone(wk)) {
        u32 items[] = { PokemonTrade_Text_Trade, PokemonTrade_Text_Cancel };
        PokemonTradeSave_OpenTaskMenu(wk, items, NELEMS(items));
        GFL_BGSystemSetEnabledBGsA(0x1f);
        TouchBar_SetIconVisible(wk->touchBar, TOUCHBAR_ICON_RETURN, FALSE);
        PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepConfirmMenuChoice);
    }
}

static void PokemonTradeNegotiation_StepResolveConfirm(PokemonTradeWork *wk) {
    int msg;
    int i;
    int myId = PokemonTrade_GetMyNetId();
    int otherId = 1 - myId;
    if (!PokemonTradeSave_IsMessagePrintDone(wk) || !PokemonTrade_TickWifiTimer(wk)) {
        return;
    }
    if (PokemonTrade_IsNetwork(wk) && !NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0x1c, 8)) {
        PokemonTradeNegotiation_CheckCancelTouch(wk);
        return;
    }
    PokemonTradeNegotiation_CloseCancelMenu(wk, 0, 0);
    if (wk->command[myId] == TRADE_SELECT_NEGOTIATION_CHOOSE &&
        wk->command[otherId] == TRADE_SELECT_NEGOTIATION_CHOOSE) {
        GFL_MessageDataLoadStringBuffer(wk->msgData, PokemonTrade_Text_OkTrade, wk->stringBufferTemplate);
        for (i = 0; i < 2; i++) {
            loadPokemonNicknameToStringBuffer(wk->wordSet, i, PokemonTrade_GetPkm(wk, i));
        }
        GFL_WordSetFormatStringBuffer(wk->wordSet, wk->stringBuffer, wk->stringBufferTemplate);
        PokemonTradeSave_OpenMessageWindowTop(wk);
        PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepOpenConfirmMenu);
        return;
    }
    if (wk->command[otherId] == TRADE_SELECT_NEGOTIATION_RESELECT) {
        wk->waitTimer = 120;
        msg = PokemonTrade_Text_OtherTrainerCanceledTrade_2;
        if (wk->type == TRADE_TYPE_GTS_NEGOTIATION && wk->checkCount >= 3) {
            PokemonTrade_ClearNetAutoExit(wk);
            PokemonTrade_SetState(wk, PokemonTrade_FadeOutToEnd);
            return;
        }
    } else if (wk->command[myId] == TRADE_SELECT_NEGOTIATION_RESELECT) {
        wk->waitTimer = 120;
        msg = PokemonTrade_Text_TradeCanceledPleaseSelect;
        if (wk->type == TRADE_TYPE_GTS_NEGOTIATION && wk->checkCount >= 3) {
            PokemonTrade_ClearNetAutoExit(wk);
            PokemonTrade_SetState(wk, PokemonTrade_FadeOutToEnd);
            return;
        }
    }
    GFL_MessageDataLoadStringBuffer(wk->msgData, msg, wk->stringBuffer);
    PokemonTradeSave_OpenMessageWindowTop(wk);
    wk->command[0] = TRADE_SELECT_NONE;
    wk->command[1] = TRADE_SELECT_NONE;
    if (PokemonTrade_IsNetwork(wk)) {
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x19, 8);
    }
    wk->timer = 0;
    PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepWaitMessageThenWipe);
}

static void PokemonTradeNegotiation_StepSendConfirm(PokemonTradeWork *wk) {
    if (PokemonTrade_SendSelect(TRADE_SELECT_NEGOTIATION_CHOOSE)) {
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x1c, 8);
        PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepResolveConfirm);
    }
}

static void PokemonTradeNegotiation_StepBeginConfirm(PokemonTradeWork *wk) {
    GFL_MessageDataLoadStringBuffer(wk->msgData, PokemonTrade_Text_AwaitingFriendsDecisionPlease, wk->stringBuffer);
    PokemonTradeSave_OpenMessageWindowTop(wk);
    PokemonTradeSave_ShowTimeIcon(wk);
    wk->waitTimer = 120;
    if (!PokemonTrade_IsNetwork(wk)) {
        PartyPkm *pkm;
        u32 size;
        wk->command[0] = TRADE_SELECT_NEGOTIATION_CHOOSE;
        wk->command[1] = TRADE_SELECT_NEGOTIATION_CHOOSE;
        pkm = wk->negotiationPkm[0][0];
        PokemonTrade_SetSideMon(wk, 1, pkm);
        size = PokemonParty_GetPkmRawSize();
        MI_CpuCopy8(pkm, PokemonTrade_GetPkm(wk, 1), size);
        PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepResolveConfirm);
    } else {
        PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepSendConfirm);
    }
}

// Shows the other player's Pokémon across from the one chosen
static void PokemonTradeNegotiation_ShowOfferSummary(PokemonTradeWork *wk, int index) {
    int slot = index % 3;
    int side = index / 3;
    int other = 1 - side;
    PartyPkm *pkm = wk->negotiationPkm[other][slot];
    if (PokemonTrade_IsMonValid((u8 *)pkm)) {
        PokemonTradeSave_ShowSummaryMon(wk, pkm, other, 1);
        PokemonTrade2D_UpdateOfferIconHighlight(wk, side, slot);
    }
}

static BOOL PokemonTradeNegotiation_PollOfferCursorKeys(PokemonTradeWork *wk) {
    BOOL moved = FALSE;
    if (PokemonTrade_GetPressedKeys() == PAD_KEY_RIGHT) {
        wk->cursor = (wk->cursor + 3) % 6;
        moved = TRUE;
    }
    if (PokemonTrade_GetPressedKeys() == PAD_KEY_LEFT) {
        wk->cursor = (wk->cursor - 3) % 6;
        if (wk->cursor < 0) {
            wk->cursor += 6;
        }
        moved = TRUE;
    }
    if (PokemonTrade_GetPressedKeys() == PAD_KEY_UP) {
        if (wk->cursor == 0 || wk->cursor == 3) {
            wk->cursor += 3;
        }
        wk->cursor--;
        moved = TRUE;
    }
    if (PokemonTrade_GetPressedKeys() == PAD_KEY_DOWN) {
        if (wk->cursor == 2 || wk->cursor == 5) {
            wk->cursor -= 3;
        }
        wk->cursor++;
        moved = TRUE;
    }
    return moved;
}

static void PokemonTradeNegotiation_StepReturnFromSummary(PokemonTradeWork *wk) {
    if (GFL_WipeIsFinished()) {
        ArcTool *arc;
        GFL_BGSystemSetBGEnabled(3, FALSE);
        PokemonTrade2D_UpdateOfferIconHighlight(wk, -1, -1);
        PokemonTradeSave_CloseSummaryPage(wk, 0);
        arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEMONTRADE, wk->heapId);
        // The library takes the palette offset as a u16, which the prototype doesn't say
        GFL_G2DIOLoadNSCRSync(arc, 11, 2, 0, (u16)wk->bg2Chars, 0, FALSE, wk->heapId);
        GFL_ArcToolFree(arc);
        PokemonTrade3D_AddUnitAndInit(wk, 0);
        GFL_BGSystemQueueScriptLoad(3);
        wk->inSummary = 0;
        if (PokemonTrade_IsMonValid((u8 *)PokemonTrade_GetPkm(wk, 1))) {
            PokemonTrade_SetSideMon(wk, 1, PokemonTrade_GetPkm(wk, 1));
        }
        if (PokemonTrade_IsMonValid((u8 *)PokemonTrade_GetPkm(wk, 0))) {
            PokemonTrade_SetSideMon(wk, 0, PokemonTrade_GetPkm(wk, 0));
        }
        PokemonTradeNegotiation_SetupWindowRegsOffers(wk);
        PokemonTrade_UpdatePickedIcon(wk);
        PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepBrowseOffersMain);
        PokemonTrade_ResetTouchbarBackButton(wk);
        GFL_WipeSet(WIPE_MODE_MAIN, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, wk->heapId);
    }
}

static void PokemonTradeNegotiation_StepWaitSelectionDelay(PokemonTradeWork *wk) {
    int wait = 3;
    if (GFL_NetIsWifi()) {
        wait = 10;
    }
    if (wk->timer > wait) {
        PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepBrowseOffers);
    }
}

static void PokemonTradeNegotiation_StepBrowseOffers(PokemonTradeWork *wk) {
    int index;
    GFL_BGSystemSetBGEnabled(3, TRUE);
    if (!GFL_WipeIsFinished()) {
        return;
    }
    TouchBar_Main(wk->touchBar);
    if (TouchBar_GetDecided(wk->touchBar) == TOUCHBAR_ICON_RETURN) {
        GFL_WipeSet(WIPE_MODE_MAIN, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, wk->heapId);
        PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepReturnFromSummary);
        return;
    }
    if (TouchBar_GetTouched(wk->touchBar) != TOUCHBAR_ICON_NONE) {
        return;
    }
    index = GFL_HIDGetTouchPressedRect(sNegotiationPkmRects);
    if (index != TOUCH_RECT_NONE) {
        GCTX_HIDSetUsingTouch(TRUE);
        wk->cursor = index;
        PokemonTrade2D_MovePickedIconActor(wk, -1);
        PokemonTradeNegotiation_ShowOfferSummary(wk, wk->cursor);
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        wk->timer = 0;
        PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepWaitSelectionDelay);
        return;
    }
    if (GCTX_HIDIsUsingTouch() && PokemonTrade_GetPressedKeys()) {
        GCTX_HIDSetUsingTouch(FALSE);
        PokemonTrade2D_MovePickedIconActor(wk, wk->cursor);
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        wk->timer = 0;
        PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepWaitSelectionDelay);
        return;
    }
    if (PokemonTradeNegotiation_PollOfferCursorKeys(wk)) {
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        PokemonTrade2D_MovePickedIconActor(wk, wk->cursor);
        PokemonTradeNegotiation_ShowOfferSummary(wk, wk->cursor);
        wk->timer = 0;
        PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepWaitSelectionDelay);
    }
}

static void PokemonTradeNegotiation_StepOpenSummaryFromBrowse(PokemonTradeWork *wk) {
    if (GFL_WipeIsFinished()) {
        u16 index = wk->cursor;
        int slot = index % 3;
        int side = index / 3;
        PartyPkm *pkm = wk->negotiationPkm[1 - side][slot];
        wk->inSummary = 1;
        if (pkm != NULL && PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES_VALID, NULL)) {
            PokemonTradeSave_OpenSummaryScreen(wk, pkm);
            PokemonTrade2D_UpdateOfferIconHighlight(wk, side, slot);
        }
        PokemonTradeNegotiation_SetupWindowRegsOffers(wk);
        GFL_WipeSet(WIPE_MODE_MAIN, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, wk->heapId);
        PokemonTrade_ResetTouchbarBackButton(wk);
        PokemonTrade_UpdatePickedIcon(wk);
        PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepBrowseOffers);
    }
}

static void PokemonTradeNegotiation_StepOfferActionChoice(PokemonTradeWork *wk) {
    if (AppTaskMenu_IsFlashFinished(wk->menu)) {
        u8 choice = AppTaskMenu_GetCursorPosition(wk->menu);
        PokemonTradeSave_CloseTaskMenu(wk);
        PokemonTradeSave_CloseMessageWindowClear(wk);
        wk->menu = NULL;
        switch (choice) {
        case 0:
            PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepBeginConfirm);
            break;
        case 1:
            GFL_WipeSet(WIPE_MODE_MAIN, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, wk->heapId);
            TouchBar_SetIconActive(wk->touchBar, TOUCHBAR_ICON_RETURN, FALSE);
            PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepOpenSummaryFromBrowse);
            break;
        case 2:
            PokemonTradeNegotiation_SetupWindowRegsOffers(wk);
            PokemonTrade_ResetTouchbarBackButton(wk);
            PokemonTrade_UpdatePickedIcon(wk);
            PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepBrowseOffersMain);
            break;
        }
    }
}

static void PokemonTradeNegotiation_StepOpenOfferActionMenu(PokemonTradeWork *wk) {
    u32 items[] = { PokemonTrade_Text_Trade, PokemonTrade_Text_Summary, PokemonTrade_Text_Cancel };
    PokemonTradeSave_OpenTaskMenu(wk, items, NELEMS(items));
    TouchBar_SetIconVisible(wk->touchBar, TOUCHBAR_ICON_RETURN, FALSE);
    PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepOfferActionChoice);
}

static void PokemonTradeNegotiation_StepSendOfferMon(PokemonTradeWork *wk) {
    if (wk->awaitingMonAck != 1) {
        if (!PokemonTrade_IsNetwork(wk) || GFL_NetSendCommand(NetHandle_GetOwn(), TRADE_NET_COMMAND_MON,
                                                              PokemonParty_GetPkmRawSize(), wk->recvPkm[2])) {
            wk->awaitingMonAck = 1;
            PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepOpenOfferActionMenu);
        }
    }
}

static void PokemonTradeNegotiation_StepSendOfferIndex(PokemonTradeWork *wk) {
    if (PokemonTrade_IsNetwork(wk)) {
        u8 inParty = PokemonTrade_GetSideValue(wk, 0);
        // BUG: The command's receiver reads one byte, but a Pokémon's size is sent from the one-byte local
#ifdef BUGFIX
        if (!GFL_NetSendCommand(NetHandle_GetOwn(), TRADE_NET_COMMAND_IN_PARTY, sizeof(inParty), &inParty)) {
#else
        if (!GFL_NetSendCommand(NetHandle_GetOwn(), TRADE_NET_COMMAND_IN_PARTY, PokemonParty_GetPkmRawSize(),
                                &inParty)) {
#endif
            return;
        }
    }
    PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepSendOfferMon);
}

// Chooses one of the six Pokémon, returning whether it is there
static BOOL PokemonTradeNegotiation_TrySelectOffer(PokemonTradeWork *wk, int index) {
    int side = index / 3;
    int slot = index % 3;
    if (index != -1) {
        if (wk->negotiationSlot[1 - side][slot] != -1) {
            PartyPkm *pkm = wk->negotiationPkm[1 - side][slot];
            u32 value = wk->negotiationInParty[1 - side][slot];
            if (pkm != NULL && PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES_VALID, NULL)) {
                wk->cursor = index;
                GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                TouchBar_SetIconVisible(wk->touchBar, TOUCHBAR_ICON_RETURN, FALSE);
                if (side != 0) {
                    PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepOpenQuitMenu);
                } else {
                    PokemonTrade_SetSideMon(wk, side, pkm);
                    MI_CpuCopy8(pkm, wk->recvPkm[2], PokemonParty_GetPkmRawSize());
                    PokemonTrade_SetSideValue(wk, 0, value);
                    PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepSendOfferIndex);
                }
                return TRUE;
            }
        }
    }
    return FALSE;
}

static void PokemonTradeNegotiation_StepRebuildSceneAfterWipe(PokemonTradeWork *wk) {
    if (GFL_WipeIsFinished()) {
        PokemonTrade_DeleteAllResources(wk);
        PokemonTrade2D_SetDisplayConfig(0);
        PokemonTrade2D_SetupSubBgs(wk);
        wk->cellActorUnit = CellActorUnit_Create(340, 0, wk->heapId);
        PokemonTradeSave_CreateMessageResources(wk);
        PokemonTrade2D_RegisterIconSpriteResources(wk);
        PokemonTrade2D_CreateBoxIconActors(wk);
        PokemonTrade2D_LoadBackgroundGfx(wk);
        PokemonTrade2D_CreateFontResource(wk);
        PokemonTrade2D_LoadMainGfxAndMessageWindow(wk);
        PokemonTrade3D_AddUnitAndInit(wk, 0);
        GFL_BGSystemSetEnabledBGsA(0x1f);
        GFL_BGSystemSetEnabledBGsB(0x1e);
        PokemonTrade_CreateTouchBar(wk);
        GFL_NetSetIconScreen(FALSE, wk->heapId);
        GXS_SetVisibleWnd(GX_WNDMASK_NONE);
        PokemonTrade_SetState(wk, PokemonTrade_StepResetForNewRound);
    }
}

static void PokemonTradeNegotiation_StepWaitMessageThenWipe(PokemonTradeWork *wk) {
    NetHandle_GetOwn();
    if (PokemonTradeSave_IsMessagePrintDone(wk) && PokemonTrade_TickWifiTimer(wk) && wk->timer >= 120) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, wk->heapId);
        PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepRebuildSceneAfterWipe);
    }
}

static void PokemonTradeNegotiation_StepSendDeclineConfirm(PokemonTradeWork *wk) {
    if (PokemonTrade_SendSelect(TRADE_SELECT_NEGOTIATION_RESELECT)) {
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x1c, 8);
        PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepResolveConfirm);
    }
}

static void PokemonTradeNegotiation_StepBeginDeclineConfirm(PokemonTradeWork *wk) {
    GFL_MessageDataLoadStringBuffer(wk->msgData, PokemonTrade_Text_AwaitingFriendsDecisionPlease, wk->stringBuffer);
    PokemonTradeSave_OpenMessageWindowTop(wk);
    PokemonTradeSave_ShowTimeIcon(wk);
    wk->waitTimer = 120;
    PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepSendDeclineConfirm);
}

static void PokemonTradeNegotiation_StepDeclineMenuChoice(PokemonTradeWork *wk) {
    if (AppTaskMenu_IsFlashFinished(wk->menu)) {
        u8 choice = AppTaskMenu_GetCursorPosition(wk->menu);
        PokemonTradeSave_CloseTaskMenu(wk);
        PokemonTradeSave_CloseMessageWindowClear(wk);
        wk->menu = NULL;
        if (choice == 0) {
            PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepBeginDeclineConfirm);
        } else {
            PokemonTradeSave_CloseMessageWindowClear(wk);
            PokemonTrade_ResetTouchbarBackButton(wk);
            PokemonTrade_UpdatePickedIcon(wk);
            PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepBrowseOffersMain);
        }
    }
}

static void PokemonTradeNegotiation_StepOpenDeclineMenu(PokemonTradeWork *wk) {
    if (PokemonTradeSave_IsMessagePrintDone(wk)) {
        u32 items[] = { PokemonTrade_Text_Yes, PokemonTrade_Text_No };
        PokemonTradeSave_OpenTaskMenuAt(wk, items, NELEMS(items), 32, 12);
        PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepDeclineMenuChoice);
    }
}

static void PokemonTradeNegotiation_StepBrowseOffersMain(PokemonTradeWork *wk) {
    int index;
    TouchBar_Main(wk->touchBar);
    if (TouchBar_GetDecided(wk->touchBar) == TOUCHBAR_ICON_RETURN) {
        GFL_MessageDataLoadStringBuffer(wk->msgData, PokemonTrade_Text_WillReselectPokemonWant, wk->stringBuffer);
        PokemonTradeSave_OpenMessageWindowTop(wk);
        TouchBar_SetIconActive(wk->touchBar, TOUCHBAR_ICON_RETURN, FALSE);
        PokemonTrade_UpdatePickedIcon(wk);
        PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepOpenDeclineMenu);
        return;
    }
    if (TouchBar_GetTouched(wk->touchBar) != TOUCHBAR_ICON_NONE) {
        return;
    }
    index = GFL_HIDGetTouchPressedRect(sNegotiationPkmRects);
    if (index != TOUCH_RECT_NONE) {
        GCTX_HIDSetUsingTouch(TRUE);
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        PokemonTrade2D_MovePickedIconActor(wk, -1);
        if (PokemonTradeNegotiation_TrySelectOffer(wk, index)) {
            return;
        }
    }
    if (GCTX_HIDIsUsingTouch() && PokemonTrade_GetPressedKeys()) {
        wk->cursor %= 6;
        if (wk->cursor < 0) {
            wk->cursor = 0;
        }
        PokemonTrade2D_MovePickedIconActor(wk, wk->cursor);
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        return;
    }
    if (PokemonTrade_GetPressedKeys() == PAD_BUTTON_A && PokemonTradeNegotiation_TrySelectOffer(wk, wk->cursor)) {
        return;
    }
    if (PokemonTradeNegotiation_PollOfferCursorKeys(wk)) {
        PokemonTrade2D_MovePickedIconActor(wk, wk->cursor);
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
    }
}

static void PokemonTradeNegotiation_StepWaitInputAfterMessage(PokemonTradeWork *wk) {
    if (PokemonTrade_TickWifiTimer(wk) && PokemonTradeSave_IsMessagePrintDone(wk) &&
        (PokemonTrade_GetPressedKeys() || PokemonTrade_GetTouched())) {
        if (GCTX_HIDIsUsingTouch()) {
            PokemonTrade2D_MovePickedIconActor(wk, -1);
        } else {
            PokemonTrade2D_MovePickedIconActor(wk, 0);
        }
        PokemonTradeSave_CloseMessageWindowClear(wk);
        PokemonTrade_ResetTouchbarBackButton(wk);
        PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepBrowseOffersMain);
    }
}

static void PokemonTradeNegotiation_StepShowNoOfferMessage(PokemonTradeWork *wk) {
    GFL_MessageDataLoadStringBuffer(wk->msgData, PokemonTrade_Text_PleaseSelectPokemonOut, wk->stringBuffer);
    PokemonTradeSave_OpenMessageWindowTop(wk);
    wk->waitTimer = 120;
    PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepWaitInputAfterMessage);
}

// Shows the upper screen's window over the other player's side
static void PokemonTradeNegotiation_SetupWindowRegsOffers(PokemonTradeWork *wk) {
    G2x_SetBlendBrightness_(REG_DB_BLDCNT_ADDR, 0x1b, -8);
    G2S_SetWnd0InsidePlane(0x1f, TRUE);
    G2S_SetWnd0Position(128, 0, 255, 169);
    G2S_SetWndOutsidePlane(0x1f, FALSE);
    GXS_SetVisibleWnd(GX_WNDMASK_W0);
    GFL_BGSystemSetBGEnabled(3, TRUE);
    GFL_BGSystemSetBGEnabled(5, TRUE);
    GFL_BGSystemSetBGEnabled(4, TRUE);
}

static void PokemonTradeNegotiation_StepWaitWipeBrowse(PokemonTradeWork *wk) {
    if (PokemonTrade2D_StepCursorSlide(wk)) {
        if (GCTX_HIDIsUsingTouch()) {
            PokemonTrade2D_MovePickedIconActor(wk, -1);
            wk->cursor = 0;
        } else {
            PokemonTrade2D_MovePickedIconActor(wk, 0);
            wk->cursor = 0;
        }
        if (GFL_WipeIsFinished()) {
            PokemonTradeNegotiation_SetupWindowRegsOffers(wk);
            PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepShowNoOfferMessage);
        }
    }
}

static void PokemonTradeNegotiation_StepBuildBrowseScene(PokemonTradeWork *wk) {
    PokemonTrade2D_FreeMainResources(wk);
    PokemonTradeNegotiation_UpdateOfferMarkers(wk);
    PokemonTradeNegotiation_ResetMarkers(wk);
    PokemonTrade2D_DeleteAllOfferIconActors(wk);
    PokemonTradeNegotiation_ReleaseIconResources(wk);
    PokemonTrade2D_DeleteBoxWindows(wk);
    PokemonTradeNegotiation_DeleteHeaderWindows(wk);
    PokemonTrade2D_DeleteAllBoxIcons(wk);
    PokemonTradeNegotiation_RegisterIconResources(wk, 1);
    GFL_BGSystemFillScriptAsync(6, 0);
    CellActor_SetVisible(wk->actors[2], FALSE);
    TouchBar_SetIconVisible(wk->touchBar, TOUCHBAR_ICON_RETURN, TRUE);
    TouchBar_SetIconActive(wk->touchBar, TOUCHBAR_ICON_RETURN, FALSE);
    PokemonTradeSave_DrawOfferListWindows(wk, 6);
    wk->bgScrollX = 0;
    wk->bgScrollPending = 1;
    PokemonTrade2D_SetupCursorBg(wk);
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, wk->heapId);
    PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepWaitWipeBrowse);
}

static void PokemonTradeNegotiation_StepWaitWipeToBrowse(PokemonTradeWork *wk) {
    if (GFL_WipeIsFinished()) {
        PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepBuildBrowseScene);
    }
}

static void PokemonTradeNegotiation_StepWipeToBrowse(PokemonTradeWork *wk) {
    if (!PokemonTrade_IsNetwork(wk) || wk->partnerReady != 0) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, wk->heapId);
        PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepWaitWipeToBrowse);
    }
}

static void PokemonTradeNegotiation_StepSendReady(PokemonTradeWork *wk) {
    NetHandle *handle = NetHandle_GetOwn();
    if (PokemonTrade_IsNetwork(wk)) {
        u8 data = 1;
        if (GFL_NetSendCommand(handle, TRADE_NET_COMMAND_READY, 1, &data)) {
            PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepWipeToBrowse);
        }
    } else {
        PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepWipeToBrowse);
    }
}

static void PokemonTradeNegotiation_StepWaitReadySync(PokemonTradeWork *wk) {
    if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0x15, 8)) {
        int msg;
        u8 result = wk->checkResult;
        if (result == TRADE_CHECK_OK && wk->partnerCheckResult == TRADE_CHECK_OK) {
            PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepSendReady);
            return;
        }
        if (result == TRADE_CHECK_HTTP_400) {
            msg = PokemonTrade_Text_CommunicationErrorErrorCode;
        } else if (result == TRADE_CHECK_HTTP_401) {
            msg = PokemonTrade_Text_CommunicationErrorErrorCode_2;
        } else if (result == TRADE_CHECK_HTTP_408) {
            msg = PokemonTrade_Text_CommunicationErrorErrorCode_3;
        } else if (result == TRADE_CHECK_HTTP_ERROR) {
            msg = PokemonTrade_Text_CommunicationErrorErrorCode_4;
        } else if ((wk->partnerCheckResult & TRADE_CHECK_HTTP_ERRORS) == TRADE_CHECK_HTTP_ERRORS) {
            msg = PokemonTrade_Text_CommunicationErrorErrorCode_4;
        } else if (wk->partnerCheckResult != TRADE_CHECK_OK) {
            msg = PokemonTrade_Text_ThereOneMoreParty;
        } else {
            msg = PokemonTrade_Text_OtherTrainerHasPokemon;
        }
        GFL_MessageDataLoadStringBuffer(wk->msgData, msg, wk->stringBuffer);
        PokemonTradeSave_OpenMessageWindowTop(wk);
        wk->waitTimer = 120;
        wk->timer = 0;
        PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepWaitMessageThenWipe);
    }
}

static void PokemonTradeNegotiation_StepSendCheckResult(PokemonTradeWork *wk) {
    NetHandle *handle = NetHandle_GetOwn();
    wk->checkedPkmRenamed = 0;
    if (GFL_NetSendCommand(handle, TRADE_NET_COMMAND_CHECK_RESULT, 1, &wk->checkResult)) {
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x15, 8);
        if (wk->type == TRADE_TYPE_WIFICLUB) {
            DWCRap_SetMic(FALSE);
        }
        PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepWaitReadySync);
    }
}

static void PokemonTradeNegotiation_AbortHttpRequest(void *work, int code, int type, int error) {
    PokemonTradeWork *wk = work;
    if (wk->http != NULL) {
        NHttpRap_EndRequest(wk->http);
        NHttpRap_Destroy(wk->http);
        wk->http = NULL;
        DWCRapCommon_EndSubHeap();
    }
}

// Waits for the server's check of the other player's Pokémon
static void PokemonTradeNegotiation_StepPollMonCheck(PokemonTradeWork *wk) {
    int i;
    u8 count = 0;
    void *response;
    int status = NHttpRap_GetStatus(wk->http);
    int result = NHttpRap_Poll(wk->http);
    if (result == 0 && status == 200) {
        response = NHttpRap_GetAnswer(wk->http);
        wk->checkResult = NHttpRap_GetCheckStatus(response);
        if (wk->checkResult == TRADE_CHECK_INVALID && wk->checkedPkmRenamed == 0) {
            for (i = 0; i < 3; i++) {
                if (PokemonTrade_IsMonValid((u8 *)wk->negotiationPkm[1][i])) {
                    PartyPkm *pkm = wk->negotiationPkm[1][i];
                    if (NHttpRap_GetCheckResult(response, count)) {
                        u32 item = PokemonParty_GetParam(pkm, PKM_PARAM_ITEM, NULL);
                        MsgData *msgData =
                            GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_NAME_INPUT, wk->heapId);
                        StrBuf *name = GFL_MessageDataLoadStringBufferNew(msgData, MESSAGE_INVALID_PKM_TRAINER);
                        GFL_MessageDataFree(msgData);
                        if (PML_ItemIsMail(item)) {
                            MailData *mail = CreateMailData(wk->heapId);
                            PokemonParty_GetParam(pkm, PKM_PARAM_MAIL, mail);
                            MailData_SetTrainerName(mail, GFL_StringBufGetStringPtr(name));
                            PokemonParty_SetParam(pkm, PKM_PARAM_MAIL, (u32)mail);
                            GFL_HeapFree(mail);
                        }
                        setNicknameToNick(pkm);
                        PokemonParty_SetParam(pkm, PKM_PARAM_OT_NAME_RAW, (u32)GFL_StringBufGetStringPtr(name));
                        GFL_StringBufFree(name);
                    }
                    count++;
                }
            }
            wk->checkedPkmRenamed = 1;
            PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepStartMonCheck);
        } else {
            PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepSendCheckResult);
        }
    } else {
        u8 error;
        if (result == NHTTP_STATUS_RUNNING || status == 200) {
            return;
        }
        switch (status) {
        case 400:
            error = TRADE_CHECK_HTTP_400;
            break;
        case 401:
            error = TRADE_CHECK_HTTP_401;
            break;
        case 408:
            error = TRADE_CHECK_HTTP_408;
            break;
        default:
            error = TRADE_CHECK_HTTP_ERROR;
            break;
        }
        wk->checkResult = error;
        NHttpRap_EndRequest(wk->http);
        PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepSendCheckResult);
    }
    if (wk->http != NULL) {
        NHttpRap_FreePostData(wk->http);
        NHttpRap_Destroy(wk->http);
        wk->http = NULL;
        DWCRapCommon_EndSubHeap();
        DWCRap_SetErrorFunc(NULL, NULL);
    }
}

// Sends the other player's Pokémon to the server to be checked
static void PokemonTradeNegotiation_StepStartMonCheck(PokemonTradeWork *wk) {
    int i;
    int count = 0;
    DWCRapCommon_SetSubHeap(13, 0x10000, wk->heapId);
    wk->http = NHttpRap_Create(wk->heapId, PlayerInfo_GetProfileId(wk->myInfo), wk->param->buffer);
    DWCRap_SetErrorFunc(PokemonTradeNegotiation_AbortHttpRequest, wk);
    for (i = 0; i < 3; i++) {
        if (PokemonTrade_IsMonValid((u8 *)wk->negotiationPkm[1][i])) {
            count++;
        }
    }
    NHttpRap_BeginPost(wk->http, wk->heapId, PokemonParty_GetPkmRawSize() * count, 2);
    for (i = 0; i < 3; i++) {
        if (PokemonTrade_IsMonValid((u8 *)wk->negotiationPkm[1][i])) {
            NHttpRap_AddPostData(wk->http, wk->negotiationPkm[1][i], PokemonParty_GetPkmRawSize());
        }
    }
    NHttpRap_SendValidate(wk->http);
    NHttpRap_StartRequest(wk->http);
    PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepPollMonCheck);
}

static void PokemonTradeNegotiation_StepRetryMonCheck(PokemonTradeWork *wk) {
    if (GFL_WipeIsFinished()) {
        PokemonTrade2D_DeleteAllBoxIcons(wk);
        GFL_BGSystemSetEnabledBGsB(4);
        killBrightnessEitherEngine(4);
        wk->checkCount++;
        if (wk->checkCount >= 3) {
            PokemonTrade_ClearNetAutoExit(wk);
            PokemonTrade_SetState(wk, PokemonTrade_FadeOutToEnd);
            return;
        }
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x1f, 8);
        PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepStartMonCheck);
    }
}

static void PokemonTradeNegotiation_StepBeginMonCheckWipe(PokemonTradeWork *wk) {
    GFL_WipeSet(WIPE_MODE_SUB, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, wk->heapId);
    if (wk->type == TRADE_TYPE_WIFICLUB) {
        DWCRap_SetMic(TRUE);
    }
    PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepRetryMonCheck);
}

static void PokemonTradeNegotiation_StepResolveFinalAgree(PokemonTradeWork *wk) {
    int msg;
    int myId = PokemonTrade_GetMyNetId();
    int otherId = 1 - myId;
    if (!PokemonTrade_IsNetwork(wk)) {
        myId = 0;
        otherId = 1;
    }
    if (PokemonTrade_IsNetwork(wk) && !NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0x1a, 8)) {
        PokemonTradeNegotiation_CheckCancelTouch(wk);
        return;
    }
    PokemonTradeNegotiation_CloseCancelMenu(wk, 0, 0);
    wk->showStatusLabels = 0;
    wk->statusLabels[0] = TRADE_STATUS_DRAWN;
    wk->statusLabels[1] = TRADE_STATUS_DRAWN;
    if (wk->command[myId] == TRADE_SELECT_NEGOTIATION_AGREE && wk->command[otherId] == TRADE_SELECT_NEGOTIATION_AGREE) {
        PokemonTradeNegotiation_DrawOfferStatusLabel(wk, 0, TRADE_STATUS_SELECTED, TRUE);
        PokemonTradeNegotiation_DrawOfferStatusLabel(wk, 1, TRADE_STATUS_SELECTED, TRUE);
        if (wk->type == TRADE_TYPE_GTS_NEGOTIATION) {
            PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepBeginMonCheckWipe);
            return;
        }
        PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepSendReady);
        return;
    }
    if (wk->command[myId] == TRADE_SELECT_END && wk->command[otherId] == TRADE_SELECT_END) {
        wk->param->next = 3;
        PokemonTrade_SetState(wk, PokemonTrade_FadeOutToEnd);
        return;
    }
    if (wk->command[otherId] == TRADE_SELECT_END) {
        msg = PokemonTrade_Text_TradeHasBeenCanceled;
    } else if (wk->command[myId] == TRADE_SELECT_END) {
        msg = PokemonTrade_Text_OtherTrainerApparentlyWants;
    }
    GFL_MessageDataLoadStringBuffer(wk->msgData, msg, wk->stringBuffer);
    PokemonTradeSave_OpenMessageWindowTop(wk);
    wk->command[0] = TRADE_SELECT_NONE;
    wk->command[1] = TRADE_SELECT_NONE;
    wk->statusLabels[0] = TRADE_STATUS_SELECTING;
    wk->statusLabels[1] = TRADE_STATUS_SELECTING;
    PokemonTrade_SetState(wk, PokemonTrade_StepShowWaitMessageA);
}

static void PokemonTradeNegotiation_StepSendFinalAgree(PokemonTradeWork *wk) {
    NetHandle *handle = NetHandle_GetOwn();
    if (PokemonTrade_IsNetwork(wk)) {
        u8 data = TRADE_STATUS_SELECTED;
        if (GFL_NetSendCommand(handle, TRADE_NET_COMMAND_STATUS, 1, &data)) {
            PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepResolveFinalAgree);
        }
    } else {
        PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepResolveFinalAgree);
    }
}

static void PokemonTradeNegotiation_StepSendFinalReady(PokemonTradeWork *wk) {
    NetHandle *handle = NetHandle_GetOwn();
    if (PokemonTradeSave_IsMessagePrintDone(wk)) {
        if (PokemonTrade_IsNetwork(wk)) {
            u8 command = TRADE_SELECT_NEGOTIATION_AGREE;
            if (GFL_NetSendCommand(handle, TRADE_NET_COMMAND_SELECT, 1, &command)) {
                NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x1a, 8);
                PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepSendFinalAgree);
            }
        } else {
            wk->command[0] = TRADE_SELECT_NEGOTIATION_AGREE;
            wk->command[1] = TRADE_SELECT_NEGOTIATION_AGREE;
            PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepSendFinalAgree);
        }
    }
}

static void PokemonTradeNegotiation_StepWaitMessageThenContinue(PokemonTradeWork *wk) {
    NetHandle_GetOwn();
    if (PokemonTradeSave_IsMessagePrintDone(wk)) {
        PokemonTrade_SetState(wk, PokemonTrade_StepRebuildBrowseScene);
    }
}

static void PokemonTradeNegotiation_StepBeginFinalReady(PokemonTradeWork *wk) {
    GFL_MessageDataLoadStringBuffer(wk->msgData, PokemonTrade_Text_AwaitingFriendsDecisionPlease, wk->stringBuffer);
    PokemonTradeSave_OpenMessageWindowTop(wk);
    PokemonTradeSave_ShowTimeIcon(wk);
    wk->waitTimer = 120;
    PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepSendFinalReady);
}

static void PokemonTradeNegotiation_StepFinalAgreeMenuChoice(PokemonTradeWork *wk) {
    if (AppTaskMenu_IsFlashFinished(wk->menu)) {
        u8 choice = AppTaskMenu_GetCursorPosition(wk->menu);
        PokemonTradeSave_CloseTaskMenu(wk);
        PokemonTradeSave_CloseMessageWindowClear(wk);
        wk->menu = NULL;
        if (choice == 0) {
            PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepBeginFinalReady);
        } else {
            PokemonTradeSave_CloseMessageWindowClear(wk);
            PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepWaitMessageThenContinue);
        }
    }
}

static void PokemonTradeNegotiation_StepOpenFinalAgreeMenu(PokemonTradeWork *wk) {
    if (PokemonTradeSave_IsMessagePrintDone(wk)) {
        u32 items[] = { PokemonTrade_Text_Yes, PokemonTrade_Text_No };
        PokemonTradeSave_OpenTaskMenuAt(wk, items, NELEMS(items), 32, 12);
        PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepFinalAgreeMenuChoice);
    }
}

static void PokemonTradeNegotiation_StepWaitFinalMessage(PokemonTradeWork *wk) {
    PokemonTrade_GetMyNetId();
    if (PokemonTradeSave_IsMessagePrintDone(wk) && PokemonTrade_TickWifiTimer(wk)) {
        GFL_MessageDataLoadStringBuffer(wk->msgData, PokemonTrade_Text_OkSelectOneEach, wk->stringBuffer);
        PokemonTradeSave_OpenMessageWindowTop(wk);
        PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepOpenFinalAgreeMenu);
    }
}

static void PokemonTradeNegotiation_StepBeginFinalWait(PokemonTradeWork *wk) {
    GFL_MessageDataLoadStringBuffer(wk->msgData, PokemonTrade_Text_AwaitingFriendsDecisionPlease, wk->stringBuffer);
    PokemonTradeSave_OpenMessageWindowTop(wk);
    PokemonTradeSave_ShowTimeIcon(wk);
    wk->waitTimer = 120;
    PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepWaitFinalMessage);
}

static void PokemonTradeNegotiation_StepCancelMenuChoice(PokemonTradeWork *wk) {
    if (AppTaskMenu_IsFlashFinished(wk->menu)) {
        u8 choice = AppTaskMenu_GetCursorPosition(wk->menu);
        PokemonTradeSave_CloseTaskMenu(wk);
        PokemonTradeSave_CloseMessageWindowClear(wk);
        wk->menu = NULL;
        if (choice == 0) {
            PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepBeginFinalWait);
        } else {
            PokemonTradeSave_CloseMessageWindowClear(wk);
            PokemonTrade_SetState(wk, PokemonTrade_StepRebuildBrowseScene);
        }
    }
}

static void PokemonTradeNegotiation_StepOpenCancelMenu(PokemonTradeWork *wk) {
    if (PokemonTradeSave_IsMessagePrintDone(wk)) {
        u32 items[] = { PokemonTrade_Text_Yes, PokemonTrade_Text_No };
        PokemonTradeSave_OpenTaskMenuAt(wk, items, NELEMS(items), 32, 12);
        PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepCancelMenuChoice);
    }
}

void PokemonTradeNegotiation_StepShowCancelMessage(PokemonTradeWork *wk) {
    GFL_MessageDataLoadStringBuffer(wk->msgData, PokemonTrade_Text_OkSelection, wk->stringBuffer);
    PokemonTradeSave_OpenMessageWindowTop(wk);
    TouchBar_SetIconActive(wk->touchBar, TOUCHBAR_ICON_RETURN, FALSE);
    PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepOpenCancelMenu);
    PokemonTradeSave_SetupWindowRegsSummary(wk);
}

// Whether the Pokémon at a place of the strip is held or offered
BOOL PokemonTradeNegotiation_IsMonOwnOffer(PokemonTradeWork *wk, int column, int row) {
    int i;
    int box = PokemonTrade_GetColumnBox(column, wk);
    int slot = PokemonTrade_GetColumnSlot(column, row);
    if (wk->heldSlot == slot && wk->heldBox == box) {
        return TRUE;
    }
    if (PokemonTrade_IsNegotiationType(wk)) {
        for (i = 0; i < 3; i++) {
            if (wk->negotiationSlot[0][i] != -1 && slot == wk->negotiationSlot[0][i] &&
                box == wk->negotiationBox[0][i]) {
                return TRUE;
            }
        }
    } else if (wk->selectSlot == slot && wk->selectBox == box && wk->heldSlot == -1 && wk->heldBox == -1) {
        return TRUE;
    }
    return FALSE;
}

BOOL PokemonTradeNegotiation_IsMonPeerSelected(PokemonTradeWork *wk, int column, int row) {
    int box = PokemonTrade_GetColumnBox(column, wk);
    int slot = PokemonTrade_GetColumnSlot(column, row);
    if (wk->targetSlot == slot && wk->targetBox == box) {
        return TRUE;
    }
    return FALSE;
}

static void PokemonTradeNegotiation_StepWaitTouchRelease(PokemonTradeWork *wk) {
    if (!GFL_HIDIsTouchHeld()) {
        PokemonTrade_SetState(wk, PokemonTrade_StepRebuildBrowseScene);
    }
}

void PokemonTradeNegotiation_StepSendOfferRemoval(PokemonTradeWork *wk) {
    int index = PokemonTradeNegotiation_FindOfferIndex(wk, wk->targetBox, wk->targetSlot);
    if (!PokemonTrade_IsNetwork(wk) ||
        GFL_NetSendCommand(NetHandle_GetOwn(), TRADE_NET_COMMAND_WITHDRAW, sizeof(index), &index)) {
        wk->selectSlot = -1;
        wk->selectBox = -1;
        wk->heldSlot = -1;
        wk->heldBox = -1;
        wk->targetSlot = -1;
        wk->targetBox = -1;
        if (index != -1) {
            PokemonTradeNegotiation_RemoveOffer(wk, 0, index);
            PokemonTrade2D_DeleteOfferIconActor(wk, 0, index);
        }
        PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepWaitTouchRelease);
    }
}

void PokemonTradeNegotiation_InitOfferMarkers(PokemonTradeWork *wk) {
    int i;
    if (PokemonTrade_IsNegotiationType(wk)) {
        for (i = 0; i < 4; i++) {
            PokemonTrade2D_CreateMarkerActor(wk, i);
        }
    }
}

void PokemonTradeNegotiation_SetOfferMarkersState(PokemonTradeWork *wk, BOOL visible) {
    int i;
    if (PokemonTrade_IsNegotiationType(wk)) {
        for (i = 0; i < 4; i++) {
            PokemonTrade2D_SetMarkerActorVisible(wk, i, visible);
        }
    }
}

void PokemonTradeNegotiation_UpdateOfferMarkers(PokemonTradeWork *wk) {
    int i;
    if (PokemonTrade_IsNegotiationType(wk)) {
        for (i = 0; i < 4; i++) {
            PokemonTrade2D_DeleteMarkerActor(wk, i);
        }
    }
}

void PokemonTradeNegotiation_PollMarkerTouch(PokemonTradeWork *wk) {
    u32 x, y;
    u8 index;
    if (PokemonTrade_IsNegotiationType(wk) && GFL_HIDGetTouchPressedPoint(&x, &y) && x >= 8 && x < 104 && y >= 144 &&
        y < 168) {
        index = (x - 8) / 24;
        if (index >= 4) {
            index = 3;
        }
        PokemonTrade2D_SetMarkerActorAnim(wk, index);
        PokemonTradeNegotiation_FlashMarker(wk, index, 0);
        if (PokemonTrade_IsNetwork(wk)) {
            GFL_NetSendCommand(NetHandle_GetOwn(), TRADE_NET_COMMAND_STAMP, 1, &index);
        }
    }
}

void PokemonTradeNegotiation_TickMarkerTimers(PokemonTradeWork *wk) {
    int i;
    if (PokemonTrade_IsNegotiationType(wk)) {
        for (i = 0; i < 2; i++) {
            if (wk->stampTimers[i] != 0) {
                wk->stampTimers[i]--;
                if (wk->stampTimers[i] == 0) {
                    PokemonTrade2D_DeleteMarkerButtonPair(wk, i);
                }
            }
        }
    }
}

void PokemonTradeNegotiation_FlashMarker(PokemonTradeWork *wk, u32 index, int side) {
    if (PokemonTrade_IsNegotiationType(wk)) {
        PokemonTrade2D_CreateMarkerButtonActor(wk, index, side);
        wk->stampTimers[side] = 60;
        if (!GFL_SoundIsPlaying(SEQ_SE_SELECT3)) {
            GFL_SoundSEPlay(SEQ_SE_SELECT3);
        }
    }
}

void PokemonTradeNegotiation_ResetMarkers(PokemonTradeWork *wk) {
    int i;
    if (PokemonTrade_IsNegotiationType(wk)) {
        for (i = 0; i < 2; i++) {
            PokemonTrade2D_DeleteMarkerButtonPair(wk, i);
        }
        PokemonTrade2D_ReleaseMarkerResources(wk);
    }
}

void PokemonTradeNegotiation_ExitMarkers(PokemonTradeWork *wk) {
    if (PokemonTrade_IsNegotiationType(wk)) {
        PokemonTrade2D_RegisterMarkerResources(wk);
    }
}

void PokemonTradeNegotiation_ShowOfferSlotMon(PokemonTradeWork *wk, int side, PartyPkm *pkm) {
    PokemonTrade2D_SetOfferIconsVisible(wk, side, FALSE);
    if (wk->offerCardTimers[side] != 0) {
        PokemonTradeSave_DeletePartnerOfferCard(wk, side);
        PokemonTrade3D_DeleteMultiCellSpriteSlot(wk, side);
    }
    PokemonTrade2D_LoadMonPalette(wk, side, pkm);
    PokemonTradeSave_DrawPartnerOfferCard(wk, side, pkm);
    GFL_BGSystemQueueScriptLoad(1);
    PokemonTrade3D_AddPokemonMultiCellSpriteFlipped(wk, side, 1 - side, pkm, 1 - side, 1);
}

void PokemonTradeNegotiation_TickOfferSlotTimers(PokemonTradeWork *wk) {
    int i;
    for (i = 0; i < 2; i++) {
        if (wk->offerCardTimers[i] != 0) {
            wk->offerCardTimers[i]--;
            PokemonTrade2D_SetOfferIconsVisible(wk, i, FALSE);
            if (wk->offerCardTimers[i] == 0) {
                PokemonTradeSave_DeletePartnerOfferCard(wk, i);
                GFL_BGSystemFillScriptArea(1, 0, i * 16, 0, 16, 24, 16);
                GFL_BGSystemQueueScriptLoad(1);
                PokemonTrade3D_DeleteMultiCellSpriteSlot(wk, i);
                PokemonTrade2D_SetOfferIconsVisible(wk, i, TRUE);
            }
        }
    }
}

static BOOL PokemonTradeNegotiation_SendOfferMon(PokemonTradeWork *wk, PartyPkm *pkm, int command) {
    NetHandle *handle = NetHandle_GetOwn();
    if (wk->awaitingMonAck) {
        return FALSE;
    }
    MI_CpuCopy8(pkm, wk->recvPkm[2], PokemonParty_GetPkmRawSize());
    if (!GFL_NetSendCommandToMachine(handle, 0xff, command, PokemonParty_GetPkmRawSize(), wk->recvPkm[2], 0, FALSE,
                                     TRUE)) {
        return FALSE;
    }
    wk->awaitingMonAck = 1;
    return TRUE;
}
