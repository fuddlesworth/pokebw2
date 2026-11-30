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

static void PokemonTrade_SetSyncRange(NetHandle *handle, u32 timing, PokemonTradeWork *work);
static void PokemonTrade_UpdatePickedIcon(PokemonTradeWork *work);
static BOOL PokemonTrade_TickWifiTimer(PokemonTradeWork *work);
static int PokemonTradeNegotiation_CountOwnOffers(PokemonTradeWork *work);
static int PokemonTradeNegotiation_AddOffer(PokemonTradeWork *work, int side, int slot, int box, PartyPkm *pkm);
static void PokemonTradeNegotiation_StepQuitMenuChoice(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepOpenQuitMenu(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepWaitSync25(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepSendSync25(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepWaitKeyAfterReplies(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepResolveReplies(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepSendReply(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepWaitReplySync(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepSendCancelReply(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepWaitCancelSync(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepShowWaitMessageA(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepShowWaitMessageB(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepConfirmMenuChoice(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepOpenConfirmMenu(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepResolveConfirm(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepSendConfirm(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepBeginConfirm(PokemonTradeWork *work);
static void PokemonTradeNegotiation_ShowOfferSummary(PokemonTradeWork *work, int index);
static BOOL PokemonTradeNegotiation_PollOfferCursorKeys(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepReturnFromSummary(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepWaitSelectionDelay(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepBrowseOffers(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepOpenSummaryFromBrowse(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepOfferActionChoice(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepOpenOfferActionMenu(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepSendOfferMon(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepSendOfferIndex(PokemonTradeWork *work);
static BOOL PokemonTradeNegotiation_TrySelectOffer(PokemonTradeWork *work, int index);
static void PokemonTradeNegotiation_StepRebuildSceneAfterWipe(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepWaitMessageThenWipe(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepSendDeclineConfirm(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepBeginDeclineConfirm(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepDeclineMenuChoice(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepOpenDeclineMenu(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepBrowseOffersMain(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepWaitInputAfterMessage(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepShowNoOfferMessage(PokemonTradeWork *work);
static void PokemonTradeNegotiation_SetupWindowRegsOffers(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepWaitWipeBrowse(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepBuildBrowseScene(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepWaitWipeToBrowse(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepWipeToBrowse(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepSendReady(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepWaitReadySync(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepSendCheckResult(PokemonTradeWork *work);
static void PokemonTradeNegotiation_AbortHttpRequest(void *work, int code, int type, int error);
static void PokemonTradeNegotiation_StepPollMonCheck(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepStartMonCheck(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepRetryMonCheck(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepBeginMonCheckWipe(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepResolveFinalAgree(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepSendFinalAgree(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepSendFinalReady(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepWaitMessageThenContinue(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepBeginFinalReady(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepFinalAgreeMenuChoice(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepOpenFinalAgreeMenu(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepWaitFinalMessage(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepBeginFinalWait(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepCancelMenuChoice(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepOpenCancelMenu(PokemonTradeWork *work);
static void PokemonTradeNegotiation_StepWaitTouchRelease(PokemonTradeWork *work);
static BOOL PokemonTradeNegotiation_SendOfferMon(PokemonTradeWork *work, PartyPkm *pkm, int command);

// The six Pokémon on the screen, the three of each player
static TouchRect sNegotiationPkmRects[] = {
    { 0x18, 0x44, 0x08, 0x78 }, { 0x48, 0x74, 0x08, 0x78 }, { 0x78, 0xa4, 0x08, 0x78 }, { 0x18, 0x44, 0x88, 0xf8 },
    { 0x48, 0x74, 0x88, 0xf8 }, { 0x78, 0xa4, 0x88, 0xf8 }, { TOUCH_RECT_END },
};

static void PokemonTrade_SetSyncRange(NetHandle *handle, u32 timing, PokemonTradeWork *work) {
    if (PokemonTrade_IsNetwork(work)) {
        NetHandle_SendTimingPair(handle, timing, 8);
    }
}

static void PokemonTrade_UpdatePickedIcon(PokemonTradeWork *work) {
    if (GCTX_HIDIsUsingTouch()) {
        PokemonTrade2D_MovePickedIconActor(work, -1);
    } else if (work->cursor != -1) {
        PokemonTrade2D_MovePickedIconActor(work, work->cursor);
    }
}

BOOL PokemonTrade_CanTradeMon(PokemonTradeWork *work, BoxPkm *pkm) {
    // The fields of a Pokémon that keep it from a negotiated trade
    static const u32 sBlockedFields[] = {
        0x69, 0x6a, 0x6b, 0x6c, 0x33, 0x34, 0x2c, 0x2f, 0x30, 0x31, 0x32, 0x66, 0x67, 0x68, 0x2e,
    };
    u32 species;
    BOOL wasEncrypted;
    BOOL found;
    u32 i = 0;
    species = PML_PkmGetParam(pkm, PKM_PARAM_SPECIES, NULL);
    if (work->type == TRADE_TYPE_GTS_NEGOTIATION) {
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

static BOOL PokemonTrade_TickWifiTimer(PokemonTradeWork *work) {
    if (work->waitTimer != 0) {
        if (PokemonTrade_IsWifiMode(work)) {
            work->waitTimer--;
        } else {
            work->waitTimer = 0;
        }
    }
    if (work->waitTimer == 0) {
        return TRUE;
    }
    return FALSE;
}

void PokemonTradeNegotiation_FreeOfferMons(PokemonTradeWork *work) {
    int side, i;
    for (side = 0; side < 2; side++) {
        for (i = 0; i < 3; i++) {
            if (work->negotiationPkm[side][i] != NULL) {
                GFL_HeapFree(work->negotiationPkm[side][i]);
                work->negotiationPkm[side][i] = NULL;
            }
        }
    }
}

void PokemonTradeNegotiation_ClearOfferSlots(PokemonTradeWork *work) {
    int side, i;
    for (side = 0; side < 2; side++) {
        for (i = 0; i < 3; i++) {
            work->negotiationSlot[side][i] = -1;
            work->negotiationBox[side][i] = -1;
            if (work->negotiationPkm[side][i] != NULL) {
                MI_CpuFill8(work->negotiationPkm[side][i], 0, PokemonParty_GetPkmRawSize());
            }
        }
    }
}

// The number of Pokémon this player offers
static int PokemonTradeNegotiation_CountOwnOffers(PokemonTradeWork *work) {
    int i;
    int count = 0;
    for (i = 0; i < 3; i++) {
        if (work->negotiationSlot[0][i] != -1 && work->negotiationBox[0][i] != -1) {
            count++;
        }
    }
    return count;
}

BOOL PokemonTradeNegotiation_CheckCancelTouch(PokemonTradeWork *work) {
    if (work->type == TRADE_TYPE_GTS_NEGOTIATION) {
        if (work->menuWindow == NULL) {
            PokemonTradeSave_OpenTaskMenuWindow(work, PokemonTrade_Text_LogOut);
        }
        if (PokemonTradeSave_IsTouchOutsideArea(work)) {
            PokemonTrade_ClearNetAutoExit(work);
            PokemonTrade_SetState(work, PokemonTrade_FadeOutToEnd);
            return TRUE;
        }
    }
    return FALSE;
}

void PokemonTradeNegotiation_CloseCancelMenu(PokemonTradeWork *work, u32 showActor, u32 showButton) {
    if (work->type == TRADE_TYPE_GTS_NEGOTIATION) {
        PokemonTradeSave_CloseTaskMenuWindow(work, showActor, showButton);
    }
}

BOOL PokemonTradeNegotiation_CanConfirmOffers(PokemonTradeWork *work) {
    BoxSaveAccessor *boxes = GameData_GetBoxSaveAccessor(work->gameData);
    int offered = PokemonTradeNegotiation_CountOwnOffers(work);
    int count = PokemonParty_GetPkmCount(GameData_GetParty(work->gameData)) + howManyTotalPokesAreInBoxes(boxes);
    if (count == 2 && offered >= 1) {
        return TRUE;
    }
    if (count > 2 && offered >= 2) {
        return TRUE;
    }
    return FALSE;
}

BOOL PokemonTradeNegotiation_HasOffer(PokemonTradeWork *work) {
    int i;
    if (PokemonTrade_IsNegotiationType(work)) {
        for (i = 0; i < 3; i++) {
            if (work->negotiationSlot[0][i] != -1 && work->negotiationBox[0][i] != -1) {
                return TRUE;
            }
        }
    } else if (work->selectSlot != -1 && work->selectBox != -1) {
        return TRUE;
    }
    return FALSE;
}

int PokemonTradeNegotiation_FindOfferIndex(PokemonTradeWork *work, int box, int slot) {
    int i;
    for (i = 0; i < 3; i++) {
        if (slot == work->negotiationSlot[0][i] && box == work->negotiationBox[0][i]) {
            return i;
        }
    }
    return -1;
}

void PokemonTradeNegotiation_StoreRemoteOffer(PokemonTradeWork *work, int index, PartyPkm *pkm) {
    work->negotiationSlot[1][index] = index;
    work->negotiationBox[1][index] = index;
    if (work->negotiationPkm[1][index] == NULL) {
        work->negotiationPkm[1][index] =
            GFL_HeapAllocate(work->heapId, PokemonParty_GetPkmRawSize(), TRUE, "pokemontrade_nego.c", 293);
    }
    MI_CpuCopy8(pkm, work->negotiationPkm[1][index], PokemonParty_GetPkmRawSize());
}

// The free place among a side's offers for a Pokémon, or -1 if it is offered already
int PokemonTradeNegotiation_FindFreeOfferIndex(PokemonTradeWork *work, int side, int slot, int box) {
    int i;
    for (i = 0; i < 3; i++) {
        if (slot == work->negotiationSlot[side][i] && box == work->negotiationBox[side][i]) {
            return -1;
        }
    }
    for (i = 0; i < 3; i++) {
        if (work->negotiationSlot[side][i] == -1) {
            return i;
        }
    }
    return 2;
}

static int PokemonTradeNegotiation_AddOffer(PokemonTradeWork *work, int side, int slot, int box, PartyPkm *pkm) {
    int i;
    for (i = 0; i < 3; i++) {
        if (slot == work->negotiationSlot[side][i] && box == work->negotiationBox[side][i]) {
            return -1;
        }
    }
    for (i = 0; i < 3; i++) {
        if (work->negotiationSlot[side][i] == -1 || i == 2) {
            work->negotiationSlot[side][i] = slot;
            work->negotiationBox[side][i] = box;
            if (work->negotiationPkm[side][i] == NULL) {
                work->negotiationPkm[side][i] =
                    GFL_HeapAllocate(work->heapId, PokemonParty_GetPkmRawSize(), TRUE, "pokemontrade_nego.c", 335);
            }
            MI_CpuCopy8(pkm, work->negotiationPkm[side][i], PokemonParty_GetPkmRawSize());
            PokemonTradeNegotiation_ShowOfferSlotMon(work, side, pkm);
            return i;
        }
    }
    return -1;
}

void PokemonTradeNegotiation_RemoveOffer(PokemonTradeWork *work, int side, int index) {
    work->negotiationSlot[side][index] = -1;
    work->negotiationBox[side][index] = -1;
    if (work->negotiationPkm[side][index] != NULL) {
        GFL_HeapFree(work->negotiationPkm[side][index]);
    }
    work->negotiationPkm[side][index] = NULL;
}

void PokemonTradeNegotiation_RegisterIconResources(PokemonTradeWork *work, u32 vram) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(7, work->heapId);
    u16 offset = vram == 1 ? 0x60 : 0;
    work->objResource[TRADE_OBJRES_PLTT_NEGOTIATION] =
        CellActorSystem_LoadPlttEx(arc, PokemonIcon_GetPaletteFile(), vram, offset, work->heapId);
    work->objResource[TRADE_OBJRES_CELL_NEGOTIATION] =
        CellActorSystem_LoadCellAnims(arc, PokemonIcon_GetCellFile_Sub(), getOBJTileMapping_MainEng(), work->heapId);
    GFL_ArcToolFree(arc);
}

void PokemonTradeNegotiation_ReleaseIconResources(PokemonTradeWork *work) {
    if (work->objResource[TRADE_OBJRES_PLTT_NEGOTIATION] != 0) {
        CellActorSystem_FreePltt(work->objResource[TRADE_OBJRES_PLTT_NEGOTIATION]);
        work->objResource[TRADE_OBJRES_PLTT_NEGOTIATION] = 0;
    }
    if (work->objResource[TRADE_OBJRES_CELL_NEGOTIATION] != 0) {
        CellActorSystem_FreeCellAnims(work->objResource[TRADE_OBJRES_CELL_NEGOTIATION]);
        work->objResource[TRADE_OBJRES_CELL_NEGOTIATION] = 0;
    }
}

BOOL PokemonTradeNegotiation_AddSelectedAsOffer(PokemonTradeWork *work, int slot, int box) {
    PartyPkm *pkm;
    int index;
    NetHandle_GetOwn();
    pkm = PokemonTrade_CopyPartyPkm(work->boxes, work->selectBox, work->selectSlot, work);
    if (PokemonTrade_IsNetwork(work)) {
        u32 i = 0;
        index = PokemonTradeNegotiation_AddOffer(work, 0, slot, box, pkm);
        if (index != -1) {
            if (!PokemonTradeNegotiation_SendOfferMon(work, work->negotiationPkm[0][index],
                                                      TRADE_NET_COMMAND_OFFER + index)) {
                PokemonTradeNegotiation_RemoveOffer(work, 0, index);
                GFL_HeapFree(pkm);
                return FALSE;
            }
            // The data was printed here
            for (i = 0; i < PokemonParty_GetPkmRawSize(); i++) {
            }
        }
    } else {
        index = PokemonTradeNegotiation_AddOffer(work, 0, slot, box, pkm);
    }
    if (index == -1) {
        GFL_HeapFree(pkm);
        return TRUE;
    }
    PokemonTrade2D_CreateOfferIconActor(work, 0, index, pkm, 1, 0);
    GFL_HeapFree(pkm);
    return TRUE;
}

void PokemonTradeNegotiation_DrawPlayerNames(PokemonTradeWork *work) {
    u32 xs[] = { 1, 17 };
    PlayerInfo *infos[2];
    BmpWindow *window;
    int i;
    infos[0] = work->myInfo;
    infos[1] = work->partnerInfo;
    GFL_BGSystemLoadNCLRDefault(getUINarcIdx(), 31, 0, 0x1a0, 0x20, work->heapId);
    if (work->headerWindow != NULL) {
        BmpWindow_Free(work->headerWindow);
        BmpWindow_Free(work->nameWindow);
    }
    window = BmpWindow_CreateDynamic(3, 0, 0, 32, 2, 13, FALSE);
    work->headerWindow = window;
    GFL_TextRndUpdateColorIndexLUT(14, 15, 0);
    if (work->type == TRADE_TYPE_GTS_NEGOTIATION && work->wantedLevel[0] != -1) {
        GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_TradeWanted, work->drawString);
        GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(window), 8, 2, work->drawString, work->font);
        GFL_MessageDataLoadStringBuffer(work->messageData, work->wantedLevel[0] + PokemonTrade_Text_Any,
                                        work->drawString);
        GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(window), 136, 2, work->drawString, work->font);
    }
    BmpWindow_FlushChar(window);
    BmpWindow_FlushMap(window);
    window = BmpWindow_CreateDynamic(3, 0, 3, 32, 8, 5, FALSE);
    work->nameWindow = window;
    for (i = 0; i < 2; i++) {
        if (infos[i] != NULL) {
            int x;
            int msg;
            if (work->type == TRADE_TYPE_GTS_NEGOTIATION && work->wantedKind[i] != -1) {
                msg = PokemonTrade_Text_PokemonWants;
            } else {
                msg = PokemonTrade_Text_Empty_51;
            }
            GFL_TextRndUpdateColorIndexLUT(1, 2, 0);
            GFL_MessageDataLoadStringBuffer(work->messageData, msg, work->drawTemplate);
            copyVarForText(work->wordSet, 0, infos[i]);
            GFL_WordSetFormatStringBuffer(work->wordSet, work->drawString, work->drawTemplate);
            x = xs[i] * 8;
            GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(window), x, 2, work->drawString, work->font);
            if (work->type == TRADE_TYPE_GTS_NEGOTIATION && work->wantedKind[i] != -1) {
                GFL_TextRndUpdateColorIndexLUT(3, 4, 0);
                GFL_MessageDataLoadStringBuffer(work->messageData, work->wantedKind[i] + PokemonTrade_Text_AnyPokemon,
                                                work->drawString);
                GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(window), x + 4, 34, work->drawString, work->font);
            }
        }
    }
    BmpWindow_FlushChar(window);
    BmpWindow_FlushMap(window);
    GFL_BGSystemQueueScriptLoad(3);
}

void PokemonTradeNegotiation_DrawOfferStatusLabel(PokemonTradeWork *work, int side, u32 msg, BOOL force) {
    u32 xs[] = { 2, 19 };
    BmpWindow *window;
    if (force || (work->statusLabels[side] != TRADE_STATUS_DRAWN && work->showStatusLabels &&
                  PokemonTrade_IsNegotiationType(work))) {
        if (work->sideWindows[side] != NULL) {
            BmpWindow_Free(work->sideWindows[side]);
        }
        work->sideWindows[side] = BmpWindow_CreateDynamic(3, xs[side], 16, 12, 2, 5, FALSE);
        window = work->sideWindows[side];
        GFL_TextRndUpdateColorIndexLUT(5, 6, 0);
        msg += 115;
        GFL_MessageDataLoadStringBuffer(work->messageData, msg, work->drawString);
        GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(window), 0, 0, work->drawString, work->font);
        BmpWindow_FlushChar(window);
        BmpWindow_FlushMap(window);
        GFL_BGSystemQueueScriptLoad(3);
        work->statusLabels[side] = TRADE_STATUS_DRAWN;
    }
}

void PokemonTradeNegotiation_DeleteHeaderWindows(PokemonTradeWork *work) {
    if (work->sideWindows[0] != NULL) {
        BmpWindow_ClearScreen(work->sideWindows[0]);
        BmpWindow_Free(work->sideWindows[0]);
        work->sideWindows[0] = NULL;
    }
    if (work->sideWindows[1] != NULL) {
        BmpWindow_ClearScreen(work->sideWindows[1]);
        BmpWindow_Free(work->sideWindows[1]);
        work->sideWindows[1] = NULL;
    }
    if (work->headerWindow != NULL) {
        BmpWindow_ClearScreen(work->headerWindow);
        BmpWindow_Free(work->headerWindow);
        work->headerWindow = NULL;
    }
    if (work->nameWindow != NULL) {
        BmpWindow_ClearScreen(work->nameWindow);
        BmpWindow_Free(work->nameWindow);
        work->nameWindow = NULL;
    }
    GFL_BGSystemQueueScriptLoad(3);
}

static void PokemonTradeNegotiation_StepQuitMenuChoice(PokemonTradeWork *work) {
    if (AppTaskMenu_IsFlashFinished(work->menu)) {
        u8 choice = AppTaskMenu_GetCursorPosition(work->menu);
        PokemonTradeSave_CloseTaskMenu(work);
        PokemonTradeSave_CloseMessageWindowClear(work);
        work->menu = NULL;
        switch (choice) {
        case 0:
            GFL_WipeSet(WIPE_MODE_MAIN, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, work->heapId);
            PokemonTrade_SetState(work, PokemonTradeNegotiation_StepOpenSummaryFromBrowse);
            break;
        case 1:
            PokemonTrade_ResetTouchbarBackButton(work);
            PokemonTradeNegotiation_SetupWindowRegsOffers(work);
            PokemonTrade_UpdatePickedIcon(work);
            PokemonTrade_SetState(work, PokemonTradeNegotiation_StepBrowseOffersMain);
            break;
        }
    }
}

static void PokemonTradeNegotiation_StepOpenQuitMenu(PokemonTradeWork *work) {
    u32 items[] = { PokemonTrade_Text_Summary, PokemonTrade_Text_Cancel };
    PokemonTradeSave_OpenTaskMenu(work, items, NELEMS(items));
    TouchBar_SetIconVisible(work->touchBar, TOUCHBAR_ICON_RETURN, FALSE);
    PokemonTrade_SetState(work, PokemonTradeNegotiation_StepQuitMenuChoice);
}

static void PokemonTradeNegotiation_StepWaitSync25(PokemonTradeWork *work) {
    NetHandle_GetOwn();
    if (PokemonTrade_IsNetwork(work) && !NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0x19, 8)) {
        PokemonTradeNegotiation_CheckCancelTouch(work);
        return;
    }
    PokemonTradeSave_CloseMessageWindowClear(work);
    PokemonTradeNegotiation_CloseCancelMenu(work, 0, 0);
    PokemonTrade_ResetTouchbarBackButton(work);
    PokemonTrade_UpdatePickedIcon(work);
    PokemonTrade_SetState(work, PokemonTradeNegotiation_StepBrowseOffersMain);
}

static void PokemonTradeNegotiation_StepSendSync25(PokemonTradeWork *work) {
    NetHandle_GetOwn();
    if (PokemonTradeSave_IsMessagePrintDone(work)) {
        PokemonTrade_SetSyncRange(NetHandle_GetOwn(), 0x19, work);
        PokemonTrade_SetState(work, PokemonTradeNegotiation_StepWaitSync25);
    }
}

// After the message of why the trade can't go on, waits for a key or the screen before waiting for the other player
static void PokemonTradeNegotiation_StepWaitKeyAfterReplies(PokemonTradeWork *work) {
    NetHandle_GetOwn();
    if (PokemonTradeSave_IsMessagePrintDone(work) && (PokemonTrade_GetPressedKeys() || PokemonTrade_GetTouched())) {
        GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_AwaitingFriendsDecisionPlease,
                                        work->stringBuffer);
        PokemonTradeSave_OpenMessageWindowTop(work);
        PokemonTradeSave_ShowTimeIcon(work);
        PokemonTrade_SetState(work, PokemonTradeNegotiation_StepSendSync25);
    }
}

static void PokemonTradeNegotiation_StepResolveReplies(PokemonTradeWork *work) {
    int msg;
    int myId = PokemonTrade_GetMyNetId();
    int otherId = 1 - myId;
    int mine, other;
    if (!PokemonTradeSave_IsMessagePrintDone(work) || !PokemonTrade_TickWifiTimer(work)) {
        return;
    }
    if (PokemonTrade_IsNetwork(work) && !NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0x1d, 8)) {
        PokemonTradeNegotiation_CheckCancelTouch(work);
        return;
    }
    PokemonTradeNegotiation_CloseCancelMenu(work, 0, 0);
    if (work->command[myId] == TRADE_SELECT_NEGOTIATION_TRADE &&
        work->command[otherId] == TRADE_SELECT_NEGOTIATION_TRADE) {
        PokemonTrade_SetSyncRange(NetHandle_GetOwn(), 13, work);
        PokemonTrade_SetState(work, PokemonTrade_StepWaitCursorSync);
        return;
    }
    mine = work->command[myId];
    other = work->command[otherId];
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
    GFL_MessageDataLoadStringBuffer(work->messageData, msg, work->stringBuffer);
    PokemonTradeSave_OpenMessageWindowTop(work);
    work->command[0] = TRADE_SELECT_NONE;
    work->command[1] = TRADE_SELECT_NONE;
    PokemonTrade_SetState(work, PokemonTradeNegotiation_StepWaitKeyAfterReplies);
}

static void PokemonTradeNegotiation_StepSendReply(PokemonTradeWork *work) {
    u8 command = TRADE_SELECT_NEGOTIATION_TRADE;
    if (PokemonTrade_IsSelfMonReady(work)) {
        command = TRADE_SELECT_LAST_PKM;
    } else if (PokemonTrade_IsCurrentSideMonInvalid(work)) {
        command = TRADE_SELECT_BAD_PKM;
    } else if (PokemonTrade_IsOtherSideMonInvalid(work)) {
        command = TRADE_SELECT_PARTNER_BAD_PKM;
    } else if (PokemonTrade_IsMonTradeable(work)) {
        command = TRADE_SELECT_MAIL_FULL;
    }
    if (GFL_NetSendCommand(NetHandle_GetOwn(), TRADE_NET_COMMAND_SELECT, 1, &command)) {
        PokemonTrade_SetSyncRange(NetHandle_GetOwn(), 0x1d, work);
        PokemonTrade_SetState(work, PokemonTradeNegotiation_StepResolveReplies);
    }
}

static void PokemonTradeNegotiation_StepWaitReplySync(PokemonTradeWork *work) {
    if (!PokemonTrade_IsNetwork(work)) {
        work->command[0] = TRADE_SELECT_NEGOTIATION_TRADE;
        work->command[1] = TRADE_SELECT_NEGOTIATION_TRADE;
        PokemonTrade_SetState(work, PokemonTradeNegotiation_StepResolveReplies);
        return;
    }
    if (!NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0x1e, 8)) {
        PokemonTradeNegotiation_CheckCancelTouch(work);
        return;
    }
    PokemonTradeNegotiation_CloseCancelMenu(work, 0, 0);
    PokemonTrade_SetState(work, PokemonTradeNegotiation_StepSendReply);
}

static void PokemonTradeNegotiation_StepSendCancelReply(PokemonTradeWork *work) {
    if (PokemonTrade_SendSelect(TRADE_SELECT_NEGOTIATION_CANCEL)) {
        PokemonTrade_SetSyncRange(NetHandle_GetOwn(), 0x1d, work);
        PokemonTrade_SetState(work, PokemonTradeNegotiation_StepResolveReplies);
    }
}

static void PokemonTradeNegotiation_StepWaitCancelSync(PokemonTradeWork *work) {
    if (!PokemonTrade_IsNetwork(work)) {
        work->command[0] = TRADE_SELECT_NEGOTIATION_CANCEL;
        work->command[1] = TRADE_SELECT_NEGOTIATION_CANCEL;
        PokemonTrade_SetState(work, PokemonTradeNegotiation_StepResolveReplies);
        return;
    }
    if (!NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0x1e, 8)) {
        PokemonTradeNegotiation_CheckCancelTouch(work);
        return;
    }
    PokemonTradeNegotiation_CloseCancelMenu(work, 0, 0);
    PokemonTrade_SetState(work, PokemonTradeNegotiation_StepSendCancelReply);
}

static void PokemonTradeNegotiation_StepShowWaitMessageA(PokemonTradeWork *work) {
    PokemonTrade_SetSyncRange(NetHandle_GetOwn(), 0x1e, work);
    GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_AwaitingFriendsDecisionPlease,
                                    work->stringBuffer);
    PokemonTradeSave_OpenMessageWindowTop(work);
    PokemonTradeSave_ShowTimeIcon(work);
    work->waitTimer = 120;
    PokemonTrade_SetState(work, PokemonTradeNegotiation_StepWaitReplySync);
}

static void PokemonTradeNegotiation_StepShowWaitMessageB(PokemonTradeWork *work) {
    PokemonTrade_SetSyncRange(NetHandle_GetOwn(), 0x1e, work);
    GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_AwaitingFriendsDecisionPlease,
                                    work->stringBuffer);
    PokemonTradeSave_OpenMessageWindowTop(work);
    PokemonTradeSave_ShowTimeIcon(work);
    work->waitTimer = 120;
    PokemonTrade_SetState(work, PokemonTradeNegotiation_StepWaitCancelSync);
}

static void PokemonTradeNegotiation_StepConfirmMenuChoice(PokemonTradeWork *work) {
    if (AppTaskMenu_IsFlashFinished(work->menu)) {
        u8 choice = AppTaskMenu_GetCursorPosition(work->menu);
        PokemonTradeSave_CloseTaskMenu(work);
        PokemonTradeSave_CloseMessageWindowClear(work);
        work->menu = NULL;
        switch (choice) {
        case 0:
            PokemonTrade_SetState(work, PokemonTradeNegotiation_StepShowWaitMessageA);
            break;
        case 1:
            PokemonTrade_SetState(work, PokemonTradeNegotiation_StepShowWaitMessageB);
            break;
        }
    }
}

static void PokemonTradeNegotiation_StepOpenConfirmMenu(PokemonTradeWork *work) {
    if (PokemonTradeSave_IsMessagePrintDone(work)) {
        u32 items[] = { PokemonTrade_Text_Trade, PokemonTrade_Text_Cancel };
        PokemonTradeSave_OpenTaskMenu(work, items, NELEMS(items));
        GFL_BGSystemSetEnabledBGsA(0x1f);
        TouchBar_SetIconVisible(work->touchBar, TOUCHBAR_ICON_RETURN, FALSE);
        PokemonTrade_SetState(work, PokemonTradeNegotiation_StepConfirmMenuChoice);
    }
}

static void PokemonTradeNegotiation_StepResolveConfirm(PokemonTradeWork *work) {
    int msg;
    int i;
    int myId = PokemonTrade_GetMyNetId();
    int otherId = 1 - myId;
    if (!PokemonTradeSave_IsMessagePrintDone(work) || !PokemonTrade_TickWifiTimer(work)) {
        return;
    }
    if (PokemonTrade_IsNetwork(work) && !NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0x1c, 8)) {
        PokemonTradeNegotiation_CheckCancelTouch(work);
        return;
    }
    PokemonTradeNegotiation_CloseCancelMenu(work, 0, 0);
    if (work->command[myId] == TRADE_SELECT_NEGOTIATION_CHOOSE &&
        work->command[otherId] == TRADE_SELECT_NEGOTIATION_CHOOSE) {
        GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_OkTrade, work->stringBufferTemplate);
        for (i = 0; i < 2; i++) {
            loadPokemonNicknameToStringBuffer(work->wordSet, i, PokemonTrade_GetPkm(work, i));
        }
        GFL_WordSetFormatStringBuffer(work->wordSet, work->stringBuffer, work->stringBufferTemplate);
        PokemonTradeSave_OpenMessageWindowTop(work);
        PokemonTrade_SetState(work, PokemonTradeNegotiation_StepOpenConfirmMenu);
        return;
    }
    if (work->command[otherId] == TRADE_SELECT_NEGOTIATION_RESELECT) {
        work->waitTimer = 120;
        msg = PokemonTrade_Text_OtherTrainerCanceledTrade_2;
        if (work->type == TRADE_TYPE_GTS_NEGOTIATION && work->checkCount >= 3) {
            PokemonTrade_ClearNetAutoExit(work);
            PokemonTrade_SetState(work, PokemonTrade_FadeOutToEnd);
            return;
        }
    } else if (work->command[myId] == TRADE_SELECT_NEGOTIATION_RESELECT) {
        work->waitTimer = 120;
        msg = PokemonTrade_Text_TradeCanceledPleaseSelect;
        if (work->type == TRADE_TYPE_GTS_NEGOTIATION && work->checkCount >= 3) {
            PokemonTrade_ClearNetAutoExit(work);
            PokemonTrade_SetState(work, PokemonTrade_FadeOutToEnd);
            return;
        }
    }
    GFL_MessageDataLoadStringBuffer(work->messageData, msg, work->stringBuffer);
    PokemonTradeSave_OpenMessageWindowTop(work);
    work->command[0] = TRADE_SELECT_NONE;
    work->command[1] = TRADE_SELECT_NONE;
    if (PokemonTrade_IsNetwork(work)) {
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x19, 8);
    }
    work->timer = 0;
    PokemonTrade_SetState(work, PokemonTradeNegotiation_StepWaitMessageThenWipe);
}

static void PokemonTradeNegotiation_StepSendConfirm(PokemonTradeWork *work) {
    if (PokemonTrade_SendSelect(TRADE_SELECT_NEGOTIATION_CHOOSE)) {
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x1c, 8);
        PokemonTrade_SetState(work, PokemonTradeNegotiation_StepResolveConfirm);
    }
}

static void PokemonTradeNegotiation_StepBeginConfirm(PokemonTradeWork *work) {
    GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_AwaitingFriendsDecisionPlease,
                                    work->stringBuffer);
    PokemonTradeSave_OpenMessageWindowTop(work);
    PokemonTradeSave_ShowTimeIcon(work);
    work->waitTimer = 120;
    if (!PokemonTrade_IsNetwork(work)) {
        PartyPkm *pkm;
        u32 size;
        work->command[0] = TRADE_SELECT_NEGOTIATION_CHOOSE;
        work->command[1] = TRADE_SELECT_NEGOTIATION_CHOOSE;
        pkm = work->negotiationPkm[0][0];
        PokemonTrade_SetSideMon(work, 1, pkm);
        size = PokemonParty_GetPkmRawSize();
        MI_CpuCopy8(pkm, PokemonTrade_GetPkm(work, 1), size);
        PokemonTrade_SetState(work, PokemonTradeNegotiation_StepResolveConfirm);
    } else {
        PokemonTrade_SetState(work, PokemonTradeNegotiation_StepSendConfirm);
    }
}

// Shows the other player's Pokémon across from the one chosen
static void PokemonTradeNegotiation_ShowOfferSummary(PokemonTradeWork *work, int index) {
    int slot = index % 3;
    int side = index / 3;
    int other = 1 - side;
    PartyPkm *pkm = work->negotiationPkm[other][slot];
    if (PokemonTrade_IsMonValid((u8 *)pkm)) {
        PokemonTradeSave_ShowSummaryMon(work, pkm, other, 1);
        PokemonTrade2D_UpdateOfferIconHighlight(work, side, slot);
    }
}

static BOOL PokemonTradeNegotiation_PollOfferCursorKeys(PokemonTradeWork *work) {
    BOOL moved = FALSE;
    if (PokemonTrade_GetPressedKeys() == PAD_KEY_RIGHT) {
        work->cursor = (work->cursor + 3) % 6;
        moved = TRUE;
    }
    if (PokemonTrade_GetPressedKeys() == PAD_KEY_LEFT) {
        work->cursor = (work->cursor - 3) % 6;
        if (work->cursor < 0) {
            work->cursor += 6;
        }
        moved = TRUE;
    }
    if (PokemonTrade_GetPressedKeys() == PAD_KEY_UP) {
        if (work->cursor == 0 || work->cursor == 3) {
            work->cursor += 3;
        }
        work->cursor--;
        moved = TRUE;
    }
    if (PokemonTrade_GetPressedKeys() == PAD_KEY_DOWN) {
        if (work->cursor == 2 || work->cursor == 5) {
            work->cursor -= 3;
        }
        work->cursor++;
        moved = TRUE;
    }
    return moved;
}

static void PokemonTradeNegotiation_StepReturnFromSummary(PokemonTradeWork *work) {
    if (GFL_WipeIsFinished()) {
        ArcTool *arc;
        GFL_BGSystemSetBGEnabled(3, FALSE);
        PokemonTrade2D_UpdateOfferIconHighlight(work, -1, -1);
        PokemonTradeSave_CloseSummaryPage(work, 0);
        arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEMONTRADE, work->heapId);
        // The library takes the palette offset as a u16, which the prototype doesn't say
        GFL_G2DIOLoadNSCRSync(arc, 11, 2, 0, (u16)work->bg2Chars, 0, FALSE, work->heapId);
        GFL_ArcToolFree(arc);
        PokemonTrade3D_AddUnitAndInit(work, 0);
        GFL_BGSystemQueueScriptLoad(3);
        work->inSummary = 0;
        if (PokemonTrade_IsMonValid((u8 *)PokemonTrade_GetPkm(work, 1))) {
            PokemonTrade_SetSideMon(work, 1, PokemonTrade_GetPkm(work, 1));
        }
        if (PokemonTrade_IsMonValid((u8 *)PokemonTrade_GetPkm(work, 0))) {
            PokemonTrade_SetSideMon(work, 0, PokemonTrade_GetPkm(work, 0));
        }
        PokemonTradeNegotiation_SetupWindowRegsOffers(work);
        PokemonTrade_UpdatePickedIcon(work);
        PokemonTrade_SetState(work, PokemonTradeNegotiation_StepBrowseOffersMain);
        PokemonTrade_ResetTouchbarBackButton(work);
        GFL_WipeSet(WIPE_MODE_MAIN, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, work->heapId);
    }
}

static void PokemonTradeNegotiation_StepWaitSelectionDelay(PokemonTradeWork *work) {
    int wait = 3;
    if (GFL_NetIsWifi()) {
        wait = 10;
    }
    if (work->timer > wait) {
        PokemonTrade_SetState(work, PokemonTradeNegotiation_StepBrowseOffers);
    }
}

static void PokemonTradeNegotiation_StepBrowseOffers(PokemonTradeWork *work) {
    int index;
    GFL_BGSystemSetBGEnabled(3, TRUE);
    if (!GFL_WipeIsFinished()) {
        return;
    }
    TouchBar_Main(work->touchBar);
    if (TouchBar_GetDecided(work->touchBar) == TOUCHBAR_ICON_RETURN) {
        GFL_WipeSet(WIPE_MODE_MAIN, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, work->heapId);
        PokemonTrade_SetState(work, PokemonTradeNegotiation_StepReturnFromSummary);
        return;
    }
    if (TouchBar_GetTouched(work->touchBar) != TOUCHBAR_ICON_NONE) {
        return;
    }
    index = GFL_HIDGetTouchPressedRect(sNegotiationPkmRects);
    if (index != TOUCH_RECT_NONE) {
        GCTX_HIDSetUsingTouch(TRUE);
        work->cursor = index;
        PokemonTrade2D_MovePickedIconActor(work, -1);
        PokemonTradeNegotiation_ShowOfferSummary(work, work->cursor);
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        work->timer = 0;
        PokemonTrade_SetState(work, PokemonTradeNegotiation_StepWaitSelectionDelay);
        return;
    }
    if (GCTX_HIDIsUsingTouch() && PokemonTrade_GetPressedKeys()) {
        GCTX_HIDSetUsingTouch(FALSE);
        PokemonTrade2D_MovePickedIconActor(work, work->cursor);
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        work->timer = 0;
        PokemonTrade_SetState(work, PokemonTradeNegotiation_StepWaitSelectionDelay);
        return;
    }
    if (PokemonTradeNegotiation_PollOfferCursorKeys(work)) {
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        PokemonTrade2D_MovePickedIconActor(work, work->cursor);
        PokemonTradeNegotiation_ShowOfferSummary(work, work->cursor);
        work->timer = 0;
        PokemonTrade_SetState(work, PokemonTradeNegotiation_StepWaitSelectionDelay);
    }
}

static void PokemonTradeNegotiation_StepOpenSummaryFromBrowse(PokemonTradeWork *work) {
    if (GFL_WipeIsFinished()) {
        u16 index = work->cursor;
        int slot = index % 3;
        int side = index / 3;
        PartyPkm *pkm = work->negotiationPkm[1 - side][slot];
        work->inSummary = 1;
        if (pkm != NULL && PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES_VALID, NULL)) {
            PokemonTradeSave_OpenSummaryScreen(work, pkm);
            PokemonTrade2D_UpdateOfferIconHighlight(work, side, slot);
        }
        PokemonTradeNegotiation_SetupWindowRegsOffers(work);
        GFL_WipeSet(WIPE_MODE_MAIN, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, work->heapId);
        PokemonTrade_ResetTouchbarBackButton(work);
        PokemonTrade_UpdatePickedIcon(work);
        PokemonTrade_SetState(work, PokemonTradeNegotiation_StepBrowseOffers);
    }
}

static void PokemonTradeNegotiation_StepOfferActionChoice(PokemonTradeWork *work) {
    if (AppTaskMenu_IsFlashFinished(work->menu)) {
        u8 choice = AppTaskMenu_GetCursorPosition(work->menu);
        PokemonTradeSave_CloseTaskMenu(work);
        PokemonTradeSave_CloseMessageWindowClear(work);
        work->menu = NULL;
        switch (choice) {
        case 0:
            PokemonTrade_SetState(work, PokemonTradeNegotiation_StepBeginConfirm);
            break;
        case 1:
            GFL_WipeSet(WIPE_MODE_MAIN, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, work->heapId);
            TouchBar_SetIconActive(work->touchBar, TOUCHBAR_ICON_RETURN, FALSE);
            PokemonTrade_SetState(work, PokemonTradeNegotiation_StepOpenSummaryFromBrowse);
            break;
        case 2:
            PokemonTradeNegotiation_SetupWindowRegsOffers(work);
            PokemonTrade_ResetTouchbarBackButton(work);
            PokemonTrade_UpdatePickedIcon(work);
            PokemonTrade_SetState(work, PokemonTradeNegotiation_StepBrowseOffersMain);
            break;
        }
    }
}

static void PokemonTradeNegotiation_StepOpenOfferActionMenu(PokemonTradeWork *work) {
    u32 items[] = { PokemonTrade_Text_Trade, PokemonTrade_Text_Summary, PokemonTrade_Text_Cancel };
    PokemonTradeSave_OpenTaskMenu(work, items, NELEMS(items));
    TouchBar_SetIconVisible(work->touchBar, TOUCHBAR_ICON_RETURN, FALSE);
    PokemonTrade_SetState(work, PokemonTradeNegotiation_StepOfferActionChoice);
}

static void PokemonTradeNegotiation_StepSendOfferMon(PokemonTradeWork *work) {
    if (work->awaitingMonAck != 1) {
        if (!PokemonTrade_IsNetwork(work) || GFL_NetSendCommand(NetHandle_GetOwn(), TRADE_NET_COMMAND_MON,
                                                                PokemonParty_GetPkmRawSize(), work->recvPkm[2])) {
            work->awaitingMonAck = 1;
            PokemonTrade_SetState(work, PokemonTradeNegotiation_StepOpenOfferActionMenu);
        }
    }
}

static void PokemonTradeNegotiation_StepSendOfferIndex(PokemonTradeWork *work) {
    if (PokemonTrade_IsNetwork(work)) {
        u8 inParty = PokemonTrade_GetSideValue(work, 0);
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
    PokemonTrade_SetState(work, PokemonTradeNegotiation_StepSendOfferMon);
}

// Chooses one of the six Pokémon, returning whether it is there
static BOOL PokemonTradeNegotiation_TrySelectOffer(PokemonTradeWork *work, int index) {
    int side = index / 3;
    int slot = index % 3;
    if (index != -1) {
        if (work->negotiationSlot[1 - side][slot] != -1) {
            PartyPkm *pkm = work->negotiationPkm[1 - side][slot];
            u32 value = work->negotiationInParty[1 - side][slot];
            if (pkm != NULL && PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES_VALID, NULL)) {
                work->cursor = index;
                GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                TouchBar_SetIconVisible(work->touchBar, TOUCHBAR_ICON_RETURN, FALSE);
                if (side != 0) {
                    PokemonTrade_SetState(work, PokemonTradeNegotiation_StepOpenQuitMenu);
                } else {
                    PokemonTrade_SetSideMon(work, side, pkm);
                    MI_CpuCopy8(pkm, work->recvPkm[2], PokemonParty_GetPkmRawSize());
                    PokemonTrade_SetSideValue(work, 0, value);
                    PokemonTrade_SetState(work, PokemonTradeNegotiation_StepSendOfferIndex);
                }
                return TRUE;
            }
        }
    }
    return FALSE;
}

static void PokemonTradeNegotiation_StepRebuildSceneAfterWipe(PokemonTradeWork *work) {
    if (GFL_WipeIsFinished()) {
        PokemonTrade_DeleteAllResources(work);
        PokemonTrade2D_SetDisplayConfig(0);
        PokemonTrade2D_SetupSubBgs(work);
        work->cellActorUnit = CellActorUnit_Create(340, 0, work->heapId);
        PokemonTradeSave_CreateMessageResources(work);
        PokemonTrade2D_RegisterIconSpriteResources(work);
        PokemonTrade2D_CreateBoxIconActors(work);
        PokemonTrade2D_LoadBackgroundGfx(work);
        PokemonTrade2D_CreateFontResource(work);
        PokemonTrade2D_LoadMainGfxAndMessageWindow(work);
        PokemonTrade3D_AddUnitAndInit(work, 0);
        GFL_BGSystemSetEnabledBGsA(0x1f);
        GFL_BGSystemSetEnabledBGsB(0x1e);
        PokemonTrade_CreateTouchBar(work);
        GFL_NetSetIconScreen(FALSE, work->heapId);
        GXS_SetVisibleWnd(GX_WNDMASK_NONE);
        PokemonTrade_SetState(work, PokemonTrade_StepResetForNewRound);
    }
}

static void PokemonTradeNegotiation_StepWaitMessageThenWipe(PokemonTradeWork *work) {
    NetHandle_GetOwn();
    if (PokemonTradeSave_IsMessagePrintDone(work) && PokemonTrade_TickWifiTimer(work) && work->timer >= 120) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, work->heapId);
        PokemonTrade_SetState(work, PokemonTradeNegotiation_StepRebuildSceneAfterWipe);
    }
}

static void PokemonTradeNegotiation_StepSendDeclineConfirm(PokemonTradeWork *work) {
    if (PokemonTrade_SendSelect(TRADE_SELECT_NEGOTIATION_RESELECT)) {
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x1c, 8);
        PokemonTrade_SetState(work, PokemonTradeNegotiation_StepResolveConfirm);
    }
}

static void PokemonTradeNegotiation_StepBeginDeclineConfirm(PokemonTradeWork *work) {
    GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_AwaitingFriendsDecisionPlease,
                                    work->stringBuffer);
    PokemonTradeSave_OpenMessageWindowTop(work);
    PokemonTradeSave_ShowTimeIcon(work);
    work->waitTimer = 120;
    PokemonTrade_SetState(work, PokemonTradeNegotiation_StepSendDeclineConfirm);
}

static void PokemonTradeNegotiation_StepDeclineMenuChoice(PokemonTradeWork *work) {
    if (AppTaskMenu_IsFlashFinished(work->menu)) {
        u8 choice = AppTaskMenu_GetCursorPosition(work->menu);
        PokemonTradeSave_CloseTaskMenu(work);
        PokemonTradeSave_CloseMessageWindowClear(work);
        work->menu = NULL;
        if (choice == 0) {
            PokemonTrade_SetState(work, PokemonTradeNegotiation_StepBeginDeclineConfirm);
        } else {
            PokemonTradeSave_CloseMessageWindowClear(work);
            PokemonTrade_ResetTouchbarBackButton(work);
            PokemonTrade_UpdatePickedIcon(work);
            PokemonTrade_SetState(work, PokemonTradeNegotiation_StepBrowseOffersMain);
        }
    }
}

static void PokemonTradeNegotiation_StepOpenDeclineMenu(PokemonTradeWork *work) {
    if (PokemonTradeSave_IsMessagePrintDone(work)) {
        u32 items[] = { PokemonTrade_Text_Yes, PokemonTrade_Text_No };
        PokemonTradeSave_OpenTaskMenuAt(work, items, NELEMS(items), 32, 12);
        PokemonTrade_SetState(work, PokemonTradeNegotiation_StepDeclineMenuChoice);
    }
}

static void PokemonTradeNegotiation_StepBrowseOffersMain(PokemonTradeWork *work) {
    int index;
    TouchBar_Main(work->touchBar);
    if (TouchBar_GetDecided(work->touchBar) == TOUCHBAR_ICON_RETURN) {
        GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_WillReselectPokemonWant,
                                        work->stringBuffer);
        PokemonTradeSave_OpenMessageWindowTop(work);
        TouchBar_SetIconActive(work->touchBar, TOUCHBAR_ICON_RETURN, FALSE);
        PokemonTrade_UpdatePickedIcon(work);
        PokemonTrade_SetState(work, PokemonTradeNegotiation_StepOpenDeclineMenu);
        return;
    }
    if (TouchBar_GetTouched(work->touchBar) != TOUCHBAR_ICON_NONE) {
        return;
    }
    index = GFL_HIDGetTouchPressedRect(sNegotiationPkmRects);
    if (index != TOUCH_RECT_NONE) {
        GCTX_HIDSetUsingTouch(TRUE);
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        PokemonTrade2D_MovePickedIconActor(work, -1);
        if (PokemonTradeNegotiation_TrySelectOffer(work, index)) {
            return;
        }
    }
    if (GCTX_HIDIsUsingTouch() && PokemonTrade_GetPressedKeys()) {
        work->cursor %= 6;
        if (work->cursor < 0) {
            work->cursor = 0;
        }
        PokemonTrade2D_MovePickedIconActor(work, work->cursor);
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        return;
    }
    if (PokemonTrade_GetPressedKeys() == PAD_BUTTON_A && PokemonTradeNegotiation_TrySelectOffer(work, work->cursor)) {
        return;
    }
    if (PokemonTradeNegotiation_PollOfferCursorKeys(work)) {
        PokemonTrade2D_MovePickedIconActor(work, work->cursor);
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
    }
}

static void PokemonTradeNegotiation_StepWaitInputAfterMessage(PokemonTradeWork *work) {
    if (PokemonTrade_TickWifiTimer(work) && PokemonTradeSave_IsMessagePrintDone(work) &&
        (PokemonTrade_GetPressedKeys() || PokemonTrade_GetTouched())) {
        if (GCTX_HIDIsUsingTouch()) {
            PokemonTrade2D_MovePickedIconActor(work, -1);
        } else {
            PokemonTrade2D_MovePickedIconActor(work, 0);
        }
        PokemonTradeSave_CloseMessageWindowClear(work);
        PokemonTrade_ResetTouchbarBackButton(work);
        PokemonTrade_SetState(work, PokemonTradeNegotiation_StepBrowseOffersMain);
    }
}

static void PokemonTradeNegotiation_StepShowNoOfferMessage(PokemonTradeWork *work) {
    GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_PleaseSelectPokemonOut, work->stringBuffer);
    PokemonTradeSave_OpenMessageWindowTop(work);
    work->waitTimer = 120;
    PokemonTrade_SetState(work, PokemonTradeNegotiation_StepWaitInputAfterMessage);
}

// Shows the upper screen's window over the other player's side
static void PokemonTradeNegotiation_SetupWindowRegsOffers(PokemonTradeWork *work) {
    G2x_SetBlendBrightness_(REG_DB_BLDCNT_ADDR, 0x1b, -8);
    G2S_SetWnd0InsidePlane(0x1f, TRUE);
    G2S_SetWnd0Position(128, 0, 255, 169);
    G2S_SetWndOutsidePlane(0x1f, FALSE);
    GXS_SetVisibleWnd(GX_WNDMASK_W0);
    GFL_BGSystemSetBGEnabled(3, TRUE);
    GFL_BGSystemSetBGEnabled(5, TRUE);
    GFL_BGSystemSetBGEnabled(4, TRUE);
}

static void PokemonTradeNegotiation_StepWaitWipeBrowse(PokemonTradeWork *work) {
    if (PokemonTrade2D_StepCursorSlide(work)) {
        if (GCTX_HIDIsUsingTouch()) {
            PokemonTrade2D_MovePickedIconActor(work, -1);
            work->cursor = 0;
        } else {
            PokemonTrade2D_MovePickedIconActor(work, 0);
            work->cursor = 0;
        }
        if (GFL_WipeIsFinished()) {
            PokemonTradeNegotiation_SetupWindowRegsOffers(work);
            PokemonTrade_SetState(work, PokemonTradeNegotiation_StepShowNoOfferMessage);
        }
    }
}

static void PokemonTradeNegotiation_StepBuildBrowseScene(PokemonTradeWork *work) {
    PokemonTrade2D_FreeMainResources(work);
    PokemonTradeNegotiation_UpdateOfferMarkers(work);
    PokemonTradeNegotiation_ResetMarkers(work);
    PokemonTrade2D_DeleteAllOfferIconActors(work);
    PokemonTradeNegotiation_ReleaseIconResources(work);
    PokemonTrade2D_DeleteBoxWindows(work);
    PokemonTradeNegotiation_DeleteHeaderWindows(work);
    PokemonTrade2D_DeleteAllBoxIcons(work);
    PokemonTradeNegotiation_RegisterIconResources(work, 1);
    GFL_BGSystemFillScriptAsync(6, 0);
    CellActor_SetVisible(work->actors[2], FALSE);
    TouchBar_SetIconVisible(work->touchBar, TOUCHBAR_ICON_RETURN, TRUE);
    TouchBar_SetIconActive(work->touchBar, TOUCHBAR_ICON_RETURN, FALSE);
    PokemonTradeSave_DrawOfferListWindows(work, 6);
    work->bgScrollX = 0;
    work->bgScrollPending = 1;
    PokemonTrade2D_SetupCursorBg(work);
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, work->heapId);
    PokemonTrade_SetState(work, PokemonTradeNegotiation_StepWaitWipeBrowse);
}

static void PokemonTradeNegotiation_StepWaitWipeToBrowse(PokemonTradeWork *work) {
    if (GFL_WipeIsFinished()) {
        PokemonTrade_SetState(work, PokemonTradeNegotiation_StepBuildBrowseScene);
    }
}

static void PokemonTradeNegotiation_StepWipeToBrowse(PokemonTradeWork *work) {
    if (!PokemonTrade_IsNetwork(work) || work->partnerReady != 0) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, work->heapId);
        PokemonTrade_SetState(work, PokemonTradeNegotiation_StepWaitWipeToBrowse);
    }
}

static void PokemonTradeNegotiation_StepSendReady(PokemonTradeWork *work) {
    NetHandle *handle = NetHandle_GetOwn();
    if (PokemonTrade_IsNetwork(work)) {
        u8 data = 1;
        if (GFL_NetSendCommand(handle, TRADE_NET_COMMAND_READY, 1, &data)) {
            PokemonTrade_SetState(work, PokemonTradeNegotiation_StepWipeToBrowse);
        }
    } else {
        PokemonTrade_SetState(work, PokemonTradeNegotiation_StepWipeToBrowse);
    }
}

static void PokemonTradeNegotiation_StepWaitReadySync(PokemonTradeWork *work) {
    if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0x15, 8)) {
        int msg;
        u8 result = work->checkResult;
        if (result == TRADE_CHECK_OK && work->partnerCheckResult == TRADE_CHECK_OK) {
            PokemonTrade_SetState(work, PokemonTradeNegotiation_StepSendReady);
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
        } else if ((work->partnerCheckResult & TRADE_CHECK_HTTP_ERRORS) == TRADE_CHECK_HTTP_ERRORS) {
            msg = PokemonTrade_Text_CommunicationErrorErrorCode_4;
        } else if (work->partnerCheckResult != TRADE_CHECK_OK) {
            msg = PokemonTrade_Text_ThereOneMoreParty;
        } else {
            msg = PokemonTrade_Text_OtherTrainerHasPokemon;
        }
        GFL_MessageDataLoadStringBuffer(work->messageData, msg, work->stringBuffer);
        PokemonTradeSave_OpenMessageWindowTop(work);
        work->waitTimer = 120;
        work->timer = 0;
        PokemonTrade_SetState(work, PokemonTradeNegotiation_StepWaitMessageThenWipe);
    }
}

static void PokemonTradeNegotiation_StepSendCheckResult(PokemonTradeWork *work) {
    NetHandle *handle = NetHandle_GetOwn();
    work->checkedPkmRenamed = 0;
    if (GFL_NetSendCommand(handle, TRADE_NET_COMMAND_CHECK_RESULT, 1, &work->checkResult)) {
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x15, 8);
        if (work->type == TRADE_TYPE_WIFICLUB) {
            DWCWrapper_SetMic(FALSE);
        }
        PokemonTrade_SetState(work, PokemonTradeNegotiation_StepWaitReadySync);
    }
}

static void PokemonTradeNegotiation_AbortHttpRequest(void *arg, int code, int type, int error) {
    PokemonTradeWork *work = arg;
    if (work->http != NULL) {
        NHttpRap_EndRequest(work->http);
        NHttpRap_Destroy(work->http);
        work->http = NULL;
        DWCWrapperCommon_EndSubHeap();
    }
}

// Waits for the server's check of the other player's Pokémon
static void PokemonTradeNegotiation_StepPollMonCheck(PokemonTradeWork *work) {
    int i;
    u8 count = 0;
    void *response;
    int status = NHttpRap_GetStatus(work->http);
    int result = NHttpRap_Poll(work->http);
    if (result == 0 && status == 200) {
        response = NHttpRap_GetAnswer(work->http);
        work->checkResult = NHttpRap_GetCheckStatus(response);
        if (work->checkResult == TRADE_CHECK_INVALID && work->checkedPkmRenamed == 0) {
            for (i = 0; i < 3; i++) {
                if (PokemonTrade_IsMonValid((u8 *)work->negotiationPkm[1][i])) {
                    PartyPkm *pkm = work->negotiationPkm[1][i];
                    if (NHttpRap_GetCheckResult(response, count)) {
                        u32 item = PokemonParty_GetParam(pkm, PKM_PARAM_ITEM, NULL);
                        MessageData *messageData =
                            GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_NAME_INPUT, work->heapId);
                        StringBuf *name = GFL_MessageDataLoadStringBufferNew(messageData, MESSAGE_INVALID_PKM_TRAINER);
                        GFL_MessageDataFree(messageData);
                        if (PML_ItemIsMail(item)) {
                            MailData *mail = CreateMailData(work->heapId);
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
            work->checkedPkmRenamed = 1;
            PokemonTrade_SetState(work, PokemonTradeNegotiation_StepStartMonCheck);
        } else {
            PokemonTrade_SetState(work, PokemonTradeNegotiation_StepSendCheckResult);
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
        work->checkResult = error;
        NHttpRap_EndRequest(work->http);
        PokemonTrade_SetState(work, PokemonTradeNegotiation_StepSendCheckResult);
    }
    if (work->http != NULL) {
        NHttpRap_FreePostData(work->http);
        NHttpRap_Destroy(work->http);
        work->http = NULL;
        DWCWrapperCommon_EndSubHeap();
        DWCWrapper_SetErrorFunc(NULL, NULL);
    }
}

// Sends the other player's Pokémon to the server to be checked
static void PokemonTradeNegotiation_StepStartMonCheck(PokemonTradeWork *work) {
    int i;
    int count = 0;
    DWCWrapperCommon_SetSubHeap(13, 0x10000, work->heapId);
    work->http = NHttpRap_Create(work->heapId, PlayerInfo_GetProfileId(work->myInfo), work->param->buffer);
    DWCWrapper_SetErrorFunc(PokemonTradeNegotiation_AbortHttpRequest, work);
    for (i = 0; i < 3; i++) {
        if (PokemonTrade_IsMonValid((u8 *)work->negotiationPkm[1][i])) {
            count++;
        }
    }
    NHttpRap_BeginPost(work->http, work->heapId, PokemonParty_GetPkmRawSize() * count, 2);
    for (i = 0; i < 3; i++) {
        if (PokemonTrade_IsMonValid((u8 *)work->negotiationPkm[1][i])) {
            NHttpRap_AddPostData(work->http, work->negotiationPkm[1][i], PokemonParty_GetPkmRawSize());
        }
    }
    NHttpRap_SendValidate(work->http);
    NHttpRap_StartRequest(work->http);
    PokemonTrade_SetState(work, PokemonTradeNegotiation_StepPollMonCheck);
}

static void PokemonTradeNegotiation_StepRetryMonCheck(PokemonTradeWork *work) {
    if (GFL_WipeIsFinished()) {
        PokemonTrade2D_DeleteAllBoxIcons(work);
        GFL_BGSystemSetEnabledBGsB(4);
        killBrightnessEitherEngine(4);
        work->checkCount++;
        if (work->checkCount >= 3) {
            PokemonTrade_ClearNetAutoExit(work);
            PokemonTrade_SetState(work, PokemonTrade_FadeOutToEnd);
            return;
        }
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x1f, 8);
        PokemonTrade_SetState(work, PokemonTradeNegotiation_StepStartMonCheck);
    }
}

static void PokemonTradeNegotiation_StepBeginMonCheckWipe(PokemonTradeWork *work) {
    GFL_WipeSet(WIPE_MODE_SUB, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, work->heapId);
    if (work->type == TRADE_TYPE_WIFICLUB) {
        DWCWrapper_SetMic(TRUE);
    }
    PokemonTrade_SetState(work, PokemonTradeNegotiation_StepRetryMonCheck);
}

static void PokemonTradeNegotiation_StepResolveFinalAgree(PokemonTradeWork *work) {
    int msg;
    int myId = PokemonTrade_GetMyNetId();
    int otherId = 1 - myId;
    if (!PokemonTrade_IsNetwork(work)) {
        myId = 0;
        otherId = 1;
    }
    if (PokemonTrade_IsNetwork(work) && !NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0x1a, 8)) {
        PokemonTradeNegotiation_CheckCancelTouch(work);
        return;
    }
    PokemonTradeNegotiation_CloseCancelMenu(work, 0, 0);
    work->showStatusLabels = 0;
    work->statusLabels[0] = TRADE_STATUS_DRAWN;
    work->statusLabels[1] = TRADE_STATUS_DRAWN;
    if (work->command[myId] == TRADE_SELECT_NEGOTIATION_AGREE &&
        work->command[otherId] == TRADE_SELECT_NEGOTIATION_AGREE) {
        PokemonTradeNegotiation_DrawOfferStatusLabel(work, 0, TRADE_STATUS_SELECTED, TRUE);
        PokemonTradeNegotiation_DrawOfferStatusLabel(work, 1, TRADE_STATUS_SELECTED, TRUE);
        if (work->type == TRADE_TYPE_GTS_NEGOTIATION) {
            PokemonTrade_SetState(work, PokemonTradeNegotiation_StepBeginMonCheckWipe);
            return;
        }
        PokemonTrade_SetState(work, PokemonTradeNegotiation_StepSendReady);
        return;
    }
    if (work->command[myId] == TRADE_SELECT_END && work->command[otherId] == TRADE_SELECT_END) {
        work->param->next = 3;
        PokemonTrade_SetState(work, PokemonTrade_FadeOutToEnd);
        return;
    }
    if (work->command[otherId] == TRADE_SELECT_END) {
        msg = PokemonTrade_Text_TradeHasBeenCanceled;
    } else if (work->command[myId] == TRADE_SELECT_END) {
        msg = PokemonTrade_Text_OtherTrainerApparentlyWants;
    }
    GFL_MessageDataLoadStringBuffer(work->messageData, msg, work->stringBuffer);
    PokemonTradeSave_OpenMessageWindowTop(work);
    work->command[0] = TRADE_SELECT_NONE;
    work->command[1] = TRADE_SELECT_NONE;
    work->statusLabels[0] = TRADE_STATUS_SELECTING;
    work->statusLabels[1] = TRADE_STATUS_SELECTING;
    PokemonTrade_SetState(work, PokemonTrade_StepShowWaitMessageA);
}

static void PokemonTradeNegotiation_StepSendFinalAgree(PokemonTradeWork *work) {
    NetHandle *handle = NetHandle_GetOwn();
    if (PokemonTrade_IsNetwork(work)) {
        u8 data = TRADE_STATUS_SELECTED;
        if (GFL_NetSendCommand(handle, TRADE_NET_COMMAND_STATUS, 1, &data)) {
            PokemonTrade_SetState(work, PokemonTradeNegotiation_StepResolveFinalAgree);
        }
    } else {
        PokemonTrade_SetState(work, PokemonTradeNegotiation_StepResolveFinalAgree);
    }
}

static void PokemonTradeNegotiation_StepSendFinalReady(PokemonTradeWork *work) {
    NetHandle *handle = NetHandle_GetOwn();
    if (PokemonTradeSave_IsMessagePrintDone(work)) {
        if (PokemonTrade_IsNetwork(work)) {
            u8 command = TRADE_SELECT_NEGOTIATION_AGREE;
            if (GFL_NetSendCommand(handle, TRADE_NET_COMMAND_SELECT, 1, &command)) {
                NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x1a, 8);
                PokemonTrade_SetState(work, PokemonTradeNegotiation_StepSendFinalAgree);
            }
        } else {
            work->command[0] = TRADE_SELECT_NEGOTIATION_AGREE;
            work->command[1] = TRADE_SELECT_NEGOTIATION_AGREE;
            PokemonTrade_SetState(work, PokemonTradeNegotiation_StepSendFinalAgree);
        }
    }
}

static void PokemonTradeNegotiation_StepWaitMessageThenContinue(PokemonTradeWork *work) {
    NetHandle_GetOwn();
    if (PokemonTradeSave_IsMessagePrintDone(work)) {
        PokemonTrade_SetState(work, PokemonTrade_StepRebuildBrowseScene);
    }
}

static void PokemonTradeNegotiation_StepBeginFinalReady(PokemonTradeWork *work) {
    GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_AwaitingFriendsDecisionPlease,
                                    work->stringBuffer);
    PokemonTradeSave_OpenMessageWindowTop(work);
    PokemonTradeSave_ShowTimeIcon(work);
    work->waitTimer = 120;
    PokemonTrade_SetState(work, PokemonTradeNegotiation_StepSendFinalReady);
}

static void PokemonTradeNegotiation_StepFinalAgreeMenuChoice(PokemonTradeWork *work) {
    if (AppTaskMenu_IsFlashFinished(work->menu)) {
        u8 choice = AppTaskMenu_GetCursorPosition(work->menu);
        PokemonTradeSave_CloseTaskMenu(work);
        PokemonTradeSave_CloseMessageWindowClear(work);
        work->menu = NULL;
        if (choice == 0) {
            PokemonTrade_SetState(work, PokemonTradeNegotiation_StepBeginFinalReady);
        } else {
            PokemonTradeSave_CloseMessageWindowClear(work);
            PokemonTrade_SetState(work, PokemonTradeNegotiation_StepWaitMessageThenContinue);
        }
    }
}

static void PokemonTradeNegotiation_StepOpenFinalAgreeMenu(PokemonTradeWork *work) {
    if (PokemonTradeSave_IsMessagePrintDone(work)) {
        u32 items[] = { PokemonTrade_Text_Yes, PokemonTrade_Text_No };
        PokemonTradeSave_OpenTaskMenuAt(work, items, NELEMS(items), 32, 12);
        PokemonTrade_SetState(work, PokemonTradeNegotiation_StepFinalAgreeMenuChoice);
    }
}

static void PokemonTradeNegotiation_StepWaitFinalMessage(PokemonTradeWork *work) {
    PokemonTrade_GetMyNetId();
    if (PokemonTradeSave_IsMessagePrintDone(work) && PokemonTrade_TickWifiTimer(work)) {
        GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_OkSelectOneEach, work->stringBuffer);
        PokemonTradeSave_OpenMessageWindowTop(work);
        PokemonTrade_SetState(work, PokemonTradeNegotiation_StepOpenFinalAgreeMenu);
    }
}

static void PokemonTradeNegotiation_StepBeginFinalWait(PokemonTradeWork *work) {
    GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_AwaitingFriendsDecisionPlease,
                                    work->stringBuffer);
    PokemonTradeSave_OpenMessageWindowTop(work);
    PokemonTradeSave_ShowTimeIcon(work);
    work->waitTimer = 120;
    PokemonTrade_SetState(work, PokemonTradeNegotiation_StepWaitFinalMessage);
}

static void PokemonTradeNegotiation_StepCancelMenuChoice(PokemonTradeWork *work) {
    if (AppTaskMenu_IsFlashFinished(work->menu)) {
        u8 choice = AppTaskMenu_GetCursorPosition(work->menu);
        PokemonTradeSave_CloseTaskMenu(work);
        PokemonTradeSave_CloseMessageWindowClear(work);
        work->menu = NULL;
        if (choice == 0) {
            PokemonTrade_SetState(work, PokemonTradeNegotiation_StepBeginFinalWait);
        } else {
            PokemonTradeSave_CloseMessageWindowClear(work);
            PokemonTrade_SetState(work, PokemonTrade_StepRebuildBrowseScene);
        }
    }
}

static void PokemonTradeNegotiation_StepOpenCancelMenu(PokemonTradeWork *work) {
    if (PokemonTradeSave_IsMessagePrintDone(work)) {
        u32 items[] = { PokemonTrade_Text_Yes, PokemonTrade_Text_No };
        PokemonTradeSave_OpenTaskMenuAt(work, items, NELEMS(items), 32, 12);
        PokemonTrade_SetState(work, PokemonTradeNegotiation_StepCancelMenuChoice);
    }
}

void PokemonTradeNegotiation_StepShowCancelMessage(PokemonTradeWork *work) {
    GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_OkSelection, work->stringBuffer);
    PokemonTradeSave_OpenMessageWindowTop(work);
    TouchBar_SetIconActive(work->touchBar, TOUCHBAR_ICON_RETURN, FALSE);
    PokemonTrade_SetState(work, PokemonTradeNegotiation_StepOpenCancelMenu);
    PokemonTradeSave_SetupWindowRegsSummary(work);
}

// Whether the Pokémon at a place of the strip is held or offered
BOOL PokemonTradeNegotiation_IsMonOwnOffer(PokemonTradeWork *work, int column, int row) {
    int i;
    int box = PokemonTrade_GetColumnBox(column, work);
    int slot = PokemonTrade_GetColumnSlot(column, row);
    if (work->heldSlot == slot && work->heldBox == box) {
        return TRUE;
    }
    if (PokemonTrade_IsNegotiationType(work)) {
        for (i = 0; i < 3; i++) {
            if (work->negotiationSlot[0][i] != -1 && slot == work->negotiationSlot[0][i] &&
                box == work->negotiationBox[0][i]) {
                return TRUE;
            }
        }
    } else if (work->selectSlot == slot && work->selectBox == box && work->heldSlot == -1 && work->heldBox == -1) {
        return TRUE;
    }
    return FALSE;
}

BOOL PokemonTradeNegotiation_IsMonPeerSelected(PokemonTradeWork *work, int column, int row) {
    int box = PokemonTrade_GetColumnBox(column, work);
    int slot = PokemonTrade_GetColumnSlot(column, row);
    if (work->targetSlot == slot && work->targetBox == box) {
        return TRUE;
    }
    return FALSE;
}

static void PokemonTradeNegotiation_StepWaitTouchRelease(PokemonTradeWork *work) {
    if (!GFL_HIDIsTouchHeld()) {
        PokemonTrade_SetState(work, PokemonTrade_StepRebuildBrowseScene);
    }
}

void PokemonTradeNegotiation_StepSendOfferRemoval(PokemonTradeWork *work) {
    int index = PokemonTradeNegotiation_FindOfferIndex(work, work->targetBox, work->targetSlot);
    if (!PokemonTrade_IsNetwork(work) ||
        GFL_NetSendCommand(NetHandle_GetOwn(), TRADE_NET_COMMAND_WITHDRAW, sizeof(index), &index)) {
        work->selectSlot = -1;
        work->selectBox = -1;
        work->heldSlot = -1;
        work->heldBox = -1;
        work->targetSlot = -1;
        work->targetBox = -1;
        if (index != -1) {
            PokemonTradeNegotiation_RemoveOffer(work, 0, index);
            PokemonTrade2D_DeleteOfferIconActor(work, 0, index);
        }
        PokemonTrade_SetState(work, PokemonTradeNegotiation_StepWaitTouchRelease);
    }
}

void PokemonTradeNegotiation_InitOfferMarkers(PokemonTradeWork *work) {
    int i;
    if (PokemonTrade_IsNegotiationType(work)) {
        for (i = 0; i < 4; i++) {
            PokemonTrade2D_CreateMarkerActor(work, i);
        }
    }
}

void PokemonTradeNegotiation_SetOfferMarkersState(PokemonTradeWork *work, BOOL visible) {
    int i;
    if (PokemonTrade_IsNegotiationType(work)) {
        for (i = 0; i < 4; i++) {
            PokemonTrade2D_SetMarkerActorVisible(work, i, visible);
        }
    }
}

void PokemonTradeNegotiation_UpdateOfferMarkers(PokemonTradeWork *work) {
    int i;
    if (PokemonTrade_IsNegotiationType(work)) {
        for (i = 0; i < 4; i++) {
            PokemonTrade2D_DeleteMarkerActor(work, i);
        }
    }
}

void PokemonTradeNegotiation_PollMarkerTouch(PokemonTradeWork *work) {
    u32 x, y;
    u8 index;
    if (PokemonTrade_IsNegotiationType(work) && GFL_HIDGetTouchPressedPoint(&x, &y) && x >= 8 && x < 104 && y >= 144 &&
        y < 168) {
        index = (x - 8) / 24;
        if (index >= 4) {
            index = 3;
        }
        PokemonTrade2D_SetMarkerActorAnim(work, index);
        PokemonTradeNegotiation_FlashMarker(work, index, 0);
        if (PokemonTrade_IsNetwork(work)) {
            GFL_NetSendCommand(NetHandle_GetOwn(), TRADE_NET_COMMAND_STAMP, 1, &index);
        }
    }
}

void PokemonTradeNegotiation_TickMarkerTimers(PokemonTradeWork *work) {
    int i;
    if (PokemonTrade_IsNegotiationType(work)) {
        for (i = 0; i < 2; i++) {
            if (work->stampTimers[i] != 0) {
                work->stampTimers[i]--;
                if (work->stampTimers[i] == 0) {
                    PokemonTrade2D_DeleteMarkerButtonPair(work, i);
                }
            }
        }
    }
}

void PokemonTradeNegotiation_FlashMarker(PokemonTradeWork *work, u32 index, int side) {
    if (PokemonTrade_IsNegotiationType(work)) {
        PokemonTrade2D_CreateMarkerButtonActor(work, index, side);
        work->stampTimers[side] = 60;
        if (!GFL_SoundIsPlaying(SEQ_SE_SELECT3)) {
            GFL_SoundSEPlay(SEQ_SE_SELECT3);
        }
    }
}

void PokemonTradeNegotiation_ResetMarkers(PokemonTradeWork *work) {
    int i;
    if (PokemonTrade_IsNegotiationType(work)) {
        for (i = 0; i < 2; i++) {
            PokemonTrade2D_DeleteMarkerButtonPair(work, i);
        }
        PokemonTrade2D_ReleaseMarkerResources(work);
    }
}

void PokemonTradeNegotiation_ExitMarkers(PokemonTradeWork *work) {
    if (PokemonTrade_IsNegotiationType(work)) {
        PokemonTrade2D_RegisterMarkerResources(work);
    }
}

void PokemonTradeNegotiation_ShowOfferSlotMon(PokemonTradeWork *work, int side, PartyPkm *pkm) {
    PokemonTrade2D_SetOfferIconsVisible(work, side, FALSE);
    if (work->offerCardTimers[side] != 0) {
        PokemonTradeSave_DeletePartnerOfferCard(work, side);
        PokemonTrade3D_DeleteMultiCellSpriteSlot(work, side);
    }
    PokemonTrade2D_LoadMonPalette(work, side, pkm);
    PokemonTradeSave_DrawPartnerOfferCard(work, side, pkm);
    GFL_BGSystemQueueScriptLoad(1);
    PokemonTrade3D_AddPokemonMultiCellSpriteFlipped(work, side, 1 - side, pkm, 1 - side, 1);
}

void PokemonTradeNegotiation_TickOfferSlotTimers(PokemonTradeWork *work) {
    int i;
    for (i = 0; i < 2; i++) {
        if (work->offerCardTimers[i] != 0) {
            work->offerCardTimers[i]--;
            PokemonTrade2D_SetOfferIconsVisible(work, i, FALSE);
            if (work->offerCardTimers[i] == 0) {
                PokemonTradeSave_DeletePartnerOfferCard(work, i);
                GFL_BGSystemFillScriptArea(1, 0, i * 16, 0, 16, 24, 16);
                GFL_BGSystemQueueScriptLoad(1);
                PokemonTrade3D_DeleteMultiCellSpriteSlot(work, i);
                PokemonTrade2D_SetOfferIconsVisible(work, i, TRUE);
            }
        }
    }
}

static BOOL PokemonTradeNegotiation_SendOfferMon(PokemonTradeWork *work, PartyPkm *pkm, int command) {
    NetHandle *handle = NetHandle_GetOwn();
    if (work->awaitingMonAck) {
        return FALSE;
    }
    MI_CpuCopy8(pkm, work->recvPkm[2], PokemonParty_GetPkmRawSize());
    if (!GFL_NetSendCommandToMachine(handle, 0xff, command, PokemonParty_GetPkmRawSize(), work->recvPkm[2], 0, FALSE,
                                     TRUE)) {
        return FALSE;
    }
    work->awaitingMonAck = 1;
    return TRUE;
}
