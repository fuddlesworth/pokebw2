#include "app/party_list/party_list.h"
#include "app/ui/ui_touch_bar.h"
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
#include "pml/pml_pokemon_friendship.h"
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
    TOUCHBAR_ANIM_CLOSE = TOUCHBAR_SEQUENCE_CLOSE,
    TOUCHBAR_ANIM_BACK = TOUCHBAR_SEQUENCE_RETURN,
    TOUCHBAR_ANIM_SHORTCUT_OFF = TOUCHBAR_SEQUENCE_CHECK_OFF,
    TOUCHBAR_ANIM_SHORTCUT_ON = TOUCHBAR_SEQUENCE_CHECK_ON,
    TOUCHBAR_ANIM_CLOSE_PRESS = TOUCHBAR_SEQUENCE_CLOSE_PRESSED,
    TOUCHBAR_ANIM_BACK_PRESS = TOUCHBAR_SEQUENCE_RETURN_PRESSED,
};

enum {
    CURSOR_ANIM_FIRST,
    CURSOR_ANIM_OTHER,
    CURSOR_ANIM_SUB_FIRST,
    CURSOR_ANIM_SUB_OTHER,
};

#define TM_INDEX_NONE 0xff

static void PokemonList_UpdateGlow(PokemonListWork *work);
static void PokemonList_VBlank(TCB *tcb, void *data);
static void PokemonList_InitGraphics(PokemonListWork *work);
static void PokemonList_ExitGraphics(PokemonListWork *work);
static void PokemonList_CreateBG(const BGSetup *setup, u8 bg, u8 mode);
static void PokemonList_CreateActors(PokemonListWork *work);
static void PokemonList_FreeActors(PokemonListWork *work);
static void PokemonList_InitText(PokemonListWork *work);
static void PokemonList_ExitText(PokemonListWork *work);
static void PokemonList_LoadResources(PokemonListWork *work);
static void PokemonList_FreeResources(PokemonListWork *work);
static void PokemonList_InitMode(PokemonListWork *work);
static void PokemonList_ShowModeMessage(PokemonListWork *work);
static void PokemonList_SelectPokemon(PokemonListWork *work);
static void PokemonList_OpenMenu(PokemonListWork *work);
static void PokemonList_UpdateSelect(PokemonListWork *work);
static void PokemonList_RefreshCursor(PokemonListWork *work);
static void PokemonList_HandleSelectionInput(PokemonListWork *work);
static void PokemonList_HandleSwapSelection(PokemonListWork *work);
static int PokemonList_CheckFusionPartner(PokemonListWork *work, u8 pos);
static void PokemonList_HandleFusionSelection(PokemonListWork *work);
static void PokemonList_HandleHpShareSelection(PokemonListWork *work);
static void PokemonList_ConfirmBattleTeam(PokemonListWork *work);
static void PokemonList_MoveHeldItem(PokemonListWork *work, PartyPkm *from, PartyPkm *to, u16 item);
static void PokemonList_SwapHeldItems(PokemonListWork *work, PartyPkm *pkmA, PartyPkm *pkmB, u16 itemA, u16 itemB);
static void PokemonList_UpdateSwappedItemForms(PartyPkm *pkmA, PartyPkm *pkmB);
static void PokemonList_ShowItemSwapError(PokemonListWork *work, u32 messageId);
static void PokemonList_HandleItemSwapSelection(PokemonListWork *work);
static void PokemonList_ReadSelectionInput(PokemonListWork *work);
static void PokemonList_HandleConfirmKey(PokemonListWork *work);
static void PokemonList_ReadCursorKeys(PokemonListWork *work);
static void PokemonList_HandleTouch(PokemonListWork *work);
static void PokemonList_ShowCursor(PokemonListWork *work, s32 pos);
static void PokemonList_ShowSubCursor(PokemonListWork *work, s32 pos);
static void PokemonList_UpdateMenu(PokemonListWork *work);
static void PokemonList_BeginMenu(PokemonListWork *work);
static void PokemonList_EndMenu(PokemonListWork *work);
static void PokemonList_DoMenuItem(PokemonListWork *work);
static void PokemonList_WaitMessage(PokemonListWork *work);
static void PokemonList_UpdateSubMenu(PokemonListWork *work);
static void PokemonList_OpenSubMenu(PokemonListWork *work, void (*func)(PokemonListWork *work, u32 item));
static void PokemonList_UpdateSwap(PokemonListWork *work);
static void PokemonList_StartSwap(PokemonListWork *work);
static void PokemonList_EndSwap(PokemonListWork *work);
static void PokemonList_AnswerReplaceMove(PokemonListWork *work, u32 item);
static void PokemonList_AskCancelLearning(PokemonListWork *work);
static void PokemonList_AnswerCancelLearning(PokemonListWork *work, u32 item);
static void PokemonList_AnswerSwapItem(PokemonListWork *work, u32 item);
static void PokemonList_ShareHpEnd(PokemonListWork *work);
static void PokemonList_AnswerTakeMail(PokemonListWork *work, u32 item);
static void PokemonList_AskDeleteMail(PokemonListWork *work);
static void PokemonList_AnswerDeleteMail(PokemonListWork *work, u32 item);
static void PokemonList_SetMove(PokemonListWork *work, PartyPkm *pkm, u8 slot);
static void PokemonList_SubFromBag(PokemonListWork *work, u16 item);
static void PokemonList_AddToBag(PokemonListWork *work, u16 item);
static BOOL PokemonList_HasBattleCancelButton(PokemonListWork *work);
static BOOL PokemonList_HasBackButton(PokemonListWork *work);
static void PokemonList_LearnMove(PokemonListWork *work, PartyPkm *pkm);
static void PokemonList_RaiseFriendship(PokemonListWork *work, PartyPkm *pkm);
static void PokemonList_LearnInSlot(PokemonListWork *work);
static void PokemonList_AskSwapItem(PokemonListWork *work);
static void PokemonList_ShareHpDone(PokemonListWork *work);
static void PokemonList_AskTakeMail(PokemonListWork *work);
static void PokemonList_MessageDoneDemo(PokemonListWork *work);
static void PokemonList_SetHeldItem(PokemonListWork *work, PartyPkm *pkm, u16 item);
static u16 PokemonList_GetBagCount(PokemonListWork *work, u16 item);

// BG 0's setup, which PokemonList_CreateBG0 builds, again after plist_demo.c's 3D demo. The other BGs' setups are
// statics of PokemonList_InitGraphics; this one is declared ahead of them, and its place there sets its place in
// .rodata
static const BGSetup sBG0Setup = { 0, 0, 0x800, 0, 1, GX_BG_COLORMODE_16, 0xf, 6, 0x8000, 0, 0, 0, 0 };

// The moves outside battle, by the index of their check in CheckAllowHMEvent
static const u16 sHMMoves[] = {
    MOVE_CUT, MOVE_SURF,        MOVE_WATERFALL, MOVE_STRENGTH, MOVE_FLY,        MOVE_FLASH,      MOVE_TELEPORT,
    MOVE_DIG, MOVE_SWEET_SCENT, MOVE_CHATTER,   MOVE_DIVE,     MOVE_MILK_DRINK, MOVE_SOFTBOILED,
};

BOOL PokemonList_Init(PokemonListWork *work) {
    u8 count = PokemonParty_GetPkmCount(work->param->party);
    u8 i;

    work->touch = GCTX_HIDIsUsingTouch();
    work->menuItem = PARTY_LIST_MENU_NONE;
    work->state = PARTY_LIST_STATE_FADE_IN;
    work->subState = PARTY_LIST_SUBSTATE_INIT;
    work->cursorPos = 0;
    work->pkm = NULL;
    work->selectPosition = PARTY_LIST_CURSOR_NONE;
    work->selectPosition2 = PARTY_LIST_CURSOR_NONE;
    work->showCloseAndShortcut = FALSE;
    work->glowPaused = FALSE;
    work->enteredCount = 0;
    work->flashTimer = 0;
    work->glowAngle = 0;
    work->unk114 = 0;
    work->waitTimer = 0;
    work->hpDoneFunction = NULL;
    work->statsWindow = NULL;
    work->pressedButton = NULL;
    work->buttons[0] = NULL;
    work->buttons[1] = NULL;
    work->decided = FALSE;
    work->demo = PARTY_LIST_DEMO_NONE;
    work->timeUp = FALSE;
    work->syncOnTimeUp = FALSE;
    work->param->forceExit = FALSE;
    work->allowEggs = TRUE;
    work->playHealSe = FALSE;
    for (i = 0; i < PARTY_LIST_CELL_RESOURCE_COUNT; i++) {
        work->clResources[i] = CELL_RESOURCE_NONE;
    }
    work->wasMusicalMode = work->param->mode == PARTY_LIST_MODE_MUSICAL ? TRUE : FALSE;
    work->wasEggPromptMode = work->param->mode == PARTY_LIST_MODE_SELECT_EGG_PROMPT ? TRUE : FALSE;
    if (work->param->mode == PARTY_LIST_MODE_MOVE_TUTOR) {
        work->param->mode = PARTY_LIST_MODE_SELECT;
        work->wasTutorMode = TRUE;
    } else {
        work->wasTutorMode = FALSE;
    }
    if (work->param->mode == PARTY_LIST_MODE_NETWORK_TEAM) {
        work->param->mode = PARTY_LIST_MODE_BATTLE_TEAM;
        work->wasNetworkTeamMode = TRUE;
    } else {
        work->wasNetworkTeamMode = FALSE;
    }
    if (work->param->mode == PARTY_LIST_MODE_TEACH_TM && work->param->move == 0) {
        work->param->move = PML_ItemGetTMMoveID(work->param->item);
    }
    PokemonList_InitGraphics(work);
    PokemonList_LoadResources(work);
    PokemonList_InitText(work);
    for (i = 0; i < PARTY_LIST_PLATE_COUNT; i++) {
        if (i < count) {
            PartyPkm *pkm = PokemonParty_GetPkm(work->param->party, i);

            work->plates[i] = PokemonListPlate_Create(work, i, pkm);
        } else {
            work->plates[i] = PokemonListPlate_CreateEmpty(work, i);
        }
        if (PokemonListPlate_GetEntry(work->plates[i]) <= 5) {
            work->enteredCount++;
        }
    }
    work->taskMenuResource = AppTaskMenuResource_Create(0, 1, work->font, work->printQueue, work->heapId);
    PokemonList_CreateActors(work);
    if (PokemonList_IsBattle(work) == TRUE) {
        PokemonListBattle_Init(work);
    }
    work->vblankTask = GFL_VBlankTCBAdd(PokemonList_VBlank, work, 8);
    work->message = PokemonListMessage_Create(work);
    work->menu = PokemonListMenu_Create(work);
    PokemonList_InitMode(work);
    GFL_BGSystemQueueScriptLoad(3);
    GFL_BGSystemQueueScriptLoad(2);
    GFL_BGSystemQueueScriptLoad(7);
    GFL_NetSetIconScreen(TRUE, work->heapId);
    return TRUE;
}

BOOL PokemonList_Exit(PokemonListWork *work) {
    u8 i;

    GFL_TCBRemove(work->vblankTask);
    if (PokemonList_IsBattle(work) == TRUE) {
        PokemonListMenu_FreeButton(work->buttons[0]);
        PokemonListMenu_FreeButton(work->buttons[1]);
        work->buttons[0] = NULL;
        work->buttons[1] = NULL;
    }
    PokemonListMenu_Free(work, work->menu);
    PokemonListMessage_Free(work, work->message);
    if (work->statsWindow != NULL) {
        BmpWindow_Free(work->statsWindow);
    }
    for (i = 0; i < PARTY_LIST_PLATE_COUNT; i++) {
        PokemonListPlate_Free(work, work->plates[i]);
    }
    AppTaskMenuResource_Free(work->taskMenuResource);
    PokemonList_ExitText(work);
    if (PokemonList_IsBattle(work) == TRUE) {
        PokemonListBattle_Exit(work);
    }
    PokemonList_FreeActors(work);
    PokemonList_FreeResources(work);
    PokemonList_ExitGraphics(work);
    if (work->wasTutorMode == TRUE) {
        work->param->mode = PARTY_LIST_MODE_MOVE_TUTOR;
    }
    if (work->wasMusicalMode == TRUE) {
        work->param->mode = PARTY_LIST_MODE_MUSICAL;
    }
    if (work->wasEggPromptMode == TRUE) {
        work->param->mode = PARTY_LIST_MODE_SELECT_EGG_PROMPT;
    }
    if (work->wasNetworkTeamMode == TRUE) {
        work->param->mode = PARTY_LIST_MODE_NETWORK_TEAM;
    }
    GCTX_HIDSetUsingTouch(work->touch);
    return TRUE;
}

BOOL PokemonList_Main(PokemonListWork *work) {
    u8 i;

    switch (work->state) {
    case PARTY_LIST_STATE_FADE_IN:
        GFL_WipeSet(WIPE_MODE_SUB_FIRST, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, WIPE_COLOR_BLACK, 6, 1, work->heapId);
        work->state = PARTY_LIST_STATE_WAIT_WIPE;
        break;
    case PARTY_LIST_STATE_WAIT_WIPE:
        if (GFL_WipeIsFinished() == TRUE) {
            work->state = work->nextState;
        }
        break;
    case PARTY_LIST_STATE_SELECT:
    case PARTY_LIST_STATE_SELECT_SWAP:
    case PARTY_LIST_STATE_SELECT_HP_SHARE:
    case PARTY_LIST_STATE_SELECT_ITEM_SWAP:
    case PARTY_LIST_STATE_SELECT_FUSION:
        PokemonList_UpdateSelect(work);
        break;
    case PARTY_LIST_STATE_SWAP:
        PokemonList_UpdateSwap(work);
        break;
    case PARTY_LIST_STATE_MENU:
        PokemonList_UpdateMenu(work);
        break;
    case PARTY_LIST_STATE_MESSAGE:
        PokemonList_WaitMessage(work);
        break;
    case PARTY_LIST_STATE_IDLE:
        break;
    case PARTY_LIST_STATE_SUBMENU:
        PokemonList_UpdateSubMenu(work);
        break;
    case PARTY_LIST_STATE_HP_CHANGE_START:
        PokemonListPlate_StartHpChange(work, work->plates[work->cursorPos]);
        if (work->playHealSe == TRUE) {
            work->playHealSe = FALSE;
            GFL_SoundSEPlay(SEQ_SE_RECOVERY);
        }
        work->state = PARTY_LIST_STATE_HP_CHANGE;
        // fallthrough
    case PARTY_LIST_STATE_HP_CHANGE:
        if (PokemonListPlate_UpdateHpChange(work, work->plates[work->cursorPos]) == TRUE) {
            if (work->hpDoneFunction != NULL) {
                work->hpDoneFunction(work);
            } else {
                work->state = PARTY_LIST_STATE_EXIT_WAIT_WIPE;
            }
        }
        break;
    case PARTY_LIST_STATE_WAIT_TEAM_BUTTON:
        work->waitTimer++;
        if (work->waitTimer > 16) {
            PokemonListMenu_SetButtonPressed(work->buttons[0], 0);
            if (work->wasNetworkTeamMode == TRUE) {
                // Overlay 164's sync takes the parameters as its work
                if (NetSync_Send((NetSyncWork *)work->param, 0, 0) == TRUE) {
                    work->state = PARTY_LIST_STATE_SYNC_START;
                    PokemonListMenu_FreeButton(work->buttons[0]);
                    PokemonListMenu_FreeButton(work->buttons[1]);
                    work->buttons[0] = NULL;
                    work->buttons[1] = NULL;
                    PokemonListMessage_Open(work, work->message, PARTY_LIST_MESSAGE_WINDOW_SHORT);
                    PokemonListMessage_Print(work, work->message, PartyList_Text_CommunicatingPleaseWait);
                    PokemonListMessage_ShowWaitIcon(work, work->message);
                }
            } else {
                work->state = PARTY_LIST_STATE_EXIT_WAIT_BUTTON;
            }
        }
        break;
    case PARTY_LIST_STATE_LEVEL_UP:
        PokemonList_UpdateLevelUp(work);
        break;
    case PARTY_LIST_STATE_DEMO_START:
        PokemonListDemo_Start(work);
        break;
    case PARTY_LIST_STATE_DEMO_UPDATE:
        PokemonListDemo_Update(work);
        break;
    case PARTY_LIST_STATE_DEMO_END:
        PokemonListDemo_End(work);
        break;
    case PARTY_LIST_STATE_SYNC_START:
        NetSync_StartTiming((u32)work->param, 2);
        work->state = PARTY_LIST_STATE_SYNC_WAIT;
        break;
    case PARTY_LIST_STATE_SYNC_WAIT:
        if (NetSync_IsTimingDone((NetSyncWork *)work->param, 2) == TRUE) {
            work->state = PARTY_LIST_STATE_EXIT_WAIT_BUTTON;
        }
        break;
    case PARTY_LIST_STATE_EXIT_FADE:
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, work->heapId);
        work->state = PARTY_LIST_STATE_EXIT_WAIT_WIPE;
        break;
    case PARTY_LIST_STATE_EXIT_WAIT_BUTTON:
        if (work->pressedButton == NULL || CellActor_IsAnimActive(work->pressedButton) == FALSE) {
            GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, work->heapId);
            work->state = PARTY_LIST_STATE_EXIT_WAIT_WIPE;
        }
        break;
    case PARTY_LIST_STATE_EXIT_WAIT_WIPE:
        if (GFL_WipeIsFinished() == TRUE) {
            return TRUE;
        }
        break;
    }
    for (i = 0; i < PARTY_LIST_PLATE_COUNT; i++) {
        PokemonListPlate_Update(work, work->plates[i]);
    }
    PokemonListMessage_Update(work, work->message);
    PokemonList_UpdateGlow(work);
    if (PokemonList_IsBattle(work) == TRUE) {
        PokemonListBattle_Update(work);
        PokemonListMenu_UpdateButton(work->buttons[0]);
        PokemonListMenu_UpdateButton(work->buttons[1]);
    }
    PrintQueue_Main(work->printQueue);
    CellActorSystem_Draw();
    return FALSE;
}

// Blends the plates' palettes toward white while a plate flashes, and makes the cursor's plate glow
static void PokemonList_UpdateGlow(PokemonListWork *work) {
    MIi_CpuCopy16(work->baseColors, work->colors, sizeof(work->colors));
    if (work->flashTimer != 0) {
        u8 level;
        u8 i;
        u8 j;

        work->flashTimer--;
        level = work->flashTimer;
        if (level > 6) {
            level = 12 - level;
        }
        for (i = 0; i < 3; i++) {
            for (j = 0; j < 16; j++) {
                if (j < 2 || j > 4) {
                    u16 color = work->baseColors[i][j];
                    u8 g = (color & 0x3e0) >> 5;
                    u8 b = (color & 0x7c00) >> 10;
                    u8 r = color & 0x1f;

                    r = r + level * 2 > 31 ? 31 : r + level * 2;
                    g = g + level * 2 > 31 ? 31 : g + level * 2;
                    b = b + level * 2 > 31 ? 31 : b + level * 2;
                    work->colors[i][j] = GX_RGB(r, g, b);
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

        if (work->glowPaused == FALSE) {
            if (work->glowAngle + angleStep >= 0x10000) {
                work->glowAngle = work->glowAngle + angleStep - 0x10000;
            } else {
                work->glowAngle = work->glowAngle + angleStep;
            }
        } else {
            work->glowAngle = 0xc000;
        }
        ratio = (FX_SinIdx(work->glowAngle) + FX32_ONE) / 2;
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
                s8 database = (baseB - glowB) * ratio >> FX32_SHIFT;
                u8 r = MATH_CLAMP(glowR + dr, 0, 31);
                u8 g = MATH_CLAMP(glowG + dg, 0, 31);
                u8 b = MATH_CLAMP(glowB + database, 0, 31);

                work->colors[i][2 + j] = GX_RGB(r, g, b);
            }
        }
    }
    NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_BG_PLTT_MAIN, 0xc0, work->colors, sizeof(work->colors));
}

static void PokemonList_VBlank(TCB *tcb, void *data) {
    PokemonListWork *work = data;

    if (work->glowPaused == TRUE) {
        GX_SetVisibleWnd(GX_WNDMASK_W0);
    } else {
        GX_SetVisibleWnd(GX_WNDMASK_NONE);
    }
    CellActorSystem_VBlank();
}

static void PokemonList_InitGraphics(PokemonListWork *work) {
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

    if (PokemonList_IsBattle(work) == TRUE) {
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
    GFL_BGSystemCreate(work->heapId);
    BmpWindow_InitAllocator(work->heapId);
    GFL_BGSystemSetLCDConfig(&sLCDConfig);
    PokemonList_CreateBG(&sBG3Setup, 3, 0);
    PokemonList_CreateBG(&sBG2Setup, 2, 0);
    PokemonList_CreateBG(&sBG1Setup, 1, 0);
    PokemonList_CreateBG(&sBG7Setup, 7, 0);
    PokemonList_CreateBG(&sBG6Setup, 6, 0);
    PokemonList_CreateBG(&sBG5Setup, 5, 0);
    PokemonList_CreateBG(&sBG4Setup, 4, 0);
    PokemonList_CreateBG0(work);
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_PLANEMASK_BG2 | GX_PLANEMASK_OBJ, GX_PLANEMASK_BG3, 16, 10);
    G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, GX_PLANEMASK_BG2, GX_PLANEMASK_BG3, 16, 10);
    GFL_BGSystemMoveBG(2, BG_MOVE_SET_X, 128);
    GFL_BGSystemMoveBG(1, BG_MOVE_SET_X, 128);
    cellActorSetup = gCellActorSystemSetupSplitScreens;
    CellActorSystem_Create(&cellActorSetup, &vramConfig, work->heapId);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
    NNS_GfdClearVramTransferManagerTask();
}

void PokemonList_CreateBG0(PokemonListWork *work) {
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BG0_AS_2D);
    PokemonList_CreateBG(&sBG0Setup, 0, 0);
}

void PokemonList_Init3D(PokemonListWork *work) {
    static const VecFx32 sCameraPosition = { 0, 0, FX32_CONST(128) };
    static const VecFx32 sCameraUp = { 0, FX32_ONE, 0 };
    static const VecFx32 sCameraTarget = { 0, 0, 0 };
    // Nothing reads it, but the original's .rodata has these 16 zero bytes after the LCD config. Its type and name are
    // a guess: the eight colors that G3X_SetEdgeColorTable takes, for the edge marking turned on below
    static const GXRgb sEdgeColors[8] = { 0 };

    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BG0_AS_3D);
    GFL_G3DSystemCreate(FALSE, 1, FALSE, 1, 0, work->heapId, NULL);
    G2_SetBG0Priority(0);
    G3X_EdgeMarking(TRUE);
    G3X_AntiAlias(TRUE);
    G3X_AlphaBlend(TRUE);
    work->camera = GFL_G3DCameraCreate(G3DCAM_PROJECTION_ORTHO, 0, 0x50d7, 0, 0x6bca, FX32_ONE, FX32_CONST(128), 0,
                                       &sCameraPosition, &sCameraUp, &sCameraTarget, work->heapId);
    GFL_G3DCameraFlush(work->camera);
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_PLANEMASK_BG2,
                       GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ, 16, 10);
    Particle_Init(work->heapId);
}

static void PokemonList_ExitGraphics(PokemonListWork *work) {
    NNS_GfdClearVramTransferManagerTask();
    CellActorSystem_Delete();
    PokemonList_ReleaseBG0(work);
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

void PokemonList_ReleaseBG0(PokemonListWork *work) {
    GFL_BGSystemReleaseBG(0);
}

void PokemonList_Exit3D(PokemonListWork *work) {
    Particle_Free();
    GFL_G3DCameraFree(work->camera);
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

static void PokemonList_CreateActors(PokemonListWork *work) {
    CellActorSetup cursorSetup;
    CellActorSetup setup;

    work->actorUnit = CellActorUnit_Create(10, 8, work->heapId);
    CellActorUnit_UseSystemRenderer(work->actorUnit);
    cursorSetup.x = 0;
    cursorSetup.y = 0;
    cursorSetup.sequence = CURSOR_ANIM_FIRST;
    cursorSetup.priority = 10;
    cursorSetup.bgPriority = 3;
    work->cursor = CellActor_Create(work->actorUnit, work->clResources[CELL_RESOURCE_CHAR(0)],
                                    work->clResources[CELL_RESOURCE_PLTT(0)], work->clResources[CELL_RESOURCE_CELL(0)],
                                    &cursorSetup, 0, work->heapId);
    work->subCursor = CellActor_Create(work->actorUnit, work->clResources[CELL_RESOURCE_CHAR(0)],
                                       work->clResources[CELL_RESOURCE_PLTT(0)],
                                       work->clResources[CELL_RESOURCE_CELL(0)], &cursorSetup, 0, work->heapId);
    CellActor_SetAutoAnim(work->cursor, TRUE);
    CellActor_SetAutoAnim(work->subCursor, TRUE);
    CellActor_SetVisible(work->cursor, FALSE);
    CellActor_SetVisible(work->subCursor, FALSE);
    setup.x = 224;
    setup.y = 168;
    setup.sequence = TOUCHBAR_ANIM_BACK;
    setup.priority = 0;
    setup.bgPriority = 0;
    work->backButton = CellActor_Create(work->actorUnit, work->clResources[CELL_RESOURCE_CHAR(2)],
                                        work->clResources[CELL_RESOURCE_PLTT(1)],
                                        work->clResources[CELL_RESOURCE_CELL(2)], &setup, 0, work->heapId);
    CellActor_SetAutoAnim(work->backButton, TRUE);
    setup.x = 204;
    setup.sequence = TOUCHBAR_ANIM_CLOSE;
    work->closeButton = CellActor_Create(work->actorUnit, work->clResources[CELL_RESOURCE_CHAR(2)],
                                         work->clResources[CELL_RESOURCE_PLTT(1)],
                                         work->clResources[CELL_RESOURCE_CELL(2)], &setup, 0, work->heapId);
    CellActor_SetAutoAnim(work->closeButton, TRUE);
    setup.y = 172;
    setup.x = 184;
    setup.sequence = TOUCHBAR_ANIM_SHORTCUT_OFF;
    work->shortcutMark = CellActor_Create(work->actorUnit, work->clResources[CELL_RESOURCE_CHAR(2)],
                                          work->clResources[CELL_RESOURCE_PLTT(1)],
                                          work->clResources[CELL_RESOURCE_CELL(2)], &setup, 0, work->heapId);
    CellActor_SetAutoAnim(work->shortcutMark, TRUE);
}

static void PokemonList_FreeActors(PokemonListWork *work) {
    CellActor_Delete(work->backButton);
    CellActor_Delete(work->closeButton);
    CellActor_Delete(work->shortcutMark);
    CellActor_Delete(work->cursor);
    CellActor_Delete(work->subCursor);
    CellActorUnit_Delete(work->actorUnit);
}

static void PokemonList_InitText(PokemonListWork *work) {
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, work->heapId);
    work->smallFont = GFL_FontCreate(ARCID_FONT, 3, 0, FALSE, work->heapId);
    work->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_PARTY_LIST, work->heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 0, 0x1c0, 0x20, work->heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 4, 0x1c0, 0x20, work->heapId);
    work->printQueue = PrintQueue_Create(0x1800, work->heapId);
    GFL_TextRndResetColorIndexLUT();
}

static void PokemonList_ExitText(PokemonListWork *work) {
    PrintQueue_Clear(work->printQueue);
    PrintQueue_Free(work->printQueue);
    GFL_MessageDataFree(work->messageData);
    GFL_FontFree(work->smallFont);
    GFL_FontFree(work->font);
}

static void PokemonList_LoadResources(PokemonListWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_PLIST, work->heapId);
    ArcTool *iconArc;
    ArcTool *commonArc;

    GFL_G2DIOLoadArcNCLRDefault(arc, 6, 0, 0, 0, work->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 0, 0, 0x1a0, 0x20, work->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 0xf, 3, 0, 0, FALSE, work->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 0x14, 3, 0, 0, FALSE, work->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 0xc, 2, 0, 0, FALSE, work->heapId);
    work->plateScreenFile = GFL_G2DIOReadNSCRArc(arc, 0x12, FALSE, &work->plateScreen, work->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 5, 4, 0, 0, work->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 0xe, 7, 0, 0, FALSE, work->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 0x13, 7, 0, 0, FALSE, work->heapId);
    work->clResources[CELL_RESOURCE_PLTT(0)] = CellActorSystem_LoadPlttRange(arc, 4, 0, 0, 0, 3, work->heapId);
    work->clResources[CELL_RESOURCE_CHAR(0)] = CellActorSystem_LoadChars(arc, 0xb, FALSE, 0, work->heapId);
    work->clResources[CELL_RESOURCE_CHAR(1)] = CellActorSystem_LoadChars(arc, 8, FALSE, 0, work->heapId);
    work->clResources[CELL_RESOURCE_CELL(0)] = CellActorSystem_LoadCellAnims(arc, 0x17, 0x1a, work->heapId);
    work->clResources[CELL_RESOURCE_CELL(1)] = CellActorSystem_LoadCellAnims(arc, 0x16, 0x19, work->heapId);
    GFL_ArcToolFree(arc);

    iconArc = GFL_ArcSystemCreateFileHandle(ARCID_POKEICON, work->heapId);
    work->clResources[CELL_RESOURCE_PLTT(6)] =
        CellActorSystem_LoadPlttEx(iconArc, PokemonIcon_GetPaletteFile(), 0, 0xc0, work->heapId);
    work->clResources[CELL_RESOURCE_CELL(7)] = CellActorSystem_LoadCellAnims(iconArc, PokemonIcon_GetCellFile_Main(),
                                                                             getOBJTileMapping_MainEng(), work->heapId);
    GFL_ArcToolFree(iconArc);

    commonArc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), work->heapId);
    // BUG: The BG of the common bar is loaded from the closed handle of the first archive, rather than the common
    // archive's, which works as long as the handle's memory is given to the new handle
#ifdef BUGFIX
    GFL_G2DIOLoadArcNCLRDefault(commonArc, AppMenuCommon_GetBarBgPaletteFile(), 0, 0x160, 0x20, work->heapId);
    GFL_BGSystemLoadArcNCGRStatic(commonArc, AppMenuCommon_GetBarBgCharFile(), 1, 0, 0, FALSE, work->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(commonArc, AppMenuCommon_GetStatusExtraFileId(), 1, 0, 0, FALSE,
                                              work->heapId);
#else
    GFL_G2DIOLoadArcNCLRDefault(arc, AppMenuCommon_GetBarBgPaletteFile(), 0, 0x160, 0x20, work->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, AppMenuCommon_GetBarBgCharFile(), 1, 0, 0, FALSE, work->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, AppMenuCommon_GetStatusExtraFileId(), 1, 0, 0, FALSE, work->heapId);
#endif
    GFL_BGSystemSetScriptPaletteNumber(1, 0, 0, 0x40, 0x20, 0xb);
    work->clResources[CELL_RESOURCE_PLTT(5)] =
        CellActorSystem_LoadPlttRange(commonArc, AppMenuCommon_GetHpBarPaletteFile(), 0, 0xa0, 0, 1, work->heapId);
    work->clResources[CELL_RESOURCE_CHAR(6)] =
        CellActorSystem_LoadChars(commonArc, AppMenuCommon_GetHpBarCharFile(2), FALSE, 0, work->heapId);
    work->clResources[CELL_RESOURCE_CELL(6)] = CellActorSystem_LoadCellAnims(
        commonArc, AppMenuCommon_GetHpBarCellFile(2), AppMenuCommon_GetHpBarAnimFile(2), work->heapId);
    work->clResources[CELL_RESOURCE_PLTT(1)] =
        CellActorSystem_LoadPlttRange(commonArc, AppMenuCommon_GetTouchBarPaletteFile(), 0, 0x120, 0, 3, work->heapId);
    work->clResources[CELL_RESOURCE_CHAR(2)] =
        CellActorSystem_LoadChars(commonArc, AppMenuCommon_GetTouchBarCharFile(), FALSE, 0, work->heapId);
    work->clResources[CELL_RESOURCE_CELL(2)] = CellActorSystem_LoadCellAnims(
        commonArc, AppMenuCommon_GetTouchBarCellFile(2), AppMenuCommon_GetTouchBarAnimFile(2), work->heapId);
    work->clResources[CELL_RESOURCE_PLTT(2)] =
        CellActorSystem_LoadPlttRange(commonArc, AppMenuCommon_GetItemIconPaletteFile(), 0, 0x60, 0, 1, work->heapId);
    work->clResources[CELL_RESOURCE_CHAR(3)] =
        CellActorSystem_LoadChars(commonArc, AppMenuCommon_GetItemIconCharFile(), FALSE, 0, work->heapId);
    work->clResources[CELL_RESOURCE_CELL(3)] = CellActorSystem_LoadCellAnims(
        commonArc, AppMenuCommon_GetItemIconCellFile(2), AppMenuCommon_GetItemIconAnimFile(2), work->heapId);
    work->clResources[CELL_RESOURCE_PLTT(4)] =
        CellActorSystem_LoadPlttRange(commonArc, AppMenuCommon_GetStatusIconPaletteFile(), 0, 0x80, 0, 1, work->heapId);
    work->clResources[CELL_RESOURCE_CHAR(5)] =
        CellActorSystem_LoadChars(commonArc, AppMenuCommon_GetStatusIconCharFile(), FALSE, 0, work->heapId);
    work->clResources[CELL_RESOURCE_CELL(5)] = CellActorSystem_LoadCellAnims(
        commonArc, AppMenuCommon_GetStatusIconCellFile(2), AppMenuCommon_GetStatusIconAnimFile(2), work->heapId);
    GFL_ArcToolFree(commonArc);
    MIi_CpuCopy16((void *)(HW_BG_PLTT + 0xc0), work->baseColors, sizeof(work->baseColors));
}

static void PokemonList_FreeResources(PokemonListWork *work) {
    u8 i;

    GFL_HeapFree(work->plateScreenFile);
    for (i = 0; i < CELL_RESOURCE_PLTT_COUNT; i++) {
        if (work->clResources[i] != CELL_RESOURCE_NONE) {
            CellActorSystem_FreePltt(work->clResources[i]);
        }
    }
    for (i = CELL_RESOURCE_CHAR(0); i < CELL_RESOURCE_CHAR(CELL_RESOURCE_CHAR_COUNT); i++) {
        if (work->clResources[i] != CELL_RESOURCE_NONE) {
            CellActorSystem_FreeChars(work->clResources[i]);
        }
    }
    for (i = CELL_RESOURCE_CELL(0); i < CELL_RESOURCE_CELL(CELL_RESOURCE_CELL_COUNT); i++) {
        if (work->clResources[i] != CELL_RESOURCE_NONE) {
            CellActorSystem_FreeCellAnims(work->clResources[i]);
        }
    }
}

static void PokemonList_InitMode(PokemonListWork *work) {
    switch (work->param->mode) {
    case PARTY_LIST_MODE_BATTLE_TEAM:
        work->buttons[0] = PokemonListMenu_CreateButton(work, work->menu, PartyList_Text_Confirm, 22, 21, 0);
        PokemonList_ShowModeMessage(work);
        work->nextState = PARTY_LIST_STATE_SELECT;
        break;
    case PARTY_LIST_MODE_BATTLE_TEAM_CANCEL:
    case PARTY_LIST_MODE_BATTLE_INSTITUTE:
        work->buttons[0] = PokemonListMenu_CreateButton(work, work->menu, PartyList_Text_Confirm, 12, 21, 0);
        work->buttons[1] = PokemonListMenu_CreateButton(work, work->menu, PartyList_Text_Cancel, 22, 21, 1);
        PokemonList_ShowModeMessage(work);
        work->nextState = PARTY_LIST_STATE_SELECT;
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
        PokemonList_ShowModeMessage(work);
        work->nextState = PARTY_LIST_STATE_SELECT;
        break;
    case PARTY_LIST_MODE_SELECT:
        work->showCloseAndShortcut = FALSE;
        PokemonList_ShowModeMessage(work);
        work->nextState = PARTY_LIST_STATE_SELECT;
        break;
    case PARTY_LIST_MODE_USE_ITEM:
        if (PokemonList_IsItemForParty(work, work->param->item) == TRUE) {
            s32 pos = PokemonList_FindItemTarget(work);

            if (pos != -1) {
                work->cursorPos = pos;
                work->pkm = PokemonParty_GetPkm(work->param->party, pos);
                PokemonList_ShowItemResult(work, 0);
                StatusRecover_UseItem(work->pkm, work->param->item, 0, work->param->zoneId, work->heapId);
                PokemonListPlate_Redraw(work, work->plates[work->cursorPos]);
                work->playHealSe = TRUE;
                work->nextState = work->state;
                work->state = PARTY_LIST_STATE_FADE_IN;
                PokemonList_SubFromBag(work, work->param->item);
            } else {
                PokemonList_ShowItemUselessExit(work);
                work->nextState = work->state;
                work->state = PARTY_LIST_STATE_FADE_IN;
            }
        } else if (PokemonList_GetBagCount(work, work->param->item)) {
            PokemonList_ShowModeMessage(work);
            work->nextState = PARTY_LIST_STATE_SELECT;
        } else {
            work->param->result = PARTY_LIST_RESULT_ITEM_DONE;
            PokemonListMessage_Close(work, work->message);
            PokemonListMessage_CreateWordSet(work, work->message);
            PokemonListMessage_SetItemName(work, work->message, 0, work->param->item);
            PokemonList_ShowMessage(work, PartyList_Text_UsedLast, TRUE, PokemonList_MessageDoneExit);
            PokemonListMessage_FreeWordSet(work, work->message);
            work->nextState = work->state;
            work->state = PARTY_LIST_STATE_FADE_IN;
        }
        break;
    case PARTY_LIST_MODE_REPLACE_TM_MOVE:
    case PARTY_LIST_MODE_REPLACE_LEVEL_MOVE:
        work->cursorPos = work->param->index;
        work->pkm = PokemonParty_GetPkm(work->param->party, work->param->index);
        if (work->param->moveSlot < 4) {
            u32 move = PokemonParty_GetParam(work->pkm, PKM_PARAM_MOVE1 + work->param->moveSlot, NULL);

            PokemonListMessage_CreateWordSet(work, work->message);
            PokemonListMessage_SetPkmName(work, work->message, 0, work->pkm);
            PokemonListMessage_SetMoveName(work, work->message, 1, move);
            PokemonList_ShowMessage(work, PartyList_Text_12TaDa, TRUE, PokemonList_LearnInSlot);
            PokemonListMessage_FreeWordSet(work, work->message);
        } else {
            PokemonListMessage_CreateWordSet(work, work->message);
            PokemonListMessage_SetMoveName(work, work->message, 1, work->param->move);
            PokemonList_ShowMessage(work, PartyList_Text_GiveUpLearningMove, FALSE, PokemonList_AskCancelLearning);
            PokemonListMessage_FreeWordSet(work, work->message);
        }
        work->nextState = PARTY_LIST_STATE_MESSAGE;
        work->state = PARTY_LIST_STATE_FADE_IN;
        work->showCloseAndShortcut = FALSE;
        PokemonListPlate_SetSelected(work, work->plates[work->cursorPos], TRUE);
        break;
    case PARTY_LIST_MODE_GIVE_FROM_BAG:
        work->cursorPos = work->param->index;
        work->pkm = PokemonParty_GetPkm(work->param->party, work->param->index);
        if (work->param->item == 0) {
            work->param->mode = PARTY_LIST_MODE_FIELD;
            PokemonList_ShowModeMessage(work);
            work->nextState = PARTY_LIST_STATE_SELECT;
        } else {
            u32 heldItem = PokemonParty_GetParam(work->pkm, PKM_PARAM_ITEM, NULL);

            if (heldItem == 0) {
                PokemonList_SetHeldItem(work, work->pkm, work->param->item);
                PokemonListPlate_Redraw(work, work->plates[work->cursorPos]);
                PokemonListMessage_CreateWordSet(work, work->message);
                PokemonListMessage_SetPkmName(work, work->message, 0, work->pkm);
                PokemonListMessage_SetItemName(work, work->message, 1, work->param->item);
                PokemonList_UpdateArceusForm(work, work->pkm, work->param->item);
                PokemonList_UpdateGenesectForm(work, work->pkm, work->param->item);
                if (PokemonListDemo_CanBecomeOrigin(work, work->pkm) == TRUE) {
                    PokemonListDemo_SetOrigin(work, work->pkm);
                    PokemonList_ShowMessage(work, PartyList_Text_GivenHold, TRUE, PokemonList_MessageDoneDemo);
                    work->demo = PARTY_LIST_DEMO_GIRATINA_ORIGIN;
                } else {
                    PokemonList_ShowMessage(work, PartyList_Text_GivenHold, TRUE, PokemonList_MessageDoneSelect);
                }
                PokemonListMessage_FreeWordSet(work, work->message);
                work->param->mode = PARTY_LIST_MODE_FIELD;
            } else {
                PokemonListMessage_CreateWordSet(work, work->message);
                PokemonListMessage_SetPkmName(work, work->message, 0, work->pkm);
                PokemonListMessage_SetItemTextName(work, work->message, 1, heldItem);
                PokemonList_ShowMessage(work, PartyList_Text_AlreadyHoldingWouldLike, FALSE, PokemonList_AskSwapItem);
                PokemonListMessage_FreeWordSet(work, work->message);
            }
        }
        work->nextState = PARTY_LIST_STATE_MESSAGE;
        work->state = PARTY_LIST_STATE_FADE_IN;
        work->showCloseAndShortcut = TRUE;
        PokemonListPlate_SetSelected(work, work->plates[work->cursorPos], TRUE);
        break;
    case PARTY_LIST_MODE_GIVE_ITEM_EXIT:
    case PARTY_LIST_MODE_GIVE_ITEM_RETURN: {
        u32 heldItem;
        u32 msg;

        work->cursorPos = work->param->index;
        work->pkm = PokemonParty_GetPkm(work->param->party, work->param->index);
        heldItem = PokemonParty_GetParam(work->pkm, PKM_PARAM_ITEM, NULL);
        PokemonListMessage_CreateWordSet(work, work->message);
        if (heldItem == 0) {
            msg = PartyList_Text_GivenHold;
            PokemonListMessage_SetPkmName(work, work->message, 0, work->pkm);
            PokemonListMessage_SetItemName(work, work->message, 1, work->param->item);
        } else {
            msg = PartyList_Text_TakenReplaced;
            PokemonListMessage_SetPkmName(work, work->message, 0, work->pkm);
            PokemonListMessage_SetItemName(work, work->message, 1, heldItem);
            PokemonListMessage_SetItemName(work, work->message, 2, work->param->item);
        }
        PokemonList_SetHeldItem(work, work->pkm, work->param->item);
        PokemonListPlate_Redraw(work, work->plates[work->cursorPos]);
        PokemonList_UpdateArceusForm(work, work->pkm, work->param->item);
        PokemonList_UpdateGenesectForm(work, work->pkm, work->param->item);
        if (PokemonListDemo_CanBecomeAltered(work, work->pkm) == TRUE) {
            PokemonListDemo_SetAltered(work, work->pkm);
            PokemonList_ShowMessage(work, msg, TRUE, PokemonList_MessageDoneDemo);
            work->demo = PARTY_LIST_DEMO_GIRATINA_ALTERED;
        } else if (work->param->mode == PARTY_LIST_MODE_GIVE_ITEM_EXIT) {
            PokemonList_ShowMessage(work, msg, TRUE, PokemonList_MessageDoneExit);
        } else {
            PokemonList_ShowMessage(work, msg, TRUE, PokemonList_MessageDoneSelect);
        }
        PokemonListMessage_FreeWordSet(work, work->message);
        if (work->param->mode == PARTY_LIST_MODE_GIVE_ITEM_EXIT) {
            work->param->result = PARTY_LIST_RESULT_ITEM_DONE;
        } else {
            work->param->mode = PARTY_LIST_MODE_FIELD;
        }
        work->nextState = PARTY_LIST_STATE_MESSAGE;
        work->state = PARTY_LIST_STATE_FADE_IN;
        work->showCloseAndShortcut = TRUE;
        break;
    }
    }
}

static void PokemonList_ShowModeMessage(PokemonListWork *work) {
    GFL_BGSystemLoadScript(0);
    switch (work->param->mode) {
    case PARTY_LIST_MODE_FIELD:
        PokemonListMessage_Open(work, work->message, PARTY_LIST_MESSAGE_WINDOW_SHORT);
        PokemonListMessage_Print(work, work->message, PartyList_Text_ChoosePokemon);
        work->showCloseAndShortcut = TRUE;
        break;
    case PARTY_LIST_MODE_BATTLE_TEAM:
        PokemonListBattle_ShowMessage(work);
        CellActor_SetVisible(work->backButton, FALSE);
        work->showCloseAndShortcut = FALSE;
        break;
    case PARTY_LIST_MODE_BATTLE_TEAM_CANCEL:
    case PARTY_LIST_MODE_BATTLE_INSTITUTE:
        work->showCloseAndShortcut = FALSE;
        break;
    case PARTY_LIST_MODE_USE_ITEM:
    case PARTY_LIST_MODE_EVOLUTION_ITEM:
        PokemonListMessage_Open(work, work->message, PARTY_LIST_MESSAGE_WINDOW_SHORT);
        PokemonListMessage_Print(work, work->message, PartyList_Text_UseWhichPokemon);
        work->showCloseAndShortcut = FALSE;
        work->allowEggs = FALSE;
        break;
    case PARTY_LIST_MODE_GIVE_ITEM:
    case PARTY_LIST_MODE_GIVE_MAIL:
        PokemonListMessage_Open(work, work->message, PARTY_LIST_MESSAGE_WINDOW_SHORT);
        PokemonListMessage_Print(work, work->message, PartyList_Text_GiveWhichPokemon);
        work->showCloseAndShortcut = FALSE;
        work->allowEggs = FALSE;
        break;
    case PARTY_LIST_MODE_TEACH_TM:
        PokemonListMessage_Open(work, work->message, PARTY_LIST_MESSAGE_WINDOW_SHORT);
        PokemonListMessage_Print(work, work->message, PartyList_Text_TeachWhichPokemon);
        work->showCloseAndShortcut = FALSE;
        work->allowEggs = FALSE;
        break;
    case PARTY_LIST_MODE_DAY_CARE:
        PokemonListMessage_Open(work, work->message, PARTY_LIST_MESSAGE_WINDOW_SHORT);
        PokemonListMessage_Print(work, work->message, PartyList_Text_DepositWhichPokemon);
        work->showCloseAndShortcut = FALSE;
        break;
    case PARTY_LIST_MODE_SELECT:
    case PARTY_LIST_MODE_MUSICAL:
        PokemonListMessage_Open(work, work->message, PARTY_LIST_MESSAGE_WINDOW_SHORT);
        PokemonListMessage_Print(work, work->message, PartyList_Text_ChoosePokemon);
        work->showCloseAndShortcut = FALSE;
        break;
    case PARTY_LIST_MODE_SELECT_EGG:
    case PARTY_LIST_MODE_SELECT_EGG_PROMPT:
        PokemonListMessage_Open(work, work->message, PARTY_LIST_MESSAGE_WINDOW_SHORT);
        PokemonListMessage_Print(work, work->message, PartyList_Text_PleaseSelectEgg);
        CellActor_SetVisible(work->backButton, FALSE);
        work->showCloseAndShortcut = FALSE;
        break;
    }
    PokemonList_RefreshCursor(work);
}

// A Pokémon was picked: what happens depends on the mode
static void PokemonList_SelectPokemon(PokemonListWork *work) {
    if (work->param->forceExit == TRUE) {
        work->state = PARTY_LIST_STATE_EXIT_WAIT_BUTTON;
        return;
    }
    switch (work->param->mode) {
    case PARTY_LIST_MODE_FIELD:
    case PARTY_LIST_MODE_BATTLE_TEAM:
    case PARTY_LIST_MODE_DAY_CARE:
    case PARTY_LIST_MODE_SELECT_EGG:
    case PARTY_LIST_MODE_BATTLE_TEAM_CANCEL:
    case PARTY_LIST_MODE_BATTLE_INSTITUTE:
    case PARTY_LIST_MODE_MUSICAL:
        PokemonList_BeginMenu(work);
        GFL_BGSystemLoadScript(0);
        PokemonList_OpenMenu(work);
        break;
    case PARTY_LIST_MODE_USE_ITEM:
        if (PokemonList_IsItemForMove(work, work->param->item) == TRUE) {
            PokemonList_BeginMenu(work);
            PokemonList_OpenMenu(work);
        } else if (StatusRecover_CanUseItem(work->pkm, work->param->item, 0, work->heapId) == TRUE) {
            u32 result = PokemonList_ShowItemResult(work, 0);
            BOOL used = StatusRecover_UseItem(work->pkm, work->param->item, 0, work->param->zoneId, work->heapId);

            if (result == PARTY_LIST_ITEM_EFFECT_LEVEL_UP) {
                if (used) {
                    JoinAvenue_RecordActivity(9);
                }
                PokemonListPlate_SetPkm(work, work->plates[work->cursorPos], work->pkm, 0);
            } else {
                if (result == PARTY_LIST_ITEM_EFFECT_LOWER_HP_EV || result == PARTY_LIST_ITEM_EFFECT_RAISE_HP_EV) {
                    PokemonListPlate_SetPkm(work, work->plates[work->cursorPos], work->pkm, 0);
                } else {
                    PokemonListPlate_Redraw(work, work->plates[work->cursorPos]);
                }
                GFL_SoundSEPlay(SEQ_SE_RECOVERY);
            }
            PokemonList_SubFromBag(work, work->param->item);
        } else if (work->param->item == ITEM_GRACIDEA && PokemonListDemo_CanBecomeSky(work, work->pkm) == TRUE) {
            PokemonListDemo_SetSky(work, work->pkm);
            work->param->result = PARTY_LIST_RESULT_ITEM_DONE;
            work->state = PARTY_LIST_STATE_DEMO_START;
            work->demo = PARTY_LIST_DEMO_SHAYMIN_SKY;
        } else if (work->param->item == ITEM_REVEAL_GLASS &&
                   PokemonListDemo_CanBecomeTherian(work, work->pkm) == TRUE &&
                   isOneShotDRObtained(work->param->trainerCard, 6, work->param->playerInfo) == TRUE) {
            PokemonListDemo_ToggleTherian(work, work->pkm);
            work->param->result = PARTY_LIST_RESULT_ITEM_DONE;
            work->state = PARTY_LIST_STATE_DEMO_START;
            work->demo = PARTY_LIST_DEMO_TOGGLE_THERIAN;
        } else if (work->param->item == ITEM_DNA_SPLICERS_FUSE) {
            u32 result = PokemonListDemo_CheckFuse(work, work->pkm);

            if (result == PARTY_LIST_FUSION_CHECK_NOT_KYUREM || result == PARTY_LIST_FUSION_CHECK_WRONG_FORM) {
                PokemonList_ShowItemUseless(work);
            } else if (result == PARTY_LIST_FUSION_CHECK_FAINTED) {
                PokemonList_ShowItemMessageSelect(work, PARTY_LIST_ITEM_MESSAGE_FAINTED);
            } else if (result == PARTY_LIST_FUSION_CHECK_CAN_FUSE) {
                PokemonList_ShowCursor(work, work->cursorPos);
                PokemonList_ShowSubCursor(work, work->cursorPos);
                work->selectPosition = work->cursorPos;
                work->param->result = PARTY_LIST_RESULT_ITEM_DONE;
                work->state = PARTY_LIST_STATE_SELECT_FUSION;
                work->showCloseAndShortcut = FALSE;
                PokemonListMessage_Open(work, work->message, PARTY_LIST_MESSAGE_WINDOW_SHORT);
                PokemonListMessage_Print(work, work->message, PartyList_Text_FuseWhichPokemon);
                PokemonList_RefreshCursor(work);
            }
        } else if (work->param->item == ITEM_DNA_SPLICERS_SEPARATE) {
            u32 result = PokemonListDemo_CheckSeparate(work, work->pkm);

            if (result == PARTY_LIST_FUSION_CHECK_PARTY_FULL) {
                PokemonList_ShowItemMessageSelect(work, PARTY_LIST_ITEM_MESSAGE_NO_FUSION_SPACE);
            } else if (result == PARTY_LIST_FUSION_CHECK_NOT_KYUREM || result == PARTY_LIST_FUSION_CHECK_WRONG_FORM) {
                PokemonList_ShowItemUseless(work);
            } else {
                work->selectPosition = work->cursorPos;
                work->param->result = PARTY_LIST_RESULT_ITEM_DONE;
                work->state = PARTY_LIST_STATE_DEMO_START;
                work->demo = PARTY_LIST_DEMO_KYUREM_SEPARATE;
                work->demoForm = PARTY_LIST_FUSION_PARTNER_SEPARATE;
            }
        } else {
            PokemonList_ShowItemUseless(work);
        }
        break;
    case PARTY_LIST_MODE_EVOLUTION_ITEM:
        if (PokemonList_CanEvolveWithItem(work, work->pkm, work->param->item)) {
            PokemonList_SubFromBag(work, work->param->item);
            work->state = PARTY_LIST_STATE_EXIT_WAIT_BUTTON;
            work->param->index = work->cursorPos;
            work->param->result = PARTY_LIST_RESULT_EVOLVE_ITEM;
        } else {
            PokemonList_ShowMessage(work, PartyList_Text_WontHaveAnyEffect, TRUE, PokemonList_MessageDoneExit);
        }
        break;
    case PARTY_LIST_MODE_GIVE_ITEM: {
        u32 heldItem = PokemonParty_GetParam(work->pkm, PKM_PARAM_ITEM, NULL);

        if (heldItem == 0) {
            if (PML_ItemIsMail(work->param->item) == TRUE) {
                work->state = PARTY_LIST_STATE_EXIT_WAIT_BUTTON;
                work->param->index = work->cursorPos;
                work->param->result = PARTY_LIST_RESULT_WRITE_MAIL;
            } else {
                work->param->result = PARTY_LIST_RESULT_ITEM_DONE;
                PokemonList_SetHeldItem(work, work->pkm, work->param->item);
                PokemonListPlate_Redraw(work, work->plates[work->cursorPos]);
                PokemonListMessage_CreateWordSet(work, work->message);
                PokemonListMessage_SetPkmName(work, work->message, 0, work->pkm);
                PokemonListMessage_SetItemName(work, work->message, 1, work->param->item);
                PokemonList_UpdateArceusForm(work, work->pkm, work->param->item);
                PokemonList_UpdateGenesectForm(work, work->pkm, work->param->item);
                if (PokemonListDemo_CanBecomeOrigin(work, work->pkm) == TRUE) {
                    PokemonListDemo_SetOrigin(work, work->pkm);
                    PokemonList_ShowMessage(work, PartyList_Text_GivenHold, TRUE, PokemonList_MessageDoneDemo);
                    work->demo = PARTY_LIST_DEMO_GIRATINA_ORIGIN;
                } else {
                    PokemonList_ShowMessage(work, PartyList_Text_GivenHold, TRUE, PokemonList_MessageDoneExit);
                }
                PokemonListMessage_FreeWordSet(work, work->message);
            }
        } else if (PML_ItemIsMail(heldItem) == TRUE) {
            work->param->result = PARTY_LIST_RESULT_ITEM_DONE;
            PokemonList_ShowMessage(work, PartyList_Text_MustRemoveMailBefore, TRUE, PokemonList_MessageDoneExit);
        } else {
            PokemonListMessage_CreateWordSet(work, work->message);
            PokemonListMessage_SetPkmName(work, work->message, 0, work->pkm);
            PokemonListMessage_SetItemTextName(work, work->message, 1, heldItem);
            PokemonList_ShowMessage(work, PartyList_Text_AlreadyHoldingWouldLike, FALSE, PokemonList_AskSwapItem);
            PokemonListMessage_FreeWordSet(work, work->message);
        }
        break;
    }
    case PARTY_LIST_MODE_GIVE_MAIL:
        if (PokemonParty_GetParam(work->pkm, PKM_PARAM_ITEM, NULL) == 0) {
            MailData *mail = MailBox_CopyMail(work->param->mailbox, 0, work->param->mailboxSlot, work->heapId);

            PokemonParty_SetParam(work->pkm, PKM_PARAM_MAIL, (u32)mail);
            GFL_HeapFree(mail);
            PokemonParty_SetParam(work->pkm, PKM_PARAM_ITEM, work->param->item);
            MailBox_ResetMail(work->param->mailbox, 0, work->param->mailboxSlot);
            PokemonList_ShowMessage(work, PartyList_Text_MailTransferredFromMailbox, TRUE, PokemonList_MessageDoneExit);
        } else {
            PokemonList_ShowMessage(work, PartyList_Text_PokemonHoldingItemCannot, TRUE, PokemonList_MessageDoneExit);
        }
        break;
    case PARTY_LIST_MODE_TEACH_TM:
        switch (PokemonList_CheckLearnMove(work, work->pkm, work->param->index)) {
        case PARTY_LIST_LEARN_EMPTY_SLOT:
            work->param->result = PARTY_LIST_RESULT_ITEM_DONE;
            PokemonListMessage_CreateWordSet(work, work->message);
            PokemonListMessage_SetPkmName(work, work->message, 0, work->pkm);
            PokemonListMessage_SetMoveName(work, work->message, 1, work->param->move);
            PokemonList_ShowMessage(work, PartyList_Text_Learned, TRUE, PokemonList_MessageDoneExit);
            PokemonListMessage_FreeWordSet(work, work->message);
            PokemonList_LearnMove(work, work->pkm);
            PokemonList_RaiseFriendship(work, work->pkm);
            break;
        case PARTY_LIST_LEARN_REPLACE_MOVE:
            PokemonListMessage_CreateWordSet(work, work->message);
            PokemonListMessage_SetPkmName(work, work->message, 0, work->pkm);
            PokemonListMessage_SetMoveName(work, work->message, 1, work->param->move);
            PokemonList_ShowMessage(work, PartyList_Text_WantsLearnMoveHowever, FALSE, PokemonList_AskReplaceMove);
            PokemonListMessage_FreeWordSet(work, work->message);
            break;
        case PARTY_LIST_LEARN_UNABLE:
            work->param->result = PARTY_LIST_RESULT_ITEM_DONE;
            PokemonListMessage_CreateWordSet(work, work->message);
            PokemonListMessage_SetPkmName(work, work->message, 0, work->pkm);
            PokemonListMessage_SetMoveName(work, work->message, 1, work->param->move);
            PokemonList_ShowMessage(work, PartyList_Text_NotCompatibleCantLearned, TRUE, PokemonList_MessageDoneExit);
            PokemonListMessage_FreeWordSet(work, work->message);
            break;
        case PARTY_LIST_LEARN_KNOWN:
            work->param->result = PARTY_LIST_RESULT_ITEM_DONE;
            PokemonListMessage_CreateWordSet(work, work->message);
            PokemonListMessage_SetPkmName(work, work->message, 0, work->pkm);
            PokemonListMessage_SetMoveName(work, work->message, 1, work->param->move);
            PokemonList_ShowMessage(work, PartyList_Text_AlreadyKnows, TRUE, PokemonList_MessageDoneExit);
            PokemonListMessage_FreeWordSet(work, work->message);
            break;
        }
        break;
    case PARTY_LIST_MODE_SELECT:
    case PARTY_LIST_MODE_SELECT_EGG_PROMPT:
        work->state = PARTY_LIST_STATE_EXIT_WAIT_BUTTON;
        work->param->index = work->cursorPos;
        work->param->result = PARTY_LIST_RESULT_DONE;
        break;
    default:
        PokemonList_BeginMenu(work);
        PokemonList_OpenMenu(work);
        break;
    }
}

// Opens the menu of what to do with the Pokémon picked
static void PokemonList_OpenMenu(PokemonListWork *work) {
    u32 items[8];

    GFL_BGSystemLoadScript(0);
    switch (work->param->mode) {
    case PARTY_LIST_MODE_FIELD:
        if (PokemonListPlate_IsEgg(work, work->plates[work->cursorPos]) == TRUE) {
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
            if (PML_ItemIsMail(PokemonParty_GetParam(work->pkm, PKM_PARAM_ITEM, NULL)) == TRUE) {
                items[3] = PARTY_LIST_MENU_MAIL;
            }
        }
        PokemonListMessage_CreateWordSet(work, work->message);
        PokemonListMessage_SetPkmName(work, work->message, 0, work->pkm);
        PokemonListMessage_Open(work, work->message, PARTY_LIST_MESSAGE_WINDOW_MENU);
        PokemonListMessage_Print(work, work->message, PartyList_Text_What);
        PokemonListMessage_FreeWordSet(work, work->message);
        break;
    case PARTY_LIST_MODE_BATTLE_TEAM:
    case PARTY_LIST_MODE_BATTLE_TEAM_CANCEL:
    case PARTY_LIST_MODE_BATTLE_INSTITUTE:
        if (PokemonListPlate_IsEgg(work, work->plates[work->cursorPos]) == TRUE) {
            items[0] = PARTY_LIST_MENU_SUMMARY;
            items[1] = PARTY_LIST_MENU_BACK;
            items[2] = PARTY_LIST_MENU_END;
        } else {
            items[0] = PARTY_LIST_MENU_BATTLE_ENTRY;
            items[1] = PARTY_LIST_MENU_SUMMARY;
            items[2] = PARTY_LIST_MENU_BACK;
            items[3] = PARTY_LIST_MENU_END;
        }
        PokemonListMessage_CreateWordSet(work, work->message);
        PokemonListMessage_SetPkmName(work, work->message, 0, work->pkm);
        PokemonListMessage_Open(work, work->message, PARTY_LIST_MESSAGE_WINDOW_MENU);
        PokemonListMessage_Print(work, work->message, PartyList_Text_What);
        PokemonListMessage_FreeWordSet(work, work->message);
        break;
    case PARTY_LIST_MODE_USE_ITEM:
        items[0] = PARTY_LIST_MENU_ITEM_MOVES;
        items[1] = PARTY_LIST_MENU_BACK;
        items[2] = PARTY_LIST_MENU_END;
        PokemonListMessage_CreateWordSet(work, work->message);
        PokemonListMessage_SetPkmName(work, work->message, 0, work->pkm);
        PokemonListMessage_Open(work, work->message, PARTY_LIST_MESSAGE_WINDOW_MENU);
        PokemonListMessage_Print(work, work->message, PokemonList_GetItemMenuMessage(work, work->param->item));
        PokemonListMessage_FreeWordSet(work, work->message);
        break;
    case PARTY_LIST_MODE_DAY_CARE:
        if (PokemonListPlate_IsEgg(work, work->plates[work->cursorPos]) == TRUE) {
            items[0] = PARTY_LIST_MENU_SUMMARY;
            items[1] = PARTY_LIST_MENU_BACK;
            items[2] = PARTY_LIST_MENU_END;
        } else {
            items[0] = PARTY_LIST_MENU_SELECT;
            items[1] = PARTY_LIST_MENU_SUMMARY;
            items[2] = PARTY_LIST_MENU_BACK;
            items[3] = PARTY_LIST_MENU_END;
        }
        PokemonListMessage_CreateWordSet(work, work->message);
        PokemonListMessage_SetPkmName(work, work->message, 0, work->pkm);
        PokemonListMessage_Open(work, work->message, PARTY_LIST_MESSAGE_WINDOW_MENU);
        PokemonListMessage_Print(work, work->message, PartyList_Text_What);
        PokemonListMessage_FreeWordSet(work, work->message);
        break;
    case PARTY_LIST_MODE_SELECT_EGG:
        if (PokemonListPlate_IsEgg(work, work->plates[work->cursorPos]) == TRUE) {
            items[0] = PARTY_LIST_MENU_CHOOSE;
            items[1] = PARTY_LIST_MENU_SUMMARY;
            items[2] = PARTY_LIST_MENU_BACK;
            items[3] = PARTY_LIST_MENU_END;
            PokemonListMessage_Open(work, work->message, PARTY_LIST_MESSAGE_WINDOW_MENU);
            PokemonListMessage_Print(work, work->message, PartyList_Text_WhatWillEgg);
        } else {
            items[0] = PARTY_LIST_MENU_SUMMARY;
            items[1] = PARTY_LIST_MENU_BACK;
            items[2] = PARTY_LIST_MENU_END;
            PokemonListMessage_CreateWordSet(work, work->message);
            PokemonListMessage_SetPkmName(work, work->message, 0, work->pkm);
            PokemonListMessage_Open(work, work->message, PARTY_LIST_MESSAGE_WINDOW_MENU);
            PokemonListMessage_Print(work, work->message, PartyList_Text_What);
            PokemonListMessage_FreeWordSet(work, work->message);
        }
        break;
    case PARTY_LIST_MODE_MUSICAL:
        if (MusicalSystem_CanJoin(work->pkm) == TRUE) {
            items[0] = PARTY_LIST_MENU_CHOOSE;
            items[1] = PARTY_LIST_MENU_SUMMARY;
            items[2] = PARTY_LIST_MENU_BACK;
            items[3] = PARTY_LIST_MENU_END;
        } else {
            items[0] = PARTY_LIST_MENU_SUMMARY;
            items[1] = PARTY_LIST_MENU_BACK;
            items[2] = PARTY_LIST_MENU_END;
        }
        PokemonListMessage_CreateWordSet(work, work->message);
        PokemonListMessage_SetPkmName(work, work->message, 0, work->pkm);
        PokemonListMessage_Open(work, work->message, PARTY_LIST_MESSAGE_WINDOW_MENU);
        PokemonListMessage_Print(work, work->message, PartyList_Text_What);
        PokemonListMessage_FreeWordSet(work, work->message);
        break;
    default:
        items[0] = PARTY_LIST_MENU_SUMMARY;
        items[1] = PARTY_LIST_MENU_BACK;
        items[2] = PARTY_LIST_MENU_END;
        break;
    }
    PokemonListMenu_Open(work, work->menu, items);
}

static void PokemonList_UpdateSelect(PokemonListWork *work) {
    switch (work->subState) {
    case PARTY_LIST_SUBSTATE_INIT:
        work->subState = PARTY_LIST_SUBSTATE_READ_INPUT;
        work->input = PARTY_LIST_INPUT_NONE;
        break;
    case PARTY_LIST_SUBSTATE_READ_INPUT:
        PokemonList_ReadSelectionInput(work);
        break;
    case PARTY_LIST_SUBSTATE_HANDLE_INPUT:
        switch (work->state) {
        case PARTY_LIST_STATE_SELECT_SWAP:
            PokemonList_HandleSwapSelection(work);
            break;
        case PARTY_LIST_STATE_SELECT_HP_SHARE:
            PokemonList_HandleHpShareSelection(work);
            break;
        case PARTY_LIST_STATE_SELECT_ITEM_SWAP:
            PokemonList_HandleItemSwapSelection(work);
            break;
        case PARTY_LIST_STATE_SELECT_FUSION:
            PokemonList_HandleFusionSelection(work);
            break;
        default:
            PokemonList_HandleSelectionInput(work);
            break;
        }
        break;
    }
}

static void PokemonList_RefreshCursor(PokemonListWork *work) {
    work->cursorPos = work->param->index;
    work->subState = PARTY_LIST_SUBSTATE_INIT;
    work->menuItem = PARTY_LIST_MENU_NONE;
    if (PokemonList_IsBattle(work) == TRUE) {
        PokemonListMenu_SetButtonActive(work->buttons[0], FALSE);
        PokemonListMenu_SetButtonActive(work->buttons[1], FALSE);
    }
    if (work->touch == FALSE) {
        if (work->cursorPos <= 5) {
            PokemonList_ShowCursor(work, work->cursorPos);
            PokemonListPlate_SetSelected(work, work->plates[work->cursorPos], TRUE);
        } else {
            PokemonListMenu_SetButtonActive(work->buttons[(u8)(work->cursorPos - 6)], TRUE);
        }
    } else {
        CellActor_SetVisible(work->cursor, FALSE);
        if (work->cursorPos <= 5) {
            if (work->state == PARTY_LIST_STATE_SELECT_SWAP || work->state == PARTY_LIST_STATE_SELECT_ITEM_SWAP ||
                work->state == PARTY_LIST_STATE_SELECT_FUSION) {
                PokemonListPlate_SetSelected(work, work->plates[work->cursorPos], TRUE);
            } else {
                PokemonListPlate_SetSelected(work, work->plates[work->cursorPos], FALSE);
            }
        } else {
            PokemonListMenu_SetButtonActive(work->buttons[(u8)(work->cursorPos - 6)], FALSE);
        }
    }
    CellActor_SetVisible(work->closeButton, work->showCloseAndShortcut);
    CellActor_SetVisible(work->shortcutMark, work->showCloseAndShortcut);
    CellActor_SetSequence(work->shortcutMark, work->param->keyItemRegistered + TOUCHBAR_ANIM_SHORTCUT_OFF);
    if (PokemonList_IsBattle(work) == TRUE || PokemonList_HasBackButton(work) == FALSE) {
        CellActor_SetVisible(work->backButton, FALSE);
    } else {
        CellActor_SetVisible(work->backButton, TRUE);
    }
}

static void PokemonList_HandleSelectionInput(PokemonListWork *work) {
    u8 i;

    PokemonListMessage_Close(work, work->message);
    if (PokemonList_IsBattle(work) == TRUE) {
        GFL_BGSystemFillScriptArea(0, 0, 0, 21, 32, 3, BGSYS_FILL_KEEP_PALETTE);
        for (i = 0; i < 6; i++) {
            work->param->picked[i] = 0;
        }
        for (i = 0; i < PARTY_LIST_PLATE_COUNT; i++) {
            int entry = PokemonListPlate_GetEntry(work->plates[i]);

            if (entry <= 5) {
                work->param->picked[entry] = i + 1;
            }
        }
    }
    switch (work->input) {
    case PARTY_LIST_INPUT_SELECT_POKEMON:
        CellActor_SetVisible(work->cursor, FALSE);
        work->pkm = PokemonParty_GetPkm(work->param->party, work->cursorPos);
        work->param->index = work->cursorPos;
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        PokemonList_SelectPokemon(work);
        break;
    case PARTY_LIST_INPUT_CONFIRM:
        if (PokemonList_IsBattle(work) == TRUE) {
            PokemonList_ConfirmBattleTeam(work);
        } else {
            work->state = PARTY_LIST_STATE_EXIT_WAIT_BUTTON;
            work->param->index = PARTY_LIST_CURSOR_CONFIRM;
            work->param->result = PARTY_LIST_RESULT_DONE;
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        }
        break;
    case PARTY_LIST_INPUT_CANCEL:
        if (work->cursorPos <= 5) {
            PokemonListPlate_SetSelected(work, work->plates[work->cursorPos], FALSE);
            CellActor_SetVisible(work->cursor, FALSE);
        }
        if (PokemonList_IsBattle(work) == TRUE) {
            PokemonListMenu_SetButtonActive(work->buttons[0], FALSE);
            PokemonListMenu_SetButtonPressed(work->buttons[1], 1);
            work->state = PARTY_LIST_STATE_WAIT_TEAM_BUTTON;
            work->cursorPos = PARTY_LIST_CURSOR_CANCEL;
        } else {
            work->state = PARTY_LIST_STATE_EXIT_WAIT_BUTTON;
            work->pressedButton = work->backButton;
            CellActor_SetSequence(work->pressedButton, TOUCHBAR_ANIM_BACK_PRESS);
        }
        work->param->index = PARTY_LIST_CURSOR_CANCEL;
        work->param->result = PARTY_LIST_RESULT_DONE;
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        break;
    case PARTY_LIST_INPUT_CLOSE:
        if (work->cursorPos <= 5) {
            PokemonListPlate_SetSelected(work, work->plates[work->cursorPos], FALSE);
            CellActor_SetVisible(work->cursor, FALSE);
        }
        work->state = PARTY_LIST_STATE_EXIT_WAIT_BUTTON;
        work->param->index = PARTY_LIST_CURSOR_CLOSE;
        work->param->result = PARTY_LIST_RESULT_DONE;
        GFL_SoundSEPlay(SEQ_SE_CLOSE1);
        work->pressedButton = work->closeButton;
        CellActor_SetSequence(work->pressedButton, TOUCHBAR_ANIM_CLOSE_PRESS);
        break;
    }
}

static void PokemonList_HandleSwapSelection(PokemonListWork *work) {
    PokemonListMessage_Close(work, work->message);
    if (work->input == PARTY_LIST_INPUT_SELECT_POKEMON && work->cursorPos == work->selectPosition) {
        work->input = PARTY_LIST_INPUT_CANCEL;
    }
    switch (work->input) {
    case PARTY_LIST_INPUT_SELECT_POKEMON:
        PokemonList_StartSwap(work);
        break;
    case PARTY_LIST_INPUT_CANCEL:
        work->pkm = NULL;
        work->state = PARTY_LIST_STATE_SELECT;
        PokemonList_ShowCursor(work, work->cursorPos);
        PokemonListPlate_SetSelected(work, work->plates[work->selectPosition], FALSE);
        CellActor_SetVisible(work->subCursor, FALSE);
        work->selectPosition = PARTY_LIST_CURSOR_NONE;
        work->param->index = work->cursorPos;
        PokemonList_ShowModeMessage(work);
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        break;
    }
}

static int PokemonList_CheckFusionPartner(PokemonListWork *work, u8 pos) {
    PartyPkm *pkm = PokemonParty_GetPkm(work->param->party, pos);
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

static void PokemonList_HandleFusionSelection(PokemonListWork *work) {
    PokemonListMessage_Close(work, work->message);
    if (work->input != PARTY_LIST_INPUT_SELECT_POKEMON || work->cursorPos == work->selectPosition) {
        work->pkm = NULL;
        work->state = PARTY_LIST_STATE_SELECT;
        PokemonList_ShowCursor(work, work->cursorPos);
        PokemonListPlate_SetSelected(work, work->plates[work->selectPosition], FALSE);
        CellActor_SetVisible(work->subCursor, FALSE);
        work->selectPosition = PARTY_LIST_CURSOR_NONE;
        work->param->index = work->cursorPos;
        PokemonList_ShowModeMessage(work);
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
    } else {
        int form;

        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        form = PokemonList_CheckFusionPartner(work, work->cursorPos);
        if (form == PARTY_LIST_FUSION_PARTNER_RESHIRAM || form == PARTY_LIST_FUSION_PARTNER_ZEKROM) {
            work->param->result = PARTY_LIST_RESULT_ITEM_DONE;
            work->state = PARTY_LIST_STATE_DEMO_START;
            work->demo = PARTY_LIST_DEMO_KYUREM_FUSE;
            work->demoForm = form;
        } else {
            PokemonList_ShowMessage(work, form + PartyList_Text_WontHaveAnyEffect, TRUE, PokemonList_MessageDoneSelect);
            PokemonList_ShowCursor(work, work->cursorPos);
            PokemonListPlate_SetSelected(work, work->plates[work->selectPosition], FALSE);
            PokemonListPlate_SetSelected(work, work->plates[work->cursorPos], FALSE);
            CellActor_SetVisible(work->subCursor, FALSE);
            work->param->index = work->cursorPos;
        }
    }
}

// Shares a fifth of the user's HP with the Pokémon picked, as Soft-Boiled and Milk Drink do outside battle
static void PokemonList_HandleHpShareSelection(PokemonListWork *work) {
    PokemonListMessage_Close(work, work->message);
    if (work->input == PARTY_LIST_INPUT_SELECT_POKEMON) {
        u32 hp;
        u32 maxHp;

        work->pkm = PokemonParty_GetPkm(work->param->party, work->cursorPos);
        hp = PokemonParty_GetParam(work->pkm, PKM_PARAM_HP, NULL);
        maxHp = PokemonParty_GetParam(work->pkm, PKM_PARAM_MAX_HP, NULL);
        if (work->cursorPos == work->selectPosition2 || hp == 0 || maxHp == hp) {
            PokemonList_ShowMessage(work, PartyList_Text_CantUsedPokemon, TRUE, PokemonList_MessageDoneSelect);
            PokemonList_ShowCursor(work, work->cursorPos);
            PokemonListPlate_SetSelected(work, work->plates[work->selectPosition2], FALSE);
            PokemonListPlate_SetSelected(work, work->plates[work->cursorPos], FALSE);
            CellActor_SetVisible(work->subCursor, FALSE);
            work->param->index = work->cursorPos;
        } else {
            PartyPkm *user;
            u32 userMaxHp;
            u32 userHp;
            u32 amount;

            PokemonListPlate_Redraw(work, work->plates[work->cursorPos]);
            work->pkm = PokemonParty_GetPkm(work->param->party, work->cursorPos);
            work->state = PARTY_LIST_STATE_HP_CHANGE_START;
            work->previousHp = PokemonListPlate_GetHp(work, work->plates[work->cursorPos]);
            work->hpDoneFunction = PokemonList_ShareHpDone;
            PokemonList_ShowCursor(work, work->cursorPos);
            PokemonListPlate_SetSelected(work, work->plates[work->selectPosition2], FALSE);
            CellActor_SetVisible(work->subCursor, FALSE);
            user = PokemonParty_GetPkm(work->param->party, work->selectPosition2);
            userMaxHp = PokemonParty_GetParam(user, PKM_PARAM_MAX_HP, NULL);
            userHp = PokemonParty_GetParam(user, PKM_PARAM_HP, NULL);
            amount = userMaxHp / 5;
            if (hp + amount > maxHp) {
                PokemonParty_SetParam(user, PKM_PARAM_HP, userHp - (maxHp - hp));
            } else {
                PokemonParty_SetParam(user, PKM_PARAM_HP, userHp - amount);
            }
            work->param->index = work->cursorPos;
            work->cursorPos = work->selectPosition2;
            PokemonListPlate_Redraw(work, work->plates[work->cursorPos]);
            GFL_SoundSEPlay(SEQ_SE_RECOVERY);
        }
    } else {
        work->pkm = NULL;
        work->state = PARTY_LIST_STATE_SELECT;
        PokemonList_ShowCursor(work, work->cursorPos);
        PokemonListPlate_SetSelected(work, work->plates[work->selectPosition2], FALSE);
        CellActor_SetVisible(work->subCursor, FALSE);
        work->selectPosition2 = PARTY_LIST_CURSOR_NONE;
        work->param->index = work->cursorPos;
        PokemonList_ShowModeMessage(work);
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
    }
}

// Decides the team in a battle's selection, if the regulation allows it
static void PokemonList_ConfirmBattleTeam(PokemonListWork *work) {
    Regulation *regulation = work->param->regulation;

    if (work->cursorPos != PARTY_LIST_CURSOR_CONFIRM) {
        if (work->cursorPos <= 5) {
            PokemonListPlate_SetSelected(work, work->plates[work->cursorPos], FALSE);
            CellActor_SetVisible(work->cursor, FALSE);
        }
        work->cursorPos = PARTY_LIST_CURSOR_CONFIRM;
    }
    work->param->index = PARTY_LIST_CURSOR_CONFIRM;
    {
        u8 picked[6] = { 0 };
        u8 i;
        u32 result;

        for (i = 0; i < PARTY_LIST_PLATE_COUNT; i++) {
            int entry = PokemonListPlate_GetEntry(work->plates[i]);

            if (entry <= 5) {
                picked[entry] = i + 1;
            }
        }
        result = PokemonRegulation_CheckPicked(regulation, work->param->party, picked);
        if (regulation->minCount > work->enteredCount) {
            PokemonList_ShowMessage(work, regulation->minCount + PartyList_Text_EggCannotHoldItem, TRUE,
                                    PokemonList_MessageDoneSelect);
            GFL_SoundSEPlay(SEQ_SE_BEEP);
        } else if (regulation->maxCount < work->enteredCount) {
            PokemonList_ShowMessage(work, regulation->maxCount + PartyList_Text_SixPokemonNeeded, TRUE,
                                    PokemonList_MessageDoneSelect);
            GFL_SoundSEPlay(SEQ_SE_BEEP);
        } else if (result == REGULATION_RESULT_LEVEL_TOTAL) {
            PokemonListMessage_CreateWordSet(work, work->message);
            PokemonListMessage_SetNumber(work, work->message, 0, regulation->maxLevelTotal, 3);
            PokemonList_ShowMessage(work, PartyList_Text_TotalAllPartyMembers, TRUE, PokemonList_MessageDoneSelect);
            GFL_SoundSEPlay(SEQ_SE_BEEP);
            PokemonListMessage_FreeWordSet(work, work->message);
        } else if (result == REGULATION_RESULT_REQUIRED) {
            PokemonList_ShowMessage(work, PartyList_Text_PokemonWhichMustParticipate, TRUE,
                                    PokemonList_MessageDoneSelect);
            GFL_SoundSEPlay(SEQ_SE_BEEP);
        } else {
            PokemonListMenu_SetButtonActive(work->buttons[1], FALSE);
            PokemonListMenu_SetButtonPressed(work->buttons[0], 1);
            work->state = PARTY_LIST_STATE_WAIT_TEAM_BUTTON;
            work->param->index = PARTY_LIST_CURSOR_CONFIRM;
            work->param->result = PARTY_LIST_RESULT_DONE;
            work->decided = TRUE;
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        }
    }
}

// Moves an item from one Pokémon to another, with its mail
static void PokemonList_MoveHeldItem(PokemonListWork *work, PartyPkm *from, PartyPkm *to, u16 item) {
    if (PML_ItemIsMail(item) == FALSE) {
        PokemonList_SetHeldItem(work, from, 0);
        PokemonList_SetHeldItem(work, to, item);
    } else {
        MailData *mail = CreateMailData(work->heapId);
        MailData *blank = CreateMailData(work->heapId);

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
static void PokemonList_SwapHeldItems(PokemonListWork *work, PartyPkm *pkmA, PartyPkm *pkmB, u16 itemA, u16 itemB) {
    MailData *mailA = CreateMailData(work->heapId);
    MailData *mailB = CreateMailData(work->heapId);
    MailData *blank = CreateMailData(work->heapId);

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

static void PokemonList_ShowItemSwapError(PokemonListWork *work, u32 messageId) {
    GFL_SoundSEPlay(SEQ_SE_BEEP);
    PokemonList_ShowCursor(work, work->cursorPos);
    PokemonListPlate_SetSelected(work, work->plates[work->selectPosition], FALSE);
    PokemonListPlate_SetSelected(work, work->plates[work->cursorPos], FALSE);
    CellActor_SetVisible(work->subCursor, FALSE);
    PokemonList_ShowMessage(work, messageId, TRUE, PokemonList_MessageDoneSelect);
}

// Gives the item of the Pokémon picked first to the one picked now, swapping their items
static void PokemonList_HandleItemSwapSelection(PokemonListWork *work) {
    if (work->input == PARTY_LIST_INPUT_SELECT_POKEMON) {
        PartyPkm *src = PokemonParty_GetPkm(work->param->party, work->selectPosition);
        PartyPkm *dst = PokemonParty_GetPkm(work->param->party, work->cursorPos);
        u16 srcSpecies = PokemonParty_GetParam(src, PKM_PARAM_LEGAL_SPECIES, NULL);
        u16 dstSpecies = PokemonParty_GetParam(dst, PKM_PARAM_LEGAL_SPECIES, NULL);
        u16 srcItem = PokemonParty_GetParam(src, PKM_PARAM_ITEM, NULL);
        u16 dstItem = PokemonParty_GetParam(dst, PKM_PARAM_ITEM, NULL);

        PokemonListMessage_Close(work, work->message);
        if ((dstSpecies == SPECIES_GIRATINA && srcItem == ITEM_GRISEOUS_ORB) ||
            (srcSpecies == SPECIES_GIRATINA && dstItem == ITEM_GRISEOUS_ORB)) {
            PokemonList_ShowItemSwapError(work, PartyList_Text_GriseousOrbCannotMoved);
        } else if (dstSpecies == SPECIES_GIRATINA && dstItem == ITEM_GRISEOUS_ORB) {
            PokemonList_ShowItemSwapError(work, PartyList_Text_GriseousOrbCannotMoved_2);
        } else if (dstSpecies == SPECIES_EGG) {
            PokemonList_ShowItemSwapError(work, PartyList_Text_EggCannotHoldItem);
        } else {
            if (dstItem == 0) {
                PokemonList_MoveHeldItem(work, src, dst, srcItem);
                PokemonListMessage_SetPkmName(work, work->message, 0, dst);
            } else {
                PokemonList_SwapHeldItems(work, src, dst, srcItem, dstItem);
                PokemonListMessage_SetPkmName(work, work->message, 0, src);
                PokemonListMessage_SetPkmName(work, work->message, 2, dst);
                PokemonListMessage_SetItemName(work, work->message, 3, dstItem);
            }
            PokemonList_UpdateSwappedItemForms(src, dst);
            PokemonListPlate_Redraw(work, work->plates[work->cursorPos]);
            PokemonListPlate_Redraw(work, work->plates[work->selectPosition]);
            PokemonList_ShowCursor(work, work->cursorPos);
            PokemonListPlate_SetSelected(work, work->plates[work->selectPosition], FALSE);
            PokemonListPlate_SetSelected(work, work->plates[work->cursorPos], FALSE);
            CellActor_SetVisible(work->subCursor, FALSE);
            if (dstItem == 0) {
                PokemonList_ShowMessage(work, PartyList_Text_GivenHold, TRUE, PokemonList_MessageDoneSelect);
            } else {
                PokemonList_ShowMessage(work, PartyList_Text_SSWereSwapped, TRUE, PokemonList_MessageDoneSelect);
            }
        }
        PokemonListMessage_FreeWordSet(work, work->message);
    } else {
        PokemonListMessage_Close(work, work->message);
        PokemonListMessage_FreeWordSet(work, work->message);
        work->pkm = NULL;
        work->state = PARTY_LIST_STATE_SELECT;
        PokemonList_ShowCursor(work, work->cursorPos);
        PokemonListPlate_SetSelected(work, work->plates[work->selectPosition], FALSE);
        PokemonListPlate_SetSelected(work, work->plates[work->cursorPos], FALSE);
        CellActor_SetVisible(work->subCursor, FALSE);
        // BUG: The selection of the Pokémon giving its item is kept, and that of Soft-Boiled's user is cleared instead
#ifdef BUGFIX
        work->selectPosition = PARTY_LIST_CURSOR_NONE;
#else
        work->selectPosition2 = PARTY_LIST_CURSOR_NONE;
#endif
        work->param->index = work->cursorPos;
        PokemonList_ShowModeMessage(work);
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
    }
}

static void PokemonList_ReadSelectionInput(PokemonListWork *work) {
    PokemonList_ReadCursorKeys(work);
    if (work->input == PARTY_LIST_INPUT_NONE) {
        PokemonList_HandleTouch(work);
    }
    if (work->input != PARTY_LIST_INPUT_NONE) {
        work->subState = PARTY_LIST_SUBSTATE_HANDLE_INPUT;
    }
    if (work->param->forceExit == TRUE) {
        work->subState = PARTY_LIST_SUBSTATE_HANDLE_INPUT;
        work->input = PARTY_LIST_INPUT_CANCEL;
    }
}

// A was pressed
static void PokemonList_HandleConfirmKey(PokemonListWork *work) {
    if (work->cursorPos == PARTY_LIST_CURSOR_CONFIRM) {
        work->input = PARTY_LIST_INPUT_CONFIRM;
    } else if (work->cursorPos == PARTY_LIST_CURSOR_CANCEL) {
        work->input = PARTY_LIST_INPUT_CANCEL;
    } else if (work->allowEggs == FALSE && PokemonListPlate_IsEgg(work, work->plates[work->cursorPos]) == TRUE) {
        GFL_SoundSEPlay(SEQ_SE_BEEP);
    } else if (work->state == PARTY_LIST_STATE_SELECT_ITEM_SWAP && work->cursorPos == work->selectPosition) {
        GFL_SoundSEPlay(SEQ_SE_BEEP);
    } else {
        work->input = PARTY_LIST_INPUT_SELECT_POKEMON;
    }
}

// Moves the cursor with the keys, and takes A, B, X and Y
static void PokemonList_ReadCursorKeys(PokemonListWork *work) {
    static const u8 sUpFromButtons[] = { 0, 1, 1, 3, 3, 5 };
    static const u8 sUpFromButtonsTwo[] = { 0, 0, 2, 2, 4, 4 };
    u32 trg = GCTX_HIDGetPressedKeys();
    u32 rep = GCTX_HIDGetTypedKeys();

    if (work->touch == TRUE && CellActor_IsVisible(work->cursor) == FALSE) {
        if (trg != 0 && !(trg & (PAD_BUTTON_B | PAD_BUTTON_X))) {
            if (work->cursorPos <= 5) {
                PokemonList_ShowCursor(work, work->cursorPos);
                PokemonListPlate_SetSelected(work, work->plates[work->cursorPos], TRUE);
            } else {
                PokemonListMenu_SetButtonActive(work->buttons[(u8)(work->cursorPos - 6)], TRUE);
                CellActor_SetVisible(work->cursor, FALSE);
            }
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            work->touch = FALSE;
        }
    } else {
        s32 dir = 0;

        if (trg != 0) {
            work->touch = FALSE;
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
            PokemonList_HandleConfirmKey(work);
        }
        if (dir != 0) {
            s32 previousPosition = work->cursorPos;
            BOOL done = FALSE;
            s32 last;

            if (PokemonList_IsBattle(work) == TRUE) {
                if (PokemonList_HasBattleCancelButton(work) == TRUE) {
                    last = PARTY_LIST_CURSOR_CANCEL;
                } else {
                    last = PARTY_LIST_CURSOR_CONFIRM;
                }
            } else {
                last = 5;
            }
            if ((work->cursorPos == PARTY_LIST_CURSOR_CONFIRM || work->cursorPos == PARTY_LIST_CURSOR_CANCEL) &&
                (rep & (PAD_KEY_UP | PAD_KEY_DOWN))) {
                u8 count = PokemonParty_GetPkmCount(work->param->party);

                if (rep & PAD_KEY_UP) {
                    if (work->cursorPos == PARTY_LIST_CURSOR_CANCEL ||
                        PokemonList_HasBattleCancelButton(work) == FALSE) {
                        work->cursorPos = sUpFromButtons[count - 1];
                    } else {
                        work->cursorPos = sUpFromButtonsTwo[count - 1];
                    }
                } else if (work->cursorPos == PARTY_LIST_CURSOR_CANCEL ||
                           PokemonList_HasBattleCancelButton(work) == FALSE) {
                    if (count > 1) {
                        work->cursorPos = 1;
                    } else {
                        work->cursorPos = 0;
                    }
                } else {
                    work->cursorPos = 0;
                }
            } else {
                do {
                    s32 next = work->cursorPos + dir;

                    if (next > last) {
                        if (last == PARTY_LIST_CURSOR_CONFIRM && dir > 1 &&
                            previousPosition != PARTY_LIST_CURSOR_CONFIRM) {
                            work->cursorPos = last;
                        } else {
                            work->cursorPos = next - (last + 1);
                        }
                    } else if (next < 0) {
                        if (last == PARTY_LIST_CURSOR_CONFIRM && dir < 1) {
                            work->cursorPos = last;
                        } else {
                            work->cursorPos = work->cursorPos + (last + 1) + dir;
                        }
                    } else {
                        work->cursorPos += dir;
                    }
                    if (work->cursorPos > 5 || PokemonListPlate_IsValid(work, work->plates[work->cursorPos]) == TRUE) {
                        done = TRUE;
                    }
                } while (done == FALSE);
            }
            if (previousPosition != work->cursorPos) {
                if (work->cursorPos <= 5) {
                    PokemonList_ShowCursor(work, work->cursorPos);
                    PokemonListPlate_SetSelected(work, work->plates[work->cursorPos], TRUE);
                } else {
                    PokemonListMenu_SetButtonActive(work->buttons[(u8)(work->cursorPos - 6)], TRUE);
                    CellActor_SetVisible(work->cursor, FALSE);
                }
                if (previousPosition <= 5) {
                    PokemonListPlate_SetSelected(work, work->plates[previousPosition], FALSE);
                } else {
                    PokemonListMenu_SetButtonActive(work->buttons[(u8)(previousPosition - 6)], FALSE);
                }
                work->flashTimer = 12;
            }
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
        }
    }
    if (trg & PAD_BUTTON_B) {
        if ((PokemonList_IsBattle(work) == FALSE || PokemonList_HasBattleCancelButton(work) == TRUE) &&
            PokemonList_HasBackButton(work) == TRUE) {
            work->input = PARTY_LIST_INPUT_CANCEL;
            work->pressedButton = work->backButton;
            CellActor_SetSequence(work->pressedButton, TOUCHBAR_ANIM_BACK_PRESS);
            work->touch = FALSE;
        }
    } else if (trg & PAD_BUTTON_X) {
        if (work->showCloseAndShortcut == TRUE) {
            work->input = PARTY_LIST_INPUT_CLOSE;
            work->pressedButton = work->closeButton;
            CellActor_SetSequence(work->pressedButton, TOUCHBAR_ANIM_CLOSE_PRESS);
            work->touch = FALSE;
        }
    } else if (trg & PAD_BUTTON_Y) {
        if (work->showCloseAndShortcut == TRUE) {
            work->param->keyItemRegistered ^= 1;
            CellActor_SetSequence(work->shortcutMark, work->param->keyItemRegistered + TOUCHBAR_ANIM_SHORTCUT_OFF);
            GFL_SoundSEPlay(SEQ_SE_SYS_07);
            work->touch = FALSE;
        }
    }
}

// Takes a touch of a plate or a button
static void PokemonList_HandleTouch(PokemonListWork *work) {
    u8 slots[PARTY_LIST_PLATE_COUNT];
    TouchRect plateRects[PARTY_LIST_PLATE_COUNT + 1];
    u8 count = 0;
    u8 i;
    s32 hit;

    for (i = 0; i < PARTY_LIST_PLATE_COUNT; i++) {
        if (PokemonListPlate_IsValid(work, work->plates[i]) == TRUE) {
            slots[count] = i;
            PokemonListPlate_GetTouchRect(work, work->plates[i], &plateRects[count]);
            count++;
        }
    }
    plateRects[count].top = TOUCH_RECT_END;
    hit = GFL_HIDGetTouchPressedRect(plateRects);
    if (hit != TOUCH_RECT_NONE) {
        if (work->allowEggs == FALSE && hit <= 5 && PokemonListPlate_IsEgg(work, work->plates[hit]) == TRUE) {
            GFL_SoundSEPlay(SEQ_SE_BEEP);
        } else if (work->state == PARTY_LIST_STATE_SELECT_ITEM_SWAP && hit <= 5 && hit == work->selectPosition) {
            GFL_SoundSEPlay(SEQ_SE_BEEP);
        } else {
            s32 previousPosition;

            work->input = PARTY_LIST_INPUT_SELECT_POKEMON;
            previousPosition = work->cursorPos;
            work->cursorPos = slots[hit];
            if (previousPosition <= 5) {
                PokemonListPlate_SetSelected(work, work->plates[previousPosition], FALSE);
            } else {
                PokemonListMenu_SetButtonActive(work->buttons[(u8)(previousPosition - 6)], FALSE);
            }
            if (work->cursorPos <= 5) {
                PokemonListPlate_SetSelected(work, work->plates[work->cursorPos], TRUE);
            } else {
                PokemonListMenu_SetButtonActive(work->buttons[(u8)(work->cursorPos - 6)], TRUE);
                CellActor_SetVisible(work->cursor, FALSE);
            }
            work->flashTimer = 12;
        }
        work->touch = TRUE;
    }
    if (hit == TOUCH_RECT_NONE) {
        TouchRect buttonRects[4] = {
            { 0, 0, 0, 0 },
            { 0, 0, 0, 0 },
            { 0, 0, 0, 0 },
            { TOUCH_RECT_END, 0, 0, 0 },
        };

        if (PokemonList_IsBattle(work) == TRUE) {
            if (PokemonList_HasBattleCancelButton(work) == TRUE) {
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
            if (PokemonList_HasBackButton(work) == TRUE) {
                buttonRects[1].top = 168;
                buttonRects[1].bottom = 192;
                buttonRects[1].left = 224;
                buttonRects[1].right = 248;
            }
            if (work->showCloseAndShortcut == TRUE) {
                buttonRects[2].top = 168;
                buttonRects[2].bottom = 192;
                buttonRects[2].left = 208;
                buttonRects[2].right = 232;
            }
        }
        hit = GFL_HIDGetTouchPressedRect(buttonRects);
        if (hit != TOUCH_RECT_NONE) {
            work->input = hit;
            work->touch = TRUE;
            if (hit == PARTY_LIST_INPUT_CANCEL) {
                CellActor_SetSequence(work->backButton, TOUCHBAR_ANIM_BACK_PRESS);
            }
        }
    }
    if (hit == TOUCH_RECT_NONE && work->showCloseAndShortcut == TRUE) {
        TouchRect markRects[2] = {
            { 0, 0, 0, 0 },
            { TOUCH_RECT_END, 0, 0, 0 },
        };

        markRects[0].top = 168;
        markRects[0].bottom = 192;
        markRects[0].left = 184;
        markRects[0].right = 208;
        if (GFL_HIDGetTouchPressedRect(markRects) != TOUCH_RECT_NONE) {
            work->param->keyItemRegistered ^= 1;
            CellActor_SetSequence(work->shortcutMark, work->param->keyItemRegistered + TOUCHBAR_ANIM_SHORTCUT_OFF);
            GFL_SoundSEPlay(SEQ_SE_SYS_07);
            work->touch = TRUE;
        }
    }
}

// Shows the cursor on a plate
static void PokemonList_ShowCursor(PokemonListWork *work, s32 pos) {
    CellActorPosition actorPosition;

    PokemonListPlate_GetCursorPosition(work, work->plates[pos], &actorPosition);
    CellActor_SetSurfacePosition(work->cursor, &actorPosition, 0);
    CellActor_SetVisible(work->cursor, TRUE);
    CellActor_SetBgPriority(work->cursor, 3);
    if (pos == 0) {
        CellActor_SetSequence(work->cursor, CURSOR_ANIM_FIRST);
    } else {
        CellActor_SetSequence(work->cursor, CURSOR_ANIM_OTHER);
    }
}

// Shows the second cursor on a plate, which marks the Pokémon picked first
static void PokemonList_ShowSubCursor(PokemonListWork *work, s32 pos) {
    CellActorPosition actorPosition;

    PokemonListPlate_GetCursorPosition(work, work->plates[pos], &actorPosition);
    CellActor_SetSurfacePosition(work->subCursor, &actorPosition, 0);
    CellActor_SetVisible(work->subCursor, TRUE);
    CellActor_SetBgPriority(work->subCursor, 2);
    if (pos == 0) {
        CellActor_SetSequence(work->subCursor, CURSOR_ANIM_SUB_FIRST);
    } else {
        CellActor_SetSequence(work->subCursor, CURSOR_ANIM_SUB_OTHER);
    }
}

static void PokemonList_UpdateMenu(PokemonListWork *work) {
    switch (work->subState) {
    case PARTY_LIST_SUBSTATE_INIT:
        PokemonList_BeginMenu(work);
        work->subState = PARTY_LIST_SUBSTATE_READ_INPUT;
        break;
    case PARTY_LIST_SUBSTATE_READ_INPUT: {
        u32 item;

        PokemonListMenu_Update(work, work->menu);
        item = PokemonListMenu_GetPicked(work, work->menu);
        if (item != PARTY_LIST_MENU_NONE) {
            work->menuItem = item;
            work->subState = PARTY_LIST_SUBSTATE_HANDLE_INPUT;
        }
        if (work->param->forceExit == TRUE) {
            work->subState = PARTY_LIST_SUBSTATE_HANDLE_INPUT;
        }
        break;
    }
    case PARTY_LIST_SUBSTATE_HANDLE_INPUT:
        PokemonList_EndMenu(work);
        PokemonList_DoMenuItem(work);
        break;
    }
}

// Dims the screen but the menu, for the menu to open
static void PokemonList_BeginMenu(PokemonListWork *work) {
    work->state = PARTY_LIST_STATE_MENU;
    work->subState = PARTY_LIST_SUBSTATE_INIT;
    G2x_SetBlendBrightness_(REG_BLDCNT_ADDR, GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ,
                            8);
    G2_SetWnd0Position(224, 168, 248, 192);
    G2_SetWnd0InsidePlane(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ,
                          FALSE);
    G2_SetWndOutsidePlane(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ,
                          TRUE);
    work->glowPaused = TRUE;
    CellActor_SetVisible(work->closeButton, FALSE);
    CellActor_SetVisible(work->backButton, FALSE);
    CellActor_SetVisible(work->shortcutMark, FALSE);
    GFL_BGSystemQueueScriptLoad(0);
    GCTX_HIDSetUsingTouch(work->touch);
}

static void PokemonList_EndMenu(PokemonListWork *work) {
    PokemonListMenu_Close(work, work->menu);
    PokemonListMessage_Close(work, work->message);
    if (PokemonList_IsBattle(work) == TRUE || PokemonList_HasBackButton(work) == FALSE) {
        CellActor_SetVisible(work->backButton, FALSE);
    } else {
        CellActor_SetVisible(work->backButton, TRUE);
    }
    if (work->menuItem != PARTY_LIST_MENU_ITEM && work->menuItem != PARTY_LIST_MENU_MAIL) {
        G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_PLANEMASK_BG2 | GX_PLANEMASK_OBJ, GX_PLANEMASK_BG3, 16, 10);
        work->glowPaused = FALSE;
    }
    GFL_BGSystemFillScriptAsync(0, 0);
    work->touch = GCTX_HIDIsUsingTouch();
}

// Does what the menu item picked does
static void PokemonList_DoMenuItem(PokemonListWork *work) {
    if (work->param->forceExit == TRUE) {
        work->state = PARTY_LIST_STATE_EXIT_WAIT_BUTTON;
        return;
    }
    switch (work->menuItem) {
    case PARTY_LIST_MENU_BACK:
        PokemonList_ShowCursor(work, work->cursorPos);
        work->pkm = NULL;
        work->state = PARTY_LIST_STATE_SELECT;
        PokemonList_ShowModeMessage(work);
        break;
    case PARTY_LIST_MENU_SWITCH:
        PokemonList_ShowCursor(work, work->cursorPos);
        PokemonList_ShowSubCursor(work, work->cursorPos);
        work->selectPosition = work->cursorPos;
        work->state = PARTY_LIST_STATE_SELECT_SWAP;
        work->pkm = NULL;
        work->showCloseAndShortcut = FALSE;
        PokemonListMessage_Open(work, work->message, PARTY_LIST_MESSAGE_WINDOW_SHORT);
        PokemonListMessage_Print(work, work->message, PartyList_Text_MoveWhere);
        PokemonList_RefreshCursor(work);
        break;
    case PARTY_LIST_MENU_ITEM: {
        PartyPkm *pkm = PokemonParty_GetPkm(work->param->party, work->cursorPos);
        u16 item = PokemonParty_GetParam(pkm, PKM_PARAM_ITEM, NULL);
        u16 species = PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL);
        u32 itemMenus[2][5] = {
            { PARTY_LIST_MENU_GIVE, PARTY_LIST_MENU_TAKE, PARTY_LIST_MENU_MOVE_ITEM, PARTY_LIST_MENU_BACK,
              PARTY_LIST_MENU_END },
            { PARTY_LIST_MENU_GIVE, PARTY_LIST_MENU_TAKE, PARTY_LIST_MENU_BACK, PARTY_LIST_MENU_END },
        };

        PokemonList_BeginMenu(work);
        PokemonListMessage_Open(work, work->message, PARTY_LIST_MESSAGE_WINDOW_MENU);
        PokemonListMessage_Print(work, work->message, PartyList_Text_WhatItem);
        if (item == ITEM_GRISEOUS_ORB && species == SPECIES_GIRATINA) {
            PokemonListMenu_Open(work, work->menu, itemMenus[1]);
        } else {
            PokemonListMenu_Open(work, work->menu, itemMenus[0]);
        }
        GFL_BGSystemLoadScript(0);
        break;
    }
    case PARTY_LIST_MENU_MAIL: {
        u32 mailMenu[5] = { PARTY_LIST_MENU_READ_MAIL, PARTY_LIST_MENU_TAKE_MAIL, PARTY_LIST_MENU_MOVE_MAIL,
                            PARTY_LIST_MENU_BACK, PARTY_LIST_MENU_END };

        PokemonList_BeginMenu(work);
        PokemonListMessage_Open(work, work->message, PARTY_LIST_MESSAGE_WINDOW_MENU);
        PokemonListMessage_Print(work, work->message, PartyList_Text_WhatItem);
        PokemonListMenu_Open(work, work->menu, mailMenu);
        GFL_BGSystemLoadScript(0);
        break;
    }
    case PARTY_LIST_MENU_SUMMARY:
        work->state = PARTY_LIST_STATE_EXIT_WAIT_BUTTON;
        work->param->index = work->cursorPos;
        work->param->result = PARTY_LIST_RESULT_SUMMARY;
        break;
    case PARTY_LIST_MENU_ENTER: {
        Regulation *regulation = work->param->regulation;
        BOOL full = FALSE;
        u32 result = PokemonListPlate_CheckEntry(work, work->plates[work->cursorPos]);

        if (result == PARTY_LIST_ENTRY_CHECK_ALLOWED) {
            PokemonListPlate_SetEntry(work, work->plates[work->cursorPos], work->enteredCount);
            work->enteredCount++;
            PokemonList_ShowModeMessage(work);
            if (work->enteredCount == regulation->maxCount) {
                full = TRUE;
            }
            work->state = PARTY_LIST_STATE_SELECT;
        } else if (result == PARTY_LIST_ENTRY_CHECK_SAME_SPECIES) {
            PokemonList_ShowMessage(work, PartyList_Text_IdenticalPokemonNotPermitted, TRUE,
                                    PokemonList_MessageDoneSelect);
            GFL_SoundSEPlay(SEQ_SE_BEEP);
        } else if (result == PARTY_LIST_ENTRY_CHECK_SAME_ITEM) {
            PokemonList_ShowMessage(work, PartyList_Text_SomePokemonHoldingIdentical, TRUE,
                                    PokemonList_MessageDoneSelect);
            GFL_SoundSEPlay(SEQ_SE_BEEP);
        } else if (result == PARTY_LIST_ENTRY_CHECK_FULL) {
            PokemonList_ShowMessage(work, regulation->maxCount + PartyList_Text_SixPokemonNeeded, TRUE,
                                    PokemonList_MessageDoneSelect);
            GFL_SoundSEPlay(SEQ_SE_BEEP);
        }
        work->pkm = NULL;
        if (full == TRUE) {
            PokemonListPlate_SetSelected(work, work->plates[work->cursorPos], FALSE);
            work->cursorPos = PARTY_LIST_CURSOR_CONFIRM;
            if (work->touch == FALSE) {
                PokemonListMenu_SetButtonActive(work->buttons[(u8)(work->cursorPos - 6)], TRUE);
                CellActor_SetVisible(work->cursor, FALSE);
            }
        } else if (work->touch == FALSE) {
            PokemonList_ShowCursor(work, work->cursorPos);
        }
        break;
    }
    case PARTY_LIST_MENU_WITHDRAW: {
        int entry = PokemonListPlate_GetEntry(work->plates[work->cursorPos]);
        u8 i;

        for (i = 0; i < PARTY_LIST_PLATE_COUNT; i++) {
            int other = PokemonListPlate_GetEntry(work->plates[i]);

            if (other <= 5 && other > entry) {
                PokemonListPlate_SetEntry(work, work->plates[i], other - 1);
            }
        }
        PokemonListPlate_SetEntry(work, work->plates[work->cursorPos], PARTY_LIST_ENTRY_ABLE);
        work->enteredCount--;
        if (work->touch == FALSE) {
            PokemonList_ShowCursor(work, work->cursorPos);
        }
        work->pkm = NULL;
        work->state = PARTY_LIST_STATE_SELECT;
        PokemonList_ShowModeMessage(work);
        break;
    }
    case PARTY_LIST_MENU_TAKE: {
        u32 item = PokemonParty_GetParam(work->pkm, PKM_PARAM_ITEM, NULL);

        PokemonList_UpdateArceusForm(work, work->pkm, 0);
        PokemonList_UpdateGenesectForm(work, work->pkm, 0);
        if (item == 0) {
            PokemonListMessage_CreateWordSet(work, work->message);
            PokemonListMessage_SetPkmName(work, work->message, 0, work->pkm);
            PokemonList_ShowMessage(work, PartyList_Text_IsntHoldingAnything, TRUE, PokemonList_MessageDoneSelect);
            PokemonListMessage_FreeWordSet(work, work->message);
        } else if (PokemonList_GetBagCount(work, item) == 999) {
            PokemonList_ShowMessage(work, PartyList_Text_BagFull, TRUE, PokemonList_MessageDoneSelect);
        } else {
            PokemonList_SetHeldItem(work, work->pkm, 0);
            PokemonListPlate_Redraw(work, work->plates[work->cursorPos]);
            PokemonListMessage_CreateWordSet(work, work->message);
            PokemonListMessage_SetPkmName(work, work->message, 0, work->pkm);
            PokemonListMessage_SetItemName(work, work->message, 1, item);
            if (PokemonListDemo_CanBecomeAltered(work, work->pkm) == TRUE) {
                PokemonListDemo_SetAltered(work, work->pkm);
                PokemonList_ShowMessage(work, PartyList_Text_ReceivedFrom, TRUE, PokemonList_MessageDoneDemo);
                work->demo = PARTY_LIST_DEMO_GIRATINA_ALTERED;
            } else {
                PokemonList_ShowMessage(work, PartyList_Text_ReceivedFrom, TRUE, PokemonList_MessageDoneSelect);
            }
            PokemonListMessage_FreeWordSet(work, work->message);
        }
        break;
    }
    case PARTY_LIST_MENU_MOVE_ITEM:
    case PARTY_LIST_MENU_MOVE_MAIL: {
        u32 item = PokemonParty_GetParam(work->pkm, PKM_PARAM_ITEM, NULL);

        PokemonList_UpdateArceusForm(work, work->pkm, 0);
        PokemonList_UpdateGenesectForm(work, work->pkm, 0);
        PokemonListPlate_Redraw(work, work->plates[work->cursorPos]);
        if (item == 0) {
            PokemonListMessage_CreateWordSet(work, work->message);
            PokemonListMessage_SetPkmName(work, work->message, 0, work->pkm);
            PokemonList_ShowMessage(work, PartyList_Text_IsntHoldingAnything, TRUE, PokemonList_MessageDoneSelect);
            PokemonListMessage_FreeWordSet(work, work->message);
        } else {
            PokemonListMessage_CreateWordSet(work, work->message);
            PokemonListMessage_SetPkmName(work, work->message, 0, work->pkm);
            PokemonListMessage_SetItemName(work, work->message, 1, item);
            PokemonList_ShowCursor(work, work->cursorPos);
            PokemonList_ShowSubCursor(work, work->cursorPos);
            work->selectPosition = work->cursorPos;
            work->state = PARTY_LIST_STATE_SELECT_ITEM_SWAP;
            work->pkm = NULL;
            work->showCloseAndShortcut = FALSE;
            PokemonListMessage_Open(work, work->message, PARTY_LIST_MESSAGE_WINDOW_SHORT);
            PokemonListMessage_Print(work, work->message, PartyList_Text_MoveWhere);
            PokemonList_RefreshCursor(work);
        }
        break;
    }
    case PARTY_LIST_MENU_CHOOSE:
        work->state = PARTY_LIST_STATE_EXIT_WAIT_BUTTON;
        work->param->index = work->cursorPos;
        work->param->result = PARTY_LIST_RESULT_DONE;
        break;
    case PARTY_LIST_MENU_GIVE:
        work->state = PARTY_LIST_STATE_EXIT_WAIT_BUTTON;
        work->param->index = work->cursorPos;
        work->param->result = PARTY_LIST_RESULT_GIVE_ITEM;
        break;
    case PARTY_LIST_MENU_READ_MAIL:
        work->state = PARTY_LIST_STATE_EXIT_WAIT_BUTTON;
        work->param->index = work->cursorPos;
        work->param->result = PARTY_LIST_RESULT_READ_MAIL;
        break;
    case PARTY_LIST_MENU_TAKE_MAIL:
        PokemonList_ShowMessage(work, PartyList_Text_SendRemovedMailPc, FALSE, PokemonList_AskTakeMail);
        break;
    case PARTY_LIST_MENU_SELECT:
        work->state = PARTY_LIST_STATE_EXIT_WAIT_BUTTON;
        work->param->index = work->cursorPos;
        work->param->result = PARTY_LIST_RESULT_DONE;
        break;
    case PARTY_LIST_MENU_MOVE1:
    case PARTY_LIST_MENU_MOVE2:
    case PARTY_LIST_MENU_MOVE3:
    case PARTY_LIST_MENU_MOVE4:
        if (work->param->mode == PARTY_LIST_MODE_USE_ITEM) {
            if (StatusRecover_CanUseItem(work->pkm, work->param->item, work->menuItem - PARTY_LIST_MENU_MOVE1,
                                         work->heapId) == TRUE) {
                u32 move =
                    PokemonParty_GetParam(work->pkm, PKM_PARAM_MOVE1 + work->menuItem - PARTY_LIST_MENU_MOVE1, NULL);

                GFL_BGSystemLoadScript(0);
                PokemonList_ShowItemResult(work, move);
                StatusRecover_UseItem(work->pkm, work->param->item, work->menuItem - PARTY_LIST_MENU_MOVE1,
                                      work->param->zoneId, work->heapId);
                PokemonListPlate_Redraw(work, work->plates[work->cursorPos]);
                PokemonList_SubFromBag(work, work->param->item);
                GFL_SoundSEPlay(SEQ_SE_RECOVERY);
            } else {
                PokemonList_ShowItemUseless(work);
            }
        } else {
            u32 hm = PokemonList_GetHMResult(work->pkm, work->menuItem - PARTY_LIST_MENU_MOVE1);

            if (hm == PARTY_LIST_RESULT_MILK_DRINK || hm == PARTY_LIST_RESULT_SOFTBOILED) {
                if (IsZoneNormal(work->param->zoneId) == FALSE) {
                    PokemonList_ShowMessage(work, PartyList_Text_CantUseHere, TRUE, PokemonList_MessageDoneSelect);
                } else {
                    u32 maxHp = PokemonParty_GetParam(work->pkm, PKM_PARAM_MAX_HP, NULL);
                    u32 hp = PokemonParty_GetParam(work->pkm, PKM_PARAM_HP, NULL);

                    if (hp > maxHp / 5) {
                        PokemonList_ShowCursor(work, work->cursorPos);
                        PokemonList_ShowSubCursor(work, work->cursorPos);
                        work->selectPosition2 = work->cursorPos;
                        work->pkm = NULL;
                        work->state = PARTY_LIST_STATE_SELECT_HP_SHARE;
                        work->showCloseAndShortcut = FALSE;
                        PokemonListMessage_Open(work, work->message, PARTY_LIST_MESSAGE_WINDOW_SHORT);
                        PokemonListMessage_Print(work, work->message, PartyList_Text_UseWhichPokemon_2);
                        PokemonList_RefreshCursor(work);
                    } else {
                        PokemonList_ShowMessage(work, PartyList_Text_NotEnoughHp, TRUE, PokemonList_MessageDoneSelect);
                    }
                }
            } else {
                switch (CheckAllowHMEvent(hm - PARTY_LIST_RESULT_CUT, &work->param->action)) {
                case PARTY_LIST_HM_CHECK_ALLOWED:
                    work->state = PARTY_LIST_STATE_EXIT_WAIT_BUTTON;
                    work->param->index = work->cursorPos;
                    work->param->result = hm;
                    break;
                case PARTY_LIST_HM_CHECK_UNAVAILABLE:
                    PokemonList_ShowMessage(work, PartyList_Text_CantUseHere, TRUE, PokemonList_MessageDoneSelect);
                    break;
                case PARTY_LIST_HM_CHECK_BADGE_REQUIRED:
                    PokemonList_ShowMessage(work, PartyList_Text_CantUsedUntilNew, TRUE, PokemonList_MessageDoneSelect);
                    break;
                case PARTY_LIST_HM_CHECK_WITH_PARTNER:
                    PokemonListMessage_CreateWordSet(work, work->message);
                    PokemonListMessage_SetMoveName(work, work->message, 0, *(sHMMoves + hm - PARTY_LIST_RESULT_CUT));
                    PokemonList_ShowMessage(work, PartyList_Text_CannotUsedWhenSomeone, TRUE,
                                            PokemonList_MessageDoneSelect);
                    PokemonListMessage_FreeWordSet(work, work->message);
                    break;
                case PARTY_LIST_HM_CHECK_ALREADY_SURFING:
                    PokemonList_ShowMessage(work, PartyList_Text_YoureAlreadySurfing, TRUE,
                                            PokemonList_MessageDoneSelect);
                    break;
                }
            }
        }
        break;
    default:
        PokemonList_ShowCursor(work, work->cursorPos);
        work->pkm = NULL;
        work->state = PARTY_LIST_STATE_SELECT;
        PokemonList_ShowModeMessage(work);
        break;
    }
}

// Waits for the message to be read
static void PokemonList_WaitMessage(PokemonListWork *work) {
    if (PokemonListMessage_IsDone(work, work->message) == TRUE) {
        if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
            work->touch = FALSE;
        }
        if (GFL_HIDIsTouchPressed() == TRUE) {
            work->touch = TRUE;
        }
        work->messageDoneFunction(work);
    }
}

void PokemonList_ShowMessage(PokemonListWork *work, u32 messageId, BOOL waitInput,
                             void (*doneFunction)(PokemonListWork *work)) {
    work->state = PARTY_LIST_STATE_MESSAGE;
    work->messageWaitInput = waitInput;
    work->messageDoneFunction = doneFunction;
    PokemonListMessage_Open(work, work->message, PARTY_LIST_MESSAGE_WINDOW_WIDE);
    PokemonListMessage_PrintStream(work, work->message, messageId, waitInput);
    CellActor_SetVisible(work->backButton, FALSE);
    CellActor_SetVisible(work->closeButton, FALSE);
    CellActor_SetVisible(work->shortcutMark, FALSE);
}

static void PokemonList_UpdateSubMenu(PokemonListWork *work) {
    u32 item;

    PokemonListMenu_Update(work, work->menu);
    item = PokemonListMenu_GetPicked(work, work->menu);
    if (item != PARTY_LIST_MENU_NONE) {
        work->menuFunction(work, item);
        PokemonListMenu_Close(work, work->menu);
    }
}

static void PokemonList_OpenSubMenu(PokemonListWork *work, void (*func)(PokemonListWork *work, u32 item)) {
    work->state = PARTY_LIST_STATE_SUBMENU;
    work->menuFunction = func;
    PokemonListMenu_OpenYesNumber(work, work->menu);
}

// Slides the plates of the two Pokémon being swapped out, swaps them, and slides them back in
static void PokemonList_UpdateSwap(PokemonListWork *work) {
    switch (work->subState) {
    case PARTY_LIST_SUBSTATE_SWAP_OUT:
        PokemonListPlate_ClearSlid(work, work->plates[work->cursorPos], work->swapStep);
        PokemonListPlate_ClearSlid(work, work->plates[work->selectPosition], work->swapStep);
        work->swapStep++;
        PokemonListPlate_DrawSlid(work, work->plates[work->cursorPos], work->swapStep);
        PokemonListPlate_DrawSlid(work, work->plates[work->selectPosition], work->swapStep);
        if (work->swapStep >= 16) {
            PokemonParty_SwapPkms(work->param->party, work->cursorPos, work->selectPosition, work->heapId);
            PokemonListPlate_SetPkm(work, work->plates[work->cursorPos],
                                    PokemonParty_GetPkm(work->param->party, work->cursorPos), work->swapStep);
            PokemonListPlate_SetPkm(work, work->plates[work->selectPosition],
                                    PokemonParty_GetPkm(work->param->party, work->selectPosition), work->swapStep);
            work->subState = PARTY_LIST_SUBSTATE_SWAP_IN;
            GFL_SoundSEPlay(SEQ_SE_SYS_03);
        }
        break;
    case PARTY_LIST_SUBSTATE_SWAP_IN:
        PokemonListPlate_ClearSlid(work, work->plates[work->cursorPos], work->swapStep);
        PokemonListPlate_ClearSlid(work, work->plates[work->selectPosition], work->swapStep);
        work->swapStep--;
        PokemonListPlate_DrawSlid(work, work->plates[work->cursorPos], work->swapStep);
        PokemonListPlate_DrawSlid(work, work->plates[work->selectPosition], work->swapStep);
        if (work->swapStep == 0) {
            PokemonList_EndSwap(work);
        }
        break;
    }
}

static void PokemonList_StartSwap(PokemonListWork *work) {
    work->state = PARTY_LIST_STATE_SWAP;
    work->subState = PARTY_LIST_SUBSTATE_SWAP_OUT;
    work->swapStep = 0;
    GFL_SoundSEPlay(SEQ_SE_SYS_02);
    CellActor_SetVisible(work->cursor, FALSE);
    CellActor_SetVisible(work->subCursor, FALSE);
}

static void PokemonList_EndSwap(PokemonListWork *work) {
    work->pkm = NULL;
    work->state = PARTY_LIST_STATE_SELECT;
    PokemonList_ShowCursor(work, work->cursorPos);
    PokemonListPlate_SetSelected(work, work->plates[work->selectPosition], FALSE);
    CellActor_SetVisible(work->subCursor, FALSE);
    work->selectPosition = PARTY_LIST_CURSOR_NONE;
    work->param->index = work->cursorPos;
    PokemonList_ShowModeMessage(work);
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

BOOL PokemonList_IsBattle(PokemonListWork *work) {
    if (work->param->mode == PARTY_LIST_MODE_BATTLE_TEAM || work->param->mode == PARTY_LIST_MODE_BATTLE_TEAM_CANCEL ||
        work->param->mode == PARTY_LIST_MODE_BATTLE_INSTITUTE) {
        return TRUE;
    }
    return FALSE;
}

// Whether the cancel button is shown next to the battle's decide button
static BOOL PokemonList_HasBattleCancelButton(PokemonListWork *work) {
    if (work->param->mode == PARTY_LIST_MODE_BATTLE_TEAM) {
        return FALSE;
    }
    return TRUE;
}

static BOOL PokemonList_HasBackButton(PokemonListWork *work) {
    if (work->param->mode == PARTY_LIST_MODE_SELECT_EGG) {
        return FALSE;
    }
    return TRUE;
}

// Whether a Pokémon can learn the move to teach: 0 into an empty slot, 1 in place of a move, 2 not at all, and 3 if
// it knows it already
u32 PokemonList_CheckLearnMove(PokemonListWork *work, PartyPkm *pkm, u8 pos) {
    u8 i;
    BOOL hasEmptySlot = FALSE;
    u32 ret;

    if (work->wasTutorMode == TRUE) {
        u32 moveA = work->param->move;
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
        if (work->param->learnable & (1 << pos)) {
            if (hasEmptySlot == TRUE) {
                return PARTY_LIST_LEARN_EMPTY_SLOT;
            }
            return PARTY_LIST_LEARN_REPLACE_MOVE;
        }
        return PARTY_LIST_LEARN_UNABLE;
    }
    for (i = 0; i < 4; i++) {
        u32 move = PokemonParty_GetParam(pkm, PKM_PARAM_MOVE1 + i, NULL);

        if (move == work->param->move) {
            return PARTY_LIST_LEARN_KNOWN;
        }
        if (move == 0) {
            hasEmptySlot = TRUE;
        }
    }
    if (work->param->item != 0) {
        u8 tm = PML_ItemGetTMBitMask(work->param->item);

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

BOOL PokemonList_CanEvolveWithItem(PokemonListWork *work, PartyPkm *pkm, u16 item) {
    return CheckEvolveSpecies(work->param->party, pkm, EVO_CHECK_ITEM, item, work->param->season, NULL, work->heapId);
}

void PokemonList_PrintString(PokemonListWork *work, BmpWindow *window, u16 messageId, u16 x, s16 y, u16 color) {
    StringBuf *str = GFL_MessageDataLoadStringBufferNew(work->messageData, messageId);

    PrintQueue_PrintColor(work->printQueue, BmpWindow_GetBitmap(window), x, y, str, work->font, color);
    GFL_StringBufFree(str);
}

void PokemonList_PrintStringSmall(PokemonListWork *work, BmpWindow *window, u32 messageId, int x, s16 y, u16 color) {
    StringBuf *str = GFL_MessageDataLoadStringBufferNew(work->messageData, messageId);

    PrintQueue_PrintColor(work->printQueue, BmpWindow_GetBitmap(window), x, y, str, work->smallFont, color);
    GFL_StringBufFree(str);
}

// Draws a string at once, without the print queue
void PokemonList_DrawStringSmall(PokemonListWork *work, BmpWindow *window, u32 messageId, int x, s16 y, u16 color) {
    StringBuf *str = GFL_MessageDataLoadStringBufferNew(work->messageData, messageId);

    GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(window), x, y, str, work->smallFont, color);
    GFL_StringBufFree(str);
}

void PokemonList_PrintWordSetString(PokemonListWork *work, BmpWindow *window, WordSet *wordSet, u32 messageId, s16 x,
                                    s16 y, u16 color) {
    StringBuf *buf = GFL_StringBufCreate(16, work->heapId);
    StringBuf *str = GFL_MessageDataLoadStringBufferNew(work->messageData, messageId);

    GFL_WordSetFormatStringBuffer(wordSet, buf, str);
    PrintQueue_PrintColor(work->printQueue, BmpWindow_GetBitmap(window), x, y, buf, work->font, color);
    GFL_StringBufFree(str);
    GFL_StringBufFree(buf);
}

void PokemonList_PrintWordSetStringSmall(PokemonListWork *work, BmpWindow *window, WordSet *wordSet, u32 messageId,
                                         s16 x, s16 y, u16 color) {
    StringBuf *buf = GFL_StringBufCreate(16, work->heapId);
    StringBuf *str = GFL_MessageDataLoadStringBufferNew(work->messageData, messageId);

    GFL_WordSetFormatStringBuffer(wordSet, buf, str);
    PrintQueue_PrintColor(work->printQueue, BmpWindow_GetBitmap(window), x, y, buf, work->smallFont, color);
    GFL_StringBufFree(str);
    GFL_StringBufFree(buf);
}

void PokemonList_DrawWordSetStringSmall(PokemonListWork *work, BmpWindow *window, WordSet *wordSet, u32 messageId,
                                        s16 x, s16 y, u16 color) {
    StringBuf *buf = GFL_StringBufCreate(16, work->heapId);
    StringBuf *str = GFL_MessageDataLoadStringBufferNew(work->messageData, messageId);

    GFL_WordSetFormatStringBuffer(wordSet, buf, str);
    GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(window), x, y, buf, work->smallFont, color);
    GFL_StringBufFree(str);
    GFL_StringBufFree(buf);
}

// Called once a message is read: back to picking a Pokémon
void PokemonList_MessageDoneSelect(PokemonListWork *work) {
    PokemonListMessage_Close(work, work->message);
    work->state = PARTY_LIST_STATE_SELECT;
    PokemonList_ShowModeMessage(work);
}

// Called once a message is read: the list ends
void PokemonList_MessageDoneExit(PokemonListWork *work) {
    work->state = PARTY_LIST_STATE_EXIT_WAIT_BUTTON;
}

// Called once a message about using an item is read: back to picking a Pokémon, if there are items left
void PokemonList_MessageDoneItem(PokemonListWork *work) {
    if (PokemonList_GetBagCount(work, work->param->item)) {
        PokemonListMessage_Close(work, work->message);
        work->state = PARTY_LIST_STATE_SELECT;
        PokemonList_ShowModeMessage(work);
    } else {
        PokemonListMessage_Close(work, work->message);
        PokemonListMessage_CreateWordSet(work, work->message);
        PokemonListMessage_SetItemName(work, work->message, 0, work->param->item);
        PokemonList_ShowMessage(work, PartyList_Text_UsedLast, TRUE, PokemonList_MessageDoneExit);
        PokemonListMessage_FreeWordSet(work, work->message);
    }
}

// Asks whether to replace an old move with the new one
void PokemonList_AskReplaceMove(PokemonListWork *work) {
    PokemonList_OpenSubMenu(work, PokemonList_AnswerReplaceMove);
}

static void PokemonList_AnswerReplaceMove(PokemonListWork *work, u32 item) {
    PokemonListMessage_Close(work, work->message);
    if (item == PARTY_LIST_MENU_YES) {
        if (work->param->mode == PARTY_LIST_MODE_USE_ITEM || work->param->mode == PARTY_LIST_MODE_REPLACE_LEVEL_MOVE) {
            work->param->result = PARTY_LIST_RESULT_REPLACE_LEVEL_MOVE;
        } else {
            work->param->result = PARTY_LIST_RESULT_REPLACE_TM_MOVE;
        }
        PokemonList_ShowMessage(work, PartyList_Text_WhichMoveShouldForgotten, TRUE, PokemonList_MessageDoneExit);
    } else {
        PokemonListMessage_CreateWordSet(work, work->message);
        PokemonListMessage_SetMoveName(work, work->message, 1, work->param->move);
        PokemonList_ShowMessage(work, PartyList_Text_GiveUpLearningMove, FALSE, PokemonList_AskCancelLearning);
        PokemonListMessage_FreeWordSet(work, work->message);
    }
}

// Asks whether to give up learning the new move
static void PokemonList_AskCancelLearning(PokemonListWork *work) {
    PokemonList_OpenSubMenu(work, PokemonList_AnswerCancelLearning);
}

static void PokemonList_AnswerCancelLearning(PokemonListWork *work, u32 item) {
    PokemonListMessage_Close(work, work->message);
    if (item == PARTY_LIST_MENU_YES) {
        work->param->result = PARTY_LIST_RESULT_ITEM_DONE;
        PokemonListMessage_CreateWordSet(work, work->message);
        PokemonListMessage_SetPkmName(work, work->message, 0, work->pkm);
        PokemonListMessage_SetMoveName(work, work->message, 1, work->param->move);
        if (work->param->mode == PARTY_LIST_MODE_USE_ITEM || work->param->mode == PARTY_LIST_MODE_REPLACE_LEVEL_MOVE) {
            PokemonList_ShowMessage(work, PartyList_Text_DidNotLearn, TRUE, PokemonList_LearnMessageDone);
        } else {
            PokemonList_ShowMessage(work, PartyList_Text_DidNotLearn, TRUE, PokemonList_MessageDoneExit);
        }
        PokemonListMessage_FreeWordSet(work, work->message);
    } else {
        PokemonListMessage_CreateWordSet(work, work->message);
        PokemonListMessage_SetPkmName(work, work->message, 0, work->pkm);
        PokemonListMessage_SetMoveName(work, work->message, 1, work->param->move);
        PokemonList_ShowMessage(work, PartyList_Text_WantsLearnMoveHowever, FALSE, PokemonList_AskReplaceMove);
        PokemonListMessage_FreeWordSet(work, work->message);
    }
}

// The move was forgotten: the new one takes its slot
static void PokemonList_LearnInSlot(PokemonListWork *work) {
    PokemonListMessage_Close(work, work->message);
    PokemonListMessage_CreateWordSet(work, work->message);
    PokemonListMessage_SetPkmName(work, work->message, 0, work->pkm);
    PokemonListMessage_SetMoveName(work, work->message, 1, work->param->move);
    if (work->param->mode == PARTY_LIST_MODE_USE_ITEM || work->param->mode == PARTY_LIST_MODE_REPLACE_LEVEL_MOVE) {
        PokemonList_ShowMessage(work, PartyList_Text_Learned, TRUE, PokemonList_LearnMessageDone);
    } else {
        PokemonList_ShowMessage(work, PartyList_Text_Learned, TRUE, PokemonList_MessageDoneExit);
        PokemonList_RaiseFriendship(work, work->pkm);
        work->param->result = PARTY_LIST_RESULT_ITEM_DONE;
    }
    PokemonListMessage_FreeWordSet(work, work->message);
    PokemonList_SetMove(work, work->pkm, work->param->moveSlot);
}

// Asks whether to swap the item held for the one given
static void PokemonList_AskSwapItem(PokemonListWork *work) {
    PokemonList_OpenSubMenu(work, PokemonList_AnswerSwapItem);
}

static void PokemonList_AnswerSwapItem(PokemonListWork *work, u32 item) {
    if (item == PARTY_LIST_MENU_YES) {
        u32 heldItem = PokemonParty_GetParam(work->pkm, PKM_PARAM_ITEM, NULL);

        if (PokemonList_GetBagCount(work, heldItem) == 999) {
            if (work->param->mode == PARTY_LIST_MODE_GIVE_FROM_BAG) {
                work->param->mode = PARTY_LIST_MODE_FIELD;
                PokemonListMessage_Close(work, work->message);
                PokemonList_ShowMessage(work, PartyList_Text_BagFull, TRUE, PokemonList_MessageDoneSelect);
            } else {
                work->state = PARTY_LIST_STATE_EXIT_WAIT_BUTTON;
                PokemonListMessage_Close(work, work->message);
                PokemonList_ShowMessage(work, PartyList_Text_BagFull, TRUE, PokemonList_MessageDoneExit);
            }
        } else if (PML_ItemIsMail(work->param->item) == TRUE) {
            work->param->index = work->cursorPos;
            work->state = PARTY_LIST_STATE_EXIT_WAIT_BUTTON;
            work->param->result = PARTY_LIST_RESULT_WRITE_MAIL;
        } else {
            BOOL griseousForm;
            BOOL plateForm;

            PokemonListMessage_Close(work, work->message);
            PokemonList_SetHeldItem(work, work->pkm, work->param->item);
            PokemonListPlate_Redraw(work, work->plates[work->cursorPos]);
            PokemonList_UpdateArceusForm(work, work->pkm, work->param->item);
            PokemonList_UpdateGenesectForm(work, work->pkm, work->param->item);
            griseousForm = PokemonListDemo_CanBecomeOrigin(work, work->pkm);
            plateForm = PokemonListDemo_CanBecomeAltered(work, work->pkm);
            PokemonListMessage_CreateWordSet(work, work->message);
            PokemonListMessage_SetItemName(work, work->message, 1, heldItem);
            PokemonListMessage_SetItemName(work, work->message, 2, work->param->item);
            if (work->param->mode == PARTY_LIST_MODE_GIVE_FROM_BAG) {
                work->param->mode = PARTY_LIST_MODE_FIELD;
                if (griseousForm == TRUE) {
                    PokemonListDemo_SetOrigin(work, work->pkm);
                    PokemonList_ShowMessage(work, PartyList_Text_TakenReplaced, TRUE, PokemonList_MessageDoneDemo);
                    work->demo = PARTY_LIST_DEMO_GIRATINA_ORIGIN;
                } else if (plateForm == TRUE) {
                    PokemonListDemo_SetAltered(work, work->pkm);
                    PokemonList_ShowMessage(work, PartyList_Text_TakenReplaced, TRUE, PokemonList_MessageDoneDemo);
                    work->demo = PARTY_LIST_DEMO_GIRATINA_ALTERED;
                } else {
                    PokemonList_ShowMessage(work, PartyList_Text_TakenReplaced, TRUE, PokemonList_MessageDoneSelect);
                }
            } else {
                work->param->result = PARTY_LIST_RESULT_ITEM_DONE;
                if (griseousForm == TRUE) {
                    PokemonListDemo_SetOrigin(work, work->pkm);
                    PokemonList_ShowMessage(work, PartyList_Text_TakenReplaced, TRUE, PokemonList_MessageDoneDemo);
                    work->demo = PARTY_LIST_DEMO_GIRATINA_ORIGIN;
                } else if (plateForm == TRUE) {
                    PokemonListDemo_SetAltered(work, work->pkm);
                    PokemonList_ShowMessage(work, PartyList_Text_TakenReplaced, TRUE, PokemonList_MessageDoneDemo);
                    work->demo = PARTY_LIST_DEMO_GIRATINA_ALTERED;
                } else {
                    PokemonList_ShowMessage(work, PartyList_Text_TakenReplaced, TRUE, PokemonList_MessageDoneExit);
                }
            }
            PokemonListMessage_FreeWordSet(work, work->message);
        }
    } else if (work->param->mode == PARTY_LIST_MODE_GIVE_FROM_BAG) {
        work->param->mode = PARTY_LIST_MODE_FIELD;
        PokemonListMessage_Close(work, work->message);
        work->state = PARTY_LIST_STATE_SELECT;
        PokemonList_ShowModeMessage(work);
    } else {
        work->state = PARTY_LIST_STATE_EXIT_WAIT_BUTTON;
    }
}

// The user's HP has gone down: the HP it shares is given to the Pokémon picked, whose HP goes up next
static void PokemonList_ShareHpDone(PokemonListWork *work) {
    PartyPkm *user = PokemonParty_GetPkm(work->param->party, work->selectPosition2);
    // Read but not used
    u32 userHp = PokemonParty_GetParam(user, PKM_PARAM_HP, NULL);
    u32 userMaxHp = PokemonParty_GetParam(user, PKM_PARAM_MAX_HP, NULL);
    PartyPkm *target = PokemonParty_GetPkm(work->param->party, work->param->index);
    u32 hp = PokemonParty_GetParam(work->pkm, PKM_PARAM_HP, NULL);
    u32 maxHp = PokemonParty_GetParam(work->pkm, PKM_PARAM_MAX_HP, NULL);

    work->cursorPos = work->param->index;
    if (hp + userMaxHp / 5 > maxHp) {
        PokemonParty_SetParam(target, PKM_PARAM_HP, maxHp);
    } else {
        PokemonParty_SetParam(target, PKM_PARAM_HP, hp + userMaxHp / 5);
    }
    work->hpDoneFunction = PokemonList_ShareHpEnd;
    work->state = PARTY_LIST_STATE_HP_CHANGE_START;
    work->playHealSe = TRUE;
}

static void PokemonList_ShareHpEnd(PokemonListWork *work) {
    u16 hp = PokemonListPlate_GetHp(work, work->plates[work->param->index]);

    work->cursorPos = work->param->index;
    PokemonListMessage_CreateWordSet(work, work->message);
    PokemonListMessage_SetPkmName(work, work->message, 0, work->pkm);
    if (work->previousHp != 0) {
        PokemonListMessage_SetNumber(work, work->message, 1, hp - work->previousHp, 3);
        PokemonList_ShowMessage(work, PartyList_Text_SHpRestoredBy, TRUE, PokemonList_MessageDoneSelect);
    }
    PokemonListMessage_FreeWordSet(work, work->message);
}

// Asks whether to take the mail
static void PokemonList_AskTakeMail(PokemonListWork *work) {
    PokemonList_OpenSubMenu(work, PokemonList_AnswerTakeMail);
}

static void PokemonList_AnswerTakeMail(PokemonListWork *work, u32 item) {
    PokemonListMessage_Close(work, work->message);
    if (item == PARTY_LIST_MENU_YES) {
        s32 slot = MailBox_GetFreeSlot(work->param->mailbox, 0);

        if (slot >= 0) {
            MailData *mail = CreateMailData(work->heapId);

            PokemonParty_GetParam(work->pkm, PKM_PARAM_MAIL, mail);
            MailBox_SetMail(work->param->mailbox, 0, slot, mail);
            GFL_HeapFree(mail);
            PokemonParty_SetParam(work->pkm, PKM_PARAM_ITEM, 0);
            PokemonListPlate_Redraw(work, work->plates[work->cursorPos]);
            PokemonList_ShowMessage(work, PartyList_Text_MailSentPc, TRUE, PokemonList_MessageDoneSelect);
        } else {
            PokemonList_ShowMessage(work, PartyList_Text_PcsMailboxFull, TRUE, PokemonList_MessageDoneSelect);
        }
    } else {
        PokemonList_ShowMessage(work, PartyList_Text_IfMailRemovedIts, FALSE, PokemonList_AskDeleteMail);
    }
}

// Asks whether to take the mail anyway, which loses its message
static void PokemonList_AskDeleteMail(PokemonListWork *work) {
    PokemonList_OpenSubMenu(work, PokemonList_AnswerDeleteMail);
}

static void PokemonList_AnswerDeleteMail(PokemonListWork *work, u32 item) {
    PokemonListMessage_Close(work, work->message);
    if (item == PARTY_LIST_MENU_YES) {
        u32 heldItem = PokemonParty_GetParam(work->pkm, PKM_PARAM_ITEM, NULL);

        if (PokemonList_GetBagCount(work, heldItem) == 999) {
            PokemonList_ShowMessage(work, PartyList_Text_BagFull, TRUE, PokemonList_MessageDoneSelect);
        } else {
            PokemonList_AddToBag(work, heldItem);
            PokemonParty_SetParam(work->pkm, PKM_PARAM_ITEM, 0);
            PokemonListPlate_Redraw(work, work->plates[work->cursorPos]);
            PokemonList_ShowMessage(work, PartyList_Text_MailTakenFromPokemon, TRUE, PokemonList_MessageDoneSelect);
        }
    } else {
        PokemonListMessage_Close(work, work->message);
        work->state = PARTY_LIST_STATE_SELECT;
        PokemonList_ShowModeMessage(work);
    }
}

// Called once a message is read: the form change is shown
static void PokemonList_MessageDoneDemo(PokemonListWork *work) {
    PokemonListMessage_Close(work, work->message);
    work->state = PARTY_LIST_STATE_DEMO_START;
}

// The time to pick a team ran out
void PokemonList_TimeUp(PokemonListWork *work) {
    if (work->timeUp == FALSE && work->state != PARTY_LIST_STATE_EXIT_WAIT_BUTTON &&
        work->state != PARTY_LIST_STATE_EXIT_WAIT_WIPE && work->state != PARTY_LIST_STATE_FADE_IN &&
        work->state != PARTY_LIST_STATE_WAIT_WIPE) {
        if (work->state == PARTY_LIST_STATE_MENU) {
            PokemonList_EndMenu(work);
        }
        work->timeUp = TRUE;
        work->state = work->syncOnTimeUp == TRUE ? PARTY_LIST_STATE_SYNC_START : PARTY_LIST_STATE_EXIT_FADE;
        work->param->index = PARTY_LIST_CURSOR_CONFIRM;
        work->param->result = PARTY_LIST_RESULT_DONE;
        if (work->decided == FALSE) {
            Regulation *regulation;
            u8 i;

            for (i = 0; i < 6; i++) {
                work->param->picked[i] = 0;
            }
            regulation = work->param->regulation;
            if (PokemonRegulation_PickTeam(regulation, work->param->party, work->param->picked) == 0) {
                for (i = 0; i < 6; i++) {
                    work->param->picked[i] = 0;
                }
                for (i = 0; i < regulation->minCount; i++) {
                    work->param->picked[i] = i + 1;
                }
            }
        }
    }
}

static void PokemonList_LearnMove(PokemonListWork *work, PartyPkm *pkm) {
    if (work->param->mode == PARTY_LIST_MODE_USE_ITEM || work->param->mode == PARTY_LIST_MODE_REPLACE_LEVEL_MOVE) {
        PokemonParty_LearnMove(pkm, work->param->move);
    } else {
        PokemonParty_LearnMoveTutor(pkm, work->param->move);
    }
}

static void PokemonList_SetMove(PokemonListWork *work, PartyPkm *pkm, u8 slot) {
    if (work->param->mode == PARTY_LIST_MODE_USE_ITEM || work->param->mode == PARTY_LIST_MODE_REPLACE_LEVEL_MOVE) {
        PokemonParty_SetMove(pkm, work->param->move, slot);
    } else {
        PokemonParty_SetMoveKeepPP(pkm, work->param->move, slot);
    }
}

static void PokemonList_RaiseFriendship(PokemonListWork *work, PartyPkm *pkm) {
    FriendshipManagerCalculation(pkm, FRIENDSHIP_REASON_LEARN_MOVE, work->param->zoneId, work->heapId);
}

// Gives a Pokémon an item from the bag, putting the item it held back in the bag
static void PokemonList_SetHeldItem(PokemonListWork *work, PartyPkm *pkm, u16 item) {
    u32 heldItem = PokemonParty_GetParam(pkm, PKM_PARAM_ITEM, NULL);

    if (heldItem != 0) {
        PokemonList_AddToBag(work, heldItem);
    }
    PokemonParty_SetParam(pkm, PKM_PARAM_ITEM, item);
    if (item != 0) {
        PokemonList_SubFromBag(work, item);
    }
}

static u16 PokemonList_GetBagCount(PokemonListWork *work, u16 item) {
    return BagSave_GetItemCountByID(work->param->bag, item, work->heapId);
}

static void PokemonList_SubFromBag(PokemonListWork *work, u16 item) {
    BagSave_SubItem(work->param->bag, item, 1, work->heapId);
}

static void PokemonList_AddToBag(PokemonListWork *work, u16 item) {
    BagSave_AddItem(work->param->bag, item, 1, work->heapId);
}
