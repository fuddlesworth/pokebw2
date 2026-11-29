#ifndef POKEBW2_APP_POKEMON_STATUS_POKEMON_STATUS_LOCAL_H
#define POKEBW2_APP_POKEMON_STATUS_POKEMON_STATUS_LOCAL_H

#include "types.h"
#include "app/pokemon_status/pokemon_status.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_message_data.h"
#include "pml/pml_multi_cell_sprite.h"
#include "struct_decls.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"

// The summary screen's work and the functions its files share. The ROM names p_status.c and the pages' files
// (p_sta_sub.c, p_sta_info.c, p_sta_ribbon.c, p_sta_skill.c and p_sta_oam.c); p_sta_sys.c, the screen's core, and
// ribbon.c, the ribbon table, are guessed names. So are the names of the fields and functions

// The palettes, characters and cell animations in PStatusWork's clResources
#define PSTA_RESOURCE_PLTT(i) (i)
#define PSTA_RESOURCE_CHAR(i) (12 + (i))
#define PSTA_RESOURCE_CELL(i) (25 + (i))
#define PSTA_RESOURCE_COUNT 38

#define PSTA_TYPE_COUNT 17

// PStatusWork.shownPage before the first page is drawn
#define PSTA_PAGE_NONE 4

// Which way PokemonStatus_FindPokemon looks
enum {
    PSTA_DIRECTION_UP,
    PSTA_DIRECTION_DOWN,
};

// The buttons of the bottom screen
enum {
    PSTA_BUTTON_INFO,
    PSTA_BUTTON_SKILL,
    PSTA_BUTTON_RIBBON,
    // Registers the page to the shortcut menu
    PSTA_BUTTON_SHORTCUT,
    PSTA_BUTTON_UP,
    PSTA_BUTTON_DOWN,
    PSTA_BUTTON_CLOSE,
    PSTA_BUTTON_BACK,
    PSTA_BUTTON_COUNT,
};

// What the proc's main function does
enum {
    PSTA_SEQUENCE_FADE_IN,
    PSTA_SEQUENCE_WAIT_FADE_IN,
    PSTA_SEQUENCE_EXIT,
    PSTA_SEQUENCE_WAIT_FADE_OUT,
    PSTA_SEQUENCE_MAIN,
};

// The mosaic that hides a change of page or Pokémon
enum {
    PSTA_MOSAIC_NONE,
    PSTA_MOSAIC_IN,
    PSTA_MOSAIC_REDRAW,
    PSTA_MOSAIC_OUT,
};

// A screen file and its data
typedef struct {
    NNSG2dScreenData *screen;
    void *file;
} PokemonStatusScreen;

// A text window of a page, in tiles
typedef struct {
    u8 x;
    u8 y;
    u8 width;
    u8 height;
} PokemonStatusWindowSetup;

// What PokemonStatusOam_CreateActor makes the sprites of a bitmap from: the bitmap is cut into 64x32 actors, which take
// the palette at its offset and the surface's OBJ mapping
typedef struct {
    GFLBitmap *bitmap;
    s16 x;
    s16 y;
    u32 palette;
    u32 paletteOffset;
    u8 priority;
    u8 bgPriority;
    u16 surface;
    // CELL_ACTOR_VRAM_MAIN or CELL_ACTOR_VRAM_SUB
    u32 vramType;
} PokemonStatusOamSetup;

struct PStatusWork {
    HeapID heapId;
    TCB *vblankTcb;
    PokemonStatusParam *param;
    BOOL isRedrawing;
    BOOL playCry;
    BOOL canForgetHm;
    u16 partyIndex;
    // The Pokémon on screen, 0xff for none
    u8 shownPartyIndex;
    u8 bgScrollFrames;
    u8 isTouch;
    u32 lastVBlankCount;
    s32 touchHit;
    u32 touchX;
    u32 touchY;
    u32 previousTouchX;
    u32 previousTouchY;
    BOOL isEgg;
    u32 happiness;
    BOOL hasRibbon;
    BOOL isInputEnabled;
    BOOL upPressed;
    BOOL downPressed;
    int seq;
    int exitResult;
    int page;
    int shownPage;
    BOOL shortcutRegistered[3];
    u32 unk6C;
    G3DCamera *camera;
    u32 unk74;
    MultiCellSpriteSystem *multiCellSpriteSystem;
    MsgData *messageData;
    Font *font;
    PrintQueue *printQueue;
    PStaSubWork *sub;
    PStaInfoWork *info;
    PStaSkillWork *skill;
    PStaRibbonWork *ribbon;
    u32 clResources[PSTA_RESOURCE_COUNT];
    u32 typeIconChars[PSTA_TYPE_COUNT];
    CellActorUnit *actorUnit;
    CellActor *buttons[PSTA_BUTTON_COUNT];
    CellActor *typeIcons[2];
    CellActor *pressedButton;
    u16 plttAnimPhase;
    // Six colors are copied here from OBJ palette RAM at the start, which runs over into cursorPltt. Never read
    u16 cursorPlttSrc[4];
    // The cursor's four animated colors
    u16 cursorPltt[4];
    u16 tabPlttSrc[2][16];
    u16 tabPltt[16];
    u16 buttonPltt[16];
    u16 buttonPlttSrc[16];
    // A party copy of the boxed Pokémon shown
    PartyPkm *boxPartyPkm;
    int mosaicState;
    u8 mosaicLevel;
};

// p_sta_sys.c
BOOL PokemonStatus_Init(PStatusWork *work);
BOOL PokemonStatus_Exit(PStatusWork *work);
int PokemonStatus_Main(PStatusWork *work);
void PokemonStatus_EnableInput(PStatusWork *work, BOOL enable);
BoxPkm *PokemonStatus_GetBoxPkm(PStatusWork *work);
PartyPkm *PokemonStatus_GetPartyPkm(PStatusWork *work);
void PokemonStatus_SetDecrypted(PStatusWork *work, BOOL decrypt);
void PokemonStatus_Print(PStatusWork *work, GFLBitmap *bitmap, u32 messageId, u16 x, u16 y, u16 color);
void PokemonStatus_PrintToWindow(PStatusWork *work, BmpWin *window, u32 messageId, u16 x, u16 y, u16 color);
void PokemonStatus_PrintCentered(PStatusWork *work, GFLBitmap *bitmap, u32 messageId, u16 x, u16 y, u16 color);
void PokemonStatus_PrintFormatted(PStatusWork *work, GFLBitmap *bitmap, WordSet *wordSet, u32 messageId, u16 x, u16 y,
                                  u16 color);
void PokemonStatus_PrintFormattedToWindow(PStatusWork *work, BmpWin *window, WordSet *wordSet, u32 messageId, u16 x,
                                          u16 y, u16 color);
void PokemonStatus_PrintFormattedRight(PStatusWork *work, GFLBitmap *bitmap, WordSet *wordSet, u32 messageId, u16 x,
                                       u16 y, u16 color);
void PokemonStatus_PrintFormattedRightToWindow(PStatusWork *work, BmpWin *window, WordSet *wordSet, u32 messageId,
                                               u16 x, u16 y, u16 color);

// p_sta_sub.c
PStaSubWork *PokemonStatusSub_Create(PStatusWork *work);
void PokemonStatusSub_Free(PStatusWork *work, PStaSubWork *sub);
void PokemonStatusSub_Main(PStatusWork *work, PStaSubWork *sub);
void PokemonStatusSub_LoadResources(PStatusWork *work, PStaSubWork *sub, ArcTool *arc);
void PokemonStatusSub_FreeResources(PStatusWork *work, PStaSubWork *sub);
void PokemonStatusSub_CreateActors(PStatusWork *work, PStaSubWork *sub);
void PokemonStatusSub_FreeActors(PStatusWork *work, PStaSubWork *sub);
void PokemonStatusSub_Load(PStatusWork *work, PStaSubWork *sub);
void PokemonStatusSub_Draw(PStatusWork *work, PStaSubWork *sub);
void PokemonStatusSub_Unload(PStatusWork *work, PStaSubWork *sub);
void PokemonStatusSub_Clear(PStatusWork *work, PStaSubWork *sub);

// p_sta_info.c
PStaInfoWork *PokemonStatusInfo_Create(PStatusWork *work);
void PokemonStatusInfo_Free(PStatusWork *work, PStaInfoWork *info);
void PokemonStatusInfo_Main(PStatusWork *work, PStaInfoWork *info);
void PokemonStatusInfo_LoadResources(PStatusWork *work, PStaInfoWork *info, ArcTool *arc);
void PokemonStatusInfo_FreeResources(PStatusWork *work, PStaInfoWork *info);
void PokemonStatusInfo_Load(PStatusWork *work, PStaInfoWork *info);
void PokemonStatusInfo_Draw(PStatusWork *work, PStaInfoWork *info);
void PokemonStatusInfo_Unload(PStatusWork *work, PStaInfoWork *info);
void PokemonStatusInfo_Clear(PStatusWork *work, PStaInfoWork *info);

// p_sta_ribbon.c
PStaRibbonWork *PokemonStatusRibbon_Create(PStatusWork *work);
void PokemonStatusRibbon_Free(PStatusWork *work, PStaRibbonWork *ribbon);
void PokemonStatusRibbon_Main(PStatusWork *work, PStaRibbonWork *ribbon);
void PokemonStatusRibbon_LoadResources(PStatusWork *work, PStaRibbonWork *ribbon, ArcTool *arc);
void PokemonStatusRibbon_FreeResources(PStatusWork *work, PStaRibbonWork *ribbon);
void PokemonStatusRibbon_CreateActors(PStatusWork *work, PStaRibbonWork *ribbon);
void PokemonStatusRibbon_FreeActors(PStatusWork *work, PStaRibbonWork *ribbon);
void PokemonStatusRibbon_Load(PStatusWork *work, PStaRibbonWork *ribbon);
void PokemonStatusRibbon_Draw(PStatusWork *work, PStaRibbonWork *ribbon);
void PokemonStatusRibbon_Unload(PStatusWork *work, PStaRibbonWork *ribbon);
void PokemonStatusRibbon_Clear(PStatusWork *work, PStaRibbonWork *ribbon);
void PokemonStatusRibbon_LoadPokemon(PStatusWork *work, PStaRibbonWork *ribbon);
void PokemonStatusRibbon_UnloadPokemon(PStatusWork *work, PStaRibbonWork *ribbon);

// p_sta_skill.c
PStaSkillWork *PokemonStatusSkill_Create(PStatusWork *work);
void PokemonStatusSkill_Free(PStatusWork *work, PStaSkillWork *skill);
void PokemonStatusSkill_Main(PStatusWork *work, PStaSkillWork *skill);
void PokemonStatusSkill_LoadResources(PStatusWork *work, PStaSkillWork *skill, ArcTool *arc);
void PokemonStatusSkill_FreeResources(PStatusWork *work, PStaSkillWork *skill);
void PokemonStatusSkill_CreateActors(PStatusWork *work, PStaSkillWork *skill);
void PokemonStatusSkill_FreeActors(PStatusWork *work, PStaSkillWork *skill);
void PokemonStatusSkill_Load(PStatusWork *work, PStaSkillWork *skill);
void PokemonStatusSkill_Draw(PStatusWork *work, PStaSkillWork *skill);
void PokemonStatusSkill_Unload(PStatusWork *work, PStaSkillWork *skill);
void PokemonStatusSkill_Clear(PStatusWork *work, PStaSkillWork *skill);
// The same for the page that picks a move to forget
void PokemonStatusSkill_LoadForget(PStatusWork *work, PStaSkillWork *skill);
void PokemonStatusSkill_DrawForget(PStatusWork *work, PStaSkillWork *skill);
void PokemonStatusSkill_UnloadForget(PStatusWork *work, PStaSkillWork *skill);
void PokemonStatusSkill_ClearForget(PStatusWork *work, PStaSkillWork *skill);

// p_sta_oam.c
PStaOam *PokemonStatusOam_Create(HeapID heapId, CellActorUnit *unit);
void PokemonStatusOam_Free(PStaOam *oam);
PStaOamActor *PokemonStatusOam_CreateActor(PStaOam *oam, const PokemonStatusOamSetup *setup);
void PokemonStatusOam_FreeActor(PStaOamActor *actor);
void PokemonStatusOam_SetVisible(PStaOamActor *actor, BOOL visible);
void PokemonStatusOam_Upload(PStaOamActor *actor);
void PokemonStatusOam_SetPosition(PStaOamActor *actor, s16 x, s16 y);
void PokemonStatusOam_SwapBitmaps(PStaOamActor *a, PStaOamActor *b);

// ribbon.c: the table of the 80 ribbons
enum {
    RIBBON_DATA_PARAM,
    RIBBON_DATA_ICON,
    RIBBON_DATA_PALETTE,
    RIBBON_DATA_NAME,
    RIBBON_DATA_DESCRIPTION,
    RIBBON_DATA_CATEGORY,
};

#define RIBBON_COUNT 80

// The groups that number the ribbons, named after their headings in the ribbon text, which follow the descriptions
enum {
    RIBBON_CATEGORY_LEAGUE,
    RIBBON_CATEGORY_CONTEST,
    RIBBON_CATEGORY_TOWER,
    RIBBON_CATEGORY_MEMORIAL,
    RIBBON_CATEGORY_GIFT,
    RIBBON_CATEGORY_COUNT,
};

u32 Ribbon_GetData(u32 ribbon, u32 field);
u32 Ribbon_GetDescription(u32 ribbon);

#endif // POKEBW2_APP_POKEMON_STATUS_POKEMON_STATUS_LOCAL_H
