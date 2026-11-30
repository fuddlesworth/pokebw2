// The ROM names this file mb_parent_sys.c.
#include "types.h"
#include "app/multiboot_parent/multiboot_parent.h"
#include "app/multiboot_parent/multiboot_parent_data_convert_system.h"
#include "app/multiboot_parent/multiboot_parent_multiboot_comm_system.h"
#include "app/multiboot_parent/multiboot_parent_multiboot_util_message.h"
#include "constants/arc.h"
#include "constants/field_script.h"
#include "constants/items.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "constants/version.h"
#include "field/event/event_one_time_gifts.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_random.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_wm_icon.h"
#include "gfl/save/save_backup_system.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/card.h"
#include "nitro/fs.h"
#include "nitro/gx.h"
#include "nitro/mb.h"
#include "nitro/os.h"
#include "nitro/wm.h"
#include "pml/pml_met_data.h"
#include "pml/pml_pokemon_party.h"
#include "system/game/game_data.h"
#include "system/game/game_dsi.h"
#include "system/game/game_event_work.h"
#include "system/game/game_record.h"
#include "system/join_avenue/join_avenue_data.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_bag.h"
#include "system/save_data/save_data_box.h"
#include "system/save_data/save_data_pokedex.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_wipe.h"
#include "system/ui/ui_word_set.h"
#include "text/system/net_error.h"
#include "wifi/device/device_wireless_scan.h"

// The DS Download Play parent (mb_parent_sys.c): sends a program to another system by DS Download Play and stores the
// Pokémon it sends back. The Poké Transfer Lab starts it to bring Pokémon over from the Gen 4 games, and the start
// menu's item starts it with a game data of its own; that this is the Pokémon Dream Radar's transfer is our inference,
// from the second child program, the Lock Capsule it gives and the Dream Radar flag it checks

// The game's GGID for DS Download Play
#define MULTIBOOT_PARENT_GGID 0x1380

// The states of MBParent_Main
enum {
    MULTIBOOT_PARENT_STATE_WIPE_IN,
    MULTIBOOT_PARENT_STATE_WAIT_WIPE_IN,
    MULTIBOOT_PARENT_STATE_WIPE_OUT,
    MULTIBOOT_PARENT_STATE_WAIT_WIPE_OUT,
    MULTIBOOT_PARENT_STATE_ASK_START,
    MULTIBOOT_PARENT_STATE_WAIT_ASK_MESSAGE,
    MULTIBOOT_PARENT_STATE_ASK_ANSWER,
    MULTIBOOT_PARENT_STATE_SETUP_DOWNLOAD,
    MULTIBOOT_PARENT_STATE_DOWNLOAD,
    MULTIBOOT_PARENT_STATE_END_DOWNLOAD,
    MULTIBOOT_PARENT_STATE_WAIT_NET_START,
    MULTIBOOT_PARENT_STATE_WAIT_CHILD,
    MULTIBOOT_PARENT_STATE_LOAD_CHILD_PROGRAM,
    MULTIBOOT_PARENT_STATE_CHILD_PROGRAM_LOADED,
    MULTIBOOT_PARENT_STATE_WAIT_CHILD_REQUEST,
    MULTIBOOT_PARENT_STATE_SEND_PROGRAM,
    MULTIBOOT_PARENT_STATE_WAIT_PROGRAM_SENT,
    MULTIBOOT_PARENT_STATE_WAIT_POKEMON,
    MULTIBOOT_PARENT_STATE_ACK_POKEMON,
    MULTIBOOT_PARENT_STATE_WAIT_ACK,
    MULTIBOOT_PARENT_STATE_STORE_POKEMON,
    MULTIBOOT_PARENT_STATE_SAVE,
    MULTIBOOT_PARENT_STATE_SAVED,
    MULTIBOOT_PARENT_STATE_SEND_BOX_SPACE,
    MULTIBOOT_PARENT_STATE_WAIT_CHILD_NEXT,
    MULTIBOOT_PARENT_STATE_FINISH,
    MULTIBOOT_PARENT_STATE_WAIT_FINISH,
    MULTIBOOT_PARENT_STATE_SEND_END,
    MULTIBOOT_PARENT_STATE_WAIT_END,
    MULTIBOOT_PARENT_STATE_WAIT_NET_END,
    MULTIBOOT_PARENT_STATE_TIMEOUT,
    MULTIBOOT_PARENT_STATE_WAIT_TIMEOUT,
    MULTIBOOT_PARENT_STATE_RESULT,
    MULTIBOOT_PARENT_STATE_NO_WIRELESS,
};

// The steps of the distribution, MBParent_UpdateDistribution's (the wireless, the measure of the channels, DS Download
// Play's entry and the wireless's end), and then of the save that the Pokémon received are stored with, which
// MBParent_UpdateTransfer runs in step with the child, in the work's distributionSequence
// 14, 15 and 18 are unused
enum {
    MULTIBOOT_PARENT_DISTANCE_SEQUENCE_START_WIRELESS,
    MULTIBOOT_PARENT_DISTANCE_SEQUENCE_MEASURE_CHANNEL,
    MULTIBOOT_PARENT_DISTANCE_SEQUENCE_START_MULTIBOOT_PARENT,
    MULTIBOOT_PARENT_DISTANCE_SEQUENCE_ENTRY,
    MULTIBOOT_PARENT_DISTANCE_SEQUENCE_COMPLETE,
    MULTIBOOT_PARENT_DISTANCE_SEQUENCE_DONE,
    MULTIBOOT_PARENT_DISTANCE_SEQUENCE_END_WIRELESS,
    MULTIBOOT_PARENT_DISTANCE_SEQUENCE_WAIT_WIRELESS_END,
    MULTIBOOT_PARENT_DISTANCE_SEQUENCE_STOPPED,
    MULTIBOOT_PARENT_SAVE_SEQUENCE_SEND_SYNC_1,
    MULTIBOOT_PARENT_SAVE_SEQUENCE_WAIT_SYNC_1,
    MULTIBOOT_PARENT_SAVE_SEQUENCE_START,
    MULTIBOOT_PARENT_SAVE_SEQUENCE_WAIT_LAST,
    MULTIBOOT_PARENT_SAVE_SEQUENCE_WAIT_CHILD_START,
    MULTIBOOT_PARENT_SAVE_SEQUENCE_SEND_SYNC_3 = 16,
    MULTIBOOT_PARENT_SAVE_SEQUENCE_SEND_SYNC_4,
    MULTIBOOT_PARENT_SAVE_SEQUENCE_WAIT_SYNC_4 = 19,
    MULTIBOOT_PARENT_SAVE_SEQUENCE_WAIT_FRAMES,
    MULTIBOOT_PARENT_SAVE_SEQUENCE_FINISH,
    MULTIBOOT_PARENT_SAVE_SEQUENCE_SEND_SYNC_2,
};

// The steps of the cancel of the distribution, in MBParent_UpdateEntry: none, the question printed, the yes/no menu,
// its answer and the cancel
enum {
    MULTIBOOT_PARENT_CANCEL_SEQUENCE_NONE,
    MULTIBOOT_PARENT_CANCEL_SEQUENCE_PRINT,
    MULTIBOOT_PARENT_CANCEL_SEQUENCE_ASK,
    MULTIBOOT_PARENT_CANCEL_SEQUENCE_ANSWER,
    MULTIBOOT_PARENT_CANCEL_SEQUENCE_CANCELLED,
};

// The steps of MBParent_UpdateResult, for the start menu's transfer: the result the child sends, the questions about
// it and their answers, the Pokémon received, and the item the child offers
enum {
    MULTIBOOT_PARENT_RESULT_SEQUENCE_WAIT_RESULT,
    MULTIBOOT_PARENT_RESULT_SEQUENCE_ASK_RECEIVE,
    MULTIBOOT_PARENT_RESULT_SEQUENCE_RECEIVE_ANSWER,
    MULTIBOOT_PARENT_RESULT_SEQUENCE_PRINT_MORE,
    MULTIBOOT_PARENT_RESULT_SEQUENCE_WAIT_MORE_MESSAGE,
    MULTIBOOT_PARENT_RESULT_SEQUENCE_PRINT_FLAG1,
    MULTIBOOT_PARENT_RESULT_SEQUENCE_ASK_FLAG1,
    MULTIBOOT_PARENT_RESULT_SEQUENCE_FLAG1_ANSWER,
    MULTIBOOT_PARENT_RESULT_SEQUENCE_ASK_FLAG2,
    MULTIBOOT_PARENT_RESULT_SEQUENCE_FLAG2_ANSWER,
    MULTIBOOT_PARENT_RESULT_SEQUENCE_PRINT_CONFIRM,
    MULTIBOOT_PARENT_RESULT_SEQUENCE_ASK_CONFIRM,
    MULTIBOOT_PARENT_RESULT_SEQUENCE_CONFIRM_ANSWER,
    MULTIBOOT_PARENT_RESULT_SEQUENCE_SEND_ANSWER,
    MULTIBOOT_PARENT_RESULT_SEQUENCE_RECEIVE_POKEMON,
    MULTIBOOT_PARENT_RESULT_SEQUENCE_ACK_POKEMON,
    MULTIBOOT_PARENT_RESULT_SEQUENCE_WAIT_RECEIVED_MESSAGE,
    MULTIBOOT_PARENT_RESULT_SEQUENCE_PRINT_BOX_FULL,
    MULTIBOOT_PARENT_RESULT_SEQUENCE_WAIT_BOX_FULL_MESSAGE,
    MULTIBOOT_PARENT_RESULT_SEQUENCE_WAIT_ITEM_INFO,
    MULTIBOOT_PARENT_RESULT_SEQUENCE_ASK_ITEM,
    MULTIBOOT_PARENT_RESULT_SEQUENCE_ITEM_ANSWER,
    MULTIBOOT_PARENT_RESULT_SEQUENCE_WAIT_ITEM_OWNED_MESSAGE,
    MULTIBOOT_PARENT_RESULT_SEQUENCE_SEND_ITEM_ANSWER,
    MULTIBOOT_PARENT_RESULT_SEQUENCE_WAIT_ITEM_MESSAGE,
    MULTIBOOT_PARENT_RESULT_SEQUENCE_FINISH,
};

typedef struct {
    HeapID heapId;
    TCB *vblankTask;
    MBParentParam *param;
    MBCommSys *comm;
    BOOL netError;
    BOOL wirelessError;
    BOOL eventsPaused;
    BOOL wirelessStarted;
    u32 state;
    u8 distributionSequence;
    u8 resultSequence;
    u8 cancelSequence;
    u8 waitFrames;
    u8 startMenu;
    u16 waitConnectFrames;
    BOOL childRomSent;
    BOOL distributionDone;
    int answer;
    u16 highScore;
    u16 transferCount;
    u16 receivedCount;
    BOOL boxFull;
    BOOL receivedMore;
    BOOL receivedItem;
    TrainerGameInfoSave *trainerGameInfo;
    u16 *gameName;
    u16 *gameIntro;
    MBCommParentInfo parentInfo;
    void *childRom;
    u32 childRomSize;
    MBUtilMsg *msg;
    CellActorUnit *actorUnit;
    u32 cancelButtonPalette;
    u32 cancelButtonChars;
    u32 cancelButtonCellAnims;
    CellActor *cancelButton;
    MBGameRegistry registry;
} MBParentWork;

static void MBParent_Init(MBParentWork *work);
static void MBParent_Exit(MBParentWork *work);
static BOOL MBParent_Main(MBParentWork *work);
static void MBParent_VBlankTask(TCB *tcb, void *data);
static void MBParent_ScrollBGs(void *data);
static void MBParent_ScrollBGsSlow(void *data);
static void MBParent_InitGraphics(MBParentWork *work);
static void MBParent_FreeGraphics(MBParentWork *work);
static void MBParent_CreateBG(const BGSetup *setup, u8 bg, u8 mode);
static void MBParent_LoadGraphics(MBParentWork *work);
static void MBParent_DrawTopScreen(MBParentWork *work);
static void MBParent_SetupGameInfo(MBParentWork *work);
static void MBParent_FreeGameInfo(MBParentWork *work);
static BOOL MBParent_UpdateDistribution(MBParentWork *work);
static void MBParent_StartMBP(MBParentWork *work);
static void MBParent_UpdateEntry(MBParentWork *work);
static BOOL MBParent_OnWirelessDone(BOOL success);
static void MBParent_SetPalParkResult(MBParentWork *work, u8 result);
static void MBParent_SoftResetCallback(void *work);
static void MBParent_ReceivePokemon(MBParentWork *work);
static void MBParent_StorePokemon(MBParentWork *work);
static void MBParent_Dummy(MBParentWork *work);
static void MBParent_UpdateTransfer(MBParentWork *work);
static void MBParent_UpdateResult(MBParentWork *work);
static BOOL MBParent_CardPulledOut(void);
static BOOL MBParentProc_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL MBParentProc_Exit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL MBParentProc_Main(GameProc *proc, u32 *state, void *param, void *work);

static const BGSystemLCDConfig sLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_2D };

static const BGSystemVRAMConfig sVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_128_D,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,  GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_128K,
};

static const TouchRect sCancelButtonRect[] = {
    { 168, 192, 232, 255 },
    { TOUCH_RECT_END, 0, 0, 0 },
};

GameProcFunctions MULTIBOOT_PARENT_PROC_FUNCTIONS = { MBParentProc_Init, MBParentProc_Main, MBParentProc_Exit };

static u8 sScrollWait;
static u16 sScrollFrames;
// Set by the wireless helper once it has shut down
static BOOL sWirelessDone;
// Whether the title is on the sub engine's BG 4, for the Poké Transfer Lab, rather than BG 2
static BOOL sTitleOnSub;

static void MBParent_Init(MBParentWork *work) {
    work->resultSequence = MULTIBOOT_PARENT_RESULT_SEQUENCE_WAIT_RESULT;
    work->state = MULTIBOOT_PARENT_STATE_WIPE_IN;
    work->startMenu = work->param->startMenu;
    MBParent_InitGraphics(work);
    MBParent_LoadGraphics(work);
    if (work->startMenu == FALSE) {
        work->msg = MBUtilMsg_Create(work->heapId, 5, 5, 0x5c, 0, 0);
    } else {
        work->msg = MBUtilMsg_Create(work->heapId, 1, 1, 0x5c, 0, 1);
    }
    work->comm = MBComm_Create(work->heapId);
    work->childRomSent = FALSE;
    work->childRom = NULL;
    MBParent_DrawTopScreen(work);
    if (work->startMenu == FALSE) {
        work->trainerGameInfo = getTrainerGameInfoAddress(GameData_GetSaveControl(work->param->gameData));
        TrainerGameInfo_SetPaletteParkResult(work->trainerGameInfo, PALETTE_PARK_RESULT_CANCELED);
    } else {
        work->trainerGameInfo = NULL;
        sScrollFrames = 0;
    }
    work->vblankTask = GFL_VBlankTCBAdd(MBParent_VBlankTask, work, 8);
    if (work->startMenu == FALSE) {
        GFL_VBlankSetCallback(MBParent_ScrollBGs, NULL);
    } else {
        GFL_VBlankSetCallback(MBParent_ScrollBGsSlow, NULL);
        GFL_SoundBGMPlay(SEQ_BGM_WIFI_PRESENT, SND_CHANNEL_MASK_ALL);
    }
    work->wirelessStarted = FALSE;
    work->receivedMore = FALSE;
    work->receivedItem = FALSE;
    work->highScore = 0;
    work->transferCount = 0;
    work->receivedCount = 0;
    GCTX_HIDBlockSleep(0x10);
}

static void MBParent_Exit(MBParentWork *work) {
    GCTX_HIDUnblockSleep(0x10);
    GFL_TCBRemove(work->vblankTask);
    GFL_VBlankResetCallback();
    WmIcon_Delete();
    if (work->startMenu == TRUE) {
        GFL_SoundBGMStopImmediate();
    } else {
        EventWork *eventWork = GameData_GetEventWork(work->param->gameData);
        u16 *highScore = EventWork_GetWorkPtr(eventWork, VARS_START);
        u16 *transferCount = EventWork_GetWorkPtr(eventWork, VARS_START + 1);
        *highScore = work->highScore;
        *transferCount = work->transferCount;
    }
    if (work->childRom != NULL) {
        GFL_HeapFree(work->childRom);
    }
    MBComm_Delete(work->comm);
    MBUtilMsg_Delete(work->msg);
    MBParent_FreeGraphics(work);
}

static BOOL MBParent_Main(MBParentWork *work) {
    MBComm_Update(work->comm);
    if (work->netError == TRUE && work->state != MULTIBOOT_PARENT_STATE_WIPE_OUT &&
        work->state != MULTIBOOT_PARENT_STATE_WAIT_WIPE_OUT) {
        work->eventsPaused = GameData_CheckEventsPaused(work->param->gameData);
        if (work->eventsPaused == TRUE) {
            GameData_CancelSave(work->param->gameData);
        }
        work->state = MULTIBOOT_PARENT_STATE_WIPE_OUT;
        MBParent_SetPalParkResult(work, PALETTE_PARK_RESULT_ERROR);
    }
    switch (work->state) {
    case MULTIBOOT_PARENT_STATE_WIPE_IN:
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, work->heapId);
        work->state = MULTIBOOT_PARENT_STATE_WAIT_WIPE_IN;
        break;
    case MULTIBOOT_PARENT_STATE_WAIT_WIPE_IN:
        if (GFL_WipeIsFinished() == TRUE) {
            if (isWirelessEnabled() == TRUE) {
                if (work->startMenu == FALSE) {
                    work->state = MULTIBOOT_PARENT_STATE_SETUP_DOWNLOAD;
                } else {
                    work->state = MULTIBOOT_PARENT_STATE_ASK_START;
                }
            } else {
                MBUtilMsg_SetWindow(work->msg, 5);
                MBUtilMsg_PrintNoWireless(work->msg, TextSpeed_GetCurrentWait());
                MBUtilMsg_ShowWindow(work->msg, 1);
                work->state = MULTIBOOT_PARENT_STATE_NO_WIRELESS;
            }
        }
        break;
    case MULTIBOOT_PARENT_STATE_WIPE_OUT:
        if (work->param->startMenu == FALSE) {
            GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, work->heapId);
        } else {
            GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0x7fff, 6, 1, work->heapId);
            GFL_SoundBGMFadeOut(6);
        }
        work->state = MULTIBOOT_PARENT_STATE_WAIT_WIPE_OUT;
        break;
    case MULTIBOOT_PARENT_STATE_WAIT_WIPE_OUT:
        if (GFL_WipeIsFinished() == TRUE) {
            return TRUE;
        }
        break;
    case MULTIBOOT_PARENT_STATE_ASK_START:
        MBUtilMsg_SetWindow(work->msg, 5);
        MBUtilMsg_Print(work->msg, 0x2b, TextSpeed_GetCurrentWait());
        work->state = MULTIBOOT_PARENT_STATE_WAIT_ASK_MESSAGE;
        break;
    case MULTIBOOT_PARENT_STATE_WAIT_ASK_MESSAGE:
        if (MBUtilMsg_IsPrintDone(work->msg) == TRUE) {
            MBUtilMsg_CreateConfirm(work->msg, 0);
            work->state = MULTIBOOT_PARENT_STATE_ASK_ANSWER;
        }
        break;
    case MULTIBOOT_PARENT_STATE_ASK_ANSWER: {
        int answer = MBUtilMsg_UpdateConfirm(work->msg);
        if (answer == MB_UTIL_MSG_YES) {
            work->state = MULTIBOOT_PARENT_STATE_SETUP_DOWNLOAD;
            MBUtilMsg_ClearWindow(work->msg);
            MBUtilMsg_ForgetConfirm(work->msg);
        } else if (answer == MB_UTIL_MSG_NO) {
            work->state = MULTIBOOT_PARENT_STATE_WIPE_OUT;
        }
        break;
    }
    case MULTIBOOT_PARENT_STATE_SETUP_DOWNLOAD:
        MBParent_SetupGameInfo(work);
        work->state = MULTIBOOT_PARENT_STATE_DOWNLOAD;
        break;
    case MULTIBOOT_PARENT_STATE_DOWNLOAD:
        if (MBParent_UpdateDistribution(work) == TRUE) {
            work->state = MULTIBOOT_PARENT_STATE_END_DOWNLOAD;
        }
        break;
    case MULTIBOOT_PARENT_STATE_END_DOWNLOAD:
        MBParent_FreeGameInfo(work);
        if (work->distributionDone == TRUE) {
            work->state = MULTIBOOT_PARENT_STATE_WAIT_NET_START;
            work->waitConnectFrames = 0;
            MBComm_StartNet(work->comm);
            if (work->startMenu == FALSE) {
                GFL_NetSetIconScreen(FALSE, work->heapId);
            } else {
                GFL_NetSetIconScreen(TRUE, work->heapId);
            }
        } else {
            work->state = MULTIBOOT_PARENT_STATE_WIPE_OUT;
        }
        break;
    case MULTIBOOT_PARENT_STATE_WAIT_NET_START:
        if (MBComm_IsNetReady(work->comm) == TRUE) {
            work->state = MULTIBOOT_PARENT_STATE_WAIT_CHILD;
            MBComm_Connect(work->comm);
        }
        break;
    case MULTIBOOT_PARENT_STATE_WAIT_CHILD:
        work->waitConnectFrames++;
        if (work->waitConnectFrames >= 1800) {
            MBParent_SetPalParkResult(work, PALETTE_PARK_RESULT_ERROR);
            work->state = MULTIBOOT_PARENT_STATE_TIMEOUT;
        } else if (MBComm_IsConnected(work->comm) == TRUE) {
            work->parentInfo.textSpeed = TextSpeed_GetCurrentWait();
            work->parentInfo.language = GFL_MessageDataGetDefaultLangID();
            if (work->startMenu == FALSE) {
                work->parentInfo.highScore = TrainerGameInfo_GetPaletteParkHighScore(work->trainerGameInfo);
            }
            if (MBComm_SendParentInfo(work->comm, &work->parentInfo) == TRUE) {
                if (work->startMenu == FALSE) {
                    work->state = MULTIBOOT_PARENT_STATE_LOAD_CHILD_PROGRAM;
                } else {
                    work->state = MULTIBOOT_PARENT_STATE_RESULT;
                }
            }
        }
        break;
    case MULTIBOOT_PARENT_STATE_LOAD_CHILD_PROGRAM: {
        FSFile file;
        const char *path = GFL_ArcSystemGetResourcePath(142);
        BOOL result;

        FS_InitFile(&file);
        result = FS_OpenFile(&file, path);
        GFL_ASSERT(result);
        FS_SeekFile(&file, 0, FS_SEEK_SET);
        work->childRomSize = FS_GetLength(&file);
        work->childRom = GFL_HeapAllocate(work->heapId, work->childRomSize, TRUE, "mb_parent_sys.c", 665);
        FS_ReadFile(&file, work->childRom, work->childRomSize);
        result = FS_CloseFile(&file);
        GFL_ASSERT(result);
        work->state = MULTIBOOT_PARENT_STATE_CHILD_PROGRAM_LOADED;
        break;
    }
    case MULTIBOOT_PARENT_STATE_CHILD_PROGRAM_LOADED:
        work->state = MULTIBOOT_PARENT_STATE_WAIT_CHILD_REQUEST;
        break;
    case MULTIBOOT_PARENT_STATE_WAIT_CHILD_REQUEST:
        if (MBComm_GetState(work->comm) == MB_COMM_STATE_ERROR_1) {
            MBParent_SetPalParkResult(work, PALETTE_PARK_RESULT_ERROR);
            MBUtilMsg_Print(work->msg, 8, TextSpeed_GetCurrentWait());
            MBComm_StartDisconnect(work->comm);
            work->state = MULTIBOOT_PARENT_STATE_WAIT_END;
        } else if (MBComm_GetState(work->comm) == MB_COMM_STATE_REQUEST_PROGRAM) {
            if (work->childRomSent == FALSE) {
                work->childRomSent = TRUE;
                MBComm_SendProgram(work->comm, work->childRom, work->childRomSize);
            }
            MBUtilMsg_Print(work->msg, 2, TextSpeed_GetCurrentWait());
            work->state = MULTIBOOT_PARENT_STATE_SEND_PROGRAM;
        }
        break;
    case MULTIBOOT_PARENT_STATE_SEND_PROGRAM:
        if (MBComm_GetState(work->comm) == MB_COMM_STATE_SELECT_POKEMON) {
            MBUtilMsg_Print(work->msg, 3, TextSpeed_GetCurrentWait());
            work->state = MULTIBOOT_PARENT_STATE_WAIT_PROGRAM_SENT;
        } else if (MBComm_GetState(work->comm) == MB_COMM_STATE_CANCELED) {
            MBParent_SetPalParkResult(work, PALETTE_PARK_RESULT_CANCELED);
            MBUtilMsg_Print(work->msg, 8, TextSpeed_GetCurrentWait());
            MBComm_StartDisconnect(work->comm);
            work->state = MULTIBOOT_PARENT_STATE_WAIT_END;
        }
        // fallthrough
    case MULTIBOOT_PARENT_STATE_WAIT_PROGRAM_SENT:
        if (MBComm_GetState(work->comm) == MB_COMM_STATE_TRANSFER) {
            MBComm_ClearPokemon(work->comm);
            MBUtilMsg_Print(work->msg, 4, TextSpeed_GetCurrentWait());
            work->state = MULTIBOOT_PARENT_STATE_WAIT_POKEMON;
        }
        break;
    case MULTIBOOT_PARENT_STATE_WAIT_POKEMON:
        if (MBComm_GetState(work->comm) == MB_COMM_STATE_POKEMON_SENT) {
            RecordAddOne(GameData_GetRecords(work->param->gameData), 0x78);
            work->transferCount++;
            work->state = MULTIBOOT_PARENT_STATE_ACK_POKEMON;
        } else if (MBComm_GetState(work->comm) == MB_COMM_STATE_NO_POKEMON) {
            RecordAddOne(GameData_GetRecords(work->param->gameData), 0x78);
            work->transferCount++;
            MBParent_SetPalParkResult(work, PALETTE_PARK_RESULT_NONE_TRANSFERRED);
            work->state = MULTIBOOT_PARENT_STATE_SEND_BOX_SPACE;
        }
        break;
    case MULTIBOOT_PARENT_STATE_ACK_POKEMON:
        if (MBComm_IsPokemonReceived(work->comm) == TRUE &&
            MBComm_SendCommand(work->comm, MB_COMM_CMD_ACK, 0) == TRUE) {
            work->state = MULTIBOOT_PARENT_STATE_WAIT_ACK;
        }
        break;
    case MULTIBOOT_PARENT_STATE_WAIT_ACK:
        if (MBComm_IsAcked(work->comm) == TRUE || work->startMenu == TRUE) {
            if (MBComm_GetState(work->comm) == MB_COMM_STATE_WAIT_SAVE) {
                work->state = MULTIBOOT_PARENT_STATE_STORE_POKEMON;
            } else if (MBComm_GetState(work->comm) == MB_COMM_STATE_ERROR_1) {
                if (work->startMenu == FALSE) {
                    MBParent_SetPalParkResult(work, PALETTE_PARK_RESULT_ERROR);
                    MBUtilMsg_Print(work->msg, 8, TextSpeed_GetCurrentWait());
                    MBComm_StartDisconnect(work->comm);
                    work->state = MULTIBOOT_PARENT_STATE_WAIT_END;
                } else {
                    MBUtilMsg_Print(work->msg, 0x26, TextSpeed_GetCurrentWait());
                    MBUtilMsg_ShowWindow(work->msg, 1);
                    work->state = MULTIBOOT_PARENT_STATE_WAIT_FINISH;
                }
            }
        }
        break;
    case MULTIBOOT_PARENT_STATE_STORE_POKEMON:
        MBParent_ReceivePokemon(work);
        work->state = MULTIBOOT_PARENT_STATE_SAVE;
        work->distributionSequence = MULTIBOOT_PARENT_SAVE_SEQUENCE_SEND_SYNC_1;
        break;
    case MULTIBOOT_PARENT_STATE_SAVE:
        MBParent_UpdateTransfer(work);
        break;
    case MULTIBOOT_PARENT_STATE_SAVED:
        MBParent_Dummy(work);
        if (work->startMenu == FALSE) {
            MBUtilMsg_Print(work->msg, 7, TextSpeed_GetCurrentWait());
            work->state = MULTIBOOT_PARENT_STATE_SEND_BOX_SPACE;
        } else {
            MBUtilMsg_Print(work->msg, 0x27, TextSpeed_GetCurrentWait());
            MBUtilMsg_ShowWindow(work->msg, 1);
            work->state = MULTIBOOT_PARENT_STATE_SEND_END;
        }
        break;
    case MULTIBOOT_PARENT_STATE_SEND_BOX_SPACE:
        if (MBUtilMsg_IsPrintDone(work->msg) == TRUE) {
            u16 space = BoxSaveAccessor_CountEmptySlots(GameData_GetBoxSaveAccessor(work->param->gameData));

            if (MBComm_SendCommand(work->comm, MB_COMM_CMD_BOX_SPACE, space) == TRUE) {
                MBUtilMsg_Print(work->msg, 0xb, TextSpeed_GetCurrentWait());
                work->state = MULTIBOOT_PARENT_STATE_WAIT_CHILD_NEXT;
            }
        }
        break;
    case MULTIBOOT_PARENT_STATE_WAIT_CHILD_NEXT:
        if (MBComm_GetState(work->comm) == MB_COMM_STATE_REQUEST_PROGRAM) {
            MBComm_ResetCommands(work->comm);
            work->state = MULTIBOOT_PARENT_STATE_WAIT_CHILD_REQUEST;
        } else if (MBComm_GetState(work->comm) == MB_COMM_STATE_FINISHED ||
                   MBComm_GetState(work->comm) == MB_COMM_STATE_ERROR_1) {
            if (MBComm_GetState(work->comm) == MB_COMM_STATE_ERROR_1) {
                MBParent_SetPalParkResult(work, PALETTE_PARK_RESULT_ERROR);
            }
            MBUtilMsg_Print(work->msg, 8, TextSpeed_GetCurrentWait());
            work->state = MULTIBOOT_PARENT_STATE_SEND_END;
        }
        break;
    case MULTIBOOT_PARENT_STATE_SEND_END:
        if (MBComm_SendCommand(work->comm, MB_COMM_CMD_END, 0) == TRUE) {
            MBComm_StartDisconnect(work->comm);
            work->state = MULTIBOOT_PARENT_STATE_WAIT_END;
        }
        break;
    case MULTIBOOT_PARENT_STATE_WAIT_END:
        if (MBUtilMsg_IsPrintDone(work->msg) == TRUE && MBComm_IsDisconnected(work->comm) == TRUE) {
            MBComm_EndNet(work->comm);
            work->state = MULTIBOOT_PARENT_STATE_WAIT_NET_END;
        }
        break;
    case MULTIBOOT_PARENT_STATE_WAIT_NET_END:
        if (MBComm_IsNetEnded(work->comm) == TRUE) {
            if (work->startMenu == FALSE) {
                work->state = MULTIBOOT_PARENT_STATE_WIPE_OUT;
            } else {
                work->state = MULTIBOOT_PARENT_STATE_FINISH;
            }
        }
        break;
    case MULTIBOOT_PARENT_STATE_FINISH:
        if (MBUtilMsg_IsPrintDone(work->msg) == TRUE) {
            MBUtilMsg_ClearWindow(work->msg);
            MBUtilMsg_SetWindow(work->msg, 1);
            MBUtilMsg_Print(work->msg, 0x23, TextSpeed_GetCurrentWait());
            MBUtilMsg_ShowWindow(work->msg, 1);
            work->state = MULTIBOOT_PARENT_STATE_WAIT_FINISH;
        }
        break;
    case MULTIBOOT_PARENT_STATE_WAIT_FINISH:
        if (MBComm_IsNetEnded(work->comm) == TRUE && MBUtilMsg_IsPrintDone(work->msg) == TRUE) {
            work->state = MULTIBOOT_PARENT_STATE_WIPE_OUT;
        }
        break;
    case MULTIBOOT_PARENT_STATE_TIMEOUT:
        MBUtilMsg_Print(work->msg, 0xa, TextSpeed_GetCurrentWait());
        MBUtilMsg_ShowWindow(work->msg, 1);
        work->state = MULTIBOOT_PARENT_STATE_WAIT_TIMEOUT;
        MBComm_EndNet(work->comm);
        break;
    case MULTIBOOT_PARENT_STATE_WAIT_TIMEOUT:
        if (MBUtilMsg_IsPrintDone(work->msg) == TRUE) {
            work->state = MULTIBOOT_PARENT_STATE_WAIT_NET_END;
        }
        // fallthrough: the original has no break here
    case MULTIBOOT_PARENT_STATE_RESULT:
        MBParent_UpdateResult(work);
        break;
    case MULTIBOOT_PARENT_STATE_NO_WIRELESS:
        if (MBUtilMsg_IsPrintDone(work->msg) == TRUE) {
            work->state = MULTIBOOT_PARENT_STATE_WIPE_OUT;
        }
        break;
    }
    MBUtilMsg_Update(work->msg);
    CellActorSystem_Draw();
    return FALSE;
}

static void MBParent_VBlankTask(TCB *tcb, void *data) {
    CellActorSystem_VBlank();
}

static void MBParent_ScrollBGs(void *data) {
    if (sScrollWait > 1) {
        sScrollWait = 0;
        GFL_BGSystemMoveBG(3, BG_MOVE_LEFT, 1);
        GFL_BGSystemMoveBG(3, BG_MOVE_UP, 1);
        GFL_BGSystemMoveBG(7, BG_MOVE_LEFT, 1);
        GFL_BGSystemMoveBG(7, BG_MOVE_UP, 1);
    } else {
        sScrollWait++;
    }
}

static void MBParent_ScrollBGsSlow(void *data) {
    sScrollFrames++;
    if (sScrollFrames >= 5) {
        sScrollFrames = 0;
        GFL_BGSystemMoveBG(3, BG_MOVE_UP, 1);
        GFL_BGSystemMoveBG(7, BG_MOVE_UP, 1);
    }
}

static void MBParent_InitGraphics(MBParentWork *work) {
    // BG 7's setup comes first, which gives the ROM's layout of them
    static const BGSetup sBG7Setup = { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, 0xe, 6, 0x8000, 1, 3, 0, 0 };
    static const BGSetup sBG0Setup = { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, 0xb, 0, 0x5800, 0, 0, 0, 0 };
    static const BGSetup sBG1Setup = { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, 0xc, 6, 0x8000, 0, 1, 0, 0 };
    static const BGSetup sBG2Setup = { 0, 0, 0x1000, 0, BGRES_512x256, GX_BG_COLORMODE_16, 0xd, 2, 0x8000, 1, 2, 1, 0 };
    static const BGSetup sBG3Setup = { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, 0xf, 4, 0x8000, 1, 3, 0, 0 };
    static const BGSetup sBG4Setup = { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, 0xf, 0, 0x6000, 1, 0, 0, 0 };
    static const BGSetup sBG5Setup = { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, 0xc, 4, 0x8000, 1, 1, 0, 0 };
    static const BGSetup sBG6Setup = { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, 0xd, 2, 0x8000, 1, 2, 0, 0 };
    CellActorSystemSetup cellActorSetup;

    GFL_BGSystemDisableAllA();
    GFL_BGSystemDisableAllB();
    GX_SetVisiblePlane(0);
    GXS_SetVisiblePlane(0);
    Wipe_SetScreenCovered(0, 0);
    Wipe_SetScreenCovered(1, 0);
    Wipe_HideWindows(0);
    Wipe_HideWindows(1);
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetDispSelect(GX_DISP_SELECT_MAIN_SUB);
    GFL_BGSystemSetVRAMBanks(&sVRAMConfig);
    GFL_BGSystemCreate(work->heapId);
    BmpWindow_InitAllocator(work->heapId);
    GFL_BGSystemSetLCDConfig(&sLCDConfig);
    MBParent_CreateBG(&sBG0Setup, 0, BGMODE_TEXT);
    MBParent_CreateBG(&sBG1Setup, 1, BGMODE_TEXT);
    MBParent_CreateBG(&sBG2Setup, 2, BGMODE_TEXT);
    MBParent_CreateBG(&sBG3Setup, 3, BGMODE_TEXT);
    MBParent_CreateBG(&sBG4Setup, 4, BGMODE_TEXT);
    MBParent_CreateBG(&sBG5Setup, 5, BGMODE_TEXT);
    MBParent_CreateBG(&sBG6Setup, 6, BGMODE_TEXT);
    MBParent_CreateBG(&sBG7Setup, 7, BGMODE_TEXT);
    if (work->startMenu == FALSE) {
        GFL_BGSystemSetBGEnabled(6, TRUE);
    } else {
        GFL_BGSystemSetBGEnabled(6, FALSE);
    }
    cellActorSetup = gCellActorSystemSetupSplitScreens;
    cellActorSetup.charCount = 64;
    CellActorSystem_Create(&cellActorSetup, &sVRAMConfig, work->heapId);
    work->actorUnit = CellActorUnit_Create(8, 0, work->heapId);
    CellActorUnit_UseSystemRenderer(work->actorUnit);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void MBParent_FreeGraphics(MBParentWork *work) {
    CellActor_Delete(work->cancelButton);
    CellActorUnit_Delete(work->actorUnit);
    CellActorSystem_Delete();
    GFL_BGSystemReleaseBG(0);
    GFL_BGSystemReleaseBG(1);
    GFL_BGSystemReleaseBG(2);
    GFL_BGSystemReleaseBG(3);
    GFL_BGSystemReleaseBG(7);
    GFL_BGSystemReleaseBG(6);
    GFL_BGSystemReleaseBG(5);
    GFL_BGSystemReleaseBG(4);
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
}

static void MBParent_CreateBG(const BGSetup *setup, u8 bg, u8 mode) {
    GFL_BGSystemCreateBG(bg, setup, mode);
    GFL_BGSystemSetBGEnabled(bg, TRUE);
    GFL_BGSystemClearBG(bg);
    GFL_BGSystemLoadScript(bg);
}

static void MBParent_LoadGraphics(MBParentWork *work) {
    ArcTool *arc;

    if (work->startMenu == FALSE) {
        arc = GFL_ArcSystemCreateFileHandle(ARCID_DATA_CONVERT, work->heapId);
        GFL_G2DIOLoadArcNCLRDefault(arc, 1, 4, 0, 0, work->heapId);
        GFL_BGSystemLoadArcNCGRStatic(arc, 5, 7, 0, 0, FALSE, work->heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(arc, 9, 7, 0, 0, FALSE, work->heapId);
        GFL_G2DIOLoadArcNCLRDefault(arc, 0, 0, 0, 0, work->heapId);
        GFL_BGSystemLoadArcNCGRStatic(arc, 4, 3, 0, 0, FALSE, work->heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(arc, 8, 3, 0, 0, FALSE, work->heapId);
        GFL_G2DIOLoadArcNCLR(arc, 2, 0, 0x120, 0x120, 0x80, work->heapId);
        GFL_BGSystemLoadArcNCGRStatic(arc, 6, 2, 0, 0, FALSE, work->heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(arc, 10, 2, 0, 0, FALSE, work->heapId);
        GFL_G2DIOLoadArcNCLR(arc, 3, 0, 0x1a0, 0x1a0, 0x20, work->heapId);
        GFL_BGSystemLoadArcNCGRStatic(arc, 7, 0, 0, 0, FALSE, work->heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(arc, 11, 0, 0, 0, FALSE, work->heapId);
        GFL_BGSystemLoadScript(2);
        GFL_ArcToolFree(arc);
    } else {
        arc = GFL_ArcSystemCreateFileHandle(ARCID_MYSTERY, work->heapId);
        GFL_G2DIOLoadArcNCLRDefault(arc, 6, 4, 0, 0, work->heapId);
        GFL_BGSystemLoadArcNCGRStatic(arc, 15, 7, 0, 0, FALSE, work->heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(arc, 31, 7, 0, 0, FALSE, work->heapId);
        GFL_G2DIOLoadArcNCLRDefault(arc, 6, 0, 0, 0, work->heapId);
        GFL_BGSystemLoadArcNCGRStatic(arc, 15, 3, 0, 0, FALSE, work->heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(arc, 31, 3, 0, 0, FALSE, work->heapId);
        GFL_ArcToolFree(arc);
        arc = GFL_ArcSystemCreateFileHandle(ARCID_DATA_CONVERT, work->heapId);
        GFL_G2DIOLoadArcNCLR(arc, 2, 4, 0x120, 0x120, 0x80, work->heapId);
        GFL_BGSystemLoadArcNCGRStatic(arc, 6, 5, 0, 0, FALSE, work->heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(arc, 10, 5, 0, 0, FALSE, work->heapId);
        GFL_G2DIOLoadArcNCLR(arc, 3, 4, 0x1a0, 0x1a0, 0x20, work->heapId);
        GFL_BGSystemLoadArcNCGRStatic(arc, 7, 4, 0, 0, FALSE, work->heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(arc, 11, 4, 0, 0, FALSE, work->heapId);
        GFL_BGSystemLoadScript(5);
        GFL_BGSystemSetBGEnabled(5, FALSE);
        GFL_BGSystemSetBGEnabled(4, FALSE);
        GFL_ArcToolFree(arc);
    }
    {
        CellActorSetup setup;

        arc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), work->heapId);
        GFL_G2DIOLoadArcNCLRDefault(arc, AppMenuCommon_GetBarBgPaletteFile(), 4, 0x100, 0x20, work->heapId);
        GFL_BGSystemLoadArcNCGRStatic(arc, AppMenuCommon_GetBarBgCharFile(), 6, 0, 0, FALSE, work->heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(arc, AppMenuCommon_GetBarScreenFile(), 6, 0, 0, FALSE, work->heapId);
        GFL_BGSystemSetScriptPaletteNumber(6, 0, 21, 32, 3, 8);
        GFL_BGSystemLoadScript(6);
        work->cancelButtonPalette = CellActorSystem_LoadPlttRange(arc, AppMenuCommon_GetTouchBarPaletteFile(),
                                                                  CELL_ACTOR_VRAM_SUB, 0, 0, 3, work->heapId);
        work->cancelButtonChars = CellActorSystem_LoadChars(arc, AppMenuCommon_GetTouchBarCharFile(), FALSE,
                                                            CELL_ACTOR_VRAM_SUB, work->heapId);
        work->cancelButtonCellAnims = CellActorSystem_LoadCellAnims(arc, AppMenuCommon_GetTouchBarCellFile(2),
                                                                    AppMenuCommon_GetTouchBarAnimFile(2), work->heapId);
        GFL_ArcToolFree(arc);
        setup.x = 232;
        setup.y = 168;
        setup.sequence = 1;
        setup.bgPriority = 0;
        setup.priority = 0;
        work->cancelButton =
            CellActor_Create(work->actorUnit, work->cancelButtonChars, work->cancelButtonPalette,
                             work->cancelButtonCellAnims, &setup, CELL_ACTOR_SURFACE_SUB, work->heapId);
    }
    if (work->startMenu == FALSE) {
        CellActor_SetVisible(work->cancelButton, TRUE);
    } else {
        CellActor_SetVisible(work->cancelButton, FALSE);
    }
}

static void MBParent_DrawTopScreen(MBParentWork *work) {
    u8 bg;
    ArcTool *arc;
    BmpWindow *window;
    MessageData *messageData;
    StringBuf *stringBuffer;

    if (work->startMenu == FALSE) {
        sTitleOnSub = TRUE;
        bg = 4;
    } else {
        sTitleOnSub = FALSE;
        bg = 2;
    }
    GFL_BGSystemSetBGEnabled(bg, FALSE);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_ERROR_WINDOW_GRA, work->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 0, 4, 0xe0, 0x20, work->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 0, 0, 0xe0, 0x20, work->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 1, bg, 0, 0, FALSE, work->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 2, bg, 0, 0, FALSE, work->heapId);
    GFL_BGSystemSetScriptPaletteNumber(bg, 0, 0, 32, 24, 7);
    GFL_BGSystemLoadScript(bg);
    GFL_ArcToolFree(arc);
    window = BmpWindow_CreateDynamic(bg, 1, 4, 30, 8, 7, TRUE);
    messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_NET_ERROR, work->heapId);
    stringBuffer = GFL_MessageDataLoadStringBufferNew(messageData, NetError_Text_CommunicationErrorPleaseTurn);
    GFL_BitmapFill(BmpWindow_GetBitmap(window), 7);
    GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(window), 0, 0, stringBuffer, MBUtilMsg_GetFont(work->msg),
                                   0x1167);
    BmpWindow_FlushChar(window);
    BmpWindow_FlushMap(window);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(window));
    GFL_StringBufFree(stringBuffer);
    GFL_MessageDataFree(messageData);
    BmpWindow_Free(window);
    ((u16 *)HW_BG_PLTT)[0] = GX_RGB(10, 23, 31);
    ((u16 *)HW_DB_BG_PLTT)[0] = GX_RGB(10, 23, 31);
}

static void MBParent_SetupGameInfo(MBParentWork *work) {
    PlayerInfo *playerInfo = GetGameDataPlayerInfo(work->param->gameData);
    StringBuf *src;
    StringBuf *name;
    StringBuf *intro;
    u16 nameLength;
    u16 introLength;
    int i;

    work->distributionSequence = MULTIBOOT_PARENT_DISTANCE_SEQUENCE_START_WIRELESS;
    work->cancelSequence = MULTIBOOT_PARENT_CANCEL_SEQUENCE_NONE;
    work->gameName = GFL_HeapAllocate(work->heapId, 0x60, TRUE, "mb_parent_sys.c", 1368);
    work->gameIntro = GFL_HeapAllocate(work->heapId, 0xc0, TRUE, "mb_parent_sys.c", 1369);
    MBUtilMsg_SetWindow(work->msg, 1);
    MBUtilMsg_CreateWordSet(work->msg);
    MBUtilMsg_SetNumberZeroPadded(work->msg, 0, getTrainerID(playerInfo), 5);
    if (work->startMenu == FALSE) {
        src = GFL_MessageDataLoadStringBufferNew(MBUtilMsg_GetMsgData(work->msg), 0xc);
    } else {
        src = GFL_MessageDataLoadStringBufferNew(MBUtilMsg_GetMsgData(work->msg), 0xf);
    }
    name = GFL_StringBufCreate(0x100, work->heapId);
    GFL_WordSetFormatStringBuffer(MBUtilMsg_GetWordSet(work->msg), name, src);
    GFL_StringBufFree(src);
#ifdef BLACK2
    if (work->startMenu == FALSE) {
        intro = GFL_MessageDataLoadStringBufferNew(MBUtilMsg_GetMsgData(work->msg), 0xd);
    } else {
        intro = GFL_MessageDataLoadStringBufferNew(MBUtilMsg_GetMsgData(work->msg), 0x10);
    }
#else
    if (work->startMenu == FALSE) {
        intro = GFL_MessageDataLoadStringBufferNew(MBUtilMsg_GetMsgData(work->msg), 0xe);
    } else {
        intro = GFL_MessageDataLoadStringBufferNew(MBUtilMsg_GetMsgData(work->msg), 0x11);
    }
#endif
    nameLength = GFL_StringBufGetCharCount(name);
    introLength = GFL_StringBufGetCharCount(intro);
    MI_CpuCopy16(GFL_StringBufGetStringPtr(name), work->gameName, nameLength * 2);
    MI_CpuCopy16(GFL_StringBufGetStringPtr(intro), work->gameIntro, introLength * 2);
    GFL_StringBufFree(name);
    GFL_StringBufFree(intro);
    // The child's font has the characters of the game's charset at other codes
    work->gameName[nameLength] = 0;
    work->gameIntro[introLength] = 0;
    for (i = 0; i < 0x60; i++) {
        if (work->gameIntro[i] == 0xfffe) {
            work->gameIntro[i] = 0xa;
        } else if (work->gameIntro[i] >= 0xff10 && work->gameIntro[i] <= 0xff19) {
            work->gameIntro[i] -= 0xfee0;
        }
    }
    for (i = 0; i < 0x30; i++) {
        if (work->gameName[i] == 0xff29) {
            work->gameName[i] = 0x49;
        } else if (work->gameName[i] == 0xff24) {
            work->gameName[i] = 0x44;
        } else if (work->gameName[i] >= 0xff10 && work->gameName[i] <= 0xff19) {
            work->gameName[i] -= 0xfee0;
        }
    }
    work->distributionDone = FALSE;
    GFL_OvlLoad(OVERLAY_ID(30));
    if (work->startMenu == FALSE) {
        GFL_BGSystemSetBGEnabled(2, TRUE);
        GFL_BGSystemSetBGEnabled(0, TRUE);
    } else {
        GFL_BGSystemSetBGEnabled(5, TRUE);
        GFL_BGSystemSetBGEnabled(4, TRUE);
    }
    CARD_SetPulledOutCallback(MBParent_CardPulledOut);
}

static void MBParent_FreeGameInfo(MBParentWork *work) {
    GFL_OvlUnload(OVERLAY_ID(30));
    CARD_SetPulledOutCallback(NULL);
    GFL_HeapFree(work->gameName);
    GFL_HeapFree(work->gameIntro);
    if (work->startMenu == FALSE) {
        GFL_BGSystemSetBGEnabled(2, FALSE);
        GFL_BGSystemSetBGEnabled(0, FALSE);
    } else {
        GFL_BGSystemSetBGEnabled(5, FALSE);
        GFL_BGSystemSetBGEnabled(4, FALSE);
    }
}

static BOOL MBParent_UpdateDistribution(MBParentWork *work) {
    if (WH_GetSystemState() == WH_SYSSTATE_ERROR || WH_GetSystemState() == WH_SYSSTATE_FATAL) {
        work->distributionDone = FALSE;
        work->wirelessError = TRUE;
        if (WH_Finalize() == TRUE) {
            MultibootParent_FreeBuffers();
            WH_Release();
            return TRUE;
        }
        return FALSE;
    }
    switch (work->distributionSequence) {
    case MULTIBOOT_PARENT_DISTANCE_SEQUENCE_START_WIRELESS:
        sWirelessDone = FALSE;
        work->wirelessStarted = TRUE;
        WH_Initialize(work->heapId, MBParent_OnWirelessDone, 0);
        WmIcon_Create(240, 0, 0, work->heapId);
        if (work->startMenu == FALSE) {
            WmIcon_SetScreen(FALSE, work->heapId);
        } else {
            WmIcon_SetScreen(TRUE, work->heapId);
        }
        work->distributionSequence = MULTIBOOT_PARENT_DISTANCE_SEQUENCE_MEASURE_CHANNEL;
        GCTX_HIDSetSoftResetCallback(MBParent_SoftResetCallback, work);
        break;
    case MULTIBOOT_PARENT_DISTANCE_SEQUENCE_MEASURE_CHANNEL:
        if (WH_GetSystemState() == WH_SYSSTATE_IDLE && WH_StartMeasureChannel() == TRUE) {
            work->distributionSequence = MULTIBOOT_PARENT_DISTANCE_SEQUENCE_START_MULTIBOOT_PARENT;
        }
        break;
    case MULTIBOOT_PARENT_DISTANCE_SEQUENCE_START_MULTIBOOT_PARENT:
        if (WH_GetSystemState() == WH_SYSSTATE_MEASURECHANNEL) {
            PlayerInfo *playerInfo = GetGameDataPlayerInfo(work->param->gameData);

            MBParent_StartMBP(work);
            MBUtilMsg_ClearWindow(work->msg);
            if (work->startMenu == FALSE) {
                MBUtilMsg_SetWindow(work->msg, 2);
            } else {
                MBUtilMsg_SetWindow(work->msg, 3);
            }
            MBUtilMsg_CreateWordSet(work->msg);
            MBUtilMsg_SetNumberZeroPadded(work->msg, 0, getTrainerID(playerInfo), 5);
            if (work->startMenu == FALSE) {
                MBUtilMsg_Print(work->msg, 0, TextSpeed_GetCurrentWait());
            } else {
                MBUtilMsg_Print(work->msg, 0x14, TextSpeed_GetCurrentWait());
            }
            MBUtilMsg_FreeWordSet(work->msg);
            work->distributionSequence = MULTIBOOT_PARENT_DISTANCE_SEQUENCE_ENTRY;
        }
        break;
    case MULTIBOOT_PARENT_DISTANCE_SEQUENCE_ENTRY:
        MBParent_UpdateEntry(work);
        break;
    case MULTIBOOT_PARENT_DISTANCE_SEQUENCE_COMPLETE:
        MBUtilMsg_ClearWindow(work->msg);
        MBUtilMsg_SetWindow(work->msg, 1);
        if (work->startMenu == FALSE) {
            MBUtilMsg_PrintAtOnce(work->msg, 1);
        } else {
            MBUtilMsg_PrintAtOnce(work->msg, 0x15);
        }
        MBUtilMsg_SetShowWaitIcon(work->msg, 1);
        CellActor_SetSequence(work->cancelButton, 15);
        work->distributionSequence = MULTIBOOT_PARENT_DISTANCE_SEQUENCE_DONE;
        break;
    case MULTIBOOT_PARENT_DISTANCE_SEQUENCE_DONE:
        work->distributionDone = TRUE;
        work->distributionSequence = MULTIBOOT_PARENT_DISTANCE_SEQUENCE_END_WIRELESS;
        break;
    case MULTIBOOT_PARENT_DISTANCE_SEQUENCE_STOPPED:
        work->distributionSequence = MULTIBOOT_PARENT_DISTANCE_SEQUENCE_END_WIRELESS;
        break;
    case MULTIBOOT_PARENT_DISTANCE_SEQUENCE_END_WIRELESS:
        sWirelessDone = FALSE;
        WH_End(MBParent_OnWirelessDone);
        work->wirelessStarted = FALSE;
        work->distributionSequence = MULTIBOOT_PARENT_DISTANCE_SEQUENCE_WAIT_WIRELESS_END;
        break;
    case MULTIBOOT_PARENT_DISTANCE_SEQUENCE_WAIT_WIRELESS_END:
        if (sWirelessDone == TRUE) {
            GCTX_HIDSetSoftResetCallback(NULL, NULL);
            WH_Release();
            return TRUE;
        }
        break;
    }
    WmIcon_SetStrength(WM_LINK_LEVEL_3 - WM_GetLinkLevel());
    WmIcon_Update();
    return FALSE;
}

static void MBParent_StartMBP(MBParentWork *work) {
    const char *romPaths[2] = { "/dl_rom/child_r_eng.srl", "/dl_rom/child2_r_eng.srl" };
    // White 2's icon, then Black 2's
    const char *iconCharPaths[2] = { "/dl_rom/icon_w.char", "/dl_rom/icon_b.char" };
    const char *iconPalettePaths[2] = { "/dl_rom/icon_w.plt", "/dl_rom/icon_b.plt" };
    MBGameRegistry registry = {
        NULL, NULL, NULL, NULL, NULL, MULTIBOOT_PARENT_GGID, 2,
    };
    u16 channel = WH_GetMeasureChannel();

    MI_CpuCopy8(&registry, &work->registry, sizeof(MBGameRegistry));
    if (work->startMenu == FALSE) {
        work->registry.romFilePathp = romPaths[0];
    } else {
        work->registry.romFilePathp = romPaths[1];
    }
    work->registry.iconCharPathp = iconCharPaths[GAME_VERSION == VERSION_BLACK2];
    work->registry.iconPalettePathp = iconPalettePaths[GAME_VERSION == VERSION_BLACK2];
    work->registry.gameNamep = work->gameName;
    work->registry.gameIntroductionp = work->gameIntro;
    MultibootParent_Init(HEAPID_MULTIBOOT_PARENT, MULTIBOOT_PARENT_GGID, MB_TGID_AUTO);
    MultibootParent_Start(&work->registry, channel);
}

static void MBParent_UpdateEntry(MBParentWork *work) {
    // The state is read once for nothing, as in the original
    MultibootParent_GetState();
    switch (MultibootParent_GetState()) {
    case MULTIBOOT_PARENT_STATE_ENTRY:
        if (work->cancelSequence == MULTIBOOT_PARENT_CANCEL_SEQUENCE_NONE) {
            int hit = GFL_HIDGetTouchPressedRect(sCancelButtonRect);

            if (GCTX_HIDGetPressedKeys() == PAD_BUTTON_B || (hit == 0 && work->startMenu == FALSE)) {
                work->cancelSequence = MULTIBOOT_PARENT_CANCEL_SEQUENCE_PRINT;
                CellActor_SetSequence(work->cancelButton, 9);
                CellActor_SetAutoAnim(work->cancelButton, TRUE);
                GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            } else if (MultibootParent_IsBootableAll()) {
                MultibootParent_StartRebootAll();
            }
        }
        break;
    case MULTIBOOT_PARENT_STATE_COMPLETE:
        work->distributionSequence = MULTIBOOT_PARENT_DISTANCE_SEQUENCE_COMPLETE;
        break;
    case MULTIBOOT_PARENT_STATE_ERROR:
        MultibootParent_Cancel();
        break;
    case MULTIBOOT_PARENT_STATE_STOP:
        work->distributionSequence = MULTIBOOT_PARENT_DISTANCE_SEQUENCE_STOPPED;
        break;
    }
    switch (work->cancelSequence) {
    case MULTIBOOT_PARENT_CANCEL_SEQUENCE_PRINT:
        MBUtilMsg_ClearWindow(work->msg);
        CellActor_SetSequence(work->cancelButton, 15);
        if (work->startMenu == FALSE) {
            MBUtilMsg_SetWindow(work->msg, 7);
            MBUtilMsg_Print(work->msg, 9, TextSpeed_GetCurrentWait());
        } else {
            MBUtilMsg_SetWindow(work->msg, 5);
            MBUtilMsg_Print(work->msg, 0x2a, TextSpeed_GetCurrentWait());
        }
        work->cancelSequence = MULTIBOOT_PARENT_CANCEL_SEQUENCE_ASK;
        break;
    case MULTIBOOT_PARENT_CANCEL_SEQUENCE_ASK:
        if (MBUtilMsg_IsPrintDone(work->msg) == TRUE) {
            if (work->startMenu == FALSE) {
                MBUtilMsg_CreateYesNoMenu(work->msg, 0);
            } else {
                MBUtilMsg_CreateConfirm(work->msg, 0);
            }
            work->cancelSequence = MULTIBOOT_PARENT_CANCEL_SEQUENCE_ANSWER;
        }
        break;
    case MULTIBOOT_PARENT_CANCEL_SEQUENCE_ANSWER: {
        int answer;

        if (work->startMenu == FALSE) {
            answer = MBUtilMsg_GetMenuResult(work->msg);
        } else {
            answer = MBUtilMsg_UpdateConfirm(work->msg);
        }
        if (answer == MB_UTIL_MSG_YES) {
            GFL_ASSERT_MESSAGE(MultibootParent_GetState() == MULTIBOOT_PARENT_STATE_ENTRY,
                               "state is not[MBP_STATE_ENTRY][%d]!!!\n", MultibootParent_GetState());
            MBParent_SetPalParkResult(work, PALETTE_PARK_RESULT_CANCELED);
            MultibootParent_Cancel();
            work->cancelSequence = MULTIBOOT_PARENT_CANCEL_SEQUENCE_CANCELLED;
        } else if (answer == MB_UTIL_MSG_NO) {
            PlayerInfo *playerInfo = GetGameDataPlayerInfo(work->param->gameData);

            if (work->startMenu == FALSE) {
                MBUtilMsg_FreeMenu(work->msg);
            } else {
                MBUtilMsg_ForgetConfirm(work->msg);
            }
            MBUtilMsg_ClearWindow(work->msg);
            if (work->startMenu == FALSE) {
                MBUtilMsg_SetWindow(work->msg, 2);
            } else {
                MBUtilMsg_SetWindow(work->msg, 3);
            }
            MBUtilMsg_CreateWordSet(work->msg);
            MBUtilMsg_SetNumberZeroPadded(work->msg, 0, getTrainerID(playerInfo), 5);
            CellActor_SetSequence(work->cancelButton, 1);
            if (work->startMenu == FALSE) {
                MBUtilMsg_Print(work->msg, 0, TextSpeed_GetCurrentWait());
            } else {
                MBUtilMsg_Print(work->msg, 0x14, TextSpeed_GetCurrentWait());
            }
            MBUtilMsg_FreeWordSet(work->msg);
            work->cancelSequence = MULTIBOOT_PARENT_CANCEL_SEQUENCE_NONE;
        }
        break;
    }
    }
}

static BOOL MBParent_OnWirelessDone(BOOL success) {
    sWirelessDone = TRUE;
    return TRUE;
}

static void MBParent_SetPalParkResult(MBParentWork *work, u8 result) {
    if (work->startMenu == FALSE) {
        u8 current = TrainerGameInfo_GetPaletteParkResult(work->trainerGameInfo);
        BOOL set = FALSE;

        switch (result) {
        case PALETTE_PARK_RESULT_TRANSFERRED:
            if (current != PALETTE_PARK_RESULT_HIGH_SCORE && current != PALETTE_PARK_RESULT_ERROR &&
                current != PALETTE_PARK_RESULT_ERROR_AFTER_TRANSFER) {
                set = TRUE;
            }
            break;
        case PALETTE_PARK_RESULT_HIGH_SCORE:
            if (current != PALETTE_PARK_RESULT_ERROR && current != PALETTE_PARK_RESULT_ERROR_AFTER_TRANSFER) {
                set = TRUE;
            }
            break;
        case PALETTE_PARK_RESULT_NONE_TRANSFERRED:
            if (current != PALETTE_PARK_RESULT_TRANSFERRED && current != PALETTE_PARK_RESULT_HIGH_SCORE &&
                current != PALETTE_PARK_RESULT_ERROR && current != PALETTE_PARK_RESULT_ERROR_AFTER_TRANSFER) {
                set = TRUE;
            }
            break;
        case PALETTE_PARK_RESULT_ERROR:
            set = TRUE;
            if (work->receivedCount != 0) {
                result = PALETTE_PARK_RESULT_ERROR_AFTER_TRANSFER;
            }
            break;
        case PALETTE_PARK_RESULT_CANCELED:
            if (current != PALETTE_PARK_RESULT_NONE_TRANSFERRED && current != PALETTE_PARK_RESULT_TRANSFERRED &&
                current != PALETTE_PARK_RESULT_HIGH_SCORE && current != PALETTE_PARK_RESULT_ERROR &&
                current != PALETTE_PARK_RESULT_ERROR_AFTER_TRANSFER) {
                set = TRUE;
            }
            break;
        }
        if (set == TRUE) {
            TrainerGameInfo_SetPaletteParkResult(work->trainerGameInfo, result);
        }
    }
}

static void MBParent_SoftResetCallback(void *data) {
    MBParentWork *work = data;

    if (MultibootParent_IsStarted() == TRUE) {
        MultibootParent_Cancel();
    }
    while (MultibootParent_GetState() != MULTIBOOT_PARENT_STATE_STOP &&
           MultibootParent_GetState() != MULTIBOOT_PARENT_STATE_COMPLETE) {
        OS_WaitIrq(TRUE, OS_IE_V_BLANK);
    }
    if (work->wirelessStarted == TRUE) {
        sWirelessDone = FALSE;
        while (WH_End(MBParent_OnWirelessDone)) {
            OS_WaitIrq(TRUE, OS_IE_V_BLANK);
        }
        while (sWirelessDone == FALSE) {
            OS_WaitIrq(TRUE, OS_IE_V_BLANK);
        }
    }
}

static void MBParent_ReceivePokemon(MBParentWork *work) {
    u8 count = MBComm_GetPokemonCount(work->comm);

    MBUtilMsg_PrintAtOnce(work->msg, 6);
    MBUtilMsg_SetShowWaitIcon(work->msg, 1);
    MBParent_StorePokemon(work);
    if (work->startMenu == FALSE) {
        u16 highScore = TrainerGameInfo_GetPaletteParkHighScore(work->trainerGameInfo);
        u16 score = MBComm_GetScore(work->comm);

        if (highScore < score) {
            TrainerGameInfo_SetPaletteParkHighScore(work->trainerGameInfo, score);
            MBParent_SetPalParkResult(work, PALETTE_PARK_RESULT_HIGH_SCORE);
        } else if (count == 0) {
            MBParent_SetPalParkResult(work, PALETTE_PARK_RESULT_NONE_TRANSFERRED);
        } else {
            MBParent_SetPalParkResult(work, PALETTE_PARK_RESULT_TRANSFERRED);
        }
        if (work->highScore < score) {
            work->highScore = score;
        }
        work->receivedCount += count;
    }
}

static void MBParent_StorePokemon(MBParentWork *work) {
    BoxSaveAccessor *boxes = GameData_GetBoxSaveAccessor(work->param->gameData);
    PokemonDexSave *pokedex = GameData_GetPokedex(work->param->gameData);
    u8 count = MBComm_GetPokemonCount(work->comm);
    u8 i;

    if (work->startMenu == FALSE) {
        GameRecords *records = GameData_GetRecords(work->param->gameData);

        RecordAdd(records, 7, count);
        RecordAdd(records, 0x54, count);
        JoinAvenue_RecordActivity(0x1f);
    }
    for (i = 0; i < count; i++) {
        BoxPkm *pkm = MBComm_GetPokemon(work->comm, i);
        BOOL result;
        PartyPkm *partyPkm;

        setMetCurrentDateTime(pkm);
        result = BoxSaveAccessor_InsertPkm(boxes, pkm);
        partyPkm = boxPkmRegenToPartyPkm(pkm, work->heapId);
        addPkmToDex(pokedex, partyPkm);
        GFL_HeapFree(partyPkm);
        GFL_ASSERT_MESSAGE(result == TRUE, "Multiboot parent Box is full!!\n");
    }
}

static void MBParent_Dummy(MBParentWork *work) {
}

static void MBParent_UpdateTransfer(MBParentWork *work) {
    switch (work->distributionSequence) {
    case MULTIBOOT_PARENT_SAVE_SEQUENCE_SEND_SYNC_1:
        if (MBUtilMsg_IsQueueDone(work->msg) == TRUE && MBUtilMsg_IsPrintDone(work->msg) == TRUE &&
            MBComm_IsSaveReady(work->comm) == TRUE &&
            MBComm_SendCommand(work->comm, MB_COMM_CMD_SAVE_SYNC_1, GFL_RandomLC(20) + 10) == TRUE) {
            work->distributionSequence = MULTIBOOT_PARENT_SAVE_SEQUENCE_WAIT_SYNC_1;
        }
        break;
    case MULTIBOOT_PARENT_SAVE_SEQUENCE_WAIT_SYNC_1:
        if (MBComm_IsSaveSync1(work->comm) == TRUE) {
            work->distributionSequence = MULTIBOOT_PARENT_SAVE_SEQUENCE_START;
        }
        break;
    case MULTIBOOT_PARENT_SAVE_SEQUENCE_START:
        GameData_StartSave(work->param->gameData);
        work->distributionSequence = MULTIBOOT_PARENT_SAVE_SEQUENCE_WAIT_LAST;
        break;
    case MULTIBOOT_PARENT_SAVE_SEQUENCE_WAIT_LAST:
        if (GameData_UpdateSave(work->param->gameData) == SAVE_RESULT_LAST) {
            work->distributionSequence = MULTIBOOT_PARENT_SAVE_SEQUENCE_WAIT_CHILD_START;
        }
        break;
    case MULTIBOOT_PARENT_SAVE_SEQUENCE_WAIT_CHILD_START:
        if (MBComm_IsSaveStarted(work->comm) == TRUE) {
            work->waitFrames = GFL_RandomLC(20) + 10;
            work->distributionSequence = MULTIBOOT_PARENT_SAVE_SEQUENCE_WAIT_FRAMES;
        }
        break;
    case MULTIBOOT_PARENT_SAVE_SEQUENCE_WAIT_FRAMES:
        work->waitFrames--;
        if (work->waitFrames == 0) {
            work->distributionSequence = MULTIBOOT_PARENT_SAVE_SEQUENCE_FINISH;
        }
        break;
    case MULTIBOOT_PARENT_SAVE_SEQUENCE_FINISH:
        if (GameData_UpdateSave(work->param->gameData) == SAVE_RESULT_OK) {
            work->distributionSequence = MULTIBOOT_PARENT_SAVE_SEQUENCE_SEND_SYNC_2;
        }
        break;
    case MULTIBOOT_PARENT_SAVE_SEQUENCE_SEND_SYNC_2:
        if (MBComm_SendCommand(work->comm, MB_COMM_CMD_SAVE_SYNC_2, 0) == TRUE) {
            work->distributionSequence = MULTIBOOT_PARENT_SAVE_SEQUENCE_SEND_SYNC_3;
        }
        // fallthrough
    case MULTIBOOT_PARENT_SAVE_SEQUENCE_SEND_SYNC_3:
        if (MBComm_IsSaveMidReached(work->comm) == TRUE &&
            MBComm_SendCommand(work->comm, MB_COMM_CMD_SAVE_SYNC_3, 0) == TRUE) {
            work->distributionSequence = MULTIBOOT_PARENT_SAVE_SEQUENCE_SEND_SYNC_4;
            work->waitFrames = 0;
        }
        break;
    case MULTIBOOT_PARENT_SAVE_SEQUENCE_SEND_SYNC_4:
        if (MBComm_IsSaved(work->comm) == TRUE && MBComm_SendCommand(work->comm, MB_COMM_CMD_SAVE_SYNC_4, 0) == TRUE) {
            work->distributionSequence = MULTIBOOT_PARENT_SAVE_SEQUENCE_WAIT_SYNC_4;
        }
        break;
    case MULTIBOOT_PARENT_SAVE_SEQUENCE_WAIT_SYNC_4:
        if (MBComm_IsSaveSync4(work->comm) == TRUE) {
            work->state = MULTIBOOT_PARENT_STATE_SAVED;
        }
        break;
    }
}

static void MBParent_UpdateResult(MBParentWork *work) {
    switch (work->resultSequence) {
    case MULTIBOOT_PARENT_RESULT_SEQUENCE_WAIT_RESULT:
        if (MBComm_GetState(work->comm) == MB_COMM_STATE_ERROR_1 ||
            MBComm_GetState(work->comm) == MB_COMM_STATE_ERROR_3) {
            MBUtilMsg_Print(work->msg, 0x29, TextSpeed_GetCurrentWait());
            MBUtilMsg_ShowWindow(work->msg, 1);
            MBComm_StartDisconnect(work->comm);
            work->state = MULTIBOOT_PARENT_STATE_SEND_END;
        }
        if (MBComm_GetState(work->comm) == MB_COMM_STATE_ERROR_2) {
            MBUtilMsg_Print(work->msg, 0x2c, TextSpeed_GetCurrentWait());
            MBUtilMsg_ShowWindow(work->msg, 1);
            MBComm_StartDisconnect(work->comm);
            work->state = MULTIBOOT_PARENT_STATE_SEND_END;
        }
        if (MBComm_HasResult(work->comm) == TRUE) {
            u16 count = MBComm_GetResultCount(work->comm);
            u16 more = MBComm_GetResultMoreCount(work->comm);

            if (count != 0) {
                MBUtilMsg_ClearWindow(work->msg);
                MBUtilMsg_SetWindow(work->msg, 5);
                MBUtilMsg_CreateWordSet(work->msg);
                MBUtilMsg_SetNumber(work->msg, 0, count + more, 3);
#ifdef BLACK2
                MBUtilMsg_Print(work->msg, 0x16, TextSpeed_GetCurrentWait());
#else
                MBUtilMsg_Print(work->msg, 0x17, TextSpeed_GetCurrentWait());
#endif
                MBUtilMsg_ShowWindow(work->msg, 1);
                MBUtilMsg_FreeWordSet(work->msg);
                work->resultSequence = MULTIBOOT_PARENT_RESULT_SEQUENCE_ASK_RECEIVE;
            } else {
                work->resultSequence = MULTIBOOT_PARENT_RESULT_SEQUENCE_WAIT_ITEM_INFO;
            }
        }
        break;
    case MULTIBOOT_PARENT_RESULT_SEQUENCE_ASK_RECEIVE:
        if (MBUtilMsg_IsPrintDone(work->msg) == TRUE) {
            MBUtilMsg_CreateConfirm(work->msg, 1);
            work->resultSequence = MULTIBOOT_PARENT_RESULT_SEQUENCE_RECEIVE_ANSWER;
        }
        break;
    case MULTIBOOT_PARENT_RESULT_SEQUENCE_RECEIVE_ANSWER:
        work->answer = MBUtilMsg_UpdateConfirm(work->msg);
        if (work->answer == MB_UTIL_MSG_YES) {
            u16 count = MBComm_GetResultCount(work->comm);
            u16 space = BoxSaveAccessor_CountEmptySlots(GameData_GetBoxSaveAccessor(work->param->gameData));

            MBUtilMsg_ForgetConfirm(work->msg);
            if (space < count) {
                work->boxFull = TRUE;
                work->resultSequence = MULTIBOOT_PARENT_RESULT_SEQUENCE_SEND_ANSWER;
            } else {
                work->boxFull = FALSE;
                work->resultSequence = MULTIBOOT_PARENT_RESULT_SEQUENCE_PRINT_MORE;
            }
        } else if (work->answer == MB_UTIL_MSG_NO) {
            work->resultSequence = MULTIBOOT_PARENT_RESULT_SEQUENCE_SEND_ANSWER;
        }
        break;
    case MULTIBOOT_PARENT_RESULT_SEQUENCE_PRINT_MORE:
        if (MBComm_GetResultMoreCount(work->comm) != 0) {
            u16 count = MBComm_GetResultCount(work->comm);

            MBUtilMsg_ClearWindow(work->msg);
            MBUtilMsg_SetWindow(work->msg, 1);
            MBUtilMsg_CreateWordSet(work->msg);
            MBUtilMsg_SetNumber(work->msg, 0, count, 3);
            MBUtilMsg_Print(work->msg, 0x24, TextSpeed_GetCurrentWait());
            MBUtilMsg_ShowWindow(work->msg, 1);
            MBUtilMsg_FreeWordSet(work->msg);
            work->resultSequence = MULTIBOOT_PARENT_RESULT_SEQUENCE_WAIT_MORE_MESSAGE;
        } else {
            work->resultSequence = MULTIBOOT_PARENT_RESULT_SEQUENCE_PRINT_FLAG1;
        }
        break;
    case MULTIBOOT_PARENT_RESULT_SEQUENCE_WAIT_MORE_MESSAGE:
        if (MBUtilMsg_IsPrintDone(work->msg) == TRUE) {
            work->resultSequence = MULTIBOOT_PARENT_RESULT_SEQUENCE_PRINT_FLAG1;
        }
        break;
    case MULTIBOOT_PARENT_RESULT_SEQUENCE_PRINT_FLAG1:
        if (MBComm_GetResultFlag1(work->comm) == TRUE) {
            MBUtilMsg_ClearWindow(work->msg);
            MBUtilMsg_SetWindow(work->msg, 5);
            MBUtilMsg_Print(work->msg, 0x1a, TextSpeed_GetCurrentWait());
            work->resultSequence = MULTIBOOT_PARENT_RESULT_SEQUENCE_ASK_FLAG1;
        } else {
            work->resultSequence = MULTIBOOT_PARENT_RESULT_SEQUENCE_SEND_ANSWER;
        }
        break;
    case MULTIBOOT_PARENT_RESULT_SEQUENCE_ASK_FLAG1:
        if (MBUtilMsg_IsPrintDone(work->msg) == TRUE) {
            MBUtilMsg_CreateConfirm(work->msg, 1);
            work->resultSequence = MULTIBOOT_PARENT_RESULT_SEQUENCE_FLAG1_ANSWER;
        }
        break;
    case MULTIBOOT_PARENT_RESULT_SEQUENCE_FLAG1_ANSWER: {
        int answer = MBUtilMsg_UpdateConfirm(work->msg);

        if (answer == MB_UTIL_MSG_YES) {
            if (MBComm_GetResultFlag2(work->comm) == TRUE) {
                MBUtilMsg_Print(work->msg, 0x1b, TextSpeed_GetCurrentWait());
                work->resultSequence = MULTIBOOT_PARENT_RESULT_SEQUENCE_ASK_FLAG2;
            } else {
                work->resultSequence = MULTIBOOT_PARENT_RESULT_SEQUENCE_SEND_ANSWER;
            }
        } else if (answer == MB_UTIL_MSG_NO) {
            work->resultSequence = MULTIBOOT_PARENT_RESULT_SEQUENCE_PRINT_CONFIRM;
        }
        break;
    }
    case MULTIBOOT_PARENT_RESULT_SEQUENCE_ASK_FLAG2:
        if (MBUtilMsg_IsPrintDone(work->msg) == TRUE) {
            MBUtilMsg_CreateConfirm(work->msg, 1);
            work->resultSequence = MULTIBOOT_PARENT_RESULT_SEQUENCE_FLAG2_ANSWER;
        }
        break;
    case MULTIBOOT_PARENT_RESULT_SEQUENCE_FLAG2_ANSWER: {
        int answer = MBUtilMsg_UpdateConfirm(work->msg);

        if (answer == MB_UTIL_MSG_YES) {
            work->resultSequence = MULTIBOOT_PARENT_RESULT_SEQUENCE_SEND_ANSWER;
        } else if (answer == MB_UTIL_MSG_NO) {
            work->resultSequence = MULTIBOOT_PARENT_RESULT_SEQUENCE_PRINT_CONFIRM;
        }
        break;
    }
    case MULTIBOOT_PARENT_RESULT_SEQUENCE_PRINT_CONFIRM:
        MBUtilMsg_Print(work->msg, 0x1c, TextSpeed_GetCurrentWait());
        work->resultSequence = MULTIBOOT_PARENT_RESULT_SEQUENCE_ASK_CONFIRM;
        break;
    case MULTIBOOT_PARENT_RESULT_SEQUENCE_ASK_CONFIRM:
        if (MBUtilMsg_IsPrintDone(work->msg) == TRUE) {
            MBUtilMsg_CreateConfirm(work->msg, 1);
            work->resultSequence = MULTIBOOT_PARENT_RESULT_SEQUENCE_CONFIRM_ANSWER;
        }
        break;
    case MULTIBOOT_PARENT_RESULT_SEQUENCE_CONFIRM_ANSWER: {
        int answer = MBUtilMsg_UpdateConfirm(work->msg);

        if (answer == MB_UTIL_MSG_YES) {
            work->answer = MB_UTIL_MSG_NO;
            work->resultSequence = MULTIBOOT_PARENT_RESULT_SEQUENCE_SEND_ANSWER;
        } else if (answer == MB_UTIL_MSG_NO) {
            work->resultSequence = MULTIBOOT_PARENT_RESULT_SEQUENCE_PRINT_FLAG1;
        }
        break;
    }
    case MULTIBOOT_PARENT_RESULT_SEQUENCE_SEND_ANSWER: {
        u32 reply;

        if (work->answer == MB_UTIL_MSG_YES) {
            if (work->boxFull == TRUE) {
                reply = MB_COMM_ANSWER_BOX_FULL;
            } else {
                reply = MB_COMM_ANSWER_ACCEPT;
            }
        } else {
            reply = MB_COMM_ANSWER_DECLINE;
        }
        if (MBComm_SendCommand(work->comm, MB_COMM_CMD_ANSWER, reply) == TRUE) {
            if (reply == MB_COMM_ANSWER_ACCEPT) {
                work->resultSequence = MULTIBOOT_PARENT_RESULT_SEQUENCE_RECEIVE_POKEMON;
                MBUtilMsg_ClearWindow(work->msg);
                MBUtilMsg_SetWindow(work->msg, 1);
                MBUtilMsg_PrintAtOnce(work->msg, 0x19);
                MBUtilMsg_SetShowWaitIcon(work->msg, 1);
            } else if (reply == MB_COMM_ANSWER_BOX_FULL) {
                work->resultSequence = MULTIBOOT_PARENT_RESULT_SEQUENCE_PRINT_BOX_FULL;
            } else {
                work->resultSequence = MULTIBOOT_PARENT_RESULT_SEQUENCE_WAIT_ITEM_INFO;
            }
        }
        break;
    }
    case MULTIBOOT_PARENT_RESULT_SEQUENCE_RECEIVE_POKEMON:
        if (MBComm_IsPokemonReceived(work->comm) == TRUE) {
            MBParent_StorePokemon(work);
            work->resultSequence = MULTIBOOT_PARENT_RESULT_SEQUENCE_ACK_POKEMON;
        }
        if (MBComm_HasMore(work->comm) == TRUE) {
            u16 count = MBComm_GetResultCount(work->comm);

            MBUtilMsg_ClearWindow(work->msg);
            MBUtilMsg_SetWindow(work->msg, 1);
            MBUtilMsg_CreateWordSet(work->msg);
            MBUtilMsg_SetNumber(work->msg, 0, count, 3);
            MBUtilMsg_Print(work->msg, 0x1e, TextSpeed_GetCurrentWait());
            MBUtilMsg_ShowWindow(work->msg, 1);
            MBUtilMsg_FreeWordSet(work->msg);
            work->resultSequence = MULTIBOOT_PARENT_RESULT_SEQUENCE_WAIT_RECEIVED_MESSAGE;
            work->receivedMore = TRUE;
        }
        break;
    case MULTIBOOT_PARENT_RESULT_SEQUENCE_ACK_POKEMON:
        if (MBComm_SendCommand(work->comm, MB_COMM_CMD_ACK, 0) == TRUE) {
            MBComm_ClearPokemon(work->comm);
            work->resultSequence = MULTIBOOT_PARENT_RESULT_SEQUENCE_RECEIVE_POKEMON;
        }
        break;
    case MULTIBOOT_PARENT_RESULT_SEQUENCE_WAIT_RECEIVED_MESSAGE:
        if (MBUtilMsg_IsPrintDone(work->msg) == TRUE) {
            work->resultSequence = MULTIBOOT_PARENT_RESULT_SEQUENCE_WAIT_ITEM_INFO;
        }
        break;
    case MULTIBOOT_PARENT_RESULT_SEQUENCE_PRINT_BOX_FULL:
        MBUtilMsg_ClearWindow(work->msg);
        MBUtilMsg_SetWindow(work->msg, 5);
        MBUtilMsg_Print(work->msg, 0x18, TextSpeed_GetCurrentWait());
        work->resultSequence = MULTIBOOT_PARENT_RESULT_SEQUENCE_WAIT_BOX_FULL_MESSAGE;
        break;
    case MULTIBOOT_PARENT_RESULT_SEQUENCE_WAIT_BOX_FULL_MESSAGE:
        if (MBUtilMsg_IsPrintDone(work->msg) == TRUE) {
            work->resultSequence = MULTIBOOT_PARENT_RESULT_SEQUENCE_WAIT_ITEM_INFO;
        }
        break;
    case MULTIBOOT_PARENT_RESULT_SEQUENCE_WAIT_ITEM_INFO:
        if (MBComm_HasItemInfo(work->comm) == TRUE) {
            if (MBComm_HasItem(work->comm) == TRUE) {
                MBUtilMsg_ClearWindow(work->msg);
                MBUtilMsg_SetWindow(work->msg, 5);
                MBUtilMsg_Print(work->msg, 0x1f, TextSpeed_GetCurrentWait());
                work->resultSequence = MULTIBOOT_PARENT_RESULT_SEQUENCE_ASK_ITEM;
            } else {
                work->resultSequence = MULTIBOOT_PARENT_RESULT_SEQUENCE_FINISH;
            }
        }
        break;
    case MULTIBOOT_PARENT_RESULT_SEQUENCE_ASK_ITEM:
        if (MBUtilMsg_IsPrintDone(work->msg) == TRUE) {
            work->resultSequence = MULTIBOOT_PARENT_RESULT_SEQUENCE_ITEM_ANSWER;
            MBUtilMsg_CreateConfirm(work->msg, 1);
        }
        break;
    case MULTIBOOT_PARENT_RESULT_SEQUENCE_ITEM_ANSWER: {
        int answer = MBUtilMsg_UpdateConfirm(work->msg);

        if (answer == MB_UTIL_MSG_YES || answer == MB_UTIL_MSG_NO) {
            // The bag is fetched here as for the gift below, but not used
            BagSave *bag = GameData_GetBag(work->param->gameData);
            PlayerInfo *playerInfo = GetGameDataPlayerInfo(work->param->gameData);
            TrainerCardSave *trainerCard = getTrainerCardDataBlkAddress(work->param->gameData);

            if (answer == MB_UTIL_MSG_YES && isOneShotDRObtained(trainerCard, 0, playerInfo) == TRUE) {
                work->answer = MB_UTIL_MSG_NO;
                work->resultSequence = MULTIBOOT_PARENT_RESULT_SEQUENCE_WAIT_ITEM_OWNED_MESSAGE;
                MBUtilMsg_ClearWindow(work->msg);
                MBUtilMsg_SetWindow(work->msg, 1);
                MBUtilMsg_Print(work->msg, 0x25, TextSpeed_GetCurrentWait());
                MBUtilMsg_ShowWindow(work->msg, 1);
            } else {
                work->answer = answer;
                work->resultSequence = MULTIBOOT_PARENT_RESULT_SEQUENCE_SEND_ITEM_ANSWER;
            }
        }
        break;
    }
    case MULTIBOOT_PARENT_RESULT_SEQUENCE_WAIT_ITEM_OWNED_MESSAGE:
        if (MBUtilMsg_IsPrintDone(work->msg) == TRUE) {
            work->resultSequence = MULTIBOOT_PARENT_RESULT_SEQUENCE_SEND_ITEM_ANSWER;
        }
        break;
    case MULTIBOOT_PARENT_RESULT_SEQUENCE_SEND_ITEM_ANSWER: {
        BOOL accept = TRUE;

        if (work->answer != MB_UTIL_MSG_YES) {
            accept = FALSE;
        }
        if (MBComm_SendCommand(work->comm, MB_COMM_CMD_ITEM_ANSWER, accept) == TRUE) {
            if (accept == TRUE) {
                BagSave *bag = GameData_GetBag(work->param->gameData);
                PlayerInfo *playerInfo = GetGameDataPlayerInfo(work->param->gameData);
                TrainerCardSave *trainerCard = getTrainerCardDataBlkAddress(work->param->gameData);

                MBUtilMsg_ClearWindow(work->msg);
                MBUtilMsg_SetWindow(work->msg, 1);
                MBUtilMsg_Print(work->msg, 0x21, TextSpeed_GetCurrentWait());
                MBUtilMsg_ShowWindow(work->msg, 1);
                setOneShotDRObtained(trainerCard, 0, playerInfo);
                BagSave_AddItem(bag, ITEM_LOCK_CAPSULE, 1, work->heapId);
                work->receivedItem = TRUE;
                work->resultSequence = MULTIBOOT_PARENT_RESULT_SEQUENCE_WAIT_ITEM_MESSAGE;
            } else {
                work->resultSequence = MULTIBOOT_PARENT_RESULT_SEQUENCE_FINISH;
            }
        }
        break;
    }
    case MULTIBOOT_PARENT_RESULT_SEQUENCE_WAIT_ITEM_MESSAGE:
        if (MBUtilMsg_IsPrintDone(work->msg) == TRUE) {
            work->resultSequence = MULTIBOOT_PARENT_RESULT_SEQUENCE_FINISH;
        }
        break;
    case MULTIBOOT_PARENT_RESULT_SEQUENCE_FINISH:
        if (work->receivedMore == TRUE || work->receivedItem == TRUE) {
            if (MBComm_SendCommand(work->comm, MB_COMM_CMD_FINISH, 0) == TRUE) {
                work->state = MULTIBOOT_PARENT_STATE_WAIT_ACK;
            }
        } else {
            if (MBComm_GetResultCount(work->comm) == 0 && MBComm_HasItem(work->comm) == FALSE) {
                MBUtilMsg_ClearWindow(work->msg);
                MBUtilMsg_SetWindow(work->msg, 1);
                MBUtilMsg_Print(work->msg, 0x28, TextSpeed_GetCurrentWait());
                MBUtilMsg_ShowWindow(work->msg, 1);
            }
            work->state = MULTIBOOT_PARENT_STATE_SEND_END;
        }
        break;
    }
}

static BOOL MBParent_CardPulledOut(void) {
    GFL_BGSystemSetEnabledBGsA(0);
    GFL_BGSystemSetEnabledBGsB(0);
    if (sTitleOnSub == TRUE) {
        GFL_BGSystemSetBGEnabled(4, TRUE);
    } else {
        GFL_BGSystemSetBGEnabled(2, TRUE);
    }
    return TRUE;
}

static BOOL MBParentProc_Init(GameProc *proc, u32 *state, void *param, void *data) {
    MBParentParam *mailboxParam = param;
    MBParentWork *work;

    if (GFL_NetIsEnded() == FALSE) {
        return FALSE;
    }
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_MULTIBOOT_PARENT, 0x130000);
    work = GFL_ProcInitSubsystem(proc, sizeof(MBParentWork), HEAPID_MULTIBOOT_PARENT);
    if (mailboxParam == NULL) {
        mailboxParam = GFL_HeapAllocate(HEAPID_MULTIBOOT_PARENT, sizeof(MBParentParam), FALSE, "mb_parent_sys.c", 2843);
        if (GCTX_HIDGetHeldKeys() & PAD_BUTTON_R) {
            mailboxParam->startMenu = TRUE;
        } else {
            mailboxParam->startMenu = FALSE;
            mailboxParam->gameData = GameData_Create(HEAPID_MULTIBOOT_PARENT);
        }
    }
    if (mailboxParam->startMenu == TRUE) {
        mailboxParam->gameData = GameData_Create(HEAPID_MULTIBOOT_PARENT);
    }
    work->heapId = HEAPID_MULTIBOOT_PARENT;
    work->param = mailboxParam;
    work->netError = FALSE;
    work->wirelessError = FALSE;
    work->eventsPaused = FALSE;
    MBParent_Init(work);
    return TRUE;
}

static BOOL MBParentProc_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    MBParentWork *work = data;
    BOOL netError = work->netError;
    BOOL startMenu = FALSE;
    BOOL eventsPaused = work->eventsPaused;
    BOOL wirelessError = work->wirelessError;

    if (work->param->startMenu == TRUE) {
        startMenu = TRUE;
    }
    MBParent_Exit(work);
    if (param == NULL) {
        GameData_Free(work->param->gameData);
        GFL_HeapFree(work->param);
    } else if (work->param->startMenu == TRUE) {
        GameData_Free(work->param->gameData);
        GFL_HeapFree(work->param);
    }
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_MULTIBOOT_PARENT);
    if (netError == TRUE) {
        if (startMenu) {
            if (eventsPaused == TRUE || GFL_NetErrorCheck() == TRUE) {
                GFL_NetErrorShutdown();
                GFL_NetErrorShow(TRUE);
            } else {
                GFL_NetErrorShow(FALSE);
            }
        } else if (eventsPaused == TRUE) {
            GFL_NetErrorShutdown();
            GFL_NetErrorShow(TRUE);
        }
    }
    if (wirelessError == TRUE) {
        GFL_NetErrorShowScreen();
    }
    if (startMenu == TRUE) {
        GFL_HIDDoSoftReset(0);
    }
    return TRUE;
}

static BOOL MBParentProc_Main(GameProc *proc, u32 *state, void *param, void *data) {
    MBParentWork *work = data;

    if (MBParent_Main(work) == TRUE) {
        return TRUE;
    }
    if (GFL_NetErrorCheck() && work->netError == FALSE) {
        GFL_NetErrorMarkShown();
        work->netError = TRUE;
    }
    return FALSE;
}
