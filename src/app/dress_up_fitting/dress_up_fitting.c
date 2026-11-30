// The ROM names this file dup_fitting.c.
#include "types.h"
#include "app/dress_up_fitting/dress_up_fitting.h"
#include "app/dress_up_fitting/dress_up_fitting_item.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/g3d/g3d_billboard.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/gfl_graphics.h"
#include "gfl/gfl_math_util.h"
#include "gfl/gfl_random.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "musical/musical_dress_up_system.h"
#include "musical/musical_item_data.h"
#include "musical/musical_item_draw.h"
#include "musical/musical_pokemon_draw.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nitro/os.h"
#include "nnsys/g3d.h"
#include "nnsys/gfd.h"
#include "system/save_data/save_data_musical.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_wipe.h"
#include "system/ui/ui_word_set.h"
#include "text/system/musical_dressing_room.h"
#include "text/system/musical_info_words.h"
#include "text/system/musical_prop_names.h"

// Overlay 208's dup_fitting.c, named after its string: the musical's dressing room. A ring of the props the player
// owns turns on the touch screen, and the player pulls them off it to put them on the Pokémon on the top screen.
// The names are guessed from what the code does

#define DRESS_UP_FITTING_ENTRY_MAX 250
// How far apart the props of the ring are, in angle (0x10000 for a full turn, over 14 props)
#define DRESS_UP_FITTING_RING_STEP 0x1249
#define DRESS_UP_FITTING_RING_PROPS 14
// The positions of the Pokémon that a prop is worn at, and the one of a prop that is not worn
// 1 to 8 are DRESS_UP_FITTING_EQUIP_FIRST + 1 to 8
typedef enum {
    DRESS_UP_FITTING_EQUIP_FIRST,
    DRESS_UP_FITTING_EQUIP_MAX = 9,
    DRESS_UP_FITTING_EQUIP_NONE = 10,
} DressUpFittingEquipPosition;
#define DRESS_UP_FITTING_MESSAGE_ID_NONE 0xff

enum {
    DRESS_UP_FITTING_STATE_DEMO,
    DRESS_UP_FITTING_STATE_DRESS,
    DRESS_UP_FITTING_STATE_CONFIRM_IN,
    DRESS_UP_FITTING_STATE_CONFIRM,
    DRESS_UP_FITTING_STATE_WAIT_TIMING,
    DRESS_UP_FITTING_STATE_WAIT_SOUND,
    DRESS_UP_FITTING_STATE_CONFIRM_OUT,
    DRESS_UP_FITTING_STATE_START,
    DRESS_UP_FITTING_STATE_FADE_IN,
    DRESS_UP_FITTING_STATE_FADE_OUT,
    DRESS_UP_FITTING_STATE_DONE_WAIT,
};

// How the held prop is held, and where it was taken from
enum {
    DRESS_UP_FITTING_HOLD_NONE,
    DRESS_UP_FITTING_HOLD_RING,
    DRESS_UP_FITTING_HOLD_PULLED,
};

enum {
    DRESS_UP_FITTING_FROM_NONE,
    DRESS_UP_FITTING_FROM_RING,
    DRESS_UP_FITTING_FROM_STAGE,
    DRESS_UP_FITTING_FROM_POKEMON,
};

// What the confirmation screen gives back each frame, and its two buttons
enum {
    DRESS_UP_FITTING_CONFIRM_PENDING,
    DRESS_UP_FITTING_CONFIRM_ACCEPTED = 2,
};

enum {
    DRESS_UP_FITTING_CONFIRM_BUTTON_OK,
    DRESS_UP_FITTING_CONFIRM_BUTTON_BACK,
};

// The steps of the demonstration: the ring spins to a prop and back, then the hand drags a prop out and back
enum {
    DRESS_UP_FITTING_DEMO_SPIN = 1,
    DRESS_UP_FITTING_DEMO_SPIN_WAIT,
    DRESS_UP_FITTING_DEMO_SPIN_BACK,
    DRESS_UP_FITTING_DEMO_SPIN_BACK_WAIT,
    DRESS_UP_FITTING_DEMO_DRAG_OUT,
    DRESS_UP_FITTING_DEMO_DRAG_OUT_WAIT,
    DRESS_UP_FITTING_DEMO_DRAG_BACK,
    DRESS_UP_FITTING_DEMO_DRAG_BACK_WAIT,
    DRESS_UP_FITTING_DEMO_END,
};

struct DressUpFittingWork {
    HeapID heapId;
    MusicalDressUpParam *param;
    TCB *vblankTcb;
    s32 state;
    // How far the confirmation screen has slid in
    s32 transition;
    // Whether the touch screen was touched this frame, and whether it is held
    BOOL touchStart;
    BOOL touching;
    u32 touchX;
    u32 touchY;
    u32 previousTouchX;
    u32 previousTouchY;
    u16 previousAngle;
    BOOL dragging;
    // The position of the Pokémon that the held prop is over, or DRESS_UP_FITTING_EQUIP_NONE
    s32 hoverPosition;
    DressUpFittingItemNode *heldNode;
    // How the held prop is held: 1 on the ring, 2 pulled off it
    s32 holdState;
    // Where it was taken from: 1 the ring, 2 the stage, 3 the Pokémon
    s32 holdKind;
    DressUpFittingPoint holdOrigin;
    // The prop that shows what the held prop looks like when it is worn, as a shadow
    MusicalItemDraw *shadowDraw;
    u16 shadowItemId;
    u32 shadowMaterial;
    u32 badgeMaterial;
    u32 badgeActors[DRESS_UP_FITTING_RING_PROPS];
    u16 badgeFrame;
    BOOL autoScroll;
    u32 scrolled;
    u32 scrollTarget;
    s32 category;
    u16 entryCount;
    DressUpFittingItemEntry entries[DRESS_UP_FITTING_ENTRY_MAX];
    DressUpFittingItemEntry *sorted[DRESS_UP_FITTING_ENTRY_MAX];
    // The props on the ring, on the stage, worn, and going back to the ring
    DressUpFittingItemList *carouselList;
    DressUpFittingItemList *stageList;
    DressUpFittingItemList *wornList;
    DressUpFittingItemList *returnList;
    u16 angle;
    s16 angleSpeed;
    u16 dragAccum;
    s32 carouselPosition;
    s16 tilt;
    s16 tiltSpeed;
    // The demonstration of the first visit: whether it plays, and the stage it is at
    BOOL demo;
    BOOL showDemo;
    u16 demoFrame;
    u8 demoStage;
    u8 demoItem;
    CellActorUnit *cellActorUnit;
    CellActor *buttons[2];
    CellActor *hand;
    // The palettes, characters and cells of the actors
    u32 cellActorResource[9];
    MusicalPokemonDrawSystem *pokemonSystem;
    MusicalPokemonDraw *pokemon;
    MusicalItemDrawSystem *itemSystem;
    G3DCamera *camera;
    BillboardActorScene *billboardActor;
    CellActor *sparkles[8];
    CellActor *okMark;
    CellActor *touchEffect;
    u8 sparkleTimer[8];
    u8 confirmTimer;
    u8 bgScrollFrame;
    u16 soundCooldown;
    s16 rotateAccum;
    u8 messageSlide;
    BOOL messageClosed;
    BOOL printing;
    BOOL messagePhase;
    u16 messageItemId;
    MessageData *dressMessage;
    MessageData *itemMessage;
    MessageData *categoryMessage;
    Font *font;
    PrintQueue *printQueue;
    BmpWindow *bmpWindow;
};

static void DressUpFitting_VBlank(TCB *tcb, void *data);
static void DressUpFitting_InitGraphics(DressUpFittingWork *work);
static void DressUpFitting_LoadResources(DressUpFittingWork *work);
static void DressUpFitting_InitBG(const BGSetup *setup, u8 bg);
static void DressUpFitting_InitPokemon(DressUpFittingWork *work);
static void DressUpFitting_InitItems(DressUpFittingWork *work);
static void DressUpFitting_AddStageItem(DressUpFittingWork *work, u16 itemId);
static void DressUpFitting_GetRandomStagePosition(DressUpFittingWork *work, DressUpFittingPoint *pos);
static void DressUpFitting_FreeItems(DressUpFittingWork *work);
static void DressUpFitting_UpdateDress(DressUpFittingWork *work);
static DressUpFittingItemNode *DressUpFitting_UpdateCarousel(DressUpFittingWork *work, u16 angle, s16 delta,
                                                             u16 radiusX, u16 radiusY);
static void DressUpFitting_RefreshCarouselItems(DressUpFittingWork *work);
static void DressUpFitting_UpdateInput(DressUpFittingWork *work);
static void DressUpFitting_UpdateCarouselDrag(DressUpFittingWork *work, s16 x, s16 y);
static BOOL DressUpFitting_PickFromList(DressUpFittingWork *work, DressUpFittingItemList *list, s32 kind);
static void DressUpFitting_UpdateHeldItem(DressUpFittingWork *work, BOOL playSound);
static void DressUpFitting_PullOffCopy(DressUpFittingWork *work);
static void DressUpFitting_RaiseHeldItem(DressUpFittingWork *work);
static void DressUpFitting_StartReturn(DressUpFittingWork *work, BOOL unused);
static void DressUpFitting_WearItem(DressUpFittingWork *work);
static void DressUpFitting_ReleaseHeld(DressUpFittingWork *work);
static BOOL DressUpFitting_SelectCategory(DressUpFittingWork *work);
static void DressUpFitting_UpdateAutoScroll(DressUpFittingWork *work);
static void DressUpFitting_UpdateTilt(DressUpFittingWork *work);
static BOOL DressUpFitting_HasWornInCategory(DressUpFittingWork *work, s32 pos);
static s32 DressUpFitting_FindNearestEquipPosition(DressUpFittingWork *work, MusicalItemDraw *draw, const s32 *pos,
                                                   u16 *distance);
static void DressUpFitting_UpdateReturning(DressUpFittingWork *work);
static void DressUpFitting_UpdateShadow(DressUpFittingWork *work);
static BOOL DressUpFitting_IsInEllipse(s16 x, s16 y, int radius, f32 xScale);
static void DressUpFitting_SortEntries(DressUpFittingWork *work, s32 category, u16 start);
static u16 DressUpFitting_GetSortKey(DressUpFittingWork *work, DressUpFittingItemEntry *entry, s32 pos);
static void DressUpFitting_UpdateTransition(DressUpFittingWork *work);
static u32 DressUpFitting_UpdateConfirm(DressUpFittingWork *work);
static void DressUpFitting_ResetRotations(DressUpFittingWork *work);
static void DressUpFitting_UpdateConfirmTouch(DressUpFittingWork *work);
static void DressUpFitting_RotateHeld(DressUpFittingWork *work);
static void DressUpFitting_SaveWornItems(DressUpFittingWork *work);
static void DressUpFitting_UpdateButtons(DressUpFittingWork *work);
static void DressUpFitting_StartDemo(DressUpFittingWork *work);
static void DressUpFitting_EndDemo(DressUpFittingWork *work);
static void DressUpFitting_UpdateDemo(DressUpFittingWork *work);
static void DressUpFitting_DemoRotate(DressUpFittingWork *work, u16 target, s32 total, u16 frames);
static void DressUpFitting_DemoWait(DressUpFittingWork *work, u16 frames);
static void DressUpFitting_DemoMoveHand(DressUpFittingWork *work, const DressUpFittingPoint *from,
                                        const DressUpFittingPoint *to, u16 frames);
static void DressUpFitting_InitMessages(DressUpFittingWork *work);
static void DressUpFitting_FreeMessages(DressUpFittingWork *work);
static void DressUpFitting_PrintMessage(DressUpFittingWork *work, u32 messageId, WordSet *wordSet);
static void DressUpFitting_PrintPokemonName(DressUpFittingWork *work);
static void DressUpFitting_PrintItemName(DressUpFittingWork *work, DressUpFittingItemNode *node);
static void DressUpFitting_PrintCategory(DressUpFittingWork *work, s32 category);
static void DressUpFitting_InitSparkles(DressUpFittingWork *work);
static void DressUpFitting_FreeSparkles(DressUpFittingWork *work);
static void DressUpFitting_UpdateSparkles(DressUpFittingWork *work);
static void DressUpFitting_ShowTouchEffect(DressUpFittingWork *work);
static void DressUpFitting_Trace(DressUpFittingWork *work, u8 id);

// The index of the prop at a position of the ring, which wraps around once
static inline u16 DressUpFitting_GetRingIndexAt(DressUpFittingWork *work, u32 pos) {
    u32 total = work->entryCount * DRESS_UP_FITTING_RING_STEP;

    if (pos >= total) {
        return (pos - total) / DRESS_UP_FITTING_RING_STEP;
    }
    return pos / DRESS_UP_FITTING_RING_STEP;
}

// The index of the prop on the ring that is "offset" turns past the front of the carousel
static inline u16 DressUpFitting_GetRingIndex(DressUpFittingWork *work, u32 offset) {
    return DressUpFitting_GetRingIndexAt(work, work->carouselPosition + offset);
}

DressUpFittingWork *DressUpFitting_Create(MusicalDressUpParam *param, HeapID heapId) {
    DressUpFittingWork *work = GFL_HeapAllocate(heapId, sizeof(DressUpFittingWork), TRUE, "dup_fitting.c", 480);
    u32 pos;

    work->heapId = heapId;
    work->param = param;
    work->state = DRESS_UP_FITTING_STATE_START;
    work->transition = 0;
    work->touchStart = FALSE;
    work->touching = FALSE;
    work->dragging = FALSE;
    work->heldNode = NULL;
    work->holdState = DRESS_UP_FITTING_HOLD_NONE;
    work->holdKind = DRESS_UP_FITTING_FROM_NONE;
    work->autoScroll = FALSE;
    work->category = DRESS_UP_FITTING_CATEGORY_ORIGINAL;
    work->angle = 0;
    work->tilt = 0;
    work->tiltSpeed = 0;
    work->demo = FALSE;
    work->messageSlide = 0;
    work->messageClosed = FALSE;
    work->messagePhase = FALSE;
    work->printing = FALSE;
    work->messageItemId = DRESS_UP_FITTING_MESSAGE_ID_NONE;
    work->bgScrollFrame = 0;
    work->carouselPosition = 0;
    work->bmpWindow = NULL;
    work->angleSpeed = 0;
    work->hoverPosition = DRESS_UP_FITTING_EQUIP_NONE;
    DressUpFitting_InitGraphics(work);
    DressUpFitting_LoadResources(work);
    DressUpFitting_InitPokemon(work);
    DressUpFitting_InitItems(work);
    DressUpFitting_InitSparkles(work);
    DressUpFitting_InitMessages(work);
    work->vblankTcb = GFL_VBlankTCBAdd(DressUpFitting_VBlank, work, 8);
    GFL_WipeSet(WIPE_MODE_SUB_FIRST, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, WIPE_COLOR_WHITE, 18, 1, work->heapId);
    pos = work->carouselPosition + 6 * 0x4000;
    work->soundCooldown = 10;
    DressUpFitting_SortEntries(work, DRESS_UP_FITTING_CATEGORY_ORIGINAL, DressUpFitting_GetRingIndexAt(work, pos));
    work->category = DRESS_UP_FITTING_CATEGORY_ORIGINAL;
    work->autoScroll = TRUE;
    work->scrolled = 0;
    work->scrollTarget = work->angle % DRESS_UP_FITTING_RING_STEP + 0x10000;
    if (MusicalSave_GetDressingRoomVisited(work->param->save) == FALSE) {
        MusicalSave_SetDressingRoomVisited(work->param->save, TRUE);
        work->showDemo = TRUE;
    } else {
        work->showDemo = FALSE;
    }
    GFL_SoundBGMPlay(SEQ_BGM_MSL_DRESSUP, 0xffff);
    GFL_NetSetIconScreen(FALSE, work->heapId);
    return work;
}

void DressUpFitting_Free(DressUpFittingWork *work) {
    u8 i;

    GCTX_HIDSetUsingTouch(TRUE);
    MusicalSave_ClearNewProps(work->param->save);
    GFL_SoundBGMStopImmediate();
    DressUpFitting_FreeMessages(work);
    DressUpFitting_FreeSparkles(work);
    CellActor_Delete(work->buttons[0]);
    CellActor_Delete(work->buttons[1]);
    CellActor_Delete(work->hand);
    for (i = 0; i <= 2; i++) {
        CellActorSystem_FreePltt(work->cellActorResource[i]);
    }
    for (i = 3; i <= 5; i++) {
        CellActorSystem_FreeChars(work->cellActorResource[i]);
    }
    for (i = 6; i <= 8; i++) {
        CellActorSystem_FreeCellAnims(work->cellActorResource[i]);
    }
    if (work->bmpWindow != NULL) {
        BmpWindow_Free(work->bmpWindow);
    }
    CellActorUnit_Delete(work->cellActorUnit);
    CellActorSystem_Delete();
    DressUpFitting_FreeItems(work);
    MusicalPokemonDraw_DelPokemon(work->pokemonSystem, work->pokemon);
    MusicalPokemonDraw_TermSystem(work->pokemonSystem);
    GFL_TCBRemove(work->vblankTcb);
    BillboardActorScene_Delete(work->billboardActor);
    GFL_G3DCameraFree(work->camera);
    GFL_G3DSystemFree();
    GFL_BGSystemReleaseBG(0);
    GFL_BGSystemReleaseBG(1);
    GFL_BGSystemReleaseBG(2);
    GFL_BGSystemReleaseBG(3);
    GFL_BGSystemReleaseBG(4);
    GFL_BGSystemReleaseBG(6);
    GFL_BGSystemReleaseBG(5);
    GFL_BGSystemReleaseBG(7);
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
    GFL_HeapFree(work);
}

static inline void DressUpFitting_SlideMessageBGs(DressUpFittingWork *work) {
    GFL_BGSystemMoveBGRequest(6, BG_MOVE_SET_X, 128 - work->messageSlide);
    GFL_BGSystemMoveBGRequest(5, BG_MOVE_SET_X, work->messageSlide - 128);
}

u32 DressUpFitting_Main(DressUpFittingWork *work) {
    switch (work->state) {
    case DRESS_UP_FITTING_STATE_START:
        GFL_SoundSEPlay(SEQ_SE_DECIDE3);
        work->state = DRESS_UP_FITTING_STATE_FADE_IN;
        // fallthrough
    case DRESS_UP_FITTING_STATE_FADE_IN:
        if (GFL_WipeIsFinished() == TRUE) {
            if (work->showDemo == TRUE) {
                DressUpFitting_StartDemo(work);
            } else {
                work->state = DRESS_UP_FITTING_STATE_DRESS;
            }
        }
        if (work->autoScroll == TRUE) {
            DressUpFitting_UpdateAutoScroll(work);
        }
        break;
    case DRESS_UP_FITTING_STATE_FADE_OUT:
        if (GFL_WipeIsFinished() == TRUE && GFL_SoundBGMIsFading() == FALSE) {
            return 2;
        }
        break;
    case DRESS_UP_FITTING_STATE_DEMO:
        DressUpFitting_UpdateDemo(work);
        break;
    case DRESS_UP_FITTING_STATE_DRESS:
        DressUpFitting_UpdateDress(work);
        break;
    case DRESS_UP_FITTING_STATE_CONFIRM_IN:
        work->transition += 6;
        if (work->transition >= 192) {
            DressUpFitting_PrintMessage(work, MusicalDressingRoom_Text_LookOk, NULL);
            work->transition = 192;
            work->state = DRESS_UP_FITTING_STATE_CONFIRM;
            work->tilt = 0;
            work->tiltSpeed = 0;
            work->rotateAccum = 0;
        }
        DressUpFitting_UpdateTransition(work);
        break;
    case DRESS_UP_FITTING_STATE_CONFIRM_OUT:
        work->transition -= 6;
        if (work->transition < 0) {
            work->transition = 0;
            work->state = DRESS_UP_FITTING_STATE_DRESS;
        }
        DressUpFitting_UpdateTransition(work);
        break;
    case DRESS_UP_FITTING_STATE_CONFIRM:
        if (DressUpFitting_UpdateConfirm(work) == DRESS_UP_FITTING_CONFIRM_ACCEPTED) {
            work->state = DRESS_UP_FITTING_STATE_DONE_WAIT;
            work->confirmTimer = 0;
            CellActor_SetVisible(work->okMark, TRUE);
        }
        break;
    case DRESS_UP_FITTING_STATE_DONE_WAIT:
        work->confirmTimer++;
        DressUpFitting_UpdateButtons(work);
        if (work->confirmTimer > 60) {
            if (work->param->comm == NULL) {
                GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, WIPE_COLOR_WHITE, 18, 1,
                            work->heapId);
                GFL_SoundBGMFadeOut(60);
                work->state = DRESS_UP_FITTING_STATE_FADE_OUT;
                work->messageClosed = TRUE;
            } else {
                DressUpFitting_PrintMessage(work, MusicalDressingRoom_Text_WaitingOtherParticipantsDress, NULL);
                MusicalComm_SendTiming(work->param->comm, 0x45);
                work->state = DRESS_UP_FITTING_STATE_WAIT_TIMING;
            }
        }
        break;
    case DRESS_UP_FITTING_STATE_WAIT_TIMING:
        if (MusicalComm_IsTimingReached(work->param->comm, 0x45) == TRUE) {
            work->state = DRESS_UP_FITTING_STATE_WAIT_SOUND;
        }
        break;
    case DRESS_UP_FITTING_STATE_WAIT_SOUND:
        if (MusicalComm_IsSoundReceived(work->param->comm) == TRUE) {
            GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, WIPE_COLOR_WHITE, 18, 1, work->heapId);
            GFL_SoundBGMFadeOut(60);
            work->state = DRESS_UP_FITTING_STATE_FADE_OUT;
            work->messageClosed = TRUE;
        }
        break;
    }
    DressUpFitting_UpdateSparkles(work);
    DressUpFitting_UpdateReturning(work);
    MusicalPokemonDraw_UpdateSystem(work->pokemonSystem);
    MusicalItemDraw_UpdateSystem(work->itemSystem);
    CellActorSystem_Draw();
    GFL_G3DSystemReset();
    GFL_G3DSystemMtxViewFlush();
    MusicalPokemonDraw_DrawSystem(work->pokemonSystem);
    BillboardActorScene_Draw(work->billboardActor, work->camera, NULL);
    GFL_G3DSystemRequestSwapBuffers();
    work->bgScrollFrame++;
    if (work->bgScrollFrame > 1) {
        work->bgScrollFrame = 0;
        GFL_BGSystemMoveBGRequest(3, BG_MOVE_RIGHT, 1);
        GFL_BGSystemMoveBGRequest(3, BG_MOVE_UP, 1);
    }
    if (work->messageClosed == FALSE) {
        if (work->messageSlide < 128) {
            work->messageSlide += 8;
            DressUpFitting_SlideMessageBGs(work);
        } else if (work->messagePhase == FALSE) {
            work->messagePhase = TRUE;
            GFL_BGSystemFillScript(7, 0);
            work->bmpWindow = BmpWindow_CreateDynamic(7, 1, 19, 30, 4, 14, TRUE);
            if (work->showDemo == FALSE) {
                DressUpFitting_PrintPokemonName(work);
            } else {
                DressUpFitting_PrintMessage(work, MusicalDressingRoom_Text_CanPullOutProps, NULL);
            }
            BmpWindow_DrawFrame(work->bmpWindow, WINDOW_FRAME_TRANSFER_VBLANK, 0x80, 12);
        }
    } else if (work->messagePhase == TRUE) {
        DressUpFitting_Trace(work, 2);
        work->messagePhase = FALSE;
        GFL_BGSystemSetBGPriority(7, 3);
        GFL_BGSystemSetBGPriority(4, 0);
        GFL_BGSystemSetBGPriority(5, 1);
        GFL_BGSystemSetBGPriority(6, 2);
        DressUpFitting_Trace(work, 4);
        loadBGScreenToVramByNarcNoReserveNegAlign(ARCID_MUSICAL_SHOT, 13, 7, 0, 0, FALSE, work->heapId);
        GFL_BGSystemQueueScriptLoad(7);
        work->printing = FALSE;
        PrintQueue_Clear(work->printQueue);
        BmpWindow_Free(work->bmpWindow);
        work->bmpWindow = NULL;
        DressUpFitting_Trace(work, 6);
    } else if (work->messageSlide != 0) {
        DressUpFitting_Trace(work, work->messageSlide + 0x60);
        work->messageSlide -= 8;
        DressUpFitting_SlideMessageBGs(work);
    }
    DressUpFitting_Trace(work, 8);
    if (work->printing == FALSE && work->state == DRESS_UP_FITTING_STATE_DRESS) {
        if (work->heldNode != NULL && work->messageItemId != DressUpFittingItemNode_GetEntry(work->heldNode)->itemId) {
            DressUpFitting_PrintItemName(work, work->heldNode);
            work->messageItemId = DressUpFittingItemNode_GetEntry(work->heldNode)->itemId;
        } else if (work->messageItemId != DRESS_UP_FITTING_MESSAGE_ID_NONE && work->heldNode == NULL) {
            DressUpFitting_PrintPokemonName(work);
            work->messageItemId = DRESS_UP_FITTING_MESSAGE_ID_NONE;
        }
    }
    DressUpFitting_Trace(work, 10);
    if (work->printing == TRUE && PrintQueue_IsEmpty(work->printQueue) == TRUE) {
        work->printing = FALSE;
        BmpWindow_Transfer(work->bmpWindow);
        GFL_BGSystemSetBGPriority(4, 1);
        GFL_BGSystemSetBGPriority(5, 2);
        GFL_BGSystemSetBGPriority(6, 3);
        GFL_BGSystemSetBGPriority(7, 0);
    }
    DressUpFitting_Trace(work, 12);
    if (work->printQueue != NULL) {
        PrintQueue_Main(work->printQueue);
    }
    DressUpFitting_Trace(work, 14);
    if (work->soundCooldown != 0) {
        work->soundCooldown--;
    }
    if (work->param->comm != NULL && work->state != DRESS_UP_FITTING_STATE_START &&
        work->state != DRESS_UP_FITTING_STATE_FADE_IN && work->state != DRESS_UP_FITTING_STATE_FADE_OUT) {
        DressUpFitting_Trace(work, 0x20);
        if (GFL_NetErrorCheck()) {
            DressUpFitting_Trace(work, 0x22);
            GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, WIPE_COLOR_WHITE, 18, 1, work->heapId);
            GFL_SoundBGMFadeOut(60);
            DressUpFitting_Trace(work, 0x24);
            work->state = DRESS_UP_FITTING_STATE_FADE_OUT;
            DressUpFitting_Trace(work, 0x26);
        } else {
            DressUpFitting_Trace(work, 0x40);
        }
    }
    DressUpFitting_Trace(work, 16);
    return 0;
}

static void DressUpFitting_VBlank(TCB *tcb, void *data) {
    DressUpFittingWork *work = data;
    DressUpFittingItemNode *node = DressUpFittingItemList_GetHead(work->carouselList);
    BOOL changed = FALSE;

    for (; node != NULL; node = DressUpFittingItemNode_GetNext(node)) {
        DressUpFittingItemEntry *entry;
        DressUpFittingItemEntry *nextEntry;

        DressUpFittingItemNode_GetDraw(node);
        entry = DressUpFittingItemNode_GetEntry(node);
        nextEntry = DressUpFittingItemNode_GetNextEntry(node);
        if (entry->itemId != nextEntry->itemId) {
            DressUpFittingItemNode_ChangeEntry(node, work->itemSystem, nextEntry);
            changed = TRUE;
        }
    }
    if (changed == TRUE) {
        DressUpFitting_RefreshCarouselItems(work);
    }
    if (work->heldNode != NULL) {
        DressUpFittingItemEntry *entry = DressUpFittingItemNode_GetEntry(work->heldNode);

        if (work->shadowItemId != entry->itemId) {
            MusicalItemTable *items = MusicalItemDraw_GetItemData(work->itemSystem);
            NNSGfdPlttKey plttKey;
            NNSGfdTexKey texKey;
            u16 width;
            u16 height;
            u32 size;
            u16 material;

            work->shadowItemId = entry->itemId;
            BillboardActorScene_GetMaterialPlttKey(work->billboardActor, work->shadowMaterial, &plttKey);
            BillboardActorScene_GetMaterialTexKey(work->billboardActor, entry->material, &texKey);
            BillboardActorScene_SetMaterialTexKey(work->billboardActor, work->shadowMaterial, texKey);
            size = MusicalItemData_GetTexSize(MusicalItemData_GetItem(items, work->shadowItemId));
            BillboardActor_GetTexDimensions(size, &width, &height);
            material =
                BillboardActorScene_AddMaterialExistTex(work->billboardActor, texKey, plttKey, 0, size, width, height);
            MusicalItemDraw_ChangeItem(work->itemSystem, work->shadowDraw, work->shadowItemId, material);
            BillboardActorScene_FreeMaterialVramIfTex(work->billboardActor, work->shadowMaterial);
            work->shadowMaterial = material;
        }
    }
    CellActorSystem_VBlank();
    MusicalItemDraw_DrawSystem(work->itemSystem);
}

// The data are defined in the order that gives the ROM's .rodata layout under MWCC's size sort (see
// docs/matching.md): the angle table and BG7's setup first, the edge colors between the camera vectors

// The ring angles up to which a prop is full size, shrinks, and shrinks to nothing
static const u16 DRESS_UP_FITTING_SCALE_ANGLES[3] = { 0x4000, 0x6e00, 0x78e0 };

static const BGSetup DRESS_UP_FITTING_BG7_SETUP = {
    0,
    0,
    0x800,
    0,
    BGRES_256x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x7800),
    GX_BG_CHARBASE(0x10000),
    0x8000,
    GX_BG_EXTPLTT_01,
    0,
    GX_BG_AREAOVER_XLU,
    FALSE,
};

static const BGSystemVRAMConfig DRESS_UP_FITTING_VRAM_CONFIG = {
    GX_VRAM_BG_64_E,
    GX_VRAM_BGEXTPLTT_NONE,
    GX_VRAM_SUB_BG_128_C,
    GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_16_F,
    GX_VRAM_OBJEXTPLTT_NONE,
    GX_VRAM_SUB_OBJ_16_I,
    GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_A | GX_VRAM_B | GX_VRAM_D,
    GX_VRAM_TEXPLTT_0_G,
    GX_OBJVRAMMODE_CHAR_1D_64K,
    GX_OBJVRAMMODE_CHAR_1D_32K,
};

static const VecFx32 DRESS_UP_FITTING_CAMERA_POSITION = { 0, 0, 301 * FX32_ONE };
static const VecFx32 DRESS_UP_FITTING_CAMERA_TARGET = { 0, 0, 0 };
static const GXRgb DRESS_UP_FITTING_EDGE_COLORS[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };
static const VecFx32 DRESS_UP_FITTING_CAMERA_UP = { 0, FX32_ONE, 0 };
static const BGSystemLCDConfig DRESS_UP_FITTING_LCD_CONFIG = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0,
                                                               GX_BG0_AS_3D };

static const BGSetup DRESS_UP_FITTING_BG1_SETUP = {
    0,
    0,
    0x800,
    0,
    BGRES_256x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x7800),
    GX_BG_CHARBASE(0),
    0x1000,
    GX_BG_EXTPLTT_01,
    0,
    GX_BG_AREAOVER_XLU,
    FALSE,
};
static const BGSetup DRESS_UP_FITTING_BG2_SETUP = {
    0,
    0,
    0x1000,
    0,
    BGRES_256x512,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x6800),
    GX_BG_CHARBASE(0x8000),
    0,
    GX_BG_EXTPLTT_01,
    2,
    GX_BG_AREAOVER_XLU,
    FALSE,
};
static const BGSetup DRESS_UP_FITTING_BG3_SETUP = {
    0,
    0,
    0x800,
    0,
    BGRES_256x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x6000),
    GX_BG_CHARBASE(0x8000),
    0x8000,
    GX_BG_EXTPLTT_01,
    3,
    GX_BG_AREAOVER_XLU,
    FALSE,
};
static const BGSetup DRESS_UP_FITTING_BG4_SETUP = {
    0,
    0,
    0x800,
    0,
    BGRES_256x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x7000),
    GX_BG_CHARBASE(0x8000),
    0,
    GX_BG_EXTPLTT_01,
    0,
    GX_BG_AREAOVER_XLU,
    FALSE,
};
static const BGSetup DRESS_UP_FITTING_BG5_SETUP = {
    0,
    0,
    0x1000,
    0,
    BGRES_512x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x6000),
    GX_BG_CHARBASE(0x8000),
    0,
    GX_BG_EXTPLTT_01,
    0,
    GX_BG_AREAOVER_XLU,
    FALSE,
};
static const BGSetup DRESS_UP_FITTING_BG6_SETUP = {
    0,
    0,
    0x1000,
    0,
    BGRES_512x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x5000),
    GX_BG_CHARBASE(0x8000),
    0,
    GX_BG_EXTPLTT_01,
    0,
    GX_BG_AREAOVER_XLU,
    FALSE,
};

static void DressUpFitting_InitGraphics(DressUpFittingWork *work) {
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
    GX_SetDispSelect(GX_DISP_SELECT_SUB_MAIN);
    GFL_BGSystemSetVRAMBanks(&DRESS_UP_FITTING_VRAM_CONFIG);
    GFL_G3DSystemCreate(FALSE, 2, FALSE, 1, 0, work->heapId, NULL);
    GFL_G3DSystemSetSwapBufferParams(0, 1);
    work->camera = GFL_G3DCameraCreate(G3DCAM_PROJECTION_ORTHO, FX32_CONST(12), 0, 0, FX32_CONST(16), FX32_ONE,
                                       FX32_CONST(1000), 0, &DRESS_UP_FITTING_CAMERA_POSITION,
                                       &DRESS_UP_FITTING_CAMERA_UP, &DRESS_UP_FITTING_CAMERA_TARGET, work->heapId);
    GFL_G3DCameraFlush(work->camera);
    G3X_SetEdgeColorTable(DRESS_UP_FITTING_EDGE_COLORS);
    G3X_EdgeMarking(FALSE);
    GFL_G3DSystemSetSwapBufferParams(0, 0);
    GFL_BGSystemCreate(work->heapId);
    BmpWindow_InitAllocator(work->heapId);
    GFL_BGSystemSetLCDConfig(&DRESS_UP_FITTING_LCD_CONFIG);
    GFL_BGSystemSet3DBGPriority(1);
    DressUpFitting_InitBG(&DRESS_UP_FITTING_BG1_SETUP, 1);
    DressUpFitting_InitBG(&DRESS_UP_FITTING_BG2_SETUP, 2);
    DressUpFitting_InitBG(&DRESS_UP_FITTING_BG3_SETUP, 3);
    DressUpFitting_InitBG(&DRESS_UP_FITTING_BG7_SETUP, 7);
    DressUpFitting_InitBG(&DRESS_UP_FITTING_BG4_SETUP, 4);
    DressUpFitting_InitBG(&DRESS_UP_FITTING_BG5_SETUP, 5);
    DressUpFitting_InitBG(&DRESS_UP_FITTING_BG6_SETUP, 6);
    GFL_BGSystemSetBGEnabled(0, TRUE);
    G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, 0, 0xf, 4, 16);
    cellActorSetup = gCellActorSystemSetupSplitScreens;
    cellActorSetup.oamStartMain = 16;
    cellActorSetup.oamCountMain = 112;
    CellActorSystem_Create(&cellActorSetup, &DRESS_UP_FITTING_VRAM_CONFIG, work->heapId);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
    work->cellActorUnit = CellActorUnit_Create(24, 0, work->heapId);
    CellActorUnit_UseSystemRenderer(work->cellActorUnit);
    {
        BillboardActorSceneSetup billboardActorSetup = { 0x200, 0xa0, { FX32_ONE, FX32_ONE, 0 },    0, 0, 0,
                                                         0,     0x3f, BILLBOARD_ACTOR_ORIGIN_CENTER };

        work->billboardActor = BillboardActorScene_Create(&billboardActorSetup, work->heapId);
    }
}

static void DressUpFitting_LoadResources(DressUpFittingWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_MUSICAL_SHOT, work->heapId);
    CellActorSetup setup;

    GFL_G2DIOLoadArcNCLRDefault(arc, 4, PALTYPE_MAIN_BG, 0, 0, work->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 7, 3, 0, 0, FALSE, work->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 12, 3, 0, 0, FALSE, work->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 11, 2, 0, 0, FALSE, work->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 3, PALTYPE_SUB_BG, 0, 0, work->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 10, 4, 0, 0, FALSE, work->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 9, 7, 0, 0, FALSE, work->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 16, 4, 0, 0, FALSE, work->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 15, 6, 0, 0, FALSE, work->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 14, 5, 0, 0, FALSE, work->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 13, 7, 0, 0, FALSE, work->heapId);
    GFL_BGSystemMoveBGRequest(6, BG_MOVE_SET_X, 128);
    GFL_BGSystemMoveBGRequest(5, BG_MOVE_SET_X, -128);
    work->cellActorResource[0] = CellActorSystem_LoadPltt(arc, 2, CELL_ACTOR_VRAM_MAIN, 0, work->heapId);
    work->cellActorResource[3] = CellActorSystem_LoadChars(arc, 8, FALSE, CELL_ACTOR_VRAM_MAIN, work->heapId);
    work->cellActorResource[6] = CellActorSystem_LoadCellAnims(arc, 20, 24, work->heapId);
    work->cellActorResource[2] = CellActorSystem_LoadPltt(arc, 1, CELL_ACTOR_VRAM_SUB, 0, work->heapId);
    work->cellActorResource[5] = CellActorSystem_LoadChars(arc, 6, FALSE, CELL_ACTOR_VRAM_SUB, work->heapId);
    work->cellActorResource[8] = CellActorSystem_LoadCellAnims(arc, 19, 23, work->heapId);
    work->cellActorResource[1] = CellActorSystem_LoadPltt(arc, 0, CELL_ACTOR_VRAM_MAIN, 0x40, work->heapId);
    work->cellActorResource[4] = CellActorSystem_LoadChars(arc, 5, FALSE, CELL_ACTOR_VRAM_MAIN, work->heapId);
    work->cellActorResource[7] = CellActorSystem_LoadCellAnims(arc, 17, 21, work->heapId);
    setup.x = 32;
    setup.y = 224;
    setup.sequence = 0;
    setup.priority = 0;
    setup.bgPriority = 2;
    work->buttons[0] = CellActor_Create(work->cellActorUnit, work->cellActorResource[3], work->cellActorResource[0],
                                        work->cellActorResource[6], &setup, CELL_ACTOR_SURFACE_MAIN, work->heapId);
    setup.x = 224;
    setup.y = 224;
    setup.sequence = 1;
    work->buttons[1] = CellActor_Create(work->cellActorUnit, work->cellActorResource[3], work->cellActorResource[0],
                                        work->cellActorResource[6], &setup, CELL_ACTOR_SURFACE_MAIN, work->heapId);
    setup.x = 128;
    setup.y = 96;
    setup.sequence = 2;
    setup.priority = 0;
    setup.bgPriority = 0;
    work->hand = CellActor_Create(work->cellActorUnit, work->cellActorResource[3], work->cellActorResource[0],
                                  work->cellActorResource[6], &setup, CELL_ACTOR_SURFACE_MAIN, work->heapId);
    CellActor_SetVisible(work->buttons[0], TRUE);
    CellActor_SetVisible(work->buttons[1], TRUE);
    CellActor_SetVisible(work->hand, FALSE);
    GFL_ArcToolFree(arc);
    GFL_BGSystemLoadScript(3);
    GFL_BGSystemLoadScript(2);
    GFL_BGSystemLoadScript(7);
}

static void DressUpFitting_InitBG(const BGSetup *setup, u8 bg) {
    GFL_BGSystemCreateBG(bg, setup, BGMODE_TEXT);
    GFL_BGSystemSetBGEnabled(bg, TRUE);
    GFL_BGSystemClearBG(bg);
    GFL_BGSystemLoadScript(bg);
}

static void DressUpFitting_InitPokemon(DressUpFittingWork *work) {
    VecFx32 *mark;
    VecFx32 pos;

    work->pokemonSystem = MusicalPokemonDraw_InitSystem(work->heapId);
    MusicalPokemonDraw_SetTexBase(work->pokemonSystem, 0x50000);
    MusicalPokemonDraw_SetPlttBase(work->pokemonSystem, 0x3fe0);
    work->pokemon = MusicalPokemonDraw_AddPokemon(work->pokemonSystem, work->param->pokemon, FALSE);
    MusicalPokemonDraw_UpdateSystem(work->pokemonSystem);
    MusicalPokemonDraw_DrawSystem(work->pokemonSystem);
    mark = MusicalPokemonDraw_GetMarkPosition4(work->pokemon);
    pos.x = (0x80000 - mark->x) / 16;
    pos.y = (0xc0000 - (0x70000 - mark->y)) / 16;
    pos.z = 0x50000 / 2;
    MusicalPokemonDraw_SetPosition(work->pokemon, &pos);
}

static void DressUpFitting_InitItems(DressUpFittingWork *work) {
    static const BOOL hidden = FALSE;
    MusicalItemTable *items;
    u8 i;
    int k;
    int n;

    work->entryCount = 0;
    for (n = 0; n < DRESS_UP_FITTING_ENTRY_MAX; n++) {
        if (MusicalSave_HasProp(work->param->save, n) == TRUE) {
            work->entries[work->entryCount].itemId = n;
            work->entries[work->entryCount].used = FALSE;
            if (MusicalSave_IsPropNew(work->param->save, n) == TRUE) {
                work->entries[work->entryCount].isNew = TRUE;
            } else {
                work->entries[work->entryCount].isNew = FALSE;
            }
            work->entryCount++;
        }
    }
    for (k = 0; work->entryCount + k < DRESS_UP_FITTING_ENTRY_MAX; k++) {
        work->entries[work->entryCount + k].itemId = 0xff;
        work->entries[work->entryCount + k].used = FALSE;
        // BUG: Only the first of the filler entries is flagged
#ifdef BUGFIX
        work->entries[work->entryCount + k].isNew = TRUE;
#else
        work->entries[work->entryCount].isNew = TRUE;
#endif
    }
    work->itemSystem = MusicalItemDraw_InitSystem(work->billboardActor, 0x98, work->heapId);
    items = MusicalItemDraw_GetItemData(work->itemSystem);
    for (n = 0; n < work->entryCount; n++) {
        G3DResource *res;
        NNSGfdTexKey texKey;
        NNSGfdPlttKey plttKey;
        NNSGfdPlttKey dimPlttKey;
        u32 plttSize;
        int size;
        u16 *palette;
        NNSG3dResFileHeader *file;
        NNSG3dResTex *tex;
        u16 width;
        u16 height;
        u8 j;

        res = MusicalItemDraw_LoadTexResource(work->entries[n].itemId);
        GFL_G3DResourceUploadTexData(res);
        texKey = GFL_G3DResourceGetTexVRAMHandle(res);
        plttKey = GFL_G3DResourceGetPltVRAMHandle(res);
        plttSize = NNS_GfdGetPlttKeySize(plttKey);
        dimPlttKey = NNS_GfdAllocPlttVram(plttSize, FALSE, 0);
        size = MusicalItemData_GetTexSize(MusicalItemData_GetItem(items, work->entries[n].itemId));
        BillboardActor_GetTexDimensions(size, &width, &height);
        work->entries[n].material =
            BillboardActorScene_AddMaterialExistTex(work->billboardActor, texKey, plttKey, 0, size, width, height);
        palette = GFL_G3DResourceGetTexPaletteData(res);
        for (j = 0; j < plttSize / 2; j++) {
            u16 color = palette[j];
            u8 b = (color & GX_RGB_B_MASK) >> GX_RGB_B_SHIFT;
            u8 r = color & GX_RGB_R_MASK;
            u8 g = (color & GX_RGB_G_MASK) >> GX_RGB_G_SHIFT;

            b >>= 3;
            r >>= 3;
            g >>= 3;
            palette[j] = GX_RGB(r, g, b);
        }
        file = GFL_G3DResourceGetResourceData(res);
        tex = GFL_G3DResourceGetTexData(res);
        NNS_G3dPlttSetPlttKey(tex, dimPlttKey);
        DC_FlushRange(file, file->fileSize);
        NNS_G3dPlttLoad(tex, TRUE);
        work->entries[n].dimMaterial =
            BillboardActorScene_AddMaterialExistTex(work->billboardActor, texKey, dimPlttKey, 0, size, width, height);
        MusicalItemDraw_FreeTexResource(res);
    }
    DressUpFitting_SortEntries(work, DRESS_UP_FITTING_CATEGORY_ORIGINAL, 0);
    work->carouselList = DressUpFittingItemList_Create(work->heapId, DRESS_UP_FITTING_RING_PROPS);
    work->stageList = DressUpFittingItemList_Create(work->heapId, 128);
    work->wornList = DressUpFittingItemList_Create(work->heapId, 9);
    work->returnList = DressUpFittingItemList_Create(work->heapId, 4);
    for (k = 0; k < DRESS_UP_FITTING_RING_PROPS; k++) {
        VecFx32 pos = { 0, 0, 0 };
        DressUpFittingItemNode *node =
            DressUpFittingItemNode_Create(work->heapId, work->itemSystem, &work->entries[k], &pos);

        DressUpFittingItemList_AddTail(work->carouselList, node);
        MusicalItemDraw_SetUseOffset(work->itemSystem, DressUpFittingItemNode_GetDraw(node), FALSE);
    }
    {
        VecFx32 pos = { 0, 0, 0 };
        u16 width;
        u16 height;
        u32 size;
        G3DResource *res;

        work->shadowItemId = 0;
        size = MusicalItemData_GetTexSize(MusicalItemData_GetItem(items, work->shadowItemId));
        BillboardActor_GetTexDimensions(size, &width, &height);
        res = MusicalItemDraw_LoadTexResource(work->shadowItemId);
        GFL_G3DResourceUploadTexData(res);
        work->shadowMaterial =
            BillboardActorScene_AddMaterialExistTex(work->billboardActor, GFL_G3DResourceGetTexVRAMHandle(res),
                                                    GFL_G3DResourceGetPltVRAMHandle(res), 0, size, width, height);
        work->shadowDraw =
            MusicalItemDraw_AddItemWithMaterial(work->itemSystem, work->shadowItemId, work->shadowMaterial, &pos);
        MusicalItemDraw_SetVisible(work->itemSystem, work->shadowDraw, FALSE);
        MusicalItemDraw_SetSize(work->itemSystem, work->shadowDraw, FX32_ONE, FX32_ONE);
        MusicalItemDraw_SetShadowPalette(work->itemSystem, work->shadowDraw, res);
        MusicalItemDraw_FreeTexResource(res);
    }
    work->badgeMaterial =
        BillboardActorScene_AddMaterialArcTex(work->billboardActor, ARCID_MUSICAL_SHOT, 25, 2, 0x22, 32, 32);
    for (i = 0; i < DRESS_UP_FITTING_RING_PROPS; i++) {
        VecFx32 pos = { 0, 0, 0 };
        u32 actor = BillboardActorScene_AddNewActor(work->billboardActor, work->badgeMaterial, FX32_ONE, FX32_ONE, &pos,
                                                    31, 0, 0);

        work->badgeActors[i] = actor;
        BillboardActorScene_SetActorHidden(work->billboardActor, actor, &hidden);
    }
    work->badgeFrame = 0;
    {
        MusicalSaveEquip *saved = MusicalSave_GetEquips(work->param->save);

        for (i = 0; i < 8; i++) {
            if (saved[i].pos != DRESS_UP_FITTING_EQUIP_NONE) {
                DressUpFitting_AddStageItem(work, saved[i].itemId);
            }
        }
    }
    DressUpFitting_RefreshCarouselItems(work);
    work->carouselPosition = work->entryCount * DRESS_UP_FITTING_RING_STEP - 0x8000;
    DressUpFitting_UpdateCarousel(work, 0, 0, 72, 48);
}

static void DressUpFitting_AddStageItem(DressUpFittingWork *work, u16 itemId) {
    DressUpFittingItemEntry *entry = NULL;
    DressUpFittingItemNode *node;
    VecFx32 vec;
    DressUpFittingPoint pos;
    u8 i;

    for (i = 0; i < work->entryCount; i++) {
        if (itemId == work->entries[i].itemId) {
            entry = &work->entries[i];
            break;
        }
    }
    if (entry != NULL) {
        DressUpFitting_GetRandomStagePosition(work, &pos);
        vec.x = FX32_CONST(pos.x);
        vec.y = FX32_CONST(pos.y);
        vec.z = 10 * FX32_ONE - DressUpFittingItemList_GetCount(work->stageList) * 0x400;
        node = DressUpFittingItemNode_Create(work->heapId, work->itemSystem, entry, &vec);
        DressUpFittingItemList_AddTail(work->stageList, node);
        DressUpFittingItemNode_SetPosition(node, &pos);
        MusicalItemDraw_SetSize(work->itemSystem, DressUpFittingItemNode_GetDraw(node), FX32_ONE, FX32_ONE);
        entry->used = TRUE;
    }
}

static void DressUpFitting_GetRandomStagePosition(DressUpFittingWork *work, DressUpFittingPoint *pos) {
    do {
        pos->x = GFL_RandomLCAlt(240) + 8;
        pos->y = GFL_RandomLCAlt(128) + 32;
    } while (DressUpFitting_IsInEllipse(pos->x - 128, pos->y - 80, 84, 17.0f / 23.0f) == TRUE);
}

static void DressUpFitting_FreeItems(DressUpFittingWork *work) {
    DressUpFittingItemNode *node;
    DressUpFittingItemNode *next;
    int i;

    for (node = DressUpFittingItemList_GetHead(work->carouselList); node != NULL; node = next) {
        next = DressUpFittingItemNode_GetNext(node);
        DressUpFittingItemNode_Delete(node, work->itemSystem);
    }
    for (node = DressUpFittingItemList_GetHead(work->stageList); node != NULL; node = next) {
        next = DressUpFittingItemNode_GetNext(node);
        DressUpFittingItemNode_Delete(node, work->itemSystem);
    }
    for (node = DressUpFittingItemList_GetHead(work->wornList); node != NULL; node = next) {
        next = DressUpFittingItemNode_GetNext(node);
        DressUpFittingItemNode_Delete(node, work->itemSystem);
    }
    for (node = DressUpFittingItemList_GetHead(work->returnList); node != NULL; node = next) {
        next = DressUpFittingItemNode_GetNext(node);
        DressUpFittingItemNode_Delete(node, work->itemSystem);
    }
    for (i = 0; i < DRESS_UP_FITTING_RING_PROPS; i++) {
        BillboardActorScene_ClearActorMaterial(work->billboardActor, work->badgeActors[i]);
    }
    BillboardActorScene_FreeMaterial(work->billboardActor, work->badgeMaterial);
    MusicalItemDraw_DelItem(work->itemSystem, work->shadowDraw);
    BillboardActorScene_FreeMaterial(work->billboardActor, work->shadowMaterial);
    for (i = 0; i < work->entryCount; i++) {
        BillboardActorScene_FreeMaterial(work->billboardActor, work->entries[i].material);
        BillboardActorScene_FreeMaterial(work->billboardActor, work->entries[i].dimMaterial);
    }
    DressUpFittingItemList_Free(work->carouselList);
    DressUpFittingItemList_Free(work->stageList);
    DressUpFittingItemList_Free(work->wornList);
    DressUpFittingItemList_Free(work->returnList);
    MusicalItemDraw_TermSystem(work->itemSystem);
}

static void DressUpFitting_UpdateDress(DressUpFittingWork *work) {
    if (work->autoScroll == TRUE) {
        DressUpFitting_UpdateAutoScroll(work);
    } else {
        DressUpFitting_UpdateInput(work);
        DressUpFitting_UpdateTilt(work);
    }
    DressUpFitting_UpdateShadow(work);
    work->badgeFrame++;
    if (work->badgeFrame >= 90) {
        work->badgeFrame = 0;
        DressUpFitting_UpdateCarousel(work, work->angle, 0, 72, 48);
    }
    if (work->badgeFrame == 45) {
        DressUpFitting_UpdateCarousel(work, work->angle, 0, 72, 48);
    }
}

static DressUpFittingItemNode *DressUpFitting_UpdateCarousel(DressUpFittingWork *work, u16 angle, s16 delta,
                                                             u16 radiusX, u16 radiusY) {
    static const BOOL hidden = FALSE;
    static const BOOL shown = TRUE;
    s32 i = 0;
    DressUpFittingItemNode *node = DressUpFittingItemList_GetHead(work->carouselList);
    s32 total;
    u16 tilt;
    s32 offsetX;
    s32 offsetY;
    s16 scale;

    work->carouselPosition += delta;
    if (work->carouselPosition < 0) {
        work->carouselPosition += work->entryCount * DRESS_UP_FITTING_RING_STEP;
    }
    total = work->entryCount * DRESS_UP_FITTING_RING_STEP;
    if (work->carouselPosition >= total) {
        work->carouselPosition -= total;
    }
    tilt = work->tilt;
    offsetX = (FX_SinIdx(0) - FX_SinIdx(tilt)) * 8;
    offsetY = FX_CosIdx(0) - 0x8008 - FX_CosIdx(tilt) * -8;
    if (delta > 2500 || delta < -2500) {
        if (work->soundCooldown == 0) {
            work->soundCooldown = 30;
            GFL_SoundSEPlay(SEQ_SE_MSCL_03);
        }
    }
    for (; node != NULL; node = DressUpFittingItemNode_GetNext(node), i++) {
        MusicalItemDraw *draw;
        u16 a;
        s32 x;
        s32 y;
        fx16 sin;
        fx16 cos;
        DressUpFittingItemEntry *entry;
        DressUpFittingItemEntry *nextEntry;
        VecFx32 vec;
        DressUpFittingPoint pt;
        s32 pos;
        u16 idx;

        a = (angle + (i << 16) / DRESS_UP_FITTING_RING_PROPS) % 0x10000;
        scale = 0;
        draw = DressUpFittingItemNode_GetDraw(node);
        sin = FX_SinIdx(a);
        x = sin * radiusX + 128 * FX32_ONE;
        cos = FX_CosIdx(a);
        y = cos * radiusY + 80 * FX32_ONE;
        entry = DressUpFittingItemNode_GetEntry(node);
        nextEntry = entry;
        pos = work->carouselPosition + (a + 0x8000) % 0x10000;
        while (pos < 0) {
            pos += work->entryCount * DRESS_UP_FITTING_RING_STEP;
        }
        while (pos >= work->entryCount * DRESS_UP_FITTING_RING_STEP) {
            pos -= work->entryCount * DRESS_UP_FITTING_RING_STEP;
        }
        if (work->autoScroll == FALSE || work->scrolled > (0x18000 - a) % 0x10000) {
            idx = (u16)((pos + 0x924) / DRESS_UP_FITTING_RING_STEP);
            if (idx >= work->entryCount) {
                idx -= work->entryCount;
            }
            nextEntry = work->sorted[idx];
            DressUpFittingItemNode_SetNextEntry(node, nextEntry);
            if (entry->itemId != nextEntry->itemId && node == work->heldNode) {
                work->heldNode = NULL;
            }
        }
        if (a >= 0x8000) {
            a = 0x10000 - a;
        }
        pt.x = FX_FX32_TO_F32(x);
        pt.y = FX_FX32_TO_F32(y);
        vec.x = x + offsetX;
        vec.y = y + offsetY;
        // The cast keeps the two constants apart, as the original has them
        vec.z = (fx32)(0x8000 - a) + 0x14000;
        MusicalItemDraw_SetPosition(work->itemSystem, draw, &vec);
        MusicalItemDraw_SetRotation(work->itemSystem, draw, tilt);
        DressUpFittingItemNode_SetPosition(node, &pt);
        if (a < DRESS_UP_FITTING_SCALE_ANGLES[0]) {
            scale = FX32_ONE;
            MusicalItemDraw_SetSize(work->itemSystem, draw, FX32_ONE, FX32_ONE);
            MusicalItemDraw_SetVisible(work->itemSystem, draw, TRUE);
            DressUpFittingItemNode_SetScale(node, FX32_ONE);
        } else if (a < DRESS_UP_FITTING_SCALE_ANGLES[1]) {
            scale = ((u16)(DRESS_UP_FITTING_SCALE_ANGLES[1] - a) << 11) / 0x2e00 + 0x800;
            MusicalItemDraw_SetSize(work->itemSystem, draw, scale, scale);
            MusicalItemDraw_SetVisible(work->itemSystem, draw, TRUE);
            DressUpFittingItemNode_SetScale(node, scale);
        } else if (a < DRESS_UP_FITTING_SCALE_ANGLES[2]) {
            scale = ((u16)(DRESS_UP_FITTING_SCALE_ANGLES[2] - a) << 11) / 0xae0;
            MusicalItemDraw_SetSize(work->itemSystem, draw, scale, scale);
            MusicalItemDraw_SetVisible(work->itemSystem, draw, TRUE);
            DressUpFittingItemNode_SetScale(node, scale);
        } else {
            MusicalItemDraw_SetVisible(work->itemSystem, draw, FALSE);
            DressUpFittingItemNode_SetScale(node, 0);
            scale = 0;
        }
        // The original compares the frame as a signed number here
        if (nextEntry->isNew == TRUE && (s32)work->badgeFrame < 45) {
            VecFx32 badgePosition;

            badgePosition.x = vec.x / 16;
            badgePosition.y = (192 * FX32_ONE - (vec.y + 0x8000)) / 16;
            badgePosition.z = vec.z + 192 * FX32_ONE / 512;
            BillboardActorScene_SetActorPosition(work->billboardActor, work->badgeActors[i], &badgePosition);
            BillboardActorScene_SetActorScale(work->billboardActor, work->badgeActors[i], &scale, &scale);
            BillboardActorScene_SetActorHidden(work->billboardActor, work->badgeActors[i], &shown);
        } else {
            BillboardActorScene_SetActorHidden(work->billboardActor, work->badgeActors[i], &hidden);
        }
    }
    return DressUpFittingItemList_GetHead(work->carouselList);
}

static void DressUpFitting_RefreshCarouselItems(DressUpFittingWork *work) {
    DressUpFittingItemNode *node;

    for (node = DressUpFittingItemList_GetHead(work->carouselList); node != NULL;
         node = DressUpFittingItemNode_GetNext(node)) {
        DressUpFittingItemEntry *entry = DressUpFittingItemNode_GetEntry(node);
        MusicalItemDraw *draw = DressUpFittingItemNode_GetDraw(node);

        if (entry->used == TRUE) {
            MusicalItemDraw_ChangeItem(work->itemSystem, draw, entry->itemId, entry->dimMaterial);
        } else {
            MusicalItemDraw_ChangeItem(work->itemSystem, draw, entry->itemId, entry->material);
        }
    }
}

static void DressUpFitting_UpdateInput(DressUpFittingWork *work) {
    // The speed under which a spin stops
    static const u16 spinStopSpeed = 128;
    BOOL ringDragged = FALSE;
    BOOL selected = FALSE;
    BOOL picked = FALSE;

    if (work->demo == FALSE) {
        work->touchStart = GFL_HIDIsTouchPressed();
        work->touching = GFL_HIDGetTouchHeldPoint(&work->touchX, &work->touchY);
    }
    if (work->touchStart != FALSE || work->touching != FALSE) {
        if (work->touchY > 176) {
            work->touchY = 176;
        }
        if (work->touchY < 16) {
            work->touchY = 16;
        }
        if (work->holdState == DRESS_UP_FITTING_HOLD_PULLED && work->heldNode != NULL) {
            DressUpFitting_UpdateHeldItem(work, TRUE);
        } else if (work->touchStart == TRUE) {
            picked = DressUpFitting_PickFromList(work, work->wornList, 3);
            if (picked == TRUE) {
                DressUpFittingItemList_Remove(work->wornList, work->heldNode);
                DressUpFittingItemList_AddTail(work->stageList, work->heldNode);
                DressUpFitting_UpdateHeldItem(work, FALSE);
            } else {
                selected = DressUpFitting_SelectCategory(work);
            }
        }
        if (picked == FALSE && selected == FALSE) {
            if ((work->heldNode == NULL && work->touchStart == TRUE) || work->holdState == DRESS_UP_FITTING_HOLD_RING) {
                s16 dy = work->touchY - 80;
                s16 dx = work->touchX - 128;
                BOOL inner = DressUpFitting_IsInEllipse(dx, dy, 28, 7.0f / 13.0f);
                BOOL outer = DressUpFitting_IsInEllipse(dx, dy, 68, 17.0f / 23.0f);

                if (inner == FALSE && outer == TRUE) {
                    ringDragged = TRUE;
                    DressUpFitting_UpdateCarouselDrag(work, dx, dy);
                } else if ((inner == FALSE && outer == FALSE) || (inner == TRUE && outer == TRUE)) {
                    if (DressUpFittingItemList_IsFull(work->stageList) == FALSE &&
                        work->holdState == DRESS_UP_FITTING_HOLD_RING && work->heldNode != NULL &&
                        MATH_ABS(work->angleSpeed) < 364) {
                        DressUpFitting_PullOffCopy(work);
                    }
                }
                if (ringDragged == FALSE && work->touchStart == TRUE) {
                    DressUpFitting_PickFromList(work, work->stageList, 2);
                }
            }
        }
        if (work->touchStart != FALSE && work->heldNode == NULL && work->touchY > 160 && work->touchX > 96 &&
            work->touchX < 160) {
            work->state = DRESS_UP_FITTING_STATE_CONFIRM_IN;
            work->transition = 0;
            GFL_SoundSEPlay(SEQ_SE_MSCL_01);
            DressUpFitting_ShowTouchEffect(work);
        }
    } else {
        s16 dy = work->previousTouchY - 80;
        s16 dx = work->previousTouchX - 128;
        BOOL inner = DressUpFitting_IsInEllipse(dx, dy, 28, 7.0f / 13.0f);
        BOOL outer = DressUpFitting_IsInEllipse(dx, dy, 68, 17.0f / 23.0f);

        if (work->holdState == DRESS_UP_FITTING_HOLD_PULLED && work->heldNode != NULL) {
            if (work->hoverPosition != DRESS_UP_FITTING_EQUIP_NONE) {
                DressUpFitting_WearItem(work);
            } else if (inner == FALSE && outer == TRUE) {
                DressUpFitting_StartReturn(work, FALSE);
            } else if (inner == TRUE) {
                DressUpFitting_ReleaseHeld(work);
            } else {
                DressUpFitting_RaiseHeldItem(work);
            }
        }
        work->dragging = FALSE;
        work->heldNode = NULL;
        work->holdState = DRESS_UP_FITTING_HOLD_NONE;
        work->holdKind = DRESS_UP_FITTING_FROM_NONE;
        work->hoverPosition = DRESS_UP_FITTING_EQUIP_NONE;
    }
    if (work->angleSpeed != 0 && ringDragged == FALSE) {
        s32 angle = work->angle + 0x10000 - work->angleSpeed;

        if (angle < 0) {
            angle += 0x10000;
        }
        if (angle >= 0x10000) {
            angle -= 0x10000;
        }
        work->angle = angle;
        DressUpFitting_UpdateCarousel(work, work->angle, work->angleSpeed, 72, 48);
        if (work->angleSpeed > spinStopSpeed || work->angleSpeed < -spinStopSpeed) {
            work->angleSpeed *= 0.75f;
        } else {
            work->angleSpeed = 0;
        }
    }
    work->previousTouchX = work->touchX;
    work->previousTouchY = work->touchY;
}

static void DressUpFitting_UpdateCarouselDrag(DressUpFittingWork *work, s16 x, s16 y) {
    // The tilt change per frame while dragging; the original's table has a second, unused entry
    static const u16 tiltSteps[2] = { 0x100, 0 };
    // The smallest turn of a drag that moves the ring
    static const u16 dragMinTurn = 227;
    s32 delta = GFL_MathArcAngle(work->previousTouchX, work->previousTouchY * 72 / 48, work->touchX,
                                 work->touchY * 72 / 48, 128, 80, 72);

    work->dragAccum += MATH_ABS(delta);
    if (work->touchStart == TRUE || work->dragAccum >= 0x71c) {
        DressUpFittingItemNode *node = DressUpFittingItemList_GetHead(work->carouselList);
        BOOL hit = FALSE;

        if (work->touchStart == TRUE) {
            work->angleSpeed = 0;
        }
        work->dragAccum = 0;
        work->heldNode = NULL;
        while (node != NULL) {
            DressUpFittingItemEntry *entry = DressUpFittingItemNode_GetEntry(node);

            if (DressUpFittingItemNode_IsAtPoint(node, work->touchX, work->touchY) == TRUE) {
                hit = TRUE;
                if (entry->used == FALSE) {
                    work->heldNode = node;
                    work->holdState = DRESS_UP_FITTING_HOLD_RING;
                    node = NULL;
                }
            }
            if (work->heldNode == NULL) {
                node = DressUpFittingItemNode_GetNext(node);
            }
        }
        if (work->touchStart == TRUE && hit == TRUE && work->heldNode == NULL) {
            work->holdState = DRESS_UP_FITTING_HOLD_RING;
            GFL_SoundSEPlay(SEQ_SE_BEEP);
        }
    }
    if (work->dragging == TRUE) {
        if (MATH_ABS(delta) > dragMinTurn && MATH_ABS(delta) < 0x4000) {
            s32 angle = work->angle + 0x10000 - delta;

            if (angle < 0) {
                angle += 0x10000;
            }
            if (angle >= 0x10000) {
                angle -= 0x10000;
            }
            work->angle = angle;
            DressUpFitting_UpdateCarousel(work, work->angle, delta, 72, 48);
            if (delta >= 0 && work->angleSpeed > 0 && delta < work->angleSpeed) {
                work->angleSpeed = (work->angleSpeed + delta) / 2;
            } else if (delta <= 0 && work->angleSpeed < 0 && delta > work->angleSpeed) {
                work->angleSpeed = (work->angleSpeed + delta) / 2;
            } else {
                work->angleSpeed = delta;
            }
            if ((work->angleSpeed > 0 && work->tilt > 0) || (work->angleSpeed < 0 && work->tilt < 0)) {
                work->tilt = 0;
            } else if (work->angleSpeed > 0 && work->tilt > -0x3000) {
                if (work->angleSpeed * 15 > work->tilt * -10) {
                    work->tilt -= tiltSteps[0];
                }
            } else if (work->angleSpeed < 0 && work->tilt < 0x3000) {
                if (work->angleSpeed * -15 > work->tilt * 10) {
                    work->tilt += tiltSteps[0];
                }
            }
        } else {
            work->angleSpeed = 0;
        }
    }
    work->dragging = TRUE;
}

static BOOL DressUpFitting_PickFromList(DressUpFittingWork *work, DressUpFittingItemList *list, s32 kind) {
    DressUpFittingItemNode *node;

    for (node = DressUpFittingItemList_GetHead(list); node != NULL; node = DressUpFittingItemNode_GetNext(node)) {
        if (DressUpFittingItemNode_IsAtPoint(node, work->touchX, work->touchY) == TRUE) {
            DressUpFittingPoint *pos = DressUpFittingItemNode_GetPosition(node);

            work->holdState = DRESS_UP_FITTING_HOLD_PULLED;
            work->heldNode = node;
            GFL_SoundSEPlay(SEQ_SE_MSCL_02);
            work->holdKind = kind;
            work->holdOrigin.x = pos->x;
            work->holdOrigin.y = pos->y;
            return TRUE;
        }
    }
    return FALSE;
}

static void DressUpFitting_UpdateHeldItem(DressUpFittingWork *work, BOOL playSound) {
    u16 distance = 12;
    VecFx32 vec = { 0, 0, FX32_CONST(70) };
    MusicalItemDraw *draw;
    s32 oldHover = work->hoverPosition;
    DressUpFittingPoint target;
    DressUpFittingPoint touch;
    u16 rotation = 0;
    s16 scaleX;
    s16 scaleY;

    draw = DressUpFittingItemNode_GetDraw(work->heldNode);
    touch.x = work->touchX - 128;
    touch.y = work->touchY - 112;
    work->hoverPosition = DressUpFitting_FindNearestEquipPosition(work, draw, &touch.x, &distance);
    if (work->hoverPosition != DRESS_UP_FITTING_EQUIP_NONE) {
        MusicalPokemonDrawEquipPosition *equip =
            MusicalPokemonDraw_GetEquipPosition(work->pokemon, work->hoverPosition);

        target.x = (s32)FX_FX32_TO_F32(equip->info.pos.x + equip->info.offset.x) + 128;
        target.y = (s32)FX_FX32_TO_F32(equip->info.pos.y + equip->info.offset.y) + 96;
        rotation = equip->info.cellRotation;
        MusicalItemDraw_SetUseOffset(work->itemSystem, draw, TRUE);
        if (MusicalItemDraw_UsesLowerDrawDepth(draw) == TRUE) {
            vec.z = 26 * FX32_ONE;
        }
        if (DressUpFitting_HasWornInCategory(work, work->hoverPosition) == FALSE) {
            work->holdKind = DRESS_UP_FITTING_FROM_POKEMON;
            work->holdOrigin.x = target.x;
            work->holdOrigin.y = target.y;
        }
        DressUpFittingItemNode_SetEquipPosition(work->heldNode, work->hoverPosition);
        if (oldHover != work->hoverPosition && playSound == TRUE) {
            GFL_SoundSEPlay(SEQ_SE_MSCL_06);
        }
    } else {
        work->hoverPosition = DRESS_UP_FITTING_EQUIP_NONE;
        target.x = work->touchX;
        target.y = work->touchY;
        MusicalItemDraw_SetUseOffset(work->itemSystem, draw, FALSE);
    }
    vec.x = FX32_CONST(target.x);
    vec.y = FX32_CONST(target.y);
    MusicalItemDraw_SetPosition(work->itemSystem, draw, &vec);
    DressUpFittingItemNode_SetPosition(work->heldNode, &target);
    MusicalItemDraw_SetRotation(work->itemSystem, DressUpFittingItemNode_GetDraw(work->heldNode), rotation);
    MusicalItemDraw_GetSize(work->itemSystem, draw, &scaleX, &scaleY);
    if (scaleX < FX32_ONE || scaleY < FX32_ONE) {
        scaleX += 0x19a;
        scaleY += 0x19a;
        if (scaleX > FX32_ONE) {
            scaleX = FX32_ONE;
        }
        if (scaleY > FX32_ONE) {
            scaleY = FX32_ONE;
        }
        MusicalItemDraw_SetSize(work->itemSystem, draw, scaleX, scaleY);
    }
}

static void DressUpFitting_PullOffCopy(DressUpFittingWork *work) {
    VecFx32 vec = { 0, 0, FX32_CONST(70) };
    DressUpFittingItemEntry *entry = DressUpFittingItemNode_GetEntry(work->heldNode);
    DressUpFittingPoint touch;
    DressUpFittingItemNode *node;
    MusicalItemDraw *srcDraw;
    MusicalItemDraw *newDraw;
    s16 size[2];
    DressUpFittingPoint *origin;

    touch.x = work->touchX;
    touch.y = work->touchY;
    vec.x = FX32_CONST(work->touchX);
    vec.y = FX32_CONST(work->touchY);
    node = DressUpFittingItemNode_Create(work->heapId, work->itemSystem, entry, &vec);
    DressUpFittingItemList_AddTail(work->stageList, node);
    DressUpFittingItemNode_SetPosition(node, &touch);
    srcDraw = DressUpFittingItemNode_GetDraw(work->heldNode);
    newDraw = DressUpFittingItemNode_GetDraw(node);
    MusicalItemDraw_GetSize(work->itemSystem, srcDraw, &size[1], &size[0]);
    MusicalItemDraw_SetSize(work->itemSystem, newDraw, size[1], size[0]);
    MusicalItemDraw_SetUseOffset(work->itemSystem, newDraw, FALSE);
    origin = DressUpFittingItemNode_GetPosition(work->heldNode);
    work->holdKind = DRESS_UP_FITTING_FROM_RING;
    work->holdOrigin.x = origin->x;
    work->holdOrigin.y = origin->y;
    work->holdState = DRESS_UP_FITTING_HOLD_PULLED;
    work->heldNode = node;
    work->holdKind = DRESS_UP_FITTING_FROM_RING;
    entry->used = TRUE;
    DressUpFitting_RefreshCarouselItems(work);
    GFL_SoundSEPlay(SEQ_SE_MSCL_04);
}

static void DressUpFitting_RaiseHeldItem(DressUpFittingWork *work) {
    s32 z = 10 * FX32_ONE;
    MusicalItemDraw *draw = DressUpFittingItemNode_GetDraw(work->heldNode);
    DressUpFittingItemNode *node;
    VecFx32 pos;

    DressUpFittingItemList_Remove(work->stageList, work->heldNode);
    DressUpFittingItemList_AddHead(work->stageList, work->heldNode);
    MusicalItemDraw_SetSize(work->itemSystem, draw, FX32_ONE, FX32_ONE);
    for (node = DressUpFittingItemList_GetHead(work->stageList); node != NULL;
         node = DressUpFittingItemNode_GetNext(node)) {
        MusicalItemDraw *nodeDraw = DressUpFittingItemNode_GetDraw(node);

        MusicalItemDraw_GetPosition(work->itemSystem, nodeDraw, &pos);
        pos.z = z;
        MusicalItemDraw_SetPosition(work->itemSystem, nodeDraw, &pos);
        z -= FX32_ONE / 4;
    }
}

static void DressUpFitting_StartReturn(DressUpFittingWork *work, BOOL unused) {
    DressUpFittingPoint touch;
    DressUpFittingItemEntry *entry;
    DressUpFittingItemNode *node;
    DressUpFittingItemNode *found;
    MusicalItemDraw *draw;

    DressUpFittingItemNode_GetDraw(work->heldNode);
    draw = DressUpFittingItemNode_GetDraw(work->heldNode);
    entry = DressUpFittingItemNode_GetEntry(work->heldNode);
    DressUpFittingItemList_Remove(work->stageList, work->heldNode);
    DressUpFittingItemList_AddHead(work->returnList, work->heldNode);
    VecFx32 vec = { 0, 0, FX32_CONST(70) };

    touch.x = work->touchX;
    touch.y = work->touchY;
    vec.x = FX32_CONST(work->holdOrigin.x);
    vec.y = FX32_CONST(work->holdOrigin.y);
    DressUpFittingItemNode_SetOrigin(work->heldNode, &touch);
    MusicalItemDraw_SetPosition(work->itemSystem, draw, &vec);
    MusicalItemDraw_SetSize(work->itemSystem, draw, FX32_ONE, FX32_ONE);
    DressUpFittingItemNode_SetScale(work->heldNode, FX32_ONE);
    found = NULL;
    for (node = DressUpFittingItemList_GetHead(work->carouselList); node != NULL && found == NULL;
         node = DressUpFittingItemNode_GetNext(node)) {
        DressUpFittingItemEntry *nodeEntry = DressUpFittingItemNode_GetEntry(node);

        if (nodeEntry->itemId == entry->itemId) {
            found = node;
        }
    }
    if (found != NULL) {
        DressUpFittingItemNode_SetPosition(work->heldNode, DressUpFittingItemNode_GetPosition(found));
        DressUpFittingItemNode_SetBaseScale(work->heldNode, DressUpFittingItemNode_GetScale(found));
    } else {
        DressUpFittingPoint shelf = { 128, 32 };

        DressUpFittingItemNode_SetPosition(work->heldNode, &shelf);
        DressUpFittingItemNode_SetBaseScale(work->heldNode, 0);
    }
    DressUpFittingItemNode_SetFrames(work->heldNode, 10);
    entry->used = FALSE;
    DressUpFitting_RefreshCarouselItems(work);
    GFL_SoundSEPlay(SEQ_SE_MSCL_05);
}

// Sets how deep a worn prop is drawn: its layer, and its place among the worn props
static inline void DressUpFitting_SetWornDepth(VecFx32 *pos, s32 z, s32 layer) {
    pos->z = z + (layer << 10);
}

static void DressUpFitting_WearItem(DressUpFittingWork *work) {
    MusicalItemDraw *heldDraw;
    DressUpFittingItemNode *node;
    s32 z;

    DressUpFittingItemNode_GetDraw(work->heldNode);
    heldDraw = DressUpFittingItemNode_GetDraw(work->heldNode);
    if (DressUpFitting_HasWornInCategory(work, work->hoverPosition) == TRUE) {
        s32 category = MusicalItemData_GetPositionGroup(work->hoverPosition);
        DressUpFittingItemNode *other;

        for (other = DressUpFittingItemList_GetHead(work->wornList); other != NULL;
             other = DressUpFittingItemNode_GetNext(other)) {
            if (category == MusicalItemData_GetPositionGroup(DressUpFittingItemNode_GetEquipPosition(other))) {
                break;
            }
        }
        if (other != NULL) {
            VecFx32 vec = { 0, 0, FX32_CONST(70) };
            MusicalItemDraw *otherDraw = DressUpFittingItemNode_GetDraw(other);
            DressUpFittingPoint pt;
            s32 offset[2];
            DressUpFittingPoint *previousPosition;
            VecFx32 nodePosition;

            MusicalItemDraw_GetItemOffset(otherDraw, offset);
            DressUpFitting_GetRandomStagePosition(work, &pt);
            pt.x += offset[0];
            pt.y += offset[1];
            DressUpFittingItemList_Remove(work->wornList, other);
            DressUpFittingItemList_AddHead(work->stageList, other);
            previousPosition = DressUpFittingItemNode_GetPosition(other);
            vec.x = FX32_CONST(pt.x);
            vec.y = FX32_CONST(pt.y);
            DressUpFittingItemNode_SetOrigin(other, previousPosition);
            MusicalItemDraw_SetPosition(work->itemSystem, otherDraw, &vec);
            MusicalItemDraw_SetRotation(work->itemSystem, otherDraw, 0);
            DressUpFittingItemNode_SetPosition(other, &pt);
            DressUpFittingItemNode_SetFrames(other, 10);
            z = 0;
            for (node = DressUpFittingItemList_GetHead(work->stageList); node != NULL;
                 node = DressUpFittingItemNode_GetNext(node)) {
                MusicalItemDraw *nodeDraw = DressUpFittingItemNode_GetDraw(node);

                MusicalItemDraw_GetPosition(work->itemSystem, nodeDraw, &nodePosition);
                nodePosition.z = z;
                MusicalItemDraw_SetPosition(work->itemSystem, nodeDraw, &nodePosition);
                z -= FX32_ONE / 4;
            }
        }
    }
    DressUpFittingItemList_Remove(work->stageList, work->heldNode);
    DressUpFittingItemList_AddHead(work->wornList, work->heldNode);
    MusicalItemDraw_SetSize(work->itemSystem, heldDraw, FX32_ONE, FX32_ONE);
    DressUpFittingItemNode_SetEquipPosition(work->heldNode, work->hoverPosition);
    for (node = DressUpFittingItemList_GetHead(work->wornList), z = 0; node != NULL;
         node = DressUpFittingItemNode_GetNext(node)) {
        MusicalItemDraw *nodeDraw = DressUpFittingItemNode_GetDraw(node);
        VecFx32 nodePosition;

        MusicalItemDraw_GetPosition(work->itemSystem, nodeDraw, &nodePosition);
        if (MusicalItemDraw_UsesLowerDrawDepth(nodeDraw) == TRUE) {
            DressUpFitting_SetWornDepth(&nodePosition, z, 0x66);
        } else if (DressUpFittingItemNode_GetEquipPosition(node) == 7 ||
                   DressUpFittingItemNode_GetEquipPosition(node) == 8) {
            DressUpFitting_SetWornDepth(&nodePosition, z, 0xde);
        } else {
            DressUpFitting_SetWornDepth(&nodePosition, z, 0xca);
        }
        MusicalItemDraw_SetPosition(work->itemSystem, nodeDraw, &nodePosition);
        z -= FX32_ONE / 4;
    }
}

static void DressUpFitting_ReleaseHeld(DressUpFittingWork *work) {
    if (work->holdKind == DRESS_UP_FITTING_FROM_STAGE) {
        VecFx32 vec = { 0, 0, FX32_CONST(70) };
        MusicalItemDraw *draw = DressUpFittingItemNode_GetDraw(work->heldNode);
        DressUpFittingPoint touch;

        touch.x = work->touchX;
        touch.y = work->touchY;
        vec.x = FX32_CONST(work->holdOrigin.x);
        vec.y = FX32_CONST(work->holdOrigin.y);
        DressUpFittingItemNode_SetOrigin(work->heldNode, &touch);
        MusicalItemDraw_SetPosition(work->itemSystem, draw, &vec);
        DressUpFittingItemNode_SetPosition(work->heldNode, &work->holdOrigin);
        DressUpFittingItemNode_SetFrames(work->heldNode, 10);
        DressUpFitting_RaiseHeldItem(work);
    } else if (work->holdKind == DRESS_UP_FITTING_FROM_POKEMON) {
        VecFx32 vec;
        MusicalItemDraw *draw = DressUpFittingItemNode_GetDraw(work->heldNode);
        s32 pos = DressUpFittingItemNode_GetEquipPosition(work->heldNode);
        MusicalPokemonDrawEquipPosition *equip = MusicalPokemonDraw_GetEquipPosition(work->pokemon, pos);
        DressUpFittingPoint touch;
        DressUpFittingPoint target;
        u16 rotation;
        s32 base;

        target.x = (s32)FX_FX32_TO_F32(equip->info.pos.x + equip->info.offset.x) + 128;
        target.y = (s32)FX_FX32_TO_F32(equip->info.pos.y + equip->info.offset.y) + 96;
        vec.x = FX32_CONST(target.x);
        vec.y = FX32_CONST(target.y);
        if (MusicalItemDraw_UsesLowerDrawDepth(draw) == TRUE) {
            base = 0x66;
        } else if (DressUpFittingItemNode_GetEquipPosition(work->heldNode) == 7 ||
                   DressUpFittingItemNode_GetEquipPosition(work->heldNode) == 8) {
            base = 0xde;
        } else {
            base = 0xca;
        }
        vec.z = base << 10;
        rotation = equip->info.cellRotation;
        MusicalItemDraw_SetUseOffset(work->itemSystem, draw, TRUE);
        MusicalItemDraw_SetPosition(work->itemSystem, draw, &vec);
        MusicalItemDraw_SetRotation(work->itemSystem, DressUpFittingItemNode_GetDraw(work->heldNode), rotation);
        DressUpFittingItemNode_SetPosition(work->heldNode, &target);
        touch.x = work->touchX;
        touch.y = work->touchY;
        DressUpFittingItemNode_SetOrigin(work->heldNode, &touch);
        DressUpFittingItemNode_SetFrames(work->heldNode, 10);
        work->hoverPosition = pos;
        DressUpFitting_WearItem(work);
        work->hoverPosition = DRESS_UP_FITTING_EQUIP_NONE;
    } else if (work->holdKind == DRESS_UP_FITTING_FROM_RING) {
        MusicalItemDraw *draw;
        DressUpFittingPoint touch;

        DressUpFittingItemNode_GetOrigin(work->heldNode);
        VecFx32 vec = { 0, 0, FX32_CONST(70) };
        draw = DressUpFittingItemNode_GetDraw(work->heldNode);
        DressUpFittingItemNode_SetPosition(work->heldNode, &work->holdOrigin);
        DressUpFittingItemNode_SetFrames(work->heldNode, 10);
        touch.x = work->touchX;
        touch.y = work->touchY;
        vec.x = FX32_CONST(work->holdOrigin.x);
        vec.y = FX32_CONST(work->holdOrigin.y);
        DressUpFittingItemNode_SetOrigin(work->heldNode, &touch);
        MusicalItemDraw_SetPosition(work->itemSystem, draw, &vec);
        DressUpFitting_StartReturn(work, TRUE);
    } else {
        DressUpFitting_StartReturn(work, FALSE);
    }
}

static BOOL DressUpFitting_SelectCategory(DressUpFittingWork *work) {
    u16 distance = 16;
    s32 touch[2];
    u16 index;
    s32 category = 0;
    s32 pos;

    index = DressUpFitting_GetRingIndex(work, 0x19249);
    touch[0] = work->touchX - 128;
    touch[1] = work->touchY - 112;
    pos = DressUpFitting_FindNearestEquipPosition(work, NULL, touch, &distance);
    if (pos != DRESS_UP_FITTING_EQUIP_NONE) {
        category = MusicalItemData_GetPositionGroup(pos);
        if (category == DRESS_UP_FITTING_CATEGORY_ARM_2) {
            category = DRESS_UP_FITTING_CATEGORY_ARM;
        }
        if (category == work->category) {
            DressUpFitting_SortEntries(work, DRESS_UP_FITTING_CATEGORY_ORIGINAL, index);
            work->category = DRESS_UP_FITTING_CATEGORY_ORIGINAL;
        } else {
            DressUpFitting_SortEntries(work, category, index);
            work->category = category;
        }
        DressUpFitting_PrintCategory(work, work->category);
        work->autoScroll = TRUE;
        work->scrolled = 0;
        work->scrollTarget = work->angle % DRESS_UP_FITTING_RING_STEP + 0x10000;
        if (work->scrollTarget >= 0x10000 && work->scrollTarget <= 0x10002) {
            work->scrollTarget += DRESS_UP_FITTING_RING_STEP;
        }
        DressUpFitting_UpdateCarousel(work, work->angle, 0, 72, 48);
        GFL_SoundSEPlay(SEQ_SE_MSCL_07);
        return TRUE;
    }
    return category;
}

static void DressUpFitting_UpdateAutoScroll(DressUpFittingWork *work) {
    u32 diff = work->scrollTarget - work->scrolled;
    u32 step = diff / 10;

    if (step < 0x100) {
        if (diff < 0x100) {
            step = diff;
            work->autoScroll = FALSE;
        } else {
            step = 0x100;
        }
    }
    if (diff > FX32_ONE) {
        work->tilt -= FX32_ONE / 8;
        if (work->tilt < -0x3000) {
            work->tilt = -0x3000;
        }
    } else {
        DressUpFitting_UpdateTilt(work);
    }
    work->scrolled += step;
    work->angle -= step;
    DressUpFitting_UpdateCarousel(work, work->angle, step, 72, 48);
}

static void DressUpFitting_UpdateTilt(DressUpFittingWork *work) {
    if (MATH_ABS(work->angleSpeed) < 0x30) {
        if (work->tilt != 0 || work->tiltSpeed != 0) {
            work->tilt += work->tiltSpeed;
            if (work->tilt > 0) {
                if (work->tiltSpeed > 0) {
                    work->tiltSpeed -= 0x80;
                } else {
                    work->tiltSpeed -= 0x2a;
                }
            } else if (work->tilt < 0) {
                if (work->tiltSpeed < 0) {
                    work->tiltSpeed += 0x80;
                } else {
                    work->tiltSpeed += 0x2a;
                }
            }
            if (MATH_ABS(work->tilt) < 0x200 && MATH_ABS(work->tiltSpeed) < 0x200) {
                work->tiltSpeed = 0;
                work->tilt = 0;
            }
            DressUpFitting_UpdateCarousel(work, work->angle, 0, 72, 48);
        }
    }
}

static BOOL DressUpFitting_HasWornInCategory(DressUpFittingWork *work, s32 pos) {
    s32 category = MusicalItemData_GetPositionGroup(pos);
    DressUpFittingItemNode *node;

    for (node = DressUpFittingItemList_GetHead(work->wornList); node != NULL;
         node = DressUpFittingItemNode_GetNext(node)) {
        if (category == MusicalItemData_GetPositionGroup(DressUpFittingItemNode_GetEquipPosition(node))) {
            return TRUE;
        }
    }
    return FALSE;
}

static s32 DressUpFitting_FindNearestEquipPosition(DressUpFittingWork *work, MusicalItemDraw *draw, const s32 *pos,
                                                   u16 *distance) {
    u16 best = *distance * *distance;
    DressUpFittingEquipPosition result = DRESS_UP_FITTING_EQUIP_NONE;
    DressUpFittingEquipPosition i;

    for (i = DRESS_UP_FITTING_EQUIP_FIRST; i < DRESS_UP_FITTING_EQUIP_MAX; i++) {
        BOOL canEquip;
        MusicalPokemonDrawEquipPosition *equip;

        if (draw == NULL) {
            canEquip = TRUE;
        } else {
            canEquip = MusicalItemDraw_CanEquipPosition(draw, i);
        }
        equip = MusicalPokemonDraw_GetEquipPosition(work->pokemon, i);
        if (equip->valid == TRUE && canEquip == TRUE) {
            // The position's screen coordinates (+128, +96), relative to the touch origin the callers subtract
            // (128, 112). The folded +0 is the original's `adds r0, r0, #0`
            s32 x = (s32)FX_FX32_TO_F32(equip->info.pos.x + equip->info.offset.x) + 128 - 128;
            s32 y = (s32)FX_FX32_TO_F32(equip->info.pos.y + equip->info.offset.y) + 96 - 112;
            s32 dx = pos[0] - x;
            s32 dy = pos[1] - y;
            s32 d = dx * dx + dy * dy;

            if (d < best) {
                best = d;
                result = i;
            }
        }
    }
    *distance = best;
    return result;
}

// Where a prop that moves from origin to pos is when it has the given number of its ten frames left
static inline void DressUpFitting_GetMovePosition(VecFx32 *vec, DressUpFittingPoint *origin, DressUpFittingPoint *pos,
                                                  u16 frames) {
    s32 oy;
    s32 t;
    s32 ox;
    s32 d;

    t = 10 - frames;
    ox = origin->x;
    d = pos->x - ox;
    vec->x = FX32_CONST(ox + d * t / 10);
    oy = origin->y;
    d = pos->y - oy;
    vec->y = FX32_CONST(oy + d * t / 10);
}

static void DressUpFitting_UpdateReturning(DressUpFittingWork *work) {
    DressUpFittingItemNode *node;
    u16 frames;
    DressUpFittingItemNode *cur;
    MusicalItemDraw *draw;
    DressUpFittingPoint *origin;
    DressUpFittingPoint *pos;
    s16 baseScale;
    BOOL secondList;
    u16 next;
    DressUpFittingPoint *from;

    node = DressUpFittingItemList_GetHead(work->returnList);
    while (node != NULL) {
        cur = node;
        draw = DressUpFittingItemNode_GetDraw(node);
        frames = DressUpFittingItemNode_GetFrames(node);
        origin = DressUpFittingItemNode_GetOrigin(node);
        pos = DressUpFittingItemNode_GetPosition(node);
        baseScale = DressUpFittingItemNode_GetBaseScale(node);
        node = DressUpFittingItemNode_GetNext(node);
        frames--;
        if (frames != 0) {
            s16 scale = baseScale + (FX32_ONE - baseScale) * frames / 10;
            VecFx32 vec;

            MusicalItemDraw_SetSize(work->itemSystem, draw, scale, scale);
            MusicalItemDraw_GetPosition(work->itemSystem, draw, &vec);
            DressUpFitting_GetMovePosition(&vec, origin, pos, (s32)frames);
            vec.z = FX32_CONST(70);
            MusicalItemDraw_SetPosition(work->itemSystem, draw, &vec);
            DressUpFittingItemNode_SetFrames(cur, frames);
        } else {
            DressUpFittingItemList_Remove(work->returnList, cur);
            DressUpFittingItemNode_Delete(cur, work->itemSystem);
        }
    }
    secondList = FALSE;
    node = DressUpFittingItemList_GetHead(work->stageList);
    if (node == NULL) {
        secondList = TRUE;
        node = DressUpFittingItemList_GetHead(work->wornList);
    }
    while (node != NULL) {
        frames = DressUpFittingItemNode_GetFrames(node);
        if (frames != 0) {
            draw = DressUpFittingItemNode_GetDraw(node);
            from = DressUpFittingItemNode_GetOrigin(node);
            pos = DressUpFittingItemNode_GetPosition(node);
            next = frames - 1;
            if (next != 0) {
                VecFx32 vec;

                MusicalItemDraw_GetPosition(work->itemSystem, draw, &vec);
                DressUpFitting_GetMovePosition(&vec, from, pos, next);
                MusicalItemDraw_SetPosition(work->itemSystem, draw, &vec);
            } else {
                VecFx32 vec;

                MusicalItemDraw_GetPosition(work->itemSystem, draw, &vec);
                vec.x = FX32_CONST(pos->x);
                vec.y = FX32_CONST(pos->y);
                MusicalItemDraw_SetPosition(work->itemSystem, draw, &vec);
                DressUpFittingItemNode_SetOrigin(node, pos);
            }
            DressUpFittingItemNode_SetFrames(node, next);
        }
        node = DressUpFittingItemNode_GetNext(node);
        if (node == NULL && secondList == FALSE) {
            secondList = TRUE;
            node = DressUpFittingItemList_GetHead(work->wornList);
        }
    }
}

static void DressUpFitting_UpdateShadow(DressUpFittingWork *work) {
    if (work->heldNode == NULL) {
        MusicalItemDraw_SetVisible(work->itemSystem, work->shadowDraw, FALSE);
        return;
    }
    if (work->shadowItemId == DressUpFittingItemNode_GetEntry(work->heldNode)->itemId) {
        MusicalItemDraw_SetVisible(work->itemSystem, work->shadowDraw, TRUE);
        MusicalItemDraw_CopyShadowPosition(work->itemSystem, DressUpFittingItemNode_GetDraw(work->heldNode),
                                           work->shadowDraw);
    }
}

static BOOL DressUpFitting_IsInEllipse(s16 x, s16 y, int radius, f32 xScale) {
    s16 scaledX = x * xScale;

    if (scaledX * scaledX + y * y < radius * radius) {
        return TRUE;
    }
    return FALSE;
}

static void DressUpFitting_SortEntries(DressUpFittingWork *work, s32 category, u16 start) {
    u16 i;
    u16 j;
    u16 first;
    u16 best;

    for (i = 0; i < work->entryCount; i++) {
        work->sorted[(u16)((start + i) % work->entryCount)] = &work->entries[i];
    }
    for (i = 0; i < work->entryCount; i++) {
        u16 key;

        first = (start + i) % work->entryCount;
        best = first;
        key = DressUpFitting_GetSortKey(work, work->sorted[first], category);

        for (j = i + 1; j < work->entryCount; j++) {
            u16 index = (start + j) % work->entryCount;
            u16 other = DressUpFitting_GetSortKey(work, work->sorted[index], category);

            if (key < other) {
                key = other;
                best = index;
            }
        }
        if (best != first) {
            DressUpFittingItemEntry *tmp = work->sorted[first];

            work->sorted[first] = work->sorted[best];
            work->sorted[best] = tmp;
        }
    }
}

static u16 DressUpFitting_GetSortKey(DressUpFittingWork *work, DressUpFittingItemEntry *entry, s32 pos) {
    BOOL ofPosition = MusicalItemDraw_IsItemOfPosition(work->itemSystem, entry->itemId, pos);
    BOOL canEquip = MusicalItemDraw_ItemCanEquipPosition(work->itemSystem, entry->itemId, pos);
    s32 key;

    if (ofPosition == TRUE) {
        if (entry->isNew == TRUE) {
            key = 6000;
        } else {
            key = 5000;
        }
    } else if (canEquip == TRUE) {
        if (entry->isNew == TRUE) {
            key = 4000;
        } else {
            key = 3000;
        }
    } else if (entry->isNew == TRUE) {
        key = 2000;
    } else {
        key = 1000;
    }
    return key + (999 - entry->itemId);
}

static void DressUpFitting_UpdateTransition(DressUpFittingWork *work) {
    DressUpFittingItemNode *node;
    CellActorPosition pos;
    s32 y;
    s32 t = work->transition;

    DressUpFitting_UpdateCarousel(work, work->angle, 0, t + 72, t * (2.0f / 3.0f) + 48.0f);
    for (node = DressUpFittingItemList_GetHead(work->stageList); node != NULL;
         node = DressUpFittingItemNode_GetNext(node)) {
        DressUpFittingPoint *nodePosition = DressUpFittingItemNode_GetPosition(node);
        MusicalItemDraw *draw = DressUpFittingItemNode_GetDraw(node);
        s16 dx = nodePosition->x - 128;
        s16 dy = nodePosition->y - 80;
        fx32 distance = FX_Sqrt(FX32_CONST(dx * dx + dy * dy));
        u16 angle = FX_Atan2Idx(FX32_CONST(dy), FX32_CONST(dx));
        VecFx32 vec;
        fx32 radius;

        MusicalItemDraw_GetPosition(work->itemSystem, draw, &vec);
        radius = distance + FX32_CONST(work->transition);
        vec.x = FX_Mul(FX_CosIdx(angle), radius) + 128 * FX32_ONE;
        radius = distance + FX32_CONST(work->transition * (2.0f / 3.0f));
        vec.y = FX_Mul(FX_SinIdx(angle), radius) + 80 * FX32_ONE;
        MusicalItemDraw_SetPosition(work->itemSystem, draw, &vec);
    }
    GFL_BGSystemMoveBG(2, BG_MOVE_SET_Y, -work->transition);
    pos.x = 32;
    y = 192 - work->transition;
    if (y >= 64) {
        y = 64;
    }
    pos.y = y + 160;
    CellActor_SetSurfacePosition(work->buttons[0], &pos, CELL_ACTOR_SURFACE_MAIN);
    pos.x = 224;
    y = 192 - work->transition;
    if (y >= 64) {
        y = 64;
    }
    pos.y = y + 160;
    CellActor_SetSurfacePosition(work->buttons[1], &pos, CELL_ACTOR_SURFACE_MAIN);
}

static u32 DressUpFitting_UpdateConfirm(DressUpFittingWork *work) {
    TouchRect rects[3] = {
        { 136, 192, 0, 48 },
        { 136, 192, 216, 255 },
        { TOUCH_RECT_END, 0, 0, 0 },
    };
    s32 hit;

    GFL_HIDGetTouchHeldPoint(&work->touchX, &work->touchY);
    hit = GFL_HIDGetTouchPressedRect(rects);
    switch (hit) {
    case DRESS_UP_FITTING_CONFIRM_BUTTON_OK:
        DressUpFitting_SaveWornItems(work);
        GFL_SoundSEPlay(SEQ_SE_DECIDE3);
        DressUpFitting_ShowTouchEffect(work);
        return DRESS_UP_FITTING_CONFIRM_ACCEPTED;
    case DRESS_UP_FITTING_CONFIRM_BUTTON_BACK: {
        WordSet *wordSet;

        work->state = DRESS_UP_FITTING_STATE_CONFIRM_OUT;
        work->transition = 192;
        GFL_SoundSEPlay(SEQ_SE_MSCL_21);
        DressUpFitting_ResetRotations(work);
        wordSet = GFL_WordSetSystemCreateDefault(work->heapId);
        loadPokemonNicknameToStringBuffer(wordSet, 0, work->param->pokemon->pkm);
        DressUpFitting_PrintMessage(work, MusicalDressingRoom_Text_LetsDressUpProps, wordSet);
        GFL_WordSetSystemFree(wordSet);
        DressUpFitting_ShowTouchEffect(work);
        break;
    }
    case TOUCH_RECT_NONE:
        DressUpFitting_UpdateConfirmTouch(work);
        break;
    }
    DressUpFitting_UpdateShadow(work);
    return DRESS_UP_FITTING_CONFIRM_PENDING;
}

static void DressUpFitting_ResetRotations(DressUpFittingWork *work) {
    DressUpFittingItemNode *node;
    u8 i;

    for (i = 0; i < 9; i++) {
        work->param->pokemon->equips[i].rotation = 0;
    }
    for (node = DressUpFittingItemList_GetHead(work->wornList); node != NULL;
         node = DressUpFittingItemNode_GetNext(node)) {
        u16 pos = DressUpFittingItemNode_GetEquipPosition(node);
        MusicalPokemonDrawEquipPosition *equip = MusicalPokemonDraw_GetEquipPosition(work->pokemon, pos);

        MusicalItemDraw_SetRotation(work->itemSystem, DressUpFittingItemNode_GetDraw(node), equip->info.cellRotation);
    }
}

static void DressUpFitting_UpdateConfirmTouch(DressUpFittingWork *work) {
    work->previousTouchX = work->touchX;
    work->previousTouchY = work->touchY;
    work->touchStart = GFL_HIDIsTouchPressed();
    work->touching = GFL_HIDGetTouchHeldPoint(&work->touchX, &work->touchY);
    if (work->touchStart == TRUE) {
        DressUpFittingItemNode *best = NULL;
        u32 bestDistance = 256;
        DressUpFittingItemNode *node;

        for (node = DressUpFittingItemList_GetHead(work->wornList); node != NULL;
             node = DressUpFittingItemNode_GetNext(node)) {
            u32 distance = DressUpFittingItemNode_GetDistanceSq(node, work->touchX, work->touchY);

            if (bestDistance > distance) {
                best = node;
                bestDistance = distance;
            }
        }
        if (best != NULL) {
            work->heldNode = best;
        }
    }
    if (work->touching == TRUE && work->heldNode != NULL) {
        DressUpFitting_RotateHeld(work);
    }
    if (work->touching == FALSE) {
        work->dragging = FALSE;
        work->heldNode = NULL;
    }
}

static void DressUpFitting_RotateHeld(DressUpFittingWork *work) {
    u16 pos = DressUpFittingItemNode_GetEquipPosition(work->heldNode);
    MusicalPokemonDrawEquipPosition *equip = MusicalPokemonDraw_GetEquipPosition(work->pokemon, pos);
    DressUpFittingPoint *nodePosition;
    u16 angle;
    s32 x;
    s32 y;
    fx32 fx;
    fx32 fy;

    DressUpFittingItemNode_GetDraw(work->heldNode);
    nodePosition = DressUpFittingItemNode_GetPosition(work->heldNode);
    x = nodePosition->x;
    y = nodePosition->y;
    fx = FX32_CONST((s32)(work->touchX - x));
    fy = FX32_CONST((s32)(work->touchY - y));
    angle = FX_Atan2Idx(fx, fy);
    if (work->dragging == TRUE) {
        s16 oldRotation = work->param->pokemon->equips[pos].rotation;
        s16 rotation = oldRotation + (s16)(work->previousAngle - angle);

        if (rotation < -0xaaa) {
            rotation = -0xaaa;
        }
        if (rotation > 0xaaa) {
            rotation = 0xaaa;
        }
        work->rotateAccum += (s16)(oldRotation - rotation);
        if (MATH_ABS(work->rotateAccum) > 0x71c) {
            work->rotateAccum = 0;
            GFL_SoundSEPlay(SEQ_SE_MSCL_08);
        }
        MusicalItemDraw_SetRotation(work->itemSystem, DressUpFittingItemNode_GetDraw(work->heldNode),
                                    equip->info.cellRotation + rotation);
        work->param->pokemon->equips[pos].rotation = rotation;
    }
    work->previousAngle = angle;
    work->dragging = TRUE;
}

static void DressUpFitting_SaveWornItems(DressUpFittingWork *work) {
    MusicalSaveEquip *saved = MusicalSave_GetEquips(work->param->save);
    DressUpFittingItemNode *node;
    u8 i = 0;

    MusicalSave_ClearEquips(work->param->save);
    for (node = DressUpFittingItemList_GetHead(work->wornList); node != NULL && i < 8;
         node = DressUpFittingItemNode_GetNext(node), i++) {
        u16 pos = DressUpFittingItemNode_GetEquipPosition(node);

        MusicalPokemonDraw_GetEquipPosition(work->pokemon, pos);
        saved[i].pos = pos;
        saved[i].itemId = DressUpFittingItemNode_GetEntry(node)->itemId;
        saved[i].rotation = work->param->pokemon->equips[pos].rotation;
        work->param->pokemon->equips[pos].itemId = DressUpFittingItemNode_GetEntry(node)->itemId;
        work->param->pokemon->equips[pos].slot = i;
    }
}

static void DressUpFitting_UpdateButtons(DressUpFittingWork *work) {
    CellActorPosition pos;
    u8 palette;

    pos.x = 32;
    pos.y = work->confirmTimer * 2 + 160;
    if (pos.y >= 224) {
        pos.y = 224;
    }
    CellActor_SetSurfacePosition(work->buttons[0], &pos, CELL_ACTOR_SURFACE_MAIN);
    pos.x = 224;
    pos.y = work->confirmTimer * 2 + 160;
    if (pos.y >= 224) {
        pos.y = 224;
    }
    CellActor_SetSurfacePosition(work->buttons[1], &pos, CELL_ACTOR_SURFACE_MAIN);
    palette = 24 * work->confirmTimer / 60 + 4;
    if (palette >= 11) {
        palette = 3;
    }
    GFL_BGSystemSetScriptPaletteNumber(2, 10, 44, 12, 12, palette);
    GFL_BGSystemQueueScriptLoad(2);
}

static void DressUpFitting_StartDemo(DressUpFittingWork *work) {
    u16 i;

    work->demo = TRUE;
    work->demoFrame = 0;
    work->demoStage = DRESS_UP_FITTING_DEMO_SPIN;
    i = 5;
    do {
        if (work->sorted[i]->used != TRUE) {
            break;
        }
        i++;
        if (i == work->entryCount) {
            i = 0;
        }
    } while (i != 5);
    if (i == 0) {
        work->demoItem = work->entryCount - 1;
    } else {
        work->demoItem = i - 1;
    }
    work->state = DRESS_UP_FITTING_STATE_DEMO;
}

static void DressUpFitting_EndDemo(DressUpFittingWork *work) {
    work->demo = FALSE;
    work->state = DRESS_UP_FITTING_STATE_DRESS;
    CellActor_SetVisible(work->hand, FALSE);
    DressUpFitting_PrintPokemonName(work);
}

static void DressUpFitting_UpdateDemo(DressUpFittingWork *work) {
    switch (work->demoStage) {
    case DRESS_UP_FITTING_DEMO_SPIN: {
        u8 item = work->demoItem;

        DressUpFitting_DemoRotate(work, item * DRESS_UP_FITTING_RING_STEP, item * DRESS_UP_FITTING_RING_STEP,
                                  item * 15);
        break;
    }
    case DRESS_UP_FITTING_DEMO_SPIN_WAIT:
        DressUpFitting_DemoWait(work, 30);
        break;
    case DRESS_UP_FITTING_DEMO_SPIN_BACK: {
        u8 item = work->demoItem;
        u16 target = item * DRESS_UP_FITTING_RING_STEP;

        DressUpFitting_DemoRotate(work, -target, -(item * DRESS_UP_FITTING_RING_STEP), item * 15);
        break;
    }
    case DRESS_UP_FITTING_DEMO_SPIN_BACK_WAIT:
        DressUpFitting_DemoWait(work, 30);
        break;
    case DRESS_UP_FITTING_DEMO_DRAG_OUT: {
        DressUpFittingPoint from = { 162, 120 };
        DressUpFittingPoint to = { 192, 160 };

        DressUpFitting_DemoMoveHand(work, &from, &to, 60);
        break;
    }
    case DRESS_UP_FITTING_DEMO_DRAG_OUT_WAIT:
        DressUpFitting_DemoWait(work, 30);
        break;
    case DRESS_UP_FITTING_DEMO_DRAG_BACK: {
        DressUpFittingPoint from = { 192, 160 };
        DressUpFittingPoint to = { 162, 120 };

        DressUpFitting_DemoMoveHand(work, &from, &to, 60);
        break;
    }
    case DRESS_UP_FITTING_DEMO_DRAG_BACK_WAIT:
        DressUpFitting_DemoWait(work, 30);
        break;
    case DRESS_UP_FITTING_DEMO_END:
        DressUpFitting_EndDemo(work);
        return;
    }
    {
        CellActorPosition pos;

        pos.x = work->touchX;
        pos.y = work->touchY;
        CellActor_SetSurfacePosition(work->hand, &pos, CELL_ACTOR_SURFACE_MAIN);
    }
    DressUpFitting_UpdateDress(work);
}

static void DressUpFitting_DemoRotate(DressUpFittingWork *work, u16 target, s32 total, u16 frames) {
    s32 step;
    u16 angle;

    work->touching = FALSE;
    work->touchStart = FALSE;
    CellActor_SetVisible(work->hand, TRUE);
    step = total / frames;
    angle = (target - step * work->demoFrame + 0x10000) % 0x10000;
    work->touchX = FX_FX32_TO_F32(72 * FX_SinIdx(angle) + 128 * FX32_ONE);
    work->touchY = FX_FX32_TO_F32(48 * FX_CosIdx(angle) + 80 * FX32_ONE);
    work->angle -= (u16)step;
    DressUpFitting_UpdateCarousel(work, work->angle, step, 72, 48);
    work->demoFrame++;
    if (work->demoFrame > frames) {
        work->demoFrame = 0;
        work->demoStage++;
    }
}

static void DressUpFitting_DemoWait(DressUpFittingWork *work, u16 frames) {
    work->touching = FALSE;
    work->touchStart = FALSE;
    work->demoFrame++;
    CellActor_SetVisible(work->hand, FALSE);
    if (work->demoFrame > frames) {
        work->demoFrame = 0;
        work->demoStage++;
    }
}

static void DressUpFitting_DemoMoveHand(DressUpFittingWork *work, const DressUpFittingPoint *from,
                                        const DressUpFittingPoint *to, u16 frames) {
    s32 y;

    work->touching = TRUE;
    if (work->demoFrame == 0) {
        work->touchStart = TRUE;
    } else {
        work->touchStart = FALSE;
    }
    y = from->y + (to->y - from->y) * work->demoFrame / frames;
    work->touchX = from->x + (to->x - from->x) * work->demoFrame / frames;
    work->touchY = y;
    CellActor_SetVisible(work->hand, TRUE);
    work->demoFrame++;
    if (work->demoFrame > frames) {
        work->demoFrame = 0;
        work->demoStage++;
    }
}

static void DressUpFitting_InitMessages(DressUpFittingWork *work) {
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, work->heapId);
    work->dressMessage =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_MUSICAL_DRESSING_ROOM, work->heapId);
    work->itemMessage =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_MUSICAL_PROP_NAMES, work->heapId);
    work->categoryMessage =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_MUSICAL_INFO_WORDS, work->heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, PALTYPE_SUB_BG, 0x1c0, 0x20, work->heapId);
    work->printQueue = PrintQueue_CreateDefault(work->heapId);
    LoadSystemMessageBox(7, 0x80, 12, 0, work->heapId);
}

static void DressUpFitting_FreeMessages(DressUpFittingWork *work) {
    PrintQueue_Free(work->printQueue);
    GFL_MessageDataFree(work->itemMessage);
    GFL_MessageDataFree(work->categoryMessage);
    GFL_MessageDataFree(work->dressMessage);
    GFL_FontFree(work->font);
}

static void DressUpFitting_PrintMessage(DressUpFittingWork *work, u32 messageId, WordSet *wordSet) {
    StringBuf *str = GFL_MessageDataLoadStringBufferNew(work->dressMessage, messageId);

    PrintQueue_Clear(work->printQueue);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->bmpWindow), 15);
    if (wordSet != NULL) {
        StringBuf *formatted = GFL_StringBufCreate(128, work->heapId);

        GFL_WordSetFormatStringBuffer(wordSet, formatted, str);
        GFL_StringBufFree(str);
        str = formatted;
    }
    PrintQueue_PrintColor(work->printQueue, BmpWindow_GetBitmap(work->bmpWindow), 2, 2, str, work->font,
                          PRINT_COLOR(1, 2, 0));
    GFL_StringBufFree(str);
    work->printing = TRUE;
}

static void DressUpFitting_PrintPokemonName(DressUpFittingWork *work) {
    WordSet *wordSet = GFL_WordSetSystemCreateDefault(work->heapId);

    loadPokemonNicknameToStringBuffer(wordSet, 0, work->param->pokemon->pkm);
    DressUpFitting_PrintMessage(work, MusicalDressingRoom_Text_LetsDressUpProps, wordSet);
    GFL_WordSetSystemFree(wordSet);
}

static void DressUpFitting_PrintItemName(DressUpFittingWork *work, DressUpFittingItemNode *node) {
    MusicalItemTable *items = MusicalItemDraw_GetItemData(work->itemSystem);
    DressUpFittingItemEntry *entry = DressUpFittingItemNode_GetEntry(node);
    s32 category = MusicalItemData_GetCategory(items, entry->itemId);
    WordSet *wordSet = GFL_WordSetSystemCreateDefault(work->heapId);
    StringBuf *itemName =
        GFL_MessageDataLoadStringBufferNew(work->itemMessage, entry->itemId + MusicalPropNames_Text_PinkBarrette);
    StringBuf *categoryName;

    category += MusicalInfoWords_Text_Ear;
    categoryName = GFL_MessageDataLoadStringBufferNew(work->categoryMessage, category);
    GFL_WordSetSetStringBuffer(wordSet, 0, itemName, 0, 1, 2);
    GFL_WordSetSetStringBuffer(wordSet, 1, categoryName, 0, 1, 2);
    DressUpFitting_PrintMessage(work, MusicalDressingRoom_Text_PropLooksNice, wordSet);
    GFL_StringBufFree(categoryName);
    GFL_StringBufFree(itemName);
    GFL_WordSetSystemFree(wordSet);
}

static void DressUpFitting_PrintCategory(DressUpFittingWork *work, s32 category) {
    u32 messageId;
    WordSet *wordSet;
    StringBuf *name;

    if (category == DRESS_UP_FITTING_CATEGORY_ORIGINAL) {
        DressUpFitting_PrintMessage(work, MusicalDressingRoom_Text_OrderPropsRestoredOriginal, NULL);
        return;
    }
    messageId = 0;
    switch (category) {
    case DRESS_UP_FITTING_CATEGORY_EAR:
    case DRESS_UP_FITTING_CATEGORY_EAR_2:
        messageId = MusicalInfoWords_Text_Ear;
        break;
    case DRESS_UP_FITTING_CATEGORY_HEAD:
        messageId = MusicalInfoWords_Text_Head;
        break;
    case DRESS_UP_FITTING_CATEGORY_FACE:
        messageId = MusicalInfoWords_Text_Face_3;
        break;
    case DRESS_UP_FITTING_CATEGORY_BODY:
        messageId = MusicalInfoWords_Text_Body;
        break;
    case DRESS_UP_FITTING_CATEGORY_WAIST:
        messageId = MusicalInfoWords_Text_Waist;
        break;
    case DRESS_UP_FITTING_CATEGORY_ARM:
    case DRESS_UP_FITTING_CATEGORY_ARM_2:
        messageId = MusicalInfoWords_Text_Arm;
        break;
    }
    wordSet = GFL_WordSetSystemCreateDefault(work->heapId);
    name = GFL_MessageDataLoadStringBufferNew(work->categoryMessage, messageId);
    GFL_WordSetSetStringBuffer(wordSet, 0, name, 0, 1, 2);
    DressUpFitting_PrintMessage(work, MusicalDressingRoom_Text_PropsLookNiceWere, wordSet);
    GFL_StringBufFree(name);
    GFL_WordSetSystemFree(wordSet);
}

static void DressUpFitting_InitSparkles(DressUpFittingWork *work) {
    CellActorSetup sparkle;
    CellActorSetup setup;
    u8 i;

    for (i = 0; i < 8; i++) {
        sparkle.x = 0;
        sparkle.y = 0;
        sparkle.sequence = 0;
        sparkle.priority = 0;
        sparkle.bgPriority = 0;
        work->sparkles[i] =
            CellActor_Create(work->cellActorUnit, work->cellActorResource[2], work->cellActorResource[5],
                             work->cellActorResource[8], &sparkle, CELL_ACTOR_SURFACE_SUB, work->heapId);
        CellActor_SetVisible(work->sparkles[i], TRUE);
        CellActor_SetAutoAnim(work->sparkles[i], TRUE);
        CellActor_SetObjMode(work->sparkles[i], 0);
        work->sparkleTimer[i] = 0;
    }
    setup.x = 128;
    setup.y = 96;
    setup.sequence = 0;
    setup.priority = 0;
    setup.bgPriority = 0;
    work->okMark = CellActor_Create(work->cellActorUnit, work->cellActorResource[1], work->cellActorResource[4],
                                    work->cellActorResource[7], &setup, CELL_ACTOR_SURFACE_MAIN, work->heapId);
    CellActor_SetVisible(work->okMark, FALSE);
    CellActor_SetAutoAnim(work->okMark, TRUE);
    setup.sequence = 2;
    work->touchEffect = CellActor_Create(work->cellActorUnit, work->cellActorResource[1], work->cellActorResource[4],
                                         work->cellActorResource[7], &setup, CELL_ACTOR_SURFACE_MAIN, work->heapId);
    CellActor_SetVisible(work->touchEffect, FALSE);
    CellActor_SetAutoAnim(work->touchEffect, TRUE);
}

static void DressUpFitting_FreeSparkles(DressUpFittingWork *work) {
    u8 i;

    for (i = 0; i < 8; i++) {
        CellActor_Delete(work->sparkles[i]);
    }
    CellActor_Delete(work->touchEffect);
    CellActor_Delete(work->okMark);
}

static void DressUpFitting_UpdateSparkles(DressUpFittingWork *work) {
    CellActorPosition pos;
    u8 i;

    for (i = 0; i < 8; i++) {
        CellActor_SetBgPriority(work->sparkles[i], GFL_BGSystemGetBGPriority(4));
        CellActor_SetObjMode(work->sparkles[i], 0);
        if (work->sparkleTimer[i] == 0) {
            pos.x = GFL_RandomMTRange(56);
            if (GFL_RandomMTRange(2) == 1) {
                pos.x = 256 - pos.x;
            }
            pos.y = GFL_RandomMTRange(192);
            CellActor_SetSurfacePosition(work->sparkles[i], &pos, CELL_ACTOR_SURFACE_SUB);
            if (pos.y > 90) {
                CellActor_SetSequence(work->sparkles[i], GFL_RandomMTRange(2));
            } else {
                CellActor_SetSequence(work->sparkles[i], GFL_RandomMTRange(2) + 2);
            }
            work->sparkleTimer[i] = GFL_RandomMTRange(200) + 400;
        } else {
            work->sparkleTimer[i]--;
        }
    }
    if (CellActor_IsVisible(work->touchEffect) == TRUE && CellActor_IsAnimActive(work->touchEffect) == FALSE) {
        CellActor_SetVisible(work->touchEffect, FALSE);
    }
}

static void DressUpFitting_ShowTouchEffect(DressUpFittingWork *work) {
    CellActorPosition pos;

    pos.x = work->touchX;
    pos.y = work->touchY;
    CellActor_RestartAnim(work->touchEffect);
    CellActor_SetVisible(work->touchEffect, TRUE);
    CellActor_SetSurfacePosition(work->touchEffect, &pos, CELL_ACTOR_SURFACE_MAIN);
}

static void DressUpFitting_Trace(DressUpFittingWork *work, u8 id) {
}
