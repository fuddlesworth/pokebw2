#include "types.h"
#include "app/dowsing/dowsing.h"
#include "constants/arc.h"
#include "constants/flags.h"
#include "constants/sound.h"
#include "constants/zones.h"
#include "field/event/event_hidden_item.h"
#include "field/map/map.h"
#include "field/map/map_attribute.h"
#include "field/menu/menu_subscreen.h"
#include "field/player/player_state.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_tcb.h"
#include "nitro/hw.h"
#include "system/game/game_data.h"
#include "system/game/game_event_work.h"
#include "system/game/game_system.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_info_window.h"
#include "system/ui/ui_palette_anim.h"
#include "system/zone/zone_data.h"

// The Dowsing MCHN's touch screen, named after the ROM's "dowsing.c". Every frame it looks for the closest hidden item
// in the area around the player, picks a signal from the map of the archive (how near it is), and shows it with the
// sound that goes with it. The names are ours

// The event flag that says the Hidden Grotto's entrance is waiting to be found
#define EVENT_FLAG_HIDDEN_GROTTO_FOUND EVENT_FLAG_0x097f

// The zone of no zone, for a position outside the map
#define ZONE_NONE 0xffff

// The other version's Route 4, whose hidden items are left out of the search
#ifdef BLACK2
#define ZONE_OTHER_ROUTE_4 ZONE_ROUTE_4_16
#else
#define ZONE_OTHER_ROUTE_4 ZONE_ROUTE_4
#endif

// What the search found: nothing or a hidden item
typedef enum {
    HIT_NONE,
    HIT_HIDDEN_ITEM,
} DowsingHitType;

// The area that is searched around the player, in tiles: the signal map is 32 wide, the player at its (15, 11)
#define MAP_WIDTH 32
#define MAP_PLAYER_X 15
#define MAP_PLAYER_Z 11
#define SEARCH_LEFT 15
#define SEARCH_RIGHT 17
#define SEARCH_TOP 11
#define SEARCH_BOTTOM 13

// The signals, which are the values of the signal map. 8 is the closest, 9 is none
#define SIGNAL_CLOSEST 8
#define SIGNAL_NONE 9

// The sub screen's BGs and the touch bar's
#define BG_SIGNAL 7
#define BG_INFO_WINDOW 4

// The icons
enum {
    ICON_RING,
    ICON_DOT,
    ICON_DIRECTION,
    ICON_CLOSEST,
    ICON_COUNT,
};

// The fade commands
enum {
    FADE_COMMAND_NONE,
    FADE_COMMAND_IN,
    FADE_COMMAND_OUT,
};

// The states of the exit button
enum {
    BUTTON_WAIT,
    BUTTON_PRESSED,
    BUTTON_RELEASED,
    BUTTON_DONE,
};

// Where the exit button is on the touch screen
#define BUTTON_X 0xe8
#define BUTTON_Y 0xa8
#define BUTTON_WIDTH 0x18
#define BUTTON_HEIGHT 0x18

// The hidden items are found in order, each time asking whether the next is still there to find
typedef struct {
    EventWork *eventWork;
    u16 index;
} DowsingSearch;

// A hidden item that the search found
typedef struct {
    DowsingHitType type;
    const HiddenItem *item;
} DowsingHit;

typedef struct {
    u32 chars;
    u32 cellAnims;
    CellActor *actor;
} DowsingIcon;

// What a signal shows: the animation of each of the first three icons, where the direction icon is, and the pan of the
// sound, where 8 is the center
typedef struct {
    u32 anims0 : 3;
    u32 anims1 : 3;
    u32 anims2 : 3;
    u32 x : 8;
    u32 y : 8;
    u32 pan : 7;
} DowsingSignal;

struct DowsingWork {
    u16 heapId;
    u16 subscreenHeapId;
    FieldSubscreen *subscreen;
    Field *field;
    CellActorUnit *unit;
    // The characters of the signal BG
    u32 signalChars;
    // The characters of the touch bar's BG
    u32 barChars;
    u32 buttonPalette;
    u32 buttonChars;
    u32 buttonCellAnims;
    CellActor *button;
    u32 buttonState;
    u32 iconPalette;
    DowsingIcon icons[ICON_COUNT];
    // The signal of each tile around the player, MAP_WIDTH wide
    u8 *signalMap;
    // The signal before this frame's and this frame's
    s32 previousSignal;
    s32 signal;
    // The signal the icons show
    s32 shownSignal;
    // The hit that this frame's signal comes from and the one of the frame before
    DowsingHit previousHit;
    DowsingHit hit;
    // Where the player was when the signal was last found
    s32 lastX;
    s32 lastY;
    s32 lastZ;
    u32 unk8C;
    s32 soundPlayer;
    BOOL soundOn;
    u16 soundTimer;
    BOOL restartIcon;
    TCB *vblankTCB;
    u8 frame;
    BOOL active;
    TCBManager *tcbManager;
    void *tcbMemory;
    PaletteFade *paletteFade;
    u32 fadeCommand;
    u32 fadeState;
    // Whether the search starts again, and whether it is the first since the screen opened
    BOOL searchRestart;
    BOOL searchFirst;
    DowsingSearch *search;
};

typedef struct {
    u32 bg;
    BGSetup setup;
    u32 mode;
    u32 enabled;
} DowsingBGSetup;

typedef struct {
    u8 file;
    u8 cellFile;
    u8 animFile;
} DowsingIconResource;

static DowsingSearch *DowsingSearch_Create(HeapID heapId, EventWork *eventWork);
static void DowsingSearch_Free(DowsingSearch *search);
static BOOL DowsingSearch_IsHere(DowsingSearch *search, const DowsingHit *hit);
static void DowsingSearch_Reset(DowsingSearch *search);
static BOOL DowsingSearch_Next(DowsingSearch *search, DowsingHit *hit, u32 mode, u32 zoneId);
static void Dowsing_VBlank(TCB *tcb, void *data);
static void Dowsing_InitBG(DowsingWork *work);
static void Dowsing_ExitBG(DowsingWork *work);
static void Dowsing_LoadSignalBG(DowsingWork *work);
static void Dowsing_FreeSignalBG(DowsingWork *work);
static void Dowsing_InitIcons(DowsingWork *work);
static void Dowsing_FreeIcons(DowsingWork *work);
static void Dowsing_InitButton(DowsingWork *work);
static void Dowsing_ExitButton(DowsingWork *work);
static void Dowsing_UpdateButton(DowsingWork *work);
static void Dowsing_InitFade(DowsingWork *work);
static void Dowsing_FreeFade(DowsingWork *work);
static void Dowsing_UpdateFade(DowsingWork *work);

// The Hidden Grotto's entrance, as if it were a hidden item of the grotto's own zone
static const HiddenItem sHiddenGrottoItem = { 0, 0, 0, ZONE_HIDDEN_GROTTO, 15, 12 };

static const DowsingIconResource sIconResource[ICON_COUNT] = {
    { 3, 4, 8 },
    { 3, 4, 8 },
    { 11, 5, 9 },
    { 12, 6, 10 },
};

// clang-format off
static const DowsingSignal sSignals[10] = {
    { 0, 0, 0, 128, 88, 8 },
    { 1, 1, 1, 128, 104, 8 },
    { 3, 3, 3, 128, 64, 0 },
    { 2, 2, 2, 128, 64, 16 },
    { 5, 5, 5, 128, 88, 4 },
    { 7, 7, 7, 128, 104, 4 },
    { 4, 4, 4, 128, 88, 12 },
    { 6, 6, 6, 128, 104, 12 },
    { 4, 5, 0, 128, 152, 0 },
    { 5, 4, 0, 128, 88, 0 },
};

// clang-format on

static const DowsingBGSetup sDowsingBGSetups[] = {
    { BG_INFO_WINDOW,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x7000), GX_BG_CHARBASE(0x04000), 0x2000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { BG_SIGNAL,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x6000), GX_BG_CHARBASE(0x00000), 0x4000,
        GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
};

static DowsingSearch *DowsingSearch_Create(HeapID heapId, EventWork *eventWork) {
    DowsingSearch *search = GFL_HeapAllocate(heapId, sizeof(DowsingSearch), TRUE, "dowsing.c", 123);
    search->eventWork = eventWork;
    search->index = 0;
    return search;
}

static void DowsingSearch_Free(DowsingSearch *search) {
    GFL_HeapFree(search);
}

// Whether a hit is still there to find: a hidden item that has not been picked up, or the grotto's entrance once it is
// open
static BOOL DowsingSearch_IsHere(DowsingSearch *search, const DowsingHit *hit) {
    if (hit->type == HIT_HIDDEN_ITEM) {
        if (!GetZoneIsHiddenGroto(hit->item->zoneId)) {
            if (EventWork_FlagGet(search->eventWork, hit->item->index + HIDDEN_ITEM_FLAG_START)) {
                return FALSE;
            }
            return TRUE;
        }
        return EventWork_FlagGet(search->eventWork, EVENT_FLAG_HIDDEN_GROTTO_FOUND);
    }
    return FALSE;
}

static void DowsingSearch_Reset(DowsingSearch *search) {
    search->index = 0;
}

// Finds the next hit of a mode, 0 or 1, in a zone, and returns whether there was one
static BOOL DowsingSearch_Next(DowsingSearch *search, DowsingHit *hit, u32 mode, u32 zoneId) {
    u16 count;
    BOOL found = FALSE;
    DowsingHit candidate;
    const HiddenItem *items = GetHiddenItems(&count);

    if (mode <= 1) {
        if (!GetZoneIsHiddenGroto(zoneId)) {
            while (search->index < count) {
                candidate.type = HIT_HIDDEN_ITEM;
                candidate.item = &items[search->index];
                if (DowsingSearch_IsHere(search, &candidate)) {
                    found = TRUE;
                    hit->type = candidate.type;
                    hit->item = candidate.item;
                }
                search->index++;
                if (found) {
                    return TRUE;
                }
            }
        } else {
            if (search->index < 1) {
                BOOL open = EventWork_FlagGet(search->eventWork, EVENT_FLAG_HIDDEN_GROTTO_FOUND);
                search->index++;
                if (open == TRUE) {
                    hit->type = HIT_HIDDEN_ITEM;
                    hit->item = &sHiddenGrottoItem;
                    return TRUE;
                }
            }
            hit->type = HIT_NONE;
            return FALSE;
        }
    }
    hit->type = HIT_NONE;
    return FALSE;
}

DowsingWork *Dowsing_Create(HeapID heapId, HeapID subscreenHeapId, FieldSubscreen *subscreen, Field *field) {
    GameData *gameData;
    EventWork *eventWork;
    u32 size;
    DowsingWork *work = GFL_HeapAllocate(heapId, sizeof(DowsingWork), TRUE, "dowsing.c", 603);
    work->heapId = heapId;
    work->subscreenHeapId = subscreenHeapId;
    work->subscreen = subscreen;
    work->field = field;
    Dowsing_InitBG(work);
    Dowsing_LoadSignalBG(work);
    Dowsing_InitIcons(work);
    Dowsing_InitButton(work);
    work->signalMap = GFL_ArcSystemReadHeapNewLZGetLen(ARCID_DOWSING, 13, FALSE, work->heapId, &size);
    work->vblankTCB = GFL_VBlankTCBAdd(Dowsing_VBlank, work, 1);
    work->frame = 0;
    work->active = TRUE;
    Dowsing_InitFade(work);
    work->previousSignal = 10;
    work->signal = SIGNAL_NONE;
    work->shownSignal = 10;
    work->previousHit.type = HIT_NONE;
    work->hit.type = HIT_NONE;
    work->lastX = 0;
    work->lastY = 0;
    work->lastZ = 0;
    work->unk8C = 0;
    work->soundOn = FALSE;
    work->restartIcon = FALSE;
    Dowsing_UpdateAltFrame(work, TRUE);
    work->searchRestart = TRUE;
    work->searchFirst = TRUE;
    gameData = GSYS_GetGameData(Field_GetGameSystem(work->field));
    eventWork = GameData_GetEventWork(gameData);
    GameData_GetSaveControl(gameData);
    work->search = DowsingSearch_Create(work->heapId, eventWork);
    G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, 0x10, 0x18, 1, 7);
    GFL_NetSetIconScreen(FALSE, work->heapId);
    return work;
}

void Dowsing_Free(DowsingWork *work) {
    *(vu16 *)REG_DB_BLDCNT_ADDR = 0;
    DowsingSearch_Free(work->search);
    Dowsing_FreeFade(work);
    GFL_TCBRemove(work->vblankTCB);
    GFL_HeapFree(work->signalMap);
    Dowsing_ExitButton(work);
    Dowsing_FreeIcons(work);
    Dowsing_FreeSignalBG(work);
    Dowsing_ExitBG(work);
    GFL_HeapFree(work);
}

// Whether the hit that the signal comes from has moved since the frame before, so that the signal's sound plays again
static inline BOOL Dowsing_HitMoved(DowsingWork *work) {
    u32 oldZ;
    u32 oldX;
    u32 newZ;
    u32 newX;
    BOOL changed = FALSE;
    if (work->previousHit.type == HIT_HIDDEN_ITEM) {
        oldX = work->previousHit.item->x;
        oldZ = work->previousHit.item->z;
    } else {
        return TRUE;
    }
    if (work->hit.type == HIT_HIDDEN_ITEM) {
        newX = work->hit.item->x;
        newZ = work->hit.item->z;
    }
    if ((oldX != newX || oldZ != newZ) && work->previousSignal != work->signal) {
        changed = TRUE;
    }
    return changed;
}

void Dowsing_Update(DowsingWork *work, BOOL active) {
    MapMatrix *matrix;
    GameSystem *gsys;
    s32 playerX;
    s32 playerY;
    s32 playerZ;
    u32 zoneId;
    BOOL zoneIsMatrix0;
    u16 i;
    u16 count;
    s32 minX;
    s32 maxX;
    s32 minZ;
    s32 maxZ;
    s32 bestDistance;
    u16 bestIndex;
    VecFx32 *pos;
    s32 x;
    s32 z;

    work->active = active;
    if (active) {
        work->fadeCommand = FADE_COMMAND_IN;
    } else {
        work->fadeCommand = FADE_COMMAND_OUT;
    }
    InfoWindow_Update();
    if (!active) {
        return;
    }

    work->previousSignal = work->signal;
    work->previousHit.type = work->hit.type;
    if (work->previousHit.type == HIT_HIDDEN_ITEM) {
        work->previousHit.item = work->hit.item;
    }

    gsys = Field_GetGameSystem(work->field);
    pos = PlayerState_GetWPosition(GSYS_GetPlayerState(gsys));
    playerX = (pos->x >> 4) / 4096;
    playerY = (pos->y >> 4) / 4096;
    playerZ = (pos->z >> 4) / 4096;

    matrix = GetMapMatrixSystem(GSYS_GetGameData(gsys));
    zoneId = ZONE_NONE;
    zoneIsMatrix0 = FALSE;
    if (RangeCheckChunkCoordinateWorld(matrix, pos->x, pos->z) == TRUE) {
        zoneId = GetZoneIDAtMatrixXZWorld(matrix, pos->x, pos->z);
        zoneIsMatrix0 = GetIsZoneMatrix0(zoneId);
    }

    minX = playerX - SEARCH_LEFT;
    maxX = playerX + SEARCH_RIGHT;
    minZ = playerZ - SEARCH_TOP;
    maxZ = playerZ + SEARCH_BOTTOM;
    DowsingHit hit = { HIT_NONE, NULL };
    DowsingHit best;
    best.type = HIT_NONE;
    bestDistance = -1;

    if (work->searchRestart) {
        DowsingSearch_Reset(work->search);
        work->searchRestart = FALSE;
    }
    if (work->searchFirst) {
        count = ZONE_NONE;
        work->searchFirst = FALSE;
    } else {
        count = 11;
    }

    for (i = 0; i < count; i++) {
        if (i == 0) {
            if (work->previousHit.type != HIT_NONE) {
                if (DowsingSearch_IsHere(work->search, &work->previousHit)) {
                    hit.type = work->previousHit.type;
                    if (hit.type == HIT_HIDDEN_ITEM) {
                        hit.item = work->previousHit.item;
                    }
                } else {
                    work->searchRestart = TRUE;
                    work->searchFirst = TRUE;
                    break;
                }
            }
        } else {
            work->searchRestart = !DowsingSearch_Next(work->search, &hit, 0, zoneId);
            if (work->searchRestart) {
                break;
            }
        }
        if (zoneId != ZONE_NONE) {
            if (hit.type == HIT_HIDDEN_ITEM) {
                const HiddenItem *item = hit.item;
                if (zoneId != item->zoneId) {
                    if (!item->outdoors || !zoneIsMatrix0 || GetZoneIsEntralinkAny(item->zoneId) ||
                        item->zoneId == ZONE_OTHER_ROUTE_4) {
                        continue;
                    }
                }
                x = item->x;
                z = item->z;
            }
            if (minX <= x && x < maxX && minZ <= z && z < maxZ) {
                s32 dz = z - playerZ;
                s32 dx = x - playerX;
                u16 index = (dx + MAP_PLAYER_X) + (dz + MAP_PLAYER_Z) * MAP_WIDTH;
                if (work->signalMap[index] != SIGNAL_NONE) {
                    u32 distance = dx * dx + dz * dz;
                    if (distance < bestDistance) {
                        bestIndex = index;
                        bestDistance = distance;
                        best.type = hit.type;
                        if (hit.type == HIT_HIDDEN_ITEM) {
                            best.item = hit.item;
                        }
                    }
                }
            }
        }
    }

    work->hit.type = best.type;
    if (best.type != HIT_NONE) {
        work->signal = work->signalMap[bestIndex];
        if (best.type == HIT_HIDDEN_ITEM) {
            work->hit.item = best.item;
        }
    } else {
        work->signal = SIGNAL_NONE;
    }

    {
        BOOL quiet = TRUE;
        if (work->signal == SIGNAL_CLOSEST) {
            BOOL start = FALSE;
            if (!work->soundOn) {
                start = TRUE;
                work->soundOn = TRUE;
            } else if (work->soundTimer == 6) {
                if (!GFL_SoundPlayerIsActive(work->soundPlayer)) {
                    work->soundTimer--;
                }
            } else if (work->soundTimer == 0) {
                start = TRUE;
            } else {
                work->soundTimer--;
            }
            if (start) {
                work->soundPlayer = GFL_SoundSequenceGetPlayerIndex(SEQ_SE_FLD_120);
                GFL_SEPlayKeepVol(SEQ_SE_FLD_120, work->soundPlayer);
                GFL_SoundPlayerSetParams(work->soundPlayer, -1, 6 << 6, -1);
                work->soundTimer = 6;
                work->restartIcon = TRUE;
            }
            quiet = FALSE;
        } else {
            work->soundOn = FALSE;
        }

        if (quiet && work->signal != SIGNAL_CLOSEST && work->hit.type != HIT_NONE) {
            if (Dowsing_HitMoved(work)) {
                s32 player = GFL_SoundSequenceGetPlayerIndex(SEQ_SE_FLD_120);
                s32 pan = (sSignals[work->signal].pan - 8) * 16;
                if (pan < -127) {
                    pan = -127;
                } else if (pan > 127) {
                    pan = 127;
                }
                GFL_SEPlayKeepVol(SEQ_SE_FLD_120, player);
                GFL_SoundPlayerSetParams(player, -1, -1, pan);
                quiet = FALSE;
            }
        }

        if (quiet && work->previousSignal != work->signal) {
            GFL_SoundSEPlay(SEQ_SE_FLD_122);
        }
    }

    work->lastX = playerX;
    work->lastY = playerY;
    work->lastZ = playerZ;
    Dowsing_UpdateButton(work);
}

void Dowsing_UpdateAltFrame(DowsingWork *work, BOOL active) {
    Dowsing_UpdateFade(work);
    if (active) {
        if (work->shownSignal != work->signal) {
            CellActorPosition pos;
            CellActor_SetVisible(work->icons[ICON_DIRECTION].actor,
                                 work->signal != SIGNAL_CLOSEST && work->signal != SIGNAL_NONE);
            CellActor_SetVisible(work->icons[ICON_CLOSEST].actor, work->signal == SIGNAL_CLOSEST);
            pos.x = sSignals[work->signal].x;
            pos.y = sSignals[work->signal].y;
            CellActor_SetSurfacePosition(work->icons[ICON_DIRECTION].actor, &pos, 1);
            CellActor_SetSequence(work->icons[ICON_RING].actor, sSignals[work->signal].anims0);
            CellActor_SetSequence(work->icons[ICON_DOT].actor, sSignals[work->signal].anims1);
            CellActor_SetSequence(work->icons[ICON_DIRECTION].actor, sSignals[work->signal].anims2);
            work->shownSignal = work->signal;
        }
        if (work->signal == SIGNAL_CLOSEST && work->restartIcon) {
            CellActor_SetSequence(work->icons[ICON_CLOSEST].actor, 0);
            CellActor_SetAutoAnim(work->icons[ICON_CLOSEST].actor, TRUE);
            CellActor_SetAnimTime(work->icons[ICON_CLOSEST].actor, 0);
            work->restartIcon = FALSE;
        }
    }
}

static void Dowsing_VBlank(TCB *tcb, void *data) {
    DowsingWork *work = data;
    PaletteFade_Transfer(work->paletteFade);
    if (work->active) {
        if (work->frame >= 4) {
            work->frame = 0;
        }
        work->frame++;
    }
}

static void Dowsing_InitBG(DowsingWork *work) {
    int i;

    for (i = 4; i <= 7; i++) {
        GFL_BGSystemSetBGEnabled(i, FALSE);
    }
    for (i = 0; i < NELEMS(sDowsingBGSetups); i++) {
        const DowsingBGSetup *bgSetup = &sDowsingBGSetups[i];
        u32 bg = bgSetup->bg;
        GFL_BGSystemCreateBG(bg, &bgSetup->setup, bgSetup->mode);
        GFL_BGSystemClearBG(bg);
        GFL_BGSystemSetBGEnabled(bg, bgSetup->enabled);
        GFL_BGSystemMoveBG(bg, BG_MOVE_SET_X, 0);
        GFL_BGSystemMoveBG(bg, BG_MOVE_SET_Y, 0);
    }
    work->unit = CellActorUnit_Create(8, 0, work->heapId);
    CellActorUnit_UseSystemRenderer(work->unit);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void Dowsing_ExitBG(DowsingWork *work) {
    int i;

    CellActorUnit_Delete(work->unit);
    for (i = 0; i < NELEMS(sDowsingBGSetups); i++) {
        GFL_BGSystemReleaseBG(sDowsingBGSetups[i].bg);
    }
}

static void Dowsing_LoadSignalBG(DowsingWork *work) {
    u32 chars;
    HeapID heapId = work->subscreenHeapId;
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_DOWSING, heapId);

    GFL_G2DIOLoadArcNCLR(arc, 0, PALTYPE_SUB_BG, 0, 0, 0x40, heapId);
    chars = GFL_BGSystemLoadArcNCGRDynamic(arc, 2, BG_SIGNAL, 0, FALSE, heapId);
    GFL_G2DIOLoadNSCRSync(arc, 7, BG_SIGNAL, 0, CHAR_POSITION(chars), 0, FALSE, heapId);
    GFL_ArcToolFree(arc);
    GFL_BGSystemSetScriptPaletteNumber(BG_SIGNAL, 0, 0, 32, 24, 1);
    GFL_BGSystemQueueScriptLoad(BG_SIGNAL);
    work->signalChars = chars;
}

static void Dowsing_FreeSignalBG(DowsingWork *work) {
    GFL_BGSystemFreeCharMemory(BG_SIGNAL, CHAR_POSITION(work->signalChars), CHAR_SIZE(work->signalChars));
}

static void Dowsing_InitIcons(DowsingWork *work) {
    u8 i;
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_DOWSING, work->subscreenHeapId);

    work->iconPalette = CellActorSystem_LoadPlttRange(arc, 1, 1, 0, 0, 1, work->heapId);
    for (i = 0; i < ICON_COUNT; i++) {
        CellActorSetup setup = { 0, 0, 0, 0, 0 };
        if (i == ICON_DOT) {
            work->icons[i].chars = work->icons[ICON_RING].chars;
            work->icons[i].cellAnims = work->icons[ICON_RING].cellAnims;
        } else {
            const DowsingIconResource *res = &sIconResource[i];
            work->icons[i].chars = CellActorSystem_LoadChars(arc, res->file, FALSE, 1, work->heapId);
            work->icons[i].cellAnims = CellActorSystem_LoadCellAnims(arc, res->cellFile, res->animFile, work->heapId);
        }
        setup.priority = i;
        work->icons[i].actor = CellActor_Create(work->unit, work->icons[i].chars, work->iconPalette,
                                                work->icons[i].cellAnims, &setup, 1, work->heapId);
        CellActor_SetAutoAnim(work->icons[i].actor, TRUE);
        CellActor_SetObjMode(work->icons[i].actor, 1);
    }
    GFL_ArcToolFree(arc);

    {
        CellActorPosition pos;
        pos.x = 0x50;
        pos.y = 0x60;
        CellActor_SetSurfacePosition(work->icons[ICON_RING].actor, &pos, 1);
        pos.x = 0xb0;
        pos.y = 0x60;
        CellActor_SetSurfacePosition(work->icons[ICON_DOT].actor, &pos, 1);
        pos.x = 0x80;
        pos.y = 0x60;
        CellActor_SetSurfacePosition(work->icons[ICON_CLOSEST].actor, &pos, 1);
    }
}

static void Dowsing_FreeIcons(DowsingWork *work) {
    u8 i;

    for (i = 0; i < ICON_COUNT; i++) {
        CellActor_Delete(work->icons[i].actor);
        if (i != ICON_DOT) {
            CellActorSystem_FreeCellAnims(work->icons[i].cellAnims);
            CellActorSystem_FreeChars(work->icons[i].chars);
        }
    }
    CellActorSystem_FreePltt(work->iconPalette);
}

static void Dowsing_InitButton(DowsingWork *work) {
    u16 i;
    NNSG2dScreenData *screen;
    void *screenBuffer;
    u16 chars;
    u16 *tiles;
    u16 heapId = work->subscreenHeapId;
    ArcTool *arc;

    InfoWindow_Init(BG_INFO_WINDOW, 3, GSYS_GetGameData(Field_GetGameSystem(work->field)), work->heapId);
    CellActorSetup setup = { 0, 0, 0, 0, 0 };
    arc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, AppMenuCommon_GetBarBgPaletteFile(), PALTYPE_SUB_BG, 0x40, 0x20, heapId);
    work->barChars =
        GFL_BGSystemLoadArcNCGRDynamic(arc, AppMenuCommon_GetBarBgCharFile(), BG_INFO_WINDOW, 0, FALSE, heapId);
    screenBuffer = GFL_G2DIOReadNSCRArc(arc, AppMenuCommon_GetBarScreenFile(), FALSE, &screen, heapId);
    chars = work->barChars;
    tiles = (u16 *)screen->rawData;
    for (i = 0; i < 0x300; i++) {
        tiles[i] &= 0xfff;
        tiles[i] = (chars + tiles[i]) | (2 << 12);
    }
    GFL_BGSystemLoadScriptArea(BG_INFO_WINDOW, 0, 0x15, 0x20, 3, screen->rawData, 0, 0x15, 0x20, 0x18);
    GFL_BGSystemQueueScriptLoad(BG_INFO_WINDOW);
    GFL_HeapFree(screenBuffer);

    work->buttonPalette =
        CellActorSystem_LoadPlttRange(arc, AppMenuCommon_GetTouchBarPaletteFile(), 1, 0x20, 0, 3, work->heapId);
    work->buttonChars = CellActorSystem_LoadChars(arc, AppMenuCommon_GetTouchBarCharFile(), FALSE, 1, work->heapId);
    work->buttonCellAnims = CellActorSystem_LoadCellAnims(arc, AppMenuCommon_GetTouchBarCellFile(0),
                                                          AppMenuCommon_GetTouchBarAnimFile(0), work->heapId);
    setup.x = BUTTON_X;
    setup.y = BUTTON_Y;
    work->button = CellActor_Create(work->unit, work->buttonChars, work->buttonPalette, work->buttonCellAnims, &setup,
                                    1, work->heapId);
    CellActor_SetAutoAnim(work->button, TRUE);
    CellActor_SetAutoAnimSpeed(work->button, 1 << 13);
    CellActor_SetSequence(work->button, 0);
    GFL_ArcToolFree(arc);
    work->buttonState = BUTTON_WAIT;
}

static void Dowsing_ExitButton(DowsingWork *work) {
    CellActor_Delete(work->button);
    CellActorSystem_FreeCellAnims(work->buttonCellAnims);
    CellActorSystem_FreeChars(work->buttonChars);
    CellActorSystem_FreePltt(work->buttonPalette);
    GFL_BGSystemFreeCharMemory(BG_INFO_WINDOW, CHAR_POSITION(work->barChars), CHAR_SIZE(work->barChars));
    InfoWindow_Exit();
}

static void Dowsing_UpdateButton(DowsingWork *work) {
    u32 x;
    u32 y;
    BOOL pressed;

    switch (work->buttonState) {
    case BUTTON_WAIT:
        pressed = FALSE;
        if (GFL_HIDGetTouchPressedPoint(&x, &y) && x >= BUTTON_X && x < 256 && y >= BUTTON_Y &&
            y < BUTTON_Y + BUTTON_HEIGHT) {
            pressed = TRUE;
            GCTX_HIDSetUsingTouch(TRUE);
        }
        if (!pressed && (GCTX_HIDGetPressedKeys() & PAD_BUTTON_X)) {
            GCTX_HIDSetUsingTouch(FALSE);
            pressed = TRUE;
        }
        if (pressed) {
            work->buttonState = BUTTON_PRESSED;
            CellActor_SetSequence(work->button, 8);
            GFL_SoundSEPlay(SEQ_SE_CLOSE1);
            return;
        }
        break;
    case BUTTON_PRESSED:
        if (!CellActor_IsAnimActive(work->button)) {
            work->buttonState = BUTTON_RELEASED;
            CellActor_SetSequence(work->button, 0);
        }
        break;
    case BUTTON_RELEASED:
        FieldSubscreen_RequestChange(work->subscreen, 0);
        work->buttonState = BUTTON_DONE;
        break;
    case BUTTON_DONE:
        break;
    }
}

static void Dowsing_InitFade(DowsingWork *work) {
    u8 i;

    work->tcbMemory = GFL_HeapAllocate(work->heapId, GFL_TCBManagerCalculationAllocSize(2), TRUE, "dowsing.c", 1628);
    work->tcbManager = GFL_TCBManagerCreate(2, work->tcbMemory);
    work->paletteFade = PaletteFade_Create(work->heapId);
    PaletteFade_SetTransferAll(work->paletteFade, TRUE);
    PaletteFade_AllocBuffer(work->paletteFade, 1, 0x60, work->heapId);
    PaletteFade_AllocBuffer(work->paletteFade, 3, 0x80, work->heapId);
    PaletteFade_LoadFromVRAM(work->paletteFade, 1, 0, 0x60);
    PaletteFade_LoadFromVRAM(work->paletteFade, 3, 0, 0x80);
    work->fadeCommand = FADE_COMMAND_NONE;
    work->fadeState = 0;
}

static void Dowsing_FreeFade(DowsingWork *work) {
    PaletteFade_FreeBuffer(work->paletteFade, 1);
    PaletteFade_FreeBuffer(work->paletteFade, 3);
    PaletteFade_Free(work->paletteFade);
    GFL_TCBManagerDelete(work->tcbManager);
    GFL_HeapFree(work->tcbMemory);
}

static void Dowsing_UpdateFade(DowsingWork *work) {
    u8 i;
    u16 mask;
    u16 mask2;

    GFL_TCBManagerUpdate(work->tcbManager);
    if (work->fadeCommand == FADE_COMMAND_NONE || PaletteFade_GetActiveMask(work->paletteFade) != 0) {
        return;
    }

    switch (work->fadeCommand) {
    case FADE_COMMAND_IN:
        if (work->fadeState != 0) {
            mask = 0;
            for (i = 0; i < 3; i++) {
                mask |= 1 << i;
            }
            PaletteFade_StartFade(work->paletteFade, 2, mask, 0, 0, 0, 0, work->tcbManager);
            mask2 = 0;
            for (i = 0; i < 4; i++) {
                mask2 |= 1 << i;
            }
            PaletteFade_StartFade(work->paletteFade, 8, mask2, 0, 0, 0, 0, work->tcbManager);
            work->fadeState = 0;
            for (i = 0; i < ICON_COUNT; i++) {
                CellActor_StartAnim(work->icons[i].actor);
            }
        }
        break;
    case FADE_COMMAND_OUT:
        if (work->fadeState != 1) {
            mask = 0;
            for (i = 0; i < 3; i++) {
                mask |= 1 << i;
            }
            PaletteFade_StartFade(work->paletteFade, 2, mask, 0, 8, 8, 0, work->tcbManager);
            mask2 = 0;
            for (i = 0; i < 4; i++) {
                mask2 |= 1 << i;
            }
            PaletteFade_StartFade(work->paletteFade, 8, mask2, 0, 8, 8, 0, work->tcbManager);
            work->fadeState = 1;
            for (i = 0; i < ICON_COUNT; i++) {
                CellActor_StopAnim(work->icons[i].actor);
            }
        }
        break;
    }
    work->fadeCommand = FADE_COMMAND_NONE;
}
