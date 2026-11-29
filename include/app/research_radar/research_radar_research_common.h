#ifndef POKEBW2_APP_RESEARCH_RADAR_RESEARCH_RADAR_RESEARCH_COMMON_H
#define POKEBW2_APP_RESEARCH_RADAR_RESEARCH_RADAR_RESEARCH_COMMON_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_touch_panel.h"
#include "struct_decls.h"

// The Research Radar's work shared by its screens (research_common.c): the return button at the bottom right of the
// touch screen, and which screen is shown and how it was left
// The names of these functions and types are ours

// The screens of the Research Radar's proc
enum {
    RESEARCH_SEQUENCE_INIT,
    RESEARCH_SEQUENCE_TOP,
    RESEARCH_SEQUENCE_LIST,
    RESEARCH_SEQUENCE_GRAPH,
    RESEARCH_SEQUENCE_END,
};

// The BGs that the proc shows behind every screen: the main engine's frame, and the sub engine's background and its
// pattern
#define RESEARCH_BG_MAIN_FRAME 1
#define RESEARCH_BG_SUB_BACK 4
#define RESEARCH_BG_SUB_PATTERN 5

// The buttons of the common touch rectangles
#define RESEARCH_COMMON_BUTTON_RETURN 0

// A rectangle of the touch screen, as the screens' tables give them, which they copy into TouchRects
typedef struct {
    u8 left;
    u8 right;
    u8 top;
    u8 bottom;
} ResearchRect;

// A cell actor of a screen: what goes in its CellActorSetup, its unit, and the indices of its resources in the screen's
// table
typedef struct {
    s16 x;
    s16 y;
    s16 sequence;
    u8 priority;
    u8 bgPriority;
    u32 unit;
    u32 chars;
    u32 palette;
    u32 cellAnims;
    u16 surface;
} ResearchActorSetup;

// A palette animation of a screen: the colors it animates, and how it runs when it is started
typedef struct {
    u16 *dst;
    const u16 *src;
    u8 count;
    u32 mode;
    // The color the animation blends toward
    u16 color;
} ResearchPaletteAnimSetup;

ResearchCommon *ResearchCommon_Create(HeapID heapId, GameSystem *gsys);
void ResearchCommon_Delete(ResearchCommon *common);
HeapID ResearchCommon_GetHeapID(ResearchCommon *common);
GameSystem *ResearchCommon_GetGameSystem(ResearchCommon *common);
GameData *ResearchCommon_GetGameData(ResearchCommon *common);
const TouchRect *ResearchCommon_GetTouchRects(ResearchCommon *common);
// Records the screen being shown, and keeps the one before it
void ResearchCommon_SetSequence(ResearchCommon *common, u32 seq);
// Whether the last screen was left by touch, so that the next one starts without its cursor
void ResearchCommon_SetTouchMode(ResearchCommon *common, BOOL touch);
u32 ResearchCommon_GetPreviousSequence(ResearchCommon *common);
BOOL ResearchCommon_GetTouchMode(ResearchCommon *common);
void ResearchCommon_UpdatePaletteAnim(ResearchCommon *common);
void ResearchCommon_StartPaletteAnim(ResearchCommon *common, u32 index);
void ResearchCommon_StopPaletteAnim(ResearchCommon *common);
void ResearchCommon_RestorePalette(ResearchCommon *common);
// Whether the screens must leave the Research Radar at once, which the proc sets from a flag of the game system
BOOL ResearchCommon_IsForceExit(ResearchCommon *common);
void ResearchCommon_SetForceExit(ResearchCommon *common);

#define RESEARCH_RADAR_BG_MAIN_TEXT 3
#define RESEARCH_RADAR_BG_SUB_TEXT 7
#define RESEARCH_RADAR_BG_SUB_TITLE 6

// A bitmap shown as an actor, with the text drawn into it, over a picture loaded from an archive when hasBase is set
typedef struct {
    u32 width;
    u32 height;
    u32 tileSize;
    u32 messageDataIndex;
    u32 stringId;
    u32 textX;
    u32 textY;
    u8 letterColor;
    u8 shadowColor;
    u8 backColor;
    u32 arcId;
    u32 fileId;
    BOOL hasBase;
} BitmapEntry;

// The actor of a bitmap: where it is, and its palette resource and offset
typedef struct {
    s16 x;
    s16 y;
    u32 palette;
    u32 paletteOffset;
    u8 priority;
    u8 bgPriority;
    u16 surface;
    u32 vramType;
} BmpOamEntry;

#endif // POKEBW2_APP_RESEARCH_RADAR_RESEARCH_RADAR_RESEARCH_COMMON_H
