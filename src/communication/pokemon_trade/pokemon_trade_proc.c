// The ROM names this file pokemontrade_proc.c.
#include "types.h"
#include "app/ui/ui_scene.h"
#include "app/ui/ui_touch_bar.h"
#include "communication/pokemon_trade/pokemon_trade_2d.h"
#include "communication/pokemon_trade/pokemon_trade_3d.h"
#include "communication/pokemon_trade/pokemon_trade_local.h"
#include "communication/pokemon_trade/pokemon_trade_message.h"
#include "communication/pokemon_trade/pokemon_trade_negotiation.h"
#include "communication/pokemon_trade/pokemon_trade_proc.h"
#include "communication/pokemon_trade/pokemon_trade_save.h"
#include "communication/pokemon_trade/pokemon_trade_touch_bar.h"
#include "constants/arc.h"
#include "constants/pokemon.h"
#include "constants/sound.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_fade.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "gfl/net/net_command.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_handle.h"
#include "gfl/net/net_state.h"
#include "gfl/net/net_system.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nitro/math.h"
#include "pml/pml_country_region.h"
#include "pml/pml_hm_check.h"
#include "pml/pml_item.h"
#include "pml/pml_multi_cell_sprite.h"
#include "pml/pml_pokemon_party.h"
#include "system/game/game_data.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_box.h"
#include "system/save_data/save_data_pokedex.h"
#include "system/save_data/save_data_save_control.h"
#include "system/save_data/save_data_unity_tower.h"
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

// The trade's procs and the steps of the trade: choosing a Pokémon, the menus, the messages between the machines

static BOOL PokemonTrade_IsMailBoxFull(PokemonTradeWork *wk);
static void PokemonTrade_UpdateBGM(PokemonTradeWork *wk);
static void PokemonTrade_RequestBoxRedraw(PokemonTradeWork *wk);
static void PokemonTrade_UpdateDragState(PokemonTradeWork *wk);
static void PokemonTrade_UpdateDragIcon(PokemonTradeWork *wk);
static void PokemonTrade_ClearDragIcon(PokemonTradeWork *wk);
static void PokemonTrade_ShowDragIcon(PokemonTradeWork *wk);
static void PokemonTrade_BeginDrag(PokemonTradeWork *wk, CellActor *icon, int column, int row, BoxPkm *pkm);
static void PokemonTrade_StepNone(PokemonTradeWork *wk);
static void *PokemonTrade_GetMonRecvBuffer(int netId, void *work, int size);
static void *PokemonTrade_GetOfferRecvBuffer(int netId, void *work, int size);
static void *PokemonTrade_GetNetIdOffset(int netId, void *work, int size);
static void PokemonTrade_RecvPlayerMonA(int netId, int size, const void *data, void *work, NetHandle *handle);
static void PokemonTrade_RecvMonCopy(int netId, int size, const void *data, void *work, NetHandle *handle);
static void PokemonTrade_RecvMonChunkCommon(int netId, int size, const void *data, PokemonTradeWork *work,
                                            NetHandle *handle, int index);
static void PokemonTrade_RecvMonChunk0(int netId, int size, const void *data, void *work, NetHandle *handle);
static void PokemonTrade_RecvMonChunk1(int netId, int size, const void *data, void *work, NetHandle *handle);
static void PokemonTrade_RecvMonChunk2(int netId, int size, const void *data, void *work, NetHandle *handle);
static void PokemonTrade_RecvOfferMonCommon(u32 value, int index, int netId, PokemonTradeWork *wk, NetHandle *handle);
static void PokemonTrade_RecvOfferMon0(int netId, int size, const void *data, void *work, NetHandle *handle);
static void PokemonTrade_RecvOfferMon1(int netId, int size, const void *data, void *work, NetHandle *handle);
static void PokemonTrade_RecvOfferMon2(int netId, int size, const void *data, void *work, NetHandle *handle);
static void PokemonTrade_RecvPlayerFlag(int netId, int size, const void *data, void *work, NetHandle *handle);
static void PokemonTrade_RecvPeerSelection(int netId, int size, const void *data, void *work, NetHandle *handle);
static void PokemonTrade_RecvBoxColors(int netId, int size, const void *data, void *work, NetHandle *handle);
static void PokemonTrade_RecvPeerFlags(int netId, int size, const void *data, void *work, NetHandle *handle);
static void PokemonTrade_RecvPeerState(int netId, int size, const void *data, void *work, NetHandle *handle);
static void PokemonTrade_RecvTradeSummary(int netId, int size, const void *data, void *work, NetHandle *handle);
static void PokemonTrade_RecvStateByte(int netId, int size, const void *data, void *work, NetHandle *handle);
static void PokemonTrade_RecvPeerByte(int netId, int size, const void *data, void *work, NetHandle *handle);
static void PokemonTrade_RecvPeerWord(int netId, int size, const void *data, void *work, NetHandle *handle);
static void PokemonTrade_RecvPeerWordB(int netId, int size, const void *data, void *work, NetHandle *handle);
static void PokemonTrade_RecvPeerHalf(int netId, int size, const void *data, void *work, NetHandle *handle);
static void PokemonTrade_RecvPeerByteB(int netId, int size, const void *data, void *work, NetHandle *handle);
static void PokemonTrade_RecvUnusedCommand4(int netId, int size, const void *data, void *work, NetHandle *handle);
static void PokemonTrade_RecvCursor(int netId, int size, const void *data, void *work, NetHandle *handle);
static void PokemonTrade_RecvUnusedCommand5(int netId, int size, const void *data, void *work, NetHandle *handle);
static void PokemonTrade_RecvUnusedCommand2(int netId, int size, const void *data, void *work, NetHandle *handle);
static void PokemonTrade_WaitFadeOutToEnd(PokemonTradeWork *wk);
static void PokemonTrade_ClearSideMon(PokemonTradeWork *wk, int side);
static BOOL PokemonTrade_IsSelectedOfferSlot(PokemonTradeWork *wk, int box, int slot);
static BOOL PokemonTrade_IsBadPkm(PartyPkm *pkm);
static void PokemonTrade_BuildPartyPacket(PokemonTradeWork *wk);
static void PokemonTrade_ShowIntroMessage(PokemonTradeWork *wk);
static void PokemonTrade_PlaceCursorIcon(PokemonTradeWork *wk, int side, BOOL showSummary);
static void PokemonTrade_StepReturnFromSummary(PokemonTradeWork *wk);
static void PokemonTrade_StepMain(PokemonTradeWork *wk);
static void PokemonTrade_StepAfterSummaryWipe(PokemonTradeWork *wk);
static void PokemonTrade_StepMainMenuChoice(PokemonTradeWork *wk);
static void PokemonTrade_StepShowTradeSummary(PokemonTradeWork *wk);
static void PokemonTrade_StepOpenMainMenu(PokemonTradeWork *wk);
static void PokemonTrade_StepWaitSync20(PokemonTradeWork *wk);
static void PokemonTrade_StepStartSync20(PokemonTradeWork *wk);
static void PokemonTrade_StepIntro(PokemonTradeWork *wk);
static void PokemonTrade_StepSendIntroReady(PokemonTradeWork *wk);
static void PokemonTrade_StepMenuChoice(PokemonTradeWork *wk);
static void PokemonTrade_StepOpenMenu(PokemonTradeWork *wk);
static void PokemonTrade_StepSendPartyBoxSelected(PokemonTradeWork *wk);
static void PokemonTrade_HideTouchbarButtons(PokemonTradeWork *wk);
static void PokemonTrade_SetDragTarget(PokemonTradeWork *wk, u32 column, u32 row);
static int PokemonTrade_PollGridIconTouch(PokemonTradeWork *wk, BOOL setTarget);
static void PokemonTrade_StepWaitKeyAfterMessage(PokemonTradeWork *wk);
static void PokemonTrade_ShowRefusalMessage(PokemonTradeWork *wk, u32 msg, BOOL instant);
static void PokemonTrade_StepShowHMMoveMessage(PokemonTradeWork *wk);
static void PokemonTrade_StepShowCannotTradeMessage(PokemonTradeWork *wk);
static void PokemonTrade_StepShowCannotChooseMessage(PokemonTradeWork *wk);
static void PokemonTrade_ShowPeerSummary(PokemonTradeWork *wk);
static void PokemonTrade_StepAddOffer(PokemonTradeWork *wk);
static void PokemonTrade_StepSendNegotiationInParty(PokemonTradeWork *wk);
static void PokemonTrade_StepAddOfferAndConfirm(PokemonTradeWork *wk);
static void PokemonTrade_StepSendNegotiationInPartyAndConfirm(PokemonTradeWork *wk);
static void PokemonTrade_StepWaitTouchReleasePeer(PokemonTradeWork *wk);
static BOOL PokemonTrade_PollGridTouch(PokemonTradeWork *wk, int *box, int *slot, int *column, int *row);
static void PokemonTrade_StepPeerSummaryMenu(PokemonTradeWork *wk);
static void PokemonTrade_StepOpenPeerSummary(PokemonTradeWork *wk);
static void PokemonTrade_StepSendCursorChoice(PokemonTradeWork *wk);
static void PokemonTrade_StepResolveCursorResult(PokemonTradeWork *wk);
static void PokemonTrade_StepRebuildTradeScene(PokemonTradeWork *wk);
static void PokemonTrade_StepRestoreBrowseScene(PokemonTradeWork *wk);
static void PokemonTrade_StepWaitThenRestoreScene(PokemonTradeWork *wk);
static void PokemonTrade_StepBeginWipeToRestore(PokemonTradeWork *wk);
static void PokemonTrade_StepWaitSyncThenWipe(PokemonTradeWork *wk);
static void PokemonTrade_StepSendTradeData(PokemonTradeWork *wk);
static void PokemonTrade_StepBuildTradeRecord(PokemonTradeWork *wk);
static void PokemonTrade_StepBuildMarkingTable(PokemonTradeWork *wk);
static void PokemonTrade_StepSendBoxInfo(PokemonTradeWork *wk);
static void PokemonTrade_StepLoadBoxIconGfx(PokemonTradeWork *wk);
static void PokemonTrade_StepWaitNetSync22(PokemonTradeWork *wk);
static void PokemonTrade_StepAfterWipeLoadBox(PokemonTradeWork *wk);
static void PokemonTrade_StepRestartNetSession(PokemonTradeWork *wk);
static void PokemonTrade_StepWaitMessageThenResolve(PokemonTradeWork *wk);
static void PokemonTrade_StepClearOffersNewRound(PokemonTradeWork *wk);
static void PokemonTrade_StepWaitMessageThenClear(PokemonTradeWork *wk);
static void PokemonTrade_StepSendContinue(PokemonTradeWork *wk);
static void PokemonTrade_StepSendStartRound(PokemonTradeWork *wk);
static void PokemonTrade_StepSummaryMenuChoice(PokemonTradeWork *wk);
static void PokemonTrade_StepOpenSummaryMenu(PokemonTradeWork *wk);
static void PokemonTrade_StepShowSummaryMessage(PokemonTradeWork *wk);
static void PokemonTrade_StepSlideInSubScreen(PokemonTradeWork *wk);
static BOOL PokemonTrade_FindMatchingBoxIcon(PokemonTradeWork *wk, u32 initial);
static void PokemonTrade_StepCloseSubScreenDone(PokemonTradeWork *wk);
static void PokemonTrade_StepExitSubScreen(PokemonTradeWork *wk);
static void PokemonTrade_StepWaitCursorFade(PokemonTradeWork *wk);
static void PokemonTrade_StepSubScreenList(PokemonTradeWork *wk);
static void PokemonTrade_StepOpenSubScreen(PokemonTradeWork *wk);
static void PokemonTrade_StepBeginOpenSubScreen(PokemonTradeWork *wk);
static int PokemonTrade_GetColumnX(int column);
static BOOL PokemonTrade_IsSlotVisible(PokemonTradeWork *wk, int column);
static void PokemonTrade_StepSendNewRound(PokemonTradeWork *wk);
static BOOL PokemonTrade_SendSideMon(PokemonTradeWork *wk);
static void PokemonTrade_PollGridKeys(PokemonTradeWork *wk);
static void PokemonTrade_Scroll(PokemonTradeWork *wk, BOOL playSound, BOOL send);
static void PokemonTrade_DragScrollGrid(PokemonTradeWork *wk);
static void PokemonTrade_StepWaitBrowseRelease(PokemonTradeWork *wk);
static void PokemonTrade_StepClearPeerSelection(PokemonTradeWork *wk);
static void PokemonTrade_StepBeginBrowse(PokemonTradeWork *wk);
static void PokemonTrade_StepResetGrid(PokemonTradeWork *wk);
static void PokemonTrade_StepEnterBrowsing(PokemonTradeWork *wk);
static void PokemonTrade_UpdateTouchbarButtons(PokemonTradeWork *wk);
static void PokemonTrade_StepConfirmSendOffer(PokemonTradeWork *wk);
static void PokemonTrade_StepSendOfferConfirm(PokemonTradeWork *wk);
static void PokemonTrade_StepWaitIconFlight(PokemonTradeWork *wk);
static BOOL PokemonTrade_IsTradeTargetValid(PokemonTradeWork *wk, int box, int slot);
static void PokemonTrade_StepTouchbarAction(PokemonTradeWork *wk);
static void PokemonTrade_StepWaitKeyThenBrowse(PokemonTradeWork *wk);
static void PokemonTrade_InitMultiCellSpriteSystem(PokemonTradeWork *wk);
static void PokemonTrade_ExitMultiCellSpriteSystem(PokemonTradeWork *wk);
static void PokemonTrade_InitDisplay(PokemonTradeWork *wk);
static void PokemonTrade_ExitDisplay(PokemonTradeWork *wk);
static void PokemonTrade_LoadSceneResources(PokemonTradeWork *wk);
static void PokemonTrade_ClampScrollColumn(PokemonTradeWork *wk, BOOL moved);
static void PokemonTrade_VBlank(TCB *tcb, void *data);
static void PokemonTrade_SetupGameData(PokemonTradeWork *wk, GameData *gameData, u16 friendIndex);
static void PokemonTrade_FreeMons(PokemonTradeWork *wk, BOOL hasParam);
static void PokemonTrade_SetupBoxCounts(PokemonTradeWork *wk);
static void PokemonTrade_BuildTradeRecords(PokemonTradeWork *wk, int box);
static void PokemonTrade_RestoreBGM(PokemonTradeWork *wk);
static PokemonTradeWork *PokemonTrade_CreateWork(GameProc *proc, u32 heapSize);
static BOOL PokemonTrade_Init(GameProc *proc, u32 *state, PokemonTradeParam *param, PokemonTradeWork *wk, int type);
static BOOL PokemonTrade_ProcInitWifiClub(GameProc *proc, u32 *state, void *param, void *work);
static BOOL PokemonTrade_ProcInitIrc(GameProc *proc, u32 *state, void *param, void *work);
static BOOL PokemonTrade_StartRequest1(GameProc *proc, u32 *state, void *param, void *work);
static BOOL PokemonTrade_ProcInitGtsNegotiation(GameProc *proc, u32 *state, void *param, void *work);
static void PokemonTrade_SetupMultiCellSpritePokemon(PokemonTradeDemoParam *demo, PokemonTradeWork *wk);
static BOOL PokemonTrade_StartRequest4(GameProc *proc, u32 *state, void *param, void *work);
static BOOL PokemonTrade_StartRequest7(GameProc *proc, u32 *state, void *param, void *work);
static BOOL PokemonTrade_StartRequest8(GameProc *proc, u32 *state, void *param, void *work);
static BOOL PokemonTrade_StartRequest6(GameProc *proc, u32 *state, void *param, void *work);
static BOOL PokemonTrade_ProcMain(GameProc *proc, u32 *state, void *param, void *work);
static BOOL PokemonTrade_ProcExit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL PokemonTrade_StepPeerSelectAction(PokemonTradeWork *wk);
static void PokemonTrade_StepBrowseGrid(PokemonTradeWork *wk);

// MWCC lays the file's data out by a heapsort over the order of declaration, which is not stable: the tables below
// are declared where they are, and the proc tables at the end in their order, because that gives the original's
// `.rodata` (see `tools/decomp/rodata_order.py`)
static const TouchRect sSideButtonRects[3];

// What PokemonTrade_PollGridIconTouch did: nothing, an icon picked up, a message shown on why it can't be, or the
// offered Pokémon touched again to take it back
enum {
    GRID_TOUCH_NONE,
    GRID_TOUCH_DRAG,
    GRID_TOUCH_MESSAGE,
    GRID_TOUCH_DESELECT,
};

static const NetCommand sNetCommands[] = {
    { PokemonTrade_RecvStateByte, NULL },
    { PokemonTrade_RecvMonCopy, PokemonTrade_GetMonRecvBuffer },
    { PokemonTrade_RecvUnusedCommand2, NULL },
    { PokemonTrade_RecvCursor, NULL },
    { PokemonTrade_RecvUnusedCommand4, NULL },
    { PokemonTrade_RecvUnusedCommand5, NULL },
    { PokemonTrade_RecvPeerWordB, NULL },
    { PokemonTrade_RecvMonChunk0, PokemonTrade_GetOfferRecvBuffer },
    { PokemonTrade_RecvMonChunk1, PokemonTrade_GetOfferRecvBuffer },
    { PokemonTrade_RecvMonChunk2, PokemonTrade_GetOfferRecvBuffer },
    { PokemonTrade_RecvPeerByte, NULL },
    { PokemonTrade_RecvPeerWord, NULL },
    { PokemonTrade_RecvPeerHalf, NULL },
    { PokemonTrade_RecvPeerByteB, NULL },
    { PokemonTrade_RecvBoxColors, PokemonTrade_GetNetIdOffset },
    { PokemonTrade_RecvPlayerMonA, NULL },
    { PokemonTrade_RecvPeerFlags, NULL },
    { PokemonTrade_RecvPeerState, NULL },
    { PokemonTrade_RecvTradeSummary, NULL },
    { PokemonTrade_RecvOfferMon0, NULL },
    { PokemonTrade_RecvOfferMon1, NULL },
    { PokemonTrade_RecvOfferMon2, NULL },
    { PokemonTrade_RecvPlayerFlag, NULL },
    { PokemonTrade_RecvPeerSelection, NULL },
};

// The memory of the trade's heap
static u8 sHeapMemory[0xc000];

void PokemonTrade_ResetTouchbarBackButton(PokemonTradeWork *wk) {
    TouchBar_Reset(wk->touchBar, TOUCHBAR_ICON_RETURN);
    TouchBar_SetIconVisible(wk->touchBar, TOUCHBAR_ICON_RETURN, TRUE);
    TouchBar_SetIconActive(wk->touchBar, TOUCHBAR_ICON_RETURN, TRUE);
}

static BOOL PokemonTrade_IsMailBoxFull(PokemonTradeWork *wk) {
    MailData *save = MailBox_GetFromGameData(wk->gameData);
    BOOL ret = FALSE;
    if (MailBox_GetFreeSlot(save, 0) == -1) {
        ret = TRUE;
    }
    return ret;
}

void PokemonTrade_ClearNetAutoExit(PokemonTradeWork *wk) {
    GflNet_SetAutoExit(FALSE);
    GFL_NetSetDisconnectError(FALSE);
    NetState_WifiDisconnect(FALSE);
    wk->param->next = 3;
}

BOOL PokemonTrade_IsMonValid(const u8 *data) {
    int size = PokemonParty_GetPkmRawSize();
    int i;
    if (data == NULL) {
        return FALSE;
    }
    for (i = 0; i < size; i++) {
        if (data[i] != 0) {
            return TRUE;
        }
    }
    return FALSE;
}

u8 PokemonTrade_GetStoredBoxIndex(PokemonTradeWork *wk) {
    return wk->partnerBoxCount;
}

BOOL PokemonTrade_IsNetwork(PokemonTradeWork *wk) {
    if (wk->param == NULL) {
        return FALSE;
    }
    if (wk->type >= TRADE_TYPE_IRCDEMO) {
        return FALSE;
    }
    if (GFL_NetIsInitialized()) {
        return TRUE;
    }
    return FALSE;
}

static void PokemonTrade_UpdateBGM(PokemonTradeWork *wk) {
    if (wk->bgmTimer != 0) {
        wk->bgmTimer++;
        if (wk->bgmTimer == 2) {
            GFL_SoundBGMFadeOut(6);
        } else if (wk->bgmTimer == 8) {
            GFL_SoundBGMSetPaused(TRUE);
            GFL_SoundBGMPush();
            wk->bgmCount++;
            GFL_SoundBGMPlay(SEQ_BGM_KOUKAN, 0xffff);
            GFL_SoundBGMFadeIn(1);
            wk->bgmTimer = 0;
        }
    }
}

BOOL PokemonTrade_IsNegotiationType(PokemonTradeWork *wk) {
    BOOL ret = FALSE;
    switch (wk->type) {
    case TRADE_TYPE_IRC:
    case TRADE_TYPE_IRCDEMO:
    case TRADE_TYPE_GTS_DEPOSIT:
    case TRADE_TYPE_GTS_WITHDRAW:
    case TRADE_TYPE_GTS_TRADE:
        break;
    default:
        ret = TRUE;
        break;
    }
    return ret;
}

BOOL PokemonTrade_IsWifiMode(PokemonTradeWork *wk) {
    BOOL ret = FALSE;
    if (wk->type == TRADE_TYPE_GTS_NEGOTIATION || wk->type == 9) {
        ret = TRUE;
    }
    return ret;
}

int PokemonTrade_GetColumnBox(int column, PokemonTradeWork *wk) {
    if (column >= 2) {
        return (column - 2) / 6;
    }
    return wk->boxCount;
}

int PokemonTrade_GetColumnSlot(int column, int row) {
    if (column >= 2) {
        return (column - 2) % 6 + row * 6;
    }
    if (row < 3) {
        return column + row * 2;
    }
    return -1;
}

static void PokemonTrade_RequestBoxRedraw(PokemonTradeWork *wk) {
    wk->firstColumn++;
    wk->bgScrollPending = 1;
    PokemonTrade_Scroll(wk, 0, 0);
}

static void PokemonTrade_UpdateDragState(PokemonTradeWork *wk) {
    u32 x, y;
    if (GFL_HIDGetTouchHeldPoint(&x, &y)) {
        if (wk->heldIcon == NULL) {
            wk->heldMoved = 0;
        }
        if (wk->heldIcon != NULL) {
            if (MATH_ABS(wk->heldPosition.x - wk->heldOffsetX - (int)x) > 2) {
                wk->heldMoved = 1;
            }
            if (MATH_ABS(wk->heldPosition.y - wk->heldOffsetY - (int)y) > 2) {
                wk->heldMoved = 1;
            }
            if (MATH_ABS(wk->heldPosition.x - (int)x) > 6 && MATH_ABS(wk->heldPosition.y - (int)y) > 6) {
                wk->heldTap = 0;
            }
        }
        if (y >= 16 && y < 144) {
            wk->touchX = x;
            wk->touchY = y;
        }
    }
}

static void PokemonTrade_UpdateDragIcon(PokemonTradeWork *wk) {
    u32 x, y;
    CellActorPosition pos;
    if (wk->heldIcon != NULL && GFL_HIDGetTouchHeldPoint(&x, &y)) {
        CellActor_GetSurfacePosition(wk->heldIcon, &wk->heldPreviousPosition, 1);
        pos.x = x + wk->heldOffsetX;
        pos.y = y + wk->heldOffsetY;
        if (pos.y > 150) {
            pos.y = 150;
        }
        CellActor_SetSurfacePosition(wk->heldIcon, &pos, 1);
    }
}

static void PokemonTrade_ClearDragIcon(PokemonTradeWork *wk) {
    if (wk->heldIcon != NULL) {
        wk->heldIcon = NULL;
    }
    PokemonTrade2D_DeleteFloatingIconActor(wk);
}

static void PokemonTrade_ShowDragIcon(PokemonTradeWork *wk) {
    if (wk->heldIcon != NULL) {
        CellActor_SetPriority(wk->heldIcon, 16);
        CellActor_SetSurfacePosition(wk->heldIcon, &wk->heldPosition, 1);
        CellActor_SetVisible(wk->heldIcon, TRUE);
        wk->heldSlot = -1;
        wk->heldBox = -1;
        PokemonTrade_ClearDragIcon(wk);
        MI_CpuFill8(wk->unk4, 0, sizeof(wk->unk4));
    }
}

static void PokemonTrade_BeginDrag(PokemonTradeWork *wk, CellActor *icon, int column, int row, BoxPkm *pkm) {
    u32 x, y;
    wk->heldIcon = icon;
    CellActor_GetSurfacePosition(icon, &wk->heldPosition, 1);
    PokemonTrade2D_SetIconObjMode(wk, wk->heldIcon, 1);
    if (GFL_HIDGetTouchHeldPoint(&x, &y)) {
        wk->heldOffsetX = wk->heldPosition.x - x;
        wk->heldOffsetY = wk->heldPosition.y - y;
        PokemonTrade2D_CreateFloatingIconActor(wk, column, row, x + wk->heldOffsetX, y + wk->heldOffsetY, pkm);
        wk->heldIcon = wk->actors[9];
    }
}

PartyPkm *PokemonTrade_CopyPartyPkm(BoxSaveAccessor *boxes, int box, int slot, PokemonTradeWork *wk) {
    PartyPkm *pkm = NULL;
    if (box != -1) {
        if (box > wk->boxCount) {
            return NULL;
        }
        if (box != wk->boxCount && slot != -1) {
            pkm = boxPkmRegenToPartyPkm(BoxSaveAccessor_GetPkm(boxes, box, slot), wk->heapId);
        } else {
            PokeParty *party = wk->party;
            if (slot < PokemonParty_GetPkmCount(party) && slot != -1) {
                u32 size;
                pkm = PokemonParty_NewTempPkm(1, 1, 1, wk->heapId);
                size = PokemonParty_GetPkmRawSize();
                MI_CpuCopy8(PokemonParty_GetPkm(party, slot), pkm, size);
            }
        }
    }
    return pkm;
}

BoxPkm *PokemonTrade_GetBoxPkm(BoxSaveAccessor *boxes, int box, int slot, PokemonTradeWork *wk) {
    PokeParty *party;
    if (box != -1) {
        if (box > wk->boxCount) {
            return NULL;
        }
        if (box != wk->boxCount && slot != -1) {
            return BoxSaveAccessor_GetPkm(boxes, box, slot);
        }
        party = wk->party;
        if (slot < PokemonParty_GetPkmCount(party) && slot != -1) {
            return PokemonParty_ToBoxPkm(PokemonParty_GetPkm(party, slot));
        }
    }
    return NULL;
}

TradeBoxEntry *PokemonTrade_GetBoxEntry(int box, int slot, PokemonTradeWork *wk) {
    if (box != -1) {
        if (box > wk->boxCount) {
            return NULL;
        }
        if (box != wk->boxCount && slot != -1) {
            return &wk->boxEntries[box * 30 + 6 + slot];
        }
        if (slot >= 0 && slot < 6) {
            return &wk->boxEntries[slot];
        }
        return NULL;
    }
    return NULL;
}

static void PokemonTrade_StepNone(PokemonTradeWork *wk) {
}

void PokemonTrade_SetState(PokemonTradeWork *wk, PokemonTradeState state) {
    wk->state = state;
}

// Where TRADE_NET_COMMAND_MON's Pokémon arrives, and the same for TRADE_NET_COMMAND_OFFER's
static void *PokemonTrade_GetMonRecvBuffer(int netId, void *work, int size) {
    PokemonTradeWork *wk = work;
    if (netId >= 0 && netId < 2) {
        return wk->recvPkm[netId];
    }
    return NULL;
}

static void *PokemonTrade_GetOfferRecvBuffer(int netId, void *work, int size) {
    PokemonTradeWork *wk = work;
    if (netId >= 0 && netId < 2) {
        return wk->recvPkm[netId];
    }
    return NULL;
}

static void *PokemonTrade_GetNetIdOffset(int netId, void *work, int size) {
    PokemonTradeWork *wk = work;
    if (netId == PokemonTrade_GetMyNetId()) {
        return &wk->boxColors[0];
    }
    return &wk->boxColors[1];
}

static void PokemonTrade_RecvPlayerMonA(int netId, int size, const void *data, void *work, NetHandle *handle) {
    PokemonTradeWork *wk = work;
    if (handle == NetHandle_GetOwn()) {
        wk->statusLabels[netId != PokemonTrade_GetMyNetId() ? 1 : 0] = *(const u8 *)data;
    }
}

u32 PokemonTrade_GetSideValue(PokemonTradeWork *wk, int side) {
    if (!PokemonTrade_IsNetwork(wk)) {
        return wk->inParty[side];
    }
    if (PokemonTrade_GetMyNetId() == 0) {
        return wk->inParty[side];
    }
    return wk->inParty[1 - side];
}

void PokemonTrade_SetSideValue(PokemonTradeWork *wk, int side, u32 value) {
    if (!PokemonTrade_IsNetwork(wk)) {
        wk->inParty[side] = value;
        return;
    }
    if (PokemonTrade_GetMyNetId() == 0) {
        wk->inParty[side] = value;
        return;
    }
    wk->inParty[1 - side] = value;
}

PartyPkm *PokemonTrade_GetPkm(PokemonTradeWork *wk, int side) {
    if (!PokemonTrade_IsNetwork(wk)) {
        return wk->pkm[side];
    }
    if (PokemonTrade_GetMyNetId() == 0) {
        return wk->pkm[side];
    }
    return wk->pkm[1 - side];
}

static void PokemonTrade_RecvMonCopy(int netId, int size, const void *data, void *work, NetHandle *handle) {
    PokemonTradeWork *wk = work;
    if (handle == NetHandle_GetOwn()) {
        u32 pkmSize = PokemonParty_GetPkmRawSize();
        MI_CpuCopy8(wk->recvPkm[netId], wk->pkm[netId], pkmSize);
        if (netId != PokemonTrade_GetMyNetId()) {
            wk->pendingSideMon = netId + 1;
            wk->monAckPending = 1;
        }
    }
}

static void PokemonTrade_RecvMonChunkCommon(int netId, int size, const void *data, PokemonTradeWork *wk,
                                            NetHandle *handle, int index) {
    if (handle == NetHandle_GetOwn() && netId != PokemonTrade_GetMyNetId()) {
        if (PokemonParty_GetParam(wk->recvPkm[netId], PKM_PARAM_SPECIES_VALID, NULL)) {
            PokemonTradeNegotiation_StoreRemoteOffer(wk, index, wk->recvPkm[netId]);
            PokemonTrade2D_CreateOfferIconActor(wk, 1, index, wk->recvPkm[netId], 1, 0);
            PokemonTradeNegotiation_ShowOfferSlotMon(wk, 1, wk->recvPkm[netId]);
        }
        wk->monAckPending = 1;
    }
}

static void PokemonTrade_RecvMonChunk0(int netId, int size, const void *data, void *work, NetHandle *handle) {
    PokemonTrade_RecvMonChunkCommon(netId, size, data, work, handle, 0);
}

static void PokemonTrade_RecvMonChunk1(int netId, int size, const void *data, void *work, NetHandle *handle) {
    PokemonTrade_RecvMonChunkCommon(netId, size, data, work, handle, 1);
}

static void PokemonTrade_RecvMonChunk2(int netId, int size, const void *data, void *work, NetHandle *handle) {
    PokemonTrade_RecvMonChunkCommon(netId, size, data, work, handle, 2);
}

static void PokemonTrade_RecvOfferMonCommon(u32 value, int index, int netId, PokemonTradeWork *wk, NetHandle *handle) {
    if (handle == NetHandle_GetOwn()) {
        if (netId == PokemonTrade_GetMyNetId()) {
            wk->negotiationInParty[0][index] = value;
        } else {
            wk->negotiationInParty[1][index] = value;
        }
    }
}

static void PokemonTrade_RecvOfferMon0(int netId, int size, const void *data, void *work, NetHandle *handle) {
    PokemonTrade_RecvOfferMonCommon(*(const u8 *)data, 0, netId, work, handle);
}

static void PokemonTrade_RecvOfferMon1(int netId, int size, const void *data, void *work, NetHandle *handle) {
    PokemonTrade_RecvOfferMonCommon(*(const u8 *)data, 1, netId, work, handle);
}

static void PokemonTrade_RecvOfferMon2(int netId, int size, const void *data, void *work, NetHandle *handle) {
    PokemonTrade_RecvOfferMonCommon(*(const u8 *)data, 2, netId, work, handle);
}

static void PokemonTrade_RecvPlayerFlag(int netId, int size, const void *data, void *work, NetHandle *handle) {
    PokemonTradeWork *wk = work;
    if (handle == NetHandle_GetOwn()) {
        wk->inParty[netId] = *(const u8 *)data;
    }
}

static void PokemonTrade_RecvPeerSelection(int netId, int size, const void *data, void *work, NetHandle *handle) {
    PokemonTradeWork *wk = work;
    if (handle == NetHandle_GetOwn() && netId != PokemonTrade_GetMyNetId()) {
        wk->awaitingMonAck = 0;
    }
}

static void PokemonTrade_RecvBoxColors(int netId, int size, const void *data, void *work, NetHandle *handle) {
    // The colours arrive in the buffer: the command only syncs the machines
    if (handle != NetHandle_GetOwn()) {
        return;
    }
    if (netId == PokemonTrade_GetMyNetId()) {
        return;
    }
}

static void PokemonTrade_RecvPeerFlags(int netId, int size, const void *data, void *work, NetHandle *handle) {
    PokemonTradeWork *wk = work;
    if (handle == NetHandle_GetOwn() && netId != PokemonTrade_GetMyNetId()) {
        const u8 *bytes = data;
        wk->partnerBoxCount = bytes[0];
        wk->partnerMailBoxFull = bytes[1];
        wk->partnerScrollX = wk->partnerBoxCount * 160 + 16;
    }
}

static void PokemonTrade_RecvPeerState(int netId, int size, const void *data, void *work, NetHandle *handle) {
    PokemonTradeWork *wk = work;
    if (handle == NetHandle_GetOwn() && netId != PokemonTrade_GetMyNetId()) {
        wk->partnerCheckResult = *(const u8 *)data;
    }
}

static void PokemonTrade_RecvTradeSummary(int netId, int size, const void *data, void *work, NetHandle *handle) {
    PokemonTradeWork *wk = work;
    UnityTowerVisitor profile;
    if (handle == NetHandle_GetOwn() && netId != PokemonTrade_GetMyNetId()) {
        UnityTowerSurveySave *survey = getUnityTower_SurveySaveBlkAddrress(GameData_GetSaveControl(wk->gameData));
        u8 country, province, validCountry, validProvince;
        MI_CpuCopy8(data, &profile, sizeof(UnityTowerVisitor));
        country = UnityTowerVisitor_GetCountry(&profile.info);
        province = UnityTowerVisitor_GetProvince(&profile.info);
        validCountry = Country_GetValidCountry(country, province, TrainerInfo_GetRegion(&profile.info));
        validProvince = Country_GetValidRegion(country, province, TrainerInfo_GetRegion(&profile.info));
        if (country == validCountry && province == validProvince) {
            PlayerInfo_SetCountryAndProvince(&profile.info, country, province);
        } else {
            PlayerInfo_SetCountryAndProvince(&profile.info, 0, 0);
        }
        UnityTowerSurvey_RegisterTrade(survey, &profile);
    }
}

static void PokemonTrade_RecvStateByte(int netId, int size, const void *data, void *work, NetHandle *handle) {
    PokemonTradeWork *wk = work;
    if (handle == NetHandle_GetOwn()) {
        wk->command[netId] = *(const u8 *)data;
    }
}

static void PokemonTrade_RecvPeerByte(int netId, int size, const void *data, void *work, NetHandle *handle) {
    PokemonTradeWork *wk = work;
    if (handle == NetHandle_GetOwn() && netId != PokemonTrade_GetMyNetId()) {
        wk->partnerReady = *(const u8 *)data;
    }
}

static void PokemonTrade_RecvPeerWord(int netId, int size, const void *data, void *work, NetHandle *handle) {
    PokemonTradeWork *wk = work;
    if (handle == NetHandle_GetOwn() && netId != PokemonTrade_GetMyNetId()) {
        PokemonTradeNegotiation_RemoveOffer(wk, 1, *(const u32 *)data);
        PokemonTrade2D_DeleteOfferIconActor(wk, 1, *(const u32 *)data);
    }
}

static void PokemonTrade_RecvPeerWordB(int netId, int size, const void *data, void *work, NetHandle *handle) {
    PokemonTradeWork *wk = work;
    if (handle == NetHandle_GetOwn() && netId != PokemonTrade_GetMyNetId()) {
        PokemonTrade_ClearSideMon(wk, 1);
    }
}

static void PokemonTrade_RecvPeerHalf(int netId, int size, const void *data, void *work, NetHandle *handle) {
    PokemonTradeWork *wk = work;
    if (handle == NetHandle_GetOwn() && netId != NetSystem_GetNetId()) {
        wk->partnerScrollX = *(const s16 *)data;
    }
}

static void PokemonTrade_RecvPeerByteB(int netId, int size, const void *data, void *work, NetHandle *handle) {
    PokemonTradeWork *wk = work;
    if (handle == NetHandle_GetOwn() && netId != NetSystem_GetNetId()) {
        PokemonTradeNegotiation_FlashMarker(wk, *(const u8 *)data, 1);
    }
}

// No machine sends command 4
static void PokemonTrade_RecvUnusedCommand4(int netId, int size, const void *data, void *work, NetHandle *handle) {
    if (handle != NetHandle_GetOwn()) {
        return;
    }
}

static void PokemonTrade_RecvCursor(int netId, int size, const void *data, void *work, NetHandle *handle) {
    PokemonTradeWork *wk = work;
    if (handle == NetHandle_GetOwn() && netId != NetSystem_GetNetId()) {
        wk->partnerCursor = *(const u8 *)data;
    }
}

// No machine sends command 5
static void PokemonTrade_RecvUnusedCommand5(int netId, int size, const void *data, void *work, NetHandle *handle) {
    if (handle != NetHandle_GetOwn()) {
        return;
    }
}

// No machine sends command 2
static void PokemonTrade_RecvUnusedCommand2(int netId, int size, const void *data, void *work, NetHandle *handle) {
    if (handle != NetHandle_GetOwn()) {
        return;
    }
}

static void PokemonTrade_WaitFadeOutToEnd(PokemonTradeWork *wk) {
    if (GFL_WipeIsFinished()) {
        PokemonTrade_SetState(wk, NULL);
    }
}

void PokemonTrade_FadeOutToEnd(PokemonTradeWork *wk) {
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, wk->heapId);
    PokemonTrade_SetState(wk, PokemonTrade_WaitFadeOutToEnd);
}

void PokemonTrade_SetSideMon(PokemonTradeWork *wk, int side, PartyPkm *pkm) {
    if (pkm != NULL) {
        PokemonTrade3D_DeleteMultiCellSpriteSlot(wk, side);
        PokemonTrade3D_AddPokemonMultiCellSpriteFlipped(wk, side, 1 - side, pkm, 1, PokemonTrade_IsNegotiationType(wk));
        PokemonTradeSave_DrawOfferCardWindow(wk, side, pkm);
    }
}

static void PokemonTrade_ClearSideMon(PokemonTradeWork *wk, int side) {
    int i;
    if (!PokemonTrade_IsNegotiationType(wk)) {
        PokemonTrade3D_DeleteMultiCellSpriteSlot(wk, side);
        PokemonTradeSave_DeleteOfferCardWindow(wk, side);
    } else {
        for (i = 0; i < 3; i++) {
            PokemonTrade2D_DeleteOfferIconActor(wk, side, i);
        }
    }
}

BOOL PokemonTrade_IsSelfMonReady(PokemonTradeWork *wk) {
    u32 value;
    PartyPkm *pkm;
    if (!PokemonTrade_IsNegotiationType(wk)) {
        pkm = PokemonTrade_GetPkm(wk, 0);
        value = PokemonTrade_GetSideValue(wk, 0);
    } else {
        pkm = PokemonTrade_GetPkm(wk, 1);
        value = PokemonTrade_GetSideValue(wk, 1);
    }
    if (PokemonParty_GetParam(pkm, PKM_PARAM_HP, NULL) == 0) {
        return FALSE;
    }
    if (PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL)) {
        return FALSE;
    }
    if (countActivePkms(wk->party) == 1 && value != 0) {
        return TRUE;
    }
    return FALSE;
}

static BOOL PokemonTrade_IsSelectedOfferSlot(PokemonTradeWork *wk, int box, int slot) {
    BoxPkm *pkm = PokemonTrade_GetBoxPkm(wk->boxes, box, slot, wk);
    BOOL ret;
    if (wk->type != TRADE_TYPE_IRC) {
        return FALSE;
    }
    if (box != wk->boxCount) {
        return FALSE;
    }
    ret = FALSE;
    if (PML_PkmGetParam(pkm, PKM_PARAM_IS_EGG, NULL)) {
        return ret;
    }
    if (!doesPkmHaveTmMove(pkm, 0)) {
        ret = TRUE;
    }
    return ret;
}

// Whether the Pokémon is a bad egg or not a valid species
static BOOL PokemonTrade_IsBadPkm(PartyPkm *pkm) {
    int species;
    BOOL ret = FALSE;
    if (PokemonParty_GetParam(pkm, PKM_PARAM_BAD_EGG, NULL) == TRUE) {
        return TRUE;
    }
    species = PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL);
    if (species > 686) {
        ret = TRUE;
    }
    return ret;
}

BOOL PokemonTrade_IsCurrentSideMonInvalid(PokemonTradeWork *wk) {
    int side = 0;
    if (PokemonTrade_IsNegotiationType(wk)) {
        side = 1;
    }
    return PokemonTrade_IsBadPkm(PokemonTrade_GetPkm(wk, side));
}

BOOL PokemonTrade_IsOtherSideMonInvalid(PokemonTradeWork *wk) {
    int side = 1;
    if (PokemonTrade_IsNegotiationType(wk)) {
        side = 0;
    }
    return PokemonTrade_IsBadPkm(PokemonTrade_GetPkm(wk, side));
}

BOOL PokemonTrade_IsMonTradeable(PokemonTradeWork *wk) {
    PartyPkm *pkm;
    u32 value;
    if (!PokemonTrade_IsNegotiationType(wk)) {
        pkm = PokemonTrade_GetPkm(wk, 0);
        value = PokemonTrade_GetSideValue(wk, 1);
    } else {
        pkm = PokemonTrade_GetPkm(wk, 1);
        value = PokemonTrade_GetSideValue(wk, 0);
    }
    if (PML_ItemIsMail(PokemonParty_GetParam(pkm, PKM_PARAM_ITEM, NULL)) && wk->partnerMailBoxFull != 0 && value == 0) {
        return TRUE;
    }
    return FALSE;
}

static void PokemonTrade_BuildPartyPacket(PokemonTradeWork *wk) {
    BOOL sent;
    BOOL network = PokemonTrade_IsNetwork(wk);
    if (!PokemonTradeSave_IsMessagePrintDone(wk)) {
        return;
    }
    if (network) {
        if (PokemonTrade_IsSelfMonReady(wk)) {
            sent = PokemonTrade_SendSelect(TRADE_SELECT_LAST_PKM);
        } else if (PokemonTrade_IsCurrentSideMonInvalid(wk)) {
            sent = PokemonTrade_SendSelect(TRADE_SELECT_BAD_PKM);
        } else if (PokemonTrade_IsOtherSideMonInvalid(wk)) {
            sent = PokemonTrade_SendSelect(TRADE_SELECT_PARTNER_BAD_PKM);
        } else if (PokemonTrade_IsMonTradeable(wk)) {
            sent = PokemonTrade_SendSelect(TRADE_SELECT_MAIL_FULL);
        } else {
            sent = PokemonTrade_SendSelect(TRADE_SELECT_TRADE);
        }
        if (sent) {
            NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x1b, 8);
            PokemonTrade_SetState(wk, PokemonTrade_StepResolveCursorResult);
        }
    } else {
        wk->command[0] = TRADE_SELECT_TRADE;
        wk->command[1] = TRADE_SELECT_TRADE;
        PokemonTrade_SetState(wk, PokemonTrade_StepResolveCursorResult);
    }
}

static void PokemonTrade_ShowIntroMessage(PokemonTradeWork *wk) {
    GFL_MessageDataLoadStringBuffer(wk->msgData, PokemonTrade_Text_CommunicatingPleaseStandBy, wk->stringBuffer);
    PokemonTradeSave_OpenMessageWindowTop(wk);
    PokemonTradeSave_ShowTimeIcon(wk);
    PokemonTrade_SetState(wk, PokemonTrade_BuildPartyPacket);
}

static void PokemonTrade_PlaceCursorIcon(PokemonTradeWork *wk, int side, BOOL showSummary) {
    if (side == 0) {
        CellActorPosition pos = { 96, 16 };
        CellActor_SetSurfacePosition(wk->actors[4], &pos, 1);
    } else {
        CellActorPosition pos = { 160, 16 };
        CellActor_SetSurfacePosition(wk->actors[4], &pos, 1);
    }
    if (GCTX_HIDIsUsingTouch()) {
        PokemonTrade2D_PlaceTouchbarActors(wk, side, 0);
        CellActor_SetVisible(wk->actors[4], FALSE);
    } else {
        PokemonTrade2D_PlaceTouchbarActors(wk, side, 1);
        CellActor_SetVisible(wk->actors[4], TRUE);
    }
    if (showSummary) {
        PartyPkm *pkm = PokemonTrade_GetPkm(wk, wk->cursor);
        PokemonTradeSave_ShowSummaryMon(wk, pkm, wk->cursor, 1);
    }
}

static void PokemonTrade_StepReturnFromSummary(PokemonTradeWork *wk) {
    if (GFL_WipeIsFinished()) {
        GFL_BGSystemSetBGEnabled(3, FALSE);
        PokemonTradeSave_CloseSummaryPage(wk, 1);
        GFL_BGSystemSetBGEnabled(4, FALSE);
        PokemonTrade2D_LoadBackgroundGfx(wk);
        PokemonTrade3D_AddUnitAndInit(wk, 0);
        GFL_BGSystemQueueScriptLoad(3);
        G2_BlendNone();
        PokemonTrade_SetSideMon(wk, 0, PokemonTrade_GetPkm(wk, 0));
        PokemonTrade_SetSideMon(wk, 1, PokemonTrade_GetPkm(wk, 1));
        PokemonTrade_RequestBoxRedraw(wk);
        GFL_WipeSet(WIPE_MODE_MAIN, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, wk->heapId);
        PokemonTrade_SetState(wk, PokemonTrade_StepShowTradeSummary);
    }
}

static void PokemonTrade_StepMain(PokemonTradeWork *wk) {
    BOOL done = FALSE;
    if (wk->windowSetupPending != 0 || !GFL_WipeIsFinished()) {
        return;
    }
    if (GCTX_HIDIsUsingTouch()) {
        if (PokemonTrade_GetPressedKeys()) {
            GCTX_HIDSetUsingTouch(FALSE);
            PokemonTrade_PlaceCursorIcon(wk, wk->cursor, FALSE);
            return;
        }
    }
    GFL_BGSystemSetBGEnabled(3, TRUE);
    switch (GFL_HIDGetTouchPressedRect(sSideButtonRects)) {
    case 0:
        if (wk->cursor != 0 || !GCTX_HIDIsUsingTouch()) {
            wk->cursor = 0;
            GCTX_HIDSetUsingTouch(TRUE);
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            PokemonTrade_PlaceCursorIcon(wk, wk->cursor, TRUE);
        }
        break;
    case 1:
        if (wk->cursor != 1 || !GCTX_HIDIsUsingTouch()) {
            wk->cursor = 1;
            GCTX_HIDSetUsingTouch(TRUE);
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            PokemonTrade_PlaceCursorIcon(wk, wk->cursor, TRUE);
        }
        break;
    case 2:
        done = TRUE;
        break;
    }
    if (PokemonTrade_GetPressedKeys() == PAD_KEY_LEFT || PokemonTrade_GetPressedKeys() == PAD_KEY_RIGHT) {
        wk->cursor = 1 - wk->cursor;
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        GCTX_HIDSetUsingTouch(FALSE);
        PokemonTrade_PlaceCursorIcon(wk, wk->cursor, TRUE);
    }
    TouchBar_Main(wk->touchBar);
    if (TouchBar_GetDecided(wk->touchBar) == TOUCHBAR_ICON_RETURN) {
        done = TRUE;
    }
    if (done) {
        GFL_WipeSet(WIPE_MODE_MAIN, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, wk->heapId);
        PokemonTrade_SetState(wk, PokemonTrade_StepReturnFromSummary);
    }
}

static void PokemonTrade_StepAfterSummaryWipe(PokemonTradeWork *wk) {
    if (GFL_WipeIsFinished()) {
        wk->cursor = 0;
        PokemonTradeSave_OpenSummaryScreen(wk, PokemonTrade_GetPkm(wk, 0));
        PokemonTrade_RequestBoxRedraw(wk);
        GFL_WipeSet(WIPE_MODE_MAIN, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, wk->heapId);
        PokemonTrade_SetState(wk, PokemonTrade_StepMain);
    }
}

static void PokemonTrade_StepMainMenuChoice(PokemonTradeWork *wk) {
    if (AppTaskMenu_IsFlashFinished(wk->menu)) {
        u8 choice = AppTaskMenu_GetCursorPosition(wk->menu);
        PokemonTradeSave_CloseTaskMenu(wk);
        PokemonTradeSave_CloseMessageWindowClear(wk);
        wk->menu = NULL;
        switch (choice) {
        case 0:
            PokemonTrade_SetState(wk, PokemonTrade_ShowIntroMessage);
            break;
        case 1:
            GFL_WipeSet(WIPE_MODE_MAIN, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, wk->heapId);
            PokemonTrade_SetState(wk, PokemonTrade_StepAfterSummaryWipe);
            break;
        case 2:
            PokemonTrade_SetState(wk, PokemonTrade_StepSendNewRound);
            break;
        }
    }
}

static void PokemonTrade_StepShowTradeSummary(PokemonTradeWork *wk) {
    int i;
    GFL_MessageDataLoadStringBuffer(wk->msgData, PokemonTrade_Text_TradeReturn, wk->stringBufferTemplate);
    for (i = 0; i < 2; i++) {
        loadPokemonNicknameToStringBuffer(wk->wordSet, i, PokemonTrade_GetPkm(wk, i));
    }
    GFL_WordSetFormatStringBuffer(wk->wordSet, wk->stringBuffer, wk->stringBufferTemplate);
    PokemonTradeSave_OpenMessageWindowTop(wk);
    PokemonTrade_SetState(wk, PokemonTrade_StepOpenMainMenu);
}

static void PokemonTrade_StepOpenMainMenu(PokemonTradeWork *wk) {
    if (PokemonTradeSave_IsMessagePrintDone(wk)) {
        u32 items[] = { PokemonTrade_Text_Trade, PokemonTrade_Text_Summary, PokemonTrade_Text_Cancel };
        PokemonTradeSave_OpenTaskMenu(wk, items, NELEMS(items));
        GFL_BGSystemSetEnabledBGsA(0x1f);
        TouchBar_SetIconVisible(wk->touchBar, TOUCHBAR_ICON_RETURN, FALSE);
        PokemonTrade_SetState(wk, PokemonTrade_StepMainMenuChoice);
    }
}

static void PokemonTrade_StepWaitSync20(PokemonTradeWork *wk) {
    if (PokemonTrade_IsNetwork(wk)) {
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0x14, 8)) {
            PokemonTradeSave_CloseMessageWindowClear(wk);
            PokemonTrade_SetState(wk, PokemonTrade_FadeOutToEnd);
        }
    } else {
        PokemonTradeSave_CloseMessageWindowClear(wk);
        PokemonTrade_SetState(wk, PokemonTrade_FadeOutToEnd);
    }
}

static void PokemonTrade_StepStartSync20(PokemonTradeWork *wk) {
    if (PokemonTradeSave_IsMessagePrintDone(wk) && wk->timer > 30) {
        if (PokemonTrade_IsNetwork(wk)) {
            NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x14, 8);
        }
        PokemonTrade_SetState(wk, PokemonTrade_StepWaitSync20);
    }
}

static void PokemonTrade_StepIntro(PokemonTradeWork *wk) {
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
    PokemonTradeNegotiation_CloseCancelMenu(wk, 1, 1);
    if (wk->command[myId] == TRADE_SELECT_OFFER && wk->command[otherId] == TRADE_SELECT_OFFER) {
        PokemonTrade_SetState(wk, PokemonTrade_StepShowTradeSummary);
        return;
    }
    if (wk->command[myId] == TRADE_SELECT_END && wk->command[otherId] == TRADE_SELECT_END) {
        wk->param->next = 3;
        GFL_MessageDataLoadStringBuffer(wk->msgData, PokemonTrade_Text_TradeHasEnded, wk->stringBuffer);
        PokemonTradeSave_OpenMessageWindowTop(wk);
        PokemonTradeSave_ShowTimeIcon(wk);
        wk->timer = 0;
        PokemonTrade_SetState(wk, PokemonTrade_StepStartSync20);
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
    PokemonTrade_SetState(wk, PokemonTrade_StepShowWaitMessageA);
}

static void PokemonTrade_StepSendIntroReady(PokemonTradeWork *wk) {
    BOOL network = PokemonTrade_IsNetwork(wk);
    if (PokemonTradeSave_IsMessagePrintDone(wk)) {
        if (!network) {
            wk->command[0] = TRADE_SELECT_OFFER;
            wk->command[1] = TRADE_SELECT_OFFER;
            PokemonTrade_SetState(wk, PokemonTrade_StepIntro);
        } else if (PokemonTrade_SendSelect(TRADE_SELECT_OFFER)) {
            NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x1a, 8);
            PokemonTrade_SetState(wk, PokemonTrade_StepIntro);
        }
    }
}

static void PokemonTrade_StepMenuChoice(PokemonTradeWork *wk) {
    if (AppTaskMenu_IsFlashFinished(wk->menu)) {
        u8 choice = AppTaskMenu_GetCursorPosition(wk->menu);
        PokemonTradeSave_CloseTaskMenu(wk);
        wk->menu = NULL;
        if (choice == 0) {
            GFL_MessageDataLoadStringBuffer(wk->msgData, PokemonTrade_Text_CommunicatingPleaseStandBy,
                                            wk->stringBuffer);
            PokemonTradeSave_OpenMessageWindowTop(wk);
            PokemonTradeSave_ShowTimeIcon(wk);
            PokemonTrade_SetState(wk, PokemonTrade_StepSendIntroReady);
        } else {
            PokemonTrade_SetState(wk, PokemonTrade_StepResetGrid);
        }
    }
}

static void PokemonTrade_StepOpenMenu(PokemonTradeWork *wk) {
    if (PokemonTrade_SendSideMon(wk)) {
        u32 items[] = { PokemonTrade_Text_Offer, PokemonTrade_Text_Cancel };
        PokemonTradeSave_OpenTaskMenu(wk, items, NELEMS(items));
        G2x_SetBlendBrightness_(REG_DB_BLDCNT_ADDR, 0x1b, -8);
        PokemonTrade_SetState(wk, PokemonTrade_StepMenuChoice);
    }
}

static void PokemonTrade_StepSendPartyBoxSelected(PokemonTradeWork *wk) {
    u32 inParty = FALSE;
    if (wk->selectBox == wk->boxCount) {
        inParty = TRUE;
    }
    if (GFL_NetSendCommand(NetHandle_GetOwn(), TRADE_NET_COMMAND_IN_PARTY, 1, &inParty)) {
        PokemonTrade_SetState(wk, PokemonTrade_StepOpenMenu);
    }
}

static void PokemonTrade_HideTouchbarButtons(PokemonTradeWork *wk) {
    TouchBar_SetIconVisible(wk->touchBar, TOUCHBAR_ICON_CUSTOM, FALSE);
    TouchBar_SetIconVisible(wk->touchBar, TOUCHBAR_ICON_CUSTOM + 1, FALSE);
    TouchBar_SetIconVisible(wk->touchBar, TOUCHBAR_ICON_CUSTOM + 2, FALSE);
    TouchBar_SetIconVisible(wk->touchBar, TOUCHBAR_ICON_RETURN, FALSE);
    CellActor_SetVisible(wk->actors[2], FALSE);
    PokemonTrade_ClearDragIcon(wk);
    PokemonTrade_SetState(wk, PokemonTrade_StepSendPartyBoxSelected);
}

static void PokemonTrade_SetDragTarget(PokemonTradeWork *wk, u32 column, u32 row) {
    wk->cursorColumn = column;
    wk->cursorRow = row;
    PokemonTrade_RequestBoxRedraw(wk);
}

static BOOL PokemonTrade_PollGridTouch(PokemonTradeWork *wk, int *box, int *slot, int *column, int *row) {
    u32 x, y;
    int unused;
    if (GFL_HIDGetTouchPressedPoint(&x, &y) == TRUE) {
        if (PokemonTrade2D_HitTestBoxIcons(wk, x + 12, y + 12, box, slot, column, row, &unused)) {
            BoxPkm *pkm = PokemonTrade_GetBoxPkm(wk->boxes, *box, *slot, wk);
            if (pkm != NULL && PML_PkmGetParam(pkm, PKM_PARAM_SPECIES_VALID, NULL)) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

// Picks up the icon touched in the strip, or says why it can't be; a GRID_TOUCH_*
static int PokemonTrade_PollGridIconTouch(PokemonTradeWork *wk, BOOL setTarget) {
    u32 x, y;
    int column, row, index;
    CellActor *icon;
    int ret = GRID_TOUCH_NONE;
    if (GFL_HIDGetTouchPressedPoint(&x, &y) == TRUE) {
        icon = PokemonTrade2D_HitTestBoxIcons(wk, x + 12, y + 12, &wk->heldBox, &wk->heldSlot, &column, &row, &index);
        if (icon != NULL) {
            BoxPkm *pkm = PokemonTrade_GetBoxPkm(wk->boxes, wk->heldBox, wk->heldSlot, wk);
            if (PokemonTrade_IsTradeTargetValid(wk, wk->heldBox, wk->heldSlot)) {
                GFL_SoundSEPlay(SEQ_SE_MSCL_05);
                if (!PokemonTrade_IsNegotiationType(wk)) {
                    PokemonTrade_SetState(wk, PokemonTrade_StepClearPeerSelection);
                    return GRID_TOUCH_DESELECT;
                }
                wk->targetBox = wk->heldBox;
                wk->targetSlot = wk->heldSlot;
                PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepSendOfferRemoval);
                return GRID_TOUCH_DESELECT;
            }
            PokemonTrade_ShowDragIcon(wk);
            if (pkm != NULL && PML_PkmGetParam(pkm, PKM_PARAM_SPECIES_VALID, NULL)) {
                if (PokemonTrade_CanTradeMon(wk, pkm)) {
                    GFL_MessageDataLoadStringBuffer(wk->msgData, PokemonTrade_Text_CannotChoosePokemon,
                                                    wk->stringBuffer);
                    PokemonTradeSave_OpenMessageWindowAtPosition(wk, 1, 0);
                    PokemonTrade_SetState(wk, PokemonTrade_StepWaitKeyAfterMessage);
                    return GRID_TOUCH_MESSAGE;
                }
                PokemonTrade_BeginDrag(wk, icon, index, row, pkm);
                PokemonTrade_SetDragTarget(wk, column, row);
                if (setTarget) {
                    wk->targetBox = wk->heldBox;
                    wk->targetSlot = wk->heldSlot;
                }
                PokemonTrade_RequestBoxRedraw(wk);
                ret = GRID_TOUCH_DRAG;
            }
        }
    }
    return ret;
}

static void PokemonTrade_StepWaitKeyAfterMessage(PokemonTradeWork *wk) {
    if (PokemonTradeSave_IsMessagePrintDone(wk) && (PokemonTrade_GetPressedKeys() || PokemonTrade_GetTouched())) {
        wk->heldBox = -1;
        wk->heldSlot = -1;
        PokemonTradeSave_CloseMessageWindowClear(wk);
        PokemonTrade_SetState(wk, PokemonTrade_StepBrowseGrid);
        wk->firstColumn = -1;
        PokemonTrade2D_UpdateVisibleColumns(wk->boxes, wk, 1);
    }
}

// Shows why the Pokémon can't be offered, until a key or the screen is pressed
static void PokemonTrade_ShowRefusalMessage(PokemonTradeWork *wk, u32 msg, BOOL instant) {
    GFL_MessageDataLoadStringBuffer(wk->msgData, msg, wk->stringBuffer);
    PokemonTradeSave_OpenMessageWindowAtPosition(wk, instant, 0);
    wk->firstColumn = -1;
    PokemonTrade2D_UpdateVisibleColumns(wk->boxes, wk, 0);
    PokemonTrade_SetState(wk, PokemonTrade_StepWaitKeyAfterMessage);
}

static void PokemonTrade_StepShowHMMoveMessage(PokemonTradeWork *wk) {
    PokemonTrade_ShowRefusalMessage(wk, PokemonTrade_Text_HasLearnedHmMove, FALSE);
}

static void PokemonTrade_StepShowCannotTradeMessage(PokemonTradeWork *wk) {
    PokemonTrade_ShowRefusalMessage(wk, PokemonTrade_Text_PokemonCannotTraded, TRUE);
}

static void PokemonTrade_StepShowCannotChooseMessage(PokemonTradeWork *wk) {
    PokemonTrade_ShowRefusalMessage(wk, PokemonTrade_Text_CannotChoosePokemon, TRUE);
}

static void PokemonTrade_ShowPeerSummary(PokemonTradeWork *wk) {
    PartyPkm *pkm = PokemonTrade_CopyPartyPkm(wk->boxes, wk->targetBox, wk->targetSlot, wk);
    PokemonTradeSave_CloseSummaryWindow(wk, 0);
    PokemonTradeSave_DrawSummaryPage(wk, wk->cursor, pkm);
    if (GCTX_HIDIsUsingTouch()) {
        PokemonTrade_RequestBoxRedraw(wk);
    }
    GFL_HeapFree(pkm);
    PokemonTrade_SetState(wk, PokemonTrade_StepPeerSummaryMenu);
}

static void PokemonTrade_StepAddOffer(PokemonTradeWork *wk) {
    if (PokemonTradeNegotiation_AddSelectedAsOffer(wk, wk->selectSlot, wk->selectBox)) {
        PokemonTrade_SetState(wk, PokemonTrade_StepRebuildBrowseScene);
    }
}

static void PokemonTrade_StepSendNegotiationInParty(PokemonTradeWork *wk) {
    int index;
    u32 inParty = FALSE;
    if (wk->selectBox == wk->boxCount) {
        inParty = TRUE;
    }
    index = PokemonTradeNegotiation_FindFreeOfferIndex(wk, 0, wk->selectSlot, wk->selectBox);
    if (index != -1) {
        if (GFL_NetSendCommand(NetHandle_GetOwn(), (u16)(TRADE_NET_COMMAND_NEGOTIATION_IN_PARTY + index), 1,
                               &inParty)) {
            PokemonTrade_SetState(wk, PokemonTrade_StepAddOffer);
        }
    } else {
        PokemonTrade_SetState(wk, PokemonTrade_StepAddOffer);
    }
}

static void PokemonTrade_StepAddOfferAndConfirm(PokemonTradeWork *wk) {
    if (PokemonTradeNegotiation_AddSelectedAsOffer(wk, wk->selectSlot, wk->selectBox)) {
        PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepShowCancelMessage);
    }
}

static void PokemonTrade_StepSendNegotiationInPartyAndConfirm(PokemonTradeWork *wk) {
    int index;
    u32 inParty = FALSE;
    if (wk->selectBox == wk->boxCount) {
        inParty = TRUE;
    }
    index = PokemonTradeNegotiation_FindFreeOfferIndex(wk, 0, wk->selectSlot, wk->selectBox);
    if (index != -1) {
        if (GFL_NetSendCommand(NetHandle_GetOwn(), (u16)(TRADE_NET_COMMAND_NEGOTIATION_IN_PARTY + index), 1,
                               &inParty)) {
            PokemonTrade_SetState(wk, PokemonTrade_StepAddOfferAndConfirm);
        }
    } else {
        PokemonTrade_SetState(wk, PokemonTrade_StepAddOfferAndConfirm);
    }
}

static void PokemonTrade_StepWaitTouchReleasePeer(PokemonTradeWork *wk) {
    u32 x, y;
    if (!GFL_HIDGetTouchHeldPoint(&x, &y)) {
        PokemonTrade_SetState(wk, PokemonTrade_StepBrowseGrid);
    }
}

static void PokemonTrade_StepPeerSummaryMenu(PokemonTradeWork *wk) {
    u32 x, y;
    int column, row;
    BOOL selected = FALSE;
    BOOL showCursor = TRUE;
    int choice = -1;
    BOOL decided = FALSE;
    if (!AppTaskMenu_IsDecided(wk->menu)) {
        if (PokemonTrade_GetTouched()) {
            PokemonTrade_ShowDragIcon(wk);
        }
        TouchBar_Main(wk->touchBar);
        if (TouchBar_GetTouched(wk->touchBar) == TOUCHBAR_ICON_CUSTOM + 2 && GCTX_HIDIsUsingTouch()) {
            AppTaskMenu_SetCursorActive(wk->menu, FALSE);
        }
        if (TouchBar_GetDecided(wk->touchBar) == TOUCHBAR_ICON_CUSTOM + 2) {
            selected = TRUE;
            wk->cursor = 1 - wk->cursor;
        }
        if (GFL_HIDGetTouchPressedPoint(&x, &y) == TRUE) {
            GCTX_HIDSetUsingTouch(TRUE);
            AppTaskMenu_SetCursorActive(wk->menu, FALSE);
            if (PokemonTrade_PollGridTouch(wk, &wk->targetBox, &wk->targetSlot, &column, &row)) {
                wk->cursorRow = row;
                wk->cursorColumn = column;
                wk->touchX = x;
                wk->touchY = y;
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
                selected = TRUE;
            } else if (y >= 16 && y < 144) {
                decided = TRUE;
            }
        }
        if (selected) {
            PokemonTradeSave_CloseSummaryWindow(wk, 1);
            PokemonTrade_SetState(wk, PokemonTrade_ShowPeerSummary);
            return;
        }
        PokemonTrade_UpdateDragIcon(wk);
        if (!decided && !GFL_HIDIsTouchHeld() && wk->touchHeld) {
            if (wk->heldIcon != NULL && wk->heldMoved) {
                GFL_SoundSEPlay(SEQ_SE_SYS_56);
                choice = 0;
                decided = TRUE;
            } else {
                PokemonTrade_ShowDragIcon(wk);
            }
        }
        PokemonTrade_UpdateDragState(wk);
        PokemonTrade_UpdateDragIcon(wk);
    }
    if (AppTaskMenu_IsFlashFinished(wk->menu)) {
        choice = AppTaskMenu_GetCursorPosition(wk->menu);
        decided = TRUE;
    }
    if (decided) {
        if (choice == 0) {
            BoxPkm *pkm = PokemonTrade_GetBoxPkm(wk->boxes, wk->targetBox, wk->targetSlot, wk);
            if (PokemonTrade_IsTradeTargetValid(wk, wk->targetBox, wk->targetSlot) &&
                PokemonTrade_IsNegotiationType(wk)) {
                wk->selectSlot = wk->targetSlot;
                wk->selectBox = wk->targetBox;
                PokemonTrade_SetState(wk, PokemonTrade_StepSendNegotiationInParty);
            } else if (hasPokemonChangedForm(pkm) == TRUE) {
                PokemonTrade_SetState(wk, PokemonTrade_StepShowCannotTradeMessage);
                PokemonTradeNegotiation_SetOfferMarkersState(wk, 1);
            } else if (PokemonTrade_IsSelectedOfferSlot(wk, wk->targetBox, wk->targetSlot)) {
                PokemonTradeNegotiation_SetOfferMarkersState(wk, 1);
                PokemonTrade_SetState(wk, PokemonTrade_StepShowHMMoveMessage);
            } else if (PokemonTrade_CanTradeMon(wk, pkm)) {
                PokemonTrade_SetState(wk, PokemonTrade_StepShowCannotChooseMessage);
                PokemonTradeNegotiation_SetOfferMarkersState(wk, 1);
            } else if (!PokemonTrade_IsNegotiationType(wk)) {
                wk->selectSlot = wk->targetSlot;
                wk->selectBox = wk->targetBox;
                PokemonTrade_SetState(wk, PokemonTrade_HideTouchbarButtons);
                showCursor = FALSE;
                TouchBar_SetIconVisible(wk->touchBar, TOUCHBAR_ICON_CUSTOM, FALSE);
                TouchBar_SetIconVisible(wk->touchBar, TOUCHBAR_ICON_CUSTOM + 1, FALSE);
                TouchBar_SetIconVisible(wk->touchBar, TOUCHBAR_ICON_CUSTOM + 2, FALSE);
            } else if (PokemonTradeNegotiation_CanConfirmOffers(wk) && !GCTX_HIDIsUsingTouch()) {
                wk->selectSlot = wk->targetSlot;
                wk->selectBox = wk->targetBox;
                PokemonTrade_SetState(wk, PokemonTrade_StepSendNegotiationInPartyAndConfirm);
                showCursor = FALSE;
                TouchBar_SetIconVisible(wk->touchBar, TOUCHBAR_ICON_CUSTOM, FALSE);
                TouchBar_SetIconVisible(wk->touchBar, TOUCHBAR_ICON_CUSTOM + 1, FALSE);
                TouchBar_SetIconVisible(wk->touchBar, TOUCHBAR_ICON_CUSTOM + 2, FALSE);
            } else {
                wk->selectSlot = wk->targetSlot;
                wk->selectBox = wk->targetBox;
                PokemonTrade_SetState(wk, PokemonTrade_StepSendNegotiationInParty);
            }
        } else {
            PokemonTradeNegotiation_SetOfferMarkersState(wk, 1);
            PokemonTrade_SetState(wk, PokemonTrade_StepWaitTouchReleasePeer);
        }
        wk->targetBox = -1;
        wk->targetSlot = -1;
        if (showCursor) {
            PokemonTrade_UpdateTouchbarButtons(wk);
            CellActor_SetVisible(wk->actors[2], TRUE);
        }
        PokemonTrade2D_DeleteMarkingIcon(&wk->infoIcons[0]);
        PokemonTrade2D_DeleteMarkingIcon(&wk->infoIcons[1]);
        PokemonTrade2D_DeleteMarkingIcon(&wk->infoIcons[2]);
        PokemonTradeSave_CloseSummaryWindow(wk, 1);
        GFL_BGSystemQueueScriptLoad(6);
        PokemonTrade2D_ClearSummaryBackground(wk);
        PokemonTradeSave_CloseTaskMenu(wk);
        wk->menu = NULL;
    }
    wk->touchHeld = GFL_HIDIsTouchHeld();
}

// The two sides' buttons
static const TouchRect sSideButtonRects[] = {
    { 4, 28, 88, 112 },
    { 4, 28, 152, 176 },
    { TOUCH_RECT_END },
};

static void PokemonTrade_StepOpenPeerSummary(PokemonTradeWork *wk) {
    PartyPkm *pkm;
    PokemonTradeNegotiation_SetOfferMarkersState(wk, 0);
    TouchBar_SetIconVisible(wk->touchBar, TOUCHBAR_ICON_RETURN, FALSE);
    TouchBar_SetIconVisible(wk->touchBar, TOUCHBAR_ICON_CUSTOM, FALSE);
    TouchBar_SetIconVisible(wk->touchBar, TOUCHBAR_ICON_CUSTOM + 2, TRUE);
    {
        u32 items[] = { PokemonTrade_Text_Show, PokemonTrade_Text_Cancel };
        PokemonTradeSave_OpenTaskMenu(wk, items, NELEMS(items));
    }
    pkm = PokemonTrade_CopyPartyPkm(wk->boxes, wk->targetBox, wk->targetSlot, wk);
    wk->cursor = 0;
    PokemonTradeSave_DrawSummaryPage(wk, 0, pkm);
    GFL_HeapFree(pkm);
    CellActor_SetVisible(wk->actors[2], FALSE);
    PokemonTrade_ShowDragIcon(wk);
    PokemonTrade_RequestBoxRedraw(wk);
    if (GCTX_HIDIsUsingTouch()) {
        AppTaskMenu_SetCursorActive(wk->menu, FALSE);
    } else {
        AppTaskMenu_SetCursorActive(wk->menu, TRUE);
    }
    PokemonTrade_SetState(wk, PokemonTrade_StepPeerSummaryMenu);
}

static void PokemonTrade_StepSendCursorChoice(PokemonTradeWork *wk) {
    u8 side = wk->cursor;
    if (!PokemonTrade_IsNetwork(wk) || GFL_NetSendCommand(NetHandle_GetOwn(), TRADE_NET_COMMAND_CURSOR, 1, &side)) {
        GXS_SetVisibleWnd(GX_WNDMASK_NONE);
        if (!PokemonTrade_IsNegotiationType(wk)) {
            PokemonTrade_SetState(wk, PokemonTradeIrcDemo_Start);
        } else {
            PokemonTrade_SetState(wk, PokemonTradeDemoMiddle_Start);
        }
    }
}

void PokemonTrade_StepWaitCursorSync(PokemonTradeWork *wk) {
    if (!PokemonTrade_IsNetwork(wk) || NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 13, 8)) {
        PokemonTrade_SetState(wk, PokemonTrade_StepSendCursorChoice);
    }
}

static void PokemonTrade_StepResolveCursorResult(PokemonTradeWork *wk) {
    int msg;
    int myId = PokemonTrade_GetMyNetId();
    int otherId = 1 - myId;
    int mine, other;
    if (PokemonTrade_IsNetwork(wk) && !NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0x1b, 8)) {
        PokemonTradeNegotiation_CheckCancelTouch(wk);
        return;
    }
    PokemonTradeNegotiation_CloseCancelMenu(wk, 1, 1);
    if (wk->command[myId] == TRADE_SELECT_TRADE && wk->command[otherId] == TRADE_SELECT_TRADE) {
        if (PokemonTrade_IsNetwork(wk)) {
            NetHandle_SendTimingPair(NetHandle_GetOwn(), 13, 8);
        }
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
    } else if (other == TRADE_SELECT_HM_MOVE) {
        msg = PokemonTrade_Text_TradeHasBeenCanceled;
    } else if (mine == TRADE_SELECT_HM_MOVE) {
        msg = PokemonTrade_Text_HasLearnedHmMove;
    } else if (other == TRADE_SELECT_MAIL_FULL) {
        msg = PokemonTrade_Text_TradeHasBeenCanceled;
    } else if (mine == TRADE_SELECT_MAIL_FULL) {
        msg = PokemonTrade_Text_OtherTrainerCannotReceive;
    } else if (other == TRADE_SELECT_CANCEL) {
        msg = PokemonTrade_Text_TradeHasBeenCanceled;
    } else if (mine == TRADE_SELECT_CANCEL) {
        msg = PokemonTrade_Text_OtherTrainerApparentlyWants;
    }
    GFL_MessageDataLoadStringBuffer(wk->msgData, msg, wk->stringBuffer);
    PokemonTradeSave_OpenMessageWindowTop(wk);
    wk->command[0] = TRADE_SELECT_NONE;
    wk->command[1] = TRADE_SELECT_NONE;
    PokemonTrade_SetState(wk, PokemonTrade_StepShowWaitMessageA);
}

static void PokemonTrade_StepRebuildTradeScene(PokemonTradeWork *wk) {
    if (PokemonTrade_IsNegotiationType(wk)) {
        PokemonTrade_StepResetGrid(wk);
        PokemonTrade_StepEnterBrowsing(wk);
        PokemonTrade_SetState(wk, PokemonTrade_StepWaitKeyThenBrowse);
    } else {
        PokemonTrade_StepResetGrid(wk);
        PokemonTrade_StepEnterBrowsing(wk);
    }
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, wk->heapId);
    GFL_BGSystemSetEnabledBGsA(0x1f);
    GFL_BGSystemSetEnabledBGsB(0x1e);
}

static void PokemonTrade_StepRestoreBrowseScene(PokemonTradeWork *wk) {
    if (!PokemonTrade_IsNetwork(wk) || NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 18, 8)) {
        PokemonTradeSave_CloseMessageWindowClear(wk);
        if (PokemonTrade_IsNegotiationType(wk)) {
            PokemonTradeNegotiation_ClearOfferSlots(wk);
            PokemonTradeNegotiation_ExitMarkers(wk);
            if (wk->type == TRADE_TYPE_WIFICLUB) {
                DWCRap_SetMic(FALSE);
            }
            GFL_MessageDataLoadStringBuffer(wk->msgData, PokemonTrade_Text_PleaseChoosePokemonOffer_2,
                                            wk->stringBuffer);
            PokemonTradeSave_OpenMessageWindowTop(wk);
            PokemonTradeNegotiation_RegisterIconResources(wk, 0);
            PokemonTradeNegotiation_DrawPlayerNames(wk);
            wk->statusLabels[0] = TRADE_STATUS_SELECTING;
            wk->statusLabels[1] = TRADE_STATUS_SELECTING;
            PokemonTradeNegotiation_InitOfferMarkers(wk);
            PokemonTradeNegotiation_SetOfferMarkersState(wk, 1);
            MI_CpuFill8(wk->iconSpecies, 0, sizeof(wk->iconSpecies));
            MI_CpuFill8(wk->iconForms, 0, sizeof(wk->iconForms));
            MI_CpuFill8(wk->iconSexes, 0, sizeof(wk->iconSexes));
            PokemonTrade_ShowDragIcon(wk);
            if (wk->menu != NULL) {
                AppTaskMenu_Free(wk->menu);
                wk->menu = NULL;
            }
            PokemonTrade2D_CreateBoxWindows(wk);
            PokemonTrade2D_SetupSubBlend(wk);
            PokemonTrade_UpdateTouchbarButtons(wk);
        }
        PokemonTrade_SetState(wk, PokemonTrade_StepRebuildTradeScene);
        PokemonTrade_Scroll(wk, 0, 1);
    }
}

static void PokemonTrade_StepWaitThenRestoreScene(PokemonTradeWork *wk) {
    if (PokemonTradeSave_IsMessagePrintDone(wk) && GFL_WipeIsFinished()) {
        PokemonTradeSave_CloseMessageWindowClear(wk);
        PokemonTrade_SetState(wk, PokemonTrade_StepRestoreBrowseScene);
    }
}

static void PokemonTrade_StepBeginWipeToRestore(PokemonTradeWork *wk) {
    GFL_WipeSet(WIPE_MODE_SUB, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, wk->heapId);
    PokemonTrade_SetState(wk, PokemonTrade_StepWaitThenRestoreScene);
}

static void PokemonTrade_StepWaitSyncThenWipe(PokemonTradeWork *wk) {
    if (!PokemonTrade_IsNetwork(wk) || NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 18, 8)) {
        PokemonTrade3D_UploadCubeTextures(wk);
        PokemonTrade_SetState(wk, PokemonTrade_StepBeginWipeToRestore);
    }
}

static void PokemonTrade_StepSendTradeData(PokemonTradeWork *wk) {
    if (PokemonTrade_IsNetwork(wk)) {
        if (GFL_NetSendCommandToMachine(NetHandle_GetOwn(), 0xff, TRADE_NET_COMMAND_BOX_COLORS,
                                        sizeof(wk->boxColors[0]), &wk->boxColors[0], 0, FALSE, TRUE)) {
            NetHandle_SendTimingPair(NetHandle_GetOwn(), 18, 8);
            PokemonTrade_SetState(wk, PokemonTrade_StepWaitSyncThenWipe);
        }
    } else {
        PokemonTrade3D_UploadCubeTextures(wk);
        PokemonTrade_SetState(wk, PokemonTrade_StepWaitSyncThenWipe);
    }
}

static void PokemonTrade_StepBuildTradeRecord(PokemonTradeWork *wk) {
    PokemonTrade_BuildTradeRecords(wk, wk->timer - 1);
    if (wk->timer >= 24) {
        PokemonTrade_SetState(wk, PokemonTrade_StepSendTradeData);
    }
}

static void PokemonTrade_StepBuildMarkingTable(PokemonTradeWork *wk) {
    if (PokemonTrade2D_BuildMarkingTablesFrom(wk, wk->timer - 1)) {
        wk->timer = 0;
        PokemonTrade_SetState(wk, PokemonTrade_StepBuildTradeRecord);
    }
}

static void PokemonTrade_StepSendBoxInfo(PokemonTradeWork *wk) {
    u8 data[2];
    if (PokemonTrade_IsNetwork(wk)) {
        data[0] = wk->boxCount;
        data[1] = PokemonTrade_IsMailBoxFull(wk);
        if (GFL_NetSendCommand(NetHandle_GetOwn(), TRADE_NET_COMMAND_BOX_INFO, sizeof(data), data)) {
            wk->timer = 0;
            PokemonTrade_SetState(wk, PokemonTrade_StepBuildMarkingTable);
        }
    } else {
        wk->partnerBoxCount = wk->boxCount;
        wk->partnerScrollX = wk->partnerBoxCount * 160 + 16;
        wk->timer = 0;
        PokemonTrade_SetState(wk, PokemonTrade_StepBuildMarkingTable);
    }
}

static void PokemonTrade_StepLoadBoxIconGfx(PokemonTradeWork *wk) {
    PokemonTrade2D_LoadBoxIconGfx(wk, wk->timer - 1);
    if (wk->timer > 25) {
        PokemonTrade2D_UpdateVisibleColumns(wk->boxes, wk, 0);
        PokemonTrade_SetState(wk, PokemonTrade_StepSendBoxInfo);
    }
}

static void PokemonTrade_StepWaitNetSync22(PokemonTradeWork *wk) {
    if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 22, 8)) {
        GflNet_SetAutoExit(TRUE);
        GFL_NetSetDisconnectError(TRUE);
        wk->timer = 0;
        PokemonTrade_SetState(wk, PokemonTrade_StepLoadBoxIconGfx);
    }
}

static void PokemonTrade_StepAfterWipeLoadBox(PokemonTradeWork *wk) {
    if (GFL_WipeIsFinished()) {
        if (PokemonTrade_IsNetwork(wk)) {
            NetHandle_SendTimingPair(NetHandle_GetOwn(), 22, 8);
            PokemonTrade_SetState(wk, PokemonTrade_StepWaitNetSync22);
        } else {
            PokemonTrade_SetState(wk, PokemonTrade_StepSendBoxInfo);
        }
    }
}

static void PokemonTrade_StepRestartNetSession(PokemonTradeWork *wk) {
    GFL_NetSetIconScreen(TRUE, wk->heapId);
    if (wk->type == TRADE_TYPE_WIFICLUB) {
        DWCRap_SetMic(TRUE);
    }
    GFL_MessageDataLoadStringBuffer(wk->msgData, PokemonTrade_Text_CommunicatingPleaseStandBy, wk->stringBuffer);
    PokemonTradeSave_OpenMessageWindowAtPosition(wk, TRUE, 0);
    PokemonTradeSave_ShowTimeIcon(wk);
    GFL_BGSystemSetEnabledBGsA(0x10);
    GFL_BGSystemSetEnabledBGsB(4);
    killBrightnessEitherEngine(0);
    GFL_WipeSet(WIPE_MODE_SUB, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, wk->heapId);
    PokemonTrade_SetState(wk, PokemonTrade_StepAfterWipeLoadBox);
}

void PokemonTrade_StepResetForNewRound(PokemonTradeWork *wk) {
    int i;
    NetSystem_GetNetId();
    wk->selectBox = -1;
    wk->selectSlot = -1;
    wk->searchInitial = 0;
    wk->heldIcon = NULL;
    wk->partnerReady = 0;
    PokemonTrade3D_DeleteMultiCellSpriteSlot(wk, 0);
    PokemonTrade3D_DeleteMultiCellSpriteSlot(wk, 1);
    if (PokemonTrade_IsNegotiationType(wk)) {
        PokemonTradeNegotiation_ClearOfferSlots(wk);
    }
    MI_CpuFill8(wk->pkm[0], 0, PokemonParty_GetPkmRawSize());
    MI_CpuFill8(wk->pkm[1], 0, PokemonParty_GetPkmRawSize());
    for (i = 0; i < 10; i++) {
        if (wk->actors[i] != NULL) {
            CellActor_SetVisible(wk->actors[i], TRUE);
        }
    }
    PokemonTradeSave_CloseMessageWindowClear(wk);
    PokemonTrade_SetState(wk, PokemonTrade_StepRestartNetSession);
}

static void PokemonTrade_StepWaitMessageThenResolve(PokemonTradeWork *wk) {
    if (PokemonTradeSave_IsMessagePrintDone(wk)) {
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x1b, 8);
        PokemonTrade_SetState(wk, PokemonTrade_StepResolveCursorResult);
    }
}

static void PokemonTrade_StepSendNewRound(PokemonTradeWork *wk) {
    u8 command = TRADE_SELECT_CANCEL;
    if (!PokemonTrade_IsNetwork(wk)) {
        GFL_MessageDataLoadStringBuffer(wk->msgData, PokemonTrade_Text_TradeHasBeenCanceled, wk->stringBuffer);
        PokemonTradeSave_OpenMessageWindowTop(wk);
        PokemonTrade_SetState(wk, PokemonTrade_StepShowWaitMessageA);
        return;
    }
    if (GFL_NetSendCommand(NetHandle_GetOwn(), TRADE_NET_COMMAND_SELECT, 1, &command)) {
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x1b, 8);
        GFL_MessageDataLoadStringBuffer(wk->msgData, PokemonTrade_Text_CommunicatingPleaseStandBy, wk->stringBuffer);
        PokemonTradeSave_OpenMessageWindowTop(wk);
        PokemonTradeSave_ShowTimeIcon(wk);
        PokemonTrade_SetState(wk, PokemonTrade_StepWaitMessageThenResolve);
    }
}

static void PokemonTrade_StepClearOffersNewRound(PokemonTradeWork *wk) {
    int i;
    if (!NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0x19, 8)) {
        PokemonTradeNegotiation_CheckCancelTouch(wk);
        return;
    }
    PokemonTradeNegotiation_CloseCancelMenu(wk, 1, 1);
    PokemonTradeSave_CloseMessageWindowClear(wk);
    wk->command[0] = TRADE_SELECT_NONE;
    wk->command[1] = TRADE_SELECT_NONE;
    wk->statusLabels[0] = TRADE_STATUS_SELECTING;
    wk->statusLabels[1] = TRADE_STATUS_SELECTING;
    for (i = 0; i < 6; i++) {
        wk->negotiationSlot[i / 3][i % 3] = -1;
        if (wk->negotiationPkm[i / 3][i % 3] != NULL) {
            MI_CpuFill8(wk->negotiationPkm[i / 3][i % 3], 0, PokemonParty_GetPkmRawSize());
        }
    }
    PokemonTrade_SetState(wk, PokemonTrade_StepResetGrid);
}

static void PokemonTrade_StepWaitMessageThenClear(PokemonTradeWork *wk) {
    if (PokemonTradeSave_IsMessagePrintDone(wk)) {
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x19, 8);
        PokemonTrade_SetState(wk, PokemonTrade_StepClearOffersNewRound);
    }
}

void PokemonTrade_StepShowWaitMessageA(PokemonTradeWork *wk) {
    if (PokemonTradeSave_IsMessagePrintDone(wk) && (PokemonTrade_GetPressedKeys() || PokemonTrade_GetTouched())) {
        PokemonTradeSave_CloseMessageWindowClear(wk);
        if (PokemonTrade_IsNetwork(wk)) {
            GFL_MessageDataLoadStringBuffer(wk->msgData, PokemonTrade_Text_StoppingCommunicationsPleaseWait,
                                            wk->stringBuffer);
            PokemonTradeSave_OpenMessageWindowTop(wk);
            PokemonTradeSave_ShowTimeIcon(wk);
            PokemonTrade_SetState(wk, PokemonTrade_StepWaitMessageThenClear);
        } else {
            PokemonTrade_SetState(wk, PokemonTrade_StepResetGrid);
        }
    }
}

static void PokemonTrade_StepSendContinue(PokemonTradeWork *wk) {
    NetHandle *handle = NetHandle_GetOwn();
    if (PokemonTradeSave_IsMessagePrintDone(wk)) {
        if (PokemonTrade_IsNetwork(wk)) {
            u8 command = TRADE_STATUS_WAITING;
            if (GFL_NetSendCommand(handle, TRADE_NET_COMMAND_STATUS, 1, &command)) {
                PokemonTrade_SetState(wk, PokemonTrade_StepIntro);
            }
        } else {
            PokemonTrade_SetState(wk, PokemonTrade_StepIntro);
        }
    }
}

static void PokemonTrade_StepSendStartRound(PokemonTradeWork *wk) {
    if (PokemonTrade_IsNetwork(wk)) {
        if (PokemonTrade_SendSelect(TRADE_SELECT_END)) {
            GFL_MessageDataLoadStringBuffer(wk->msgData, PokemonTrade_Text_AwaitingFriendsDecisionPlease,
                                            wk->stringBuffer);
            PokemonTradeSave_OpenMessageWindowTop(wk);
            PokemonTradeSave_ShowTimeIcon(wk);
            NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x1a, 8);
            PokemonTrade_SetState(wk, PokemonTrade_StepSendContinue);
        }
    } else {
        wk->param->next = 3;
        PokemonTrade_SetState(wk, PokemonTrade_FadeOutToEnd);
    }
}

static void PokemonTrade_StepSummaryMenuChoice(PokemonTradeWork *wk) {
    if (AppTaskMenu_IsFlashFinished(wk->menu)) {
        u8 choice = AppTaskMenu_GetCursorPosition(wk->menu);
        PokemonTradeSave_CloseTaskMenu(wk);
        wk->menu = NULL;
        switch (choice) {
        case 0:
            PokemonTrade_SetState(wk, PokemonTrade_StepSendStartRound);
            break;
        case 1:
            PokemonTradeSave_CloseMessageWindowClear(wk);
            PokemonTrade_SetState(wk, PokemonTrade_StepBrowseGrid);
            wk->firstColumn = -1;
            PokemonTrade2D_UpdateVisibleColumns(wk->boxes, wk, 0);
            PokemonTrade2D_SetupSubBlend(wk);
            break;
        }
    }
}

static BOOL PokemonTrade_SendSideMon(PokemonTradeWork *wk) {
    PartyPkm *pkm = PokemonTrade_CopyPartyPkm(wk->boxes, wk->selectBox, wk->selectSlot, wk);
    if (PokemonTrade_IsNetwork(wk) &&
        !GFL_NetSendCommand(NetHandle_GetOwn(), TRADE_NET_COMMAND_MON, PokemonParty_GetPkmRawSize(), pkm)) {
        GFL_HeapFree(pkm);
        return FALSE;
    }
    PokemonTrade_SetSideMon(wk, 0, pkm);
    GFL_HeapFree(pkm);
    return TRUE;
}

// Where each box starts in the strip
static int sBoxStartX[] = {
    48,   208,  368,  528,  688,  848,  1008, 1168, 1328, 1488, 1648, 1808, 1968,
    2128, 2288, 2448, 2608, 2768, 2928, 3088, 3248, 3408, 3568, 3728, 3856,
};

// The boxes of the box list
static TouchRect sBoxListRects[] = {
    { 0x44, 0x5c, 0x08, 0x20 }, { 0x44, 0x5c, 0x20, 0x38 }, { 0x44, 0x5c, 0x38, 0x50 }, { 0x44, 0x5c, 0x50, 0x68 },
    { 0x44, 0x5c, 0x68, 0x80 }, { 0x44, 0x5c, 0x80, 0x98 }, { 0x44, 0x5c, 0x98, 0xb0 }, { 0x44, 0x5c, 0xb0, 0xc8 },
    { 0x44, 0x5c, 0xc8, 0xe0 }, { 0x44, 0x5c, 0xe0, 0xf8 }, { 0x5c, 0x74, 0x08, 0x20 }, { 0x5c, 0x74, 0x20, 0x38 },
    { 0x5c, 0x74, 0x38, 0x50 }, { 0x5c, 0x74, 0x50, 0x68 }, { 0x5c, 0x74, 0x68, 0x80 }, { 0x5c, 0x74, 0x80, 0x98 },
    { 0x5c, 0x74, 0x98, 0xb0 }, { 0x5c, 0x74, 0xb0, 0xc8 }, { 0x5c, 0x74, 0xc8, 0xe0 }, { 0x5c, 0x74, 0xe0, 0xf8 },
    { 0x74, 0x8c, 0x08, 0x20 }, { 0x74, 0x8c, 0x20, 0x38 }, { 0x74, 0x8c, 0x38, 0x50 }, { 0x74, 0x8c, 0x50, 0x68 },
    { 0x74, 0x8c, 0x68, 0x80 }, { 0x74, 0x8c, 0x80, 0x98 }, { TOUCH_RECT_END },
};

static void PokemonTrade_StepOpenSummaryMenu(PokemonTradeWork *wk) {
    if (PokemonTradeSave_IsMessagePrintDone(wk)) {
        u32 items[] = { PokemonTrade_Text_Yes, PokemonTrade_Text_No };
        PokemonTradeSave_OpenTaskMenuAt(wk, items, NELEMS(items), 32, 12);
        wk->firstColumn = -1;
        PokemonTrade2D_UpdateVisibleColumns(wk->boxes, wk, 0);
        PokemonTrade_SetState(wk, PokemonTrade_StepSummaryMenuChoice);
    }
}

static void PokemonTrade_StepShowSummaryMessage(PokemonTradeWork *wk) {
    GFL_MessageDataLoadStringBuffer(wk->msgData, PokemonTrade_Text_TradeWillEndedOk, wk->stringBuffer);
    PokemonTradeSave_OpenMessageWindowTop(wk);
    wk->unk1074 = 1;
    PokemonTrade_SetState(wk, PokemonTrade_StepOpenSummaryMenu);
}

static void PokemonTrade_StepSlideInSubScreen(PokemonTradeWork *wk) {
    G2x_SetBlendBrightness_(REG_DB_BLDCNT_ADDR, 0x1b, -8);
    PokemonTrade_SetState(wk, PokemonTrade_StepShowSummaryMessage);
}

static BOOL PokemonTrade_FindMatchingBoxIcon(PokemonTradeWork *wk, u32 initial) {
    int slot;
    BoxPkm *pkm;
    int column = PokemonTrade2D_GetScrollColumn(wk);
    int i;
    for (i = 0; i < wk->columnCount; i++) {
        column++;
        if (column >= wk->columnCount) {
            column = 0;
        }
        for (slot = 0; slot < 5; slot++) {
            int box = PokemonTrade_GetColumnBox(column, wk);
            if ((pkm = PokemonTrade_GetBoxPkm(wk->boxes, box, PokemonTrade_GetColumnSlot(column, slot), wk)) != NULL &&
                PokemonTrade2D_IsBoxIconMatch(PML_PkmGetParam(pkm, PKM_PARAM_LEGAL_SPECIES, NULL), initial) &&
                !PML_PkmGetParam(pkm, PKM_PARAM_IS_EGG, NULL)) {
                wk->firstColumn++;
                wk->scrollX = PokemonTrade_GetColumnX(column) - 32;
                wk->bgScrollPending = 1;
                PokemonTrade_Scroll(wk, 0, 1);
                return TRUE;
            }
        }
    }
    return FALSE;
}

static void PokemonTrade_StepCloseSubScreenDone(PokemonTradeWork *wk) {
    GFL_BGSystemSetEnabledBGsB(0x1e);
    PokemonTrade_SetState(wk, PokemonTrade_StepBrowseGrid);
}

static void PokemonTrade_StepExitSubScreen(PokemonTradeWork *wk) {
    GFL_BGSystemSetEnabledBGsB(0x1a);
    PokemonTrade2D_ClearSubScreen(wk);
    PokemonTradeSave_CloseMessageWindowClear(wk);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    PokemonTradeNegotiation_SetOfferMarkersState(wk, 1);
    PokemonTrade2D_FadePaletteAll(wk, 0);
    PokemonTrade_UpdateTouchbarButtons(wk);
    PokemonTrade2D_SetupSubBlend(wk);
    PokemonTrade2D_DeleteCursorActor(wk);
    PokemonTrade_SetState(wk, PokemonTrade_StepCloseSubScreenDone);
}

static void PokemonTrade_StepWaitCursorFade(PokemonTradeWork *wk) {
    if (!PokemonTrade2D_ClearCursorIfDisabled(wk)) {
        PokemonTrade_SetState(wk, PokemonTrade_StepExitSubScreen);
    }
}

static void PokemonTrade_StepSubScreenList(PokemonTradeWork *wk) {
    GFL_BGSystemSetEnabledBGsB(0x1f);
    if (PokemonTradeSave_IsMessagePrintDone(wk)) {
        int box = GFL_HIDGetTouchPressedRect(sBoxListRects);
        if (box != TOUCH_RECT_NONE) {
            wk->searchInitial = box + 1;
            PokemonTrade2D_CreateCursorActor(wk, sBoxListRects[box].left, sBoxListRects[box].top);
            if (PokemonTrade_FindMatchingBoxIcon(wk, box)) {
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
                GXS_SetVisibleWnd(GX_WNDMASK_NONE);
                PokemonTrade_SetState(wk, PokemonTrade_StepWaitCursorFade);
                return;
            }
            GFL_MessageDataLoadStringBuffer(wk->msgData, PokemonTrade_Text_NoPokemonSelectedLetter, wk->stringBuffer);
            PokemonTradeSave_OpenMessageWindow(wk, 1, 1, 1, 29, 4);
            GFL_SoundSEPlay(SEQ_SE_BEEP);
        }
        TouchBar_Main(wk->touchBar);
        if (TouchBar_GetDecided(wk->touchBar) == TOUCHBAR_ICON_RETURN) {
            GFL_BGSystemSetEnabledBGsB(0x1a);
            wk->searchInitial = 0;
            PokemonTrade2D_ClearSubScreen(wk);
            PokemonTradeSave_CloseMessageWindowClear(wk);
            GXS_SetVisibleWnd(GX_WNDMASK_NONE);
            PokemonTradeNegotiation_SetOfferMarkersState(wk, 1);
            PokemonTrade2D_FadePaletteAll(wk, 0);
            PokemonTrade_UpdateTouchbarButtons(wk);
            PokemonTrade2D_SetupSubBlend(wk);
            PokemonTrade2D_DeleteCursorActor(wk);
            PokemonTrade_SetState(wk, PokemonTrade_StepExitSubScreen);
        }
    }
}

static void PokemonTrade_StepOpenSubScreen(PokemonTradeWork *wk) {
    PokemonTrade2D_LoadSubScreenGfx(wk);
    GFL_MessageDataLoadStringBuffer(wk->msgData, PokemonTrade_Text_SelectFirstLetterName, wk->stringBuffer);
    PokemonTradeSave_OpenMessageWindow(wk, 1, 1, 1, 29, 4);
    PokemonTrade_SetState(wk, PokemonTrade_StepSubScreenList);
}

static void PokemonTrade_StepBeginOpenSubScreen(PokemonTradeWork *wk) {
    TouchBar_SetIconActive(wk->touchBar, TOUCHBAR_ICON_CUSTOM, FALSE);
    PokemonTradeNegotiation_SetOfferMarkersState(wk, 0);
    G2x_SetBlendBrightness_(REG_DB_BLDCNT_ADDR, 10, -8);
    PokemonTrade2D_FadePaletteAll(wk, 1);
    if (PokemonTradeNegotiation_HasOffer(wk)) {
        TouchBar_SetIconActive(wk->touchBar, TOUCHBAR_ICON_CUSTOM + 1, FALSE);
    }
    PokemonTrade_SetState(wk, PokemonTrade_StepOpenSubScreen);
}

// The x of a column of the strip
static int PokemonTrade_GetColumnX(int column) {
    int n, box;
    if (column == 0) {
        return 0;
    }
    if (column == 1) {
        return 48;
    }
    n = column - 2;
    box = n / 6;
    n %= 6;
    return box * 160 + 96 + n * 26;
}

static BOOL PokemonTrade_IsSlotVisible(PokemonTradeWork *wk, int column) {
    int x = PokemonTrade_GetColumnX(column);
    s16 scroll = wk->scrollX;
    if (scroll < x && scroll + 224 > x) {
        return TRUE;
    }
    x += wk->stripWidth;
    if (scroll < x && scroll + 224 > x) {
        return TRUE;
    }
    return FALSE;
}

static void PokemonTrade_PollGridKeys(PokemonTradeWork *wk) {
    int i;
    int column;
    BOOL moved = FALSE;
    u32 keys = GCTX_HIDGetTypedKeys();
    if (wk->heldIcon != NULL) {
        return;
    }
    if (keys & PAD_BUTTON_R) {
        GCTX_HIDSetUsingTouch(FALSE);
        for (i = 0; i < wk->boxCount + 1; i++) {
            if (sBoxStartX[i] > wk->scrollX) {
                wk->scrollX = sBoxStartX[i];
                moved = TRUE;
                break;
            }
        }
        if (!moved) {
            moved = TRUE;
            wk->scrollX = sBoxStartX[0];
        }
        PokemonTrade_ClampScrollColumn(wk, moved);
    } else if (keys & PAD_BUTTON_L) {
        GCTX_HIDSetUsingTouch(FALSE);
        for (i = wk->boxCount; i >= 0; i--) {
            if (sBoxStartX[i] < wk->scrollX) {
                wk->scrollX = sBoxStartX[i];
                moved = TRUE;
                break;
            }
        }
        if (!moved) {
            moved = TRUE;
            wk->scrollX = sBoxStartX[wk->boxCount];
        }
        PokemonTrade_ClampScrollColumn(wk, moved);
    } else if (GCTX_HIDGetTypedKeys() == PAD_KEY_UP) {
        GCTX_HIDSetUsingTouch(FALSE);
        if (!PokemonTrade2D_GetVisibleColumnRange(wk, &column)) {
            wk->cursorColumn = column;
        }
        wk->cursorRow--;
        if (wk->cursorRow < 0) {
            if (wk->cursorColumn < 2) {
                wk->cursorRow = 2;
            } else {
                wk->cursorRow = 4;
            }
        }
        wk->firstColumn--;
        moved = TRUE;
    } else if (GCTX_HIDGetTypedKeys() == PAD_KEY_DOWN) {
        GCTX_HIDSetUsingTouch(FALSE);
        if (!PokemonTrade2D_GetVisibleColumnRange(wk, &column)) {
            wk->cursorColumn = column;
        }
        wk->cursorRow++;
        if (wk->cursorColumn < 2) {
            if (wk->cursorRow >= 3) {
                wk->cursorRow = 0;
            }
        } else if (wk->cursorRow >= 5) {
            wk->cursorRow = 0;
        }
        wk->firstColumn--;
        moved = TRUE;
    } else if (GCTX_HIDGetTypedKeys() == PAD_KEY_RIGHT) {
        GCTX_HIDSetUsingTouch(FALSE);
        moved = TRUE;
        wk->firstColumn--;
        if (!PokemonTrade2D_GetVisibleColumnRange(wk, &column)) {
            wk->cursorColumn = column;
        } else {
            wk->cursorColumn++;
            if (!PokemonTrade_IsSlotVisible(wk, wk->cursorColumn)) {
                wk->scrollX = PokemonTrade_GetColumnX(wk->cursorColumn + 1) - 256;
                wk->firstColumn = -1;
            }
        }
        if (wk->cursorColumn >= wk->columnCount) {
            wk->cursorColumn = 0;
        }
        if (wk->cursorColumn < 2 && wk->cursorRow >= 3) {
            wk->cursorRow = 2;
        }
    } else if (GCTX_HIDGetTypedKeys() == PAD_KEY_LEFT) {
        GCTX_HIDSetUsingTouch(FALSE);
        wk->firstColumn++;
        moved = TRUE;
        if (!PokemonTrade2D_GetVisibleColumnRange(wk, &column)) {
            wk->cursorColumn = column;
        } else {
            wk->cursorColumn--;
            if (wk->cursorColumn < 0) {
                wk->cursorColumn = wk->columnCount - 1;
            }
            if (!PokemonTrade_IsSlotVisible(wk, wk->cursorColumn)) {
                wk->scrollX = PokemonTrade_GetColumnX(wk->cursorColumn);
                wk->firstColumn = -1;
            }
        }
        if (wk->cursorColumn < 0) {
            wk->cursorColumn = wk->columnCount - 1;
        }
        if (wk->cursorColumn < 2 && wk->cursorRow >= 3) {
            wk->cursorRow = 2;
        }
    }
    if (moved) {
        wk->bgScrollPending = 1;
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        PokemonTrade_Scroll(wk, 0, 1);
    }
}

static void PokemonTrade_Scroll(PokemonTradeWork *wk, BOOL playSound, BOOL send) {
    if (wk->scrollX < 0) {
        wk->scrollX += wk->stripWidth;
    }
    if (wk->stripWidth <= wk->scrollX) {
        wk->scrollX -= wk->stripWidth;
    }
    PokemonTrade2D_UpdateVisibleColumns(wk->boxes, wk, 1);
    PokemonTrade2D_DrawBoxGridScreen(wk);
    PokemonTrade2D_DrawBoxNames(wk);
    if (!GFL_SoundPlayerIsActiveAny() && playSound) {
        GFL_SoundSEPlay(SEQ_SE_SYS_57);
    }
    if (PokemonTrade_IsNetwork(wk) && send) {
        if (GFL_NetIsWifi()) {
            if (wk->scrollX % 16 == 0) {
                GFL_NetSendCommandToMachine(NetHandle_GetOwn(), 0xff, TRADE_NET_COMMAND_SCROLL, sizeof(wk->scrollX),
                                            &wk->scrollX, 0, TRUE, TRUE);
            }
        } else {
            GFL_NetSendCommandToMachine(NetHandle_GetOwn(), 0xff, TRADE_NET_COMMAND_SCROLL, sizeof(wk->scrollX),
                                        &wk->scrollX, 0, TRUE, TRUE);
        }
    } else if (!PokemonTrade_IsNetwork(wk)) {
        wk->partnerScrollX = wk->scrollX;
    }
}

static void PokemonTrade_DragScrollGrid(PokemonTradeWork *wk) {
    u32 x, y;
    u32 i;
    if (wk->heldIcon != NULL) {
        return;
    }
    if (GFL_HIDGetTouchHeldPoint(&x, &y)) {
        if (wk->browseTouchHeld) {
            if (x >= 64 && x < 192 && y >= 168 && y < 188) {
                CellActor_SetAutoAnim(wk->actors[2], TRUE);
                wk->scrollSpeed = (x - wk->scrollTouchX) * 2;
                wk->scrollTouchX = x;
                wk->scrollX -= wk->scrollSpeed;
                if (wk->scrollSpeed > 12) {
                    PokemonTrade_Scroll(wk, TRUE, TRUE);
                } else {
                    PokemonTrade_Scroll(wk, FALSE, TRUE);
                }
            } else {
                wk->scrollSpeed = 0;
            }
        }
        wk->scrollTouchX = x;
    } else {
        wk->scrollTouchX = 0;
    }
    if (!GFL_HIDIsTouchHeld() && wk->scrollSpeed != 0) {
        for (i = 2; i > 0 && wk->scrollSpeed != 0; i--) {
            if (wk->scrollSpeed < 0) {
                wk->scrollSpeed++;
            }
            if (wk->scrollSpeed > 0) {
                wk->scrollSpeed--;
            }
        }
        wk->scrollX -= wk->scrollSpeed;
        PokemonTrade_Scroll(wk, TRUE, TRUE);
    }
}

static void PokemonTrade_StepWaitBrowseRelease(PokemonTradeWork *wk) {
    if (!GFL_HIDIsTouchHeld()) {
        PokemonTrade_SetState(wk, PokemonTrade_StepBrowseGrid);
    }
}

static void PokemonTrade_StepClearPeerSelection(PokemonTradeWork *wk) {
    PokemonTradeNegotiation_FindOfferIndex(wk, wk->targetBox, wk->targetSlot);
    if (!PokemonTrade_IsNetwork(wk) || GFL_NetSendCommand(NetHandle_GetOwn(), TRADE_NET_COMMAND_CLEAR_MON, 0, NULL)) {
        TouchBar_SetIconVisible(wk->touchBar, TOUCHBAR_ICON_CUSTOM + 1, FALSE);
        wk->selectSlot = -1;
        wk->selectBox = -1;
        wk->heldSlot = -1;
        wk->heldBox = -1;
        wk->targetSlot = -1;
        wk->targetBox = -1;
        PokemonTrade_ClearSideMon(wk, 0);
        PokemonTrade_RequestBoxRedraw(wk);
        PokemonTrade_SetState(wk, PokemonTrade_StepWaitBrowseRelease);
    }
}

static void PokemonTrade_StepBeginBrowse(PokemonTradeWork *wk) {
    if (!PokemonTrade_IsNetwork(wk)) {
        PokemonTrade_ClearSideMon(wk, 1);
        PokemonTrade_StepNone(wk);
        PokemonTrade_SetState(wk, PokemonTrade_StepEnterBrowsing);
    } else if (GFL_NetSendCommand(NetHandle_GetOwn(), TRADE_NET_COMMAND_CLEAR_MON, 0, NULL)) {
        PokemonTrade_SetState(wk, PokemonTrade_StepEnterBrowsing);
    }
}

static void PokemonTrade_StepResetGrid(PokemonTradeWork *wk) {
    wk->browseTouchHeld = 0;
    wk->scrollTouchX = 0;
    wk->scrollSpeed = 0;
    MI_CpuFill8(wk->iconSpecies, 0, sizeof(wk->iconSpecies));
    MI_CpuFill8(wk->iconForms, 0, sizeof(wk->iconForms));
    MI_CpuFill8(wk->iconSexes, 0, sizeof(wk->iconSexes));
    PokemonTrade_ShowDragIcon(wk);
    PokemonTradeNegotiation_SetOfferMarkersState(wk, 1);
    if (wk->menu != NULL) {
        AppTaskMenu_Free(wk->menu);
        wk->menu = NULL;
    }
    PokemonTrade_ClearSideMon(wk, 0);
    PokemonTrade_SetState(wk, PokemonTrade_StepBeginBrowse);
}

static void PokemonTrade_StepEnterBrowsing(PokemonTradeWork *wk) {
    TouchBar_SetIconVisible(wk->touchBar, TOUCHBAR_ICON_CUSTOM + 1, FALSE);
    TouchBar_SetIconVisible(wk->touchBar, TOUCHBAR_ICON_CUSTOM, TRUE);
    TouchBar_SetIconActive(wk->touchBar, TOUCHBAR_ICON_CUSTOM, TRUE);
    TouchBar_SetIconVisible(wk->touchBar, TOUCHBAR_ICON_CUSTOM + 2, FALSE);
    PokemonTrade_ResetTouchbarBackButton(wk);
    CellActor_SetVisible(wk->actors[2], TRUE);
    PokemonTrade2D_CreateBoxWindows(wk);
    PokemonTrade2D_SetupSubBlend(wk);
    wk->selectSlot = -1;
    wk->selectBox = -1;
    PokemonTrade_RequestBoxRedraw(wk);
    PokemonTrade_SetState(wk, PokemonTrade_StepBrowseGrid);
}

static void PokemonTrade_UpdateTouchbarButtons(PokemonTradeWork *wk) {
    CellActor_SetVisible(wk->actors[2], TRUE);
    TouchBar_SetIconVisible(wk->touchBar, TOUCHBAR_ICON_CUSTOM + 1, PokemonTradeNegotiation_HasOffer(wk));
    TouchBar_SetIconActive(wk->touchBar, TOUCHBAR_ICON_CUSTOM + 1, PokemonTradeNegotiation_HasOffer(wk));
    TouchBar_SetIconVisible(wk->touchBar, TOUCHBAR_ICON_CUSTOM, TRUE);
    TouchBar_SetIconActive(wk->touchBar, TOUCHBAR_ICON_CUSTOM, TRUE);
    TouchBar_SetIconVisible(wk->touchBar, TOUCHBAR_ICON_CUSTOM + 2, FALSE);
    PokemonTrade_ResetTouchbarBackButton(wk);
    PokemonTrade_RequestBoxRedraw(wk);
}

void PokemonTrade_StepRebuildBrowseScene(PokemonTradeWork *wk) {
    PokemonTradeNegotiation_SetOfferMarkersState(wk, 1);
    MI_CpuFill8(wk->iconSpecies, 0, sizeof(wk->iconSpecies));
    MI_CpuFill8(wk->iconForms, 0, sizeof(wk->iconForms));
    MI_CpuFill8(wk->iconSexes, 0, sizeof(wk->iconSexes));
    PokemonTrade_ShowDragIcon(wk);
    if (wk->menu != NULL) {
        AppTaskMenu_Free(wk->menu);
        wk->menu = NULL;
    }
    PokemonTrade2D_CreateBoxWindows(wk);
    PokemonTrade2D_SetupSubBlend(wk);
    PokemonTrade_UpdateTouchbarButtons(wk);
    PokemonTrade_SetState(wk, PokemonTrade_StepBrowseGrid);
}

static void PokemonTrade_StepConfirmSendOffer(PokemonTradeWork *wk) {
    if (PokemonTrade_IsNegotiationType(wk)) {
        if (!PokemonTradeNegotiation_AddSelectedAsOffer(wk, wk->selectSlot, wk->selectBox)) {
            return;
        }
    } else if (!PokemonTrade_SendSideMon(wk)) {
        return;
    }
    wk->targetBox = -1;
    wk->targetSlot = -1;
    wk->heldSlot = -1;
    wk->heldBox = -1;
    PokemonTrade_RequestBoxRedraw(wk);
    PokemonTrade_SetState(wk, PokemonTrade_StepBrowseGrid);
}

static void PokemonTrade_StepSendOfferConfirm(PokemonTradeWork *wk) {
    int index;
    u32 inParty = FALSE;
    if (wk->selectBox == wk->boxCount) {
        inParty = TRUE;
    }
    if (PokemonTrade_IsNegotiationType(wk)) {
        index = PokemonTradeNegotiation_FindFreeOfferIndex(wk, 0, wk->selectSlot, wk->selectBox);
        if (index != -1) {
            if (GFL_NetSendCommand(NetHandle_GetOwn(), (u16)(TRADE_NET_COMMAND_NEGOTIATION_IN_PARTY + index), 1,
                                   &inParty)) {
                PokemonTrade_SetState(wk, PokemonTrade_StepConfirmSendOffer);
            }
        } else {
            PokemonTrade_SetState(wk, PokemonTrade_StepConfirmSendOffer);
        }
    } else if (GFL_NetSendCommand(NetHandle_GetOwn(), TRADE_NET_COMMAND_IN_PARTY, 1, &inParty)) {
        PokemonTrade_SetState(wk, PokemonTrade_StepConfirmSendOffer);
    }
}

static void PokemonTrade_StepWaitIconFlight(PokemonTradeWork *wk) {
    if (PokemonTrade2D_UpdateIconFlight(wk)) {
        if (PokemonTrade_IsNetwork(wk)) {
            PokemonTrade_SetState(wk, PokemonTrade_StepSendOfferConfirm);
        } else {
            PokemonTrade_SetState(wk, PokemonTrade_StepConfirmSendOffer);
        }
    }
}

static BOOL PokemonTrade_IsTradeTargetValid(PokemonTradeWork *wk, int box, int slot) {
    if (!PokemonTrade_IsNegotiationType(wk)) {
        if (wk->selectSlot == slot && wk->selectBox == box) {
            return TRUE;
        }
    } else if (PokemonTradeNegotiation_FindOfferIndex(wk, box, slot) != -1) {
        return TRUE;
    }
    return FALSE;
}

static BOOL PokemonTrade_StepPeerSelectAction(PokemonTradeWork *wk) {
    BoxPkm *pkm = PokemonTrade_GetBoxPkm(wk->boxes, wk->targetBox, wk->targetSlot, wk);
    if (PokemonTrade_IsTradeTargetValid(wk, wk->targetBox, wk->targetSlot)) {
        GFL_SoundSEPlay(SEQ_SE_MSCL_05);
        if (!PokemonTrade_IsNegotiationType(wk)) {
            PokemonTrade_SetState(wk, PokemonTrade_StepClearPeerSelection);
            return TRUE;
        }
        PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepSendOfferRemoval);
        return TRUE;
    }
    if (pkm != NULL && PML_PkmGetParam(pkm, PKM_PARAM_SPECIES_VALID, NULL)) {
        GFL_SoundSEPlay(SEQ_SE_SELECT4);
        TouchBar_SetIconVisible(wk->touchBar, TOUCHBAR_ICON_CUSTOM + 1, FALSE);
        PokemonTradeSave_CloseTaskMenu(wk);
        PokemonTrade_SetState(wk, PokemonTrade_StepOpenPeerSummary);
        return TRUE;
    }
    PokemonTrade_ShowDragIcon(wk);
    wk->targetBox = -1;
    wk->targetSlot = -1;
    return FALSE;
}

static void PokemonTrade_StepBrowseGrid(PokemonTradeWork *wk) {
    int column;
    wk->showStatusLabels = 1;
    if (GFL_HIDIsTouchHeld()) {
        GCTX_HIDSetUsingTouch(TRUE);
        if (GCTX_HIDGetHeldKeys()) {
            return;
        }
    }
    if (GCTX_HIDIsUsingTouch() && PokemonTrade_GetPressedKeys()) {
        GCTX_HIDSetUsingTouch(FALSE);
        if (!PokemonTrade2D_GetVisibleColumnRange(wk, &column)) {
            wk->cursorColumn = column;
            if (wk->cursorColumn < 2 && wk->cursorRow >= 3) {
                wk->cursorRow = 2;
            }
        } else if (!PokemonTrade_IsSlotVisible(wk, wk->cursorColumn)) {
            int first = PokemonTrade2D_GetScrollColumn(wk);
            int middle = first + 5;
            int target = wk->cursorColumn;
            if (first + 10 >= wk->columnCount && wk->cursorColumn < 20) {
                target += wk->columnCount + 1;
            }
            if (middle < target) {
                wk->scrollX = PokemonTrade_GetColumnX(wk->cursorColumn + 1) - 256;
            } else {
                wk->scrollX = PokemonTrade_GetColumnX(wk->cursorColumn);
            }
            wk->firstColumn = -1;
            wk->bgScrollPending = 1;
            PokemonTrade_Scroll(wk, FALSE, TRUE);
            wk->scrollSpeed = 0;
            return;
        }
        PokemonTrade_RequestBoxRedraw(wk);
        wk->scrollSpeed = 0;
        return;
    }
    if (PokemonTrade_GetPressedKeys() || PokemonTrade_GetTouched()) {
        wk->scrollSpeed = 0;
    }
    if (PokemonTrade_GetTouched()) {
        PokemonTrade_ShowDragIcon(wk);
        wk->targetBox = -1;
        wk->targetSlot = -1;
    }
    PokemonTrade_UpdateDragState(wk);
    PokemonTrade_UpdateDragIcon(wk);
    PokemonTrade_PollGridKeys(wk);
    PokemonTradeNegotiation_PollMarkerTouch(wk);
    if (PokemonTrade_GetPressedKeys() == PAD_BUTTON_A) {
        BoxPkm *pkm;
        int box;
        GCTX_HIDSetUsingTouch(FALSE);
        if (!PokemonTrade2D_GetVisibleColumnRange(wk, &column)) {
            wk->cursorColumn = column;
            if (wk->cursorColumn < 2) {
                if (wk->cursorRow >= 3) {
                    wk->cursorRow = 0;
                }
            } else if (wk->cursorRow >= 5) {
                wk->cursorRow = 0;
            }
        }
        box = PokemonTrade_GetColumnBox(wk->cursorColumn, wk);
        pkm = PokemonTrade_GetBoxPkm(wk->boxes, box, PokemonTrade_GetColumnSlot(wk->cursorColumn, wk->cursorRow), wk);
        if (pkm != NULL && PML_PkmGetParam(pkm, PKM_PARAM_SPECIES_VALID, NULL)) {
            if (PokemonTrade_CanTradeMon(wk, pkm)) {
                GFL_MessageDataLoadStringBuffer(wk->msgData, PokemonTrade_Text_CannotChoosePokemon, wk->stringBuffer);
                PokemonTradeSave_OpenMessageWindowAtPosition(wk, 1, 0);
                PokemonTrade_SetState(wk, PokemonTrade_StepWaitKeyAfterMessage);
                return;
            }
            wk->targetBox = PokemonTrade_GetColumnBox(wk->cursorColumn, wk);
            wk->targetSlot = PokemonTrade_GetColumnSlot(wk->cursorColumn, wk->cursorRow);
            GCTX_HIDSetUsingTouch(FALSE);
            if (PokemonTrade_IsNegotiationType(wk) &&
                PokemonTradeNegotiation_FindOfferIndex(wk, wk->targetBox, wk->targetSlot) != -1) {
                GFL_SoundSEPlay(SEQ_SE_MSCL_05);
                PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepSendOfferRemoval);
                return;
            }
            pkm = PokemonTrade_GetBoxPkm(wk->boxes, wk->targetBox, wk->targetSlot, wk);
            PokemonTrade_ShowDragIcon(wk);
            PokemonTrade2D_PlaceBoxIconActors(wk);
            PokemonTrade_StepPeerSelectAction(wk);
            return;
        }
    }
    switch (PokemonTrade_PollGridIconTouch(wk, FALSE)) {
    case GRID_TOUCH_MESSAGE:
        return;
    case GRID_TOUCH_DESELECT:
        return;
    case GRID_TOUCH_DRAG:
        GCTX_HIDSetUsingTouch(TRUE);
        wk->heldTap = 1;
        break;
    }
    if (!GFL_HIDIsTouchHeld()) {
        if (wk->browseTouchHeld && wk->heldMoved && wk->heldIcon != NULL) {
            BoxPkm *pkm = PokemonTrade_GetBoxPkm(wk->boxes, wk->heldBox, wk->heldSlot, wk);
            wk->browseTouchHeld = 0;
            wk->heldMoved = 0;
            if (hasPokemonChangedForm(pkm) == TRUE) {
                wk->heldBox = -1;
                wk->heldSlot = -1;
                PokemonTrade_ClearDragIcon(wk);
                PokemonTrade_SetState(wk, PokemonTrade_StepShowCannotTradeMessage);
                return;
            }
            if (PokemonTrade_IsSelectedOfferSlot(wk, wk->heldBox, wk->heldSlot)) {
                wk->heldBox = -1;
                wk->heldSlot = -1;
                PokemonTrade_ClearDragIcon(wk);
                PokemonTrade_SetState(wk, PokemonTrade_StepShowHMMoveMessage);
                return;
            }
            wk->targetBox = wk->heldBox;
            wk->targetSlot = wk->heldSlot;
            wk->selectSlot = wk->heldSlot;
            wk->selectBox = wk->heldBox;
            wk->heldIcon = NULL;
            TouchBar_SetIconVisible(wk->touchBar, TOUCHBAR_ICON_CUSTOM + 1, TRUE);
            TouchBar_SetIconActive(wk->touchBar, TOUCHBAR_ICON_CUSTOM + 1, TRUE);
            PokemonTrade2D_StartIconFlight(wk);
            GFL_SoundSEPlay(SEQ_SE_SYS_56);
            PokemonTrade_SetState(wk, PokemonTrade_StepWaitIconFlight);
            return;
        }
        if (wk->browseTouchHeld && wk->heldIcon != NULL && wk->heldTap) {
            wk->targetBox = wk->heldBox;
            wk->targetSlot = wk->heldSlot;
            PokemonTrade_StepPeerSelectAction(wk);
            return;
        }
        if (wk->heldSlot != -1 && wk->heldBox != -1) {
            PokemonTrade_ShowDragIcon(wk);
            PokemonTrade_RequestBoxRedraw(wk);
        } else {
            PokemonTrade_ShowDragIcon(wk);
        }
        wk->browseTouchHeld = 0;
        wk->heldMoved = 0;
        CellActor_SetAutoAnim(wk->actors[2], FALSE);
    }
    PokemonTrade_DragScrollGrid(wk);
    if (GFL_HIDIsTouchHeld()) {
        wk->browseTouchHeld = 1;
    }
    TouchBar_Main(wk->touchBar);
    {
        u32 button = TouchBar_GetTouched(wk->touchBar);
        switch (button) {
        case TOUCHBAR_ICON_RETURN:
        case TOUCHBAR_ICON_CUSTOM:
        case TOUCHBAR_ICON_CUSTOM + 1:
            PokemonTrade_SetState(wk, PokemonTrade_StepTouchbarAction);
            break;
        }
    }
}

static void PokemonTrade_StepTouchbarAction(PokemonTradeWork *wk) {
    TouchBar_Main(wk->touchBar);
    switch (TouchBar_GetDecided(wk->touchBar)) {
    case TOUCHBAR_ICON_RETURN:
        PokemonTrade_SetState(wk, PokemonTrade_StepSlideInSubScreen);
        break;
    case TOUCHBAR_ICON_CUSTOM:
        PokemonTrade_SetState(wk, PokemonTrade_StepBeginOpenSubScreen);
        break;
    case TOUCHBAR_ICON_CUSTOM + 1:
        if (PokemonTrade_IsNegotiationType(wk)) {
            if (PokemonTradeNegotiation_HasOffer(wk)) {
                TouchBar_SetIconVisible(wk->touchBar, TOUCHBAR_ICON_CUSTOM, FALSE);
                TouchBar_SetIconVisible(wk->touchBar, TOUCHBAR_ICON_CUSTOM + 1, FALSE);
                PokemonTrade_ClearDragIcon(wk);
                PokemonTrade_SetState(wk, PokemonTradeNegotiation_StepShowCancelMessage);
                return;
            }
            TouchBar_SetIconVisible(wk->touchBar, TOUCHBAR_ICON_CUSTOM, TRUE);
            TouchBar_SetIconVisible(wk->touchBar, TOUCHBAR_ICON_CUSTOM + 1, FALSE);
        } else if (wk->selectSlot == -1) {
            TouchBar_SetIconVisible(wk->touchBar, TOUCHBAR_ICON_CUSTOM, TRUE);
            TouchBar_SetIconVisible(wk->touchBar, TOUCHBAR_ICON_CUSTOM + 1, FALSE);
        } else {
            PokemonTrade_SetState(wk, PokemonTrade_HideTouchbarButtons);
            return;
        }
        PokemonTrade_SetState(wk, PokemonTrade_StepBrowseGrid);
        break;
    }
}

static void PokemonTrade_StepWaitKeyThenBrowse(PokemonTradeWork *wk) {
    BOOL done = FALSE;
    if (PokemonTradeSave_IsMessagePrintDone(wk)) {
        if (PokemonTrade_GetPressedKeys()) {
            GCTX_HIDSetUsingTouch(FALSE);
            done = TRUE;
        }
        if (PokemonTrade_GetTouched()) {
            GCTX_HIDSetUsingTouch(TRUE);
            done = TRUE;
        }
        if (done) {
            PokemonTradeSave_CloseMessageWindowClear(wk);
            PokemonTrade2D_SetupSubBlend(wk);
            PokemonTrade_SetState(wk, PokemonTrade_StepBrowseGrid);
            wk->firstColumn = -1;
            PokemonTrade2D_UpdateVisibleColumns(wk->boxes, wk, 1);
        }
    }
}

static void PokemonTrade_InitMultiCellSpriteSystem(PokemonTradeWork *wk) {
    PokemonTrade2D_InitG3DSystem(wk);
    wk->multiCellSpriteSystem = MultiCellSpriteSystem_Create(4, HEAPID_TAIL(wk->heapId));
    MultiCellSpriteSystem_SetTexBase(wk->multiCellSpriteSystem, 0x30000);
    MultiCellSpriteSystem_EnableOrtho(wk->multiCellSpriteSystem);
}

static void PokemonTrade_ExitMultiCellSpriteSystem(PokemonTradeWork *wk) {
    PokemonTrade3D_DeleteMultiCellSpriteSlot(wk, 0);
    PokemonTrade3D_DeleteMultiCellSpriteSlot(wk, 1);
    MultiCellSpriteSystem_Free(wk->multiCellSpriteSystem);
    wk->multiCellSpriteSystem = NULL;
    GFL_G3DCameraFree(wk->camera);
    GFL_G3DSystemFree();
}

static void PokemonTrade_InitDisplay(PokemonTradeWork *wk) {
    GFL_BGSystemCreate(HEAPID_POKEMON_TRADE);
    BmpWindow_InitAllocator(wk->heapId);
    PokemonTrade2D_InitDisplayAndCellActor(wk);
    PokemonTrade2D_SetupMainBgs(wk);
    PokemonTrade2D_SetupSubBgs(wk);
}

static void PokemonTrade_ExitDisplay(PokemonTradeWork *wk) {
    CellActorSystem_Delete();
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
}

static void PokemonTrade_LoadSceneResources(PokemonTradeWork *wk) {
    PokemonTrade2D_RegisterIconCharResources(wk);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 4, 0x1c0, 0x20, wk->heapId);
    PokemonTradeNegotiation_ExitMarkers(wk);
    if (wk->type < TRADE_TYPE_IRCDEMO) {
        PokemonTrade2D_RegisterIconSpriteResources(wk);
    }
    PokemonTrade2D_CreateBoxIconActors(wk);
    PokemonTrade2D_LoadMainGfxAndMessageWindow(wk);
    PokemonTrade2D_LoadBackgroundGfx(wk);
    PokemonTrade2D_CreateBoxWindows(wk);
    PokemonTrade2D_UpdateVisibleColumns(wk->boxes, wk, 0);
}

static void PokemonTrade_VBlank(TCB *tcb, void *data) {
    PokemonTradeWork *wk = data;
    CellActorSystem_VBlank();
    if (wk->bgScrollPending) {
        GFL_BGSystemMoveBG(7, BG_MOVE_SET_X, wk->bgScrollX);
        GFL_BGSystemMoveBG(5, BG_MOVE_SET_X, wk->bgScrollX);
        wk->bgScrollPending = 0;
    }
}

static void PokemonTrade_SetupGameData(PokemonTradeWork *wk, GameData *gameData, u16 friendIndex) {
    u32 i;
    for (i = 0; i < 3; i++) {
        wk->recvPkm[i] =
            GFL_HeapAllocate(HEAPID_POKEMON_TRADE, PokemonParty_GetPkmRawSize(), TRUE, "pokemontrade_proc.c", 4078);
    }
    if (gameData != NULL) {
        wk->gameData = gameData;
        wk->boxes = GameData_GetBoxSaveAccessor(gameData);
        wk->myInfo = GetGameDataPlayerInfo(gameData);
        wk->party = GameData_GetParty(gameData);
        if (wk->partnerInfo == NULL) {
            if (PokemonTrade_IsNetwork(wk)) {
                wk->partnerInfo = GameData_GetPlayerInfoByNetID(gameData, 1 - NetSystem_GetNetId());
            } else {
                wk->partnerInfo = GameData_GetPlayerInfoByNetID(gameData, 1);
            }
        }
    }
}

static void PokemonTrade_FreeMons(PokemonTradeWork *wk, BOOL hasParam) {
    u32 i;
    for (i = 0; i < 3; i++) {
        GFL_HeapFree(wk->recvPkm[i]);
    }
}

static void PokemonTrade_SetupBoxCounts(PokemonTradeWork *wk) {
    int count = BoxSaveAccessor_GetAvailableBoxCount(wk->boxes);
    wk->columnCount = count * 6 + 2;
    wk->boxCount = count;
    wk->stripTileWidth = count * 20 + 12;
    wk->stripWidth = count * 160 + 96;
}

// Fills the icons of the party (with the first box) or a box
static void PokemonTrade_BuildTradeRecords(PokemonTradeWork *wk, int box) {
    int i;
    BoxPkm *pkm;
    TradeBoxEntry *entries = wk->boxEntries;
    if (box == 0) {
        MI_CpuFill8(entries, 0, sizeof(wk->boxEntries));
        for (i = 0; i < 6; i++) {
            pkm = PokemonTrade_GetBoxPkm(wk->boxes, wk->boxCount, i, wk);
            if (pkm != NULL && PML_PkmGetParam(pkm, PKM_PARAM_SPECIES_VALID, NULL)) {
                u32 species = PML_PkmGetParam(pkm, PKM_PARAM_LEGAL_SPECIES, NULL);
                if (species != 0) {
                    TradeBoxEntry *entry = &entries[i];
                    entry->species = species;
                    entry->form = PML_PkmGetParam(pkm, PKM_PARAM_FORM, NULL);
                    entry->sex = PML_PkmGetParam(pkm, PKM_PARAM_SEX, NULL);
                }
            }
        }
    }
    // One box a frame: the loop stops after its first pass, as the original's does
    while (box < 24) {
        for (i = 0; i < 30; i++) {
            int index = box * 30 + 6 + i;
            pkm = PokemonTrade_GetBoxPkm(wk->boxes, box, i, wk);
            if (pkm != NULL && PML_PkmGetParam(pkm, PKM_PARAM_SPECIES_VALID, NULL)) {
                u32 species = PML_PkmGetParam(pkm, PKM_PARAM_LEGAL_SPECIES, NULL);
                if (species != 0) {
                    TradeBoxEntry *entry = &entries[index];
                    entry->species = species;
                    entry->form = PML_PkmGetParam(pkm, PKM_PARAM_FORM, NULL);
                    entry->sex = PML_PkmGetParam(pkm, PKM_PARAM_SEX, NULL);
                }
            }
        }
        break;
    }
}

void PokemonTrade_DeleteAllResources(PokemonTradeWork *wk) {
    int i;
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    PokemonTrade2D_DeleteAllOfferIconActors(wk);
    PokemonTrade3D_RemoveCurrentUnit(wk);
    PokemonTradeNegotiation_ReleaseIconResources(wk);
    PokemonTradeNegotiation_ResetMarkers(wk);
    PokemonTradeNegotiation_DeleteHeaderWindows(wk);
    PokemonTrade2D_DeleteBoxWindows(wk);
    PokemonTrade3D_DeleteMultiCellSpriteSlot(wk, 1);
    PokemonTrade2D_DeletePickedIconActor(wk);
    PokemonTradeNegotiation_UpdateOfferMarkers(wk);
    PokemonTradeSave_DeleteOfferListWindows(wk);
    PokemonTrade2D_DeleteAllBoxIcons(wk);
    PokemonTradeSave_DeleteOfferCardWindow(wk, 0);
    PokemonTradeSave_DeleteOfferCardWindow(wk, 1);
    if (wk->touchBar != NULL) {
        TouchBar_Free(wk->touchBar);
        wk->touchBar = NULL;
    }
    PokemonTrade2D_DeleteOfferIcons(wk);
    if (wk->cellActorUnit != NULL) {
        CellActorUnit_Delete(wk->cellActorUnit);
        wk->cellActorUnit = NULL;
    }
    PokemonTradeSave_DeleteMessageResources(wk);
    PokemonTradeNegotiation_FreeOfferMons(wk);
    PokemonTradeSave_DeletePartnerOfferCard(wk, 0);
    PokemonTradeSave_DeletePartnerOfferCard(wk, 1);
    PokemonTrade2D_FreeBackgroundPalette(wk);
    PokemonTrade2D_FreeMainResources(wk);
    PokemonTrade2D_ExitSubBgs(wk);
    if (wk->fade != NULL) {
        GFL_HeapFree(wk->fade);
        wk->fade = NULL;
    }
    for (i = 0; i < 4; i++) {
        if (wk->multiCellSpriteMoves[i] != NULL) {
            GFL_HeapFree(wk->multiCellSpriteMoves[i]);
            wk->multiCellSpriteMoves[i] = NULL;
        }
    }
}

// Restores the music from before the trade
static void PokemonTrade_RestoreBGM(PokemonTradeWork *wk) {
    switch (wk->bgmCount) {
    case 0:
        break;
    case 2:
        GFL_SoundBGMPop();
        GFL_SoundBGMSetPaused(FALSE);
        // fallthrough
    case 1:
        GFL_SoundBGMPop();
        GFL_SoundBGMSetPaused(FALSE);
        GFL_SoundBGMFadeIn(30);
        break;
    }
    wk->bgmCount = 0;
}

static PokemonTradeWork *PokemonTrade_CreateWork(GameProc *proc, u32 heapSize) {
    PokemonTradeWork *wk;
    GFL_HeapCreateRoot(sHeapMemory, sizeof(sHeapMemory), HEAPID_POKEMON_TRADE);
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_IRC_BATTLE_MENU, heapSize);
    wk = GFL_ProcInitSubsystem(proc, sizeof(PokemonTradeWork), HEAPID_POKEMON_TRADE);
    MI_CpuFill8(wk, 0, sizeof(PokemonTradeWork));
    return wk;
}

static BOOL PokemonTrade_Init(GameProc *proc, u32 *state, PokemonTradeParam *param, PokemonTradeWork *wk, int type) {
    if (type < 5) {
        GFL_OvlLoad(OVERLAY_APP_UI);
        GFL_OvlLoad(OVERLAY_ID(189));
    }
    if (type == TRADE_TYPE_IRC || type == TRADE_TYPE_IRCDEMO) {
        GFL_OvlLoad(OVERLAY_ID(192));
    } else {
        GFL_OvlLoad(OVERLAY_ID(193));
    }
    GFL_BGSystemSetDisplayLayout(1);
    wk->heapId = HEAPID_IRC_BATTLE_MENU;
    wk->type = type;
    wk->param = param;
    wk->pkm[0] =
        GFL_HeapAllocate(HEAPID_POKEMON_TRADE, PokemonParty_GetPkmRawSize(), TRUE, "pokemontrade_proc.c", 4379);
    wk->pkm[1] =
        GFL_HeapAllocate(HEAPID_POKEMON_TRADE, PokemonParty_GetPkmRawSize(), TRUE, "pokemontrade_proc.c", 4380);
    wk->savedObjPalette = GFL_HeapAllocate(HEAPID_POKEMON_TRADE, 0x200, FALSE, "pokemontrade_proc.c", 4381);
    wk->savedBGPalette = GFL_HeapAllocate(HEAPID_POKEMON_TRADE, 0x200, FALSE, "pokemontrade_proc.c", 4382);
    wk->nationalDex = PokemonDex_IsNationalObtained(GameData_GetPokedex(param->gameData));
    if (param != NULL) {
        PokemonTrade_SetupGameData(wk, param->gameData, param->unk2E);
    }
    PokemonTrade_SetupBoxCounts(wk);
    PokemonTrade_InitMultiCellSpriteSystem(wk);
    PokemonTrade_InitDisplay(wk);
    wk->cellActorUnit = CellActorUnit_Create(340, 0, wk->heapId);
    if (PokemonTrade_IsNetwork(wk)) {
        NetCommand_AddTable(TRADE_NET_COMMAND_BASE, sNetCommands, NELEMS(sNetCommands), wk);
        GflNet_SetAutoExit(TRUE);
        GFL_NetSetDisconnectError(TRUE);
    }
    wk->vblankTcb = GFL_VBlankTCBAdd(PokemonTrade_VBlank, wk, 0);
    wk->heldIcon = NULL;
    wk->selectSlot = -1;
    wk->sceneId = -1;
    wk->heldSlot = -1;
    wk->heldBox = -1;
    wk->targetBox = -1;
    wk->targetSlot = -1;
    PokemonTrade3D_Init3DScene(wk);
    if (param->next == 1) {
        GFL_BGSystemSetEnabledBGsA(0x10);
        PokemonTrade_SetState(wk, PokemonTradeSave_StepSaveCancelNotice);
        param->next = 0;
        return TRUE;
    }
    PokemonTradeSave_CreateMessageResources(wk);
    PokemonTrade2D_CreateFontResource(wk);
    if (wk->type < TRADE_TYPE_IRCDEMO) {
        PokemonTrade_LoadSceneResources(wk);
        PokemonTrade_CreateTouchBar(wk);
        GFL_NetSetIconScreen(TRUE, wk->heapId);
    }
    PokemonTrade3D_AddUnitAndInit(wk, 0);
    GFL_BGSystemSetEnabledBGsA(0);
    GFL_BGSystemSetEnabledBGsB(0);
    PokemonTrade_SetState(wk, PokemonTrade_StepRestartNetSession);
    return TRUE;
}

static BOOL PokemonTrade_ProcInitWifiClub(GameProc *proc, u32 *state, void *param, void *work) {
    PokemonTradeWork *wk = PokemonTrade_CreateWork(proc, 0xc6000);
    return PokemonTrade_Init(proc, state, param, wk, TRADE_TYPE_WIFICLUB);
}

static BOOL PokemonTrade_ProcInitIrc(GameProc *proc, u32 *state, void *param, void *work) {
    PokemonTradeWork *wk = PokemonTrade_CreateWork(proc, 0xc6000);
    return PokemonTrade_Init(proc, state, param, wk, TRADE_TYPE_IRC);
}

static BOOL PokemonTrade_StartRequest1(GameProc *proc, u32 *state, void *param, void *work) {
    PokemonTradeParam *trade = param;
    PokemonTradeWork *wk = PokemonTrade_CreateWork(proc, 0xc6000);
    int i;
    for (i = 0; i < 2; i++) {
        wk->wantedKind[i] = 0;
        wk->wantedLevel[i] = 1;
    }
    wk->partnerInfo = GameData_GetPlayerInfoByNetID(trade->gameData, 1 - NetSystem_GetNetId());
    return PokemonTrade_Init(proc, state, trade, wk, TRADE_TYPE_UNION);
}

static BOOL PokemonTrade_ProcInitGtsNegotiation(GameProc *proc, u32 *state, void *param, void *work) {
    PokemonTradeParam *trade = param;
    GtsNegotiationParam *negotiation = trade->negotiation;
    PokemonTradeWork *wk = PokemonTrade_CreateWork(proc, 0xc6000);
    int i;
    if (negotiation != NULL) {
        if (negotiation->result == GTS_NEGOTIATION_RESULT_ANYONE) {
            for (i = 0; i < 2; i++) {
                wk->wantedKind[i] = negotiation->requests[i].kind;
                wk->wantedLevel[i] = negotiation->requests[i].level;
            }
        } else {
            for (i = 0; i < 2; i++) {
                wk->wantedKind[i] = -1;
                wk->wantedLevel[i] = -1;
            }
        }
    }
    return PokemonTrade_Init(proc, state, trade, wk, TRADE_TYPE_GTS_NEGOTIATION);
}

static void PokemonTrade_SetupMultiCellSpritePokemon(PokemonTradeDemoParam *demo, PokemonTradeWork *wk) {
    MI_CpuCopy8(demo->pkm[0], wk->pkm[0], PokemonParty_GetPkmRawSize());
    MI_CpuCopy8(demo->pkm[1], wk->pkm[1], PokemonParty_GetPkmRawSize());
    PokemonTrade3D_AddPokemonMultiCellSpritePlain(wk, 0, 1, demo->pkm[0], 1);
    PokemonTrade3D_AddPokemonMultiCellSpritePlain(wk, 1, 1, demo->pkm[1], 1);
    MultiCellSprite_Hide(!PokemonTrade_IsNegotiationType(wk) ? wk->multiCellSprite[1] : wk->multiCellSprite[0]);
    wk->myInfo = demo->myInfo;
    wk->partnerInfo = demo->partnerInfo;
    GFL_NetSetIconScreen(FALSE, wk->heapId);
    GFL_FadeSet(3, 16, 0, 2);
}

static BOOL PokemonTrade_StartRequest4(GameProc *proc, u32 *state, void *param, void *work) {
    PokemonTradeDemoParam *demo = param;
    PokemonTradeWork *wk = PokemonTrade_CreateWork(proc, 0xc6000);
    BOOL ret;
    demo->trade.gameData = demo->gameData;
    ret = PokemonTrade_Init(proc, state, &demo->trade, wk, TRADE_TYPE_IRCDEMO);
    PokemonTrade_SetupMultiCellSpritePokemon(demo, wk);
    PokemonTrade_SetState(wk, PokemonTradeIrcDemo_Start);
    return ret;
}

static BOOL PokemonTrade_StartRequest7(GameProc *proc, u32 *state, void *param, void *work) {
    PokemonTradeDemoParam *demo = param;
    PokemonTradeWork *wk = PokemonTrade_CreateWork(proc, 0x96000);
    BOOL ret;
    demo->trade.gameData = demo->gameData;
    ret = PokemonTrade_Init(proc, state, &demo->trade, wk, TRADE_TYPE_GTS_WITHDRAW);
    PokemonTrade_SetupMultiCellSpritePokemon(demo, wk);
    PokemonTrade_SetState(wk, PokemonTradeDemoDown_Start);
    return ret;
}

static BOOL PokemonTrade_StartRequest8(GameProc *proc, u32 *state, void *param, void *work) {
    PokemonTradeDemoParam *demo = param;
    PokemonTradeWork *wk = PokemonTrade_CreateWork(proc, 0x96000);
    BOOL ret;
    demo->trade.gameData = demo->gameData;
    ret = PokemonTrade_Init(proc, state, &demo->trade, wk, TRADE_TYPE_GTS_TRADE);
    PokemonTrade_SetupMultiCellSpritePokemon(demo, wk);
    PokemonTrade_SetState(wk, PokemonTradeDemoMiddle_Start);
    return ret;
}

static BOOL PokemonTrade_StartRequest6(GameProc *proc, u32 *state, void *param, void *work) {
    PokemonTradeDemoParam *demo = param;
    PokemonTradeWork *wk = PokemonTrade_CreateWork(proc, 0x96000);
    BOOL ret;
    demo->trade.gameData = demo->gameData;
    ret = PokemonTrade_Init(proc, state, &demo->trade, wk, TRADE_TYPE_GTS_DEPOSIT);
    PokemonTrade_SetupMultiCellSpritePokemon(demo, wk);
    PokemonTrade_SetState(wk, PokemonTradeDemoCommon_Start);
    return ret;
}

static BOOL PokemonTrade_ProcMain(GameProc *proc, u32 *state, void *param, void *work) {
    u8 letter, shadow, background;
    int i;
    PokemonTradeWork *wk = work;
    BOOL done = TRUE;
    PokemonTradeState step = wk->state;
    if (BeaconStatus_IsLocked()) {
        return FALSE;
    }
    if (step != NULL) {
        step(wk);
        wk->timer++;
        done = FALSE;
        for (i = 0; i < 2; i++) {
            PokemonTradeNegotiation_DrawOfferStatusLabel(wk, i, wk->statusLabels[i], 0);
        }
    }
    if (wk->pendingSideMon != 0 && wk->inSummary == 0) {
        PokemonTrade_SetSideMon(wk, 1, wk->pkm[wk->pendingSideMon - 1]);
        wk->pendingSideMon = 0;
    }
    PokemonTrade_UpdateBGM(wk);
    PokemonTradeNegotiation_TickMarkerTimers(wk);
    CellActorSystem_Draw();
    if (wk->menu != NULL) {
        AppTaskMenu_Update(wk->menu);
    }
    if (wk->menuWin != NULL) {
        AppTaskMenuWindow_Update(wk->menuWin);
    }
    if (wk->monAckPending) {
        if (GFL_NetSendCommand(NetHandle_GetOwn(), TRADE_NET_COMMAND_MON_ACK, 0, NULL)) {
            wk->monAckPending = 0;
        }
    }
    if (wk->tcbEx != NULL) {
        GFL_TextRndGetGlobalColors(&letter, &shadow, &background);
        GFL_TextRndUpdateColorIndexLUT(1, 2, 15);
        GFL_TCBExManagerUpdate(wk->tcbEx);
        GFL_TextRndUpdateColorIndexLUT(letter, shadow, background);
        PrintQueue_Main(wk->printQueue);
    }
    PokemonTradeNegotiation_TickOfferSlotTimers(wk);
    GFL_G3DSystemReset();
    GFL_G3DCameraFlush(wk->camera);
    GFL_G3DSystemMtxViewFlush();
    MultiCellSpriteSystem_Update(wk->multiCellSpriteSystem);
    MultiCellSpriteSystem_Draw(wk->multiCellSpriteSystem);
    PokemonTrade3D_Update3DScene(wk);
    GFL_G3DSystemRequestSwapBuffers();
    if (PokemonTrade_IsNetwork(wk) && wk->netSave == NULL && GFL_NetErrCheck()) {
        if (wk->tradeUnsaved) {
            GFL_NetErrShowWifi(0x29);
        }
        if (wk->http != NULL) {
            NHttpRap_EndRequest(wk->http);
            NHttpRap_Destroy(wk->http);
            wk->http = NULL;
            DWCRap_SetErrorFunc(NULL, NULL);
            DWCRapCommon_EndSubHeap();
        }
        if (GFL_NetIsWifi()) {
            DWCRapCommon_CheckError(1, 1);
        } else if (wk->type != TRADE_TYPE_UNION) {
            GFL_NetErrMarkShown();
        }
        wk->param->next = 2;
        PokemonTrade_RestoreBGM(wk);
        done = TRUE;
        Wipe_SetScreenCovered(0, 0);
        Wipe_SetScreenCovered(1, 0);
    }
    return done;
}

static BOOL PokemonTrade_ProcExit(GameProc *proc, u32 *state, void *param, void *work) {
    PokemonTradeWork *wk = work;
    int type = wk->type;
    if (!GFL_WipeIsFinished()) {
        return FALSE;
    }
    GFL_HeapFree(wk->savedObjPalette);
    GFL_HeapFree(wk->savedBGPalette);
    PokemonTrade2D_DeleteMarkingIcon(&wk->infoIcons[0]);
    PokemonTrade2D_DeleteMarkingIcon(&wk->infoIcons[1]);
    PokemonTrade2D_DeleteMarkingIcon(&wk->infoIcons[2]);
    PokemonTrade2D_ClearSubScreen(wk);
    PokemonTrade_DeleteAllResources(wk);
    BeaconStatus_DoNothing();
    if (PokemonTrade_IsNetwork(wk)) {
        NetCommand_RemoveTable(TRADE_NET_COMMAND_BASE);
    }
    PokemonTrade3D_Delete3DScene(wk);
    GFL_HeapFree(wk->pkm[0]);
    GFL_HeapFree(wk->pkm[1]);
    GFL_TCBRemove(wk->vblankTcb);
    PokemonTrade_FreeMons(wk, param != NULL);
    PokemonTrade_ExitMultiCellSpriteSystem(wk);
    PokemonTrade_ExitDisplay(wk);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_IRC_BATTLE_MENU);
    GFL_HeapDelete(HEAPID_POKEMON_TRADE);
    if (type < 5) {
        GFL_OvlUnload(OVERLAY_ID(189));
        GFL_OvlUnload(OVERLAY_APP_UI);
    }
    if (type == TRADE_TYPE_IRC || type == TRADE_TYPE_IRCDEMO) {
        GFL_OvlUnload(OVERLAY_ID(192));
    } else {
        GFL_OvlUnload(OVERLAY_ID(193));
    }
    return TRUE;
}

// Moves the cursor of the keys with a jump to another box
static void PokemonTrade_ClampScrollColumn(PokemonTradeWork *wk, BOOL moved) {
    if (moved) {
        int column = PokemonTrade2D_GetScrollColumn(wk) + 2;
        if (column >= wk->columnCount) {
            column -= wk->columnCount;
        }
        if (wk->scrollX == sBoxStartX[0]) {
            column = 2;
        } else if (wk->scrollX == sBoxStartX[wk->boxCount]) {
            column = 0;
            if (wk->cursorRow >= 3) {
                wk->cursorRow = 2;
            }
        }
        wk->cursorColumn = column;
        wk->firstColumn = -1;
    }
}

const GameProcFunctions POKEMON_TRADE_GTS_TRADE_PROC_FUNCTIONS = {
    PokemonTrade_StartRequest8,
    PokemonTrade_ProcMain,
    PokemonTrade_ProcExit,
};

const GameProcFunctions POKEMON_TRADE_GTS_DEPOSIT_PROC_FUNCTIONS = {
    PokemonTrade_StartRequest6,
    PokemonTrade_ProcMain,
    PokemonTrade_ProcExit,
};

const GameProcFunctions POKEMON_TRADE_PROC_FUNCTIONS = {
    PokemonTrade_ProcInitGtsNegotiation,
    PokemonTrade_ProcMain,
    PokemonTrade_ProcExit,
};

const GameProcFunctions POKEMON_TRADE_IRCDEMO_PROC_FUNCTIONS = {
    PokemonTrade_StartRequest4,
    PokemonTrade_ProcMain,
    PokemonTrade_ProcExit,
};

const GameProcFunctions POKEMON_TRADE_WIFICLUB_PROC_FUNCTIONS = {
    PokemonTrade_ProcInitWifiClub,
    PokemonTrade_ProcMain,
    PokemonTrade_ProcExit,
};

const GameProcFunctions POKEMON_TRADE_IRC_PROC_FUNCTIONS = {
    PokemonTrade_ProcInitIrc,
    PokemonTrade_ProcMain,
    PokemonTrade_ProcExit,
};

const GameProcFunctions POKEMON_TRADE_GTS_WITHDRAW_PROC_FUNCTIONS = {
    PokemonTrade_StartRequest7,
    PokemonTrade_ProcMain,
    PokemonTrade_ProcExit,
};

const GameProcFunctions POKEMON_TRADE_UNION_PROC_FUNCTIONS = {
    PokemonTrade_StartRequest1,
    PokemonTrade_ProcMain,
    PokemonTrade_ProcExit,
};
