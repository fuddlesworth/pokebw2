#include "app/party_list/party_list.h"
#include "constants/arc.h"
#include "constants/items.h"
#include "constants/moves.h"
#include "constants/pokemon.h"
#include "constants/sound.h"
#include "constants/species.h"
#include "constants/text_banks.h"
#include "field/event/event_hm_event.h"
#include "field/event/event_one_time_gifts.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/g3d/g3d_particle.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "musical/musical_event.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "pml/pml_evolution.h"
#include "pml/pml_item.h"
#include "pml/pml_pokemon_icon.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_pokemon_regulation.h"
#include "system/join_avenue/join_avenue_data.h"
#include "system/player/player_mail.h"
#include "system/save_data/save_data_bag.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_wipe.h"
#include "system/ui/ui_word_set.h"
#include "system/zone/zone_data.h"
#include "text/system/party_list.h"
#include "wifi/net/net_sync.h"

// The party list's screen: its graphics, the cursor, and what each mode does with the Pokémon picked. The ROM
// doesn't name this file; it is named for the list's system, which pokelist.c's proc runs

// The common touch bar and the party cursor use separate animation resources
enum {
    TOUCHBAR_ANIM_CLOSE = 0,
    TOUCHBAR_ANIM_BACK = 1,
    TOUCHBAR_ANIM_SHORTCUT_OFF = 6,
    TOUCHBAR_ANIM_SHORTCUT_ON = 7,
    TOUCHBAR_ANIM_CLOSE_PRESS = 8,
    TOUCHBAR_ANIM_BACK_PRESS = 9,
};

enum {
    CURSOR_ANIM_FIRST,
    CURSOR_ANIM_OTHER,
    CURSOR_ANIM_SUB_FIRST,
    CURSOR_ANIM_SUB_OTHER,
};

#define TM_INDEX_NONE 0xff

static void PokemonList_UpdateGlow(PokeListWork *wk);
static void PokemonList_VBlank(TCB *tcb, void *data);
static void PokemonList_InitGraphics(PokeListWork *wk);
static void PokemonList_ExitGraphics(PokeListWork *wk);
static void PokemonList_CreateBG(const BGSetup *setup, u8 bg, u8 mode);
static void PokemonList_CreateActors(PokeListWork *wk);
static void PokemonList_FreeActors(PokeListWork *wk);
static void PokemonList_InitText(PokeListWork *wk);
static void PokemonList_ExitText(PokeListWork *wk);
static void PokemonList_LoadResources(PokeListWork *wk);
static void PokemonList_FreeResources(PokeListWork *wk);
static void PokemonList_InitMode(PokeListWork *wk);
static void PokemonList_ShowModeMessage(PokeListWork *wk);
static void PokemonList_SelectPokemon(PokeListWork *wk);
static void PokemonList_OpenMenu(PokeListWork *wk);
static void PokemonList_UpdateSelect(PokeListWork *wk);
static void PokemonList_RefreshCursor(PokeListWork *wk);
static void PokemonList_HandleSelectionInput(PokeListWork *wk);
static void PokemonList_HandleSwapSelection(PokeListWork *wk);
static int PokemonList_CheckFusionPartner(PokeListWork *wk, u8 pos);
static void PokemonList_HandleFusionSelection(PokeListWork *wk);
static void PokemonList_HandleHpShareSelection(PokeListWork *wk);
static void PokemonList_ConfirmBattleTeam(PokeListWork *wk);
static void PokemonList_MoveHeldItem(PokeListWork *wk, PartyPkm *from, PartyPkm *to, u16 item);
static void PokemonList_SwapHeldItems(PokeListWork *wk, PartyPkm *pkmA, PartyPkm *pkmB, u16 itemA, u16 itemB);
static void PokemonList_UpdateSwappedItemForms(PartyPkm *pkmA, PartyPkm *pkmB);
static void PokemonList_ShowItemSwapError(PokeListWork *wk, u32 msgId);
static void PokemonList_HandleItemSwapSelection(PokeListWork *wk);
static void PokemonList_ReadSelectionInput(PokeListWork *wk);
static void PokemonList_HandleConfirmKey(PokeListWork *wk);
static void PokemonList_ReadCursorKeys(PokeListWork *wk);
static void PokemonList_HandleTouch(PokeListWork *wk);
static void PokemonList_ShowCursor(PokeListWork *wk, s32 pos);
static void PokemonList_ShowSubCursor(PokeListWork *wk, s32 pos);
static void PokemonList_UpdateMenu(PokeListWork *wk);
static void PokemonList_BeginMenu(PokeListWork *wk);
static void PokemonList_EndMenu(PokeListWork *wk);
static void PokemonList_DoMenuItem(PokeListWork *wk);
static void PokemonList_WaitMessage(PokeListWork *wk);
static void PokemonList_UpdateSubMenu(PokeListWork *wk);
static void PokemonList_OpenSubMenu(PokeListWork *wk, void (*func)(PokeListWork *wk, u32 item));
static void PokemonList_UpdateSwap(PokeListWork *wk);
static void PokemonList_StartSwap(PokeListWork *wk);
static void PokemonList_EndSwap(PokeListWork *wk);
static void PokemonList_AnswerReplaceMove(PokeListWork *wk, u32 item);
static void PokemonList_AskCancelLearning(PokeListWork *wk);
static void PokemonList_AnswerCancelLearning(PokeListWork *wk, u32 item);
static void PokemonList_AnswerSwapItem(PokeListWork *wk, u32 item);
static void PokemonList_ShareHpEnd(PokeListWork *wk);
static void PokemonList_AnswerTakeMail(PokeListWork *wk, u32 item);
static void PokemonList_AskDeleteMail(PokeListWork *wk);
static void PokemonList_AnswerDeleteMail(PokeListWork *wk, u32 item);
static void PokemonList_SetMove(PokeListWork *wk, PartyPkm *pkm, u8 slot);
static void PokemonList_SubFromBag(PokeListWork *wk, u16 item);
static void PokemonList_AddToBag(PokeListWork *wk, u16 item);
static BOOL PokemonList_HasBattleCancelButton(PokeListWork *wk);
static BOOL PokemonList_HasBackButton(PokeListWork *wk);
static void PokemonList_LearnMove(PokeListWork *wk, PartyPkm *pkm);
static void PokemonList_RaiseFriendship(PokeListWork *wk, PartyPkm *pkm);
static void PokemonList_LearnInSlot(PokeListWork *wk);
static void PokemonList_AskSwapItem(PokeListWork *wk);
static void PokemonList_ShareHpDone(PokeListWork *wk);
static void PokemonList_AskTakeMail(PokeListWork *wk);
static void PokemonList_MessageDoneDemo(PokeListWork *wk);
static void PokemonList_SetHeldItem(PokeListWork *wk, PartyPkm *pkm, u16 item);
static u16 PokemonList_GetBagCount(PokeListWork *wk, u16 item);

// BG 0's setup, which PokemonList_CreateBG0 builds, again after plist_demo.c's 3D demo. The other BGs' setups are
// statics of PokemonList_InitGraphics; this one is declared ahead of them, and its place there sets its place in
// .rodata
static const BGSetup sBG0Setup = { 0, 0, 0x800, 0, 1, GX_BG_COLORMODE_16, 0xf, 6, 0x8000, 0, 0, 0, 0 };

// The moves outside battle, by the index of their check in CheckAllowHMEvent
static const u16 sHMMoves[] = {
    MOVE_CUT, MOVE_SURF,        MOVE_WATERFALL, MOVE_STRENGTH, MOVE_FLY,        MOVE_FLASH,      MOVE_TELEPORT,
    MOVE_DIG, MOVE_SWEET_SCENT, MOVE_CHATTER,   MOVE_DIVE,     MOVE_MILK_DRINK, MOVE_SOFTBOILED,
};

BOOL PokemonList_Init(PokeListWork *wk) {
    u8 count = PokemonParty_GetPkmCount(wk->param->party);
    u8 i;

    wk->touch = GCTX_HIDIsUsingTouch();
    wk->menuItem = PARTY_LIST_MENU_NONE;
    wk->state = PARTY_LIST_STATE_FADE_IN;
    wk->subState = PARTY_LIST_SUBSTATE_INIT;
    wk->cursorPos = 0;
    wk->pkm = NULL;
    wk->selectPosition = PARTY_LIST_CURSOR_NONE;
    wk->selectPosition2 = PARTY_LIST_CURSOR_NONE;
    wk->showCloseAndShortcut = FALSE;
    wk->glowPaused = FALSE;
    wk->enteredCount = 0;
    wk->flashTimer = 0;
    wk->glowAngle = 0;
    wk->unk114 = 0;
    wk->waitTimer = 0;
    wk->hpDoneFunction = NULL;
    wk->statsWindow = NULL;
    wk->pressedButton = NULL;
    wk->buttons[0] = NULL;
    wk->buttons[1] = NULL;
    wk->decided = FALSE;
    wk->demo = PARTY_LIST_DEMO_NONE;
    wk->timeUp = FALSE;
    wk->syncOnTimeUp = FALSE;
    wk->param->forceExit = FALSE;
    wk->allowEggs = TRUE;
    wk->playHealSe = FALSE;
    for (i = 0; i < PARTY_LIST_CELL_RESOURCE_COUNT; i++) {
        wk->clResources[i] = CELL_RESOURCE_NONE;
    }
    wk->wasMusicalMode = wk->param->mode == PARTY_LIST_MODE_MUSICAL ? TRUE : FALSE;
    wk->wasEggPromptMode = wk->param->mode == PARTY_LIST_MODE_SELECT_EGG_PROMPT ? TRUE : FALSE;
    if (wk->param->mode == PARTY_LIST_MODE_MOVE_TUTOR) {
        wk->param->mode = PARTY_LIST_MODE_SELECT;
        wk->wasTutorMode = TRUE;
    } else {
        wk->wasTutorMode = FALSE;
    }
    if (wk->param->mode == PARTY_LIST_MODE_NETWORK_TEAM) {
        wk->param->mode = PARTY_LIST_MODE_BATTLE_TEAM;
        wk->wasNetworkTeamMode = TRUE;
    } else {
        wk->wasNetworkTeamMode = FALSE;
    }
    if (wk->param->mode == PARTY_LIST_MODE_TEACH_TM && wk->param->move == 0) {
        wk->param->move = PML_ItemGetTMMoveID(wk->param->item);
    }
    PokemonList_InitGraphics(wk);
    PokemonList_LoadResources(wk);
    PokemonList_InitText(wk);
    for (i = 0; i < PARTY_LIST_PLATE_COUNT; i++) {
        if (i < count) {
            PartyPkm *pkm = PokemonParty_GetPkm(wk->param->party, i);

            wk->plates[i] = PokemonListPlate_Create(wk, i, pkm);
        } else {
            wk->plates[i] = PokemonListPlate_CreateEmpty(wk, i);
        }
        if (PokemonListPlate_GetEntry(wk->plates[i]) <= 5) {
            wk->enteredCount++;
        }
    }
    wk->taskMenuResource = AppTaskMenuResource_Create(0, 1, wk->font, wk->printQueue, wk->heapId);
    PokemonList_CreateActors(wk);
    if (PokemonList_IsBattle(wk) == TRUE) {
        PokemonListBattle_Init(wk);
    }
    wk->vblankTask = GFL_VBlankTCBAdd(PokemonList_VBlank, wk, 8);
    wk->message = PokemonListMessage_Create(wk);
    wk->menu = PokemonListMenu_Create(wk);
    PokemonList_InitMode(wk);
    GFL_BGSystemQueueScriptLoad(3);
    GFL_BGSystemQueueScriptLoad(2);
    GFL_BGSystemQueueScriptLoad(7);
    GFL_NetSetIconScreen(TRUE, wk->heapId);
    return TRUE;
}

BOOL PokemonList_Exit(PokeListWork *wk) {
    u8 i;

    GFL_TCBRemove(wk->vblankTask);
    if (PokemonList_IsBattle(wk) == TRUE) {
        PokemonListMenu_FreeButton(wk->buttons[0]);
        PokemonListMenu_FreeButton(wk->buttons[1]);
        wk->buttons[0] = NULL;
        wk->buttons[1] = NULL;
    }
    PokemonListMenu_Free(wk, wk->menu);
    PokemonListMessage_Free(wk, wk->message);
    if (wk->statsWindow != NULL) {
        BmpWindow_Free(wk->statsWindow);
    }
    for (i = 0; i < PARTY_LIST_PLATE_COUNT; i++) {
        PokemonListPlate_Free(wk, wk->plates[i]);
    }
    AppTaskMenuResource_Free(wk->taskMenuResource);
    PokemonList_ExitText(wk);
    if (PokemonList_IsBattle(wk) == TRUE) {
        PokemonListBattle_Exit(wk);
    }
    PokemonList_FreeActors(wk);
    PokemonList_FreeResources(wk);
    PokemonList_ExitGraphics(wk);
    if (wk->wasTutorMode == TRUE) {
        wk->param->mode = PARTY_LIST_MODE_MOVE_TUTOR;
    }
    if (wk->wasMusicalMode == TRUE) {
        wk->param->mode = PARTY_LIST_MODE_MUSICAL;
    }
    if (wk->wasEggPromptMode == TRUE) {
        wk->param->mode = PARTY_LIST_MODE_SELECT_EGG_PROMPT;
    }
    if (wk->wasNetworkTeamMode == TRUE) {
        wk->param->mode = PARTY_LIST_MODE_NETWORK_TEAM;
    }
    GCTX_HIDSetUsingTouch(wk->touch);
    return TRUE;
}

BOOL PokemonList_Main(PokeListWork *wk) {
    u8 i;

    switch (wk->state) {
    case PARTY_LIST_STATE_FADE_IN:
        GFL_WipeSet(WIPE_MODE_SUB_FIRST, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, WIPE_COLOR_BLACK, 6, 1, wk->heapId);
        wk->state = PARTY_LIST_STATE_WAIT_WIPE;
        break;
    case PARTY_LIST_STATE_WAIT_WIPE:
        if (GFL_WipeIsFinished() == TRUE) {
            wk->state = wk->nextState;
        }
        break;
    case PARTY_LIST_STATE_SELECT:
    case PARTY_LIST_STATE_SELECT_SWAP:
    case PARTY_LIST_STATE_SELECT_HP_SHARE:
    case PARTY_LIST_STATE_SELECT_ITEM_SWAP:
    case PARTY_LIST_STATE_SELECT_FUSION:
        PokemonList_UpdateSelect(wk);
        break;
    case PARTY_LIST_STATE_SWAP:
        PokemonList_UpdateSwap(wk);
        break;
    case PARTY_LIST_STATE_MENU:
        PokemonList_UpdateMenu(wk);
        break;
    case PARTY_LIST_STATE_MESSAGE:
        PokemonList_WaitMessage(wk);
        break;
    case PARTY_LIST_STATE_IDLE:
        break;
    case PARTY_LIST_STATE_SUBMENU:
        PokemonList_UpdateSubMenu(wk);
        break;
    case PARTY_LIST_STATE_HP_CHANGE_START:
        PokemonListPlate_StartHpChange(wk, wk->plates[wk->cursorPos]);
        if (wk->playHealSe == TRUE) {
            wk->playHealSe = FALSE;
            GFL_SoundSEPlay(SEQ_SE_RECOVERY);
        }
        wk->state = PARTY_LIST_STATE_HP_CHANGE;
        // fallthrough
    case PARTY_LIST_STATE_HP_CHANGE:
        if (PokemonListPlate_UpdateHpChange(wk, wk->plates[wk->cursorPos]) == TRUE) {
            if (wk->hpDoneFunction != NULL) {
                wk->hpDoneFunction(wk);
            } else {
                wk->state = PARTY_LIST_STATE_EXIT_WAIT_WIPE;
            }
        }
        break;
    case PARTY_LIST_STATE_WAIT_TEAM_BUTTON:
        wk->waitTimer++;
        if (wk->waitTimer > 16) {
            PokemonListMenu_SetButtonPressed(wk->buttons[0], 0);
            if (wk->wasNetworkTeamMode == TRUE) {
                // Overlay 164's sync takes the parameters as its work
                if (NetSync_Send((NetSyncWork *)wk->param, 0, 0) == TRUE) {
                    wk->state = PARTY_LIST_STATE_SYNC_START;
                    PokemonListMenu_FreeButton(wk->buttons[0]);
                    PokemonListMenu_FreeButton(wk->buttons[1]);
                    wk->buttons[0] = NULL;
                    wk->buttons[1] = NULL;
                    PokemonListMessage_Open(wk, wk->message, PARTY_LIST_MESSAGE_WINDOW_SHORT);
                    PokemonListMessage_Print(wk, wk->message, PartyList_Text_CommunicatingPleaseWait);
                    PokemonListMessage_ShowWaitIcon(wk, wk->message);
                }
            } else {
                wk->state = PARTY_LIST_STATE_EXIT_WAIT_BUTTON;
            }
        }
        break;
    case PARTY_LIST_STATE_LEVEL_UP:
        PokemonList_UpdateLevelUp(wk);
        break;
    case PARTY_LIST_STATE_DEMO_START:
        PokemonListDemo_Start(wk);
        break;
    case PARTY_LIST_STATE_DEMO_UPDATE:
        PokemonListDemo_Update(wk);
        break;
    case PARTY_LIST_STATE_DEMO_END:
        PokemonListDemo_End(wk);
        break;
    case PARTY_LIST_STATE_SYNC_START:
        NetSync_StartTiming((u32)wk->param, 2);
        wk->state = PARTY_LIST_STATE_SYNC_WAIT;
        break;
    case PARTY_LIST_STATE_SYNC_WAIT:
        if (NetSync_IsTimingDone((NetSyncWork *)wk->param, 2) == TRUE) {
            wk->state = PARTY_LIST_STATE_EXIT_WAIT_BUTTON;
        }
        break;
    case PARTY_LIST_STATE_EXIT_FADE:
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, wk->heapId);
        wk->state = PARTY_LIST_STATE_EXIT_WAIT_WIPE;
        break;
    case PARTY_LIST_STATE_EXIT_WAIT_BUTTON:
        if (wk->pressedButton == NULL || CellActor_IsAnimActive(wk->pressedButton) == FALSE) {
            GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, wk->heapId);
            wk->state = PARTY_LIST_STATE_EXIT_WAIT_WIPE;
        }
        break;
    case PARTY_LIST_STATE_EXIT_WAIT_WIPE:
        if (GFL_WipeIsFinished() == TRUE) {
            return TRUE;
        }
        break;
    }
    for (i = 0; i < PARTY_LIST_PLATE_COUNT; i++) {
        PokemonListPlate_Update(wk, wk->plates[i]);
    }
    PokemonListMessage_Update(wk, wk->message);
    PokemonList_UpdateGlow(wk);
    if (PokemonList_IsBattle(wk) == TRUE) {
        PokemonListBattle_Update(wk);
        PokemonListMenu_UpdateButton(wk->buttons[0]);
        PokemonListMenu_UpdateButton(wk->buttons[1]);
    }
    PrintQueue_Main(wk->printQueue);
    CellActorSystem_Draw();
    return FALSE;
}

// Blends the plates' palettes toward white while a plate flashes, and makes the cursor's plate glow
static void PokemonList_UpdateGlow(PokeListWork *wk) {
    MIi_CpuCopy16(wk->baseColors, wk->colors, sizeof(wk->colors));
    if (wk->flashTimer != 0) {
        u8 level;
        u8 i;
        u8 j;

        wk->flashTimer--;
        level = wk->flashTimer;
        if (level > 6) {
            level = 12 - level;
        }
        for (i = 0; i < 3; i++) {
            for (j = 0; j < 16; j++) {
                if (j < 2 || j > 4) {
                    u16 color = wk->baseColors[i][j];
                    u8 g = (color & 0x3e0) >> 5;
                    u8 b = (color & 0x7c00) >> 10;
                    u8 r = color & 0x1f;

                    r = r + level * 2 > 31 ? 31 : r + level * 2;
                    g = g + level * 2 > 31 ? 31 : g + level * 2;
                    b = b + level * 2 > 31 ? 31 : b + level * 2;
                    wk->colors[i][j] = GX_RGB(r, g, b);
                }
            }
        }
    }
    {
        // The glow angle's step. Its reads are folded, but a function's static constant stays in .rodata
        static const u16 angleStep = 0x400;
        u16 glowColors[3] = { 0x7ff4, 0x7fff, 0x7be9 };
        u16 baseColors[3] = { 0x4a0a, 0x5ef7, 0x4140 };
        u8 i;
        u8 j;
        fx32 ratio;

        if (wk->glowPaused == FALSE) {
            if (wk->glowAngle + angleStep >= 0x10000) {
                wk->glowAngle = wk->glowAngle + angleStep - 0x10000;
            } else {
                wk->glowAngle = wk->glowAngle + angleStep;
            }
        } else {
            wk->glowAngle = 0xc000;
        }
        ratio = (FX_SinIdx(wk->glowAngle) + FX32_ONE) / 2;
        for (i = 0; i < 3; i++) {
            for (j = 0; j < 3; j++) {
                u16 glow = glowColors[j];
                u16 base = baseColors[j];
                u8 glowR = glow & 0x1f;
                u8 glowG = (glow & 0x3e0) >> 5;
                u8 glowB = (glow & 0x7c00) >> 10;
                u8 baseR = base & 0x1f;
                u8 baseG = (base & 0x3e0) >> 5;
                u8 baseB = (base & 0x7c00) >> 10;
                s8 dr = (baseR - glowR) * ratio >> FX32_SHIFT;
                s8 dg = (baseG - glowG) * ratio >> FX32_SHIFT;
                s8 db = (baseB - glowB) * ratio >> FX32_SHIFT;
                u8 r = MATH_CLAMP(glowR + dr, 0, 31);
                u8 g = MATH_CLAMP(glowG + dg, 0, 31);
                u8 b = MATH_CLAMP(glowB + db, 0, 31);

                wk->colors[i][2 + j] = GX_RGB(r, g, b);
            }
        }
    }
    NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_BG_PLTT_MAIN, 0xc0, wk->colors, sizeof(wk->colors));
}

static void PokemonList_VBlank(TCB *tcb, void *data) {
    PokeListWork *wk = data;

    if (wk->glowPaused == TRUE) {
        GX_SetVisibleWnd(GX_WNDMASK_W0);
    } else {
        GX_SetVisibleWnd(GX_WNDMASK_NONE);
    }
    CellActorSystem_VBlank();
}

static void PokemonList_InitGraphics(PokeListWork *wk) {
    static const BGSystemLCDConfig sLCDConfig = { 1, 0, 0, 0 };
    static const BGSetup sBG1Setup = { 0, 0, 0x1000, 0, 3, GX_BG_COLORMODE_16, 0xa, 2, 0x8000, 0, 1, 0, 0 };
    static const BGSetup sBG2Setup = { 0, 0, 0x1000, 0, 3, GX_BG_COLORMODE_16, 0xc, 4, 0x8000, 0, 2, 1, 0 };
    static const BGSetup sBG3Setup = { 0, 0, 0x800, 0, 1, GX_BG_COLORMODE_16, 0xe, 0, 0x5000, 1, 3, 0, 0 };
    static const BGSetup sBG4Setup = { 0, 0, 0x800, 0, 1, GX_BG_COLORMODE_16, 0xf, 6, 0x8000, 1, 0, 0, 0 };
    static const BGSetup sBG5Setup = { 0, 0, 0x800, 0, 1, GX_BG_COLORMODE_16, 0xe, 4, 0x8000, 1, 1, 0, 0 };
    static const BGSetup sBG6Setup = { 0, 0, 0x800, 0, 1, GX_BG_COLORMODE_16, 0xd, 2, 0x8000, 1, 2, 0, 0 };
    static const BGSetup sBG7Setup = { 0, 0, 0x800, 0, 1, GX_BG_COLORMODE_16, 0xc, 0, 0x6000, 1, 3, 0, 0 };
    BGSystemVRAMConfig vramConfig = {
        GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
        GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_NONE,        GX_VRAM_SUB_OBJEXTPLTT_NONE,
        GX_VRAM_TEX_0_D,   GX_VRAM_TEXPLTT_0_F,     GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_128K,
    };
    CellActorSystemSetup cellActorSetup;

    if (PokemonList_IsBattle(wk) == TRUE) {
        vramConfig.objSub = GX_VRAM_SUB_OBJ_128_D;
        vramConfig.texture = GX_VRAM_TEX_NONE;
    } else {
        vramConfig.objSub = GX_VRAM_SUB_OBJ_16_I;
    }
    GFL_BGSystemDisableAllA();
    GFL_BGSystemDisableAllB();
    GX_SetVisiblePlane(0);
    GXS_SetVisiblePlane(0);
    Wipe_SetScreenCovered(0, 0);
    Wipe_SetScreenCovered(1, 0);
    Wipe_HideWindows(0);
    Wipe_HideWindows(1);
    GX_SetDispSelect(GX_DISP_SELECT_SUB_MAIN);
    GFL_BGSystemSetVRAMBanks(&vramConfig);
    GFL_BGSystemCreate(wk->heapId);
    BmpWindow_InitAllocator(wk->heapId);
    GFL_BGSystemSetLCDConfig(&sLCDConfig);
    PokemonList_CreateBG(&sBG3Setup, 3, 0);
    PokemonList_CreateBG(&sBG2Setup, 2, 0);
    PokemonList_CreateBG(&sBG1Setup, 1, 0);
    PokemonList_CreateBG(&sBG7Setup, 7, 0);
    PokemonList_CreateBG(&sBG6Setup, 6, 0);
    PokemonList_CreateBG(&sBG5Setup, 5, 0);
    PokemonList_CreateBG(&sBG4Setup, 4, 0);
    PokemonList_CreateBG0(wk);
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_PLANEMASK_BG2 | GX_PLANEMASK_OBJ, GX_PLANEMASK_BG3, 16, 10);
    G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, GX_PLANEMASK_BG2, GX_PLANEMASK_BG3, 16, 10);
    GFL_BGSystemMoveBG(2, BG_MOVE_SET_X, 128);
    GFL_BGSystemMoveBG(1, BG_MOVE_SET_X, 128);
    cellActorSetup = gCellActorSystemSetupSplitScreens;
    CellActorSystem_Create(&cellActorSetup, &vramConfig, wk->heapId);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
    NNS_GfdClearVramTransferManagerTask();
}

void PokemonList_CreateBG0(PokeListWork *wk) {
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BG0_AS_2D);
    PokemonList_CreateBG(&sBG0Setup, 0, 0);
}

void PokemonList_Init3D(PokeListWork *wk) {
    static const VecFx32 sCameraPos = { 0, 0, FX32_CONST(128) };
    static const VecFx32 sCameraUp = { 0, FX32_ONE, 0 };
    static const VecFx32 sCameraTarget = { 0, 0, 0 };
    // Nothing reads it, but the original's .rodata has these 16 zero bytes after the LCD config. Its type and name are
    // a guess: the eight colors that G3X_SetEdgeColorTable takes, for the edge marking turned on below
    static const GXRgb sEdgeColors[8] = { 0 };

    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BG0_AS_3D);
    GFL_G3DSystemCreate(FALSE, 1, FALSE, 1, 0, wk->heapId, NULL);
    G2_SetBG0Priority(0);
    G3X_EdgeMarking(TRUE);
    G3X_AntiAlias(TRUE);
    G3X_AlphaBlend(TRUE);
    wk->camera = GFL_G3DCameraCreate(G3DCAM_PROJECTION_ORTHO, 0, 0x50d7, 0, 0x6bca, FX32_ONE, FX32_CONST(128), 0,
                                     &sCameraPos, &sCameraUp, &sCameraTarget, wk->heapId);
    GFL_G3DCameraFlush(wk->camera);
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_PLANEMASK_BG2,
                       GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ, 16, 10);
    Particle_Init(wk->heapId);
}

static void PokemonList_ExitGraphics(PokeListWork *wk) {
    NNS_GfdClearVramTransferManagerTask();
    CellActorSystem_Delete();
    PokemonList_ReleaseBG0(wk);
    GFL_BGSystemReleaseBG(3);
    GFL_BGSystemReleaseBG(2);
    GFL_BGSystemReleaseBG(1);
    GFL_BGSystemReleaseBG(7);
    GFL_BGSystemReleaseBG(6);
    GFL_BGSystemReleaseBG(5);
    GFL_BGSystemReleaseBG(4);
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
}

void PokemonList_ReleaseBG0(PokeListWork *wk) {
    GFL_BGSystemReleaseBG(0);
}

void PokemonList_Exit3D(PokeListWork *wk) {
    Particle_Free();
    GFL_G3DCameraFree(wk->camera);
    GFL_G3DSystemFree();
    GFL_BGSystemReleaseBG(0);
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_PLANEMASK_BG2 | GX_PLANEMASK_OBJ, GX_PLANEMASK_BG3, 16, 10);
}

static void PokemonList_CreateBG(const BGSetup *setup, u8 bg, u8 mode) {
    GFL_BGSystemCreateBG(bg, setup, mode);
    GFL_BGSystemSetBGEnabled(bg, TRUE);
    GFL_BGSystemClearBG(bg);
    GFL_BGSystemLoadScript(bg);
}

static void PokemonList_CreateActors(PokeListWork *wk) {
    CellActorSetup cursorSetup;
    CellActorSetup setup;

    wk->actorUnit = CellActorUnit_Create(10, 8, wk->heapId);
    CellActorUnit_UseSystemRenderer(wk->actorUnit);
    cursorSetup.x = 0;
    cursorSetup.y = 0;
    cursorSetup.sequence = CURSOR_ANIM_FIRST;
    cursorSetup.priority = 10;
    cursorSetup.bgPriority = 3;
    wk->cursor =
        CellActor_Create(wk->actorUnit, wk->clResources[CELL_RESOURCE_CHAR(0)], wk->clResources[CELL_RESOURCE_PLTT(0)],
                         wk->clResources[CELL_RESOURCE_CELL(0)], &cursorSetup, 0, wk->heapId);
    wk->subCursor =
        CellActor_Create(wk->actorUnit, wk->clResources[CELL_RESOURCE_CHAR(0)], wk->clResources[CELL_RESOURCE_PLTT(0)],
                         wk->clResources[CELL_RESOURCE_CELL(0)], &cursorSetup, 0, wk->heapId);
    CellActor_SetAutoAnim(wk->cursor, TRUE);
    CellActor_SetAutoAnim(wk->subCursor, TRUE);
    CellActor_SetVisible(wk->cursor, FALSE);
    CellActor_SetVisible(wk->subCursor, FALSE);
    setup.x = 224;
    setup.y = 168;
    setup.sequence = TOUCHBAR_ANIM_BACK;
    setup.priority = 0;
    setup.bgPriority = 0;
    wk->backButton =
        CellActor_Create(wk->actorUnit, wk->clResources[CELL_RESOURCE_CHAR(2)], wk->clResources[CELL_RESOURCE_PLTT(1)],
                         wk->clResources[CELL_RESOURCE_CELL(2)], &setup, 0, wk->heapId);
    CellActor_SetAutoAnim(wk->backButton, TRUE);
    setup.x = 204;
    setup.sequence = TOUCHBAR_ANIM_CLOSE;
    wk->closeButton =
        CellActor_Create(wk->actorUnit, wk->clResources[CELL_RESOURCE_CHAR(2)], wk->clResources[CELL_RESOURCE_PLTT(1)],
                         wk->clResources[CELL_RESOURCE_CELL(2)], &setup, 0, wk->heapId);
    CellActor_SetAutoAnim(wk->closeButton, TRUE);
    setup.y = 172;
    setup.x = 184;
    setup.sequence = TOUCHBAR_ANIM_SHORTCUT_OFF;
    wk->shortcutMark =
        CellActor_Create(wk->actorUnit, wk->clResources[CELL_RESOURCE_CHAR(2)], wk->clResources[CELL_RESOURCE_PLTT(1)],
                         wk->clResources[CELL_RESOURCE_CELL(2)], &setup, 0, wk->heapId);
    CellActor_SetAutoAnim(wk->shortcutMark, TRUE);
}

static void PokemonList_FreeActors(PokeListWork *wk) {
    CellActor_Delete(wk->backButton);
    CellActor_Delete(wk->closeButton);
    CellActor_Delete(wk->shortcutMark);
    CellActor_Delete(wk->cursor);
    CellActor_Delete(wk->subCursor);
    CellActorUnit_Delete(wk->actorUnit);
}

static void PokemonList_InitText(PokeListWork *wk) {
    wk->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, wk->heapId);
    wk->smallFont = GFL_FontCreate(ARCID_FONT, 3, 0, FALSE, wk->heapId);
    wk->msgData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_PARTY_LIST, wk->heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 0, 0x1c0, 0x20, wk->heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 4, 0x1c0, 0x20, wk->heapId);
    wk->printQueue = PrintQueue_Create(0x1800, wk->heapId);
    GFL_TextRndResetColorIndexLUT();
}

static void PokemonList_ExitText(PokeListWork *wk) {
    PrintQueue_Clear(wk->printQueue);
    PrintQueue_Free(wk->printQueue);
    GFL_MessageDataFree(wk->msgData);
    GFL_FontFree(wk->smallFont);
    GFL_FontFree(wk->font);
}

static void PokemonList_LoadResources(PokeListWork *wk) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_PLIST, wk->heapId);
    ArcTool *iconArc;
    ArcTool *commonArc;

    GFL_G2DIOLoadArcNCLRDefault(arc, 6, 0, 0, 0, wk->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 0, 0, 0x1a0, 0x20, wk->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 0xf, 3, 0, 0, FALSE, wk->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 0x14, 3, 0, 0, FALSE, wk->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 0xc, 2, 0, 0, FALSE, wk->heapId);
    wk->plateScreenFile = GFL_G2DIOReadNSCRArc(arc, 0x12, FALSE, &wk->plateScreen, wk->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 5, 4, 0, 0, wk->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 0xe, 7, 0, 0, FALSE, wk->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 0x13, 7, 0, 0, FALSE, wk->heapId);
    wk->clResources[CELL_RESOURCE_PLTT(0)] = CellActorSystem_LoadPlttRange(arc, 4, 0, 0, 0, 3, wk->heapId);
    wk->clResources[CELL_RESOURCE_CHAR(0)] = CellActorSystem_LoadChars(arc, 0xb, FALSE, 0, wk->heapId);
    wk->clResources[CELL_RESOURCE_CHAR(1)] = CellActorSystem_LoadChars(arc, 8, FALSE, 0, wk->heapId);
    wk->clResources[CELL_RESOURCE_CELL(0)] = CellActorSystem_LoadCellAnims(arc, 0x17, 0x1a, wk->heapId);
    wk->clResources[CELL_RESOURCE_CELL(1)] = CellActorSystem_LoadCellAnims(arc, 0x16, 0x19, wk->heapId);
    GFL_ArcToolFree(arc);

    iconArc = GFL_ArcSystemCreateFileHandle(ARCID_POKEICON, wk->heapId);
    wk->clResources[CELL_RESOURCE_PLTT(6)] =
        CellActorSystem_LoadPlttEx(iconArc, PokemonIcon_GetPaletteFile(), 0, 0xc0, wk->heapId);
    wk->clResources[CELL_RESOURCE_CELL(7)] =
        CellActorSystem_LoadCellAnims(iconArc, PokemonIcon_GetCellFile_Main(), getOBJTileMapping_MainEng(), wk->heapId);
    GFL_ArcToolFree(iconArc);

    commonArc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), wk->heapId);
    // BUG: The BG of the common bar is loaded from the closed handle of the first archive, rather than the common
    // archive's, which works as long as the handle's memory is given to the new handle
#ifdef BUGFIX
    GFL_G2DIOLoadArcNCLRDefault(commonArc, AppMenuCommon_GetBarBgPaletteFile(), 0, 0x160, 0x20, wk->heapId);
    GFL_BGSystemLoadArcNCGRStatic(commonArc, AppMenuCommon_GetBarBgCharFile(), 1, 0, 0, FALSE, wk->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(commonArc, AppMenuCommon_GetStatusExtraFileId(), 1, 0, 0, FALSE,
                                              wk->heapId);
#else
    GFL_G2DIOLoadArcNCLRDefault(arc, AppMenuCommon_GetBarBgPaletteFile(), 0, 0x160, 0x20, wk->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, AppMenuCommon_GetBarBgCharFile(), 1, 0, 0, FALSE, wk->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, AppMenuCommon_GetStatusExtraFileId(), 1, 0, 0, FALSE, wk->heapId);
#endif
    GFL_BGSystemSetScriptPaletteNumber(1, 0, 0, 0x40, 0x20, 0xb);
    wk->clResources[CELL_RESOURCE_PLTT(5)] =
        CellActorSystem_LoadPlttRange(commonArc, AppMenuCommon_GetHpBarPaletteFile(), 0, 0xa0, 0, 1, wk->heapId);
    wk->clResources[CELL_RESOURCE_CHAR(6)] =
        CellActorSystem_LoadChars(commonArc, AppMenuCommon_GetHpBarCharFile(2), FALSE, 0, wk->heapId);
    wk->clResources[CELL_RESOURCE_CELL(6)] = CellActorSystem_LoadCellAnims(
        commonArc, AppMenuCommon_GetHpBarCellFile(2), AppMenuCommon_GetHpBarAnimFile(2), wk->heapId);
    wk->clResources[CELL_RESOURCE_PLTT(1)] =
        CellActorSystem_LoadPlttRange(commonArc, AppMenuCommon_GetTouchBarPaletteFile(), 0, 0x120, 0, 3, wk->heapId);
    wk->clResources[CELL_RESOURCE_CHAR(2)] =
        CellActorSystem_LoadChars(commonArc, AppMenuCommon_GetTouchBarCharFile(), FALSE, 0, wk->heapId);
    wk->clResources[CELL_RESOURCE_CELL(2)] = CellActorSystem_LoadCellAnims(
        commonArc, AppMenuCommon_GetTouchBarCellFile(2), AppMenuCommon_GetTouchBarAnimFile(2), wk->heapId);
    wk->clResources[CELL_RESOURCE_PLTT(2)] =
        CellActorSystem_LoadPlttRange(commonArc, AppMenuCommon_GetItemIconPaletteFile(), 0, 0x60, 0, 1, wk->heapId);
    wk->clResources[CELL_RESOURCE_CHAR(3)] =
        CellActorSystem_LoadChars(commonArc, AppMenuCommon_GetItemIconCharFile(), FALSE, 0, wk->heapId);
    wk->clResources[CELL_RESOURCE_CELL(3)] = CellActorSystem_LoadCellAnims(
        commonArc, AppMenuCommon_GetItemIconCellFile(2), AppMenuCommon_GetItemIconAnimFile(2), wk->heapId);
    wk->clResources[CELL_RESOURCE_PLTT(4)] =
        CellActorSystem_LoadPlttRange(commonArc, AppMenuCommon_GetStatusIconPaletteFile(), 0, 0x80, 0, 1, wk->heapId);
    wk->clResources[CELL_RESOURCE_CHAR(5)] =
        CellActorSystem_LoadChars(commonArc, AppMenuCommon_GetStatusIconCharFile(), FALSE, 0, wk->heapId);
    wk->clResources[CELL_RESOURCE_CELL(5)] = CellActorSystem_LoadCellAnims(
        commonArc, AppMenuCommon_GetStatusIconCellFile(2), AppMenuCommon_GetStatusIconAnimFile(2), wk->heapId);
    GFL_ArcToolFree(commonArc);
    MIi_CpuCopy16((void *)(HW_BG_PLTT + 0xc0), wk->baseColors, sizeof(wk->baseColors));
}

static void PokemonList_FreeResources(PokeListWork *wk) {
    u8 i;

    GFL_HeapFree(wk->plateScreenFile);
    for (i = 0; i < CELL_RESOURCE_PLTT_COUNT; i++) {
        if (wk->clResources[i] != CELL_RESOURCE_NONE) {
            CellActorSystem_FreePltt(wk->clResources[i]);
        }
    }
    for (i = CELL_RESOURCE_CHAR(0); i < CELL_RESOURCE_CHAR(CELL_RESOURCE_CHAR_COUNT); i++) {
        if (wk->clResources[i] != CELL_RESOURCE_NONE) {
            CellActorSystem_FreeChars(wk->clResources[i]);
        }
    }
    for (i = CELL_RESOURCE_CELL(0); i < CELL_RESOURCE_CELL(CELL_RESOURCE_CELL_COUNT); i++) {
        if (wk->clResources[i] != CELL_RESOURCE_NONE) {
            CellActorSystem_FreeCellAnims(wk->clResources[i]);
        }
    }
}

static void PokemonList_InitMode(PokeListWork *wk) {
    switch (wk->param->mode) {
    case PARTY_LIST_MODE_BATTLE_TEAM:
        wk->buttons[0] = PokemonListMenu_CreateButton(wk, wk->menu, PartyList_Text_Confirm, 22, 21, 0);
        PokemonList_ShowModeMessage(wk);
        wk->nextState = PARTY_LIST_STATE_SELECT;
        break;
    case PARTY_LIST_MODE_BATTLE_TEAM_CANCEL:
    case PARTY_LIST_MODE_BATTLE_INSTITUTE:
        wk->buttons[0] = PokemonListMenu_CreateButton(wk, wk->menu, PartyList_Text_Confirm, 12, 21, 0);
        wk->buttons[1] = PokemonListMenu_CreateButton(wk, wk->menu, PartyList_Text_Cancel, 22, 21, 1);
        PokemonList_ShowModeMessage(wk);
        wk->nextState = PARTY_LIST_STATE_SELECT;
        break;
    case PARTY_LIST_MODE_FIELD:
    case PARTY_LIST_MODE_TEACH_TM:
    case PARTY_LIST_MODE_GIVE_ITEM:
    case PARTY_LIST_MODE_GIVE_MAIL:
    case PARTY_LIST_MODE_EVOLUTION_ITEM:
    case PARTY_LIST_MODE_DAY_CARE:
    case PARTY_LIST_MODE_SELECT_EGG:
    case PARTY_LIST_MODE_MUSICAL:
    case PARTY_LIST_MODE_SELECT_EGG_PROMPT:
        PokemonList_ShowModeMessage(wk);
        wk->nextState = PARTY_LIST_STATE_SELECT;
        break;
    case PARTY_LIST_MODE_SELECT:
        wk->showCloseAndShortcut = FALSE;
        PokemonList_ShowModeMessage(wk);
        wk->nextState = PARTY_LIST_STATE_SELECT;
        break;
    case PARTY_LIST_MODE_USE_ITEM:
        if (PokemonList_IsItemForParty(wk, wk->param->item) == TRUE) {
            s32 pos = PokemonList_FindItemTarget(wk);

            if (pos != -1) {
                wk->cursorPos = pos;
                wk->pkm = PokemonParty_GetPkm(wk->param->party, pos);
                PokemonList_ShowItemResult(wk, 0);
                StatusRecover_UseItem(wk->pkm, wk->param->item, 0, wk->param->zoneId, wk->heapId);
                PokemonListPlate_Redraw(wk, wk->plates[wk->cursorPos]);
                wk->playHealSe = TRUE;
                wk->nextState = wk->state;
                wk->state = PARTY_LIST_STATE_FADE_IN;
                PokemonList_SubFromBag(wk, wk->param->item);
            } else {
                PokemonList_ShowItemUselessExit(wk);
                wk->nextState = wk->state;
                wk->state = PARTY_LIST_STATE_FADE_IN;
            }
        } else if (PokemonList_GetBagCount(wk, wk->param->item)) {
            PokemonList_ShowModeMessage(wk);
            wk->nextState = PARTY_LIST_STATE_SELECT;
        } else {
            wk->param->result = PARTY_LIST_RESULT_ITEM_DONE;
            PokemonListMessage_Close(wk, wk->message);
            PokemonListMessage_CreateWordSet(wk, wk->message);
            PokemonListMessage_SetItemName(wk, wk->message, 0, wk->param->item);
            PokemonList_ShowMessage(wk, PartyList_Text_UsedLast, TRUE, PokemonList_MessageDoneExit);
            PokemonListMessage_FreeWordSet(wk, wk->message);
            wk->nextState = wk->state;
            wk->state = PARTY_LIST_STATE_FADE_IN;
        }
        break;
    case PARTY_LIST_MODE_REPLACE_TM_MOVE:
    case PARTY_LIST_MODE_REPLACE_LEVEL_MOVE:
        wk->cursorPos = wk->param->index;
        wk->pkm = PokemonParty_GetPkm(wk->param->party, wk->param->index);
        if (wk->param->moveSlot < 4) {
            u32 move = PokemonParty_GetParam(wk->pkm, PKM_PARAM_MOVE1 + wk->param->moveSlot, NULL);

            PokemonListMessage_CreateWordSet(wk, wk->message);
            PokemonListMessage_SetPkmName(wk, wk->message, 0, wk->pkm);
            PokemonListMessage_SetMoveName(wk, wk->message, 1, move);
            PokemonList_ShowMessage(wk, PartyList_Text_12TaDa, TRUE, PokemonList_LearnInSlot);
            PokemonListMessage_FreeWordSet(wk, wk->message);
        } else {
            PokemonListMessage_CreateWordSet(wk, wk->message);
            PokemonListMessage_SetMoveName(wk, wk->message, 1, wk->param->move);
            PokemonList_ShowMessage(wk, PartyList_Text_GiveUpLearningMove, FALSE, PokemonList_AskCancelLearning);
            PokemonListMessage_FreeWordSet(wk, wk->message);
        }
        wk->nextState = PARTY_LIST_STATE_MESSAGE;
        wk->state = PARTY_LIST_STATE_FADE_IN;
        wk->showCloseAndShortcut = FALSE;
        PokemonListPlate_SetSelected(wk, wk->plates[wk->cursorPos], TRUE);
        break;
    case PARTY_LIST_MODE_GIVE_FROM_BAG:
        wk->cursorPos = wk->param->index;
        wk->pkm = PokemonParty_GetPkm(wk->param->party, wk->param->index);
        if (wk->param->item == 0) {
            wk->param->mode = PARTY_LIST_MODE_FIELD;
            PokemonList_ShowModeMessage(wk);
            wk->nextState = PARTY_LIST_STATE_SELECT;
        } else {
            u32 heldItem = PokemonParty_GetParam(wk->pkm, PKM_PARAM_ITEM, NULL);

            if (heldItem == 0) {
                PokemonList_SetHeldItem(wk, wk->pkm, wk->param->item);
                PokemonListPlate_Redraw(wk, wk->plates[wk->cursorPos]);
                PokemonListMessage_CreateWordSet(wk, wk->message);
                PokemonListMessage_SetPkmName(wk, wk->message, 0, wk->pkm);
                PokemonListMessage_SetItemName(wk, wk->message, 1, wk->param->item);
                PokemonList_UpdateArceusForm(wk, wk->pkm, wk->param->item);
                PokemonList_UpdateGenesectForm(wk, wk->pkm, wk->param->item);
                if (PokemonListDemo_CanBecomeOrigin(wk, wk->pkm) == TRUE) {
                    PokemonListDemo_SetOrigin(wk, wk->pkm);
                    PokemonList_ShowMessage(wk, PartyList_Text_GivenHold, TRUE, PokemonList_MessageDoneDemo);
                    wk->demo = PARTY_LIST_DEMO_GIRATINA_ORIGIN;
                } else {
                    PokemonList_ShowMessage(wk, PartyList_Text_GivenHold, TRUE, PokemonList_MessageDoneSelect);
                }
                PokemonListMessage_FreeWordSet(wk, wk->message);
                wk->param->mode = PARTY_LIST_MODE_FIELD;
            } else {
                PokemonListMessage_CreateWordSet(wk, wk->message);
                PokemonListMessage_SetPkmName(wk, wk->message, 0, wk->pkm);
                PokemonListMessage_SetItemTextName(wk, wk->message, 1, heldItem);
                PokemonList_ShowMessage(wk, PartyList_Text_AlreadyHoldingWouldLike, FALSE, PokemonList_AskSwapItem);
                PokemonListMessage_FreeWordSet(wk, wk->message);
            }
        }
        wk->nextState = PARTY_LIST_STATE_MESSAGE;
        wk->state = PARTY_LIST_STATE_FADE_IN;
        wk->showCloseAndShortcut = TRUE;
        PokemonListPlate_SetSelected(wk, wk->plates[wk->cursorPos], TRUE);
        break;
    case PARTY_LIST_MODE_GIVE_ITEM_EXIT:
    case PARTY_LIST_MODE_GIVE_ITEM_RETURN: {
        u32 heldItem;
        u32 msg;

        wk->cursorPos = wk->param->index;
        wk->pkm = PokemonParty_GetPkm(wk->param->party, wk->param->index);
        heldItem = PokemonParty_GetParam(wk->pkm, PKM_PARAM_ITEM, NULL);
        PokemonListMessage_CreateWordSet(wk, wk->message);
        if (heldItem == 0) {
            msg = PartyList_Text_GivenHold;
            PokemonListMessage_SetPkmName(wk, wk->message, 0, wk->pkm);
            PokemonListMessage_SetItemName(wk, wk->message, 1, wk->param->item);
        } else {
            msg = PartyList_Text_TakenReplaced;
            PokemonListMessage_SetPkmName(wk, wk->message, 0, wk->pkm);
            PokemonListMessage_SetItemName(wk, wk->message, 1, heldItem);
            PokemonListMessage_SetItemName(wk, wk->message, 2, wk->param->item);
        }
        PokemonList_SetHeldItem(wk, wk->pkm, wk->param->item);
        PokemonListPlate_Redraw(wk, wk->plates[wk->cursorPos]);
        PokemonList_UpdateArceusForm(wk, wk->pkm, wk->param->item);
        PokemonList_UpdateGenesectForm(wk, wk->pkm, wk->param->item);
        if (PokemonListDemo_CanBecomeAltered(wk, wk->pkm) == TRUE) {
            PokemonListDemo_SetAltered(wk, wk->pkm);
            PokemonList_ShowMessage(wk, msg, TRUE, PokemonList_MessageDoneDemo);
            wk->demo = PARTY_LIST_DEMO_GIRATINA_ALTERED;
        } else if (wk->param->mode == PARTY_LIST_MODE_GIVE_ITEM_EXIT) {
            PokemonList_ShowMessage(wk, msg, TRUE, PokemonList_MessageDoneExit);
        } else {
            PokemonList_ShowMessage(wk, msg, TRUE, PokemonList_MessageDoneSelect);
        }
        PokemonListMessage_FreeWordSet(wk, wk->message);
        if (wk->param->mode == PARTY_LIST_MODE_GIVE_ITEM_EXIT) {
            wk->param->result = PARTY_LIST_RESULT_ITEM_DONE;
        } else {
            wk->param->mode = PARTY_LIST_MODE_FIELD;
        }
        wk->nextState = PARTY_LIST_STATE_MESSAGE;
        wk->state = PARTY_LIST_STATE_FADE_IN;
        wk->showCloseAndShortcut = TRUE;
        break;
    }
    }
}

static void PokemonList_ShowModeMessage(PokeListWork *wk) {
    GFL_BGSystemLoadScript(0);
    switch (wk->param->mode) {
    case PARTY_LIST_MODE_FIELD:
        PokemonListMessage_Open(wk, wk->message, PARTY_LIST_MESSAGE_WINDOW_SHORT);
        PokemonListMessage_Print(wk, wk->message, PartyList_Text_ChoosePokemon);
        wk->showCloseAndShortcut = TRUE;
        break;
    case PARTY_LIST_MODE_BATTLE_TEAM:
        PokemonListBattle_ShowMessage(wk);
        CellActor_SetVisible(wk->backButton, FALSE);
        wk->showCloseAndShortcut = FALSE;
        break;
    case PARTY_LIST_MODE_BATTLE_TEAM_CANCEL:
    case PARTY_LIST_MODE_BATTLE_INSTITUTE:
        wk->showCloseAndShortcut = FALSE;
        break;
    case PARTY_LIST_MODE_USE_ITEM:
    case PARTY_LIST_MODE_EVOLUTION_ITEM:
        PokemonListMessage_Open(wk, wk->message, PARTY_LIST_MESSAGE_WINDOW_SHORT);
        PokemonListMessage_Print(wk, wk->message, PartyList_Text_UseWhichPokemon);
        wk->showCloseAndShortcut = FALSE;
        wk->allowEggs = FALSE;
        break;
    case PARTY_LIST_MODE_GIVE_ITEM:
    case PARTY_LIST_MODE_GIVE_MAIL:
        PokemonListMessage_Open(wk, wk->message, PARTY_LIST_MESSAGE_WINDOW_SHORT);
        PokemonListMessage_Print(wk, wk->message, PartyList_Text_GiveWhichPokemon);
        wk->showCloseAndShortcut = FALSE;
        wk->allowEggs = FALSE;
        break;
    case PARTY_LIST_MODE_TEACH_TM:
        PokemonListMessage_Open(wk, wk->message, PARTY_LIST_MESSAGE_WINDOW_SHORT);
        PokemonListMessage_Print(wk, wk->message, PartyList_Text_TeachWhichPokemon);
        wk->showCloseAndShortcut = FALSE;
        wk->allowEggs = FALSE;
        break;
    case PARTY_LIST_MODE_DAY_CARE:
        PokemonListMessage_Open(wk, wk->message, PARTY_LIST_MESSAGE_WINDOW_SHORT);
        PokemonListMessage_Print(wk, wk->message, PartyList_Text_DepositWhichPokemon);
        wk->showCloseAndShortcut = FALSE;
        break;
    case PARTY_LIST_MODE_SELECT:
    case PARTY_LIST_MODE_MUSICAL:
        PokemonListMessage_Open(wk, wk->message, PARTY_LIST_MESSAGE_WINDOW_SHORT);
        PokemonListMessage_Print(wk, wk->message, PartyList_Text_ChoosePokemon);
        wk->showCloseAndShortcut = FALSE;
        break;
    case PARTY_LIST_MODE_SELECT_EGG:
    case PARTY_LIST_MODE_SELECT_EGG_PROMPT:
        PokemonListMessage_Open(wk, wk->message, PARTY_LIST_MESSAGE_WINDOW_SHORT);
        PokemonListMessage_Print(wk, wk->message, PartyList_Text_PleaseSelectEgg);
        CellActor_SetVisible(wk->backButton, FALSE);
        wk->showCloseAndShortcut = FALSE;
        break;
    }
    PokemonList_RefreshCursor(wk);
}

// A Pokémon was picked: what happens depends on the mode
static void PokemonList_SelectPokemon(PokeListWork *wk) {
    if (wk->param->forceExit == TRUE) {
        wk->state = PARTY_LIST_STATE_EXIT_WAIT_BUTTON;
        return;
    }
    switch (wk->param->mode) {
    case PARTY_LIST_MODE_FIELD:
    case PARTY_LIST_MODE_BATTLE_TEAM:
    case PARTY_LIST_MODE_DAY_CARE:
    case PARTY_LIST_MODE_SELECT_EGG:
    case PARTY_LIST_MODE_BATTLE_TEAM_CANCEL:
    case PARTY_LIST_MODE_BATTLE_INSTITUTE:
    case PARTY_LIST_MODE_MUSICAL:
        PokemonList_BeginMenu(wk);
        GFL_BGSystemLoadScript(0);
        PokemonList_OpenMenu(wk);
        break;
    case PARTY_LIST_MODE_USE_ITEM:
        if (PokemonList_IsItemForMove(wk, wk->param->item) == TRUE) {
            PokemonList_BeginMenu(wk);
            PokemonList_OpenMenu(wk);
        } else if (StatusRecover_CanUseItem(wk->pkm, wk->param->item, 0, wk->heapId) == TRUE) {
            u32 result = PokemonList_ShowItemResult(wk, 0);
            BOOL used = StatusRecover_UseItem(wk->pkm, wk->param->item, 0, wk->param->zoneId, wk->heapId);

            if (result == PARTY_LIST_ITEM_EFFECT_LEVEL_UP) {
                if (used) {
                    JoinAvenue_RecordActivity(9);
                }
                PokemonListPlate_SetPkm(wk, wk->plates[wk->cursorPos], wk->pkm, 0);
            } else {
                if (result == PARTY_LIST_ITEM_EFFECT_LOWER_HP_EV || result == PARTY_LIST_ITEM_EFFECT_RAISE_HP_EV) {
                    PokemonListPlate_SetPkm(wk, wk->plates[wk->cursorPos], wk->pkm, 0);
                } else {
                    PokemonListPlate_Redraw(wk, wk->plates[wk->cursorPos]);
                }
                GFL_SoundSEPlay(SEQ_SE_RECOVERY);
            }
            PokemonList_SubFromBag(wk, wk->param->item);
        } else if (wk->param->item == ITEM_GRACIDEA && PokemonListDemo_CanBecomeSky(wk, wk->pkm) == TRUE) {
            PokemonListDemo_SetSky(wk, wk->pkm);
            wk->param->result = PARTY_LIST_RESULT_ITEM_DONE;
            wk->state = PARTY_LIST_STATE_DEMO_START;
            wk->demo = PARTY_LIST_DEMO_SHAYMIN_SKY;
        } else if (wk->param->item == ITEM_REVEAL_GLASS && PokemonListDemo_CanBecomeTherian(wk, wk->pkm) == TRUE &&
                   isOneShotDRObtained(wk->param->trainerCard, 6, wk->param->playerInfo) == TRUE) {
            PokemonListDemo_ToggleTherian(wk, wk->pkm);
            wk->param->result = PARTY_LIST_RESULT_ITEM_DONE;
            wk->state = PARTY_LIST_STATE_DEMO_START;
            wk->demo = PARTY_LIST_DEMO_TOGGLE_THERIAN;
        } else if (wk->param->item == ITEM_DNA_SPLICERS_FUSE) {
            u32 result = PokemonListDemo_CheckFuse(wk, wk->pkm);

            if (result == PARTY_LIST_FUSION_CHECK_NOT_KYUREM || result == PARTY_LIST_FUSION_CHECK_WRONG_FORM) {
                PokemonList_ShowItemUseless(wk);
            } else if (result == PARTY_LIST_FUSION_CHECK_FAINTED) {
                PokemonList_ShowItemMessageSelect(wk, PARTY_LIST_ITEM_MESSAGE_FAINTED);
            } else if (result == PARTY_LIST_FUSION_CHECK_CAN_FUSE) {
                PokemonList_ShowCursor(wk, wk->cursorPos);
                PokemonList_ShowSubCursor(wk, wk->cursorPos);
                wk->selectPosition = wk->cursorPos;
                wk->param->result = PARTY_LIST_RESULT_ITEM_DONE;
                wk->state = PARTY_LIST_STATE_SELECT_FUSION;
                wk->showCloseAndShortcut = FALSE;
                PokemonListMessage_Open(wk, wk->message, PARTY_LIST_MESSAGE_WINDOW_SHORT);
                PokemonListMessage_Print(wk, wk->message, PartyList_Text_FuseWhichPokemon);
                PokemonList_RefreshCursor(wk);
            }
        } else if (wk->param->item == ITEM_DNA_SPLICERS_SEPARATE) {
            u32 result = PokemonListDemo_CheckSeparate(wk, wk->pkm);

            if (result == PARTY_LIST_FUSION_CHECK_PARTY_FULL) {
                PokemonList_ShowItemMessageSelect(wk, PARTY_LIST_ITEM_MESSAGE_NO_FUSION_SPACE);
            } else if (result == PARTY_LIST_FUSION_CHECK_NOT_KYUREM || result == PARTY_LIST_FUSION_CHECK_WRONG_FORM) {
                PokemonList_ShowItemUseless(wk);
            } else {
                wk->selectPosition = wk->cursorPos;
                wk->param->result = PARTY_LIST_RESULT_ITEM_DONE;
                wk->state = PARTY_LIST_STATE_DEMO_START;
                wk->demo = PARTY_LIST_DEMO_KYUREM_SEPARATE;
                wk->demoForm = PARTY_LIST_FUSION_PARTNER_SEPARATE;
            }
        } else {
            PokemonList_ShowItemUseless(wk);
        }
        break;
    case PARTY_LIST_MODE_EVOLUTION_ITEM:
        if (PokemonList_CanEvolveWithItem(wk, wk->pkm, wk->param->item)) {
            PokemonList_SubFromBag(wk, wk->param->item);
            wk->state = PARTY_LIST_STATE_EXIT_WAIT_BUTTON;
            wk->param->index = wk->cursorPos;
            wk->param->result = PARTY_LIST_RESULT_EVOLVE_ITEM;
        } else {
            PokemonList_ShowMessage(wk, PartyList_Text_WontHaveAnyEffect, TRUE, PokemonList_MessageDoneExit);
        }
        break;
    case PARTY_LIST_MODE_GIVE_ITEM: {
        u32 heldItem = PokemonParty_GetParam(wk->pkm, PKM_PARAM_ITEM, NULL);

        if (heldItem == 0) {
            if (PML_ItemIsMail(wk->param->item) == TRUE) {
                wk->state = PARTY_LIST_STATE_EXIT_WAIT_BUTTON;
                wk->param->index = wk->cursorPos;
                wk->param->result = PARTY_LIST_RESULT_WRITE_MAIL;
            } else {
                wk->param->result = PARTY_LIST_RESULT_ITEM_DONE;
                PokemonList_SetHeldItem(wk, wk->pkm, wk->param->item);
                PokemonListPlate_Redraw(wk, wk->plates[wk->cursorPos]);
                PokemonListMessage_CreateWordSet(wk, wk->message);
                PokemonListMessage_SetPkmName(wk, wk->message, 0, wk->pkm);
                PokemonListMessage_SetItemName(wk, wk->message, 1, wk->param->item);
                PokemonList_UpdateArceusForm(wk, wk->pkm, wk->param->item);
                PokemonList_UpdateGenesectForm(wk, wk->pkm, wk->param->item);
                if (PokemonListDemo_CanBecomeOrigin(wk, wk->pkm) == TRUE) {
                    PokemonListDemo_SetOrigin(wk, wk->pkm);
                    PokemonList_ShowMessage(wk, PartyList_Text_GivenHold, TRUE, PokemonList_MessageDoneDemo);
                    wk->demo = PARTY_LIST_DEMO_GIRATINA_ORIGIN;
                } else {
                    PokemonList_ShowMessage(wk, PartyList_Text_GivenHold, TRUE, PokemonList_MessageDoneExit);
                }
                PokemonListMessage_FreeWordSet(wk, wk->message);
            }
        } else if (PML_ItemIsMail(heldItem) == TRUE) {
            wk->param->result = PARTY_LIST_RESULT_ITEM_DONE;
            PokemonList_ShowMessage(wk, PartyList_Text_MustRemoveMailBefore, TRUE, PokemonList_MessageDoneExit);
        } else {
            PokemonListMessage_CreateWordSet(wk, wk->message);
            PokemonListMessage_SetPkmName(wk, wk->message, 0, wk->pkm);
            PokemonListMessage_SetItemTextName(wk, wk->message, 1, heldItem);
            PokemonList_ShowMessage(wk, PartyList_Text_AlreadyHoldingWouldLike, FALSE, PokemonList_AskSwapItem);
            PokemonListMessage_FreeWordSet(wk, wk->message);
        }
        break;
    }
    case PARTY_LIST_MODE_GIVE_MAIL:
        if (PokemonParty_GetParam(wk->pkm, PKM_PARAM_ITEM, NULL) == 0) {
            MailData *mail = MailBox_CopyMail(wk->param->mailbox, 0, wk->param->mailboxSlot, wk->heapId);

            PokemonParty_SetParam(wk->pkm, PKM_PARAM_MAIL, (u32)mail);
            GFL_HeapFree(mail);
            PokemonParty_SetParam(wk->pkm, PKM_PARAM_ITEM, wk->param->item);
            MailBox_ResetMail(wk->param->mailbox, 0, wk->param->mailboxSlot);
            PokemonList_ShowMessage(wk, PartyList_Text_MailTransferredFromMailbox, TRUE, PokemonList_MessageDoneExit);
        } else {
            PokemonList_ShowMessage(wk, PartyList_Text_PokemonHoldingItemCannot, TRUE, PokemonList_MessageDoneExit);
        }
        break;
    case PARTY_LIST_MODE_TEACH_TM:
        switch (PokemonList_CheckLearnMove(wk, wk->pkm, wk->param->index)) {
        case PARTY_LIST_LEARN_EMPTY_SLOT:
            wk->param->result = PARTY_LIST_RESULT_ITEM_DONE;
            PokemonListMessage_CreateWordSet(wk, wk->message);
            PokemonListMessage_SetPkmName(wk, wk->message, 0, wk->pkm);
            PokemonListMessage_SetMoveName(wk, wk->message, 1, wk->param->move);
            PokemonList_ShowMessage(wk, PartyList_Text_Learned, TRUE, PokemonList_MessageDoneExit);
            PokemonListMessage_FreeWordSet(wk, wk->message);
            PokemonList_LearnMove(wk, wk->pkm);
            PokemonList_RaiseFriendship(wk, wk->pkm);
            break;
        case PARTY_LIST_LEARN_REPLACE_MOVE:
            PokemonListMessage_CreateWordSet(wk, wk->message);
            PokemonListMessage_SetPkmName(wk, wk->message, 0, wk->pkm);
            PokemonListMessage_SetMoveName(wk, wk->message, 1, wk->param->move);
            PokemonList_ShowMessage(wk, PartyList_Text_WantsLearnMoveHowever, FALSE, PokemonList_AskReplaceMove);
            PokemonListMessage_FreeWordSet(wk, wk->message);
            break;
        case PARTY_LIST_LEARN_UNABLE:
            wk->param->result = PARTY_LIST_RESULT_ITEM_DONE;
            PokemonListMessage_CreateWordSet(wk, wk->message);
            PokemonListMessage_SetPkmName(wk, wk->message, 0, wk->pkm);
            PokemonListMessage_SetMoveName(wk, wk->message, 1, wk->param->move);
            PokemonList_ShowMessage(wk, PartyList_Text_NotCompatibleCantLearned, TRUE, PokemonList_MessageDoneExit);
            PokemonListMessage_FreeWordSet(wk, wk->message);
            break;
        case PARTY_LIST_LEARN_KNOWN:
            wk->param->result = PARTY_LIST_RESULT_ITEM_DONE;
            PokemonListMessage_CreateWordSet(wk, wk->message);
            PokemonListMessage_SetPkmName(wk, wk->message, 0, wk->pkm);
            PokemonListMessage_SetMoveName(wk, wk->message, 1, wk->param->move);
            PokemonList_ShowMessage(wk, PartyList_Text_AlreadyKnows, TRUE, PokemonList_MessageDoneExit);
            PokemonListMessage_FreeWordSet(wk, wk->message);
            break;
        }
        break;
    case PARTY_LIST_MODE_SELECT:
    case PARTY_LIST_MODE_SELECT_EGG_PROMPT:
        wk->state = PARTY_LIST_STATE_EXIT_WAIT_BUTTON;
        wk->param->index = wk->cursorPos;
        wk->param->result = PARTY_LIST_RESULT_DONE;
        break;
    default:
        PokemonList_BeginMenu(wk);
        PokemonList_OpenMenu(wk);
        break;
    }
}

// Opens the menu of what to do with the Pokémon picked
static void PokemonList_OpenMenu(PokeListWork *wk) {
    u32 items[8];

    GFL_BGSystemLoadScript(0);
    switch (wk->param->mode) {
    case PARTY_LIST_MODE_FIELD:
        if (PokemonListPlate_IsEgg(wk, wk->plates[wk->cursorPos]) == TRUE) {
            items[0] = PARTY_LIST_MENU_SUMMARY;
            items[1] = PARTY_LIST_MENU_SWITCH;
            items[2] = PARTY_LIST_MENU_BACK;
            items[3] = PARTY_LIST_MENU_END;
        } else {
            items[0] = PARTY_LIST_MENU_SUMMARY;
            items[1] = PARTY_LIST_MENU_FIELD_MOVES;
            items[2] = PARTY_LIST_MENU_SWITCH;
            items[3] = PARTY_LIST_MENU_ITEM;
            items[4] = PARTY_LIST_MENU_BACK;
            items[5] = PARTY_LIST_MENU_END;
            if (PML_ItemIsMail(PokemonParty_GetParam(wk->pkm, PKM_PARAM_ITEM, NULL)) == TRUE) {
                items[3] = PARTY_LIST_MENU_MAIL;
            }
        }
        PokemonListMessage_CreateWordSet(wk, wk->message);
        PokemonListMessage_SetPkmName(wk, wk->message, 0, wk->pkm);
        PokemonListMessage_Open(wk, wk->message, PARTY_LIST_MESSAGE_WINDOW_MENU);
        PokemonListMessage_Print(wk, wk->message, PartyList_Text_What);
        PokemonListMessage_FreeWordSet(wk, wk->message);
        break;
    case PARTY_LIST_MODE_BATTLE_TEAM:
    case PARTY_LIST_MODE_BATTLE_TEAM_CANCEL:
    case PARTY_LIST_MODE_BATTLE_INSTITUTE:
        if (PokemonListPlate_IsEgg(wk, wk->plates[wk->cursorPos]) == TRUE) {
            items[0] = PARTY_LIST_MENU_SUMMARY;
            items[1] = PARTY_LIST_MENU_BACK;
            items[2] = PARTY_LIST_MENU_END;
        } else {
            items[0] = PARTY_LIST_MENU_BATTLE_ENTRY;
            items[1] = PARTY_LIST_MENU_SUMMARY;
            items[2] = PARTY_LIST_MENU_BACK;
            items[3] = PARTY_LIST_MENU_END;
        }
        PokemonListMessage_CreateWordSet(wk, wk->message);
        PokemonListMessage_SetPkmName(wk, wk->message, 0, wk->pkm);
        PokemonListMessage_Open(wk, wk->message, PARTY_LIST_MESSAGE_WINDOW_MENU);
        PokemonListMessage_Print(wk, wk->message, PartyList_Text_What);
        PokemonListMessage_FreeWordSet(wk, wk->message);
        break;
    case PARTY_LIST_MODE_USE_ITEM:
        items[0] = PARTY_LIST_MENU_ITEM_MOVES;
        items[1] = PARTY_LIST_MENU_BACK;
        items[2] = PARTY_LIST_MENU_END;
        PokemonListMessage_CreateWordSet(wk, wk->message);
        PokemonListMessage_SetPkmName(wk, wk->message, 0, wk->pkm);
        PokemonListMessage_Open(wk, wk->message, PARTY_LIST_MESSAGE_WINDOW_MENU);
        PokemonListMessage_Print(wk, wk->message, PokemonList_GetItemMenuMessage(wk, wk->param->item));
        PokemonListMessage_FreeWordSet(wk, wk->message);
        break;
    case PARTY_LIST_MODE_DAY_CARE:
        if (PokemonListPlate_IsEgg(wk, wk->plates[wk->cursorPos]) == TRUE) {
            items[0] = PARTY_LIST_MENU_SUMMARY;
            items[1] = PARTY_LIST_MENU_BACK;
            items[2] = PARTY_LIST_MENU_END;
        } else {
            items[0] = PARTY_LIST_MENU_SELECT;
            items[1] = PARTY_LIST_MENU_SUMMARY;
            items[2] = PARTY_LIST_MENU_BACK;
            items[3] = PARTY_LIST_MENU_END;
        }
        PokemonListMessage_CreateWordSet(wk, wk->message);
        PokemonListMessage_SetPkmName(wk, wk->message, 0, wk->pkm);
        PokemonListMessage_Open(wk, wk->message, PARTY_LIST_MESSAGE_WINDOW_MENU);
        PokemonListMessage_Print(wk, wk->message, PartyList_Text_What);
        PokemonListMessage_FreeWordSet(wk, wk->message);
        break;
    case PARTY_LIST_MODE_SELECT_EGG:
        if (PokemonListPlate_IsEgg(wk, wk->plates[wk->cursorPos]) == TRUE) {
            items[0] = PARTY_LIST_MENU_CHOOSE;
            items[1] = PARTY_LIST_MENU_SUMMARY;
            items[2] = PARTY_LIST_MENU_BACK;
            items[3] = PARTY_LIST_MENU_END;
            PokemonListMessage_Open(wk, wk->message, PARTY_LIST_MESSAGE_WINDOW_MENU);
            PokemonListMessage_Print(wk, wk->message, PartyList_Text_WhatWillEgg);
        } else {
            items[0] = PARTY_LIST_MENU_SUMMARY;
            items[1] = PARTY_LIST_MENU_BACK;
            items[2] = PARTY_LIST_MENU_END;
            PokemonListMessage_CreateWordSet(wk, wk->message);
            PokemonListMessage_SetPkmName(wk, wk->message, 0, wk->pkm);
            PokemonListMessage_Open(wk, wk->message, PARTY_LIST_MESSAGE_WINDOW_MENU);
            PokemonListMessage_Print(wk, wk->message, PartyList_Text_What);
            PokemonListMessage_FreeWordSet(wk, wk->message);
        }
        break;
    case PARTY_LIST_MODE_MUSICAL:
        if (MusicalSystem_CanJoin(wk->pkm) == TRUE) {
            items[0] = PARTY_LIST_MENU_CHOOSE;
            items[1] = PARTY_LIST_MENU_SUMMARY;
            items[2] = PARTY_LIST_MENU_BACK;
            items[3] = PARTY_LIST_MENU_END;
        } else {
            items[0] = PARTY_LIST_MENU_SUMMARY;
            items[1] = PARTY_LIST_MENU_BACK;
            items[2] = PARTY_LIST_MENU_END;
        }
        PokemonListMessage_CreateWordSet(wk, wk->message);
        PokemonListMessage_SetPkmName(wk, wk->message, 0, wk->pkm);
        PokemonListMessage_Open(wk, wk->message, PARTY_LIST_MESSAGE_WINDOW_MENU);
        PokemonListMessage_Print(wk, wk->message, PartyList_Text_What);
        PokemonListMessage_FreeWordSet(wk, wk->message);
        break;
    default:
        items[0] = PARTY_LIST_MENU_SUMMARY;
        items[1] = PARTY_LIST_MENU_BACK;
        items[2] = PARTY_LIST_MENU_END;
        break;
    }
    PokemonListMenu_Open(wk, wk->menu, items);
}

static void PokemonList_UpdateSelect(PokeListWork *wk) {
    switch (wk->subState) {
    case PARTY_LIST_SUBSTATE_INIT:
        wk->subState = PARTY_LIST_SUBSTATE_READ_INPUT;
        wk->input = PARTY_LIST_INPUT_NONE;
        break;
    case PARTY_LIST_SUBSTATE_READ_INPUT:
        PokemonList_ReadSelectionInput(wk);
        break;
    case PARTY_LIST_SUBSTATE_HANDLE_INPUT:
        switch (wk->state) {
        case PARTY_LIST_STATE_SELECT_SWAP:
            PokemonList_HandleSwapSelection(wk);
            break;
        case PARTY_LIST_STATE_SELECT_HP_SHARE:
            PokemonList_HandleHpShareSelection(wk);
            break;
        case PARTY_LIST_STATE_SELECT_ITEM_SWAP:
            PokemonList_HandleItemSwapSelection(wk);
            break;
        case PARTY_LIST_STATE_SELECT_FUSION:
            PokemonList_HandleFusionSelection(wk);
            break;
        default:
            PokemonList_HandleSelectionInput(wk);
            break;
        }
        break;
    }
}

static void PokemonList_RefreshCursor(PokeListWork *wk) {
    wk->cursorPos = wk->param->index;
    wk->subState = PARTY_LIST_SUBSTATE_INIT;
    wk->menuItem = PARTY_LIST_MENU_NONE;
    if (PokemonList_IsBattle(wk) == TRUE) {
        PokemonListMenu_SetButtonActive(wk->buttons[0], FALSE);
        PokemonListMenu_SetButtonActive(wk->buttons[1], FALSE);
    }
    if (wk->touch == FALSE) {
        if (wk->cursorPos <= 5) {
            PokemonList_ShowCursor(wk, wk->cursorPos);
            PokemonListPlate_SetSelected(wk, wk->plates[wk->cursorPos], TRUE);
        } else {
            PokemonListMenu_SetButtonActive(wk->buttons[(u8)(wk->cursorPos - 6)], TRUE);
        }
    } else {
        CellActor_SetVisible(wk->cursor, FALSE);
        if (wk->cursorPos <= 5) {
            if (wk->state == PARTY_LIST_STATE_SELECT_SWAP || wk->state == PARTY_LIST_STATE_SELECT_ITEM_SWAP ||
                wk->state == PARTY_LIST_STATE_SELECT_FUSION) {
                PokemonListPlate_SetSelected(wk, wk->plates[wk->cursorPos], TRUE);
            } else {
                PokemonListPlate_SetSelected(wk, wk->plates[wk->cursorPos], FALSE);
            }
        } else {
            PokemonListMenu_SetButtonActive(wk->buttons[(u8)(wk->cursorPos - 6)], FALSE);
        }
    }
    CellActor_SetVisible(wk->closeButton, wk->showCloseAndShortcut);
    CellActor_SetVisible(wk->shortcutMark, wk->showCloseAndShortcut);
    CellActor_SetSequence(wk->shortcutMark, wk->param->keyItemRegistered + TOUCHBAR_ANIM_SHORTCUT_OFF);
    if (PokemonList_IsBattle(wk) == TRUE || PokemonList_HasBackButton(wk) == FALSE) {
        CellActor_SetVisible(wk->backButton, FALSE);
    } else {
        CellActor_SetVisible(wk->backButton, TRUE);
    }
}

static void PokemonList_HandleSelectionInput(PokeListWork *wk) {
    u8 i;

    PokemonListMessage_Close(wk, wk->message);
    if (PokemonList_IsBattle(wk) == TRUE) {
        GFL_BGSystemFillScriptArea(0, 0, 0, 21, 32, 3, BGSYS_FILL_KEEP_PALETTE);
        for (i = 0; i < 6; i++) {
            wk->param->picked[i] = 0;
        }
        for (i = 0; i < PARTY_LIST_PLATE_COUNT; i++) {
            int entry = PokemonListPlate_GetEntry(wk->plates[i]);

            if (entry <= 5) {
                wk->param->picked[entry] = i + 1;
            }
        }
    }
    switch (wk->input) {
    case PARTY_LIST_INPUT_SELECT_POKEMON:
        CellActor_SetVisible(wk->cursor, FALSE);
        wk->pkm = PokemonParty_GetPkm(wk->param->party, wk->cursorPos);
        wk->param->index = wk->cursorPos;
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        PokemonList_SelectPokemon(wk);
        break;
    case PARTY_LIST_INPUT_CONFIRM:
        if (PokemonList_IsBattle(wk) == TRUE) {
            PokemonList_ConfirmBattleTeam(wk);
        } else {
            wk->state = PARTY_LIST_STATE_EXIT_WAIT_BUTTON;
            wk->param->index = PARTY_LIST_CURSOR_CONFIRM;
            wk->param->result = PARTY_LIST_RESULT_DONE;
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        }
        break;
    case PARTY_LIST_INPUT_CANCEL:
        if (wk->cursorPos <= 5) {
            PokemonListPlate_SetSelected(wk, wk->plates[wk->cursorPos], FALSE);
            CellActor_SetVisible(wk->cursor, FALSE);
        }
        if (PokemonList_IsBattle(wk) == TRUE) {
            PokemonListMenu_SetButtonActive(wk->buttons[0], FALSE);
            PokemonListMenu_SetButtonPressed(wk->buttons[1], 1);
            wk->state = PARTY_LIST_STATE_WAIT_TEAM_BUTTON;
            wk->cursorPos = PARTY_LIST_CURSOR_CANCEL;
        } else {
            wk->state = PARTY_LIST_STATE_EXIT_WAIT_BUTTON;
            wk->pressedButton = wk->backButton;
            CellActor_SetSequence(wk->pressedButton, TOUCHBAR_ANIM_BACK_PRESS);
        }
        wk->param->index = PARTY_LIST_CURSOR_CANCEL;
        wk->param->result = PARTY_LIST_RESULT_DONE;
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        break;
    case PARTY_LIST_INPUT_CLOSE:
        if (wk->cursorPos <= 5) {
            PokemonListPlate_SetSelected(wk, wk->plates[wk->cursorPos], FALSE);
            CellActor_SetVisible(wk->cursor, FALSE);
        }
        wk->state = PARTY_LIST_STATE_EXIT_WAIT_BUTTON;
        wk->param->index = PARTY_LIST_CURSOR_CLOSE;
        wk->param->result = PARTY_LIST_RESULT_DONE;
        GFL_SoundSEPlay(SEQ_SE_CLOSE1);
        wk->pressedButton = wk->closeButton;
        CellActor_SetSequence(wk->pressedButton, TOUCHBAR_ANIM_CLOSE_PRESS);
        break;
    }
}

static void PokemonList_HandleSwapSelection(PokeListWork *wk) {
    PokemonListMessage_Close(wk, wk->message);
    if (wk->input == PARTY_LIST_INPUT_SELECT_POKEMON && wk->cursorPos == wk->selectPosition) {
        wk->input = PARTY_LIST_INPUT_CANCEL;
    }
    switch (wk->input) {
    case PARTY_LIST_INPUT_SELECT_POKEMON:
        PokemonList_StartSwap(wk);
        break;
    case PARTY_LIST_INPUT_CANCEL:
        wk->pkm = NULL;
        wk->state = PARTY_LIST_STATE_SELECT;
        PokemonList_ShowCursor(wk, wk->cursorPos);
        PokemonListPlate_SetSelected(wk, wk->plates[wk->selectPosition], FALSE);
        CellActor_SetVisible(wk->subCursor, FALSE);
        wk->selectPosition = PARTY_LIST_CURSOR_NONE;
        wk->param->index = wk->cursorPos;
        PokemonList_ShowModeMessage(wk);
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        break;
    }
}

static int PokemonList_CheckFusionPartner(PokeListWork *wk, u8 pos) {
    PartyPkm *pkm = PokemonParty_GetPkm(wk->param->party, pos);
    u16 species = PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL);
    u16 hp = PokemonParty_GetParam(pkm, PKM_PARAM_HP, NULL);

    if (PokemonParty_GetParam(pkm, PKM_PARAM_BAD_EGG, NULL) != 0 ||
        PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL) != 0) {
        return PARTY_LIST_FUSION_PARTNER_EGG;
    }
    if (species == SPECIES_RESHIRAM) {
        if (hp == 0) {
            return PARTY_LIST_FUSION_PARTNER_FAINTED;
        }
        return PARTY_LIST_FUSION_PARTNER_RESHIRAM;
    }
    if (species == SPECIES_ZEKROM) {
        if (hp == 0) {
            return PARTY_LIST_FUSION_PARTNER_FAINTED;
        }
        return PARTY_LIST_FUSION_PARTNER_ZEKROM;
    }
    return PARTY_LIST_FUSION_PARTNER_WRONG_SPECIES;
}

static void PokemonList_HandleFusionSelection(PokeListWork *wk) {
    PokemonListMessage_Close(wk, wk->message);
    if (wk->input != PARTY_LIST_INPUT_SELECT_POKEMON || wk->cursorPos == wk->selectPosition) {
        wk->pkm = NULL;
        wk->state = PARTY_LIST_STATE_SELECT;
        PokemonList_ShowCursor(wk, wk->cursorPos);
        PokemonListPlate_SetSelected(wk, wk->plates[wk->selectPosition], FALSE);
        CellActor_SetVisible(wk->subCursor, FALSE);
        wk->selectPosition = PARTY_LIST_CURSOR_NONE;
        wk->param->index = wk->cursorPos;
        PokemonList_ShowModeMessage(wk);
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
    } else {
        int form;

        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        form = PokemonList_CheckFusionPartner(wk, wk->cursorPos);
        if (form == PARTY_LIST_FUSION_PARTNER_RESHIRAM || form == PARTY_LIST_FUSION_PARTNER_ZEKROM) {
            wk->param->result = PARTY_LIST_RESULT_ITEM_DONE;
            wk->state = PARTY_LIST_STATE_DEMO_START;
            wk->demo = PARTY_LIST_DEMO_KYUREM_FUSE;
            wk->demoForm = form;
        } else {
            PokemonList_ShowMessage(wk, form + PartyList_Text_WontHaveAnyEffect, TRUE, PokemonList_MessageDoneSelect);
            PokemonList_ShowCursor(wk, wk->cursorPos);
            PokemonListPlate_SetSelected(wk, wk->plates[wk->selectPosition], FALSE);
            PokemonListPlate_SetSelected(wk, wk->plates[wk->cursorPos], FALSE);
            CellActor_SetVisible(wk->subCursor, FALSE);
            wk->param->index = wk->cursorPos;
        }
    }
}

// Shares a fifth of the user's HP with the Pokémon picked, as Soft-Boiled and Milk Drink do outside battle
static void PokemonList_HandleHpShareSelection(PokeListWork *wk) {
    PokemonListMessage_Close(wk, wk->message);
    if (wk->input == PARTY_LIST_INPUT_SELECT_POKEMON) {
        u32 hp;
        u32 maxHp;

        wk->pkm = PokemonParty_GetPkm(wk->param->party, wk->cursorPos);
        hp = PokemonParty_GetParam(wk->pkm, PKM_PARAM_HP, NULL);
        maxHp = PokemonParty_GetParam(wk->pkm, PKM_PARAM_MAX_HP, NULL);
        if (wk->cursorPos == wk->selectPosition2 || hp == 0 || maxHp == hp) {
            PokemonList_ShowMessage(wk, PartyList_Text_CantUsedPokemon, TRUE, PokemonList_MessageDoneSelect);
            PokemonList_ShowCursor(wk, wk->cursorPos);
            PokemonListPlate_SetSelected(wk, wk->plates[wk->selectPosition2], FALSE);
            PokemonListPlate_SetSelected(wk, wk->plates[wk->cursorPos], FALSE);
            CellActor_SetVisible(wk->subCursor, FALSE);
            wk->param->index = wk->cursorPos;
        } else {
            PartyPkm *user;
            u32 userMaxHp;
            u32 userHp;
            u32 amount;

            PokemonListPlate_Redraw(wk, wk->plates[wk->cursorPos]);
            wk->pkm = PokemonParty_GetPkm(wk->param->party, wk->cursorPos);
            wk->state = PARTY_LIST_STATE_HP_CHANGE_START;
            wk->previousHp = PokemonListPlate_GetHp(wk, wk->plates[wk->cursorPos]);
            wk->hpDoneFunction = PokemonList_ShareHpDone;
            PokemonList_ShowCursor(wk, wk->cursorPos);
            PokemonListPlate_SetSelected(wk, wk->plates[wk->selectPosition2], FALSE);
            CellActor_SetVisible(wk->subCursor, FALSE);
            user = PokemonParty_GetPkm(wk->param->party, wk->selectPosition2);
            userMaxHp = PokemonParty_GetParam(user, PKM_PARAM_MAX_HP, NULL);
            userHp = PokemonParty_GetParam(user, PKM_PARAM_HP, NULL);
            amount = userMaxHp / 5;
            if (hp + amount > maxHp) {
                PokemonParty_SetParam(user, PKM_PARAM_HP, userHp - (maxHp - hp));
            } else {
                PokemonParty_SetParam(user, PKM_PARAM_HP, userHp - amount);
            }
            wk->param->index = wk->cursorPos;
            wk->cursorPos = wk->selectPosition2;
            PokemonListPlate_Redraw(wk, wk->plates[wk->cursorPos]);
            GFL_SoundSEPlay(SEQ_SE_RECOVERY);
        }
    } else {
        wk->pkm = NULL;
        wk->state = PARTY_LIST_STATE_SELECT;
        PokemonList_ShowCursor(wk, wk->cursorPos);
        PokemonListPlate_SetSelected(wk, wk->plates[wk->selectPosition2], FALSE);
        CellActor_SetVisible(wk->subCursor, FALSE);
        wk->selectPosition2 = PARTY_LIST_CURSOR_NONE;
        wk->param->index = wk->cursorPos;
        PokemonList_ShowModeMessage(wk);
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
    }
}

// Decides the team in a battle's selection, if the regulation allows it
static void PokemonList_ConfirmBattleTeam(PokeListWork *wk) {
    Regulation *regulation = wk->param->regulation;

    if (wk->cursorPos != PARTY_LIST_CURSOR_CONFIRM) {
        if (wk->cursorPos <= 5) {
            PokemonListPlate_SetSelected(wk, wk->plates[wk->cursorPos], FALSE);
            CellActor_SetVisible(wk->cursor, FALSE);
        }
        wk->cursorPos = PARTY_LIST_CURSOR_CONFIRM;
    }
    wk->param->index = PARTY_LIST_CURSOR_CONFIRM;
    {
        u8 picked[6] = { 0 };
        u8 i;
        u32 result;

        for (i = 0; i < PARTY_LIST_PLATE_COUNT; i++) {
            int entry = PokemonListPlate_GetEntry(wk->plates[i]);

            if (entry <= 5) {
                picked[entry] = i + 1;
            }
        }
        result = PokemonRegulation_CheckPicked(regulation, wk->param->party, picked);
        if (regulation->minCount > wk->enteredCount) {
            PokemonList_ShowMessage(wk, regulation->minCount + PartyList_Text_EggCannotHoldItem, TRUE,
                                    PokemonList_MessageDoneSelect);
            GFL_SoundSEPlay(SEQ_SE_BEEP);
        } else if (regulation->maxCount < wk->enteredCount) {
            PokemonList_ShowMessage(wk, regulation->maxCount + PartyList_Text_SixPokemonNeeded, TRUE,
                                    PokemonList_MessageDoneSelect);
            GFL_SoundSEPlay(SEQ_SE_BEEP);
        } else if (result == REGULATION_RESULT_LEVEL_TOTAL) {
            PokemonListMessage_CreateWordSet(wk, wk->message);
            PokemonListMessage_SetNumber(wk, wk->message, 0, regulation->maxLevelTotal, 3);
            PokemonList_ShowMessage(wk, PartyList_Text_TotalAllPartyMembers, TRUE, PokemonList_MessageDoneSelect);
            GFL_SoundSEPlay(SEQ_SE_BEEP);
            PokemonListMessage_FreeWordSet(wk, wk->message);
        } else if (result == REGULATION_RESULT_REQUIRED) {
            PokemonList_ShowMessage(wk, PartyList_Text_PokemonWhichMustParticipate, TRUE,
                                    PokemonList_MessageDoneSelect);
            GFL_SoundSEPlay(SEQ_SE_BEEP);
        } else {
            PokemonListMenu_SetButtonActive(wk->buttons[1], FALSE);
            PokemonListMenu_SetButtonPressed(wk->buttons[0], 1);
            wk->state = PARTY_LIST_STATE_WAIT_TEAM_BUTTON;
            wk->param->index = PARTY_LIST_CURSOR_CONFIRM;
            wk->param->result = PARTY_LIST_RESULT_DONE;
            wk->decided = TRUE;
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        }
    }
}

// Moves an item from one Pokémon to another, with its mail
static void PokemonList_MoveHeldItem(PokeListWork *wk, PartyPkm *from, PartyPkm *to, u16 item) {
    if (PML_ItemIsMail(item) == FALSE) {
        PokemonList_SetHeldItem(wk, from, 0);
        PokemonList_SetHeldItem(wk, to, item);
    } else {
        MailData *mail = CreateMailData(wk->heapId);
        MailData *blank = CreateMailData(wk->heapId);

        PokemonParty_GetParam(from, PKM_PARAM_MAIL, mail);
        PokemonParty_SetParam(to, PKM_PARAM_MAIL, (u32)mail);
        PokemonParty_SetParam(to, PKM_PARAM_ITEM, item);
        PokemonParty_SetParam(from, PKM_PARAM_MAIL, (u32)blank);
        PokemonParty_SetParam(from, PKM_PARAM_ITEM, 0);
        GFL_HeapFree(blank);
        GFL_HeapFree(mail);
    }
}

// Swaps the items of two Pokémon, with their mail
static void PokemonList_SwapHeldItems(PokeListWork *wk, PartyPkm *pkmA, PartyPkm *pkmB, u16 itemA, u16 itemB) {
    MailData *mailA = CreateMailData(wk->heapId);
    MailData *mailB = CreateMailData(wk->heapId);
    MailData *blank = CreateMailData(wk->heapId);

    if (PML_ItemIsMail(itemA) == FALSE && PML_ItemIsMail(itemB) == FALSE) {
        PokemonParty_SetParam(pkmA, PKM_PARAM_ITEM, itemB);
        PokemonParty_SetParam(pkmB, PKM_PARAM_ITEM, itemA);
    } else if (PML_ItemIsMail(itemA) == TRUE && PML_ItemIsMail(itemB) == FALSE) {
        PokemonParty_GetParam(pkmA, PKM_PARAM_MAIL, mailA);
        PokemonParty_SetParam(pkmB, PKM_PARAM_ITEM, itemA);
        PokemonParty_SetParam(pkmB, PKM_PARAM_MAIL, (u32)mailA);
        PokemonParty_SetParam(pkmA, PKM_PARAM_MAIL, (u32)blank);
        PokemonParty_SetParam(pkmA, PKM_PARAM_ITEM, itemB);
    } else if (PML_ItemIsMail(itemA) == FALSE && PML_ItemIsMail(itemB) == TRUE) {
        PokemonParty_GetParam(pkmB, PKM_PARAM_MAIL, mailB);
        PokemonParty_SetParam(pkmA, PKM_PARAM_ITEM, itemB);
        PokemonParty_SetParam(pkmA, PKM_PARAM_MAIL, (u32)mailB);
        PokemonParty_SetParam(pkmB, PKM_PARAM_MAIL, (u32)blank);
        PokemonParty_SetParam(pkmB, PKM_PARAM_ITEM, itemA);
    } else if (PML_ItemIsMail(itemA) == TRUE && PML_ItemIsMail(itemB) == TRUE) {
        PokemonParty_GetParam(pkmA, PKM_PARAM_MAIL, mailA);
        PokemonParty_GetParam(pkmB, PKM_PARAM_MAIL, mailB);
        PokemonParty_SetParam(pkmA, PKM_PARAM_ITEM, itemB);
        PokemonParty_SetParam(pkmA, PKM_PARAM_MAIL, (u32)mailB);
        PokemonParty_SetParam(pkmB, PKM_PARAM_ITEM, itemA);
        PokemonParty_SetParam(pkmB, PKM_PARAM_MAIL, (u32)mailA);
    }
    GFL_HeapFree(blank);
    GFL_HeapFree(mailB);
    GFL_HeapFree(mailA);
}

// Updates the forms that two Pokémon's new items give them
static void PokemonList_UpdateSwappedItemForms(PartyPkm *pkmA, PartyPkm *pkmB) {
    u16 items[2];
    PartyPkm *pkms[2];
    u16 i;

    pkms[0] = pkmA;
    pkms[1] = pkmB;
    items[0] = PokemonParty_GetParam(pkmA, PKM_PARAM_ITEM, NULL);
    items[1] = PokemonParty_GetParam(pkmB, PKM_PARAM_ITEM, NULL);
    for (i = 0; i < 2; i++) {
        // BUG: The first Pokémon's stats are calculated again each time, and the second's never are
#ifdef BUGFIX
        PokemonParty_RecalcStats(pkms[i]);
#else
        PokemonParty_RecalcStats(pkmA);
#endif
        PokemonList_UpdateArceusForm(NULL, pkms[i], items[i]);
        PokemonList_UpdateGenesectForm(NULL, pkms[i], items[i]);
    }
}

static void PokemonList_ShowItemSwapError(PokeListWork *wk, u32 msgId) {
    GFL_SoundSEPlay(SEQ_SE_BEEP);
    PokemonList_ShowCursor(wk, wk->cursorPos);
    PokemonListPlate_SetSelected(wk, wk->plates[wk->selectPosition], FALSE);
    PokemonListPlate_SetSelected(wk, wk->plates[wk->cursorPos], FALSE);
    CellActor_SetVisible(wk->subCursor, FALSE);
    PokemonList_ShowMessage(wk, msgId, TRUE, PokemonList_MessageDoneSelect);
}

// Gives the item of the Pokémon picked first to the one picked now, swapping their items
static void PokemonList_HandleItemSwapSelection(PokeListWork *wk) {
    if (wk->input == PARTY_LIST_INPUT_SELECT_POKEMON) {
        PartyPkm *src = PokemonParty_GetPkm(wk->param->party, wk->selectPosition);
        PartyPkm *dst = PokemonParty_GetPkm(wk->param->party, wk->cursorPos);
        u16 srcSpecies = PokemonParty_GetParam(src, PKM_PARAM_LEGAL_SPECIES, NULL);
        u16 dstSpecies = PokemonParty_GetParam(dst, PKM_PARAM_LEGAL_SPECIES, NULL);
        u16 srcItem = PokemonParty_GetParam(src, PKM_PARAM_ITEM, NULL);
        u16 dstItem = PokemonParty_GetParam(dst, PKM_PARAM_ITEM, NULL);

        PokemonListMessage_Close(wk, wk->message);
        if ((dstSpecies == SPECIES_GIRATINA && srcItem == ITEM_GRISEOUS_ORB) ||
            (srcSpecies == SPECIES_GIRATINA && dstItem == ITEM_GRISEOUS_ORB)) {
            PokemonList_ShowItemSwapError(wk, PartyList_Text_GriseousOrbCannotMoved);
        } else if (dstSpecies == SPECIES_GIRATINA && dstItem == ITEM_GRISEOUS_ORB) {
            PokemonList_ShowItemSwapError(wk, PartyList_Text_GriseousOrbCannotMoved_2);
        } else if (dstSpecies == SPECIES_EGG) {
            PokemonList_ShowItemSwapError(wk, PartyList_Text_EggCannotHoldItem);
        } else {
            if (dstItem == 0) {
                PokemonList_MoveHeldItem(wk, src, dst, srcItem);
                PokemonListMessage_SetPkmName(wk, wk->message, 0, dst);
            } else {
                PokemonList_SwapHeldItems(wk, src, dst, srcItem, dstItem);
                PokemonListMessage_SetPkmName(wk, wk->message, 0, src);
                PokemonListMessage_SetPkmName(wk, wk->message, 2, dst);
                PokemonListMessage_SetItemName(wk, wk->message, 3, dstItem);
            }
            PokemonList_UpdateSwappedItemForms(src, dst);
            PokemonListPlate_Redraw(wk, wk->plates[wk->cursorPos]);
            PokemonListPlate_Redraw(wk, wk->plates[wk->selectPosition]);
            PokemonList_ShowCursor(wk, wk->cursorPos);
            PokemonListPlate_SetSelected(wk, wk->plates[wk->selectPosition], FALSE);
            PokemonListPlate_SetSelected(wk, wk->plates[wk->cursorPos], FALSE);
            CellActor_SetVisible(wk->subCursor, FALSE);
            if (dstItem == 0) {
                PokemonList_ShowMessage(wk, PartyList_Text_GivenHold, TRUE, PokemonList_MessageDoneSelect);
            } else {
                PokemonList_ShowMessage(wk, PartyList_Text_SSWereSwapped, TRUE, PokemonList_MessageDoneSelect);
            }
        }
        PokemonListMessage_FreeWordSet(wk, wk->message);
    } else {
        PokemonListMessage_Close(wk, wk->message);
        PokemonListMessage_FreeWordSet(wk, wk->message);
        wk->pkm = NULL;
        wk->state = PARTY_LIST_STATE_SELECT;
        PokemonList_ShowCursor(wk, wk->cursorPos);
        PokemonListPlate_SetSelected(wk, wk->plates[wk->selectPosition], FALSE);
        PokemonListPlate_SetSelected(wk, wk->plates[wk->cursorPos], FALSE);
        CellActor_SetVisible(wk->subCursor, FALSE);
        // BUG: The selection of the Pokémon giving its item is kept, and that of Soft-Boiled's user is cleared instead
#ifdef BUGFIX
        wk->selectPosition = PARTY_LIST_CURSOR_NONE;
#else
        wk->selectPosition2 = PARTY_LIST_CURSOR_NONE;
#endif
        wk->param->index = wk->cursorPos;
        PokemonList_ShowModeMessage(wk);
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
    }
}

static void PokemonList_ReadSelectionInput(PokeListWork *wk) {
    PokemonList_ReadCursorKeys(wk);
    if (wk->input == PARTY_LIST_INPUT_NONE) {
        PokemonList_HandleTouch(wk);
    }
    if (wk->input != PARTY_LIST_INPUT_NONE) {
        wk->subState = PARTY_LIST_SUBSTATE_HANDLE_INPUT;
    }
    if (wk->param->forceExit == TRUE) {
        wk->subState = PARTY_LIST_SUBSTATE_HANDLE_INPUT;
        wk->input = PARTY_LIST_INPUT_CANCEL;
    }
}

// A was pressed
static void PokemonList_HandleConfirmKey(PokeListWork *wk) {
    if (wk->cursorPos == PARTY_LIST_CURSOR_CONFIRM) {
        wk->input = PARTY_LIST_INPUT_CONFIRM;
    } else if (wk->cursorPos == PARTY_LIST_CURSOR_CANCEL) {
        wk->input = PARTY_LIST_INPUT_CANCEL;
    } else if (wk->allowEggs == FALSE && PokemonListPlate_IsEgg(wk, wk->plates[wk->cursorPos]) == TRUE) {
        GFL_SoundSEPlay(SEQ_SE_BEEP);
    } else if (wk->state == PARTY_LIST_STATE_SELECT_ITEM_SWAP && wk->cursorPos == wk->selectPosition) {
        GFL_SoundSEPlay(SEQ_SE_BEEP);
    } else {
        wk->input = PARTY_LIST_INPUT_SELECT_POKEMON;
    }
}

// Moves the cursor with the keys, and takes A, B, X and Y
static void PokemonList_ReadCursorKeys(PokeListWork *wk) {
    static const u8 sUpFromButtons[] = { 0, 1, 1, 3, 3, 5 };
    static const u8 sUpFromButtonsTwo[] = { 0, 0, 2, 2, 4, 4 };
    u32 trg = GCTX_HIDGetPressedKeys();
    u32 rep = GCTX_HIDGetTypedKeys();

    if (wk->touch == TRUE && CellActor_IsVisible(wk->cursor) == FALSE) {
        if (trg != 0 && !(trg & (PAD_BUTTON_B | PAD_BUTTON_X))) {
            if (wk->cursorPos <= 5) {
                PokemonList_ShowCursor(wk, wk->cursorPos);
                PokemonListPlate_SetSelected(wk, wk->plates[wk->cursorPos], TRUE);
            } else {
                PokemonListMenu_SetButtonActive(wk->buttons[(u8)(wk->cursorPos - 6)], TRUE);
                CellActor_SetVisible(wk->cursor, FALSE);
            }
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            wk->touch = FALSE;
        }
    } else {
        s32 dir = 0;

        if (trg != 0) {
            wk->touch = FALSE;
        }
        if (rep & PAD_KEY_UP) {
            dir = -2;
        } else if (rep & PAD_KEY_DOWN) {
            dir = 2;
        } else if (rep & PAD_KEY_LEFT) {
            dir = -1;
        } else if (rep & PAD_KEY_RIGHT) {
            dir = 1;
        } else if (trg & PAD_BUTTON_A) {
            PokemonList_HandleConfirmKey(wk);
        }
        if (dir != 0) {
            s32 previousPosition = wk->cursorPos;
            BOOL done = FALSE;
            s32 last;

            if (PokemonList_IsBattle(wk) == TRUE) {
                if (PokemonList_HasBattleCancelButton(wk) == TRUE) {
                    last = PARTY_LIST_CURSOR_CANCEL;
                } else {
                    last = PARTY_LIST_CURSOR_CONFIRM;
                }
            } else {
                last = 5;
            }
            if ((wk->cursorPos == PARTY_LIST_CURSOR_CONFIRM || wk->cursorPos == PARTY_LIST_CURSOR_CANCEL) &&
                (rep & (PAD_KEY_UP | PAD_KEY_DOWN))) {
                u8 count = PokemonParty_GetPkmCount(wk->param->party);

                if (rep & PAD_KEY_UP) {
                    if (wk->cursorPos == PARTY_LIST_CURSOR_CANCEL || PokemonList_HasBattleCancelButton(wk) == FALSE) {
                        wk->cursorPos = sUpFromButtons[count - 1];
                    } else {
                        wk->cursorPos = sUpFromButtonsTwo[count - 1];
                    }
                } else if (wk->cursorPos == PARTY_LIST_CURSOR_CANCEL ||
                           PokemonList_HasBattleCancelButton(wk) == FALSE) {
                    if (count > 1) {
                        wk->cursorPos = 1;
                    } else {
                        wk->cursorPos = 0;
                    }
                } else {
                    wk->cursorPos = 0;
                }
            } else {
                do {
                    s32 next = wk->cursorPos + dir;

                    if (next > last) {
                        if (last == PARTY_LIST_CURSOR_CONFIRM && dir > 1 &&
                            previousPosition != PARTY_LIST_CURSOR_CONFIRM) {
                            wk->cursorPos = last;
                        } else {
                            wk->cursorPos = next - (last + 1);
                        }
                    } else if (next < 0) {
                        if (last == PARTY_LIST_CURSOR_CONFIRM && dir < 1) {
                            wk->cursorPos = last;
                        } else {
                            wk->cursorPos = wk->cursorPos + (last + 1) + dir;
                        }
                    } else {
                        wk->cursorPos += dir;
                    }
                    if (wk->cursorPos > 5 || PokemonListPlate_IsValid(wk, wk->plates[wk->cursorPos]) == TRUE) {
                        done = TRUE;
                    }
                } while (done == FALSE);
            }
            if (previousPosition != wk->cursorPos) {
                if (wk->cursorPos <= 5) {
                    PokemonList_ShowCursor(wk, wk->cursorPos);
                    PokemonListPlate_SetSelected(wk, wk->plates[wk->cursorPos], TRUE);
                } else {
                    PokemonListMenu_SetButtonActive(wk->buttons[(u8)(wk->cursorPos - 6)], TRUE);
                    CellActor_SetVisible(wk->cursor, FALSE);
                }
                if (previousPosition <= 5) {
                    PokemonListPlate_SetSelected(wk, wk->plates[previousPosition], FALSE);
                } else {
                    PokemonListMenu_SetButtonActive(wk->buttons[(u8)(previousPosition - 6)], FALSE);
                }
                wk->flashTimer = 12;
            }
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
        }
    }
    if (trg & PAD_BUTTON_B) {
        if ((PokemonList_IsBattle(wk) == FALSE || PokemonList_HasBattleCancelButton(wk) == TRUE) &&
            PokemonList_HasBackButton(wk) == TRUE) {
            wk->input = PARTY_LIST_INPUT_CANCEL;
            wk->pressedButton = wk->backButton;
            CellActor_SetSequence(wk->pressedButton, TOUCHBAR_ANIM_BACK_PRESS);
            wk->touch = FALSE;
        }
    } else if (trg & PAD_BUTTON_X) {
        if (wk->showCloseAndShortcut == TRUE) {
            wk->input = PARTY_LIST_INPUT_CLOSE;
            wk->pressedButton = wk->closeButton;
            CellActor_SetSequence(wk->pressedButton, TOUCHBAR_ANIM_CLOSE_PRESS);
            wk->touch = FALSE;
        }
    } else if (trg & PAD_BUTTON_Y) {
        if (wk->showCloseAndShortcut == TRUE) {
            wk->param->keyItemRegistered ^= 1;
            CellActor_SetSequence(wk->shortcutMark, wk->param->keyItemRegistered + TOUCHBAR_ANIM_SHORTCUT_OFF);
            GFL_SoundSEPlay(SEQ_SE_SYS_07);
            wk->touch = FALSE;
        }
    }
}

// Takes a touch of a plate or a button
static void PokemonList_HandleTouch(PokeListWork *wk) {
    u8 slots[PARTY_LIST_PLATE_COUNT];
    TouchRect plateRects[PARTY_LIST_PLATE_COUNT + 1];
    u8 count = 0;
    u8 i;
    s32 hit;

    for (i = 0; i < PARTY_LIST_PLATE_COUNT; i++) {
        if (PokemonListPlate_IsValid(wk, wk->plates[i]) == TRUE) {
            slots[count] = i;
            PokemonListPlate_GetTouchRect(wk, wk->plates[i], &plateRects[count]);
            count++;
        }
    }
    plateRects[count].top = TOUCH_RECT_END;
    hit = GFL_HIDGetTouchPressedRect(plateRects);
    if (hit != TOUCH_RECT_NONE) {
        if (wk->allowEggs == FALSE && hit <= 5 && PokemonListPlate_IsEgg(wk, wk->plates[hit]) == TRUE) {
            GFL_SoundSEPlay(SEQ_SE_BEEP);
        } else if (wk->state == PARTY_LIST_STATE_SELECT_ITEM_SWAP && hit <= 5 && hit == wk->selectPosition) {
            GFL_SoundSEPlay(SEQ_SE_BEEP);
        } else {
            s32 previousPosition;

            wk->input = PARTY_LIST_INPUT_SELECT_POKEMON;
            previousPosition = wk->cursorPos;
            wk->cursorPos = slots[hit];
            if (previousPosition <= 5) {
                PokemonListPlate_SetSelected(wk, wk->plates[previousPosition], FALSE);
            } else {
                PokemonListMenu_SetButtonActive(wk->buttons[(u8)(previousPosition - 6)], FALSE);
            }
            if (wk->cursorPos <= 5) {
                PokemonListPlate_SetSelected(wk, wk->plates[wk->cursorPos], TRUE);
            } else {
                PokemonListMenu_SetButtonActive(wk->buttons[(u8)(wk->cursorPos - 6)], TRUE);
                CellActor_SetVisible(wk->cursor, FALSE);
            }
            wk->flashTimer = 12;
        }
        wk->touch = TRUE;
    }
    if (hit == TOUCH_RECT_NONE) {
        TouchRect buttonRects[4] = {
            { 0, 0, 0, 0 },
            { 0, 0, 0, 0 },
            { 0, 0, 0, 0 },
            { TOUCH_RECT_END, 0, 0, 0 },
        };

        if (PokemonList_IsBattle(wk) == TRUE) {
            if (PokemonList_HasBattleCancelButton(wk) == TRUE) {
                buttonRects[1].top = 168;
                buttonRects[1].bottom = 192;
                buttonRects[1].left = 176;
                buttonRects[1].right = 255;
                buttonRects[0].top = 168;
                buttonRects[0].bottom = 192;
                buttonRects[0].left = 96;
                buttonRects[0].right = 176;
            } else {
                buttonRects[0].top = 168;
                buttonRects[0].bottom = 192;
                buttonRects[0].left = 176;
                buttonRects[0].right = 255;
            }
        } else {
            if (PokemonList_HasBackButton(wk) == TRUE) {
                buttonRects[1].top = 168;
                buttonRects[1].bottom = 192;
                buttonRects[1].left = 224;
                buttonRects[1].right = 248;
            }
            if (wk->showCloseAndShortcut == TRUE) {
                buttonRects[2].top = 168;
                buttonRects[2].bottom = 192;
                buttonRects[2].left = 208;
                buttonRects[2].right = 232;
            }
        }
        hit = GFL_HIDGetTouchPressedRect(buttonRects);
        if (hit != TOUCH_RECT_NONE) {
            wk->input = hit;
            wk->touch = TRUE;
            if (hit == PARTY_LIST_INPUT_CANCEL) {
                CellActor_SetSequence(wk->backButton, TOUCHBAR_ANIM_BACK_PRESS);
            }
        }
    }
    if (hit == TOUCH_RECT_NONE && wk->showCloseAndShortcut == TRUE) {
        TouchRect markRects[2] = {
            { 0, 0, 0, 0 },
            { TOUCH_RECT_END, 0, 0, 0 },
        };

        markRects[0].top = 168;
        markRects[0].bottom = 192;
        markRects[0].left = 184;
        markRects[0].right = 208;
        if (GFL_HIDGetTouchPressedRect(markRects) != TOUCH_RECT_NONE) {
            wk->param->keyItemRegistered ^= 1;
            CellActor_SetSequence(wk->shortcutMark, wk->param->keyItemRegistered + TOUCHBAR_ANIM_SHORTCUT_OFF);
            GFL_SoundSEPlay(SEQ_SE_SYS_07);
            wk->touch = TRUE;
        }
    }
}

// Shows the cursor on a plate
static void PokemonList_ShowCursor(PokeListWork *wk, s32 pos) {
    CellActorPosition actorPosition;

    PokemonListPlate_GetCursorPosition(wk, wk->plates[pos], &actorPosition);
    CellActor_SetSurfacePosition(wk->cursor, &actorPosition, 0);
    CellActor_SetVisible(wk->cursor, TRUE);
    CellActor_SetBgPriority(wk->cursor, 3);
    if (pos == 0) {
        CellActor_SetSequence(wk->cursor, CURSOR_ANIM_FIRST);
    } else {
        CellActor_SetSequence(wk->cursor, CURSOR_ANIM_OTHER);
    }
}

// Shows the second cursor on a plate, which marks the Pokémon picked first
static void PokemonList_ShowSubCursor(PokeListWork *wk, s32 pos) {
    CellActorPosition actorPosition;

    PokemonListPlate_GetCursorPosition(wk, wk->plates[pos], &actorPosition);
    CellActor_SetSurfacePosition(wk->subCursor, &actorPosition, 0);
    CellActor_SetVisible(wk->subCursor, TRUE);
    CellActor_SetBgPriority(wk->subCursor, 2);
    if (pos == 0) {
        CellActor_SetSequence(wk->subCursor, CURSOR_ANIM_SUB_FIRST);
    } else {
        CellActor_SetSequence(wk->subCursor, CURSOR_ANIM_SUB_OTHER);
    }
}

static void PokemonList_UpdateMenu(PokeListWork *wk) {
    switch (wk->subState) {
    case PARTY_LIST_SUBSTATE_INIT:
        PokemonList_BeginMenu(wk);
        wk->subState = PARTY_LIST_SUBSTATE_READ_INPUT;
        break;
    case PARTY_LIST_SUBSTATE_READ_INPUT: {
        u32 item;

        PokemonListMenu_Update(wk, wk->menu);
        item = PokemonListMenu_GetPicked(wk, wk->menu);
        if (item != PARTY_LIST_MENU_NONE) {
            wk->menuItem = item;
            wk->subState = PARTY_LIST_SUBSTATE_HANDLE_INPUT;
        }
        if (wk->param->forceExit == TRUE) {
            wk->subState = PARTY_LIST_SUBSTATE_HANDLE_INPUT;
        }
        break;
    }
    case PARTY_LIST_SUBSTATE_HANDLE_INPUT:
        PokemonList_EndMenu(wk);
        PokemonList_DoMenuItem(wk);
        break;
    }
}

// Dims the screen but the menu, for the menu to open
static void PokemonList_BeginMenu(PokeListWork *wk) {
    wk->state = PARTY_LIST_STATE_MENU;
    wk->subState = PARTY_LIST_SUBSTATE_INIT;
    G2x_SetBlendBrightness_(REG_BLDCNT_ADDR, GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ,
                            8);
    G2_SetWnd0Position(224, 168, 248, 192);
    G2_SetWnd0InsidePlane(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ,
                          FALSE);
    G2_SetWndOutsidePlane(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ,
                          TRUE);
    wk->glowPaused = TRUE;
    CellActor_SetVisible(wk->closeButton, FALSE);
    CellActor_SetVisible(wk->backButton, FALSE);
    CellActor_SetVisible(wk->shortcutMark, FALSE);
    GFL_BGSystemQueueScriptLoad(0);
    GCTX_HIDSetUsingTouch(wk->touch);
}

static void PokemonList_EndMenu(PokeListWork *wk) {
    PokemonListMenu_Close(wk, wk->menu);
    PokemonListMessage_Close(wk, wk->message);
    if (PokemonList_IsBattle(wk) == TRUE || PokemonList_HasBackButton(wk) == FALSE) {
        CellActor_SetVisible(wk->backButton, FALSE);
    } else {
        CellActor_SetVisible(wk->backButton, TRUE);
    }
    if (wk->menuItem != PARTY_LIST_MENU_ITEM && wk->menuItem != PARTY_LIST_MENU_MAIL) {
        G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_PLANEMASK_BG2 | GX_PLANEMASK_OBJ, GX_PLANEMASK_BG3, 16, 10);
        wk->glowPaused = FALSE;
    }
    GFL_BGSystemFillScriptAsync(0, 0);
    wk->touch = GCTX_HIDIsUsingTouch();
}

// Does what the menu item picked does
static void PokemonList_DoMenuItem(PokeListWork *wk) {
    if (wk->param->forceExit == TRUE) {
        wk->state = PARTY_LIST_STATE_EXIT_WAIT_BUTTON;
        return;
    }
    switch (wk->menuItem) {
    case PARTY_LIST_MENU_BACK:
        PokemonList_ShowCursor(wk, wk->cursorPos);
        wk->pkm = NULL;
        wk->state = PARTY_LIST_STATE_SELECT;
        PokemonList_ShowModeMessage(wk);
        break;
    case PARTY_LIST_MENU_SWITCH:
        PokemonList_ShowCursor(wk, wk->cursorPos);
        PokemonList_ShowSubCursor(wk, wk->cursorPos);
        wk->selectPosition = wk->cursorPos;
        wk->state = PARTY_LIST_STATE_SELECT_SWAP;
        wk->pkm = NULL;
        wk->showCloseAndShortcut = FALSE;
        PokemonListMessage_Open(wk, wk->message, PARTY_LIST_MESSAGE_WINDOW_SHORT);
        PokemonListMessage_Print(wk, wk->message, PartyList_Text_MoveWhere);
        PokemonList_RefreshCursor(wk);
        break;
    case PARTY_LIST_MENU_ITEM: {
        PartyPkm *pkm = PokemonParty_GetPkm(wk->param->party, wk->cursorPos);
        u16 item = PokemonParty_GetParam(pkm, PKM_PARAM_ITEM, NULL);
        u16 species = PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL);
        u32 itemMenus[2][5] = {
            { PARTY_LIST_MENU_GIVE, PARTY_LIST_MENU_TAKE, PARTY_LIST_MENU_MOVE_ITEM, PARTY_LIST_MENU_BACK,
              PARTY_LIST_MENU_END },
            { PARTY_LIST_MENU_GIVE, PARTY_LIST_MENU_TAKE, PARTY_LIST_MENU_BACK, PARTY_LIST_MENU_END },
        };

        PokemonList_BeginMenu(wk);
        PokemonListMessage_Open(wk, wk->message, PARTY_LIST_MESSAGE_WINDOW_MENU);
        PokemonListMessage_Print(wk, wk->message, PartyList_Text_WhatItem);
        if (item == ITEM_GRISEOUS_ORB && species == SPECIES_GIRATINA) {
            PokemonListMenu_Open(wk, wk->menu, itemMenus[1]);
        } else {
            PokemonListMenu_Open(wk, wk->menu, itemMenus[0]);
        }
        GFL_BGSystemLoadScript(0);
        break;
    }
    case PARTY_LIST_MENU_MAIL: {
        u32 mailMenu[5] = { PARTY_LIST_MENU_READ_MAIL, PARTY_LIST_MENU_TAKE_MAIL, PARTY_LIST_MENU_MOVE_MAIL,
                            PARTY_LIST_MENU_BACK, PARTY_LIST_MENU_END };

        PokemonList_BeginMenu(wk);
        PokemonListMessage_Open(wk, wk->message, PARTY_LIST_MESSAGE_WINDOW_MENU);
        PokemonListMessage_Print(wk, wk->message, PartyList_Text_WhatItem);
        PokemonListMenu_Open(wk, wk->menu, mailMenu);
        GFL_BGSystemLoadScript(0);
        break;
    }
    case PARTY_LIST_MENU_SUMMARY:
        wk->state = PARTY_LIST_STATE_EXIT_WAIT_BUTTON;
        wk->param->index = wk->cursorPos;
        wk->param->result = PARTY_LIST_RESULT_SUMMARY;
        break;
    case PARTY_LIST_MENU_ENTER: {
        Regulation *regulation = wk->param->regulation;
        BOOL full = FALSE;
        u32 result = PokemonListPlate_CheckEntry(wk, wk->plates[wk->cursorPos]);

        if (result == PARTY_LIST_ENTRY_CHECK_ALLOWED) {
            PokemonListPlate_SetEntry(wk, wk->plates[wk->cursorPos], wk->enteredCount);
            wk->enteredCount++;
            PokemonList_ShowModeMessage(wk);
            if (wk->enteredCount == regulation->maxCount) {
                full = TRUE;
            }
            wk->state = PARTY_LIST_STATE_SELECT;
        } else if (result == PARTY_LIST_ENTRY_CHECK_SAME_SPECIES) {
            PokemonList_ShowMessage(wk, PartyList_Text_IdenticalPokemonNotPermitted, TRUE,
                                    PokemonList_MessageDoneSelect);
            GFL_SoundSEPlay(SEQ_SE_BEEP);
        } else if (result == PARTY_LIST_ENTRY_CHECK_SAME_ITEM) {
            PokemonList_ShowMessage(wk, PartyList_Text_SomePokemonHoldingIdentical, TRUE,
                                    PokemonList_MessageDoneSelect);
            GFL_SoundSEPlay(SEQ_SE_BEEP);
        } else if (result == PARTY_LIST_ENTRY_CHECK_FULL) {
            PokemonList_ShowMessage(wk, regulation->maxCount + PartyList_Text_SixPokemonNeeded, TRUE,
                                    PokemonList_MessageDoneSelect);
            GFL_SoundSEPlay(SEQ_SE_BEEP);
        }
        wk->pkm = NULL;
        if (full == TRUE) {
            PokemonListPlate_SetSelected(wk, wk->plates[wk->cursorPos], FALSE);
            wk->cursorPos = PARTY_LIST_CURSOR_CONFIRM;
            if (wk->touch == FALSE) {
                PokemonListMenu_SetButtonActive(wk->buttons[(u8)(wk->cursorPos - 6)], TRUE);
                CellActor_SetVisible(wk->cursor, FALSE);
            }
        } else if (wk->touch == FALSE) {
            PokemonList_ShowCursor(wk, wk->cursorPos);
        }
        break;
    }
    case PARTY_LIST_MENU_WITHDRAW: {
        int entry = PokemonListPlate_GetEntry(wk->plates[wk->cursorPos]);
        u8 i;

        for (i = 0; i < PARTY_LIST_PLATE_COUNT; i++) {
            int other = PokemonListPlate_GetEntry(wk->plates[i]);

            if (other <= 5 && other > entry) {
                PokemonListPlate_SetEntry(wk, wk->plates[i], other - 1);
            }
        }
        PokemonListPlate_SetEntry(wk, wk->plates[wk->cursorPos], PARTY_LIST_ENTRY_ABLE);
        wk->enteredCount--;
        if (wk->touch == FALSE) {
            PokemonList_ShowCursor(wk, wk->cursorPos);
        }
        wk->pkm = NULL;
        wk->state = PARTY_LIST_STATE_SELECT;
        PokemonList_ShowModeMessage(wk);
        break;
    }
    case PARTY_LIST_MENU_TAKE: {
        u32 item = PokemonParty_GetParam(wk->pkm, PKM_PARAM_ITEM, NULL);

        PokemonList_UpdateArceusForm(wk, wk->pkm, 0);
        PokemonList_UpdateGenesectForm(wk, wk->pkm, 0);
        if (item == 0) {
            PokemonListMessage_CreateWordSet(wk, wk->message);
            PokemonListMessage_SetPkmName(wk, wk->message, 0, wk->pkm);
            PokemonList_ShowMessage(wk, PartyList_Text_IsntHoldingAnything, TRUE, PokemonList_MessageDoneSelect);
            PokemonListMessage_FreeWordSet(wk, wk->message);
        } else if (PokemonList_GetBagCount(wk, item) == 999) {
            PokemonList_ShowMessage(wk, PartyList_Text_BagFull, TRUE, PokemonList_MessageDoneSelect);
        } else {
            PokemonList_SetHeldItem(wk, wk->pkm, 0);
            PokemonListPlate_Redraw(wk, wk->plates[wk->cursorPos]);
            PokemonListMessage_CreateWordSet(wk, wk->message);
            PokemonListMessage_SetPkmName(wk, wk->message, 0, wk->pkm);
            PokemonListMessage_SetItemName(wk, wk->message, 1, item);
            if (PokemonListDemo_CanBecomeAltered(wk, wk->pkm) == TRUE) {
                PokemonListDemo_SetAltered(wk, wk->pkm);
                PokemonList_ShowMessage(wk, PartyList_Text_ReceivedFrom, TRUE, PokemonList_MessageDoneDemo);
                wk->demo = PARTY_LIST_DEMO_GIRATINA_ALTERED;
            } else {
                PokemonList_ShowMessage(wk, PartyList_Text_ReceivedFrom, TRUE, PokemonList_MessageDoneSelect);
            }
            PokemonListMessage_FreeWordSet(wk, wk->message);
        }
        break;
    }
    case PARTY_LIST_MENU_MOVE_ITEM:
    case PARTY_LIST_MENU_MOVE_MAIL: {
        u32 item = PokemonParty_GetParam(wk->pkm, PKM_PARAM_ITEM, NULL);

        PokemonList_UpdateArceusForm(wk, wk->pkm, 0);
        PokemonList_UpdateGenesectForm(wk, wk->pkm, 0);
        PokemonListPlate_Redraw(wk, wk->plates[wk->cursorPos]);
        if (item == 0) {
            PokemonListMessage_CreateWordSet(wk, wk->message);
            PokemonListMessage_SetPkmName(wk, wk->message, 0, wk->pkm);
            PokemonList_ShowMessage(wk, PartyList_Text_IsntHoldingAnything, TRUE, PokemonList_MessageDoneSelect);
            PokemonListMessage_FreeWordSet(wk, wk->message);
        } else {
            PokemonListMessage_CreateWordSet(wk, wk->message);
            PokemonListMessage_SetPkmName(wk, wk->message, 0, wk->pkm);
            PokemonListMessage_SetItemName(wk, wk->message, 1, item);
            PokemonList_ShowCursor(wk, wk->cursorPos);
            PokemonList_ShowSubCursor(wk, wk->cursorPos);
            wk->selectPosition = wk->cursorPos;
            wk->state = PARTY_LIST_STATE_SELECT_ITEM_SWAP;
            wk->pkm = NULL;
            wk->showCloseAndShortcut = FALSE;
            PokemonListMessage_Open(wk, wk->message, PARTY_LIST_MESSAGE_WINDOW_SHORT);
            PokemonListMessage_Print(wk, wk->message, PartyList_Text_MoveWhere);
            PokemonList_RefreshCursor(wk);
        }
        break;
    }
    case PARTY_LIST_MENU_CHOOSE:
        wk->state = PARTY_LIST_STATE_EXIT_WAIT_BUTTON;
        wk->param->index = wk->cursorPos;
        wk->param->result = PARTY_LIST_RESULT_DONE;
        break;
    case PARTY_LIST_MENU_GIVE:
        wk->state = PARTY_LIST_STATE_EXIT_WAIT_BUTTON;
        wk->param->index = wk->cursorPos;
        wk->param->result = PARTY_LIST_RESULT_GIVE_ITEM;
        break;
    case PARTY_LIST_MENU_READ_MAIL:
        wk->state = PARTY_LIST_STATE_EXIT_WAIT_BUTTON;
        wk->param->index = wk->cursorPos;
        wk->param->result = PARTY_LIST_RESULT_READ_MAIL;
        break;
    case PARTY_LIST_MENU_TAKE_MAIL:
        PokemonList_ShowMessage(wk, PartyList_Text_SendRemovedMailPc, FALSE, PokemonList_AskTakeMail);
        break;
    case PARTY_LIST_MENU_SELECT:
        wk->state = PARTY_LIST_STATE_EXIT_WAIT_BUTTON;
        wk->param->index = wk->cursorPos;
        wk->param->result = PARTY_LIST_RESULT_DONE;
        break;
    case PARTY_LIST_MENU_MOVE1:
    case PARTY_LIST_MENU_MOVE2:
    case PARTY_LIST_MENU_MOVE3:
    case PARTY_LIST_MENU_MOVE4:
        if (wk->param->mode == PARTY_LIST_MODE_USE_ITEM) {
            if (StatusRecover_CanUseItem(wk->pkm, wk->param->item, wk->menuItem - PARTY_LIST_MENU_MOVE1, wk->heapId) ==
                TRUE) {
                u32 move = PokemonParty_GetParam(wk->pkm, PKM_PARAM_MOVE1 + wk->menuItem - PARTY_LIST_MENU_MOVE1, NULL);

                GFL_BGSystemLoadScript(0);
                PokemonList_ShowItemResult(wk, move);
                StatusRecover_UseItem(wk->pkm, wk->param->item, wk->menuItem - PARTY_LIST_MENU_MOVE1, wk->param->zoneId,
                                      wk->heapId);
                PokemonListPlate_Redraw(wk, wk->plates[wk->cursorPos]);
                PokemonList_SubFromBag(wk, wk->param->item);
                GFL_SoundSEPlay(SEQ_SE_RECOVERY);
            } else {
                PokemonList_ShowItemUseless(wk);
            }
        } else {
            u32 hm = PokemonList_GetHMResult(wk->pkm, wk->menuItem - PARTY_LIST_MENU_MOVE1);

            if (hm == PARTY_LIST_RESULT_MILK_DRINK || hm == PARTY_LIST_RESULT_SOFTBOILED) {
                if (IsZoneNormal(wk->param->zoneId) == FALSE) {
                    PokemonList_ShowMessage(wk, PartyList_Text_CantUseHere, TRUE, PokemonList_MessageDoneSelect);
                } else {
                    u32 maxHp = PokemonParty_GetParam(wk->pkm, PKM_PARAM_MAX_HP, NULL);
                    u32 hp = PokemonParty_GetParam(wk->pkm, PKM_PARAM_HP, NULL);

                    if (hp > maxHp / 5) {
                        PokemonList_ShowCursor(wk, wk->cursorPos);
                        PokemonList_ShowSubCursor(wk, wk->cursorPos);
                        wk->selectPosition2 = wk->cursorPos;
                        wk->pkm = NULL;
                        wk->state = PARTY_LIST_STATE_SELECT_HP_SHARE;
                        wk->showCloseAndShortcut = FALSE;
                        PokemonListMessage_Open(wk, wk->message, PARTY_LIST_MESSAGE_WINDOW_SHORT);
                        PokemonListMessage_Print(wk, wk->message, PartyList_Text_UseWhichPokemon_2);
                        PokemonList_RefreshCursor(wk);
                    } else {
                        PokemonList_ShowMessage(wk, PartyList_Text_NotEnoughHp, TRUE, PokemonList_MessageDoneSelect);
                    }
                }
            } else {
                switch (CheckAllowHMEvent(hm - PARTY_LIST_RESULT_CUT, &wk->param->action)) {
                case PARTY_LIST_HM_CHECK_ALLOWED:
                    wk->state = PARTY_LIST_STATE_EXIT_WAIT_BUTTON;
                    wk->param->index = wk->cursorPos;
                    wk->param->result = hm;
                    break;
                case PARTY_LIST_HM_CHECK_UNAVAILABLE:
                    PokemonList_ShowMessage(wk, PartyList_Text_CantUseHere, TRUE, PokemonList_MessageDoneSelect);
                    break;
                case PARTY_LIST_HM_CHECK_BADGE_REQUIRED:
                    PokemonList_ShowMessage(wk, PartyList_Text_CantUsedUntilNew, TRUE, PokemonList_MessageDoneSelect);
                    break;
                case PARTY_LIST_HM_CHECK_WITH_PARTNER:
                    PokemonListMessage_CreateWordSet(wk, wk->message);
                    PokemonListMessage_SetMoveName(wk, wk->message, 0, *(sHMMoves + hm - PARTY_LIST_RESULT_CUT));
                    PokemonList_ShowMessage(wk, PartyList_Text_CannotUsedWhenSomeone, TRUE,
                                            PokemonList_MessageDoneSelect);
                    PokemonListMessage_FreeWordSet(wk, wk->message);
                    break;
                case PARTY_LIST_HM_CHECK_ALREADY_SURFING:
                    PokemonList_ShowMessage(wk, PartyList_Text_YoureAlreadySurfing, TRUE,
                                            PokemonList_MessageDoneSelect);
                    break;
                }
            }
        }
        break;
    default:
        PokemonList_ShowCursor(wk, wk->cursorPos);
        wk->pkm = NULL;
        wk->state = PARTY_LIST_STATE_SELECT;
        PokemonList_ShowModeMessage(wk);
        break;
    }
}

// Waits for the message to be read
static void PokemonList_WaitMessage(PokeListWork *wk) {
    if (PokemonListMessage_IsDone(wk, wk->message) == TRUE) {
        if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
            wk->touch = FALSE;
        }
        if (GFL_HIDIsTouchPressed() == TRUE) {
            wk->touch = TRUE;
        }
        wk->messageDoneFunction(wk);
    }
}

void PokemonList_ShowMessage(PokeListWork *wk, u32 msgId, BOOL waitInput, void (*doneFunction)(PokeListWork *wk)) {
    wk->state = PARTY_LIST_STATE_MESSAGE;
    wk->messageWaitInput = waitInput;
    wk->messageDoneFunction = doneFunction;
    PokemonListMessage_Open(wk, wk->message, PARTY_LIST_MESSAGE_WINDOW_WIDE);
    PokemonListMessage_PrintStream(wk, wk->message, msgId, waitInput);
    CellActor_SetVisible(wk->backButton, FALSE);
    CellActor_SetVisible(wk->closeButton, FALSE);
    CellActor_SetVisible(wk->shortcutMark, FALSE);
}

static void PokemonList_UpdateSubMenu(PokeListWork *wk) {
    u32 item;

    PokemonListMenu_Update(wk, wk->menu);
    item = PokemonListMenu_GetPicked(wk, wk->menu);
    if (item != PARTY_LIST_MENU_NONE) {
        wk->menuFunction(wk, item);
        PokemonListMenu_Close(wk, wk->menu);
    }
}

static void PokemonList_OpenSubMenu(PokeListWork *wk, void (*func)(PokeListWork *wk, u32 item)) {
    wk->state = PARTY_LIST_STATE_SUBMENU;
    wk->menuFunction = func;
    PokemonListMenu_OpenYesNumber(wk, wk->menu);
}

// Slides the plates of the two Pokémon being swapped out, swaps them, and slides them back in
static void PokemonList_UpdateSwap(PokeListWork *wk) {
    switch (wk->subState) {
    case PARTY_LIST_SUBSTATE_SWAP_OUT:
        PokemonListPlate_ClearSlid(wk, wk->plates[wk->cursorPos], wk->swapStep);
        PokemonListPlate_ClearSlid(wk, wk->plates[wk->selectPosition], wk->swapStep);
        wk->swapStep++;
        PokemonListPlate_DrawSlid(wk, wk->plates[wk->cursorPos], wk->swapStep);
        PokemonListPlate_DrawSlid(wk, wk->plates[wk->selectPosition], wk->swapStep);
        if (wk->swapStep >= 16) {
            PokemonParty_SwapPkms(wk->param->party, wk->cursorPos, wk->selectPosition, wk->heapId);
            PokemonListPlate_SetPkm(wk, wk->plates[wk->cursorPos], PokemonParty_GetPkm(wk->param->party, wk->cursorPos),
                                    wk->swapStep);
            PokemonListPlate_SetPkm(wk, wk->plates[wk->selectPosition],
                                    PokemonParty_GetPkm(wk->param->party, wk->selectPosition), wk->swapStep);
            wk->subState = PARTY_LIST_SUBSTATE_SWAP_IN;
            GFL_SoundSEPlay(SEQ_SE_SYS_03);
        }
        break;
    case PARTY_LIST_SUBSTATE_SWAP_IN:
        PokemonListPlate_ClearSlid(wk, wk->plates[wk->cursorPos], wk->swapStep);
        PokemonListPlate_ClearSlid(wk, wk->plates[wk->selectPosition], wk->swapStep);
        wk->swapStep--;
        PokemonListPlate_DrawSlid(wk, wk->plates[wk->cursorPos], wk->swapStep);
        PokemonListPlate_DrawSlid(wk, wk->plates[wk->selectPosition], wk->swapStep);
        if (wk->swapStep == 0) {
            PokemonList_EndSwap(wk);
        }
        break;
    }
}

static void PokemonList_StartSwap(PokeListWork *wk) {
    wk->state = PARTY_LIST_STATE_SWAP;
    wk->subState = PARTY_LIST_SUBSTATE_SWAP_OUT;
    wk->swapStep = 0;
    GFL_SoundSEPlay(SEQ_SE_SYS_02);
    CellActor_SetVisible(wk->cursor, FALSE);
    CellActor_SetVisible(wk->subCursor, FALSE);
}

static void PokemonList_EndSwap(PokeListWork *wk) {
    wk->pkm = NULL;
    wk->state = PARTY_LIST_STATE_SELECT;
    PokemonList_ShowCursor(wk, wk->cursorPos);
    PokemonListPlate_SetSelected(wk, wk->plates[wk->selectPosition], FALSE);
    CellActor_SetVisible(wk->subCursor, FALSE);
    wk->selectPosition = PARTY_LIST_CURSOR_NONE;
    wk->param->index = wk->cursorPos;
    PokemonList_ShowModeMessage(wk);
}

// The result that a move used outside battle ends the list with, or 0 for a move that can't be
u32 PokemonList_GetHMResult(PartyPkm *pkm, u8 slot) {
    switch (PokemonParty_GetParam(pkm, PKM_PARAM_MOVE1 + slot, NULL)) {
    case MOVE_CUT:
        return PARTY_LIST_RESULT_CUT;
    case MOVE_FLY:
        return PARTY_LIST_RESULT_FLY;
    case MOVE_SURF:
        return PARTY_LIST_RESULT_SURF;
    case MOVE_STRENGTH:
        return PARTY_LIST_RESULT_STRENGTH;
    case MOVE_WATERFALL:
        return PARTY_LIST_RESULT_WATERFALL;
    case MOVE_FLASH:
        return PARTY_LIST_RESULT_FLASH;
    case MOVE_TELEPORT:
        return PARTY_LIST_RESULT_TELEPORT;
    case MOVE_DIG:
        return PARTY_LIST_RESULT_DIG;
    case MOVE_SWEET_SCENT:
        return PARTY_LIST_RESULT_SWEET_SCENT;
    case MOVE_CHATTER:
        return PARTY_LIST_RESULT_CHATTER;
    case MOVE_DIVE:
        return PARTY_LIST_RESULT_DIVE;
    case MOVE_MILK_DRINK:
        return PARTY_LIST_RESULT_MILK_DRINK;
    case MOVE_SOFTBOILED:
        return PARTY_LIST_RESULT_SOFTBOILED;
    }
    return PARTY_LIST_RESULT_DONE;
}

BOOL PokemonList_IsBattle(PokeListWork *wk) {
    if (wk->param->mode == PARTY_LIST_MODE_BATTLE_TEAM || wk->param->mode == PARTY_LIST_MODE_BATTLE_TEAM_CANCEL ||
        wk->param->mode == PARTY_LIST_MODE_BATTLE_INSTITUTE) {
        return TRUE;
    }
    return FALSE;
}

// Whether the cancel button is shown next to the battle's decide button
static BOOL PokemonList_HasBattleCancelButton(PokeListWork *wk) {
    if (wk->param->mode == PARTY_LIST_MODE_BATTLE_TEAM) {
        return FALSE;
    }
    return TRUE;
}

static BOOL PokemonList_HasBackButton(PokeListWork *wk) {
    if (wk->param->mode == PARTY_LIST_MODE_SELECT_EGG) {
        return FALSE;
    }
    return TRUE;
}

// Whether a Pokémon can learn the move to teach: 0 into an empty slot, 1 in place of a move, 2 not at all, and 3 if
// it knows it already
u32 PokemonList_CheckLearnMove(PokeListWork *wk, PartyPkm *pkm, u8 pos) {
    u8 i;
    BOOL hasEmptySlot = FALSE;
    u32 ret;

    if (wk->wasTutorMode == TRUE) {
        u32 moveA = wk->param->move;
        u32 moveB;
        u32 moveC;

        if (moveA == PARTY_LIST_MOVE_ULTIMATE) {
            moveA = MOVE_FRENZY_PLANT;
            moveB = MOVE_BLAST_BURN;
            moveC = MOVE_HYDRO_CANNON;
        } else if (moveA == PARTY_LIST_MOVE_PLEDGE) {
            moveA = MOVE_GRASS_PLEDGE;
            moveB = MOVE_FIRE_PLEDGE;
            moveC = MOVE_WATER_PLEDGE;
        } else {
            moveB = moveA;
            moveC = moveA;
        }
        for (i = 0; i < 4; i++) {
            u32 move = PokemonParty_GetParam(pkm, PKM_PARAM_MOVE1 + i, NULL);

            if (move == moveA || move == moveB || move == moveC) {
                return PARTY_LIST_LEARN_KNOWN;
            }
            if (move == 0) {
                hasEmptySlot = TRUE;
            }
        }
        if (wk->param->learnable & (1 << pos)) {
            if (hasEmptySlot == TRUE) {
                return PARTY_LIST_LEARN_EMPTY_SLOT;
            }
            return PARTY_LIST_LEARN_REPLACE_MOVE;
        }
        return PARTY_LIST_LEARN_UNABLE;
    }
    for (i = 0; i < 4; i++) {
        u32 move = PokemonParty_GetParam(pkm, PKM_PARAM_MOVE1 + i, NULL);

        if (move == wk->param->move) {
            return PARTY_LIST_LEARN_KNOWN;
        }
        if (move == 0) {
            hasEmptySlot = TRUE;
        }
    }
    if (wk->param->item != 0) {
        u8 tm = PML_ItemGetTMBitMask(wk->param->item);

        if (tm != TM_INDEX_NONE && canPkmLearnTM_Wrapper(pkm, tm) == TRUE) {
            ret = PARTY_LIST_LEARN_EMPTY_SLOT;
            if (hasEmptySlot != TRUE) {
                ret = PARTY_LIST_LEARN_REPLACE_MOVE;
            }
            return ret;
        }
        return PARTY_LIST_LEARN_UNABLE;
    }
    ret = PARTY_LIST_LEARN_EMPTY_SLOT;
    if (hasEmptySlot != TRUE) {
        ret = PARTY_LIST_LEARN_REPLACE_MOVE;
    }
    return ret;
}

BOOL PokemonList_CanEvolveWithItem(PokeListWork *wk, PartyPkm *pkm, u16 item) {
    return CheckEvolveSpecies(wk->param->party, pkm, EVO_CHECK_ITEM, item, wk->param->season, NULL, wk->heapId);
}

void PokemonList_PrintString(PokeListWork *wk, BmpWin *window, u16 msgId, u16 x, s16 y, u16 color) {
    StrBuf *str = GFL_MessageDataLoadStringBufferNew(wk->msgData, msgId);

    PrintQueue_PrintColor(wk->printQueue, BmpWindow_GetBitmap(window), x, y, str, wk->font, color);
    GFL_StringBufFree(str);
}

void PokemonList_PrintStringSmall(PokeListWork *wk, BmpWin *window, u32 msgId, int x, s16 y, u16 color) {
    StrBuf *str = GFL_MessageDataLoadStringBufferNew(wk->msgData, msgId);

    PrintQueue_PrintColor(wk->printQueue, BmpWindow_GetBitmap(window), x, y, str, wk->smallFont, color);
    GFL_StringBufFree(str);
}

// Draws a string at once, without the print queue
void PokemonList_DrawStringSmall(PokeListWork *wk, BmpWin *window, u32 msgId, int x, s16 y, u16 color) {
    StrBuf *str = GFL_MessageDataLoadStringBufferNew(wk->msgData, msgId);

    GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(window), x, y, str, wk->smallFont, color);
    GFL_StringBufFree(str);
}

void PokemonList_PrintWordSetString(PokeListWork *wk, BmpWin *window, WordSet *wordSet, u32 msgId, s16 x, s16 y,
                                    u16 color) {
    StrBuf *buf = GFL_StringBufCreate(16, wk->heapId);
    StrBuf *str = GFL_MessageDataLoadStringBufferNew(wk->msgData, msgId);

    GFL_WordSetFormatStringBuffer(wordSet, buf, str);
    PrintQueue_PrintColor(wk->printQueue, BmpWindow_GetBitmap(window), x, y, buf, wk->font, color);
    GFL_StringBufFree(str);
    GFL_StringBufFree(buf);
}

void PokemonList_PrintWordSetStringSmall(PokeListWork *wk, BmpWin *window, WordSet *wordSet, u32 msgId, s16 x, s16 y,
                                         u16 color) {
    StrBuf *buf = GFL_StringBufCreate(16, wk->heapId);
    StrBuf *str = GFL_MessageDataLoadStringBufferNew(wk->msgData, msgId);

    GFL_WordSetFormatStringBuffer(wordSet, buf, str);
    PrintQueue_PrintColor(wk->printQueue, BmpWindow_GetBitmap(window), x, y, buf, wk->smallFont, color);
    GFL_StringBufFree(str);
    GFL_StringBufFree(buf);
}

void PokemonList_DrawWordSetStringSmall(PokeListWork *wk, BmpWin *window, WordSet *wordSet, u32 msgId, s16 x, s16 y,
                                        u16 color) {
    StrBuf *buf = GFL_StringBufCreate(16, wk->heapId);
    StrBuf *str = GFL_MessageDataLoadStringBufferNew(wk->msgData, msgId);

    GFL_WordSetFormatStringBuffer(wordSet, buf, str);
    GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(window), x, y, buf, wk->smallFont, color);
    GFL_StringBufFree(str);
    GFL_StringBufFree(buf);
}

// Called once a message is read: back to picking a Pokémon
void PokemonList_MessageDoneSelect(PokeListWork *wk) {
    PokemonListMessage_Close(wk, wk->message);
    wk->state = PARTY_LIST_STATE_SELECT;
    PokemonList_ShowModeMessage(wk);
}

// Called once a message is read: the list ends
void PokemonList_MessageDoneExit(PokeListWork *wk) {
    wk->state = PARTY_LIST_STATE_EXIT_WAIT_BUTTON;
}

// Called once a message about using an item is read: back to picking a Pokémon, if there are items left
void PokemonList_MessageDoneItem(PokeListWork *wk) {
    if (PokemonList_GetBagCount(wk, wk->param->item)) {
        PokemonListMessage_Close(wk, wk->message);
        wk->state = PARTY_LIST_STATE_SELECT;
        PokemonList_ShowModeMessage(wk);
    } else {
        PokemonListMessage_Close(wk, wk->message);
        PokemonListMessage_CreateWordSet(wk, wk->message);
        PokemonListMessage_SetItemName(wk, wk->message, 0, wk->param->item);
        PokemonList_ShowMessage(wk, PartyList_Text_UsedLast, TRUE, PokemonList_MessageDoneExit);
        PokemonListMessage_FreeWordSet(wk, wk->message);
    }
}

// Asks whether to replace an old move with the new one
void PokemonList_AskReplaceMove(PokeListWork *wk) {
    PokemonList_OpenSubMenu(wk, PokemonList_AnswerReplaceMove);
}

static void PokemonList_AnswerReplaceMove(PokeListWork *wk, u32 item) {
    PokemonListMessage_Close(wk, wk->message);
    if (item == PARTY_LIST_MENU_YES) {
        if (wk->param->mode == PARTY_LIST_MODE_USE_ITEM || wk->param->mode == PARTY_LIST_MODE_REPLACE_LEVEL_MOVE) {
            wk->param->result = PARTY_LIST_RESULT_REPLACE_LEVEL_MOVE;
        } else {
            wk->param->result = PARTY_LIST_RESULT_REPLACE_TM_MOVE;
        }
        PokemonList_ShowMessage(wk, PartyList_Text_WhichMoveShouldForgotten, TRUE, PokemonList_MessageDoneExit);
    } else {
        PokemonListMessage_CreateWordSet(wk, wk->message);
        PokemonListMessage_SetMoveName(wk, wk->message, 1, wk->param->move);
        PokemonList_ShowMessage(wk, PartyList_Text_GiveUpLearningMove, FALSE, PokemonList_AskCancelLearning);
        PokemonListMessage_FreeWordSet(wk, wk->message);
    }
}

// Asks whether to give up learning the new move
static void PokemonList_AskCancelLearning(PokeListWork *wk) {
    PokemonList_OpenSubMenu(wk, PokemonList_AnswerCancelLearning);
}

static void PokemonList_AnswerCancelLearning(PokeListWork *wk, u32 item) {
    PokemonListMessage_Close(wk, wk->message);
    if (item == PARTY_LIST_MENU_YES) {
        wk->param->result = PARTY_LIST_RESULT_ITEM_DONE;
        PokemonListMessage_CreateWordSet(wk, wk->message);
        PokemonListMessage_SetPkmName(wk, wk->message, 0, wk->pkm);
        PokemonListMessage_SetMoveName(wk, wk->message, 1, wk->param->move);
        if (wk->param->mode == PARTY_LIST_MODE_USE_ITEM || wk->param->mode == PARTY_LIST_MODE_REPLACE_LEVEL_MOVE) {
            PokemonList_ShowMessage(wk, PartyList_Text_DidNotLearn, TRUE, PokemonList_LearnMessageDone);
        } else {
            PokemonList_ShowMessage(wk, PartyList_Text_DidNotLearn, TRUE, PokemonList_MessageDoneExit);
        }
        PokemonListMessage_FreeWordSet(wk, wk->message);
    } else {
        PokemonListMessage_CreateWordSet(wk, wk->message);
        PokemonListMessage_SetPkmName(wk, wk->message, 0, wk->pkm);
        PokemonListMessage_SetMoveName(wk, wk->message, 1, wk->param->move);
        PokemonList_ShowMessage(wk, PartyList_Text_WantsLearnMoveHowever, FALSE, PokemonList_AskReplaceMove);
        PokemonListMessage_FreeWordSet(wk, wk->message);
    }
}

// The move was forgotten: the new one takes its slot
static void PokemonList_LearnInSlot(PokeListWork *wk) {
    PokemonListMessage_Close(wk, wk->message);
    PokemonListMessage_CreateWordSet(wk, wk->message);
    PokemonListMessage_SetPkmName(wk, wk->message, 0, wk->pkm);
    PokemonListMessage_SetMoveName(wk, wk->message, 1, wk->param->move);
    if (wk->param->mode == PARTY_LIST_MODE_USE_ITEM || wk->param->mode == PARTY_LIST_MODE_REPLACE_LEVEL_MOVE) {
        PokemonList_ShowMessage(wk, PartyList_Text_Learned, TRUE, PokemonList_LearnMessageDone);
    } else {
        PokemonList_ShowMessage(wk, PartyList_Text_Learned, TRUE, PokemonList_MessageDoneExit);
        PokemonList_RaiseFriendship(wk, wk->pkm);
        wk->param->result = PARTY_LIST_RESULT_ITEM_DONE;
    }
    PokemonListMessage_FreeWordSet(wk, wk->message);
    PokemonList_SetMove(wk, wk->pkm, wk->param->moveSlot);
}

// Asks whether to swap the item held for the one given
static void PokemonList_AskSwapItem(PokeListWork *wk) {
    PokemonList_OpenSubMenu(wk, PokemonList_AnswerSwapItem);
}

static void PokemonList_AnswerSwapItem(PokeListWork *wk, u32 item) {
    if (item == PARTY_LIST_MENU_YES) {
        u32 heldItem = PokemonParty_GetParam(wk->pkm, PKM_PARAM_ITEM, NULL);

        if (PokemonList_GetBagCount(wk, heldItem) == 999) {
            if (wk->param->mode == PARTY_LIST_MODE_GIVE_FROM_BAG) {
                wk->param->mode = PARTY_LIST_MODE_FIELD;
                PokemonListMessage_Close(wk, wk->message);
                PokemonList_ShowMessage(wk, PartyList_Text_BagFull, TRUE, PokemonList_MessageDoneSelect);
            } else {
                wk->state = PARTY_LIST_STATE_EXIT_WAIT_BUTTON;
                PokemonListMessage_Close(wk, wk->message);
                PokemonList_ShowMessage(wk, PartyList_Text_BagFull, TRUE, PokemonList_MessageDoneExit);
            }
        } else if (PML_ItemIsMail(wk->param->item) == TRUE) {
            wk->param->index = wk->cursorPos;
            wk->state = PARTY_LIST_STATE_EXIT_WAIT_BUTTON;
            wk->param->result = PARTY_LIST_RESULT_WRITE_MAIL;
        } else {
            BOOL griseousForm;
            BOOL plateForm;

            PokemonListMessage_Close(wk, wk->message);
            PokemonList_SetHeldItem(wk, wk->pkm, wk->param->item);
            PokemonListPlate_Redraw(wk, wk->plates[wk->cursorPos]);
            PokemonList_UpdateArceusForm(wk, wk->pkm, wk->param->item);
            PokemonList_UpdateGenesectForm(wk, wk->pkm, wk->param->item);
            griseousForm = PokemonListDemo_CanBecomeOrigin(wk, wk->pkm);
            plateForm = PokemonListDemo_CanBecomeAltered(wk, wk->pkm);
            PokemonListMessage_CreateWordSet(wk, wk->message);
            PokemonListMessage_SetItemName(wk, wk->message, 1, heldItem);
            PokemonListMessage_SetItemName(wk, wk->message, 2, wk->param->item);
            if (wk->param->mode == PARTY_LIST_MODE_GIVE_FROM_BAG) {
                wk->param->mode = PARTY_LIST_MODE_FIELD;
                if (griseousForm == TRUE) {
                    PokemonListDemo_SetOrigin(wk, wk->pkm);
                    PokemonList_ShowMessage(wk, PartyList_Text_TakenReplaced, TRUE, PokemonList_MessageDoneDemo);
                    wk->demo = PARTY_LIST_DEMO_GIRATINA_ORIGIN;
                } else if (plateForm == TRUE) {
                    PokemonListDemo_SetAltered(wk, wk->pkm);
                    PokemonList_ShowMessage(wk, PartyList_Text_TakenReplaced, TRUE, PokemonList_MessageDoneDemo);
                    wk->demo = PARTY_LIST_DEMO_GIRATINA_ALTERED;
                } else {
                    PokemonList_ShowMessage(wk, PartyList_Text_TakenReplaced, TRUE, PokemonList_MessageDoneSelect);
                }
            } else {
                wk->param->result = PARTY_LIST_RESULT_ITEM_DONE;
                if (griseousForm == TRUE) {
                    PokemonListDemo_SetOrigin(wk, wk->pkm);
                    PokemonList_ShowMessage(wk, PartyList_Text_TakenReplaced, TRUE, PokemonList_MessageDoneDemo);
                    wk->demo = PARTY_LIST_DEMO_GIRATINA_ORIGIN;
                } else if (plateForm == TRUE) {
                    PokemonListDemo_SetAltered(wk, wk->pkm);
                    PokemonList_ShowMessage(wk, PartyList_Text_TakenReplaced, TRUE, PokemonList_MessageDoneDemo);
                    wk->demo = PARTY_LIST_DEMO_GIRATINA_ALTERED;
                } else {
                    PokemonList_ShowMessage(wk, PartyList_Text_TakenReplaced, TRUE, PokemonList_MessageDoneExit);
                }
            }
            PokemonListMessage_FreeWordSet(wk, wk->message);
        }
    } else if (wk->param->mode == PARTY_LIST_MODE_GIVE_FROM_BAG) {
        wk->param->mode = PARTY_LIST_MODE_FIELD;
        PokemonListMessage_Close(wk, wk->message);
        wk->state = PARTY_LIST_STATE_SELECT;
        PokemonList_ShowModeMessage(wk);
    } else {
        wk->state = PARTY_LIST_STATE_EXIT_WAIT_BUTTON;
    }
}

// The user's HP has gone down: the HP it shares is given to the Pokémon picked, whose HP goes up next
static void PokemonList_ShareHpDone(PokeListWork *wk) {
    PartyPkm *user = PokemonParty_GetPkm(wk->param->party, wk->selectPosition2);
    // Read but not used
    u32 userHp = PokemonParty_GetParam(user, PKM_PARAM_HP, NULL);
    u32 userMaxHp = PokemonParty_GetParam(user, PKM_PARAM_MAX_HP, NULL);
    PartyPkm *target = PokemonParty_GetPkm(wk->param->party, wk->param->index);
    u32 hp = PokemonParty_GetParam(wk->pkm, PKM_PARAM_HP, NULL);
    u32 maxHp = PokemonParty_GetParam(wk->pkm, PKM_PARAM_MAX_HP, NULL);

    wk->cursorPos = wk->param->index;
    if (hp + userMaxHp / 5 > maxHp) {
        PokemonParty_SetParam(target, PKM_PARAM_HP, maxHp);
    } else {
        PokemonParty_SetParam(target, PKM_PARAM_HP, hp + userMaxHp / 5);
    }
    wk->hpDoneFunction = PokemonList_ShareHpEnd;
    wk->state = PARTY_LIST_STATE_HP_CHANGE_START;
    wk->playHealSe = TRUE;
}

static void PokemonList_ShareHpEnd(PokeListWork *wk) {
    u16 hp = PokemonListPlate_GetHp(wk, wk->plates[wk->param->index]);

    wk->cursorPos = wk->param->index;
    PokemonListMessage_CreateWordSet(wk, wk->message);
    PokemonListMessage_SetPkmName(wk, wk->message, 0, wk->pkm);
    if (wk->previousHp != 0) {
        PokemonListMessage_SetNumber(wk, wk->message, 1, hp - wk->previousHp, 3);
        PokemonList_ShowMessage(wk, PartyList_Text_SHpRestoredBy, TRUE, PokemonList_MessageDoneSelect);
    }
    PokemonListMessage_FreeWordSet(wk, wk->message);
}

// Asks whether to take the mail
static void PokemonList_AskTakeMail(PokeListWork *wk) {
    PokemonList_OpenSubMenu(wk, PokemonList_AnswerTakeMail);
}

static void PokemonList_AnswerTakeMail(PokeListWork *wk, u32 item) {
    PokemonListMessage_Close(wk, wk->message);
    if (item == PARTY_LIST_MENU_YES) {
        s32 slot = MailBox_GetFreeSlot(wk->param->mailbox, 0);

        if (slot >= 0) {
            MailData *mail = CreateMailData(wk->heapId);

            PokemonParty_GetParam(wk->pkm, PKM_PARAM_MAIL, mail);
            MailBox_SetMail(wk->param->mailbox, 0, slot, mail);
            GFL_HeapFree(mail);
            PokemonParty_SetParam(wk->pkm, PKM_PARAM_ITEM, 0);
            PokemonListPlate_Redraw(wk, wk->plates[wk->cursorPos]);
            PokemonList_ShowMessage(wk, PartyList_Text_MailSentPc, TRUE, PokemonList_MessageDoneSelect);
        } else {
            PokemonList_ShowMessage(wk, PartyList_Text_PcsMailboxFull, TRUE, PokemonList_MessageDoneSelect);
        }
    } else {
        PokemonList_ShowMessage(wk, PartyList_Text_IfMailRemovedIts, FALSE, PokemonList_AskDeleteMail);
    }
}

// Asks whether to take the mail anyway, which loses its message
static void PokemonList_AskDeleteMail(PokeListWork *wk) {
    PokemonList_OpenSubMenu(wk, PokemonList_AnswerDeleteMail);
}

static void PokemonList_AnswerDeleteMail(PokeListWork *wk, u32 item) {
    PokemonListMessage_Close(wk, wk->message);
    if (item == PARTY_LIST_MENU_YES) {
        u32 heldItem = PokemonParty_GetParam(wk->pkm, PKM_PARAM_ITEM, NULL);

        if (PokemonList_GetBagCount(wk, heldItem) == 999) {
            PokemonList_ShowMessage(wk, PartyList_Text_BagFull, TRUE, PokemonList_MessageDoneSelect);
        } else {
            PokemonList_AddToBag(wk, heldItem);
            PokemonParty_SetParam(wk->pkm, PKM_PARAM_ITEM, 0);
            PokemonListPlate_Redraw(wk, wk->plates[wk->cursorPos]);
            PokemonList_ShowMessage(wk, PartyList_Text_MailTakenFromPokemon, TRUE, PokemonList_MessageDoneSelect);
        }
    } else {
        PokemonListMessage_Close(wk, wk->message);
        wk->state = PARTY_LIST_STATE_SELECT;
        PokemonList_ShowModeMessage(wk);
    }
}

// Called once a message is read: the form change is shown
static void PokemonList_MessageDoneDemo(PokeListWork *wk) {
    PokemonListMessage_Close(wk, wk->message);
    wk->state = PARTY_LIST_STATE_DEMO_START;
}

// The time to pick a team ran out
void PokemonList_TimeUp(PokeListWork *wk) {
    if (wk->timeUp == FALSE && wk->state != PARTY_LIST_STATE_EXIT_WAIT_BUTTON &&
        wk->state != PARTY_LIST_STATE_EXIT_WAIT_WIPE && wk->state != PARTY_LIST_STATE_FADE_IN &&
        wk->state != PARTY_LIST_STATE_WAIT_WIPE) {
        if (wk->state == PARTY_LIST_STATE_MENU) {
            PokemonList_EndMenu(wk);
        }
        wk->timeUp = TRUE;
        wk->state = wk->syncOnTimeUp == TRUE ? PARTY_LIST_STATE_SYNC_START : PARTY_LIST_STATE_EXIT_FADE;
        wk->param->index = PARTY_LIST_CURSOR_CONFIRM;
        wk->param->result = PARTY_LIST_RESULT_DONE;
        if (wk->decided == FALSE) {
            Regulation *regulation;
            u8 i;

            for (i = 0; i < 6; i++) {
                wk->param->picked[i] = 0;
            }
            regulation = wk->param->regulation;
            if (PokemonRegulation_PickTeam(regulation, wk->param->party, wk->param->picked) == 0) {
                for (i = 0; i < 6; i++) {
                    wk->param->picked[i] = 0;
                }
                for (i = 0; i < regulation->minCount; i++) {
                    wk->param->picked[i] = i + 1;
                }
            }
        }
    }
}

static void PokemonList_LearnMove(PokeListWork *wk, PartyPkm *pkm) {
    if (wk->param->mode == PARTY_LIST_MODE_USE_ITEM || wk->param->mode == PARTY_LIST_MODE_REPLACE_LEVEL_MOVE) {
        PokemonParty_LearnMove(pkm, wk->param->move);
    } else {
        PokemonParty_LearnMoveTutor(pkm, wk->param->move);
    }
}

static void PokemonList_SetMove(PokeListWork *wk, PartyPkm *pkm, u8 slot) {
    if (wk->param->mode == PARTY_LIST_MODE_USE_ITEM || wk->param->mode == PARTY_LIST_MODE_REPLACE_LEVEL_MOVE) {
        PokemonParty_SetMove(pkm, wk->param->move, slot);
    } else {
        PokemonParty_SetMoveKeepPP(pkm, wk->param->move, slot);
    }
}

static void PokemonList_RaiseFriendship(PokeListWork *wk, PartyPkm *pkm) {
    FriendshipManagerCalculation(pkm, 7, wk->param->zoneId, wk->heapId);
}

// Gives a Pokémon an item from the bag, putting the item it held back in the bag
static void PokemonList_SetHeldItem(PokeListWork *wk, PartyPkm *pkm, u16 item) {
    u32 heldItem = PokemonParty_GetParam(pkm, PKM_PARAM_ITEM, NULL);

    if (heldItem != 0) {
        PokemonList_AddToBag(wk, heldItem);
    }
    PokemonParty_SetParam(pkm, PKM_PARAM_ITEM, item);
    if (item != 0) {
        PokemonList_SubFromBag(wk, item);
    }
}

static u16 PokemonList_GetBagCount(PokeListWork *wk, u16 item) {
    return BagSave_GetItemCountByID(wk->param->bag, item, wk->heapId);
}

static void PokemonList_SubFromBag(PokeListWork *wk, u16 item) {
    BagSave_SubItem(wk->param->bag, item, 1, wk->heapId);
}

static void PokemonList_AddToBag(PokeListWork *wk, u16 item) {
    BagSave_AddItem(wk->param->bag, item, 1, wk->heapId);
}
