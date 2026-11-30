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

static BOOL PokemonTrade_IsMailBoxFull(PokemonTradeWork *work);
static void PokemonTrade_UpdateBGM(PokemonTradeWork *work);
static void PokemonTrade_RequestBoxRedraw(PokemonTradeWork *work);
static void PokemonTrade_UpdateDragState(PokemonTradeWork *work);
static void PokemonTrade_UpdateDragIcon(PokemonTradeWork *work);
static void PokemonTrade_ClearDragIcon(PokemonTradeWork *work);
static void PokemonTrade_ShowDragIcon(PokemonTradeWork *work);
static void PokemonTrade_BeginDrag(PokemonTradeWork *work, CellActor *icon, int column, int row, BoxPkm *pkm);
static void PokemonTrade_StepNone(PokemonTradeWork *work);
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
static void PokemonTrade_RecvOfferMonCommon(u32 value, int index, int netId, PokemonTradeWork *work, NetHandle *handle);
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
static void PokemonTrade_WaitFadeOutToEnd(PokemonTradeWork *work);
static void PokemonTrade_ClearSideMon(PokemonTradeWork *work, int side);
static BOOL PokemonTrade_IsSelectedOfferSlot(PokemonTradeWork *work, int box, int slot);
static BOOL PokemonTrade_IsBadPkm(PartyPkm *pkm);
static void PokemonTrade_BuildPartyPacket(PokemonTradeWork *work);
static void PokemonTrade_ShowIntroMessage(PokemonTradeWork *work);
static void PokemonTrade_PlaceCursorIcon(PokemonTradeWork *work, int side, BOOL showSummary);
static void PokemonTrade_StepReturnFromSummary(PokemonTradeWork *work);
static void PokemonTrade_StepMain(PokemonTradeWork *work);
static void PokemonTrade_StepAfterSummaryWipe(PokemonTradeWork *work);
static void PokemonTrade_StepMainMenuChoice(PokemonTradeWork *work);
static void PokemonTrade_StepShowTradeSummary(PokemonTradeWork *work);
static void PokemonTrade_StepOpenMainMenu(PokemonTradeWork *work);
static void PokemonTrade_StepWaitSync20(PokemonTradeWork *work);
static void PokemonTrade_StepStartSync20(PokemonTradeWork *work);
static void PokemonTrade_StepIntro(PokemonTradeWork *work);
static void PokemonTrade_StepSendIntroReady(PokemonTradeWork *work);
static void PokemonTrade_StepMenuChoice(PokemonTradeWork *work);
static void PokemonTrade_StepOpenMenu(PokemonTradeWork *work);
static void PokemonTrade_StepSendPartyBoxSelected(PokemonTradeWork *work);
static void PokemonTrade_HideTouchbarButtons(PokemonTradeWork *work);
static void PokemonTrade_SetDragTarget(PokemonTradeWork *work, u32 column, u32 row);
static int PokemonTrade_PollGridIconTouch(PokemonTradeWork *work, BOOL setTarget);
static void PokemonTrade_StepWaitKeyAfterMessage(PokemonTradeWork *work);
static void PokemonTrade_ShowRefusalMessage(PokemonTradeWork *work, u32 msg, BOOL instant);
static void PokemonTrade_StepShowHMMoveMessage(PokemonTradeWork *work);
static void PokemonTrade_StepShowCannotTradeMessage(PokemonTradeWork *work);
static void PokemonTrade_StepShowCannotChooseMessage(PokemonTradeWork *work);
static void PokemonTrade_ShowPeerSummary(PokemonTradeWork *work);
static void PokemonTrade_StepAddOffer(PokemonTradeWork *work);
static void PokemonTrade_StepSendNegotiationInParty(PokemonTradeWork *work);
static void PokemonTrade_StepAddOfferAndConfirm(PokemonTradeWork *work);
static void PokemonTrade_StepSendNegotiationInPartyAndConfirm(PokemonTradeWork *work);
static void PokemonTrade_StepWaitTouchReleasePeer(PokemonTradeWork *work);
static BOOL PokemonTrade_PollGridTouch(PokemonTradeWork *work, int *box, int *slot, int *column, int *row);
static void PokemonTrade_StepPeerSummaryMenu(PokemonTradeWork *work);
static void PokemonTrade_StepOpenPeerSummary(PokemonTradeWork *work);
static void PokemonTrade_StepSendCursorChoice(PokemonTradeWork *work);
static void PokemonTrade_StepResolveCursorResult(PokemonTradeWork *work);
static void PokemonTrade_StepRebuildTradeScene(PokemonTradeWork *work);
static void PokemonTrade_StepRestoreBrowseScene(PokemonTradeWork *work);
static void PokemonTrade_StepWaitThenRestoreScene(PokemonTradeWork *work);
static void PokemonTrade_StepBeginWipeToRestore(PokemonTradeWork *work);
static void PokemonTrade_StepWaitSyncThenWipe(PokemonTradeWork *work);
static void PokemonTrade_StepSendTradeData(PokemonTradeWork *work);
static void PokemonTrade_StepBuildTradeRecord(PokemonTradeWork *work);
static void PokemonTrade_StepBuildMarkingTable(PokemonTradeWork *work);
static void PokemonTrade_StepSendBoxInfo(PokemonTradeWork *work);
static void PokemonTrade_StepLoadBoxIconGfx(PokemonTradeWork *work);
static void PokemonTrade_StepWaitNetSync22(PokemonTradeWork *work);
static void PokemonTrade_StepAfterWipeLoadBox(PokemonTradeWork *work);
static void PokemonTrade_StepRestartNetSession(PokemonTradeWork *work);
static void PokemonTrade_StepWaitMessageThenResolve(PokemonTradeWork *work);
static void PokemonTrade_StepClearOffersNewRound(PokemonTradeWork *work);
static void PokemonTrade_StepWaitMessageThenClear(PokemonTradeWork *work);
static void PokemonTrade_StepSendContinue(PokemonTradeWork *work);
static void PokemonTrade_StepSendStartRound(PokemonTradeWork *work);
static void PokemonTrade_StepSummaryMenuChoice(PokemonTradeWork *work);
static void PokemonTrade_StepOpenSummaryMenu(PokemonTradeWork *work);
static void PokemonTrade_StepShowSummaryMessage(PokemonTradeWork *work);
static void PokemonTrade_StepSlideInSubScreen(PokemonTradeWork *work);
static BOOL PokemonTrade_FindMatchingBoxIcon(PokemonTradeWork *work, u32 initial);
static void PokemonTrade_StepCloseSubScreenDone(PokemonTradeWork *work);
static void PokemonTrade_StepExitSubScreen(PokemonTradeWork *work);
static void PokemonTrade_StepWaitCursorFade(PokemonTradeWork *work);
static void PokemonTrade_StepSubScreenList(PokemonTradeWork *work);
static void PokemonTrade_StepOpenSubScreen(PokemonTradeWork *work);
static void PokemonTrade_StepBeginOpenSubScreen(PokemonTradeWork *work);
static int PokemonTrade_GetColumnX(int column);
static BOOL PokemonTrade_IsSlotVisible(PokemonTradeWork *work, int column);
static void PokemonTrade_StepSendNewRound(PokemonTradeWork *work);
static BOOL PokemonTrade_SendSideMon(PokemonTradeWork *work);
static void PokemonTrade_PollGridKeys(PokemonTradeWork *work);
static void PokemonTrade_Scroll(PokemonTradeWork *work, BOOL playSound, BOOL send);
static void PokemonTrade_DragScrollGrid(PokemonTradeWork *work);
static void PokemonTrade_StepWaitBrowseRelease(PokemonTradeWork *work);
static void PokemonTrade_StepClearPeerSelection(PokemonTradeWork *work);
static void PokemonTrade_StepBeginBrowse(PokemonTradeWork *work);
static void PokemonTrade_StepResetGrid(PokemonTradeWork *work);
static void PokemonTrade_StepEnterBrowsing(PokemonTradeWork *work);
static void PokemonTrade_UpdateTouchbarButtons(PokemonTradeWork *work);
static void PokemonTrade_StepConfirmSendOffer(PokemonTradeWork *work);
static void PokemonTrade_StepSendOfferConfirm(PokemonTradeWork *work);
static void PokemonTrade_StepWaitIconFlight(PokemonTradeWork *work);
static BOOL PokemonTrade_IsTradeTargetValid(PokemonTradeWork *work, int box, int slot);
static void PokemonTrade_StepTouchbarAction(PokemonTradeWork *work);
static void PokemonTrade_StepWaitKeyThenBrowse(PokemonTradeWork *work);
static void PokemonTrade_InitMultiCellSpriteSystem(PokemonTradeWork *work);
static void PokemonTrade_ExitMultiCellSpriteSystem(PokemonTradeWork *work);
static void PokemonTrade_InitDisplay(PokemonTradeWork *work);
static void PokemonTrade_ExitDisplay(PokemonTradeWork *work);
static void PokemonTrade_LoadSceneResources(PokemonTradeWork *work);
static void PokemonTrade_ClampScrollColumn(PokemonTradeWork *work, BOOL moved);
static void PokemonTrade_VBlank(TCB *tcb, void *data);
static void PokemonTrade_SetupGameData(PokemonTradeWork *work, GameData *gameData, u16 friendIndex);
static void PokemonTrade_FreeMons(PokemonTradeWork *work, BOOL hasParam);
static void PokemonTrade_SetupBoxCounts(PokemonTradeWork *work);
static void PokemonTrade_BuildTradeRecords(PokemonTradeWork *work, int box);
static void PokemonTrade_RestoreBGM(PokemonTradeWork *work);
static PokemonTradeWork *PokemonTrade_CreateWork(GameProc *proc, u32 heapSize);
static BOOL PokemonTrade_Init(GameProc *proc, u32 *state, PokemonTradeParam *param, PokemonTradeWork *work, int type);
static BOOL PokemonTrade_ProcInitWifiClub(GameProc *proc, u32 *state, void *param, void *work);
static BOOL PokemonTrade_ProcInitIrc(GameProc *proc, u32 *state, void *param, void *work);
static BOOL PokemonTrade_StartRequest1(GameProc *proc, u32 *state, void *param, void *work);
static BOOL PokemonTrade_ProcInitGtsNegotiation(GameProc *proc, u32 *state, void *param, void *work);
static void PokemonTrade_SetupMultiCellSpritePokemon(PokemonTradeDemoParam *demo, PokemonTradeWork *work);
static BOOL PokemonTrade_StartRequest4(GameProc *proc, u32 *state, void *param, void *work);
static BOOL PokemonTrade_StartRequest7(GameProc *proc, u32 *state, void *param, void *work);
static BOOL PokemonTrade_StartRequest8(GameProc *proc, u32 *state, void *param, void *work);
static BOOL PokemonTrade_StartRequest6(GameProc *proc, u32 *state, void *param, void *work);
static BOOL PokemonTrade_ProcMain(GameProc *proc, u32 *state, void *param, void *work);
static BOOL PokemonTrade_ProcExit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL PokemonTrade_StepPeerSelectAction(PokemonTradeWork *work);
static void PokemonTrade_StepBrowseGrid(PokemonTradeWork *work);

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

void PokemonTrade_ResetTouchbarBackButton(PokemonTradeWork *work) {
    TouchBar_Reset(work->touchBar, TOUCHBAR_ICON_RETURN);
    TouchBar_SetIconVisible(work->touchBar, TOUCHBAR_ICON_RETURN, TRUE);
    TouchBar_SetIconActive(work->touchBar, TOUCHBAR_ICON_RETURN, TRUE);
}

static BOOL PokemonTrade_IsMailBoxFull(PokemonTradeWork *work) {
    MailData *save = MailBox_GetFromGameData(work->gameData);
    BOOL ret = FALSE;
    if (MailBox_GetFreeSlot(save, 0) == -1) {
        ret = TRUE;
    }
    return ret;
}

void PokemonTrade_ClearNetAutoExit(PokemonTradeWork *work) {
    GflNet_SetAutoExit(FALSE);
    GFL_NetSetDisconnectError(FALSE);
    NetState_WifiDisconnect(FALSE);
    work->param->next = 3;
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

u8 PokemonTrade_GetStoredBoxIndex(PokemonTradeWork *work) {
    return work->partnerBoxCount;
}

BOOL PokemonTrade_IsNetwork(PokemonTradeWork *work) {
    if (work->param == NULL) {
        return FALSE;
    }
    if (work->type >= TRADE_TYPE_IRCDEMO) {
        return FALSE;
    }
    if (GFL_NetIsInitialized()) {
        return TRUE;
    }
    return FALSE;
}

static void PokemonTrade_UpdateBGM(PokemonTradeWork *work) {
    if (work->bgmTimer != 0) {
        work->bgmTimer++;
        if (work->bgmTimer == 2) {
            GFL_SoundBGMFadeOut(6);
        } else if (work->bgmTimer == 8) {
            GFL_SoundBGMSetPaused(TRUE);
            GFL_SoundBGMPush();
            work->bgmCount++;
            GFL_SoundBGMPlay(SEQ_BGM_KOUKAN, 0xffff);
            GFL_SoundBGMFadeIn(1);
            work->bgmTimer = 0;
        }
    }
}

BOOL PokemonTrade_IsNegotiationType(PokemonTradeWork *work) {
    BOOL ret = FALSE;
    switch (work->type) {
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

BOOL PokemonTrade_IsWifiMode(PokemonTradeWork *work) {
    BOOL ret = FALSE;
    if (work->type == TRADE_TYPE_GTS_NEGOTIATION || work->type == 9) {
        ret = TRUE;
    }
    return ret;
}

int PokemonTrade_GetColumnBox(int column, PokemonTradeWork *work) {
    if (column >= 2) {
        return (column - 2) / 6;
    }
    return work->boxCount;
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

static void PokemonTrade_RequestBoxRedraw(PokemonTradeWork *work) {
    work->firstColumn++;
    work->bgScrollPending = 1;
    PokemonTrade_Scroll(work, 0, 0);
}

static void PokemonTrade_UpdateDragState(PokemonTradeWork *work) {
    u32 x, y;
    if (GFL_HIDGetTouchHeldPoint(&x, &y)) {
        if (work->heldIcon == NULL) {
            work->heldMoved = 0;
        }
        if (work->heldIcon != NULL) {
            if (MATH_ABS(work->heldPosition.x - work->heldOffsetX - (int)x) > 2) {
                work->heldMoved = 1;
            }
            if (MATH_ABS(work->heldPosition.y - work->heldOffsetY - (int)y) > 2) {
                work->heldMoved = 1;
            }
            if (MATH_ABS(work->heldPosition.x - (int)x) > 6 && MATH_ABS(work->heldPosition.y - (int)y) > 6) {
                work->heldTap = 0;
            }
        }
        if (y >= 16 && y < 144) {
            work->touchX = x;
            work->touchY = y;
        }
    }
}

static void PokemonTrade_UpdateDragIcon(PokemonTradeWork *work) {
    u32 x, y;
    CellActorPosition pos;
    if (work->heldIcon != NULL && GFL_HIDGetTouchHeldPoint(&x, &y)) {
        CellActor_GetSurfacePosition(work->heldIcon, &work->heldPreviousPosition, 1);
        pos.x = x + work->heldOffsetX;
        pos.y = y + work->heldOffsetY;
        if (pos.y > 150) {
            pos.y = 150;
        }
        CellActor_SetSurfacePosition(work->heldIcon, &pos, 1);
    }
}

static void PokemonTrade_ClearDragIcon(PokemonTradeWork *work) {
    if (work->heldIcon != NULL) {
        work->heldIcon = NULL;
    }
    PokemonTrade2D_DeleteFloatingIconActor(work);
}

static void PokemonTrade_ShowDragIcon(PokemonTradeWork *work) {
    if (work->heldIcon != NULL) {
        CellActor_SetPriority(work->heldIcon, 16);
        CellActor_SetSurfacePosition(work->heldIcon, &work->heldPosition, 1);
        CellActor_SetVisible(work->heldIcon, TRUE);
        work->heldSlot = -1;
        work->heldBox = -1;
        PokemonTrade_ClearDragIcon(work);
        MI_CpuFill8(work->unk4, 0, sizeof(work->unk4));
    }
}

static void PokemonTrade_BeginDrag(PokemonTradeWork *work, CellActor *icon, int column, int row, BoxPkm *pkm) {
    u32 x, y;
    work->heldIcon = icon;
    CellActor_GetSurfacePosition(icon, &work->heldPosition, 1);
    PokemonTrade2D_SetIconObjMode(work, work->heldIcon, 1);
    if (GFL_HIDGetTouchHeldPoint(&x, &y)) {
        work->heldOffsetX = work->heldPosition.x - x;
        work->heldOffsetY = work->heldPosition.y - y;
        PokemonTrade2D_CreateFloatingIconActor(work, column, row, x + work->heldOffsetX, y + work->heldOffsetY, pkm);
        work->heldIcon = work->actors[9];
    }
}

PartyPkm *PokemonTrade_CopyPartyPkm(BoxSaveAccessor *boxes, int box, int slot, PokemonTradeWork *work) {
    PartyPkm *pkm = NULL;
    if (box != -1) {
        if (box > work->boxCount) {
            return NULL;
        }
        if (box != work->boxCount && slot != -1) {
            pkm = boxPkmRegenToPartyPkm(BoxSaveAccessor_GetPkm(boxes, box, slot), work->heapId);
        } else {
            PokemonParty *party = work->party;
            if (slot < PokemonParty_GetPkmCount(party) && slot != -1) {
                u32 size;
                pkm = PokemonParty_NewTempPkm(1, 1, 1, work->heapId);
                size = PokemonParty_GetPkmRawSize();
                MI_CpuCopy8(PokemonParty_GetPkm(party, slot), pkm, size);
            }
        }
    }
    return pkm;
}

BoxPkm *PokemonTrade_GetBoxPkm(BoxSaveAccessor *boxes, int box, int slot, PokemonTradeWork *work) {
    PokemonParty *party;
    if (box != -1) {
        if (box > work->boxCount) {
            return NULL;
        }
        if (box != work->boxCount && slot != -1) {
            return BoxSaveAccessor_GetPkm(boxes, box, slot);
        }
        party = work->party;
        if (slot < PokemonParty_GetPkmCount(party) && slot != -1) {
            return PokemonParty_ToBoxPkm(PokemonParty_GetPkm(party, slot));
        }
    }
    return NULL;
}

TradeBoxEntry *PokemonTrade_GetBoxEntry(int box, int slot, PokemonTradeWork *work) {
    if (box != -1) {
        if (box > work->boxCount) {
            return NULL;
        }
        if (box != work->boxCount && slot != -1) {
            return &work->boxEntries[box * 30 + 6 + slot];
        }
        if (slot >= 0 && slot < 6) {
            return &work->boxEntries[slot];
        }
        return NULL;
    }
    return NULL;
}

static void PokemonTrade_StepNone(PokemonTradeWork *work) {
}

void PokemonTrade_SetState(PokemonTradeWork *work, PokemonTradeState state) {
    work->state = state;
}

// Where TRADE_NET_COMMAND_MON's Pokémon arrives, and the same for TRADE_NET_COMMAND_OFFER's
static void *PokemonTrade_GetMonRecvBuffer(int netId, void *data, int size) {
    PokemonTradeWork *work = data;
    if (netId >= 0 && netId < 2) {
        return work->recvPkm[netId];
    }
    return NULL;
}

static void *PokemonTrade_GetOfferRecvBuffer(int netId, void *data, int size) {
    PokemonTradeWork *work = data;
    if (netId >= 0 && netId < 2) {
        return work->recvPkm[netId];
    }
    return NULL;
}

static void *PokemonTrade_GetNetIdOffset(int netId, void *data, int size) {
    PokemonTradeWork *work = data;
    if (netId == PokemonTrade_GetMyNetId()) {
        return &work->boxColors[0];
    }
    return &work->boxColors[1];
}

static void PokemonTrade_RecvPlayerMonA(int netId, int size, const void *data, void *arg, NetHandle *handle) {
    PokemonTradeWork *work = arg;
    if (handle == NetHandle_GetOwn()) {
        work->statusLabels[netId != PokemonTrade_GetMyNetId() ? 1 : 0] = *(const u8 *)data;
    }
}

u32 PokemonTrade_GetSideValue(PokemonTradeWork *work, int side) {
    if (!PokemonTrade_IsNetwork(work)) {
        return work->inParty[side];
    }
    if (PokemonTrade_GetMyNetId() == 0) {
        return work->inParty[side];
    }
    return work->inParty[1 - side];
}

void PokemonTrade_SetSideValue(PokemonTradeWork *work, int side, u32 value) {
    if (!PokemonTrade_IsNetwork(work)) {
        work->inParty[side] = value;
        return;
    }
    if (PokemonTrade_GetMyNetId() == 0) {
        work->inParty[side] = value;
        return;
    }
    work->inParty[1 - side] = value;
}

PartyPkm *PokemonTrade_GetPkm(PokemonTradeWork *work, int side) {
    if (!PokemonTrade_IsNetwork(work)) {
        return work->pkm[side];
    }
    if (PokemonTrade_GetMyNetId() == 0) {
        return work->pkm[side];
    }
    return work->pkm[1 - side];
}

static void PokemonTrade_RecvMonCopy(int netId, int size, const void *data, void *arg, NetHandle *handle) {
    PokemonTradeWork *work = arg;
    if (handle == NetHandle_GetOwn()) {
        u32 pkmSize = PokemonParty_GetPkmRawSize();
        MI_CpuCopy8(work->recvPkm[netId], work->pkm[netId], pkmSize);
        if (netId != PokemonTrade_GetMyNetId()) {
            work->pendingSideMon = netId + 1;
            work->monAckPending = 1;
        }
    }
}

static void PokemonTrade_RecvMonChunkCommon(int netId, int size, const void *data, PokemonTradeWork *work,
                                            NetHandle *handle, int index) {
    if (handle == NetHandle_GetOwn() && netId != PokemonTrade_GetMyNetId()) {
        if (PokemonParty_GetParam(work->recvPkm[netId], PKM_PARAM_SPECIES_VALID, NULL)) {
            PokemonTradeNegotiation_StoreRemoteOffer(work, index, work->recvPkm[netId]);
            PokemonTrade2D_CreateOfferIconActor(work, 1, index, work->recvPkm[netId], 1, 0);
            PokemonTradeNegotiation_ShowOfferSlotMon(work, 1, work->recvPkm[netId]);
        }
        work->monAckPending = 1;
    }
}

static void PokemonTrade_RecvMonChunk0(int netId, int size, const void *data, void *arg, NetHandle *handle) {
    PokemonTrade_RecvMonChunkCommon(netId, size, data, arg, handle, 0);
}

static void PokemonTrade_RecvMonChunk1(int netId, int size, const void *data, void *arg, NetHandle *handle) {
    PokemonTrade_RecvMonChunkCommon(netId, size, data, arg, handle, 1);
}

static void PokemonTrade_RecvMonChunk2(int netId, int size, const void *data, void *arg, NetHandle *handle) {
    PokemonTrade_RecvMonChunkCommon(netId, size, data, arg, handle, 2);
}

static void PokemonTrade_RecvOfferMonCommon(u32 value, int index, int netId, PokemonTradeWork *work,
                                            NetHandle *handle) {
    if (handle == NetHandle_GetOwn()) {
        if (netId == PokemonTrade_GetMyNetId()) {
            work->negotiationInParty[0][index] = value;
        } else {
            work->negotiationInParty[1][index] = value;
        }
    }
}

static void PokemonTrade_RecvOfferMon0(int netId, int size, const void *data, void *arg, NetHandle *handle) {
    PokemonTrade_RecvOfferMonCommon(*(const u8 *)data, 0, netId, arg, handle);
}

static void PokemonTrade_RecvOfferMon1(int netId, int size, const void *data, void *arg, NetHandle *handle) {
    PokemonTrade_RecvOfferMonCommon(*(const u8 *)data, 1, netId, arg, handle);
}

static void PokemonTrade_RecvOfferMon2(int netId, int size, const void *data, void *arg, NetHandle *handle) {
    PokemonTrade_RecvOfferMonCommon(*(const u8 *)data, 2, netId, arg, handle);
}

static void PokemonTrade_RecvPlayerFlag(int netId, int size, const void *data, void *arg, NetHandle *handle) {
    PokemonTradeWork *work = arg;
    if (handle == NetHandle_GetOwn()) {
        work->inParty[netId] = *(const u8 *)data;
    }
}

static void PokemonTrade_RecvPeerSelection(int netId, int size, const void *data, void *arg, NetHandle *handle) {
    PokemonTradeWork *work = arg;
    if (handle == NetHandle_GetOwn() && netId != PokemonTrade_GetMyNetId()) {
        work->awaitingMonAck = 0;
    }
}

static void PokemonTrade_RecvBoxColors(int netId, int size, const void *data, void *arg, NetHandle *handle) {
    // The colours arrive in the buffer: the command only syncs the machines
    if (handle != NetHandle_GetOwn()) {
        return;
    }
    if (netId == PokemonTrade_GetMyNetId()) {
        return;
    }
}

static void PokemonTrade_RecvPeerFlags(int netId, int size, const void *data, void *arg, NetHandle *handle) {
    PokemonTradeWork *work = arg;
    if (handle == NetHandle_GetOwn() && netId != PokemonTrade_GetMyNetId()) {
        const u8 *bytes = data;
        work->partnerBoxCount = bytes[0];
        work->partnerMailBoxFull = bytes[1];
        work->partnerScrollX = work->partnerBoxCount * 160 + 16;
    }
}

static void PokemonTrade_RecvPeerState(int netId, int size, const void *data, void *arg, NetHandle *handle) {
    PokemonTradeWork *work = arg;
    if (handle == NetHandle_GetOwn() && netId != PokemonTrade_GetMyNetId()) {
        work->partnerCheckResult = *(const u8 *)data;
    }
}

static void PokemonTrade_RecvTradeSummary(int netId, int size, const void *data, void *arg, NetHandle *handle) {
    PokemonTradeWork *work = arg;
    UnityTowerVisitor profile;
    if (handle == NetHandle_GetOwn() && netId != PokemonTrade_GetMyNetId()) {
        UnityTowerSurveySave *survey = getUnityTower_SurveySaveBlkAddrress(GameData_GetSaveControl(work->gameData));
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

static void PokemonTrade_RecvStateByte(int netId, int size, const void *data, void *arg, NetHandle *handle) {
    PokemonTradeWork *work = arg;
    if (handle == NetHandle_GetOwn()) {
        work->command[netId] = *(const u8 *)data;
    }
}

static void PokemonTrade_RecvPeerByte(int netId, int size, const void *data, void *arg, NetHandle *handle) {
    PokemonTradeWork *work = arg;
    if (handle == NetHandle_GetOwn() && netId != PokemonTrade_GetMyNetId()) {
        work->partnerReady = *(const u8 *)data;
    }
}

static void PokemonTrade_RecvPeerWord(int netId, int size, const void *data, void *arg, NetHandle *handle) {
    PokemonTradeWork *work = arg;
    if (handle == NetHandle_GetOwn() && netId != PokemonTrade_GetMyNetId()) {
        PokemonTradeNegotiation_RemoveOffer(work, 1, *(const u32 *)data);
        PokemonTrade2D_DeleteOfferIconActor(work, 1, *(const u32 *)data);
    }
}

static void PokemonTrade_RecvPeerWordB(int netId, int size, const void *data, void *arg, NetHandle *handle) {
    PokemonTradeWork *work = arg;
    if (handle == NetHandle_GetOwn() && netId != PokemonTrade_GetMyNetId()) {
        PokemonTrade_ClearSideMon(work, 1);
    }
}

static void PokemonTrade_RecvPeerHalf(int netId, int size, const void *data, void *arg, NetHandle *handle) {
    PokemonTradeWork *work = arg;
    if (handle == NetHandle_GetOwn() && netId != NetSystem_GetNetId()) {
        work->partnerScrollX = *(const s16 *)data;
    }
}

static void PokemonTrade_RecvPeerByteB(int netId, int size, const void *data, void *arg, NetHandle *handle) {
    PokemonTradeWork *work = arg;
    if (handle == NetHandle_GetOwn() && netId != NetSystem_GetNetId()) {
        PokemonTradeNegotiation_FlashMarker(work, *(const u8 *)data, 1);
    }
}

// No machine sends command 4
static void PokemonTrade_RecvUnusedCommand4(int netId, int size, const void *data, void *arg, NetHandle *handle) {
    if (handle != NetHandle_GetOwn()) {
        return;
    }
}

static void PokemonTrade_RecvCursor(int netId, int size, const void *data, void *arg, NetHandle *handle) {
    PokemonTradeWork *work = arg;
    if (handle == NetHandle_GetOwn() && netId != NetSystem_GetNetId()) {
        work->partnerCursor = *(const u8 *)data;
    }
}

// No machine sends command 5
static void PokemonTrade_RecvUnusedCommand5(int netId, int size, const void *data, void *arg, NetHandle *handle) {
    if (handle != NetHandle_GetOwn()) {
        return;
    }
}

// No machine sends command 2
static void PokemonTrade_RecvUnusedCommand2(int netId, int size, const void *data, void *arg, NetHandle *handle) {
    if (handle != NetHandle_GetOwn()) {
        return;
    }
}

static void PokemonTrade_WaitFadeOutToEnd(PokemonTradeWork *work) {
    if (GFL_WipeIsFinished()) {
        PokemonTrade_SetState(work, NULL);
    }
}

void PokemonTrade_FadeOutToEnd(PokemonTradeWork *work) {
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, work->heapId);
    PokemonTrade_SetState(work, PokemonTrade_WaitFadeOutToEnd);
}

void PokemonTrade_SetSideMon(PokemonTradeWork *work, int side, PartyPkm *pkm) {
    if (pkm != NULL) {
        PokemonTrade3D_DeleteMultiCellSpriteSlot(work, side);
        PokemonTrade3D_AddPokemonMultiCellSpriteFlipped(work, side, 1 - side, pkm, 1,
                                                        PokemonTrade_IsNegotiationType(work));
        PokemonTradeSave_DrawOfferCardWindow(work, side, pkm);
    }
}

static void PokemonTrade_ClearSideMon(PokemonTradeWork *work, int side) {
    int i;
    if (!PokemonTrade_IsNegotiationType(work)) {
        PokemonTrade3D_DeleteMultiCellSpriteSlot(work, side);
        PokemonTradeSave_DeleteOfferCardWindow(work, side);
    } else {
        for (i = 0; i < 3; i++) {
            PokemonTrade2D_DeleteOfferIconActor(work, side, i);
        }
    }
}

BOOL PokemonTrade_IsSelfMonReady(PokemonTradeWork *work) {
    u32 value;
    PartyPkm *pkm;
    if (!PokemonTrade_IsNegotiationType(work)) {
        pkm = PokemonTrade_GetPkm(work, 0);
        value = PokemonTrade_GetSideValue(work, 0);
    } else {
        pkm = PokemonTrade_GetPkm(work, 1);
        value = PokemonTrade_GetSideValue(work, 1);
    }
    if (PokemonParty_GetParam(pkm, PKM_PARAM_HP, NULL) == 0) {
        return FALSE;
    }
    if (PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL)) {
        return FALSE;
    }
    if (countActivePkms(work->party) == 1 && value != 0) {
        return TRUE;
    }
    return FALSE;
}

static BOOL PokemonTrade_IsSelectedOfferSlot(PokemonTradeWork *work, int box, int slot) {
    BoxPkm *pkm = PokemonTrade_GetBoxPkm(work->boxes, box, slot, work);
    BOOL ret;
    if (work->type != TRADE_TYPE_IRC) {
        return FALSE;
    }
    if (box != work->boxCount) {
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

BOOL PokemonTrade_IsCurrentSideMonInvalid(PokemonTradeWork *work) {
    int side = 0;
    if (PokemonTrade_IsNegotiationType(work)) {
        side = 1;
    }
    return PokemonTrade_IsBadPkm(PokemonTrade_GetPkm(work, side));
}

BOOL PokemonTrade_IsOtherSideMonInvalid(PokemonTradeWork *work) {
    int side = 1;
    if (PokemonTrade_IsNegotiationType(work)) {
        side = 0;
    }
    return PokemonTrade_IsBadPkm(PokemonTrade_GetPkm(work, side));
}

BOOL PokemonTrade_IsMonTradeable(PokemonTradeWork *work) {
    PartyPkm *pkm;
    u32 value;
    if (!PokemonTrade_IsNegotiationType(work)) {
        pkm = PokemonTrade_GetPkm(work, 0);
        value = PokemonTrade_GetSideValue(work, 1);
    } else {
        pkm = PokemonTrade_GetPkm(work, 1);
        value = PokemonTrade_GetSideValue(work, 0);
    }
    if (PML_ItemIsMail(PokemonParty_GetParam(pkm, PKM_PARAM_ITEM, NULL)) && work->partnerMailBoxFull != 0 &&
        value == 0) {
        return TRUE;
    }
    return FALSE;
}

static void PokemonTrade_BuildPartyPacket(PokemonTradeWork *work) {
    BOOL sent;
    BOOL network = PokemonTrade_IsNetwork(work);
    if (!PokemonTradeSave_IsMessagePrintDone(work)) {
        return;
    }
    if (network) {
        if (PokemonTrade_IsSelfMonReady(work)) {
            sent = PokemonTrade_SendSelect(TRADE_SELECT_LAST_PKM);
        } else if (PokemonTrade_IsCurrentSideMonInvalid(work)) {
            sent = PokemonTrade_SendSelect(TRADE_SELECT_BAD_PKM);
        } else if (PokemonTrade_IsOtherSideMonInvalid(work)) {
            sent = PokemonTrade_SendSelect(TRADE_SELECT_PARTNER_BAD_PKM);
        } else if (PokemonTrade_IsMonTradeable(work)) {
            sent = PokemonTrade_SendSelect(TRADE_SELECT_MAIL_FULL);
        } else {
            sent = PokemonTrade_SendSelect(TRADE_SELECT_TRADE);
        }
        if (sent) {
            NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x1b, 8);
            PokemonTrade_SetState(work, PokemonTrade_StepResolveCursorResult);
        }
    } else {
        work->command[0] = TRADE_SELECT_TRADE;
        work->command[1] = TRADE_SELECT_TRADE;
        PokemonTrade_SetState(work, PokemonTrade_StepResolveCursorResult);
    }
}

static void PokemonTrade_ShowIntroMessage(PokemonTradeWork *work) {
    GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_CommunicatingPleaseStandBy,
                                    work->stringBuffer);
    PokemonTradeSave_OpenMessageWindowTop(work);
    PokemonTradeSave_ShowTimeIcon(work);
    PokemonTrade_SetState(work, PokemonTrade_BuildPartyPacket);
}

static void PokemonTrade_PlaceCursorIcon(PokemonTradeWork *work, int side, BOOL showSummary) {
    if (side == 0) {
        CellActorPosition pos = { 96, 16 };
        CellActor_SetSurfacePosition(work->actors[4], &pos, 1);
    } else {
        CellActorPosition pos = { 160, 16 };
        CellActor_SetSurfacePosition(work->actors[4], &pos, 1);
    }
    if (GCTX_HIDIsUsingTouch()) {
        PokemonTrade2D_PlaceTouchbarActors(work, side, 0);
        CellActor_SetVisible(work->actors[4], FALSE);
    } else {
        PokemonTrade2D_PlaceTouchbarActors(work, side, 1);
        CellActor_SetVisible(work->actors[4], TRUE);
    }
    if (showSummary) {
        PartyPkm *pkm = PokemonTrade_GetPkm(work, work->cursor);
        PokemonTradeSave_ShowSummaryMon(work, pkm, work->cursor, 1);
    }
}

static void PokemonTrade_StepReturnFromSummary(PokemonTradeWork *work) {
    if (GFL_WipeIsFinished()) {
        GFL_BGSystemSetBGEnabled(3, FALSE);
        PokemonTradeSave_CloseSummaryPage(work, 1);
        GFL_BGSystemSetBGEnabled(4, FALSE);
        PokemonTrade2D_LoadBackgroundGfx(work);
        PokemonTrade3D_AddUnitAndInit(work, 0);
        GFL_BGSystemQueueScriptLoad(3);
        G2_BlendNone();
        PokemonTrade_SetSideMon(work, 0, PokemonTrade_GetPkm(work, 0));
        PokemonTrade_SetSideMon(work, 1, PokemonTrade_GetPkm(work, 1));
        PokemonTrade_RequestBoxRedraw(work);
        GFL_WipeSet(WIPE_MODE_MAIN, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, work->heapId);
        PokemonTrade_SetState(work, PokemonTrade_StepShowTradeSummary);
    }
}

static void PokemonTrade_StepMain(PokemonTradeWork *work) {
    BOOL done = FALSE;
    if (work->windowSetupPending != 0 || !GFL_WipeIsFinished()) {
        return;
    }
    if (GCTX_HIDIsUsingTouch()) {
        if (PokemonTrade_GetPressedKeys()) {
            GCTX_HIDSetUsingTouch(FALSE);
            PokemonTrade_PlaceCursorIcon(work, work->cursor, FALSE);
            return;
        }
    }
    GFL_BGSystemSetBGEnabled(3, TRUE);
    switch (GFL_HIDGetTouchPressedRect(sSideButtonRects)) {
    case 0:
        if (work->cursor != 0 || !GCTX_HIDIsUsingTouch()) {
            work->cursor = 0;
            GCTX_HIDSetUsingTouch(TRUE);
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            PokemonTrade_PlaceCursorIcon(work, work->cursor, TRUE);
        }
        break;
    case 1:
        if (work->cursor != 1 || !GCTX_HIDIsUsingTouch()) {
            work->cursor = 1;
            GCTX_HIDSetUsingTouch(TRUE);
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            PokemonTrade_PlaceCursorIcon(work, work->cursor, TRUE);
        }
        break;
    case 2:
        done = TRUE;
        break;
    }
    if (PokemonTrade_GetPressedKeys() == PAD_KEY_LEFT || PokemonTrade_GetPressedKeys() == PAD_KEY_RIGHT) {
        work->cursor = 1 - work->cursor;
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        GCTX_HIDSetUsingTouch(FALSE);
        PokemonTrade_PlaceCursorIcon(work, work->cursor, TRUE);
    }
    TouchBar_Main(work->touchBar);
    if (TouchBar_GetDecided(work->touchBar) == TOUCHBAR_ICON_RETURN) {
        done = TRUE;
    }
    if (done) {
        GFL_WipeSet(WIPE_MODE_MAIN, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, work->heapId);
        PokemonTrade_SetState(work, PokemonTrade_StepReturnFromSummary);
    }
}

static void PokemonTrade_StepAfterSummaryWipe(PokemonTradeWork *work) {
    if (GFL_WipeIsFinished()) {
        work->cursor = 0;
        PokemonTradeSave_OpenSummaryScreen(work, PokemonTrade_GetPkm(work, 0));
        PokemonTrade_RequestBoxRedraw(work);
        GFL_WipeSet(WIPE_MODE_MAIN, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, work->heapId);
        PokemonTrade_SetState(work, PokemonTrade_StepMain);
    }
}

static void PokemonTrade_StepMainMenuChoice(PokemonTradeWork *work) {
    if (AppTaskMenu_IsFlashFinished(work->menu)) {
        u8 choice = AppTaskMenu_GetCursorPosition(work->menu);
        PokemonTradeSave_CloseTaskMenu(work);
        PokemonTradeSave_CloseMessageWindowClear(work);
        work->menu = NULL;
        switch (choice) {
        case 0:
            PokemonTrade_SetState(work, PokemonTrade_ShowIntroMessage);
            break;
        case 1:
            GFL_WipeSet(WIPE_MODE_MAIN, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, work->heapId);
            PokemonTrade_SetState(work, PokemonTrade_StepAfterSummaryWipe);
            break;
        case 2:
            PokemonTrade_SetState(work, PokemonTrade_StepSendNewRound);
            break;
        }
    }
}

static void PokemonTrade_StepShowTradeSummary(PokemonTradeWork *work) {
    int i;
    GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_TradeReturn, work->stringBufferTemplate);
    for (i = 0; i < 2; i++) {
        loadPokemonNicknameToStringBuffer(work->wordSet, i, PokemonTrade_GetPkm(work, i));
    }
    GFL_WordSetFormatStringBuffer(work->wordSet, work->stringBuffer, work->stringBufferTemplate);
    PokemonTradeSave_OpenMessageWindowTop(work);
    PokemonTrade_SetState(work, PokemonTrade_StepOpenMainMenu);
}

static void PokemonTrade_StepOpenMainMenu(PokemonTradeWork *work) {
    if (PokemonTradeSave_IsMessagePrintDone(work)) {
        u32 items[] = { PokemonTrade_Text_Trade, PokemonTrade_Text_Summary, PokemonTrade_Text_Cancel };
        PokemonTradeSave_OpenTaskMenu(work, items, NELEMS(items));
        GFL_BGSystemSetEnabledBGsA(0x1f);
        TouchBar_SetIconVisible(work->touchBar, TOUCHBAR_ICON_RETURN, FALSE);
        PokemonTrade_SetState(work, PokemonTrade_StepMainMenuChoice);
    }
}

static void PokemonTrade_StepWaitSync20(PokemonTradeWork *work) {
    if (PokemonTrade_IsNetwork(work)) {
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0x14, 8)) {
            PokemonTradeSave_CloseMessageWindowClear(work);
            PokemonTrade_SetState(work, PokemonTrade_FadeOutToEnd);
        }
    } else {
        PokemonTradeSave_CloseMessageWindowClear(work);
        PokemonTrade_SetState(work, PokemonTrade_FadeOutToEnd);
    }
}

static void PokemonTrade_StepStartSync20(PokemonTradeWork *work) {
    if (PokemonTradeSave_IsMessagePrintDone(work) && work->timer > 30) {
        if (PokemonTrade_IsNetwork(work)) {
            NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x14, 8);
        }
        PokemonTrade_SetState(work, PokemonTrade_StepWaitSync20);
    }
}

static void PokemonTrade_StepIntro(PokemonTradeWork *work) {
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
    PokemonTradeNegotiation_CloseCancelMenu(work, 1, 1);
    if (work->command[myId] == TRADE_SELECT_OFFER && work->command[otherId] == TRADE_SELECT_OFFER) {
        PokemonTrade_SetState(work, PokemonTrade_StepShowTradeSummary);
        return;
    }
    if (work->command[myId] == TRADE_SELECT_END && work->command[otherId] == TRADE_SELECT_END) {
        work->param->next = 3;
        GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_TradeHasEnded, work->stringBuffer);
        PokemonTradeSave_OpenMessageWindowTop(work);
        PokemonTradeSave_ShowTimeIcon(work);
        work->timer = 0;
        PokemonTrade_SetState(work, PokemonTrade_StepStartSync20);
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
    PokemonTrade_SetState(work, PokemonTrade_StepShowWaitMessageA);
}

static void PokemonTrade_StepSendIntroReady(PokemonTradeWork *work) {
    BOOL network = PokemonTrade_IsNetwork(work);
    if (PokemonTradeSave_IsMessagePrintDone(work)) {
        if (!network) {
            work->command[0] = TRADE_SELECT_OFFER;
            work->command[1] = TRADE_SELECT_OFFER;
            PokemonTrade_SetState(work, PokemonTrade_StepIntro);
        } else if (PokemonTrade_SendSelect(TRADE_SELECT_OFFER)) {
            NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x1a, 8);
            PokemonTrade_SetState(work, PokemonTrade_StepIntro);
        }
    }
}

static void PokemonTrade_StepMenuChoice(PokemonTradeWork *work) {
    if (AppTaskMenu_IsFlashFinished(work->menu)) {
        u8 choice = AppTaskMenu_GetCursorPosition(work->menu);
        PokemonTradeSave_CloseTaskMenu(work);
        work->menu = NULL;
        if (choice == 0) {
            GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_CommunicatingPleaseStandBy,
                                            work->stringBuffer);
            PokemonTradeSave_OpenMessageWindowTop(work);
            PokemonTradeSave_ShowTimeIcon(work);
            PokemonTrade_SetState(work, PokemonTrade_StepSendIntroReady);
        } else {
            PokemonTrade_SetState(work, PokemonTrade_StepResetGrid);
        }
    }
}

static void PokemonTrade_StepOpenMenu(PokemonTradeWork *work) {
    if (PokemonTrade_SendSideMon(work)) {
        u32 items[] = { PokemonTrade_Text_Offer, PokemonTrade_Text_Cancel };
        PokemonTradeSave_OpenTaskMenu(work, items, NELEMS(items));
        G2x_SetBlendBrightness_(REG_DB_BLDCNT_ADDR, 0x1b, -8);
        PokemonTrade_SetState(work, PokemonTrade_StepMenuChoice);
    }
}

static void PokemonTrade_StepSendPartyBoxSelected(PokemonTradeWork *work) {
    u32 inParty = FALSE;
    if (work->selectBox == work->boxCount) {
        inParty = TRUE;
    }
    if (GFL_NetSendCommand(NetHandle_GetOwn(), TRADE_NET_COMMAND_IN_PARTY, 1, &inParty)) {
        PokemonTrade_SetState(work, PokemonTrade_StepOpenMenu);
    }
}

static void PokemonTrade_HideTouchbarButtons(PokemonTradeWork *work) {
    TouchBar_SetIconVisible(work->touchBar, TOUCHBAR_ICON_CUSTOM, FALSE);
    TouchBar_SetIconVisible(work->touchBar, TOUCHBAR_ICON_CUSTOM + 1, FALSE);
    TouchBar_SetIconVisible(work->touchBar, TOUCHBAR_ICON_CUSTOM + 2, FALSE);
    TouchBar_SetIconVisible(work->touchBar, TOUCHBAR_ICON_RETURN, FALSE);
    CellActor_SetVisible(work->actors[2], FALSE);
    PokemonTrade_ClearDragIcon(work);
    PokemonTrade_SetState(work, PokemonTrade_StepSendPartyBoxSelected);
}

static void PokemonTrade_SetDragTarget(PokemonTradeWork *work, u32 column, u32 row) {
    work->cursorColumn = column;
    work->cursorRow = row;
    PokemonTrade_RequestBoxRedraw(work);
}

static BOOL PokemonTrade_PollGridTouch(PokemonTradeWork *work, int *box, int *slot, int *column, int *row) {
    u32 x, y;
    int unused;
    if (GFL_HIDGetTouchPressedPoint(&x, &y) == TRUE) {
        if (PokemonTrade2D_HitTestBoxIcons(work, x + 12, y + 12, box, slot, column, row, &unused)) {
            BoxPkm *pkm = PokemonTrade_GetBoxPkm(work->boxes, *box, *slot, work);
            if (pkm != NULL && PML_PkmGetParam(pkm, PKM_PARAM_SPECIES_VALID, NULL)) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

// Picks up the icon touched in the strip, or says why it can't be; a GRID_TOUCH_*
static int PokemonTrade_PollGridIconTouch(PokemonTradeWork *work, BOOL setTarget) {
    u32 x, y;
    int column, row, index;
    CellActor *icon;
    int ret = GRID_TOUCH_NONE;
    if (GFL_HIDGetTouchPressedPoint(&x, &y) == TRUE) {
        icon = PokemonTrade2D_HitTestBoxIcons(work, x + 12, y + 12, &work->heldBox, &work->heldSlot, &column, &row,
                                              &index);
        if (icon != NULL) {
            BoxPkm *pkm = PokemonTrade_GetBoxPkm(work->boxes, work->heldBox, work->heldSlot, work);
            if (PokemonTrade_IsTradeTargetValid(work, work->heldBox, work->heldSlot)) {
                GFL_SoundSEPlay(SEQ_SE_MSCL_05);
                if (!PokemonTrade_IsNegotiationType(work)) {
                    PokemonTrade_SetState(work, PokemonTrade_StepClearPeerSelection);
                    return GRID_TOUCH_DESELECT;
                }
                work->targetBox = work->heldBox;
                work->targetSlot = work->heldSlot;
                PokemonTrade_SetState(work, PokemonTradeNegotiation_StepSendOfferRemoval);
                return GRID_TOUCH_DESELECT;
            }
            PokemonTrade_ShowDragIcon(work);
            if (pkm != NULL && PML_PkmGetParam(pkm, PKM_PARAM_SPECIES_VALID, NULL)) {
                if (PokemonTrade_CanTradeMon(work, pkm)) {
                    GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_CannotChoosePokemon,
                                                    work->stringBuffer);
                    PokemonTradeSave_OpenMessageWindowAtPosition(work, 1, 0);
                    PokemonTrade_SetState(work, PokemonTrade_StepWaitKeyAfterMessage);
                    return GRID_TOUCH_MESSAGE;
                }
                PokemonTrade_BeginDrag(work, icon, index, row, pkm);
                PokemonTrade_SetDragTarget(work, column, row);
                if (setTarget) {
                    work->targetBox = work->heldBox;
                    work->targetSlot = work->heldSlot;
                }
                PokemonTrade_RequestBoxRedraw(work);
                ret = GRID_TOUCH_DRAG;
            }
        }
    }
    return ret;
}

static void PokemonTrade_StepWaitKeyAfterMessage(PokemonTradeWork *work) {
    if (PokemonTradeSave_IsMessagePrintDone(work) && (PokemonTrade_GetPressedKeys() || PokemonTrade_GetTouched())) {
        work->heldBox = -1;
        work->heldSlot = -1;
        PokemonTradeSave_CloseMessageWindowClear(work);
        PokemonTrade_SetState(work, PokemonTrade_StepBrowseGrid);
        work->firstColumn = -1;
        PokemonTrade2D_UpdateVisibleColumns(work->boxes, work, 1);
    }
}

// Shows why the Pokémon can't be offered, until a key or the screen is pressed
static void PokemonTrade_ShowRefusalMessage(PokemonTradeWork *work, u32 msg, BOOL instant) {
    GFL_MessageDataLoadStringBuffer(work->messageData, msg, work->stringBuffer);
    PokemonTradeSave_OpenMessageWindowAtPosition(work, instant, 0);
    work->firstColumn = -1;
    PokemonTrade2D_UpdateVisibleColumns(work->boxes, work, 0);
    PokemonTrade_SetState(work, PokemonTrade_StepWaitKeyAfterMessage);
}

static void PokemonTrade_StepShowHMMoveMessage(PokemonTradeWork *work) {
    PokemonTrade_ShowRefusalMessage(work, PokemonTrade_Text_HasLearnedHmMove, FALSE);
}

static void PokemonTrade_StepShowCannotTradeMessage(PokemonTradeWork *work) {
    PokemonTrade_ShowRefusalMessage(work, PokemonTrade_Text_PokemonCannotTraded, TRUE);
}

static void PokemonTrade_StepShowCannotChooseMessage(PokemonTradeWork *work) {
    PokemonTrade_ShowRefusalMessage(work, PokemonTrade_Text_CannotChoosePokemon, TRUE);
}

static void PokemonTrade_ShowPeerSummary(PokemonTradeWork *work) {
    PartyPkm *pkm = PokemonTrade_CopyPartyPkm(work->boxes, work->targetBox, work->targetSlot, work);
    PokemonTradeSave_CloseSummaryWindow(work, 0);
    PokemonTradeSave_DrawSummaryPage(work, work->cursor, pkm);
    if (GCTX_HIDIsUsingTouch()) {
        PokemonTrade_RequestBoxRedraw(work);
    }
    GFL_HeapFree(pkm);
    PokemonTrade_SetState(work, PokemonTrade_StepPeerSummaryMenu);
}

static void PokemonTrade_StepAddOffer(PokemonTradeWork *work) {
    if (PokemonTradeNegotiation_AddSelectedAsOffer(work, work->selectSlot, work->selectBox)) {
        PokemonTrade_SetState(work, PokemonTrade_StepRebuildBrowseScene);
    }
}

static void PokemonTrade_StepSendNegotiationInParty(PokemonTradeWork *work) {
    int index;
    u32 inParty = FALSE;
    if (work->selectBox == work->boxCount) {
        inParty = TRUE;
    }
    index = PokemonTradeNegotiation_FindFreeOfferIndex(work, 0, work->selectSlot, work->selectBox);
    if (index != -1) {
        if (GFL_NetSendCommand(NetHandle_GetOwn(), (u16)(TRADE_NET_COMMAND_NEGOTIATION_IN_PARTY + index), 1,
                               &inParty)) {
            PokemonTrade_SetState(work, PokemonTrade_StepAddOffer);
        }
    } else {
        PokemonTrade_SetState(work, PokemonTrade_StepAddOffer);
    }
}

static void PokemonTrade_StepAddOfferAndConfirm(PokemonTradeWork *work) {
    if (PokemonTradeNegotiation_AddSelectedAsOffer(work, work->selectSlot, work->selectBox)) {
        PokemonTrade_SetState(work, PokemonTradeNegotiation_StepShowCancelMessage);
    }
}

static void PokemonTrade_StepSendNegotiationInPartyAndConfirm(PokemonTradeWork *work) {
    int index;
    u32 inParty = FALSE;
    if (work->selectBox == work->boxCount) {
        inParty = TRUE;
    }
    index = PokemonTradeNegotiation_FindFreeOfferIndex(work, 0, work->selectSlot, work->selectBox);
    if (index != -1) {
        if (GFL_NetSendCommand(NetHandle_GetOwn(), (u16)(TRADE_NET_COMMAND_NEGOTIATION_IN_PARTY + index), 1,
                               &inParty)) {
            PokemonTrade_SetState(work, PokemonTrade_StepAddOfferAndConfirm);
        }
    } else {
        PokemonTrade_SetState(work, PokemonTrade_StepAddOfferAndConfirm);
    }
}

static void PokemonTrade_StepWaitTouchReleasePeer(PokemonTradeWork *work) {
    u32 x, y;
    if (!GFL_HIDGetTouchHeldPoint(&x, &y)) {
        PokemonTrade_SetState(work, PokemonTrade_StepBrowseGrid);
    }
}

static void PokemonTrade_StepPeerSummaryMenu(PokemonTradeWork *work) {
    u32 x, y;
    int column, row;
    BOOL selected = FALSE;
    BOOL showCursor = TRUE;
    int choice = -1;
    BOOL decided = FALSE;
    if (!AppTaskMenu_IsDecided(work->menu)) {
        if (PokemonTrade_GetTouched()) {
            PokemonTrade_ShowDragIcon(work);
        }
        TouchBar_Main(work->touchBar);
        if (TouchBar_GetTouched(work->touchBar) == TOUCHBAR_ICON_CUSTOM + 2 && GCTX_HIDIsUsingTouch()) {
            AppTaskMenu_SetCursorActive(work->menu, FALSE);
        }
        if (TouchBar_GetDecided(work->touchBar) == TOUCHBAR_ICON_CUSTOM + 2) {
            selected = TRUE;
            work->cursor = 1 - work->cursor;
        }
        if (GFL_HIDGetTouchPressedPoint(&x, &y) == TRUE) {
            GCTX_HIDSetUsingTouch(TRUE);
            AppTaskMenu_SetCursorActive(work->menu, FALSE);
            if (PokemonTrade_PollGridTouch(work, &work->targetBox, &work->targetSlot, &column, &row)) {
                work->cursorRow = row;
                work->cursorColumn = column;
                work->touchX = x;
                work->touchY = y;
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
                selected = TRUE;
            } else if (y >= 16 && y < 144) {
                decided = TRUE;
            }
        }
        if (selected) {
            PokemonTradeSave_CloseSummaryWindow(work, 1);
            PokemonTrade_SetState(work, PokemonTrade_ShowPeerSummary);
            return;
        }
        PokemonTrade_UpdateDragIcon(work);
        if (!decided && !GFL_HIDIsTouchHeld() && work->touchHeld) {
            if (work->heldIcon != NULL && work->heldMoved) {
                GFL_SoundSEPlay(SEQ_SE_SYS_56);
                choice = 0;
                decided = TRUE;
            } else {
                PokemonTrade_ShowDragIcon(work);
            }
        }
        PokemonTrade_UpdateDragState(work);
        PokemonTrade_UpdateDragIcon(work);
    }
    if (AppTaskMenu_IsFlashFinished(work->menu)) {
        choice = AppTaskMenu_GetCursorPosition(work->menu);
        decided = TRUE;
    }
    if (decided) {
        if (choice == 0) {
            BoxPkm *pkm = PokemonTrade_GetBoxPkm(work->boxes, work->targetBox, work->targetSlot, work);
            if (PokemonTrade_IsTradeTargetValid(work, work->targetBox, work->targetSlot) &&
                PokemonTrade_IsNegotiationType(work)) {
                work->selectSlot = work->targetSlot;
                work->selectBox = work->targetBox;
                PokemonTrade_SetState(work, PokemonTrade_StepSendNegotiationInParty);
            } else if (hasPokemonChangedForm(pkm) == TRUE) {
                PokemonTrade_SetState(work, PokemonTrade_StepShowCannotTradeMessage);
                PokemonTradeNegotiation_SetOfferMarkersState(work, 1);
            } else if (PokemonTrade_IsSelectedOfferSlot(work, work->targetBox, work->targetSlot)) {
                PokemonTradeNegotiation_SetOfferMarkersState(work, 1);
                PokemonTrade_SetState(work, PokemonTrade_StepShowHMMoveMessage);
            } else if (PokemonTrade_CanTradeMon(work, pkm)) {
                PokemonTrade_SetState(work, PokemonTrade_StepShowCannotChooseMessage);
                PokemonTradeNegotiation_SetOfferMarkersState(work, 1);
            } else if (!PokemonTrade_IsNegotiationType(work)) {
                work->selectSlot = work->targetSlot;
                work->selectBox = work->targetBox;
                PokemonTrade_SetState(work, PokemonTrade_HideTouchbarButtons);
                showCursor = FALSE;
                TouchBar_SetIconVisible(work->touchBar, TOUCHBAR_ICON_CUSTOM, FALSE);
                TouchBar_SetIconVisible(work->touchBar, TOUCHBAR_ICON_CUSTOM + 1, FALSE);
                TouchBar_SetIconVisible(work->touchBar, TOUCHBAR_ICON_CUSTOM + 2, FALSE);
            } else if (PokemonTradeNegotiation_CanConfirmOffers(work) && !GCTX_HIDIsUsingTouch()) {
                work->selectSlot = work->targetSlot;
                work->selectBox = work->targetBox;
                PokemonTrade_SetState(work, PokemonTrade_StepSendNegotiationInPartyAndConfirm);
                showCursor = FALSE;
                TouchBar_SetIconVisible(work->touchBar, TOUCHBAR_ICON_CUSTOM, FALSE);
                TouchBar_SetIconVisible(work->touchBar, TOUCHBAR_ICON_CUSTOM + 1, FALSE);
                TouchBar_SetIconVisible(work->touchBar, TOUCHBAR_ICON_CUSTOM + 2, FALSE);
            } else {
                work->selectSlot = work->targetSlot;
                work->selectBox = work->targetBox;
                PokemonTrade_SetState(work, PokemonTrade_StepSendNegotiationInParty);
            }
        } else {
            PokemonTradeNegotiation_SetOfferMarkersState(work, 1);
            PokemonTrade_SetState(work, PokemonTrade_StepWaitTouchReleasePeer);
        }
        work->targetBox = -1;
        work->targetSlot = -1;
        if (showCursor) {
            PokemonTrade_UpdateTouchbarButtons(work);
            CellActor_SetVisible(work->actors[2], TRUE);
        }
        PokemonTrade2D_DeleteMarkingIcon(&work->infoIcons[0]);
        PokemonTrade2D_DeleteMarkingIcon(&work->infoIcons[1]);
        PokemonTrade2D_DeleteMarkingIcon(&work->infoIcons[2]);
        PokemonTradeSave_CloseSummaryWindow(work, 1);
        GFL_BGSystemQueueScriptLoad(6);
        PokemonTrade2D_ClearSummaryBackground(work);
        PokemonTradeSave_CloseTaskMenu(work);
        work->menu = NULL;
    }
    work->touchHeld = GFL_HIDIsTouchHeld();
}

// The two sides' buttons
static const TouchRect sSideButtonRects[] = {
    { 4, 28, 88, 112 },
    { 4, 28, 152, 176 },
    { TOUCH_RECT_END },
};

static void PokemonTrade_StepOpenPeerSummary(PokemonTradeWork *work) {
    PartyPkm *pkm;
    PokemonTradeNegotiation_SetOfferMarkersState(work, 0);
    TouchBar_SetIconVisible(work->touchBar, TOUCHBAR_ICON_RETURN, FALSE);
    TouchBar_SetIconVisible(work->touchBar, TOUCHBAR_ICON_CUSTOM, FALSE);
    TouchBar_SetIconVisible(work->touchBar, TOUCHBAR_ICON_CUSTOM + 2, TRUE);
    {
        u32 items[] = { PokemonTrade_Text_Show, PokemonTrade_Text_Cancel };
        PokemonTradeSave_OpenTaskMenu(work, items, NELEMS(items));
    }
    pkm = PokemonTrade_CopyPartyPkm(work->boxes, work->targetBox, work->targetSlot, work);
    work->cursor = 0;
    PokemonTradeSave_DrawSummaryPage(work, 0, pkm);
    GFL_HeapFree(pkm);
    CellActor_SetVisible(work->actors[2], FALSE);
    PokemonTrade_ShowDragIcon(work);
    PokemonTrade_RequestBoxRedraw(work);
    if (GCTX_HIDIsUsingTouch()) {
        AppTaskMenu_SetCursorActive(work->menu, FALSE);
    } else {
        AppTaskMenu_SetCursorActive(work->menu, TRUE);
    }
    PokemonTrade_SetState(work, PokemonTrade_StepPeerSummaryMenu);
}

static void PokemonTrade_StepSendCursorChoice(PokemonTradeWork *work) {
    u8 side = work->cursor;
    if (!PokemonTrade_IsNetwork(work) || GFL_NetSendCommand(NetHandle_GetOwn(), TRADE_NET_COMMAND_CURSOR, 1, &side)) {
        GXS_SetVisibleWnd(GX_WNDMASK_NONE);
        if (!PokemonTrade_IsNegotiationType(work)) {
            PokemonTrade_SetState(work, PokemonTradeIrcDemo_Start);
        } else {
            PokemonTrade_SetState(work, PokemonTradeDemoMiddle_Start);
        }
    }
}

void PokemonTrade_StepWaitCursorSync(PokemonTradeWork *work) {
    if (!PokemonTrade_IsNetwork(work) || NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 13, 8)) {
        PokemonTrade_SetState(work, PokemonTrade_StepSendCursorChoice);
    }
}

static void PokemonTrade_StepResolveCursorResult(PokemonTradeWork *work) {
    int msg;
    int myId = PokemonTrade_GetMyNetId();
    int otherId = 1 - myId;
    int mine, other;
    if (PokemonTrade_IsNetwork(work) && !NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0x1b, 8)) {
        PokemonTradeNegotiation_CheckCancelTouch(work);
        return;
    }
    PokemonTradeNegotiation_CloseCancelMenu(work, 1, 1);
    if (work->command[myId] == TRADE_SELECT_TRADE && work->command[otherId] == TRADE_SELECT_TRADE) {
        if (PokemonTrade_IsNetwork(work)) {
            NetHandle_SendTimingPair(NetHandle_GetOwn(), 13, 8);
        }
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
    GFL_MessageDataLoadStringBuffer(work->messageData, msg, work->stringBuffer);
    PokemonTradeSave_OpenMessageWindowTop(work);
    work->command[0] = TRADE_SELECT_NONE;
    work->command[1] = TRADE_SELECT_NONE;
    PokemonTrade_SetState(work, PokemonTrade_StepShowWaitMessageA);
}

static void PokemonTrade_StepRebuildTradeScene(PokemonTradeWork *work) {
    if (PokemonTrade_IsNegotiationType(work)) {
        PokemonTrade_StepResetGrid(work);
        PokemonTrade_StepEnterBrowsing(work);
        PokemonTrade_SetState(work, PokemonTrade_StepWaitKeyThenBrowse);
    } else {
        PokemonTrade_StepResetGrid(work);
        PokemonTrade_StepEnterBrowsing(work);
    }
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, work->heapId);
    GFL_BGSystemSetEnabledBGsA(0x1f);
    GFL_BGSystemSetEnabledBGsB(0x1e);
}

static void PokemonTrade_StepRestoreBrowseScene(PokemonTradeWork *work) {
    if (!PokemonTrade_IsNetwork(work) || NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 18, 8)) {
        PokemonTradeSave_CloseMessageWindowClear(work);
        if (PokemonTrade_IsNegotiationType(work)) {
            PokemonTradeNegotiation_ClearOfferSlots(work);
            PokemonTradeNegotiation_ExitMarkers(work);
            if (work->type == TRADE_TYPE_WIFICLUB) {
                DWCWrapper_SetMic(FALSE);
            }
            GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_PleaseChoosePokemonOffer_2,
                                            work->stringBuffer);
            PokemonTradeSave_OpenMessageWindowTop(work);
            PokemonTradeNegotiation_RegisterIconResources(work, 0);
            PokemonTradeNegotiation_DrawPlayerNames(work);
            work->statusLabels[0] = TRADE_STATUS_SELECTING;
            work->statusLabels[1] = TRADE_STATUS_SELECTING;
            PokemonTradeNegotiation_InitOfferMarkers(work);
            PokemonTradeNegotiation_SetOfferMarkersState(work, 1);
            MI_CpuFill8(work->iconSpecies, 0, sizeof(work->iconSpecies));
            MI_CpuFill8(work->iconForms, 0, sizeof(work->iconForms));
            MI_CpuFill8(work->iconSexes, 0, sizeof(work->iconSexes));
            PokemonTrade_ShowDragIcon(work);
            if (work->menu != NULL) {
                AppTaskMenu_Free(work->menu);
                work->menu = NULL;
            }
            PokemonTrade2D_CreateBoxWindows(work);
            PokemonTrade2D_SetupSubBlend(work);
            PokemonTrade_UpdateTouchbarButtons(work);
        }
        PokemonTrade_SetState(work, PokemonTrade_StepRebuildTradeScene);
        PokemonTrade_Scroll(work, 0, 1);
    }
}

static void PokemonTrade_StepWaitThenRestoreScene(PokemonTradeWork *work) {
    if (PokemonTradeSave_IsMessagePrintDone(work) && GFL_WipeIsFinished()) {
        PokemonTradeSave_CloseMessageWindowClear(work);
        PokemonTrade_SetState(work, PokemonTrade_StepRestoreBrowseScene);
    }
}

static void PokemonTrade_StepBeginWipeToRestore(PokemonTradeWork *work) {
    GFL_WipeSet(WIPE_MODE_SUB, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, work->heapId);
    PokemonTrade_SetState(work, PokemonTrade_StepWaitThenRestoreScene);
}

static void PokemonTrade_StepWaitSyncThenWipe(PokemonTradeWork *work) {
    if (!PokemonTrade_IsNetwork(work) || NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 18, 8)) {
        PokemonTrade3D_UploadCubeTextures(work);
        PokemonTrade_SetState(work, PokemonTrade_StepBeginWipeToRestore);
    }
}

static void PokemonTrade_StepSendTradeData(PokemonTradeWork *work) {
    if (PokemonTrade_IsNetwork(work)) {
        if (GFL_NetSendCommandToMachine(NetHandle_GetOwn(), 0xff, TRADE_NET_COMMAND_BOX_COLORS,
                                        sizeof(work->boxColors[0]), &work->boxColors[0], 0, FALSE, TRUE)) {
            NetHandle_SendTimingPair(NetHandle_GetOwn(), 18, 8);
            PokemonTrade_SetState(work, PokemonTrade_StepWaitSyncThenWipe);
        }
    } else {
        PokemonTrade3D_UploadCubeTextures(work);
        PokemonTrade_SetState(work, PokemonTrade_StepWaitSyncThenWipe);
    }
}

static void PokemonTrade_StepBuildTradeRecord(PokemonTradeWork *work) {
    PokemonTrade_BuildTradeRecords(work, work->timer - 1);
    if (work->timer >= 24) {
        PokemonTrade_SetState(work, PokemonTrade_StepSendTradeData);
    }
}

static void PokemonTrade_StepBuildMarkingTable(PokemonTradeWork *work) {
    if (PokemonTrade2D_BuildMarkingTablesFrom(work, work->timer - 1)) {
        work->timer = 0;
        PokemonTrade_SetState(work, PokemonTrade_StepBuildTradeRecord);
    }
}

static void PokemonTrade_StepSendBoxInfo(PokemonTradeWork *work) {
    u8 data[2];
    if (PokemonTrade_IsNetwork(work)) {
        data[0] = work->boxCount;
        data[1] = PokemonTrade_IsMailBoxFull(work);
        if (GFL_NetSendCommand(NetHandle_GetOwn(), TRADE_NET_COMMAND_BOX_INFO, sizeof(data), data)) {
            work->timer = 0;
            PokemonTrade_SetState(work, PokemonTrade_StepBuildMarkingTable);
        }
    } else {
        work->partnerBoxCount = work->boxCount;
        work->partnerScrollX = work->partnerBoxCount * 160 + 16;
        work->timer = 0;
        PokemonTrade_SetState(work, PokemonTrade_StepBuildMarkingTable);
    }
}

static void PokemonTrade_StepLoadBoxIconGfx(PokemonTradeWork *work) {
    PokemonTrade2D_LoadBoxIconGfx(work, work->timer - 1);
    if (work->timer > 25) {
        PokemonTrade2D_UpdateVisibleColumns(work->boxes, work, 0);
        PokemonTrade_SetState(work, PokemonTrade_StepSendBoxInfo);
    }
}

static void PokemonTrade_StepWaitNetSync22(PokemonTradeWork *work) {
    if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 22, 8)) {
        GflNet_SetAutoExit(TRUE);
        GFL_NetSetDisconnectError(TRUE);
        work->timer = 0;
        PokemonTrade_SetState(work, PokemonTrade_StepLoadBoxIconGfx);
    }
}

static void PokemonTrade_StepAfterWipeLoadBox(PokemonTradeWork *work) {
    if (GFL_WipeIsFinished()) {
        if (PokemonTrade_IsNetwork(work)) {
            NetHandle_SendTimingPair(NetHandle_GetOwn(), 22, 8);
            PokemonTrade_SetState(work, PokemonTrade_StepWaitNetSync22);
        } else {
            PokemonTrade_SetState(work, PokemonTrade_StepSendBoxInfo);
        }
    }
}

static void PokemonTrade_StepRestartNetSession(PokemonTradeWork *work) {
    GFL_NetSetIconScreen(TRUE, work->heapId);
    if (work->type == TRADE_TYPE_WIFICLUB) {
        DWCWrapper_SetMic(TRUE);
    }
    GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_CommunicatingPleaseStandBy,
                                    work->stringBuffer);
    PokemonTradeSave_OpenMessageWindowAtPosition(work, TRUE, 0);
    PokemonTradeSave_ShowTimeIcon(work);
    GFL_BGSystemSetEnabledBGsA(0x10);
    GFL_BGSystemSetEnabledBGsB(4);
    killBrightnessEitherEngine(0);
    GFL_WipeSet(WIPE_MODE_SUB, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, work->heapId);
    PokemonTrade_SetState(work, PokemonTrade_StepAfterWipeLoadBox);
}

void PokemonTrade_StepResetForNewRound(PokemonTradeWork *work) {
    int i;
    NetSystem_GetNetId();
    work->selectBox = -1;
    work->selectSlot = -1;
    work->searchInitial = 0;
    work->heldIcon = NULL;
    work->partnerReady = 0;
    PokemonTrade3D_DeleteMultiCellSpriteSlot(work, 0);
    PokemonTrade3D_DeleteMultiCellSpriteSlot(work, 1);
    if (PokemonTrade_IsNegotiationType(work)) {
        PokemonTradeNegotiation_ClearOfferSlots(work);
    }
    MI_CpuFill8(work->pkm[0], 0, PokemonParty_GetPkmRawSize());
    MI_CpuFill8(work->pkm[1], 0, PokemonParty_GetPkmRawSize());
    for (i = 0; i < 10; i++) {
        if (work->actors[i] != NULL) {
            CellActor_SetVisible(work->actors[i], TRUE);
        }
    }
    PokemonTradeSave_CloseMessageWindowClear(work);
    PokemonTrade_SetState(work, PokemonTrade_StepRestartNetSession);
}

static void PokemonTrade_StepWaitMessageThenResolve(PokemonTradeWork *work) {
    if (PokemonTradeSave_IsMessagePrintDone(work)) {
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x1b, 8);
        PokemonTrade_SetState(work, PokemonTrade_StepResolveCursorResult);
    }
}

static void PokemonTrade_StepSendNewRound(PokemonTradeWork *work) {
    u8 command = TRADE_SELECT_CANCEL;
    if (!PokemonTrade_IsNetwork(work)) {
        GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_TradeHasBeenCanceled, work->stringBuffer);
        PokemonTradeSave_OpenMessageWindowTop(work);
        PokemonTrade_SetState(work, PokemonTrade_StepShowWaitMessageA);
        return;
    }
    if (GFL_NetSendCommand(NetHandle_GetOwn(), TRADE_NET_COMMAND_SELECT, 1, &command)) {
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x1b, 8);
        GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_CommunicatingPleaseStandBy,
                                        work->stringBuffer);
        PokemonTradeSave_OpenMessageWindowTop(work);
        PokemonTradeSave_ShowTimeIcon(work);
        PokemonTrade_SetState(work, PokemonTrade_StepWaitMessageThenResolve);
    }
}

static void PokemonTrade_StepClearOffersNewRound(PokemonTradeWork *work) {
    int i;
    if (!NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0x19, 8)) {
        PokemonTradeNegotiation_CheckCancelTouch(work);
        return;
    }
    PokemonTradeNegotiation_CloseCancelMenu(work, 1, 1);
    PokemonTradeSave_CloseMessageWindowClear(work);
    work->command[0] = TRADE_SELECT_NONE;
    work->command[1] = TRADE_SELECT_NONE;
    work->statusLabels[0] = TRADE_STATUS_SELECTING;
    work->statusLabels[1] = TRADE_STATUS_SELECTING;
    for (i = 0; i < 6; i++) {
        work->negotiationSlot[i / 3][i % 3] = -1;
        if (work->negotiationPkm[i / 3][i % 3] != NULL) {
            MI_CpuFill8(work->negotiationPkm[i / 3][i % 3], 0, PokemonParty_GetPkmRawSize());
        }
    }
    PokemonTrade_SetState(work, PokemonTrade_StepResetGrid);
}

static void PokemonTrade_StepWaitMessageThenClear(PokemonTradeWork *work) {
    if (PokemonTradeSave_IsMessagePrintDone(work)) {
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x19, 8);
        PokemonTrade_SetState(work, PokemonTrade_StepClearOffersNewRound);
    }
}

void PokemonTrade_StepShowWaitMessageA(PokemonTradeWork *work) {
    if (PokemonTradeSave_IsMessagePrintDone(work) && (PokemonTrade_GetPressedKeys() || PokemonTrade_GetTouched())) {
        PokemonTradeSave_CloseMessageWindowClear(work);
        if (PokemonTrade_IsNetwork(work)) {
            GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_StoppingCommunicationsPleaseWait,
                                            work->stringBuffer);
            PokemonTradeSave_OpenMessageWindowTop(work);
            PokemonTradeSave_ShowTimeIcon(work);
            PokemonTrade_SetState(work, PokemonTrade_StepWaitMessageThenClear);
        } else {
            PokemonTrade_SetState(work, PokemonTrade_StepResetGrid);
        }
    }
}

static void PokemonTrade_StepSendContinue(PokemonTradeWork *work) {
    NetHandle *handle = NetHandle_GetOwn();
    if (PokemonTradeSave_IsMessagePrintDone(work)) {
        if (PokemonTrade_IsNetwork(work)) {
            u8 command = TRADE_STATUS_WAITING;
            if (GFL_NetSendCommand(handle, TRADE_NET_COMMAND_STATUS, 1, &command)) {
                PokemonTrade_SetState(work, PokemonTrade_StepIntro);
            }
        } else {
            PokemonTrade_SetState(work, PokemonTrade_StepIntro);
        }
    }
}

static void PokemonTrade_StepSendStartRound(PokemonTradeWork *work) {
    if (PokemonTrade_IsNetwork(work)) {
        if (PokemonTrade_SendSelect(TRADE_SELECT_END)) {
            GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_AwaitingFriendsDecisionPlease,
                                            work->stringBuffer);
            PokemonTradeSave_OpenMessageWindowTop(work);
            PokemonTradeSave_ShowTimeIcon(work);
            NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x1a, 8);
            PokemonTrade_SetState(work, PokemonTrade_StepSendContinue);
        }
    } else {
        work->param->next = 3;
        PokemonTrade_SetState(work, PokemonTrade_FadeOutToEnd);
    }
}

static void PokemonTrade_StepSummaryMenuChoice(PokemonTradeWork *work) {
    if (AppTaskMenu_IsFlashFinished(work->menu)) {
        u8 choice = AppTaskMenu_GetCursorPosition(work->menu);
        PokemonTradeSave_CloseTaskMenu(work);
        work->menu = NULL;
        switch (choice) {
        case 0:
            PokemonTrade_SetState(work, PokemonTrade_StepSendStartRound);
            break;
        case 1:
            PokemonTradeSave_CloseMessageWindowClear(work);
            PokemonTrade_SetState(work, PokemonTrade_StepBrowseGrid);
            work->firstColumn = -1;
            PokemonTrade2D_UpdateVisibleColumns(work->boxes, work, 0);
            PokemonTrade2D_SetupSubBlend(work);
            break;
        }
    }
}

static BOOL PokemonTrade_SendSideMon(PokemonTradeWork *work) {
    PartyPkm *pkm = PokemonTrade_CopyPartyPkm(work->boxes, work->selectBox, work->selectSlot, work);
    if (PokemonTrade_IsNetwork(work) &&
        !GFL_NetSendCommand(NetHandle_GetOwn(), TRADE_NET_COMMAND_MON, PokemonParty_GetPkmRawSize(), pkm)) {
        GFL_HeapFree(pkm);
        return FALSE;
    }
    PokemonTrade_SetSideMon(work, 0, pkm);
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

static void PokemonTrade_StepOpenSummaryMenu(PokemonTradeWork *work) {
    if (PokemonTradeSave_IsMessagePrintDone(work)) {
        u32 items[] = { PokemonTrade_Text_Yes, PokemonTrade_Text_No };
        PokemonTradeSave_OpenTaskMenuAt(work, items, NELEMS(items), 32, 12);
        work->firstColumn = -1;
        PokemonTrade2D_UpdateVisibleColumns(work->boxes, work, 0);
        PokemonTrade_SetState(work, PokemonTrade_StepSummaryMenuChoice);
    }
}

static void PokemonTrade_StepShowSummaryMessage(PokemonTradeWork *work) {
    GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_TradeWillEndedOk, work->stringBuffer);
    PokemonTradeSave_OpenMessageWindowTop(work);
    work->unk1074 = 1;
    PokemonTrade_SetState(work, PokemonTrade_StepOpenSummaryMenu);
}

static void PokemonTrade_StepSlideInSubScreen(PokemonTradeWork *work) {
    G2x_SetBlendBrightness_(REG_DB_BLDCNT_ADDR, 0x1b, -8);
    PokemonTrade_SetState(work, PokemonTrade_StepShowSummaryMessage);
}

static BOOL PokemonTrade_FindMatchingBoxIcon(PokemonTradeWork *work, u32 initial) {
    int slot;
    BoxPkm *pkm;
    int column = PokemonTrade2D_GetScrollColumn(work);
    int i;
    for (i = 0; i < work->columnCount; i++) {
        column++;
        if (column >= work->columnCount) {
            column = 0;
        }
        for (slot = 0; slot < 5; slot++) {
            int box = PokemonTrade_GetColumnBox(column, work);
            if ((pkm = PokemonTrade_GetBoxPkm(work->boxes, box, PokemonTrade_GetColumnSlot(column, slot), work)) !=
                    NULL &&
                PokemonTrade2D_IsBoxIconMatch(PML_PkmGetParam(pkm, PKM_PARAM_LEGAL_SPECIES, NULL), initial) &&
                !PML_PkmGetParam(pkm, PKM_PARAM_IS_EGG, NULL)) {
                work->firstColumn++;
                work->scrollX = PokemonTrade_GetColumnX(column) - 32;
                work->bgScrollPending = 1;
                PokemonTrade_Scroll(work, 0, 1);
                return TRUE;
            }
        }
    }
    return FALSE;
}

static void PokemonTrade_StepCloseSubScreenDone(PokemonTradeWork *work) {
    GFL_BGSystemSetEnabledBGsB(0x1e);
    PokemonTrade_SetState(work, PokemonTrade_StepBrowseGrid);
}

static void PokemonTrade_StepExitSubScreen(PokemonTradeWork *work) {
    GFL_BGSystemSetEnabledBGsB(0x1a);
    PokemonTrade2D_ClearSubScreen(work);
    PokemonTradeSave_CloseMessageWindowClear(work);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    PokemonTradeNegotiation_SetOfferMarkersState(work, 1);
    PokemonTrade2D_FadePaletteAll(work, 0);
    PokemonTrade_UpdateTouchbarButtons(work);
    PokemonTrade2D_SetupSubBlend(work);
    PokemonTrade2D_DeleteCursorActor(work);
    PokemonTrade_SetState(work, PokemonTrade_StepCloseSubScreenDone);
}

static void PokemonTrade_StepWaitCursorFade(PokemonTradeWork *work) {
    if (!PokemonTrade2D_ClearCursorIfDisabled(work)) {
        PokemonTrade_SetState(work, PokemonTrade_StepExitSubScreen);
    }
}

static void PokemonTrade_StepSubScreenList(PokemonTradeWork *work) {
    GFL_BGSystemSetEnabledBGsB(0x1f);
    if (PokemonTradeSave_IsMessagePrintDone(work)) {
        int box = GFL_HIDGetTouchPressedRect(sBoxListRects);
        if (box != TOUCH_RECT_NONE) {
            work->searchInitial = box + 1;
            PokemonTrade2D_CreateCursorActor(work, sBoxListRects[box].left, sBoxListRects[box].top);
            if (PokemonTrade_FindMatchingBoxIcon(work, box)) {
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
                GXS_SetVisibleWnd(GX_WNDMASK_NONE);
                PokemonTrade_SetState(work, PokemonTrade_StepWaitCursorFade);
                return;
            }
            GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_NoPokemonSelectedLetter,
                                            work->stringBuffer);
            PokemonTradeSave_OpenMessageWindow(work, 1, 1, 1, 29, 4);
            GFL_SoundSEPlay(SEQ_SE_BEEP);
        }
        TouchBar_Main(work->touchBar);
        if (TouchBar_GetDecided(work->touchBar) == TOUCHBAR_ICON_RETURN) {
            GFL_BGSystemSetEnabledBGsB(0x1a);
            work->searchInitial = 0;
            PokemonTrade2D_ClearSubScreen(work);
            PokemonTradeSave_CloseMessageWindowClear(work);
            GXS_SetVisibleWnd(GX_WNDMASK_NONE);
            PokemonTradeNegotiation_SetOfferMarkersState(work, 1);
            PokemonTrade2D_FadePaletteAll(work, 0);
            PokemonTrade_UpdateTouchbarButtons(work);
            PokemonTrade2D_SetupSubBlend(work);
            PokemonTrade2D_DeleteCursorActor(work);
            PokemonTrade_SetState(work, PokemonTrade_StepExitSubScreen);
        }
    }
}

static void PokemonTrade_StepOpenSubScreen(PokemonTradeWork *work) {
    PokemonTrade2D_LoadSubScreenGfx(work);
    GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_SelectFirstLetterName, work->stringBuffer);
    PokemonTradeSave_OpenMessageWindow(work, 1, 1, 1, 29, 4);
    PokemonTrade_SetState(work, PokemonTrade_StepSubScreenList);
}

static void PokemonTrade_StepBeginOpenSubScreen(PokemonTradeWork *work) {
    TouchBar_SetIconActive(work->touchBar, TOUCHBAR_ICON_CUSTOM, FALSE);
    PokemonTradeNegotiation_SetOfferMarkersState(work, 0);
    G2x_SetBlendBrightness_(REG_DB_BLDCNT_ADDR, 10, -8);
    PokemonTrade2D_FadePaletteAll(work, 1);
    if (PokemonTradeNegotiation_HasOffer(work)) {
        TouchBar_SetIconActive(work->touchBar, TOUCHBAR_ICON_CUSTOM + 1, FALSE);
    }
    PokemonTrade_SetState(work, PokemonTrade_StepOpenSubScreen);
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

static BOOL PokemonTrade_IsSlotVisible(PokemonTradeWork *work, int column) {
    int x = PokemonTrade_GetColumnX(column);
    s16 scroll = work->scrollX;
    if (scroll < x && scroll + 224 > x) {
        return TRUE;
    }
    x += work->stripWidth;
    if (scroll < x && scroll + 224 > x) {
        return TRUE;
    }
    return FALSE;
}

static void PokemonTrade_PollGridKeys(PokemonTradeWork *work) {
    int i;
    int column;
    BOOL moved = FALSE;
    u32 keys = GCTX_HIDGetTypedKeys();
    if (work->heldIcon != NULL) {
        return;
    }
    if (keys & PAD_BUTTON_R) {
        GCTX_HIDSetUsingTouch(FALSE);
        for (i = 0; i < work->boxCount + 1; i++) {
            if (sBoxStartX[i] > work->scrollX) {
                work->scrollX = sBoxStartX[i];
                moved = TRUE;
                break;
            }
        }
        if (!moved) {
            moved = TRUE;
            work->scrollX = sBoxStartX[0];
        }
        PokemonTrade_ClampScrollColumn(work, moved);
    } else if (keys & PAD_BUTTON_L) {
        GCTX_HIDSetUsingTouch(FALSE);
        for (i = work->boxCount; i >= 0; i--) {
            if (sBoxStartX[i] < work->scrollX) {
                work->scrollX = sBoxStartX[i];
                moved = TRUE;
                break;
            }
        }
        if (!moved) {
            moved = TRUE;
            work->scrollX = sBoxStartX[work->boxCount];
        }
        PokemonTrade_ClampScrollColumn(work, moved);
    } else if (GCTX_HIDGetTypedKeys() == PAD_KEY_UP) {
        GCTX_HIDSetUsingTouch(FALSE);
        if (!PokemonTrade2D_GetVisibleColumnRange(work, &column)) {
            work->cursorColumn = column;
        }
        work->cursorRow--;
        if (work->cursorRow < 0) {
            if (work->cursorColumn < 2) {
                work->cursorRow = 2;
            } else {
                work->cursorRow = 4;
            }
        }
        work->firstColumn--;
        moved = TRUE;
    } else if (GCTX_HIDGetTypedKeys() == PAD_KEY_DOWN) {
        GCTX_HIDSetUsingTouch(FALSE);
        if (!PokemonTrade2D_GetVisibleColumnRange(work, &column)) {
            work->cursorColumn = column;
        }
        work->cursorRow++;
        if (work->cursorColumn < 2) {
            if (work->cursorRow >= 3) {
                work->cursorRow = 0;
            }
        } else if (work->cursorRow >= 5) {
            work->cursorRow = 0;
        }
        work->firstColumn--;
        moved = TRUE;
    } else if (GCTX_HIDGetTypedKeys() == PAD_KEY_RIGHT) {
        GCTX_HIDSetUsingTouch(FALSE);
        moved = TRUE;
        work->firstColumn--;
        if (!PokemonTrade2D_GetVisibleColumnRange(work, &column)) {
            work->cursorColumn = column;
        } else {
            work->cursorColumn++;
            if (!PokemonTrade_IsSlotVisible(work, work->cursorColumn)) {
                work->scrollX = PokemonTrade_GetColumnX(work->cursorColumn + 1) - 256;
                work->firstColumn = -1;
            }
        }
        if (work->cursorColumn >= work->columnCount) {
            work->cursorColumn = 0;
        }
        if (work->cursorColumn < 2 && work->cursorRow >= 3) {
            work->cursorRow = 2;
        }
    } else if (GCTX_HIDGetTypedKeys() == PAD_KEY_LEFT) {
        GCTX_HIDSetUsingTouch(FALSE);
        work->firstColumn++;
        moved = TRUE;
        if (!PokemonTrade2D_GetVisibleColumnRange(work, &column)) {
            work->cursorColumn = column;
        } else {
            work->cursorColumn--;
            if (work->cursorColumn < 0) {
                work->cursorColumn = work->columnCount - 1;
            }
            if (!PokemonTrade_IsSlotVisible(work, work->cursorColumn)) {
                work->scrollX = PokemonTrade_GetColumnX(work->cursorColumn);
                work->firstColumn = -1;
            }
        }
        if (work->cursorColumn < 0) {
            work->cursorColumn = work->columnCount - 1;
        }
        if (work->cursorColumn < 2 && work->cursorRow >= 3) {
            work->cursorRow = 2;
        }
    }
    if (moved) {
        work->bgScrollPending = 1;
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        PokemonTrade_Scroll(work, 0, 1);
    }
}

static void PokemonTrade_Scroll(PokemonTradeWork *work, BOOL playSound, BOOL send) {
    if (work->scrollX < 0) {
        work->scrollX += work->stripWidth;
    }
    if (work->stripWidth <= work->scrollX) {
        work->scrollX -= work->stripWidth;
    }
    PokemonTrade2D_UpdateVisibleColumns(work->boxes, work, 1);
    PokemonTrade2D_DrawBoxGridScreen(work);
    PokemonTrade2D_DrawBoxNames(work);
    if (!GFL_SoundPlayerIsActiveAny() && playSound) {
        GFL_SoundSEPlay(SEQ_SE_SYS_57);
    }
    if (PokemonTrade_IsNetwork(work) && send) {
        if (GFL_NetIsWifi()) {
            if (work->scrollX % 16 == 0) {
                GFL_NetSendCommandToMachine(NetHandle_GetOwn(), 0xff, TRADE_NET_COMMAND_SCROLL, sizeof(work->scrollX),
                                            &work->scrollX, 0, TRUE, TRUE);
            }
        } else {
            GFL_NetSendCommandToMachine(NetHandle_GetOwn(), 0xff, TRADE_NET_COMMAND_SCROLL, sizeof(work->scrollX),
                                        &work->scrollX, 0, TRUE, TRUE);
        }
    } else if (!PokemonTrade_IsNetwork(work)) {
        work->partnerScrollX = work->scrollX;
    }
}

static void PokemonTrade_DragScrollGrid(PokemonTradeWork *work) {
    u32 x, y;
    u32 i;
    if (work->heldIcon != NULL) {
        return;
    }
    if (GFL_HIDGetTouchHeldPoint(&x, &y)) {
        if (work->browseTouchHeld) {
            if (x >= 64 && x < 192 && y >= 168 && y < 188) {
                CellActor_SetAutoAnim(work->actors[2], TRUE);
                work->scrollSpeed = (x - work->scrollTouchX) * 2;
                work->scrollTouchX = x;
                work->scrollX -= work->scrollSpeed;
                if (work->scrollSpeed > 12) {
                    PokemonTrade_Scroll(work, TRUE, TRUE);
                } else {
                    PokemonTrade_Scroll(work, FALSE, TRUE);
                }
            } else {
                work->scrollSpeed = 0;
            }
        }
        work->scrollTouchX = x;
    } else {
        work->scrollTouchX = 0;
    }
    if (!GFL_HIDIsTouchHeld() && work->scrollSpeed != 0) {
        for (i = 2; i > 0 && work->scrollSpeed != 0; i--) {
            if (work->scrollSpeed < 0) {
                work->scrollSpeed++;
            }
            if (work->scrollSpeed > 0) {
                work->scrollSpeed--;
            }
        }
        work->scrollX -= work->scrollSpeed;
        PokemonTrade_Scroll(work, TRUE, TRUE);
    }
}

static void PokemonTrade_StepWaitBrowseRelease(PokemonTradeWork *work) {
    if (!GFL_HIDIsTouchHeld()) {
        PokemonTrade_SetState(work, PokemonTrade_StepBrowseGrid);
    }
}

static void PokemonTrade_StepClearPeerSelection(PokemonTradeWork *work) {
    PokemonTradeNegotiation_FindOfferIndex(work, work->targetBox, work->targetSlot);
    if (!PokemonTrade_IsNetwork(work) || GFL_NetSendCommand(NetHandle_GetOwn(), TRADE_NET_COMMAND_CLEAR_MON, 0, NULL)) {
        TouchBar_SetIconVisible(work->touchBar, TOUCHBAR_ICON_CUSTOM + 1, FALSE);
        work->selectSlot = -1;
        work->selectBox = -1;
        work->heldSlot = -1;
        work->heldBox = -1;
        work->targetSlot = -1;
        work->targetBox = -1;
        PokemonTrade_ClearSideMon(work, 0);
        PokemonTrade_RequestBoxRedraw(work);
        PokemonTrade_SetState(work, PokemonTrade_StepWaitBrowseRelease);
    }
}

static void PokemonTrade_StepBeginBrowse(PokemonTradeWork *work) {
    if (!PokemonTrade_IsNetwork(work)) {
        PokemonTrade_ClearSideMon(work, 1);
        PokemonTrade_StepNone(work);
        PokemonTrade_SetState(work, PokemonTrade_StepEnterBrowsing);
    } else if (GFL_NetSendCommand(NetHandle_GetOwn(), TRADE_NET_COMMAND_CLEAR_MON, 0, NULL)) {
        PokemonTrade_SetState(work, PokemonTrade_StepEnterBrowsing);
    }
}

static void PokemonTrade_StepResetGrid(PokemonTradeWork *work) {
    work->browseTouchHeld = 0;
    work->scrollTouchX = 0;
    work->scrollSpeed = 0;
    MI_CpuFill8(work->iconSpecies, 0, sizeof(work->iconSpecies));
    MI_CpuFill8(work->iconForms, 0, sizeof(work->iconForms));
    MI_CpuFill8(work->iconSexes, 0, sizeof(work->iconSexes));
    PokemonTrade_ShowDragIcon(work);
    PokemonTradeNegotiation_SetOfferMarkersState(work, 1);
    if (work->menu != NULL) {
        AppTaskMenu_Free(work->menu);
        work->menu = NULL;
    }
    PokemonTrade_ClearSideMon(work, 0);
    PokemonTrade_SetState(work, PokemonTrade_StepBeginBrowse);
}

static void PokemonTrade_StepEnterBrowsing(PokemonTradeWork *work) {
    TouchBar_SetIconVisible(work->touchBar, TOUCHBAR_ICON_CUSTOM + 1, FALSE);
    TouchBar_SetIconVisible(work->touchBar, TOUCHBAR_ICON_CUSTOM, TRUE);
    TouchBar_SetIconActive(work->touchBar, TOUCHBAR_ICON_CUSTOM, TRUE);
    TouchBar_SetIconVisible(work->touchBar, TOUCHBAR_ICON_CUSTOM + 2, FALSE);
    PokemonTrade_ResetTouchbarBackButton(work);
    CellActor_SetVisible(work->actors[2], TRUE);
    PokemonTrade2D_CreateBoxWindows(work);
    PokemonTrade2D_SetupSubBlend(work);
    work->selectSlot = -1;
    work->selectBox = -1;
    PokemonTrade_RequestBoxRedraw(work);
    PokemonTrade_SetState(work, PokemonTrade_StepBrowseGrid);
}

static void PokemonTrade_UpdateTouchbarButtons(PokemonTradeWork *work) {
    CellActor_SetVisible(work->actors[2], TRUE);
    TouchBar_SetIconVisible(work->touchBar, TOUCHBAR_ICON_CUSTOM + 1, PokemonTradeNegotiation_HasOffer(work));
    TouchBar_SetIconActive(work->touchBar, TOUCHBAR_ICON_CUSTOM + 1, PokemonTradeNegotiation_HasOffer(work));
    TouchBar_SetIconVisible(work->touchBar, TOUCHBAR_ICON_CUSTOM, TRUE);
    TouchBar_SetIconActive(work->touchBar, TOUCHBAR_ICON_CUSTOM, TRUE);
    TouchBar_SetIconVisible(work->touchBar, TOUCHBAR_ICON_CUSTOM + 2, FALSE);
    PokemonTrade_ResetTouchbarBackButton(work);
    PokemonTrade_RequestBoxRedraw(work);
}

void PokemonTrade_StepRebuildBrowseScene(PokemonTradeWork *work) {
    PokemonTradeNegotiation_SetOfferMarkersState(work, 1);
    MI_CpuFill8(work->iconSpecies, 0, sizeof(work->iconSpecies));
    MI_CpuFill8(work->iconForms, 0, sizeof(work->iconForms));
    MI_CpuFill8(work->iconSexes, 0, sizeof(work->iconSexes));
    PokemonTrade_ShowDragIcon(work);
    if (work->menu != NULL) {
        AppTaskMenu_Free(work->menu);
        work->menu = NULL;
    }
    PokemonTrade2D_CreateBoxWindows(work);
    PokemonTrade2D_SetupSubBlend(work);
    PokemonTrade_UpdateTouchbarButtons(work);
    PokemonTrade_SetState(work, PokemonTrade_StepBrowseGrid);
}

static void PokemonTrade_StepConfirmSendOffer(PokemonTradeWork *work) {
    if (PokemonTrade_IsNegotiationType(work)) {
        if (!PokemonTradeNegotiation_AddSelectedAsOffer(work, work->selectSlot, work->selectBox)) {
            return;
        }
    } else if (!PokemonTrade_SendSideMon(work)) {
        return;
    }
    work->targetBox = -1;
    work->targetSlot = -1;
    work->heldSlot = -1;
    work->heldBox = -1;
    PokemonTrade_RequestBoxRedraw(work);
    PokemonTrade_SetState(work, PokemonTrade_StepBrowseGrid);
}

static void PokemonTrade_StepSendOfferConfirm(PokemonTradeWork *work) {
    int index;
    u32 inParty = FALSE;
    if (work->selectBox == work->boxCount) {
        inParty = TRUE;
    }
    if (PokemonTrade_IsNegotiationType(work)) {
        index = PokemonTradeNegotiation_FindFreeOfferIndex(work, 0, work->selectSlot, work->selectBox);
        if (index != -1) {
            if (GFL_NetSendCommand(NetHandle_GetOwn(), (u16)(TRADE_NET_COMMAND_NEGOTIATION_IN_PARTY + index), 1,
                                   &inParty)) {
                PokemonTrade_SetState(work, PokemonTrade_StepConfirmSendOffer);
            }
        } else {
            PokemonTrade_SetState(work, PokemonTrade_StepConfirmSendOffer);
        }
    } else if (GFL_NetSendCommand(NetHandle_GetOwn(), TRADE_NET_COMMAND_IN_PARTY, 1, &inParty)) {
        PokemonTrade_SetState(work, PokemonTrade_StepConfirmSendOffer);
    }
}

static void PokemonTrade_StepWaitIconFlight(PokemonTradeWork *work) {
    if (PokemonTrade2D_UpdateIconFlight(work)) {
        if (PokemonTrade_IsNetwork(work)) {
            PokemonTrade_SetState(work, PokemonTrade_StepSendOfferConfirm);
        } else {
            PokemonTrade_SetState(work, PokemonTrade_StepConfirmSendOffer);
        }
    }
}

static BOOL PokemonTrade_IsTradeTargetValid(PokemonTradeWork *work, int box, int slot) {
    if (!PokemonTrade_IsNegotiationType(work)) {
        if (work->selectSlot == slot && work->selectBox == box) {
            return TRUE;
        }
    } else if (PokemonTradeNegotiation_FindOfferIndex(work, box, slot) != -1) {
        return TRUE;
    }
    return FALSE;
}

static BOOL PokemonTrade_StepPeerSelectAction(PokemonTradeWork *work) {
    BoxPkm *pkm = PokemonTrade_GetBoxPkm(work->boxes, work->targetBox, work->targetSlot, work);
    if (PokemonTrade_IsTradeTargetValid(work, work->targetBox, work->targetSlot)) {
        GFL_SoundSEPlay(SEQ_SE_MSCL_05);
        if (!PokemonTrade_IsNegotiationType(work)) {
            PokemonTrade_SetState(work, PokemonTrade_StepClearPeerSelection);
            return TRUE;
        }
        PokemonTrade_SetState(work, PokemonTradeNegotiation_StepSendOfferRemoval);
        return TRUE;
    }
    if (pkm != NULL && PML_PkmGetParam(pkm, PKM_PARAM_SPECIES_VALID, NULL)) {
        GFL_SoundSEPlay(SEQ_SE_SELECT4);
        TouchBar_SetIconVisible(work->touchBar, TOUCHBAR_ICON_CUSTOM + 1, FALSE);
        PokemonTradeSave_CloseTaskMenu(work);
        PokemonTrade_SetState(work, PokemonTrade_StepOpenPeerSummary);
        return TRUE;
    }
    PokemonTrade_ShowDragIcon(work);
    work->targetBox = -1;
    work->targetSlot = -1;
    return FALSE;
}

static void PokemonTrade_StepBrowseGrid(PokemonTradeWork *work) {
    int column;
    work->showStatusLabels = 1;
    if (GFL_HIDIsTouchHeld()) {
        GCTX_HIDSetUsingTouch(TRUE);
        if (GCTX_HIDGetHeldKeys()) {
            return;
        }
    }
    if (GCTX_HIDIsUsingTouch() && PokemonTrade_GetPressedKeys()) {
        GCTX_HIDSetUsingTouch(FALSE);
        if (!PokemonTrade2D_GetVisibleColumnRange(work, &column)) {
            work->cursorColumn = column;
            if (work->cursorColumn < 2 && work->cursorRow >= 3) {
                work->cursorRow = 2;
            }
        } else if (!PokemonTrade_IsSlotVisible(work, work->cursorColumn)) {
            int first = PokemonTrade2D_GetScrollColumn(work);
            int middle = first + 5;
            int target = work->cursorColumn;
            if (first + 10 >= work->columnCount && work->cursorColumn < 20) {
                target += work->columnCount + 1;
            }
            if (middle < target) {
                work->scrollX = PokemonTrade_GetColumnX(work->cursorColumn + 1) - 256;
            } else {
                work->scrollX = PokemonTrade_GetColumnX(work->cursorColumn);
            }
            work->firstColumn = -1;
            work->bgScrollPending = 1;
            PokemonTrade_Scroll(work, FALSE, TRUE);
            work->scrollSpeed = 0;
            return;
        }
        PokemonTrade_RequestBoxRedraw(work);
        work->scrollSpeed = 0;
        return;
    }
    if (PokemonTrade_GetPressedKeys() || PokemonTrade_GetTouched()) {
        work->scrollSpeed = 0;
    }
    if (PokemonTrade_GetTouched()) {
        PokemonTrade_ShowDragIcon(work);
        work->targetBox = -1;
        work->targetSlot = -1;
    }
    PokemonTrade_UpdateDragState(work);
    PokemonTrade_UpdateDragIcon(work);
    PokemonTrade_PollGridKeys(work);
    PokemonTradeNegotiation_PollMarkerTouch(work);
    if (PokemonTrade_GetPressedKeys() == PAD_BUTTON_A) {
        BoxPkm *pkm;
        int box;
        GCTX_HIDSetUsingTouch(FALSE);
        if (!PokemonTrade2D_GetVisibleColumnRange(work, &column)) {
            work->cursorColumn = column;
            if (work->cursorColumn < 2) {
                if (work->cursorRow >= 3) {
                    work->cursorRow = 0;
                }
            } else if (work->cursorRow >= 5) {
                work->cursorRow = 0;
            }
        }
        box = PokemonTrade_GetColumnBox(work->cursorColumn, work);
        pkm = PokemonTrade_GetBoxPkm(work->boxes, box, PokemonTrade_GetColumnSlot(work->cursorColumn, work->cursorRow),
                                     work);
        if (pkm != NULL && PML_PkmGetParam(pkm, PKM_PARAM_SPECIES_VALID, NULL)) {
            if (PokemonTrade_CanTradeMon(work, pkm)) {
                GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_CannotChoosePokemon,
                                                work->stringBuffer);
                PokemonTradeSave_OpenMessageWindowAtPosition(work, 1, 0);
                PokemonTrade_SetState(work, PokemonTrade_StepWaitKeyAfterMessage);
                return;
            }
            work->targetBox = PokemonTrade_GetColumnBox(work->cursorColumn, work);
            work->targetSlot = PokemonTrade_GetColumnSlot(work->cursorColumn, work->cursorRow);
            GCTX_HIDSetUsingTouch(FALSE);
            if (PokemonTrade_IsNegotiationType(work) &&
                PokemonTradeNegotiation_FindOfferIndex(work, work->targetBox, work->targetSlot) != -1) {
                GFL_SoundSEPlay(SEQ_SE_MSCL_05);
                PokemonTrade_SetState(work, PokemonTradeNegotiation_StepSendOfferRemoval);
                return;
            }
            pkm = PokemonTrade_GetBoxPkm(work->boxes, work->targetBox, work->targetSlot, work);
            PokemonTrade_ShowDragIcon(work);
            PokemonTrade2D_PlaceBoxIconActors(work);
            PokemonTrade_StepPeerSelectAction(work);
            return;
        }
    }
    switch (PokemonTrade_PollGridIconTouch(work, FALSE)) {
    case GRID_TOUCH_MESSAGE:
        return;
    case GRID_TOUCH_DESELECT:
        return;
    case GRID_TOUCH_DRAG:
        GCTX_HIDSetUsingTouch(TRUE);
        work->heldTap = 1;
        break;
    }
    if (!GFL_HIDIsTouchHeld()) {
        if (work->browseTouchHeld && work->heldMoved && work->heldIcon != NULL) {
            BoxPkm *pkm = PokemonTrade_GetBoxPkm(work->boxes, work->heldBox, work->heldSlot, work);
            work->browseTouchHeld = 0;
            work->heldMoved = 0;
            if (hasPokemonChangedForm(pkm) == TRUE) {
                work->heldBox = -1;
                work->heldSlot = -1;
                PokemonTrade_ClearDragIcon(work);
                PokemonTrade_SetState(work, PokemonTrade_StepShowCannotTradeMessage);
                return;
            }
            if (PokemonTrade_IsSelectedOfferSlot(work, work->heldBox, work->heldSlot)) {
                work->heldBox = -1;
                work->heldSlot = -1;
                PokemonTrade_ClearDragIcon(work);
                PokemonTrade_SetState(work, PokemonTrade_StepShowHMMoveMessage);
                return;
            }
            work->targetBox = work->heldBox;
            work->targetSlot = work->heldSlot;
            work->selectSlot = work->heldSlot;
            work->selectBox = work->heldBox;
            work->heldIcon = NULL;
            TouchBar_SetIconVisible(work->touchBar, TOUCHBAR_ICON_CUSTOM + 1, TRUE);
            TouchBar_SetIconActive(work->touchBar, TOUCHBAR_ICON_CUSTOM + 1, TRUE);
            PokemonTrade2D_StartIconFlight(work);
            GFL_SoundSEPlay(SEQ_SE_SYS_56);
            PokemonTrade_SetState(work, PokemonTrade_StepWaitIconFlight);
            return;
        }
        if (work->browseTouchHeld && work->heldIcon != NULL && work->heldTap) {
            work->targetBox = work->heldBox;
            work->targetSlot = work->heldSlot;
            PokemonTrade_StepPeerSelectAction(work);
            return;
        }
        if (work->heldSlot != -1 && work->heldBox != -1) {
            PokemonTrade_ShowDragIcon(work);
            PokemonTrade_RequestBoxRedraw(work);
        } else {
            PokemonTrade_ShowDragIcon(work);
        }
        work->browseTouchHeld = 0;
        work->heldMoved = 0;
        CellActor_SetAutoAnim(work->actors[2], FALSE);
    }
    PokemonTrade_DragScrollGrid(work);
    if (GFL_HIDIsTouchHeld()) {
        work->browseTouchHeld = 1;
    }
    TouchBar_Main(work->touchBar);
    {
        u32 button = TouchBar_GetTouched(work->touchBar);
        switch (button) {
        case TOUCHBAR_ICON_RETURN:
        case TOUCHBAR_ICON_CUSTOM:
        case TOUCHBAR_ICON_CUSTOM + 1:
            PokemonTrade_SetState(work, PokemonTrade_StepTouchbarAction);
            break;
        }
    }
}

static void PokemonTrade_StepTouchbarAction(PokemonTradeWork *work) {
    TouchBar_Main(work->touchBar);
    switch (TouchBar_GetDecided(work->touchBar)) {
    case TOUCHBAR_ICON_RETURN:
        PokemonTrade_SetState(work, PokemonTrade_StepSlideInSubScreen);
        break;
    case TOUCHBAR_ICON_CUSTOM:
        PokemonTrade_SetState(work, PokemonTrade_StepBeginOpenSubScreen);
        break;
    case TOUCHBAR_ICON_CUSTOM + 1:
        if (PokemonTrade_IsNegotiationType(work)) {
            if (PokemonTradeNegotiation_HasOffer(work)) {
                TouchBar_SetIconVisible(work->touchBar, TOUCHBAR_ICON_CUSTOM, FALSE);
                TouchBar_SetIconVisible(work->touchBar, TOUCHBAR_ICON_CUSTOM + 1, FALSE);
                PokemonTrade_ClearDragIcon(work);
                PokemonTrade_SetState(work, PokemonTradeNegotiation_StepShowCancelMessage);
                return;
            }
            TouchBar_SetIconVisible(work->touchBar, TOUCHBAR_ICON_CUSTOM, TRUE);
            TouchBar_SetIconVisible(work->touchBar, TOUCHBAR_ICON_CUSTOM + 1, FALSE);
        } else if (work->selectSlot == -1) {
            TouchBar_SetIconVisible(work->touchBar, TOUCHBAR_ICON_CUSTOM, TRUE);
            TouchBar_SetIconVisible(work->touchBar, TOUCHBAR_ICON_CUSTOM + 1, FALSE);
        } else {
            PokemonTrade_SetState(work, PokemonTrade_HideTouchbarButtons);
            return;
        }
        PokemonTrade_SetState(work, PokemonTrade_StepBrowseGrid);
        break;
    }
}

static void PokemonTrade_StepWaitKeyThenBrowse(PokemonTradeWork *work) {
    BOOL done = FALSE;
    if (PokemonTradeSave_IsMessagePrintDone(work)) {
        if (PokemonTrade_GetPressedKeys()) {
            GCTX_HIDSetUsingTouch(FALSE);
            done = TRUE;
        }
        if (PokemonTrade_GetTouched()) {
            GCTX_HIDSetUsingTouch(TRUE);
            done = TRUE;
        }
        if (done) {
            PokemonTradeSave_CloseMessageWindowClear(work);
            PokemonTrade2D_SetupSubBlend(work);
            PokemonTrade_SetState(work, PokemonTrade_StepBrowseGrid);
            work->firstColumn = -1;
            PokemonTrade2D_UpdateVisibleColumns(work->boxes, work, 1);
        }
    }
}

static void PokemonTrade_InitMultiCellSpriteSystem(PokemonTradeWork *work) {
    PokemonTrade2D_InitG3DSystem(work);
    work->multiCellSpriteSystem = MultiCellSpriteSystem_Create(4, HEAPID_TAIL(work->heapId));
    MultiCellSpriteSystem_SetTexBase(work->multiCellSpriteSystem, 0x30000);
    MultiCellSpriteSystem_EnableOrtho(work->multiCellSpriteSystem);
}

static void PokemonTrade_ExitMultiCellSpriteSystem(PokemonTradeWork *work) {
    PokemonTrade3D_DeleteMultiCellSpriteSlot(work, 0);
    PokemonTrade3D_DeleteMultiCellSpriteSlot(work, 1);
    MultiCellSpriteSystem_Free(work->multiCellSpriteSystem);
    work->multiCellSpriteSystem = NULL;
    GFL_G3DCameraFree(work->camera);
    GFL_G3DSystemFree();
}

static void PokemonTrade_InitDisplay(PokemonTradeWork *work) {
    GFL_BGSystemCreate(HEAPID_POKEMON_TRADE);
    BmpWindow_InitAllocator(work->heapId);
    PokemonTrade2D_InitDisplayAndCellActor(work);
    PokemonTrade2D_SetupMainBgs(work);
    PokemonTrade2D_SetupSubBgs(work);
}

static void PokemonTrade_ExitDisplay(PokemonTradeWork *work) {
    CellActorSystem_Delete();
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
}

static void PokemonTrade_LoadSceneResources(PokemonTradeWork *work) {
    PokemonTrade2D_RegisterIconCharResources(work);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 4, 0x1c0, 0x20, work->heapId);
    PokemonTradeNegotiation_ExitMarkers(work);
    if (work->type < TRADE_TYPE_IRCDEMO) {
        PokemonTrade2D_RegisterIconSpriteResources(work);
    }
    PokemonTrade2D_CreateBoxIconActors(work);
    PokemonTrade2D_LoadMainGfxAndMessageWindow(work);
    PokemonTrade2D_LoadBackgroundGfx(work);
    PokemonTrade2D_CreateBoxWindows(work);
    PokemonTrade2D_UpdateVisibleColumns(work->boxes, work, 0);
}

static void PokemonTrade_VBlank(TCB *tcb, void *data) {
    PokemonTradeWork *work = data;
    CellActorSystem_VBlank();
    if (work->bgScrollPending) {
        GFL_BGSystemMoveBG(7, BG_MOVE_SET_X, work->bgScrollX);
        GFL_BGSystemMoveBG(5, BG_MOVE_SET_X, work->bgScrollX);
        work->bgScrollPending = 0;
    }
}

static void PokemonTrade_SetupGameData(PokemonTradeWork *work, GameData *gameData, u16 friendIndex) {
    u32 i;
    for (i = 0; i < 3; i++) {
        work->recvPkm[i] =
            GFL_HeapAllocate(HEAPID_POKEMON_TRADE, PokemonParty_GetPkmRawSize(), TRUE, "pokemontrade_proc.c", 4078);
    }
    if (gameData != NULL) {
        work->gameData = gameData;
        work->boxes = GameData_GetBoxSaveAccessor(gameData);
        work->myInfo = GetGameDataPlayerInfo(gameData);
        work->party = GameData_GetParty(gameData);
        if (work->partnerInfo == NULL) {
            if (PokemonTrade_IsNetwork(work)) {
                work->partnerInfo = GameData_GetPlayerInfoByNetID(gameData, 1 - NetSystem_GetNetId());
            } else {
                work->partnerInfo = GameData_GetPlayerInfoByNetID(gameData, 1);
            }
        }
    }
}

static void PokemonTrade_FreeMons(PokemonTradeWork *work, BOOL hasParam) {
    u32 i;
    for (i = 0; i < 3; i++) {
        GFL_HeapFree(work->recvPkm[i]);
    }
}

static void PokemonTrade_SetupBoxCounts(PokemonTradeWork *work) {
    int count = BoxSaveAccessor_GetAvailableBoxCount(work->boxes);
    work->columnCount = count * 6 + 2;
    work->boxCount = count;
    work->stripTileWidth = count * 20 + 12;
    work->stripWidth = count * 160 + 96;
}

// Fills the icons of the party (with the first box) or a box
static void PokemonTrade_BuildTradeRecords(PokemonTradeWork *work, int box) {
    int i;
    BoxPkm *pkm;
    TradeBoxEntry *entries = work->boxEntries;
    if (box == 0) {
        MI_CpuFill8(entries, 0, sizeof(work->boxEntries));
        for (i = 0; i < 6; i++) {
            pkm = PokemonTrade_GetBoxPkm(work->boxes, work->boxCount, i, work);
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
            pkm = PokemonTrade_GetBoxPkm(work->boxes, box, i, work);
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

void PokemonTrade_DeleteAllResources(PokemonTradeWork *work) {
    int i;
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    PokemonTrade2D_DeleteAllOfferIconActors(work);
    PokemonTrade3D_RemoveCurrentUnit(work);
    PokemonTradeNegotiation_ReleaseIconResources(work);
    PokemonTradeNegotiation_ResetMarkers(work);
    PokemonTradeNegotiation_DeleteHeaderWindows(work);
    PokemonTrade2D_DeleteBoxWindows(work);
    PokemonTrade3D_DeleteMultiCellSpriteSlot(work, 1);
    PokemonTrade2D_DeletePickedIconActor(work);
    PokemonTradeNegotiation_UpdateOfferMarkers(work);
    PokemonTradeSave_DeleteOfferListWindows(work);
    PokemonTrade2D_DeleteAllBoxIcons(work);
    PokemonTradeSave_DeleteOfferCardWindow(work, 0);
    PokemonTradeSave_DeleteOfferCardWindow(work, 1);
    if (work->touchBar != NULL) {
        TouchBar_Free(work->touchBar);
        work->touchBar = NULL;
    }
    PokemonTrade2D_DeleteOfferIcons(work);
    if (work->cellActorUnit != NULL) {
        CellActorUnit_Delete(work->cellActorUnit);
        work->cellActorUnit = NULL;
    }
    PokemonTradeSave_DeleteMessageResources(work);
    PokemonTradeNegotiation_FreeOfferMons(work);
    PokemonTradeSave_DeletePartnerOfferCard(work, 0);
    PokemonTradeSave_DeletePartnerOfferCard(work, 1);
    PokemonTrade2D_FreeBackgroundPalette(work);
    PokemonTrade2D_FreeMainResources(work);
    PokemonTrade2D_ExitSubBgs(work);
    if (work->fade != NULL) {
        GFL_HeapFree(work->fade);
        work->fade = NULL;
    }
    for (i = 0; i < 4; i++) {
        if (work->multiCellSpriteMoves[i] != NULL) {
            GFL_HeapFree(work->multiCellSpriteMoves[i]);
            work->multiCellSpriteMoves[i] = NULL;
        }
    }
}

// Restores the music from before the trade
static void PokemonTrade_RestoreBGM(PokemonTradeWork *work) {
    switch (work->bgmCount) {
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
    work->bgmCount = 0;
}

static PokemonTradeWork *PokemonTrade_CreateWork(GameProc *proc, u32 heapSize) {
    PokemonTradeWork *work;
    GFL_HeapCreateRoot(sHeapMemory, sizeof(sHeapMemory), HEAPID_POKEMON_TRADE);
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_IRC_BATTLE_MENU, heapSize);
    work = GFL_ProcInitSubsystem(proc, sizeof(PokemonTradeWork), HEAPID_POKEMON_TRADE);
    MI_CpuFill8(work, 0, sizeof(PokemonTradeWork));
    return work;
}

static BOOL PokemonTrade_Init(GameProc *proc, u32 *state, PokemonTradeParam *param, PokemonTradeWork *work, int type) {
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
    work->heapId = HEAPID_IRC_BATTLE_MENU;
    work->type = type;
    work->param = param;
    work->pkm[0] =
        GFL_HeapAllocate(HEAPID_POKEMON_TRADE, PokemonParty_GetPkmRawSize(), TRUE, "pokemontrade_proc.c", 4379);
    work->pkm[1] =
        GFL_HeapAllocate(HEAPID_POKEMON_TRADE, PokemonParty_GetPkmRawSize(), TRUE, "pokemontrade_proc.c", 4380);
    work->savedObjPalette = GFL_HeapAllocate(HEAPID_POKEMON_TRADE, 0x200, FALSE, "pokemontrade_proc.c", 4381);
    work->savedBGPalette = GFL_HeapAllocate(HEAPID_POKEMON_TRADE, 0x200, FALSE, "pokemontrade_proc.c", 4382);
    work->nationalDex = PokemonDex_IsNationalObtained(GameData_GetPokedex(param->gameData));
    if (param != NULL) {
        PokemonTrade_SetupGameData(work, param->gameData, param->unk2E);
    }
    PokemonTrade_SetupBoxCounts(work);
    PokemonTrade_InitMultiCellSpriteSystem(work);
    PokemonTrade_InitDisplay(work);
    work->cellActorUnit = CellActorUnit_Create(340, 0, work->heapId);
    if (PokemonTrade_IsNetwork(work)) {
        NetCommand_AddTable(TRADE_NET_COMMAND_BASE, sNetCommands, NELEMS(sNetCommands), work);
        GflNet_SetAutoExit(TRUE);
        GFL_NetSetDisconnectError(TRUE);
    }
    work->vblankTcb = GFL_VBlankTCBAdd(PokemonTrade_VBlank, work, 0);
    work->heldIcon = NULL;
    work->selectSlot = -1;
    work->sceneId = -1;
    work->heldSlot = -1;
    work->heldBox = -1;
    work->targetBox = -1;
    work->targetSlot = -1;
    PokemonTrade3D_Init3DScene(work);
    if (param->next == 1) {
        GFL_BGSystemSetEnabledBGsA(0x10);
        PokemonTrade_SetState(work, PokemonTradeSave_StepSaveCancelNotice);
        param->next = 0;
        return TRUE;
    }
    PokemonTradeSave_CreateMessageResources(work);
    PokemonTrade2D_CreateFontResource(work);
    if (work->type < TRADE_TYPE_IRCDEMO) {
        PokemonTrade_LoadSceneResources(work);
        PokemonTrade_CreateTouchBar(work);
        GFL_NetSetIconScreen(TRUE, work->heapId);
    }
    PokemonTrade3D_AddUnitAndInit(work, 0);
    GFL_BGSystemSetEnabledBGsA(0);
    GFL_BGSystemSetEnabledBGsB(0);
    PokemonTrade_SetState(work, PokemonTrade_StepRestartNetSession);
    return TRUE;
}

static BOOL PokemonTrade_ProcInitWifiClub(GameProc *proc, u32 *state, void *param, void *data) {
    PokemonTradeWork *work = PokemonTrade_CreateWork(proc, 0xc6000);
    return PokemonTrade_Init(proc, state, param, work, TRADE_TYPE_WIFICLUB);
}

static BOOL PokemonTrade_ProcInitIrc(GameProc *proc, u32 *state, void *param, void *data) {
    PokemonTradeWork *work = PokemonTrade_CreateWork(proc, 0xc6000);
    return PokemonTrade_Init(proc, state, param, work, TRADE_TYPE_IRC);
}

static BOOL PokemonTrade_StartRequest1(GameProc *proc, u32 *state, void *param, void *data) {
    PokemonTradeParam *trade = param;
    PokemonTradeWork *work = PokemonTrade_CreateWork(proc, 0xc6000);
    int i;
    for (i = 0; i < 2; i++) {
        work->wantedKind[i] = 0;
        work->wantedLevel[i] = 1;
    }
    work->partnerInfo = GameData_GetPlayerInfoByNetID(trade->gameData, 1 - NetSystem_GetNetId());
    return PokemonTrade_Init(proc, state, trade, work, TRADE_TYPE_UNION);
}

static BOOL PokemonTrade_ProcInitGtsNegotiation(GameProc *proc, u32 *state, void *param, void *data) {
    PokemonTradeParam *trade = param;
    GtsNegotiationParam *negotiation = trade->negotiation;
    PokemonTradeWork *work = PokemonTrade_CreateWork(proc, 0xc6000);
    int i;
    if (negotiation != NULL) {
        if (negotiation->result == GTS_NEGOTIATION_RESULT_ANYONE) {
            for (i = 0; i < 2; i++) {
                work->wantedKind[i] = negotiation->requests[i].kind;
                work->wantedLevel[i] = negotiation->requests[i].level;
            }
        } else {
            for (i = 0; i < 2; i++) {
                work->wantedKind[i] = -1;
                work->wantedLevel[i] = -1;
            }
        }
    }
    return PokemonTrade_Init(proc, state, trade, work, TRADE_TYPE_GTS_NEGOTIATION);
}

static void PokemonTrade_SetupMultiCellSpritePokemon(PokemonTradeDemoParam *demo, PokemonTradeWork *work) {
    MI_CpuCopy8(demo->pkm[0], work->pkm[0], PokemonParty_GetPkmRawSize());
    MI_CpuCopy8(demo->pkm[1], work->pkm[1], PokemonParty_GetPkmRawSize());
    PokemonTrade3D_AddPokemonMultiCellSpritePlain(work, 0, 1, demo->pkm[0], 1);
    PokemonTrade3D_AddPokemonMultiCellSpritePlain(work, 1, 1, demo->pkm[1], 1);
    MultiCellSprite_Hide(!PokemonTrade_IsNegotiationType(work) ? work->multiCellSprite[1] : work->multiCellSprite[0]);
    work->myInfo = demo->myInfo;
    work->partnerInfo = demo->partnerInfo;
    GFL_NetSetIconScreen(FALSE, work->heapId);
    GFL_FadeSet(3, 16, 0, 2);
}

static BOOL PokemonTrade_StartRequest4(GameProc *proc, u32 *state, void *param, void *data) {
    PokemonTradeDemoParam *demo = param;
    PokemonTradeWork *work = PokemonTrade_CreateWork(proc, 0xc6000);
    BOOL ret;
    demo->trade.gameData = demo->gameData;
    ret = PokemonTrade_Init(proc, state, &demo->trade, work, TRADE_TYPE_IRCDEMO);
    PokemonTrade_SetupMultiCellSpritePokemon(demo, work);
    PokemonTrade_SetState(work, PokemonTradeIrcDemo_Start);
    return ret;
}

static BOOL PokemonTrade_StartRequest7(GameProc *proc, u32 *state, void *param, void *data) {
    PokemonTradeDemoParam *demo = param;
    PokemonTradeWork *work = PokemonTrade_CreateWork(proc, 0x96000);
    BOOL ret;
    demo->trade.gameData = demo->gameData;
    ret = PokemonTrade_Init(proc, state, &demo->trade, work, TRADE_TYPE_GTS_WITHDRAW);
    PokemonTrade_SetupMultiCellSpritePokemon(demo, work);
    PokemonTrade_SetState(work, PokemonTradeDemoDown_Start);
    return ret;
}

static BOOL PokemonTrade_StartRequest8(GameProc *proc, u32 *state, void *param, void *data) {
    PokemonTradeDemoParam *demo = param;
    PokemonTradeWork *work = PokemonTrade_CreateWork(proc, 0x96000);
    BOOL ret;
    demo->trade.gameData = demo->gameData;
    ret = PokemonTrade_Init(proc, state, &demo->trade, work, TRADE_TYPE_GTS_TRADE);
    PokemonTrade_SetupMultiCellSpritePokemon(demo, work);
    PokemonTrade_SetState(work, PokemonTradeDemoMiddle_Start);
    return ret;
}

static BOOL PokemonTrade_StartRequest6(GameProc *proc, u32 *state, void *param, void *data) {
    PokemonTradeDemoParam *demo = param;
    PokemonTradeWork *work = PokemonTrade_CreateWork(proc, 0x96000);
    BOOL ret;
    demo->trade.gameData = demo->gameData;
    ret = PokemonTrade_Init(proc, state, &demo->trade, work, TRADE_TYPE_GTS_DEPOSIT);
    PokemonTrade_SetupMultiCellSpritePokemon(demo, work);
    PokemonTrade_SetState(work, PokemonTradeDemoCommon_Start);
    return ret;
}

static BOOL PokemonTrade_ProcMain(GameProc *proc, u32 *state, void *param, void *data) {
    u8 letter, shadow, background;
    int i;
    PokemonTradeWork *work = data;
    BOOL done = TRUE;
    PokemonTradeState step = work->state;
    if (BeaconStatus_IsLocked()) {
        return FALSE;
    }
    if (step != NULL) {
        step(work);
        work->timer++;
        done = FALSE;
        for (i = 0; i < 2; i++) {
            PokemonTradeNegotiation_DrawOfferStatusLabel(work, i, work->statusLabels[i], 0);
        }
    }
    if (work->pendingSideMon != 0 && work->inSummary == 0) {
        PokemonTrade_SetSideMon(work, 1, work->pkm[work->pendingSideMon - 1]);
        work->pendingSideMon = 0;
    }
    PokemonTrade_UpdateBGM(work);
    PokemonTradeNegotiation_TickMarkerTimers(work);
    CellActorSystem_Draw();
    if (work->menu != NULL) {
        AppTaskMenu_Update(work->menu);
    }
    if (work->menuWindow != NULL) {
        AppTaskMenuWindow_Update(work->menuWindow);
    }
    if (work->monAckPending) {
        if (GFL_NetSendCommand(NetHandle_GetOwn(), TRADE_NET_COMMAND_MON_ACK, 0, NULL)) {
            work->monAckPending = 0;
        }
    }
    if (work->tcbEx != NULL) {
        GFL_TextRndGetGlobalColors(&letter, &shadow, &background);
        GFL_TextRndUpdateColorIndexLUT(1, 2, 15);
        GFL_TCBExManagerUpdate(work->tcbEx);
        GFL_TextRndUpdateColorIndexLUT(letter, shadow, background);
        PrintQueue_Main(work->printQueue);
    }
    PokemonTradeNegotiation_TickOfferSlotTimers(work);
    GFL_G3DSystemReset();
    GFL_G3DCameraFlush(work->camera);
    GFL_G3DSystemMtxViewFlush();
    MultiCellSpriteSystem_Update(work->multiCellSpriteSystem);
    MultiCellSpriteSystem_Draw(work->multiCellSpriteSystem);
    PokemonTrade3D_Update3DScene(work);
    GFL_G3DSystemRequestSwapBuffers();
    if (PokemonTrade_IsNetwork(work) && work->netSave == NULL && GFL_NetErrorCheck()) {
        if (work->tradeUnsaved) {
            GFL_NetErrorShowWifi(0x29);
        }
        if (work->http != NULL) {
            NHttpRap_EndRequest(work->http);
            NHttpRap_Destroy(work->http);
            work->http = NULL;
            DWCWrapper_SetErrorFunc(NULL, NULL);
            DWCWrapperCommon_EndSubHeap();
        }
        if (GFL_NetIsWifi()) {
            DWCWrapperCommon_CheckError(1, 1);
        } else if (work->type != TRADE_TYPE_UNION) {
            GFL_NetErrorMarkShown();
        }
        work->param->next = 2;
        PokemonTrade_RestoreBGM(work);
        done = TRUE;
        Wipe_SetScreenCovered(0, 0);
        Wipe_SetScreenCovered(1, 0);
    }
    return done;
}

static BOOL PokemonTrade_ProcExit(GameProc *proc, u32 *state, void *param, void *data) {
    PokemonTradeWork *work = data;
    int type = work->type;
    if (!GFL_WipeIsFinished()) {
        return FALSE;
    }
    GFL_HeapFree(work->savedObjPalette);
    GFL_HeapFree(work->savedBGPalette);
    PokemonTrade2D_DeleteMarkingIcon(&work->infoIcons[0]);
    PokemonTrade2D_DeleteMarkingIcon(&work->infoIcons[1]);
    PokemonTrade2D_DeleteMarkingIcon(&work->infoIcons[2]);
    PokemonTrade2D_ClearSubScreen(work);
    PokemonTrade_DeleteAllResources(work);
    BeaconStatus_DoNothing();
    if (PokemonTrade_IsNetwork(work)) {
        NetCommand_RemoveTable(TRADE_NET_COMMAND_BASE);
    }
    PokemonTrade3D_Delete3DScene(work);
    GFL_HeapFree(work->pkm[0]);
    GFL_HeapFree(work->pkm[1]);
    GFL_TCBRemove(work->vblankTcb);
    PokemonTrade_FreeMons(work, param != NULL);
    PokemonTrade_ExitMultiCellSpriteSystem(work);
    PokemonTrade_ExitDisplay(work);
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
static void PokemonTrade_ClampScrollColumn(PokemonTradeWork *work, BOOL moved) {
    if (moved) {
        int column = PokemonTrade2D_GetScrollColumn(work) + 2;
        if (column >= work->columnCount) {
            column -= work->columnCount;
        }
        if (work->scrollX == sBoxStartX[0]) {
            column = 2;
        } else if (work->scrollX == sBoxStartX[work->boxCount]) {
            column = 0;
            if (work->cursorRow >= 3) {
                work->cursorRow = 2;
            }
        }
        work->cursorColumn = column;
        work->firstColumn = -1;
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
