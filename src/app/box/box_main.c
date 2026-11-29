// The ROM names this file box2_main.c.
#include "types.h"
#include "app/bag/bag.h"
#include "app/box/box_bg_window_frame.h"
#include "app/box/box_bmp.h"
#include "app/box/box_main.h"
#include "app/box/box_obj.h"
#include "app/box/box_search.h"
#include "app/box/box_sequence.h"
#include "app/box/box_ui.h"
#include "app/name_input/name_input_setup.h"
#include "app/pokemon_status/pokemon_status.h"
#include "constants/arc.h"
#include "constants/items.h"
#include "constants/pokemon.h"
#include "constants/sound.h"
#include "constants/species.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nitro/math.h"
#include "nitro/os.h"
#include "pml/pml_chatot_voice.h"
#include "pml/pml_item.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_pokemon_personal.h"
#include "system/game/game_data.h"
#include "system/save_data/save_data_box.h"
#include "system/save_data/save_data_dream_world.h"
#include "system/save_data/save_data_pokedex.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_bg_window_frame.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_cursor_move.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_palette_anim.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"
#include "text/system/box.h"

// The PC box's graphics setup, the moves of Pokémon between the boxes and the party, and the frames and buttons that
// slide in and out. Names are ours

// Phases of Box2Main_VFunctionPokemonMoveTouchParty, Box2Main_VFunctionPokemonMoveTouch,
// Box2Main_VFunctionRangeMoveTouch.
enum {
    BOX2_POKEMON_DRAG_CLOSE_MENU = 0,
    BOX2_POKEMON_DRAG_HELD = 1,
    BOX2_POKEMON_DRAG_PLACE_ICONS = 2,
    BOX2_POKEMON_DRAG_WAIT_FRAMES = 3,
    BOX2_POKEMON_DRAG_RETURN_SCROLL_LEFT = 4,
    BOX2_POKEMON_DRAG_RETURN_SCROLL_RIGHT = 5,
    BOX2_POKEMON_DRAG_SCROLL_LEFT = 6,
    BOX2_POKEMON_DRAG_SCROLL_RIGHT = 7,
    BOX2_POKEMON_DRAG_LIST_SCROLL_UP = 8,
    BOX2_POKEMON_DRAG_LIST_SCROLL_DOWN = 9,
    BOX2_POKEMON_DRAG_OPEN_BOX_LIST = 10,
    BOX2_POKEMON_DRAG_CLOSE_BOX_LIST = 11,
    BOX2_POKEMON_DRAG_OPEN_PARTY = 12,
    BOX2_POKEMON_DRAG_CLOSE_PARTY = 13,
    BOX2_POKEMON_DRAG_CANCEL_CLOSE_BOX_LIST = 14,
    BOX2_POKEMON_DRAG_CANCEL_OPEN_PARTY = 15,
    BOX2_POKEMON_DRAG_FINISH = 16,
};

// Phases of Box2Main_VFunctionPartyPokemonFreeSort, Box2Main_VFunctionPartyInPokemonMove,
// Box2Main_VFunctionPartyOutPutKey.
enum {
    BOX2_POKEMON_ANIMATION_PREPARE = 0,
    BOX2_POKEMON_ANIMATION_ANIMATE = 1,
};

// Phases of Box2Main_VFunctionPartyOutTouch.
enum {
    BOX2_PARTY_OUT_DRAG_CLOSE_MENU = 0,
    BOX2_PARTY_OUT_DRAG_HELD = 1,
    BOX2_PARTY_OUT_DRAG_SCROLL_LEFT = 2,
    BOX2_PARTY_OUT_DRAG_SCROLL_RIGHT = 3,
    BOX2_PARTY_OUT_DRAG_RETURN_ICONS = 4,
    BOX2_PARTY_OUT_DRAG_WAIT_MENU_RETURN = 5,
    BOX2_PARTY_OUT_DRAG_MOVE_TO_TRAY = 6,
    BOX2_PARTY_OUT_DRAG_WAIT_PARTY = 7,
    BOX2_PARTY_OUT_DRAG_FINISH = 8,
};

// Phases of Box2Main_VFunctionPartyInTouch.
enum {
    BOX2_PARTY_IN_DRAG_CLOSE_MENU = 0,
    BOX2_PARTY_IN_DRAG_HELD = 1,
    BOX2_PARTY_IN_DRAG_RETURN_ICONS = 2,
    BOX2_PARTY_IN_DRAG_REOPEN_MENU = 3,
    BOX2_PARTY_IN_DRAG_WAIT_MENU = 4,
    BOX2_PARTY_IN_DRAG_MOVE_TO_PARTY = 5,
    BOX2_PARTY_IN_DRAG_WAIT_PARTY = 6,
    BOX2_PARTY_IN_DRAG_FINISH = 7,
};

// Phases of Box2Main_VFunctionPokemonMoveGetKey.
enum {
    BOX2_POKEMON_PICK_KEY_START = 0,
    BOX2_POKEMON_PICK_KEY_LOWER_HAND = 1,
    BOX2_POKEMON_PICK_KEY_GRAB = 2,
    BOX2_POKEMON_PICK_KEY_RAISE_HAND = 3,
};

// Phases of Box2Main_VFunctionPokemonMovePutKey.
enum {
    BOX2_POKEMON_DROP_KEY_CHECK_DESTINATION = 0,
    BOX2_POKEMON_DROP_KEY_BEGIN_MOVE = 1,
    BOX2_POKEMON_DROP_KEY_RETURN_SCROLL_LEFT = 2,
    BOX2_POKEMON_DROP_KEY_RETURN_SCROLL_RIGHT = 3,
    BOX2_POKEMON_DROP_KEY_MOVE_ICONS = 4,
    BOX2_POKEMON_DROP_KEY_CLOSE_BOX_LIST = 5,
    BOX2_POKEMON_DROP_KEY_OPEN_PARTY = 6,
};

// Phases of Box2Main_VFunctionItemArrangeMenuClose.
enum {
    BOX2_ITEM_MENU_CLOSE_SHOW_ICON = 0,
    BOX2_ITEM_MENU_CLOSE_WAIT_MOVE = 1,
};

// Phases of Box2Main_VFunctionItemArrangeGetTouch, Box2Main_VFunctionItemArrangeBoxPartyGetTouch.
enum {
    BOX2_ITEM_DRAG_SHOW_ICON = 0,
    BOX2_ITEM_DRAG_WAIT_ICON_SHOW = 1,
    BOX2_ITEM_DRAG_HELD = 2,
    BOX2_ITEM_DRAG_SCROLL_LEFT = 3,
    BOX2_ITEM_DRAG_SCROLL_RIGHT = 4,
    BOX2_ITEM_DRAG_RETURN_SCROLL_LEFT = 5,
    BOX2_ITEM_DRAG_RETURN_SCROLL_RIGHT = 6,
    BOX2_ITEM_DRAG_PLACE_WITH_PARTY = 7,
    BOX2_ITEM_DRAG_PLACE_WITH_MENU = 8,
    BOX2_ITEM_DRAG_HIDE_ICON = 9,
    BOX2_ITEM_DRAG_WAIT_ICON_HIDE = 10,
    BOX2_ITEM_DRAG_WAIT_FRAMES = 11,
};

// Phases of Box2Main_VFunctionItemArrangeMenuOpen, Box2Main_VFunctionItemArrangeFrameMove.
enum {
    BOX2_ITEM_MENU_TRANSITION_HIDE_ICON = 0,
    BOX2_ITEM_MENU_TRANSITION_WAIT_MOVE = 1,
    BOX2_ITEM_MENU_TRANSITION_FINISH = 2,
};

// Phases of Box2Main_VFunctionItemIconHide.
enum {
    BOX2_ITEM_HIDE_START = 0,
    BOX2_ITEM_HIDE_WAIT_ANIMATION = 1,
};

// Phases of Box2Main_VFunctionItemArrangePartyGetTouch.
enum {
    BOX2_ITEM_PARTY_DRAG_SHOW_ICON = 0,
    BOX2_ITEM_PARTY_DRAG_WAIT_ICON_SHOW = 1,
    BOX2_ITEM_PARTY_DRAG_HELD = 2,
    BOX2_ITEM_PARTY_DRAG_SCROLL_LEFT = 3,
    BOX2_ITEM_PARTY_DRAG_SCROLL_RIGHT = 4,
    BOX2_ITEM_PARTY_DRAG_RETURN_SCROLL_LEFT = 5,
    BOX2_ITEM_PARTY_DRAG_RETURN_SCROLL_RIGHT = 6,
    BOX2_ITEM_PARTY_DRAG_PLACE = 7,
    BOX2_ITEM_PARTY_DRAG_HIDE_ICON = 8,
    BOX2_ITEM_PARTY_DRAG_WAIT_ICON_HIDE = 9,
    BOX2_ITEM_PARTY_DRAG_FINISH = 10,
};

// Phases of Box2Main_VFunctionItemIconPutBack.
enum {
    BOX2_ITEM_PUT_BACK_SHOW_ICON = 0,
    BOX2_ITEM_PUT_BACK_WAIT_ICON_SHOW = 1,
    BOX2_ITEM_PUT_BACK_BEGIN_RETURN = 2,
    BOX2_ITEM_PUT_BACK_WAIT_RETURN = 3,
    BOX2_ITEM_PUT_BACK_HIDE_ICON = 4,
    BOX2_ITEM_PUT_BACK_WAIT_ICON_HIDE = 5,
    BOX2_ITEM_PUT_BACK_FINISH = 6,
};

// Phases of Box2Main_VFunctionItemArrangeGetKey.
enum {
    BOX2_ITEM_PICK_KEY_SHOW_ICON = 0,
    BOX2_ITEM_PICK_KEY_WAIT_ICON_SHOW = 1,
    BOX2_ITEM_PICK_KEY_START_PICK = 2,
    BOX2_ITEM_PICK_KEY_LOWER_HAND = 3,
    BOX2_ITEM_PICK_KEY_GRAB = 4,
    BOX2_ITEM_PICK_KEY_RAISE_HAND = 5,
};

// Phases of Box2Main_VFunctionItemArrangePutKey.
enum {
    BOX2_ITEM_DROP_KEY_START = 0,
    BOX2_ITEM_DROP_KEY_LOWER_ITEM = 1,
    BOX2_ITEM_DROP_KEY_RELEASE = 2,
    BOX2_ITEM_DROP_KEY_WAIT_ICON_HIDE = 3,
    BOX2_ITEM_DROP_KEY_FINISH = 4,
};

// Phases of Box2Main_VFunctionItemArrangeKeyCancel.
enum {
    BOX2_ITEM_CANCEL_KEY_CHECK_TRAY = 0,
    BOX2_ITEM_CANCEL_KEY_BEGIN_RETURN = 1,
    BOX2_ITEM_CANCEL_KEY_RETURN_SCROLL_LEFT = 2,
    BOX2_ITEM_CANCEL_KEY_RETURN_SCROLL_RIGHT = 3,
    BOX2_ITEM_CANCEL_KEY_WAIT_RETURN = 4,
    BOX2_ITEM_CANCEL_KEY_HIDE_ICON = 5,
    BOX2_ITEM_CANCEL_KEY_WAIT_ICON_HIDE = 6,
    BOX2_ITEM_CANCEL_KEY_FINISH = 7,
};

// Phases of Box2Main_VFunctionItemArrangeMenuCancel.
enum {
    BOX2_ITEM_MENU_CANCEL_WAIT_ICON = 0,
    BOX2_ITEM_MENU_CANCEL_RETURN_ITEM = 1,
};

// Phases of Box2Main_ButtonAnimMain.
enum {
    BOX2_BUTTON_ANIM_PRESS = 0,
    BOX2_BUTTON_ANIM_WAIT_PRESS = 1,
    BOX2_BUTTON_ANIM_RELEASE_DELAY = 2,
};

// No held icon destination has been recorded in PokemonIconBufPositionChange.
#define BOX2_HELD_POSITION_NONE 65535

static void Box2Main_VBlank(TCB *tcb, void *data);
static void PokemonDataSwapBoxParty(Box2SystemWork *syswk, Box2PokemonMoveData *box, Box2PokemonMoveData *party);
static void PokemonDataMoveBoxToParty(Box2SystemWork *syswk, Box2PokemonMoveData *box);
static void PokemonDataMovePartyToBox(Box2SystemWork *syswk, Box2PokemonMoveData *party);
static void PokemonDataSwapParty(Box2SystemWork *syswk, Box2PokemonMoveData *party);
static void PokemonDataMoveParty(Box2SystemWork *syswk, Box2PokemonMoveData *party);
static void PokemonDataSortParty(Box2SystemWork *syswk, Box2PokemonMoveWork *work);
static u32 PokemonDataMoveToTray(Box2SystemWork *syswk, u32 tray, u32 pos, u32 dstTray);
static void PokemonDataRangeMoveToTray(Box2SystemWork *syswk, u32 tray, u32 pos, u32 dstTray);
static void PokemonDataPartyMoveToTray(Box2SystemWork *syswk, u32 pos, u32 dstTray);
static void PokemonChangeForme(Box2SystemWork *syswk, BoxPkm *pkm, u32 forme);
static void PokemonFormChangeShaymin(Box2SystemWork *syswk, u32 putPosition, u32 getPosition, u32 tray);
static void PokemonIconRangeMove(Box2SystemWork *syswk, Box2PokemonMoveData *data, u32 cnt, unsigned int x,
                                 unsigned int y, unsigned int width);
static BOOL Box2Main_VFunctionRangePokemonMove(Box2SystemWork *syswk);
static BOOL Box2Main_VFunctionGetPokemonMove(Box2SystemWork *syswk);
static BOOL Box2Main_VFunctionPokemonMoveParty(Box2SystemWork *syswk);
static BOOL Box2Main_IsEggFree(Box2SystemWork *syswk, u32 pos, u32 tray);
static BOOL Box2Main_PokemonMoveCheck(Box2SystemWork *syswk, u32 getPosition, u32 putPosition);
static BOOL Box2Main_PartyOutCheck(Box2SystemWork *syswk, u32 pos, u32 putPosition);
static inline void PokemonIconMoveVector(Box2PokemonMoveData *data, s16 *x, s16 *y);
static void PokemonIconMoveParamMake(Box2SystemWork *syswk, Box2PokemonMoveData *data);
static void PokemonIconChgParamMake(Box2SystemWork *syswk, Box2PokemonMoveData *data);
static void PokemonIconMoveSubParamMake(Box2SystemWork *syswk, Box2PokemonMoveData *data);
static BOOL Box2Main_RangeMailCheck(Box2SystemWork *syswk, u32 index);
static void PokemonIconChgDataMake(Box2SystemWork *syswk, u32 getPosition, u32 putPosition);
static BOOL PokemonIconMoveDataMake(Box2SystemWork *syswk, u32 getPosition, u32 putPosition);
static void PokemonIconPartyOutDataMake(Box2SystemWork *syswk, u32 getPosition, u32 putPosition);
static void PokemonIconPartyInDataMake(Box2SystemWork *syswk, u32 getPosition, u32 putPosition);
static u32 Box2Main_GetPokemonMoveDest(Box2SystemWork *syswk, u32 iconPosition);
static void PokemonIconFreeDataMake(Box2SystemWork *syswk, u32 pos);
static void PokemonIconBufPositionChange(Box2SystemWork *syswk, Box2PokemonMoveWork *work);
static void PokemonIconBufPositionChangeRange(Box2SystemWork *syswk, Box2PokemonMoveWork *work);
static void PokemonIconBufPositionChangeAll(Box2SystemWork *syswk, Box2PokemonMoveWork *work);
static int PokemonFreeMoveCheck(u16 move);
static void Box2Main_ItemIconTouchMove(Box2AppWork *app, u32 x, u32 y);
static void ItemIconMoveMakeCore(Box2SystemWork *syswk, u32 setPosition, u32 putPosition, u32 mvMode, BOOL hand);
static void Box2Main_ItemIconMoveMakeScroll(Box2SystemWork *syswk, u32 mvMode);
static void Box2Main_ItemIconMoveMakeHand(Box2SystemWork *syswk, u32 setPosition, u32 putPosition, u32 mvMode);
static void Box2Main_ItemIconMoveMake(Box2SystemWork *syswk, u32 putPosition, u32 mvMode);
static BOOL ItemIconMoveMain(Box2SystemWork *syswk, BOOL hand);
static BOOL Box2Main_VFunctionItemIconMoveHand(Box2SystemWork *syswk);
static BOOL Box2Main_VFunctionItemIconMove(Box2SystemWork *syswk);
static void WallCharLoad(Box2SystemWork *syswk, u32 wallpaper, u32 offset);
static void WallPaletteLoad(Box2SystemWork *syswk, u32 wallpaper, u32 palette);
static void WallScreenLoad(Box2SystemWork *syswk, u32 wallpaper, u32 x, u32 charOffset, u32 palette);
static void WallGraphicSet(Box2SystemWork *syswk, u32 wallpaper, u32 x, u32 charOffset, u32 palette);
static Box2PokemonInfo *PokemonInfoDataMake(BoxPkm *pkm);
static void PokemonInfoDataFree(Box2PokemonInfo *info);
static void PokemonInfoPutModeNormal(Box2SystemWork *syswk, Box2PokemonInfo *info);
static void MarkingPut(Box2SystemWork *syswk, u32 base, u32 mark);
static void Box2Main_MarkingOff(Box2AppWork *app);
static void PokemonInfoIconPut(Box2AppWork *app, Box2PokemonInfo *info);
static BOOL AreaCheck(int x, int y, const Box2Area *area);
static u32 TrayPokemonPutAreaCheck(s16 x, s16 y);
static u32 PartyPokemonPutAreaCheck(s16 x, s16 y, const Box2Area *areas);
static u32 BoxMovePutAreaCheck(Box2SystemWork *syswk, s16 x, s16 y);
static void PokemonIconRangeTouchMove(Box2SystemWork *syswk, u32 x, u32 y);
static void PokemonDataRangeMoveBox(Box2SystemWork *syswk, u32 getPosition, u32 putPosition);

// MWCC sorts static data by size, unstably, so these are declared in the order that lays them out as the ROM has
// them
static const BGSystemVRAMConfig sVramBanks = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_128_D,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,  GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_128K,
};

// Where the party's Pokémon are, with the party's frame on the right and on the left
static const Box2Area sPartyPokemonDropAreasRight[PARTY_SIZE] = {
    { 178, 209, 58, 81 },  { 214, 245, 66, 89 },   { 178, 209, 90, 113 },
    { 214, 245, 98, 121 }, { 178, 209, 122, 145 }, { 214, 245, 130, 153 },
};
static const Box2Area sPartyPokemonDropAreasLeft[PARTY_SIZE] = {
    { 26, 57, 58, 81 },  { 62, 93, 66, 89 },   { 26, 57, 90, 113 },
    { 62, 93, 98, 121 }, { 26, 57, 122, 145 }, { 62, 93, 130, 153 },
};

// Where the tray's Pokémon are on the lower screen
static const Box2Area sTrayPokemonArea = { 8, 159, 40, 159 };

void Box2Main_InitVBlank(Box2SystemWork *syswk) {
    syswk->app->vtask = GFL_VBlankTCBAdd(Box2Main_VBlank, syswk, 0);
}

void Box2Main_ExitVBlank(Box2SystemWork *syswk) {
    GFL_TCBRemove(syswk->app->vtask);
}

static void Box2Main_VBlank(TCB *tcb, void *data) {
    Box2SystemWork *syswk = data;

    Box2Bmp_FlushChars(syswk->app);
    GFL_BGSystemUpdate();
    CellActorSystem_VBlank();
    PaletteFade_Transfer(syswk->app->paletteFade);
    OS_SetIrqCheckFlag(OS_IE_V_BLANK);
}

void Box2Main_VFunctionSet(Box2AppWork *app, Box2VFunction func) {
    app->vfunk.seq = 0;
    app->vfunk.cnt = 0;
    app->vfunk.func = func;
    app->vfunk.freq = NULL;
}

void Box2Main_VFunctionRequest(Box2AppWork *app, Box2VFunction func) {
    app->vfunk.freq = func;
}

void Box2Main_VFunctionRequestSet(Box2AppWork *app) {
    Box2Main_VFunctionSet(app, app->vfunk.freq);
}

void Box2Main_InitVramBanks(void) {
    GFL_BGSystemInitVRAM(GX_VRAM_LCDC_NONE);
    GFL_BGSystemSetVRAMBanks(&sVramBanks);
}

const BGSystemVRAMConfig *Box2Main_GetVramBanks(void) {
    return &sVramBanks;
}

void Box2Main_InitBg(Box2SystemWork *syswk) {
    GFL_BGSystemCreate(HEAPID_BOX2_APP);

    {
        BGSystemLCDConfig config = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_2D };
        GFL_BGSystemSetLCDConfig(&config);
    }

    // Main screen
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xf800),
            GX_BG_CHARBASE(0x18000),
            0x8000,
            GX_BG_EXTPLTT_01,
            0,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(0, &setup, BGMODE_TEXT);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xf000),
            GX_BG_CHARBASE(0x10000),
            0x8000,
            GX_BG_EXTPLTT_01,
            1,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(1, &setup, BGMODE_TEXT);
        GFL_BGSystemClearScript(1);
        GFL_BGSystemClearCharCore(1, 0x20, 0, HEAPID_BOX2_APP);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xe800),
            GX_BG_CHARBASE(0x08000),
            0x8000,
            GX_BG_EXTPLTT_01,
            2,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(2, &setup, BGMODE_TEXT);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x1000,
            0,
            BGRES_512x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xd800),
            GX_BG_CHARBASE(0x00000),
            0x8000,
            GX_BG_EXTPLTT_01,
            3,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(3, &setup, BGMODE_TEXT);
    }

    // Sub screen
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xf800),
            GX_BG_CHARBASE(0x10000),
            0x8000,
            GX_BG_EXTPLTT_01,
            1,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(4, &setup, BGMODE_TEXT);
        GFL_BGSystemClearScript(4);
        GFL_BGSystemClearCharCore(4, 0x20, 0, HEAPID_BOX2_APP);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x1000,
            0,
            BGRES_256x512,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xe800),
            GX_BG_CHARBASE(0x00000),
            0x8000,
            GX_BG_EXTPLTT_01,
            2,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(5, &setup, BGMODE_TEXT);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xe000),
            GX_BG_CHARBASE(0x18000),
            0x8000,
            GX_BG_EXTPLTT_01,
            0,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(6, &setup, BGMODE_TEXT);
        GFL_BGSystemClearScript(6);
        GFL_BGSystemClearCharCore(6, 0x20, 0, HEAPID_BOX2_APP);
    }

    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2, TRUE);
}

void Box2Main_ExitBg(Box2SystemWork *syswk) {
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3, FALSE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2, FALSE);
    GFL_BGSystemReleaseBG(6);
    GFL_BGSystemReleaseBG(5);
    GFL_BGSystemReleaseBG(4);
    GFL_BGSystemReleaseBG(3);
    GFL_BGSystemReleaseBG(2);
    GFL_BGSystemReleaseBG(1);
    GFL_BGSystemReleaseBG(0);
    GFL_BGSystemFree();
}

void Box2Main_LoadBgGraphics(Box2SystemWork *syswk) {
    ArcTool *arc;
    ArcTool *uiArc;
    u32 charOffset;
    u16 *src;
    u16 *dst;
    u32 i;

    arc = GFL_ArcSystemCreateFileHandle(ARCID_BOX2, HEAPID_BOX2_APP);
    GFL_BGSystemLoadArcNCGRStatic(arc, 12, 1, 0, 0, TRUE, HEAPID_BOX2_APP);
    GFL_BGSystemLoadArcNCGRDynamic(arc, 3, 2, 0, TRUE, HEAPID_BOX2_APP);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 2, 2, 0, 0, TRUE, HEAPID_BOX2_APP);
    GFL_BGSystemLoadArcNCGRStatic(arc, 1, 3, 0, 0, TRUE, HEAPID_BOX2_APP);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 0, 3, 0, 0, TRUE, HEAPID_BOX2_APP);
    GFL_G2DIOLoadArcNCLRDefault(arc, 4, 0, 0, 0x80, HEAPID_BOX2_APP);
    GFL_BGSystemLoadArcNCGRStatic(arc, 62, 1, 0x3e8, 0x300, TRUE, HEAPID_BOX2_APP);
    GFL_G2DIOLoadArcNCLRDefault(arc, 63, 0, 0x180, 0x40, HEAPID_BOX2_APP);

    {
        NNSG2dPaletteData *palette;
        void *buf = GFL_G2DIOReadNCLR(getUINarcIdx(), 31, &palette, HEAPID_TAIL(HEAPID_BOX2_APP));
        u8 *colors = palette->pRawData;
        u32 offset = 0x194;

        GFL_BGSystemUploadStdPalette(0, colors + 0x34, 4, offset);
        colors += 0x14;
        offset += 0x20;
        GFL_BGSystemUploadStdPalette(0, colors, 4, offset);
        GFL_HeapFree(buf);
    }

    GFL_BGSystemLoadArcNCGRStatic(arc, 6, 5, 0, 0, TRUE, HEAPID_BOX2_APP);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 5, 5, 0, 0, TRUE, HEAPID_BOX2_APP);
    GFL_BGSystemLoadArcNCGRStatic(arc, 6, 6, 0, 0, TRUE, HEAPID_BOX2_APP);
    GFL_G2DIOLoadArcNCLRDefault(arc, 7, 4, 0, 0, HEAPID_BOX2_APP);
    GFL_ArcToolFree(arc);

    // The bar at the bottom of the main screen, which BG 2 copies
    uiArc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), HEAPID_BOX2_APP);
    GFL_BGSystemLoadArcNCGRDynamic(uiArc, AppMenuCommon_GetBarBgCharFile(), 0, 0, FALSE, HEAPID_BOX2_APP);
    GFL_G2DIOLoadArcNCLRDefault(uiArc, AppMenuCommon_GetBarBgPaletteFile(), 0, 0xe0, 0x20, HEAPID_BOX2_APP);
    loadBGScreenToVramByFileNoReserveNegAlign(uiArc, AppMenuCommon_GetBarScreenFile(), 0, 0, 0, FALSE, HEAPID_BOX2_APP);
    GFL_BGSystemSetScriptPaletteNumber(0, 0, 21, 32, 3, 7);
    GFL_BGSystemQueueScriptLoad(0);
    charOffset = GFL_BGSystemLoadArcNCGRDynamic(uiArc, AppMenuCommon_GetBarBgCharFile(), 2, 0, FALSE, HEAPID_BOX2_APP);
    GFL_ArcToolFree(uiArc);

    src = GFL_BGSystemIsScriptHeapExists(0);
    dst = GFL_BGSystemIsScriptHeapExists(2);
    for (i = 0; i < 32 * 3; i++) {
        dst[21 * 32 + i] = src[21 * 32 + i] + charOffset;
    }
    GFL_BGSystemQueueScriptLoad(2);

    syswk->app->cursorChars = LoadCursorImageEndOfHeap(0, 10, 0, HEAPID_BOX2_APP);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 0, 0x160, 0x20, HEAPID_BOX2_APP);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 4, 0x1e0, 0x20, HEAPID_BOX2_APP);
}

void Box2Main_InitPaletteFade(Box2SystemWork *syswk) {
    syswk->app->paletteFade = PaletteFade_Create(HEAPID_BOX2_APP);
    PaletteFade_AllocBuffer(syswk->app->paletteFade, 0, 0x200, HEAPID_BOX2_APP);
}

void Box2Main_ExitPaletteFade(Box2SystemWork *syswk) {
    PaletteFade_FreeBuffer(syswk->app->paletteFade, 0);
    PaletteFade_Free(syswk->app->paletteFade);
}

void Box2Main_SetBlendAlpha(BOOL enabled) {
    if (enabled == TRUE) {
        G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_NONE,
                           GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG3 | GX_BLEND_PLANEMASK_BD, 6, 10);
    } else {
        G2_BlendNone();
    }
}

void Box2Main_InitMessage(Box2SystemWork *syswk) {
    syswk->app->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_BOX, HEAPID_BOX2_APP);
    syswk->app->font = GFL_FontCreate(ARCID_FONT, 0, 1, FALSE, HEAPID_BOX2_APP);
    syswk->app->smallFont = GFL_FontCreate(ARCID_FONT, 3, 0, FALSE, HEAPID_BOX2_APP);
    syswk->app->wordSet = GFL_WordSetSystemCreateDefault(HEAPID_BOX2_APP);
    syswk->app->printQueue = PrintQueue_Create(0x800, HEAPID_BOX2_APP);
    syswk->app->expandBuf = GFL_StringBufCreate(0x400, HEAPID_BOX2_APP);
}

void Box2Main_ExitMessage(Box2SystemWork *syswk) {
    GFL_StringBufFree(syswk->app->expandBuf);
    PrintQueue_Free(syswk->app->printQueue);
    GFL_WordSetSystemFree(syswk->app->wordSet);
    GFL_FontFree(syswk->app->smallFont);
    GFL_FontFree(syswk->app->font);
    GFL_MessageDataFree(syswk->app->messageData);
}

void Box2Main_InitYesNumber(Box2SystemWork *syswk) {
    syswk->app->yesNoItems[0].str = GFL_MessageDataLoadStringBufferNew(syswk->app->messageData, Box_Text_Yes);
    syswk->app->yesNoItems[0].color = 0x39e3;
    syswk->app->yesNoItems[0].type = 0;
    syswk->app->yesNoItems[1].str = GFL_MessageDataLoadStringBufferNew(syswk->app->messageData, Box_Text_No_2);
    syswk->app->yesNoItems[1].color = 0x39e3;
    syswk->app->yesNoItems[1].type = 0;
    syswk->app->yesNoResource =
        AppTaskMenuResource_Create(0, 8, syswk->app->font, syswk->app->printQueue, HEAPID_BOX2_APP);
}

void Box2Main_ExitYesNumber(Box2SystemWork *syswk) {
    AppTaskMenuResource_Free(syswk->app->yesNoResource);
    GFL_StringBufFree(syswk->app->yesNoItems[1].str);
    GFL_StringBufFree(syswk->app->yesNoItems[0].str);
}

void Box2Main_OpenYesNumber(Box2SystemWork *syswk, u32 pos) {
    AppTaskMenuInit param;

    param.heapId = HEAPID_BOX2_APP;
    param.itemCount = 2;
    param.items = syswk->app->yesNoItems;
    param.positionType = APP_TASKMENU_POSITION_BOTTOM_RIGHT;
    param.x = 32;
    param.y = 18;
    param.width = 8;
    param.height = 3;
    if (CursorMove_IsCursorVisible(syswk->app->cursorMove) == TRUE) {
        GCTX_HIDSetUsingTouch(FALSE);
    } else {
        GCTX_HIDSetUsingTouch(TRUE);
    }
    syswk->app->yesNoMenu = AppTaskMenu_Create(&param, syswk->app->yesNoResource);
    AppTaskMenu_SetCursorPosition(syswk->app->yesNoMenu, pos);
}

BOOL Box2Main_ButtonAnimMain(Box2SystemWork *syswk) {
    Box2ButtonAnim *bawk = &syswk->app->bawk;

    switch (bawk->seq) {
    case BOX2_BUTTON_ANIM_PRESS:
        if (bawk->mode == BOX2_BUTTON_ANIM_MODE_OBJ) {
            Box2Obj_SetAnimAndPlay(syswk->app, bawk->id, bawk->palette1);
        } else {
            GFL_BGSystemSetScriptPaletteNumber(bawk->id, bawk->px, bawk->py, bawk->sx, bawk->sy, bawk->palette1);
            GFL_BGSystemQueueScriptLoad(bawk->id);
        }
        bawk->seq++;
        break;
    case BOX2_BUTTON_ANIM_WAIT_PRESS:
        if (bawk->mode == BOX2_BUTTON_ANIM_MODE_OBJ) {
            if (Box2Obj_IsAnimActive(syswk->app, bawk->id) == FALSE) {
                return FALSE;
            }
        } else {
            bawk->cnt++;
            if (bawk->cnt == 4) {
                GFL_BGSystemSetScriptPaletteNumber(bawk->id, bawk->px, bawk->py, bawk->sx, bawk->sy, bawk->palette2);
                GFL_BGSystemQueueScriptLoad(bawk->id);
                bawk->cnt = 0;
                bawk->seq++;
            }
        }
        break;
    case BOX2_BUTTON_ANIM_RELEASE_DELAY:
        bawk->cnt++;
        if (bawk->cnt == 2) {
            return FALSE;
        }
        break;
    }
    return TRUE;
}

void Box2Main_SetFrameButtonAnim(Box2SystemWork *syswk, u32 frame) {
    s8 px, py;
    u16 sx, sy;

    BGWindowFrame_GetPosition(syswk->app->bgWindowFrame, frame, &px, &py);
    BGWindowFrame_GetSize(syswk->app->bgWindowFrame, frame, &sx, &sy);
    syswk->app->bawk.mode = BOX2_BUTTON_ANIM_MODE_BG;
    syswk->app->bawk.id = BGWindowFrame_GetBG(syswk->app->bgWindowFrame, frame);
    syswk->app->bawk.palette1 = 13;
    syswk->app->bawk.palette2 = 12;
    syswk->app->bawk.seq = 0;
    syswk->app->bawk.cnt = 0;
    syswk->app->bawk.px = px;
    syswk->app->bawk.py = py;
    syswk->app->bawk.sx = sx;
    syswk->app->bawk.sy = sy;
}

void Box2Main_InitSettings(Box2SystemWork *syswk) {
    syswk->closeButtonState = BOX2_BUTTON_ENABLED;
    syswk->backButtonState = BOX2_BUTTON_ENABLED;
    syswk->summaryButtonState = BOX2_BUTTON_HIDDEN;
    if (syswk->param->mode == BOX2_MODE_MOVE_POKEMON || syswk->param->mode == BOX2_MODE_BATTLE_BOX) {
        syswk->searchButtonState = BOX2_BUTTON_ENABLED;
    } else {
        syswk->searchButtonState = BOX2_BUTTON_HIDDEN;
    }
}

void Box2Main_PutMessageFrame(Box2SystemWork *syswk) {
    Box2Obj_SetButtons(syswk, syswk->backButtonState, syswk->closeButtonState, syswk->summaryButtonState,
                       syswk->searchButtonState);
    Box2Frame_PutMessage(syswk->app->bgWindowFrame);
}

void Box2Main_ScrollTray(Box2SystemWork *syswk, BOOL right) {
    if (right == FALSE) {
        if (syswk->tray == 0) {
            syswk->tray = syswk->trayMax - 1;
        } else {
            syswk->tray = syswk->tray - 1;
        }
        Box2Obj_SetAnim(syswk->app, BOX2_ACTOR_SCROLL_LEFT, 2);
    } else {
        if (syswk->tray == syswk->trayMax - 1) {
            syswk->tray = 0;
        } else {
            syswk->tray = syswk->tray + 1;
        }
        Box2Obj_SetAnim(syswk->app, BOX2_ACTOR_SCROLL_RIGHT, 4);
    }
    Box2Obj_LoadTrayPokemonIcons(syswk, syswk->tray);
    Box2Main_WallPaperSet(syswk, Box2Main_GetWallPaperNumber(syswk, syswk->tray), right);
}

void Box2Main_StartBoxListScroll(Box2SystemWork *syswk, u32 mv) {
    syswk->trayScroll = Box2Main_GetTrayScroll(syswk, mv);
    Box2Obj_StartHighlightScroll(syswk, mv);
    Box2Obj_ShowBoxNameFrame(syswk, 0, FALSE);
}

void Box2Main_OpenBoxList(Box2SystemWork *syswk) {
    Box2Obj_ResetBoxList(syswk);
    Box2Obj_HideTrayHighlight(syswk->app);
    Box2Obj_PlaceTrayHighlight(syswk);
    Box2Bmp_DrawScrolledTrayName(syswk, 0);
    Box2Frame_SlideBoxListIn(syswk->app->bgWindowFrame);
}

// Whether the way from one tray to another is shorter going right
BOOL Box2Main_IsTrayScrollRight(Box2SystemWork *syswk, u32 from, u32 to) {
    u32 diff = MATH_ABS((s32)(from - to));

    if (from > to) {
        if (diff < syswk->trayMax / 2) {
            return FALSE;
        }
        return TRUE;
    }
    if (diff >= syswk->trayMax / 2) {
        return FALSE;
    }
    return TRUE;
}

void Box2Main_ShowCursor(Box2SystemWork *syswk) {
    GCTX_HIDSetUsingTouch(FALSE);
    if (CursorMove_IsCursorVisible(syswk->app->cursorMove) == FALSE) {
        CursorMove_SetCursorVisible(syswk->app->cursorMove, TRUE);
    }
}

u32 Box2Main_GetPokemonParam(Box2SystemWork *syswk, u16 pos, u16 tray, u32 param, void *buf) {
    if (pos >= BOX2_PARTY_POSITION) {
        if (pos >= BOX2_PARTY_POSITION) {
            pos -= BOX2_PARTY_POSITION;
        }
        if (PokemonParty_GetPkmCount(syswk->param->party) > pos) {
            return PokemonParty_GetParam(PokemonParty_GetPkm(syswk->param->party, pos), param, buf);
        }
    } else if (pos != BOX2_GET_NONE) {
        BoxPkm *pkm = BoxSaveAccessor_GetPkm(syswk->param->boxes, tray, pos);
        if (pkm != NULL) {
            return PML_PkmGetParam(pkm, param, buf);
        }
    }
    return 0;
}

void Box2Main_SetPokemonParam(Box2SystemWork *syswk, u32 pos, u32 tray, u32 param, u32 value) {
    BoxPkm *pkm = Box2Main_GetBoxPkm(syswk, tray, pos);

    if (pkm != NULL) {
        PML_PkmSetParam(pkm, param, value);
    }
}

BoxPkm *Box2Main_GetBoxPkm(Box2SystemWork *syswk, u32 tray, u32 pos) {
    if (tray == BOX2_GET_NONE || pos >= BOX2_PARTY_POSITION) {
        if (pos >= BOX2_PARTY_POSITION) {
            pos -= BOX2_PARTY_POSITION;
        }
        if (PokemonParty_GetPkmCount(syswk->param->party) > pos) {
            return PokemonParty_GetBoxPkm(PokemonParty_GetPkm(syswk->param->party, pos));
        }
    } else if (pos != BOX2_GET_NONE) {
        return BoxSaveAccessor_GetPkm(syswk->param->boxes, tray, pos);
    }
    return NULL;
}

void Box2Main_ClearPokemonData(Box2SystemWork *syswk, u32 tray, u32 pos) {
    if (pos < BOX2_PARTY_POSITION) {
        BoxSaveAccessor_ClearPkm(syswk->param->boxes, tray, pos);
    } else {
        PokemonParty_RemovePkm(syswk->param->party, pos - BOX2_PARTY_POSITION);
    }
}

static void PokemonDataSwapBoxParty(Box2SystemWork *syswk, Box2PokemonMoveData *box, Box2PokemonMoveData *party) {
    u32 tray;
    PartyPkm *pkm;
    u16 index;

    if (box->iconPosition == BOX2_BOXLIST_POSITION) {
        tray = syswk->getTray;
    } else {
        tray = syswk->tray;
    }
    pkm = boxPkmRegenToPartyPkm(Box2Main_GetBoxPkm(syswk, tray, box->dfPosition), HEAPID_TAIL(HEAPID_BOX2_APP));
    index = party->dfPosition - BOX2_PARTY_POSITION;
    BoxSaveAccessor_SetPkm(syswk->param->boxes, tray, box->dfPosition,
                           PokemonParty_ToBoxPkm(PokemonParty_GetPkm(syswk->param->party, index)));
    copyPkmIntoPartyBlk(syswk->param->party, index, pkm);
    GFL_HeapFree(pkm);
    Box2Obj_MakeTrayIconChar(syswk, tray);
}

static void PokemonDataMoveBoxToParty(Box2SystemWork *syswk, Box2PokemonMoveData *box) {
    PartyPkm *pkm;
    int x, y;
    u32 pos;
    u32 base;

    if (syswk->app->rangeWidth == 1 && syswk->app->rangeHeight == 1) {
        pkm = boxPkmRegenToPartyPkm(Box2Main_GetBoxPkm(syswk, syswk->getTray, box->dfPosition),
                                    HEAPID_TAIL(HEAPID_BOX2_APP));
        PokemonParty_AddPkm(syswk->param->party, pkm);
        Box2Main_ClearPokemonData(syswk, syswk->getTray, box->dfPosition);
        GFL_HeapFree(pkm);
    } else {
        for (y = 0; y < syswk->app->rangeHeight; y++) {
            for (x = 0; x < syswk->app->rangeWidth; x++) {
                if (syswk->app->rangeFlags[y * 6 + x] == 1) {
                    base = box->dfPosition - (x + y * 6);
                    break;
                }
            }
            if (x != syswk->app->rangeWidth) {
                break;
            }
        }
        for (y = 0; y < syswk->app->rangeHeight; y++) {
            for (x = 0; x < syswk->app->rangeWidth; x++) {
                pos = x + y * 6;
                if (syswk->app->rangeFlags[pos] != 0) {
                    pkm = boxPkmRegenToPartyPkm(Box2Main_GetBoxPkm(syswk, syswk->getTray, base + pos),
                                                HEAPID_TAIL(HEAPID_BOX2_APP));
                    PokemonParty_AddPkm(syswk->param->party, pkm);
                    Box2Main_ClearPokemonData(syswk, syswk->getTray, base + pos);
                    GFL_HeapFree(pkm);
                }
            }
        }
    }
    Box2Obj_MakeTrayIconChar(syswk, syswk->getTray);
}

static void PokemonDataMovePartyToBox(Box2SystemWork *syswk, Box2PokemonMoveData *party) {
    u16 count;
    u8 moved;
    u16 x, y;
    u16 index;
    u16 i;

    count = PokemonParty_GetPkmCount(syswk->param->party);
    moved = 0;
    for (y = 0; y < syswk->app->rangeHeight; y++) {
        for (x = 0; x < syswk->app->rangeWidth; x++) {
            index = x + (party->dfPosition - BOX2_PARTY_POSITION + y * 2);
            if (index < count) {
                BoxSaveAccessor_SetPkm(syswk->param->boxes, syswk->tray, x + (party->mvPosition + y * 6),
                                       PokemonParty_ToBoxPkm(PokemonParty_GetPkm(syswk->param->party, index)));
                moved |= 1 << index;
            }
        }
    }
    for (i = 0; i < PARTY_SIZE; i++) {
        index = (PARTY_SIZE - 1) - i;
        if (moved & (1 << index)) {
            Box2Main_ClearPokemonData(syswk, syswk->tray, index + BOX2_PARTY_POSITION);
        }
    }
    Box2Obj_MakeTrayIconChar(syswk, syswk->tray);
}

static void PokemonDataSwapParty(Box2SystemWork *syswk, Box2PokemonMoveData *party) {
    PokemonParty_SwapPkms(syswk->param->party, party->dfPosition - BOX2_PARTY_POSITION,
                          party->mvPosition - BOX2_PARTY_POSITION, HEAPID_BOX2_APP);
}

static void PokemonDataMoveParty(Box2SystemWork *syswk, Box2PokemonMoveData *party) {
    u32 index;

    for (index = party->dfPosition - BOX2_PARTY_POSITION; index < PokemonParty_GetPkmCount(syswk->param->party) - 1;
         index++) {
        PokemonParty_SwapPkms(syswk->param->party, index, index + 1, HEAPID_BOX2_APP);
    }
}

static void PokemonDataSortParty(Box2SystemWork *syswk, Box2PokemonMoveWork *arg) {
    u32 order[PARTY_SIZE];
    u32 i;

    for (i = 0; i < PARTY_SIZE; i++) {
        order[i] = BOX2_GET_NONE;
    }
    for (i = 0; i < BOX2_POKEMON_MOVE_MAX; i++) {
        Box2PokemonMoveData *data = &arg->data[i];
        if (data->dfPosition >= BOX2_PARTY_POSITION && data->dfPosition < BOX2_BOXLIST_POSITION) {
            order[data->mvPosition - BOX2_PARTY_POSITION] = data->dfPosition - BOX2_PARTY_POSITION;
        }
    }
    for (i = 0; i < PARTY_SIZE; i++) {
        if (order[i] == BOX2_GET_NONE) {
            order[i] = i;
        }
    }
    PokemonParty_Reorder(syswk->param->party, order, HEAPID_TAIL(HEAPID_BOX2_APP));
}

static u32 PokemonDataMoveToTray(Box2SystemWork *syswk, u32 tray, u32 pos, u32 dstTray) {
    BoxPkm *pkm = Box2Main_GetBoxPkm(syswk, tray, pos);
    u32 box = Box2Main_GetScrolledTray(syswk, dstTray);

    BoxSaveAccessor_InsertPkmCore(syswk->param->boxes, box, pkm);
    BoxSaveAccessor_ClearPkm(syswk->param->boxes, tray, pos);
    return box;
}

static void PokemonDataRangeMoveToTray(Box2SystemWork *syswk, u32 tray, u32 pos, u32 dstTray) {
    u32 box = 0xffffffff;
    int x, y;
    u32 index;

    if (syswk->app->rangeWidth == 1 && syswk->app->rangeHeight == 1) {
        box = PokemonDataMoveToTray(syswk, tray, pos, dstTray);
    } else {
        for (y = 0; y < syswk->app->rangeHeight; y++) {
            for (x = 0; x < syswk->app->rangeWidth; x++) {
                index = x + y * 6;
                if (syswk->app->rangeFlags[index] == 1) {
                    box = PokemonDataMoveToTray(syswk, tray, pos + index, dstTray);
                }
            }
        }
    }
    Box2Obj_MakeTrayIconChar(syswk, tray);
    Box2Obj_RefreshTrayIcon(syswk, tray);
    Box2Obj_MakeTrayIconChar(syswk, box);
    Box2Obj_RefreshTrayIcon(syswk, box);
}

static void PokemonDataPartyMoveToTray(Box2SystemWork *syswk, u32 pos, u32 dstTray) {
    u32 box;
    u32 count;
    u8 start;
    u8 moved[PARTY_SIZE];
    u16 i, j;
    u16 x, y;
    PartyPkm *pkm;

    box = Box2Main_GetScrolledTray(syswk, dstTray);
    count = PokemonParty_GetPkmCount(syswk->param->party);
    start = pos - BOX2_PARTY_POSITION;
    for (i = 0; i < PARTY_SIZE; i++) {
        moved[i] = 0;
    }
    for (y = 0; y < syswk->app->rangeHeight; y++) {
        for (x = 0; x < syswk->app->rangeWidth; x++) {
            if (x + (start + y * 2) < count) {
                moved[start + y * 2 + x] = 1;
            }
        }
    }

    for (i = 0; i < count; i++) {
        if (moved[i]) {
            pkm = PokemonParty_GetPkm(syswk->param->party, i);
            // Shaymin goes back to its Land Forme in the box
            if (PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL) == SPECIES_SHAYMIN) {
                PokemonParty_ChangeForme(pkm, 0);
                Box2Main_RecalcPartyStats(syswk, i + BOX2_PARTY_POSITION);
                PokemonDex_RegistPkm(GameData_GetPokedex(syswk->param->gameData), pkm);
            }
            BoxSaveAccessor_InsertPkmCore(syswk->param->boxes, box, PokemonParty_ToBoxPkm(pkm));
        }
    }

    // Remove the moved Pokémon from the party, from the first, as the party closes up behind each
    while (TRUE) {
        for (i = 0; i < PARTY_SIZE; i++) {
            if (moved[i] == 1) {
                break;
            }
        }
        if (i == PARTY_SIZE) {
            break;
        }
        Box2Main_ClearPokemonData(syswk, syswk->tray, i + BOX2_PARTY_POSITION);
        moved[i] = 0;
        for (j = i + 1; j < PARTY_SIZE; j++) {
            if (moved[j] == 1) {
                moved[j - 1] = 1;
                moved[j] = 0;
            }
        }
    }
    Box2Obj_MakeTrayIconChar(syswk, box);
    Box2Obj_RefreshTrayIcon(syswk, box);
}

void Box2Main_PokemonDataMove(Box2SystemWork *syswk) {
    Box2PokemonMoveWork *data = syswk->app->vfunk.work;
    u16 count;
    u32 getPosition, putPosition;
    u16 x, y;

    if (data->getPosition != BOX2_GET_NONE) {
        count = PokemonParty_GetPkmCount(syswk->param->party);
        putPosition = data->putPosition;
        getPosition = data->getPosition;

        if (putPosition >= BOX2_BOXLIST_POSITION) {
            if (getPosition < BOX2_PARTY_POSITION) {
                PokemonDataRangeMoveToTray(syswk, syswk->getTray, getPosition, putPosition - BOX2_BOXLIST_POSITION);
            } else {
                PokemonDataPartyMoveToTray(syswk, getPosition, putPosition - BOX2_BOXLIST_POSITION);
            }
            return;
        }

        if (getPosition < BOX2_PARTY_POSITION) {
            if (putPosition < BOX2_PARTY_POSITION) {
                if (syswk->moveMode != BOX2_MOVE_MODE_RANGE) {
                    BoxSaveAccessor_SwapPkms(syswk->param->boxes, syswk->getTray, getPosition, syswk->tray,
                                             putPosition);
                } else {
                    PokemonDataRangeMoveBox(syswk, getPosition, putPosition);
                }
                Box2Obj_MakeTrayIconChar(syswk, syswk->tray);
                Box2Obj_RefreshTrayIcon(syswk, syswk->tray);
                if (syswk->tray == syswk->getTray) {
                    return;
                }
                Box2Obj_MakeTrayIconChar(syswk, syswk->getTray);
                Box2Obj_RefreshTrayIcon(syswk, syswk->getTray);
                return;
            }
            if (putPosition - BOX2_PARTY_POSITION < count) {
                PokemonDataSwapBoxParty(syswk, &data->data[0], &data->data[1]);
                PokemonFormChangeShaymin(syswk, data->putPosition, data->getPosition, syswk->getTray);
            } else {
                PokemonDataMoveBoxToParty(syswk, &data->data[0]);
            }
            return;
        }

        if (putPosition < BOX2_PARTY_POSITION) {
            if (Box2Main_GetPokemonParam(syswk, putPosition, syswk->tray, PKM_PARAM_SPECIES_VALID, NULL) != 0) {
                PokemonDataSwapBoxParty(syswk, &data->data[1], &data->data[0]);
                PokemonFormChangeShaymin(syswk, data->putPosition, data->getPosition, syswk->tray);
                return;
            }
            if (syswk->moveMode != BOX2_MOVE_MODE_RANGE) {
                PokemonDataMovePartyToBox(syswk, &data->data[data->getPosition - BOX2_PARTY_POSITION]);
                PokemonFormChangeShaymin(syswk, data->putPosition, data->getPosition, syswk->tray);
                return;
            }
            PokemonDataMovePartyToBox(syswk, &data->data[0]);
            for (y = 0; y < syswk->app->rangeHeight; y++) {
                for (x = 0; x < syswk->app->rangeWidth; x++) {
                    if (syswk->app->rangeFlags[y * 2 + x]) {
                        PokemonFormChangeShaymin(syswk, x + (data->putPosition + y * 6), data->getPosition,
                                                 syswk->tray);
                    }
                }
            }
            return;
        }

        if (putPosition - BOX2_PARTY_POSITION < count) {
            PokemonDataSwapParty(syswk, &data->data[0]);
            return;
        }
        if (syswk->moveMode != BOX2_MOVE_MODE_RANGE) {
            PokemonDataMoveParty(syswk, &data->data[getPosition - BOX2_PARTY_POSITION]);
        } else {
            PokemonDataSortParty(syswk, data);
        }
    }
}

u32 Box2Main_GetScrolledTray(Box2SystemWork *syswk, u32 tray) {
    tray += syswk->trayScroll;
    if (tray >= syswk->trayMax) {
        tray -= syswk->trayMax;
    }
    return tray;
}

// Whether the party keeps a Pokémon that can battle besides the one at pos, or those of the range picked from pos
BOOL Box2Main_BattlePokemonCheck(Box2SystemWork *syswk, u32 pos) {
    u32 i;
    PartyPkm *pkm;

    if (syswk->moveMode == BOX2_MOVE_MODE_RANGE) {
        int x = pos & 1;
        int y = pos >> 1;

        for (i = 0; i < PokemonParty_GetPkmCount(syswk->param->party); i++) {
            int col = i & 1;
            int row = i >> 1;

            if (col < x || col >= x + syswk->app->rangeWidth || row < y || row >= y + syswk->app->rangeHeight) {
                pkm = PokemonParty_GetPkm(syswk->param->party, i);
                if (PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL) == 0 &&
                    PokemonParty_GetParam(pkm, PKM_PARAM_HP, NULL) != 0) {
                    return TRUE;
                }
            }
        }
    } else {
        for (i = 0; i < PokemonParty_GetPkmCount(syswk->param->party); i++) {
            if (i != pos) {
                pkm = PokemonParty_GetPkm(syswk->param->party, i);
                if (PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL) == 0 &&
                    PokemonParty_GetParam(pkm, PKM_PARAM_HP, NULL) != 0) {
                    return TRUE;
                }
            }
        }
    }
    return FALSE;
}

// Changes a Pokémon's forme, and records the new forme as seen
static void PokemonChangeForme(Box2SystemWork *syswk, BoxPkm *pkm, u32 forme) {
    PartyPkm *partyPkm;

    PML_PkmChangeForme(pkm, forme);
    partyPkm = boxPkmRegenToPartyPkm(pkm, HEAPID_BOX2_APP);
    PokemonDex_RegistPkm(GameData_GetPokedex(syswk->param->gameData), partyPkm);
    GFL_HeapFree(partyPkm);
}

// Changes the forme of Arceus, Genesect and Giratina to the one their item gives, and returns whether it changed
BOOL Box2Main_PokemonItemFormChange(Box2SystemWork *syswk, BoxPkm *pkm) {
    u16 species = PML_PkmGetParam(pkm, PKM_PARAM_SPECIES, NULL);
    u16 item;
    u16 form;
    u16 newForm;

    if (species == SPECIES_ARCEUS) {
        item = PML_PkmGetParam(pkm, PKM_PARAM_ITEM, NULL);
        form = PML_PkmGetParam(pkm, PKM_PARAM_FORM, NULL);
        newForm = _getTypeForPlate(item);
        if (form != newForm) {
            PokemonChangeForme(syswk, pkm, newForm);
        }
        if (form != newForm) {
            return TRUE;
        }
    } else if (species == SPECIES_GENESECT) {
        item = PML_PkmGetParam(pkm, PKM_PARAM_ITEM, NULL);
        form = PML_PkmGetParam(pkm, PKM_PARAM_FORM, NULL);
        newForm = PML_ItemGetGenesectDriveForme(item);
        if (form != newForm) {
            PokemonChangeForme(syswk, pkm, newForm);
        }
        if (form != newForm) {
            return TRUE;
        }
    } else if (species == SPECIES_GIRATINA) {
        item = PML_PkmGetParam(pkm, PKM_PARAM_ITEM, NULL);
        form = PML_PkmGetParam(pkm, PKM_PARAM_FORM, NULL);
        newForm = form;
        if (form == 0) {
            if (item == ITEM_GRISEOUS_ORB) {
                PokemonChangeForme(syswk, pkm, 1);
                newForm = 1;
            }
        } else if (item != ITEM_GRISEOUS_ORB) {
            PokemonChangeForme(syswk, pkm, 0);
            newForm = 0;
        }
        if (form != newForm) {
            return TRUE;
        }
    }
    return FALSE;
}

// Shaymin changes back to its Land Forme when it moves between the party and a box
static void PokemonFormChangeShaymin(Box2SystemWork *syswk, u32 putPosition, u32 getPosition, u32 tray) {
    if (putPosition < BOX2_PARTY_POSITION && getPosition < BOX2_PARTY_POSITION) {
        return;
    }
    if (putPosition >= BOX2_PARTY_POSITION && getPosition >= BOX2_PARTY_POSITION) {
        return;
    }
    if (putPosition >= BOX2_PARTY_POSITION) {
        putPosition = getPosition;
    }
    if (Box2Main_GetPokemonParam(syswk, putPosition, tray, PKM_PARAM_SPECIES, NULL) == SPECIES_SHAYMIN &&
        Box2Main_GetPokemonParam(syswk, putPosition, tray, PKM_PARAM_FORM, NULL) != 0) {
        PokemonChangeForme(syswk, Box2Main_GetBoxPkm(syswk, tray, putPosition), 0);
        Box2Main_RecalcPartyStats(syswk, putPosition);
        if (tray == syswk->tray) {
            Box2Obj_SetTrayPokemonIcon(syswk, tray, putPosition, syswk->app->pokemonIconId[putPosition]);
        }
        if (syswk->pos == putPosition) {
            Box2Main_PokemonInfoPut(syswk, putPosition);
        }
    }
}

void Box2Main_RecalcPartyStats(Box2SystemWork *syswk, u32 pos) {
    PartyPkm *pkm;
    BOOL encrypted;

    if (pos >= BOX2_PARTY_POSITION) {
        pkm = PokemonParty_GetPkm(syswk->param->party, pos - BOX2_PARTY_POSITION);
        encrypted = PokemonParty_DecryptPkm(pkm);
        PokemonParty_RecalcStats(pkm);
        PokemonParty_EncryptPkm(pkm, encrypted);
    }
}

void Box2Main_InitDexData(Box2SystemWork *syswk) {
    syswk->app->regionalDex = PML_PersonalLoadRegionalDexTable(HEAPID_BOX2_APP, 0);
    syswk->app->nationalDex = PokemonDex_IsNationalObtained(GameData_GetPokedex(syswk->param->gameData));
}

void Box2Main_ExitDexData(Box2SystemWork *syswk) {
    GFL_HeapFree(syswk->app->regionalDex);
}

BOOL Box2Main_IsSpeciesSendable(Box2SystemWork *syswk, u32 pos) {
    u16 species = Box2Main_GetPokemonParam(syswk, pos, syswk->tray, PKM_PARAM_SPECIES, NULL);

    return DreamWorldSave_TestSpeciesFlag(syswk->param->sendableSpecies, species);
}

// Puts an icon of a range where it is after cnt steps of its move
static void PokemonIconRangeMove(Box2SystemWork *syswk, Box2PokemonMoveData *data, u32 cnt, unsigned int x,
                                 unsigned int y, unsigned int width) {
    s16 px = x * 24 + (data->dx + ((data->mx * cnt) >> 16) * data->vx);
    s16 py = y * 24 + (data->dy + ((data->my * cnt) >> 16) * data->vy);

    Box2Obj_SetPosition(syswk->app, syswk->app->pokemonIconId[x + (data->iconPosition + y * width)], px, py,
                        CELL_ACTOR_SURFACE_MAIN);
    Box2Obj_SetIconPriority(syswk->app, x + (data->iconPosition + y * width), FALSE);
    if (x + (data->iconPosition + y * width) == BOX2_BOXLIST_POSITION) {
        Box2Obj_PutRangeCount(syswk->app, px, py + 8);
    }
}

static BOOL Box2Main_VFunctionRangePokemonMove(Box2SystemWork *syswk) {
    Box2PokemonMoveWork *arg = syswk->app->vfunk.work;
    u16 i;
    u16 x, y;
    u16 width;
    u16 positionWidth;
    u8 id;
    s16 px, py;

    if (arg->cnt < BOX2_POKEMOVE_COUNT) {
        arg->cnt++;
        if (arg->mode == BOX2_POKEMON_MOVE_INDIVIDUAL) {
            for (i = 0; i < BOX2_POKEMON_MOVE_MAX; i++) {
                if (arg->data[i].flag != BOX2_POKEMON_ICON_MOVE_NONE) {
                    PokemonIconRangeMove(syswk, &arg->data[i], arg->cnt, 0, 0, syswk->app->rangeWidth);
                }
            }
        } else {
            for (y = 0; y < syswk->app->rangeHeight; y++) {
                for (x = 0; x < syswk->app->rangeWidth; x++) {
                    PokemonIconRangeMove(syswk, &arg->data[0], arg->cnt, x, y, syswk->app->rangeWidth);
                }
            }
        }
    } else if (arg->cnt == BOX2_POKEMOVE_COUNT) {
        if (arg->mode == BOX2_POKEMON_MOVE_INDIVIDUAL) {
            for (i = 0; i < BOX2_POKEMON_MOVE_MAX; i++) {
                Box2PokemonMoveData *data = &arg->data[i];
                if (data->flag != BOX2_POKEMON_ICON_MOVE_NONE) {
                    Box2Obj_SetIconPriorityAt(syswk->app, data->iconPosition, data->mvPosition, TRUE);
                    id = syswk->app->pokemonIconId[data->iconPosition];
                    if (data->mvPosition < BOX2_PARTY_POSITION) {
                        Box2Obj_GetIconPosition(data->mvPosition, &px, &py, syswk->iconPositionMode);
                    } else if (data->mvPosition < BOX2_BOXLIST_POSITION) {
                        Box2Obj_GetIconPosition(data->mvPosition, &px, &py, syswk->iconPositionMode);
                        if (syswk->iconPositionMode == BOX2_ICON_POSITION_PARTY_RIGHT &&
                            Box2Frame_IsPartyUp(syswk->app->bgWindowFrame) == FALSE) {
                            py += 192;
                        }
                    } else {
                        if (data->iconPosition >= BOX2_PARTY_POSITION) {
                            Box2Obj_GetIconPosition(65, &px, &py, syswk->iconPositionMode);
                            if (syswk->iconPositionMode == BOX2_ICON_POSITION_PARTY_RIGHT &&
                                Box2Frame_IsPartyUp(syswk->app->bgWindowFrame) == FALSE) {
                                py += 192;
                            }
                        } else {
                            Box2Obj_GetIconPosition(data->iconPosition, &px, &py, syswk->iconPositionMode);
                        }
                        Box2Obj_SetVisible(syswk->app, id, FALSE);
                    }
                    Box2Obj_SetPosition(syswk->app, id, px, py, CELL_ACTOR_SURFACE_MAIN);
                    if (data->flag == BOX2_POKEMON_ICON_MOVE_HIDE_AFTER) {
                        Box2Obj_SetVisible(syswk->app, id, FALSE);
                    }
                }
            }
        } else {
            width = syswk->app->rangeWidth;
            positionWidth = Box2Main_GetRowWidth(syswk, arg->data[0].mvPosition);
            for (y = 0; y < syswk->app->rangeHeight; y++) {
                for (x = 0; x < syswk->app->rangeWidth; x++) {
                    u16 iconPosition = arg->data[0].iconPosition + y * width + x;
                    u16 pos = arg->data[0].mvPosition + y * positionWidth + x;

                    Box2Obj_SetIconPriorityAt(syswk->app, iconPosition, pos, TRUE);
                    id = syswk->app->pokemonIconId[iconPosition];
                    if (pos < BOX2_PARTY_POSITION) {
                        Box2Obj_GetIconPosition(pos, &px, &py, syswk->iconPositionMode);
                    } else if (pos < BOX2_BOXLIST_POSITION) {
                        Box2Obj_GetIconPosition(pos, &px, &py, syswk->iconPositionMode);
                        if (syswk->iconPositionMode == BOX2_ICON_POSITION_PARTY_RIGHT &&
                            Box2Frame_IsPartyUp(syswk->app->bgWindowFrame) == FALSE) {
                            py += 192;
                        }
                    } else {
                        if (iconPosition >= BOX2_PARTY_POSITION) {
                            Box2Obj_GetIconPosition(65, &px, &py, syswk->iconPositionMode);
                            if (syswk->iconPositionMode == BOX2_ICON_POSITION_PARTY_RIGHT &&
                                Box2Frame_IsPartyUp(syswk->app->bgWindowFrame) == FALSE) {
                                py += 192;
                            }
                        } else {
                            Box2Obj_GetIconPosition(iconPosition, &px, &py, syswk->iconPositionMode);
                        }
                        Box2Obj_SetVisible(syswk->app, id, FALSE);
                    }
                    Box2Obj_SetPosition(syswk->app, id, px, py, CELL_ACTOR_SURFACE_MAIN);
                }
            }
        }
        Box2Obj_ShowRangeCount(syswk->app, FALSE);
        return FALSE;
    }
    return TRUE;
}

static BOOL Box2Main_VFunctionGetPokemonMove(Box2SystemWork *syswk) {
    Box2PokemonMoveWork *arg = syswk->app->vfunk.work;
    u32 i;
    int col, row;
    u8 id;
    s16 x, y;

    if (syswk->moveMode == BOX2_MOVE_MODE_RANGE) {
        return Box2Main_VFunctionRangePokemonMove(syswk);
    }
    if (arg->cnt < BOX2_POKEMOVE_COUNT) {
        arg->cnt++;
        for (i = 0; i < BOX2_POKEMON_MOVE_MAX; i++) {
            Box2PokemonMoveData *data = &arg->data[i];
            if (data->flag != BOX2_POKEMON_ICON_MOVE_NONE) {
                for (row = 0; row < syswk->app->rangeHeight; row++) {
                    for (col = 0; col < syswk->app->rangeWidth; col++) {
                        PokemonIconRangeMove(syswk, data, arg->cnt, col, row, syswk->app->rangeWidth);
                    }
                }
            }
        }
        Box2Obj_UpdateOutlinePriority(syswk, syswk->pos);
        Box2Obj_MoveOutlineToIcon(syswk->app, BOX2_BOXLIST_POSITION);
    } else if (arg->cnt == BOX2_POKEMOVE_COUNT) {
        for (i = 0; i < BOX2_POKEMON_MOVE_MAX; i++) {
            Box2PokemonMoveData *data = &arg->data[i];
            if (data->flag != BOX2_POKEMON_ICON_MOVE_NONE) {
                Box2Obj_SetIconPriorityAt(syswk->app, data->iconPosition, data->mvPosition, TRUE);
                id = syswk->app->pokemonIconId[data->iconPosition];
                if (data->mvPosition < BOX2_PARTY_POSITION) {
                    Box2Obj_GetIconPosition(data->mvPosition, &x, &y, syswk->iconPositionMode);
                } else if (data->mvPosition < BOX2_BOXLIST_POSITION) {
                    Box2Obj_GetIconPosition(data->mvPosition, &x, &y, syswk->iconPositionMode);
                    if (syswk->iconPositionMode == BOX2_ICON_POSITION_PARTY_RIGHT &&
                        Box2Frame_IsPartyUp(syswk->app->bgWindowFrame) == FALSE) {
                        y += 192;
                    }
                } else {
                    if (data->iconPosition >= BOX2_PARTY_POSITION) {
                        Box2Obj_GetIconPosition(65, &x, &y, syswk->iconPositionMode);
                        if (syswk->iconPositionMode == BOX2_ICON_POSITION_PARTY_RIGHT &&
                            Box2Frame_IsPartyUp(syswk->app->bgWindowFrame) == FALSE) {
                            y += 192;
                        }
                    } else {
                        Box2Obj_GetIconPosition(data->iconPosition, &x, &y, syswk->iconPositionMode);
                    }
                    Box2Obj_SetVisible(syswk->app, id, FALSE);
                }
                Box2Obj_SetPosition(syswk->app, id, x, y, CELL_ACTOR_SURFACE_MAIN);
                if (data->flag == BOX2_POKEMON_ICON_MOVE_HIDE_AFTER) {
                    Box2Obj_SetVisible(syswk->app, id, FALSE);
                }
            }
        }
        Box2Obj_UpdateOutlinePriority(syswk, syswk->pos);
        Box2Obj_MoveOutlineToIcon(syswk->app, BOX2_BOXLIST_POSITION);
        return FALSE;
    }
    return TRUE;
}

static BOOL Box2Main_VFunctionPokemonMoveParty(Box2SystemWork *syswk) {
    Box2PokemonMoveWork *arg = syswk->app->vfunk.work;
    Box2PokemonMoveData *data;
    u32 i;
    s16 x, y;
    u32 id;

    if (arg->cnt == 8) {
        for (i = 0; i < BOX2_POKEMON_MOVE_MAX; i++) {
            data = &arg->data[i];
            if (data->flag != BOX2_POKEMON_ICON_MOVE_NONE) {
                id = syswk->app->pokemonIconId[data->iconPosition];
                Box2Obj_GetIconPosition(data->mvPosition, &x, &y, syswk->iconPositionMode);
                if (data->mvPosition >= BOX2_PARTY_POSITION) {
                    y += 144;
                }
                Box2Obj_SetPosition(syswk->app, id, x, y, CELL_ACTOR_SURFACE_MAIN);
            }
        }
        Box2Obj_MoveOutlineToIcon(syswk->app, BOX2_BOXLIST_POSITION);
        return FALSE;
    }
    arg->cnt++;
    for (i = 0; i < BOX2_POKEMON_MOVE_MAX; i++) {
        data = &arg->data[i];
        if (data->flag != BOX2_POKEMON_ICON_MOVE_NONE) {
            id = syswk->app->pokemonIconId[data->iconPosition];
            x = data->dx + data->vx * ((arg->cnt * data->mx) >> 16);
            y = data->dy + data->vy * ((arg->cnt * data->my) >> 16);
            Box2Obj_SetPosition(syswk->app, id, x, y, CELL_ACTOR_SURFACE_MAIN);
            Box2Obj_SetIconPriority(syswk->app, data->iconPosition, FALSE);
            break;
        }
    }
    Box2Obj_UpdateOutlinePriority(syswk, syswk->pos);
    Box2Obj_MoveOutlineToIcon(syswk->app, BOX2_BOXLIST_POSITION);
    return TRUE;
}

// Whether no Pokémon at pos, or in the range picked from it, is an egg
static BOOL Box2Main_IsEggFree(Box2SystemWork *syswk, u32 pos, u32 tray) {
    u16 x, y;

    if (Box2Main_GetRangeCount(syswk->app) == FALSE) {
        if (Box2Main_GetPokemonParam(syswk, pos, tray, PKM_PARAM_IS_EGG, NULL) != 0) {
            return FALSE;
        }
    } else {
        for (y = 0; y < syswk->app->rangeHeight; y++) {
            for (x = 0; x < syswk->app->rangeWidth; x++) {
                if (syswk->app->rangeFlags[y * 6 + x] != 0 &&
                    Box2Main_GetPokemonParam(syswk, x + (pos + y * 6), tray, PKM_PARAM_IS_EGG, NULL) != 0) {
                    return FALSE;
                }
            }
        }
    }
    return TRUE;
}

// Whether the held Pokémon can be put at putPosition, with the reason it can't in moveErr
static BOOL Box2Main_PokemonMoveCheck(Box2SystemWork *syswk, u32 getPosition, u32 putPosition) {
    u32 box;
    u32 count;
    u32 exists;

    if (putPosition >= BOX2_BOXLIST_POSITION) {
        box = Box2Main_GetScrolledTray(syswk, putPosition - BOX2_BOXLIST_POSITION);
        if (syswk->moveMode == BOX2_MOVE_MODE_RANGE) {
            count = howManyPokesInGeneralAreInBox(syswk->param->boxes, box) + Box2Main_GetRangeCount(syswk->app);
        } else {
            count = howManyPokesInGeneralAreInBox(syswk->param->boxes, box) + 1;
        }
        if (box == syswk->tray || count > BOX2_TRAY_POKEMON_MAX) {
            syswk->app->moveErr = BOX2_MOVE_ERR_BOX_FULL;
            return FALSE;
        }
        if (getPosition >= BOX2_PARTY_POSITION) {
            if (Box2Main_BattlePokemonCheck(syswk, getPosition - BOX2_PARTY_POSITION) == FALSE) {
                syswk->app->moveErr = BOX2_MOVE_ERR_LAST_BATTLER;
                return FALSE;
            }
            if (Box2Main_RangeMailCheck(syswk, getPosition - BOX2_PARTY_POSITION) == TRUE) {
                syswk->app->moveErr = BOX2_MOVE_ERR_MAIL;
                return FALSE;
            }
        }
        exists = 0;
    } else {
        exists = Box2Main_GetPokemonParam(syswk, putPosition, syswk->tray, PKM_PARAM_SPECIES_VALID, NULL);
    }

    if (syswk->param->mode == BOX2_MODE_BATTLE_BOX) {
        if (syswk->param->battleBoxLocked == 1) {
            syswk->app->moveErr = BOX2_MOVE_ERR_BATTLE_BOX_LOCKED;
            return FALSE;
        }
        if (getPosition < BOX2_PARTY_POSITION && putPosition >= BOX2_PARTY_POSITION &&
            putPosition < BOX2_BOXLIST_POSITION && Box2Main_IsEggFree(syswk, getPosition, syswk->getTray) == FALSE) {
            syswk->app->moveErr = BOX2_MOVE_ERR_EGG;
            return FALSE;
        }
        if (getPosition >= BOX2_PARTY_POSITION && getPosition < BOX2_BOXLIST_POSITION &&
            putPosition < BOX2_PARTY_POSITION && exists != 0 &&
            Box2Main_IsEggFree(syswk, putPosition, syswk->tray) == FALSE) {
            syswk->app->moveErr = BOX2_MOVE_ERR_EGG;
            return FALSE;
        }
    }

    if (getPosition >= BOX2_PARTY_POSITION) {
        if (Box2Main_BattlePokemonCheck(syswk, getPosition - BOX2_PARTY_POSITION) == FALSE) {
            if (exists == 0) {
                if ((putPosition < BOX2_PARTY_POSITION || putPosition >= BOX2_BOXLIST_POSITION) &&
                    syswk->param->mode != BOX2_MODE_BATTLE_BOX) {
                    syswk->app->moveErr = BOX2_MOVE_ERR_LAST_BATTLER;
                    return FALSE;
                }
            } else if (Box2Main_GetPokemonParam(syswk, putPosition, syswk->tray, PKM_PARAM_IS_EGG, NULL) != 0 &&
                       putPosition < BOX2_PARTY_POSITION && syswk->param->mode != BOX2_MODE_BATTLE_BOX) {
                syswk->app->moveErr = BOX2_MOVE_ERR_LAST_BATTLER;
                return FALSE;
            }
        }
        if (putPosition < BOX2_PARTY_POSITION &&
            Box2Main_RangeMailCheck(syswk, getPosition - BOX2_PARTY_POSITION) == TRUE) {
            syswk->app->moveErr = BOX2_MOVE_ERR_MAIL;
            return FALSE;
        }
    } else if (putPosition >= BOX2_PARTY_POSITION && exists != 0) {
        if (syswk->moveMode == BOX2_MOVE_MODE_RANGE) {
            syswk->app->moveErr = BOX2_MOVE_ERR_GROUP;
            return FALSE;
        }
        if (PML_ItemIsMail(PokemonParty_GetParam(
                PokemonParty_GetPkm(syswk->param->party, putPosition - BOX2_PARTY_POSITION), PKM_PARAM_ITEM, NULL)) ==
            TRUE) {
            syswk->app->moveErr = BOX2_MOVE_ERR_MAIL;
            return FALSE;
        }
        if (Box2Main_GetPokemonParam(syswk, getPosition, syswk->getTray, PKM_PARAM_IS_EGG, NULL) != 0 &&
            Box2Main_BattlePokemonCheck(syswk, putPosition - BOX2_PARTY_POSITION) == FALSE &&
            syswk->param->mode != BOX2_MODE_BATTLE_BOX) {
            syswk->app->moveErr = BOX2_MOVE_ERR_LAST_BATTLER;
            return FALSE;
        }
    }

    if (syswk->moveMode == BOX2_MOVE_MODE_RANGE && putPosition < BOX2_BOXLIST_POSITION) {
        if (Box2Main_RangePutCheck(syswk, syswk->tray, putPosition) == FALSE) {
            syswk->app->moveErr = BOX2_MOVE_ERR_GROUP;
            return FALSE;
        }
        if (putPosition >= BOX2_PARTY_POSITION && exists == TRUE) {
            syswk->app->moveErr = BOX2_MOVE_ERR_GROUP;
            return FALSE;
        }
    }
    syswk->app->moveErr = BOX2_MOVE_ERR_NONE;
    return TRUE;
}

// Whether the party Pokémon at pos can go to the current box
static BOOL Box2Main_PartyOutCheck(Box2SystemWork *syswk, u32 pos, u32 putPosition) {
    if (countEmptySlotsInBox(syswk->param->boxes, syswk->tray) == 0) {
        return FALSE;
    }
    if (Box2Main_BattlePokemonCheck(syswk, pos - BOX2_PARTY_POSITION) == FALSE) {
        return FALSE;
    }
    return PML_ItemIsMail(PokemonParty_GetParam(PokemonParty_GetPkm(syswk->param->party, pos - BOX2_PARTY_POSITION),
                                                PKM_PARAM_ITEM, NULL)) == TRUE
               ? FALSE
               : TRUE;
}

// Whether the items of the Pokémon at getPosition and putPosition can be swapped
BOOL Box2Main_PokemonItemMoveCheck(Box2SystemWork *syswk, u32 getPosition, u32 putPosition) {
    if (Box2Main_GetPokemonParam(syswk, putPosition, syswk->tray, PKM_PARAM_SPECIES_VALID, NULL) == 0) {
        return FALSE;
    }
    if (Box2Main_GetPokemonParam(syswk, putPosition, syswk->tray, PKM_PARAM_IS_EGG, NULL) != 0) {
        return FALSE;
    }
    if (PML_ItemIsMail(Box2Main_GetPokemonParam(syswk, getPosition, syswk->tray, PKM_PARAM_ITEM, NULL)) == TRUE) {
        return FALSE;
    }
    return PML_ItemIsMail(Box2Main_GetPokemonParam(syswk, putPosition, syswk->tray, PKM_PARAM_ITEM, NULL)) == TRUE
               ? FALSE
               : TRUE;
}

// Sets the steps that move an icon from where it is to (x, y) in BOX2_POKEMOVE_COUNT frames
static inline void PokemonIconMoveVector(Box2PokemonMoveData *data, s16 *x, s16 *y) {
    if (data->dx <= *x) {
        data->vx = 1;
        data->mx = ((*x - data->dx) << 16) / BOX2_POKEMOVE_COUNT;
    } else {
        data->vx = -1;
        data->mx = ((data->dx - *x) << 16) / BOX2_POKEMOVE_COUNT;
    }
    if (data->dy <= *y) {
        data->vy = 1;
        data->my = ((*y - data->dy) << 16) / BOX2_POKEMOVE_COUNT;
    } else {
        data->vy = -1;
        data->my = ((data->dy - *y) << 16) / BOX2_POKEMOVE_COUNT;
    }
}

static void PokemonIconMoveParamMake(Box2SystemWork *syswk, Box2PokemonMoveData *data) {
    s16 x, y;

    Box2Obj_GetPosition(syswk->app, syswk->app->pokemonIconId[data->iconPosition], &data->dx, &data->dy,
                        CELL_ACTOR_SURFACE_MAIN);
    if (data->flag != BOX2_POKEMON_ICON_MOVE_HIDE_AFTER) {
        if (data->mvPosition < BOX2_BOXLIST_POSITION) {
            Box2Obj_GetIconPosition(data->mvPosition, &x, &y, syswk->iconPositionMode);
        } else {
            Box2Obj_GetTrayIconPosition(syswk->app, data->mvPosition - BOX2_BOXLIST_POSITION, &x, &y);
        }
    } else if (syswk->tray > syswk->getTray) {
        Box2Obj_GetPosition(syswk->app, BOX2_ACTOR_SCROLL_LEFT, &x, &y, CELL_ACTOR_SURFACE_MAIN);
    } else {
        Box2Obj_GetPosition(syswk->app, BOX2_ACTOR_SCROLL_RIGHT, &x, &y, CELL_ACTOR_SURFACE_MAIN);
    }
    PokemonIconMoveVector(data, &x, &y);
}

static void PokemonIconChgParamMake(Box2SystemWork *syswk, Box2PokemonMoveData *data) {
    u8 id = syswk->app->pokemonIconId[data->mvPosition];
    s16 x, y;

    Box2Obj_GetPosition(syswk->app, syswk->app->pokemonIconId[data->iconPosition], &data->dx, &data->dy,
                        CELL_ACTOR_SURFACE_MAIN);
    Box2Obj_GetPosition(syswk->app, id, &x, &y, CELL_ACTOR_SURFACE_MAIN);
    PokemonIconMoveVector(data, &x, &y);
}

static void PokemonIconMoveSubParamMake(Box2SystemWork *syswk, Box2PokemonMoveData *data) {
    s16 x, y;

    Box2Obj_GetPosition(syswk->app, syswk->app->pokemonIconId[data->iconPosition], &data->dx, &data->dy,
                        CELL_ACTOR_SURFACE_MAIN);
    Box2Obj_GetIconPosition(data->mvPosition, &x, &y, syswk->iconPositionMode);
    y += 192;
    PokemonIconMoveVector(data, &x, &y);
}

// Swaps two icons
static void PokemonIconChgDataMake(Box2SystemWork *syswk, u32 getPosition, u32 putPosition) {
    Box2PokemonMoveWork *data = syswk->app->vfunk.work;

    data->data[0].iconPosition = BOX2_BOXLIST_POSITION;
    data->data[0].mvPosition = putPosition;
    data->data[0].dfPosition = getPosition;
    data->data[0].flag = BOX2_POKEMON_ICON_MOVE_VISIBLE;
    PokemonIconMoveParamMake(syswk, &data->data[0]);
    data->data[1].iconPosition = putPosition;
    data->data[1].mvPosition = getPosition;
    data->data[1].dfPosition = putPosition;
    data->data[1].flag = BOX2_POKEMON_ICON_MOVE_VISIBLE;
    PokemonIconMoveParamMake(syswk, &data->data[1]);
}

// Sets up the moves of the icons when the held Pokémon is dropped at putPosition, and returns whether the drop moves it
static BOOL PokemonIconMoveDataMake(Box2SystemWork *syswk, u32 getPosition, u32 putPosition) {
    Box2PokemonMoveWork *arg = syswk->app->vfunk.work;
    u32 count;
    u16 x, y;
    u16 i, j;
    u32 start;

    arg->mode = BOX2_POKEMON_MOVE_GROUP;
    MI_CpuFill8(arg->data, 0, sizeof(arg->data));
    arg->setPosition = putPosition;

    if (putPosition == BOX2_GET_NONE) {
        arg->getPosition = BOX2_GET_NONE;
        arg->putPosition = BOX2_GET_NONE;
        if (syswk->moveMode == BOX2_MOVE_MODE_RANGE && getPosition >= BOX2_PARTY_POSITION) {
            arg->mode = BOX2_POKEMON_MOVE_INDIVIDUAL;
            for (y = 0; y < syswk->app->rangeHeight; y++) {
                for (x = 0; x < syswk->app->rangeWidth; x++) {
                    arg->data[x + y * syswk->app->rangeWidth].iconPosition =
                        x + (y * syswk->app->rangeWidth + BOX2_BOXLIST_POSITION);
                    arg->data[x + y * syswk->app->rangeWidth].mvPosition = x + (getPosition + y * 2);
                    arg->data[x + y * syswk->app->rangeWidth].dfPosition = x + (getPosition + y * 2);
                    arg->data[x + y * syswk->app->rangeWidth].flag = BOX2_POKEMON_ICON_MOVE_VISIBLE;
                    PokemonIconMoveParamMake(syswk, &arg->data[x + y * syswk->app->rangeWidth]);
                }
            }
        } else {
            arg->data[0].iconPosition = BOX2_BOXLIST_POSITION;
            arg->data[0].mvPosition = getPosition;
            arg->data[0].dfPosition = getPosition;
            arg->data[0].flag = BOX2_POKEMON_ICON_MOVE_VISIBLE;
            if (syswk->tray == syswk->getTray) {
                arg->data[1].iconPosition = getPosition;
                arg->data[1].mvPosition = getPosition;
                arg->data[1].dfPosition = getPosition;
                arg->data[1].flag = BOX2_POKEMON_ICON_MOVE_VISIBLE;
            }
            PokemonIconMoveParamMake(syswk, &arg->data[0]);
        }
        return FALSE;
    }

    if ((getPosition == putPosition && (getPosition >= BOX2_PARTY_POSITION || syswk->tray == syswk->getTray)) ||
        Box2Main_PokemonMoveCheck(syswk, getPosition, putPosition) == FALSE) {
        arg->getPosition = BOX2_GET_NONE;
        arg->putPosition = BOX2_GET_NONE;
        if (syswk->moveMode == BOX2_MOVE_MODE_RANGE && getPosition >= BOX2_PARTY_POSITION) {
            arg->mode = BOX2_POKEMON_MOVE_INDIVIDUAL;
            for (y = 0; y < syswk->app->rangeHeight; y++) {
                for (x = 0; x < syswk->app->rangeWidth; x++) {
                    arg->data[x + y * syswk->app->rangeWidth].iconPosition =
                        x + (y * syswk->app->rangeWidth + BOX2_BOXLIST_POSITION);
                    arg->data[x + y * syswk->app->rangeWidth].mvPosition = x + (getPosition + y * 2);
                    arg->data[x + y * syswk->app->rangeWidth].dfPosition = x + (getPosition + y * 2);
                    arg->data[x + y * syswk->app->rangeWidth].flag = BOX2_POKEMON_ICON_MOVE_VISIBLE;
                    PokemonIconMoveParamMake(syswk, &arg->data[x + y * syswk->app->rangeWidth]);
                }
            }
        } else {
            arg->data[0].iconPosition = BOX2_BOXLIST_POSITION;
            arg->data[0].mvPosition = getPosition;
            arg->data[0].dfPosition = getPosition;
            arg->data[0].flag = BOX2_POKEMON_ICON_MOVE_VISIBLE;
            arg->data[1].iconPosition = getPosition;
            arg->data[1].mvPosition = getPosition;
            arg->data[1].dfPosition = getPosition;
            arg->data[1].flag = BOX2_POKEMON_ICON_MOVE_VISIBLE;
            PokemonIconMoveParamMake(syswk, &arg->data[0]);
        }
        return FALSE;
    }

    arg->getPosition = getPosition;
    arg->putPosition = putPosition;
    count = PokemonParty_GetPkmCount(syswk->param->party);

    // To a box of the box list
    if (putPosition >= BOX2_BOXLIST_POSITION) {
        if (syswk->moveMode == BOX2_MOVE_MODE_RANGE) {
            if (getPosition >= BOX2_PARTY_POSITION) {
                u8 mask;
                u8 n;

                arg->mode = BOX2_POKEMON_MOVE_INDIVIDUAL;
                start = getPosition - BOX2_PARTY_POSITION;
                n = 0;
                for (y = 0; y < syswk->app->rangeHeight; y++) {
                    for (x = 0; x < syswk->app->rangeWidth; x++) {
                        if (x + (start + y * 2) < count) {
                            arg->data[n].iconPosition = x + (y * syswk->app->rangeWidth + BOX2_BOXLIST_POSITION);
                            arg->data[n].mvPosition = putPosition;
                            arg->data[n].dfPosition = x + (getPosition + y * 2);
                            arg->data[n].flag = BOX2_POKEMON_ICON_MOVE_VISIBLE;
                            PokemonIconMoveParamMake(syswk, &arg->data[n]);
                            n++;
                        }
                    }
                }
                // The Pokémon after the range close up
                mask = 0;
                for (i = 0; i < count; i++) {
                    mask |= 1 << i;
                }
                for (j = 0; j < count; j++) {
                    for (y = 0; y < syswk->app->rangeHeight; y++) {
                        u32 row = start + y * 2;
                        if (j >= row && j < syswk->app->rangeWidth + row) {
                            mask ^= 1 << j;
                        }
                    }
                }
                for (i = start + 1; i < count; i++) {
                    for (y = 0; y < syswk->app->rangeHeight; y++) {
                        u32 row = start + y * 2;
                        if (i >= row && i < syswk->app->rangeWidth + row) {
                            break;
                        }
                    }
                    if (y == syswk->app->rangeHeight) {
                        mask ^= 1 << i;
                        arg->data[n].iconPosition = i + BOX2_PARTY_POSITION;
                        arg->data[n].dfPosition = i + BOX2_PARTY_POSITION;
                        for (j = 0; j < i; j++) {
                            if (!(mask & (1 << j))) {
                                arg->data[n].mvPosition = j + BOX2_PARTY_POSITION;
                                mask |= 1 << j;
                                break;
                            }
                        }
                        arg->data[n].flag = BOX2_POKEMON_ICON_MOVE_VISIBLE;
                        PokemonIconMoveSubParamMake(syswk, &arg->data[n]);
                        n++;
                    }
                }
            } else {
                arg->data[0].iconPosition = BOX2_BOXLIST_POSITION;
                arg->data[0].mvPosition = putPosition;
                arg->data[0].dfPosition = BOX2_BOXLIST_POSITION;
                arg->data[0].flag = BOX2_POKEMON_ICON_MOVE_VISIBLE;
                PokemonIconMoveParamMake(syswk, &arg->data[0]);
            }
        } else {
            arg->data[0].iconPosition = BOX2_BOXLIST_POSITION;
            arg->data[0].mvPosition = putPosition;
            arg->data[0].dfPosition = BOX2_BOXLIST_POSITION;
            arg->data[0].flag = BOX2_POKEMON_ICON_MOVE_VISIBLE;
            PokemonIconMoveParamMake(syswk, &arg->data[0]);
            if (getPosition >= BOX2_PARTY_POSITION) {
                for (i = getPosition - BOX2_PARTY_POSITION + 1; i < count; i++) {
                    arg->data[i].iconPosition = i + BOX2_PARTY_POSITION;
                    arg->data[i].mvPosition = i + BOX2_PARTY_POSITION - 1;
                    arg->data[i].dfPosition = i + BOX2_PARTY_POSITION;
                    arg->data[i].flag = BOX2_POKEMON_ICON_MOVE_VISIBLE;
                    PokemonIconMoveSubParamMake(syswk, &arg->data[i]);
                }
                arg->data[count].iconPosition = getPosition;
                arg->data[count].mvPosition = count + BOX2_PARTY_POSITION - 1;
                arg->data[count].dfPosition = getPosition;
                arg->data[count].flag = BOX2_POKEMON_ICON_MOVE_VISIBLE;
                PokemonIconMoveSubParamMake(syswk, &arg->data[count]);
            }
        }
        return TRUE;
    }

    // From a box that isn't shown
    if (syswk->tray != syswk->getTray && getPosition < BOX2_PARTY_POSITION) {
        if (putPosition >= BOX2_PARTY_POSITION && putPosition > count + BOX2_PARTY_POSITION) {
            putPosition = count + BOX2_PARTY_POSITION;
        }
        arg->data[0].iconPosition = BOX2_BOXLIST_POSITION;
        arg->data[0].mvPosition = putPosition;
        arg->data[0].dfPosition = getPosition;
        arg->data[0].flag = BOX2_POKEMON_ICON_MOVE_VISIBLE;
        arg->data[1].iconPosition = putPosition;
        arg->data[1].mvPosition = putPosition;
        arg->data[1].dfPosition = putPosition;
        arg->data[1].flag = BOX2_POKEMON_ICON_MOVE_HIDE_AFTER;
        PokemonIconMoveParamMake(syswk, &arg->data[0]);
        PokemonIconMoveParamMake(syswk, &arg->data[1]);
        return TRUE;
    }

    if (getPosition < BOX2_PARTY_POSITION) {
        if (putPosition < BOX2_PARTY_POSITION) {
            PokemonIconChgDataMake(syswk, getPosition, putPosition);
        } else if (putPosition - BOX2_PARTY_POSITION < count) {
            PokemonIconChgDataMake(syswk, getPosition, putPosition);
        } else if (syswk->moveMode != BOX2_MOVE_MODE_RANGE) {
            PokemonIconChgDataMake(syswk, getPosition, count + BOX2_PARTY_POSITION);
        } else {
            // A range of the box goes to the end of the party
            u8 n = 0;

            arg->mode = BOX2_POKEMON_MOVE_INDIVIDUAL;
            for (y = 0; y < syswk->app->rangeHeight; y++) {
                for (x = 0; x < syswk->app->rangeWidth; x++) {
                    if (syswk->app->rangeFlags[y * 6 + x] != 0) {
                        arg->data[n].iconPosition = x + (y * syswk->app->rangeWidth + BOX2_BOXLIST_POSITION);
                        arg->data[n].mvPosition = count + BOX2_PARTY_POSITION + n;
                        arg->data[n].dfPosition = x + (getPosition + y * 6);
                        arg->data[n].flag = BOX2_POKEMON_ICON_MOVE_VISIBLE;
                        PokemonIconMoveParamMake(syswk, &arg->data[n]);
                        n++;
                    }
                }
            }
        }
    } else if (putPosition < BOX2_PARTY_POSITION) {
        u8 n = 0;

        if (Box2Main_GetPokemonParam(syswk, putPosition, syswk->tray, PKM_PARAM_SPECIES_VALID, NULL) != 0) {
            PokemonIconChgDataMake(syswk, getPosition, putPosition);
        } else if (syswk->moveMode != BOX2_MOVE_MODE_RANGE) {
            // The party closes up behind the Pokémon that leaves it
            start = getPosition - BOX2_PARTY_POSITION;
            for (i = start + 1; i < count; i++) {
                arg->data[i].iconPosition = i + BOX2_PARTY_POSITION;
                arg->data[i].mvPosition = i + BOX2_PARTY_POSITION - 1;
                arg->data[i].dfPosition = i + BOX2_PARTY_POSITION;
                arg->data[i].flag = BOX2_POKEMON_ICON_MOVE_VISIBLE;
                PokemonIconMoveParamMake(syswk, &arg->data[i]);
            }
            arg->data[start].iconPosition = BOX2_BOXLIST_POSITION;
            arg->data[start].mvPosition = putPosition;
            arg->data[start].dfPosition = getPosition;
            arg->data[start].flag = BOX2_POKEMON_ICON_MOVE_VISIBLE;
            PokemonIconMoveParamMake(syswk, &arg->data[start]);
            arg->data[count].iconPosition = putPosition;
            arg->data[count].mvPosition = count + BOX2_PARTY_POSITION - 1;
            arg->data[count].dfPosition = putPosition;
            arg->data[count].flag = BOX2_POKEMON_ICON_MOVE_VISIBLE;
            PokemonIconMoveParamMake(syswk, &arg->data[count]);
        } else {
            // A range of the party goes to the box
            u8 col, row;
            u8 mask;

            arg->mode = BOX2_POKEMON_MOVE_INDIVIDUAL;
            start = getPosition - BOX2_PARTY_POSITION;
            for (row = 0; row < syswk->app->rangeHeight; row++) {
                for (col = 0; col < syswk->app->rangeWidth; col++) {
                    if (col + (start + row * 2) < count) {
                        arg->data[n].iconPosition = col + (row * syswk->app->rangeWidth + BOX2_BOXLIST_POSITION);
                        arg->data[n].mvPosition = col + (putPosition + row * 6);
                        arg->data[n].dfPosition = col + (getPosition + row * 2);
                        arg->data[n].flag = BOX2_POKEMON_ICON_MOVE_VISIBLE;
                        PokemonIconMoveParamMake(syswk, &arg->data[n]);
                        n++;
                    }
                }
            }
            mask = 0;
            for (i = 0; i < count; i++) {
                mask |= 1 << i;
            }
            for (i = 0; i < count; i++) {
                for (row = 0; row < syswk->app->rangeHeight; row++) {
                    u32 first = start + row * 2;
                    if (i >= first && i < syswk->app->rangeWidth + first) {
                        mask ^= 1 << i;
                    }
                }
            }
            for (i = start + 1; i < count; i++) {
                for (row = 0; row < syswk->app->rangeHeight; row++) {
                    u32 first = start + row * 2;
                    if (i >= first && i < syswk->app->rangeWidth + first) {
                        break;
                    }
                }
                if (row == syswk->app->rangeHeight) {
                    u8 k;

                    mask ^= 1 << i;
                    arg->data[n].iconPosition = i + BOX2_PARTY_POSITION;
                    arg->data[n].dfPosition = i + BOX2_PARTY_POSITION;
                    for (k = 0; k < i; k++) {
                        if (!(mask & (1 << k))) {
                            arg->data[n].mvPosition = k + BOX2_PARTY_POSITION;
                            mask |= 1 << k;
                            break;
                        }
                    }
                    arg->data[n].flag = BOX2_POKEMON_ICON_MOVE_VISIBLE;
                    PokemonIconMoveParamMake(syswk, &arg->data[n]);
                    n++;
                }
            }
        }
    } else if (putPosition - BOX2_PARTY_POSITION < count) {
        // Within the party
        PokemonIconChgDataMake(syswk, getPosition, putPosition);
    } else if (syswk->moveMode != BOX2_MOVE_MODE_RANGE) {
        start = getPosition - BOX2_PARTY_POSITION;
        for (i = start + 1; i < count; i++) {
            arg->data[i].iconPosition = i + BOX2_PARTY_POSITION;
            arg->data[i].mvPosition = i + BOX2_PARTY_POSITION - 1;
            arg->data[i].dfPosition = i + BOX2_PARTY_POSITION;
            arg->data[i].flag = BOX2_POKEMON_ICON_MOVE_VISIBLE;
            PokemonIconMoveParamMake(syswk, &arg->data[i]);
        }
        arg->data[start].iconPosition = BOX2_BOXLIST_POSITION;
        arg->data[start].mvPosition = count + BOX2_PARTY_POSITION - 1;
        arg->data[start].dfPosition = getPosition;
        arg->data[start].flag = BOX2_POKEMON_ICON_MOVE_VISIBLE;
        PokemonIconMoveParamMake(syswk, &arg->data[start]);
    } else {
        // A range of the party goes to its end
        u8 mask;
        u8 n;

        arg->mode = BOX2_POKEMON_MOVE_INDIVIDUAL;
        start = getPosition - BOX2_PARTY_POSITION;
        mask = 0;
        n = 0;
        for (i = 0; i < count; i++) {
            mask |= 1 << i;
        }
        for (i = 0; i < count; i++) {
            for (y = 0; y < syswk->app->rangeHeight; y++) {
                u32 row = start + y * 2;
                if (i >= row && i < syswk->app->rangeWidth + row) {
                    mask ^= 1 << i;
                }
            }
        }
        for (y = start + 1; y < count; y++) {
            for (i = 0; i < syswk->app->rangeHeight; i++) {
                u32 row = start + i * 2;
                if (y >= row && y < syswk->app->rangeWidth + row) {
                    break;
                }
            }
            if (i == syswk->app->rangeHeight) {
                mask ^= 1 << y;
                arg->data[n].iconPosition = y + BOX2_PARTY_POSITION;
                arg->data[n].dfPosition = y + BOX2_PARTY_POSITION;
                for (j = 0; j < y; j++) {
                    if (!(mask & (1 << j))) {
                        arg->data[n].mvPosition = j + BOX2_PARTY_POSITION;
                        mask |= 1 << j;
                        break;
                    }
                }
                arg->data[n].flag = BOX2_POKEMON_ICON_MOVE_VISIBLE;
                PokemonIconMoveParamMake(syswk, &arg->data[n]);
                n++;
            }
        }
        for (y = 0; y < syswk->app->rangeHeight; y++) {
            for (x = 0; x < syswk->app->rangeWidth; x++) {
                if (x + (start + y * 2) < count) {
                    Box2PokemonMoveData *data = &arg->data[n];
                    u8 k;

                    data->iconPosition = x + (y * syswk->app->rangeWidth + BOX2_BOXLIST_POSITION);
                    data->dfPosition = x + (getPosition + y * 2);
                    for (k = 0; k < count; k++) {
                        if (!(mask & (1 << k))) {
                            data->mvPosition = k + BOX2_PARTY_POSITION;
                            data->flag = BOX2_POKEMON_ICON_MOVE_VISIBLE;
                            mask ^= 1 << k;
                            break;
                        }
                    }
                    PokemonIconMoveParamMake(syswk, data);
                    n++;
                }
            }
        }
    }
    return TRUE;
}

// Sets up the moves of the icons when a party Pokémon is dropped into the box
static void PokemonIconPartyOutDataMake(Box2SystemWork *syswk, u32 getPosition, u32 putPosition) {
    Box2PokemonMoveWork *data = syswk->app->vfunk.work;
    u32 count;
    u32 i;
    u32 index;

    data->mode = BOX2_POKEMON_MOVE_GROUP;
    MI_CpuFill8(data->data, 0, sizeof(data->data));
    if (putPosition == BOX2_GET_NONE || Box2Main_PartyOutCheck(syswk, getPosition, putPosition) == FALSE) {
        data->getPosition = BOX2_GET_NONE;
        data->putPosition = BOX2_GET_NONE;
        data->data[0].iconPosition = BOX2_BOXLIST_POSITION;
        data->data[0].mvPosition = getPosition;
        data->data[0].dfPosition = getPosition;
        data->data[0].flag = BOX2_POKEMON_ICON_MOVE_VISIBLE;
        data->data[1].iconPosition = getPosition;
        data->data[1].mvPosition = getPosition;
        data->data[1].dfPosition = getPosition;
        data->data[1].flag = BOX2_POKEMON_ICON_MOVE_VISIBLE;
        PokemonIconMoveParamMake(syswk, &data->data[0]);
        return;
    }
    // A Pokémon dropped on another goes to the first free slot
    if (Box2Main_GetPokemonParam(syswk, putPosition, syswk->tray, PKM_PARAM_SPECIES_VALID, NULL) != 0) {
        int tray = syswk->tray;
        int slot = 0;

        BoxSaveAccessor_GetNextFreeBoxSlot(syswk->param->boxes, &tray, &slot);
        putPosition = slot;
    }
    data->getPosition = getPosition;
    data->putPosition = putPosition;
    count = PokemonParty_GetPkmCount(syswk->param->party);
    if (putPosition < BOX2_PARTY_POSITION) {
        index = getPosition - BOX2_PARTY_POSITION;
        for (i = index + 1; i < count; i++) {
            data->data[i].iconPosition = i + BOX2_PARTY_POSITION;
            data->data[i].mvPosition = i + BOX2_PARTY_POSITION - 1;
            data->data[i].dfPosition = i + BOX2_PARTY_POSITION;
            data->data[i].flag = BOX2_POKEMON_ICON_MOVE_VISIBLE;
            PokemonIconChgParamMake(syswk, &data->data[i]);
        }
        data->data[index].iconPosition = BOX2_BOXLIST_POSITION;
        data->data[index].mvPosition = putPosition;
        data->data[index].dfPosition = getPosition;
        data->data[index].flag = BOX2_POKEMON_ICON_MOVE_VISIBLE;
        PokemonIconChgParamMake(syswk, &data->data[index]);
        data->data[count].iconPosition = putPosition;
        data->data[count].mvPosition = count + BOX2_PARTY_POSITION - 1;
        data->data[count].dfPosition = putPosition;
        data->data[count].flag = BOX2_POKEMON_ICON_MOVE_VISIBLE;
        PokemonIconChgParamMake(syswk, &data->data[count]);
    }
}

// Sets up the moves of the icons when a box Pokémon is dropped into the party
static void PokemonIconPartyInDataMake(Box2SystemWork *syswk, u32 getPosition, u32 putPosition) {
    Box2PokemonMoveWork *data = syswk->app->vfunk.work;
    u32 count;

    data->mode = BOX2_POKEMON_MOVE_GROUP;
    MI_CpuFill8(data->data, 0, sizeof(data->data));
    count = PokemonParty_GetPkmCount(syswk->param->party);
    if (putPosition == BOX2_GET_NONE || count == PARTY_SIZE) {
        data->getPosition = BOX2_GET_NONE;
        data->putPosition = BOX2_GET_NONE;
        data->data[0].iconPosition = BOX2_BOXLIST_POSITION;
        data->data[0].mvPosition = getPosition;
        data->data[0].dfPosition = getPosition;
        data->data[0].flag = BOX2_POKEMON_ICON_MOVE_VISIBLE;
        data->data[1].iconPosition = getPosition;
        data->data[1].mvPosition = getPosition;
        data->data[1].dfPosition = getPosition;
        data->data[1].flag = BOX2_POKEMON_ICON_MOVE_VISIBLE;
        PokemonIconMoveParamMake(syswk, &data->data[0]);
        return;
    }
    if (putPosition <= count + BOX2_PARTY_POSITION - 1) {
        putPosition = count + BOX2_PARTY_POSITION;
    }
    data->getPosition = getPosition;
    data->putPosition = putPosition;
    PokemonIconChgDataMake(syswk, getPosition, count + BOX2_PARTY_POSITION);
}

// Where the icon at iconPosition is going, or the cursor's position if it doesn't move
static u32 Box2Main_GetPokemonMoveDest(Box2SystemWork *syswk, u32 iconPosition) {
    Box2PokemonMoveWork *data = syswk->app->vfunk.work;
    u32 i;

    for (i = 0; i < BOX2_POKEMON_MOVE_MAX; i++) {
        if (data->data[i].flag != BOX2_POKEMON_ICON_MOVE_NONE && iconPosition == data->data[i].iconPosition) {
            return data->data[i].mvPosition;
        }
    }
    return syswk->pos;
}

// Sets up the moves of the icons of the party when the Pokémon at pos is released
static void PokemonIconFreeDataMake(Box2SystemWork *syswk, u32 pos) {
    Box2PokemonMoveWork *data = syswk->app->vfunk.work;
    u32 index = pos - BOX2_PARTY_POSITION;
    u32 i;

    data->mode = BOX2_POKEMON_MOVE_GROUP;
    MI_CpuFill8(data->data, 0, sizeof(data->data));
    for (i = 0; i < PARTY_SIZE; i++) {
        data->data[i].iconPosition = i + BOX2_PARTY_POSITION;
        data->data[i].mvPosition = i + BOX2_PARTY_POSITION;
        data->data[i].dfPosition = i + BOX2_PARTY_POSITION;
        data->data[i].flag = BOX2_POKEMON_ICON_MOVE_NONE;
    }
    data->data[i].flag = BOX2_POKEMON_ICON_MOVE_NONE;
    for (i = index + 1; i < PARTY_SIZE; i++) {
        data->data[i].mvPosition = i + BOX2_PARTY_POSITION - 1;
        data->data[i].flag = BOX2_POKEMON_ICON_MOVE_VISIBLE;
        PokemonIconMoveParamMake(syswk, &data->data[i]);
    }
    data->data[index].mvPosition = BOX2_PARTY_POSITION + 5;
    data->data[index].flag = BOX2_POKEMON_ICON_MOVE_VISIBLE;
    PokemonIconMoveParamMake(syswk, &data->data[index]);
}

// Moves the actors of the moved icons to their new positions in pokemonIconId
static void PokemonIconBufPositionChange(Box2SystemWork *syswk, Box2PokemonMoveWork *arg) {
    u8 ids[BOX2_POKEMON_MOVE_MAX];
    u16 heldPosition = BOX2_HELD_POSITION_NONE;
    u16 i;

    for (i = 0; i < BOX2_POKEMON_MOVE_MAX; i++) {
        if (arg->data[i].flag != BOX2_POKEMON_ICON_MOVE_NONE) {
            ids[i] = syswk->app->pokemonIconId[arg->data[i].dfPosition];
        }
    }
    for (i = 0; i < BOX2_POKEMON_MOVE_MAX; i++) {
        Box2PokemonMoveData *data = &arg->data[i];
        if (data->flag != BOX2_POKEMON_ICON_MOVE_NONE) {
            if (data->mvPosition <= BOX2_BOXLIST_POSITION) {
                syswk->app->pokemonIconId[data->mvPosition] = ids[i];
                if (data->iconPosition == BOX2_BOXLIST_POSITION) {
                    heldPosition = data->mvPosition;
                }
            } else {
                syswk->app->pokemonIconId[BOX2_BOXLIST_POSITION] = ids[i];
                if (data->iconPosition == BOX2_BOXLIST_POSITION) {
                    heldPosition = BOX2_BOXLIST_POSITION;
                }
            }
        }
    }
    if (heldPosition != BOX2_HELD_POSITION_NONE) {
        Box2Obj_PutDownRangeIcons(syswk->app, heldPosition, syswk->app->rangeWidth, syswk->app->rangeHeight);
    }
    for (i = 0; i < BOX2_BOXLIST_POSITION; i++) {
        Box2Obj_SetIconPriority(syswk->app, i, TRUE);
    }
}

static void PokemonIconBufPositionChangeRange(Box2SystemWork *syswk, Box2PokemonMoveWork *arg) {
    s16 i;
    s16 x;
    u32 width;
    u8 id;

    if (arg->mode == BOX2_POKEMON_MOVE_INDIVIDUAL) {
        for (i = 0; i < BOX2_POKEMON_MOVE_MAX; i++) {
            Box2PokemonMoveData *data = &arg->data[i];
            if (data->flag != BOX2_POKEMON_ICON_MOVE_NONE && data->mvPosition < BOX2_BOXLIST_POSITION) {
                id = syswk->app->pokemonIconId[data->mvPosition];
                syswk->app->pokemonIconId[data->mvPosition] = syswk->app->pokemonIconId[data->iconPosition];
                syswk->app->pokemonIconId[data->iconPosition] = id;
            }
        }
    } else {
        if (arg->data[0].mvPosition < BOX2_BOXLIST_POSITION) {
            width = (u16)Box2Main_GetRowWidth(syswk, arg->data[0].mvPosition);
        } else {
            width = syswk->app->rangeWidth;
        }
        if (arg->data[0].mvPosition < BOX2_BOXLIST_POSITION) {
            for (i = 0; i < syswk->app->rangeHeight; i++) {
                for (x = 0; x < syswk->app->rangeWidth; x++) {
                    if (syswk->app->rangeFlags[i * 6 + x] != 0) {
                        id = syswk->app->pokemonIconId[arg->data[0].iconPosition + i * syswk->app->rangeWidth + x];
                        syswk->app->pokemonIconId[arg->data[0].iconPosition + i * syswk->app->rangeWidth + x] =
                            syswk->app->pokemonIconId[arg->data[0].mvPosition + i * width + x];
                        syswk->app->pokemonIconId[arg->data[0].mvPosition + i * width + x] = id;
                    }
                }
            }
        }
    }
    for (i = 0; i < BOX2_BOXLIST_POSITION; i++) {
        Box2Obj_SetIconPriority(syswk->app, i, TRUE);
    }
}

static void PokemonIconBufPositionChangeAll(Box2SystemWork *syswk, Box2PokemonMoveWork *data) {
    if (syswk->moveMode == BOX2_MOVE_MODE_RANGE) {
        PokemonIconBufPositionChangeRange(syswk, data);
    } else {
        PokemonIconBufPositionChange(syswk, data);
    }
}

// The index of a move among the field moves that keep a Pokémon from being released; none in this game
static int PokemonFreeMoveCheck(u16 move) {
    return -1;
}

void Box2Main_PokemonFreeCreate(Box2SystemWork *syswk) {
    Box2PokemonFreeWork *data;
    BoxPkm *pkm;
    u32 i;

    syswk->app->subWork =
        GFL_HeapAllocate(HEAPID_TAIL(HEAPID_BOX2_APP), sizeof(Box2PokemonFreeWork), FALSE, "box2_main.c", 3460);
    data = syswk->app->subWork;
    data->cap = syswk->app->actors[syswk->app->pokemonIconId[syswk->pos]];
    data->checkCount = 0;
    data->checkFlag = 0;
    pkm = Box2Main_GetBoxPkm(syswk, syswk->tray, syswk->pos);
    for (i = 0; i < 4; i++) {
        int moveId = PokemonFreeMoveCheck(PML_PkmGetParam(pkm, PKM_PARAM_MOVE1 + i, NULL));
        if (moveId != -1) {
            data->checkFlag |= 1 << moveId;
            return;
        }
    }
}

void Box2Main_PokemonFreeExit(Box2SystemWork *syswk) {
    GFL_HeapFree(syswk->app->subWork);
}

// Checks some Pokémon of the boxes and the party for the field moves of the one being released; FALSE once all are
// checked
BOOL Box2Main_PokemonFreeMoveCheck(Box2SystemWork *syswk) {
    Box2PokemonFreeWork *data = syswk->app->subWork;
    u16 pos = data->checkCount;
    u32 n;
    u32 i;
    BoxPkm *pkm;

    if (pos == BOX2_TRAY_MAX * BOX2_TRAY_POKEMON_MAX + 6) {
        return FALSE;
    }
    for (n = 0; n < 15; n++) {
        if (pos < BOX2_TRAY_MAX * BOX2_TRAY_POKEMON_MAX) {
            int tray = pos / BOX2_TRAY_POKEMON_MAX;
            int slot = pos % BOX2_TRAY_POKEMON_MAX;

            if (tray == syswk->tray && slot == syswk->pos) {
                pkm = NULL;
            } else {
                pkm = Box2Main_GetBoxPkm(syswk, tray, slot);
            }
        } else if (pos - BOX2_TRAY_MAX * BOX2_TRAY_POKEMON_MAX == syswk->pos - BOX2_PARTY_POSITION) {
            pkm = NULL;
        } else {
            pkm = Box2Main_GetBoxPkm(syswk, BOX2_GET_NONE, pos - BOX2_TRAY_MAX * BOX2_TRAY_POKEMON_MAX);
        }
        if (pkm != NULL && PML_PkmGetParam(pkm, PKM_PARAM_SPECIES_VALID, NULL) != 0) {
            for (i = 0; i < 4; i++) {
                int moveId = PokemonFreeMoveCheck(PML_PkmGetParam(pkm, PKM_PARAM_MOVE1 + i, NULL));
                if (moveId != -1) {
                    data->checkFlag = data->checkFlag & (0xff ^ (1 << moveId));
                }
            }
        }
        data->checkCount++;
        pos = data->checkCount;
        if (pos == BOX2_TRAY_MAX * BOX2_TRAY_POKEMON_MAX + 6) {
            return FALSE;
        }
    }
    return TRUE;
}

// Records whether Chatot is still in the party, which keeps its recorded cry
void Box2Main_UpdateChatter(Box2SystemWork *syswk) {
    Box2Param *param = syswk->param;

    if (param->mode == BOX2_MODE_BATTLE_BOX || param->mode == BOX2_MODE_DREAM_WORLD) {
        return;
    }
    checkChatotInParty(getChatterDataAddress(param->gameData), param->party);
}

// Starts moving the item icon to the position pos, from where it is
static void ItemIconMoveMakeCore(Box2SystemWork *syswk, u32 setPosition, u32 putPosition, u32 mvMode, BOOL hand) {
    Box2ItemMoveWork *data = syswk->app->vfunk.work;
    s16 cx, cy;
    s16 px, py;
    int diff;

    Box2Obj_GetPosition(syswk->app, BOX2_ACTOR_ITEM_ICON, &cx, &cy, CELL_ACTOR_SURFACE_MAIN);
    Box2Obj_GetIconPosition(putPosition, &px, &py, mvMode);
    if (hand == TRUE) {
        px += 8;
        py += 8;
    } else {
        py += 4;
    }
    data->putPosition = putPosition;
    data->setPosition = setPosition;
    data->cnt = 0;
    data->mvMode = mvMode;
    if (cx > px) {
        data->mvX = 1;
        diff = cx - px;
    } else {
        data->mvX = 0;
        diff = px - cx;
    }
    data->mx = (diff << 8) / BOX2_ITEMMOVE_COUNT;
    if (cy > py) {
        data->mvY = 1;
        diff = cy - py;
    } else {
        data->mvY = 0;
        diff = py - cy;
    }
    data->my = (diff << 8) / BOX2_ITEMMOVE_COUNT;
    data->nowX = cx << 8;
    data->nowY = cy << 8;
}

// Starts moving the item icon to the tray scroll arrow
static void Box2Main_ItemIconMoveMakeScroll(Box2SystemWork *syswk, u32 mvMode) {
    Box2ItemMoveWork *data = syswk->app->vfunk.work;
    s16 cx, cy;
    s16 px, py;
    int diff;

    Box2Obj_GetPosition(syswk->app, BOX2_ACTOR_ITEM_ICON, &cx, &cy, CELL_ACTOR_SURFACE_MAIN);
    if (syswk->tray > syswk->getTray) {
        Box2Obj_GetPosition(syswk->app, BOX2_ACTOR_SCROLL_LEFT, &px, &py, CELL_ACTOR_SURFACE_MAIN);
    } else {
        Box2Obj_GetPosition(syswk->app, BOX2_ACTOR_SCROLL_RIGHT, &px, &py, CELL_ACTOR_SURFACE_MAIN);
    }
    data->putPosition = BOX2_GET_NONE;
    data->setPosition = BOX2_GET_NONE;
    data->cnt = 0;
    data->mvMode = mvMode;
    if (cx > px) {
        data->mvX = 1;
        diff = cx - px;
    } else {
        data->mvX = 0;
        diff = px - cx;
    }
    data->mx = (diff << 8) / BOX2_ITEMMOVE_COUNT;
    if (cy > py) {
        data->mvY = 1;
        diff = cy - py;
    } else {
        data->mvY = 0;
        diff = py - cy;
    }
    data->my = (diff << 8) / BOX2_ITEMMOVE_COUNT;
    data->nowX = cx << 8;
    data->nowY = cy << 8;
}

static void Box2Main_ItemIconMoveMakeHand(Box2SystemWork *syswk, u32 setPosition, u32 putPosition, u32 mvMode) {
    ItemIconMoveMakeCore(syswk, setPosition, putPosition, mvMode, TRUE);
}

static void Box2Main_ItemIconMoveMake(Box2SystemWork *syswk, u32 putPosition, u32 mvMode) {
    ItemIconMoveMakeCore(syswk, syswk->app->pokemonPutKey, putPosition, mvMode, FALSE);
}

static BOOL ItemIconMoveMain(Box2SystemWork *syswk, BOOL hand) {
    Box2ItemMoveWork *data = syswk->app->vfunk.work;

    if (data->cnt == BOX2_ITEMMOVE_COUNT) {
        if (data->putPosition != BOX2_GET_NONE) {
            if (hand == TRUE) {
                Box2Obj_PutItemIconAtIcon(syswk->app, data->putPosition, data->mvMode);
            } else {
                Box2Obj_PutItemIconAtCursor(syswk->app, data->putPosition, data->mvMode);
            }
        }
        Box2Obj_MoveItemOutline(syswk->app);
        return FALSE;
    }
    if (data->mvX == 0) {
        data->nowX += data->mx;
    } else {
        data->nowX -= data->mx;
    }
    if (data->mvY == 0) {
        data->nowY += data->my;
    } else {
        data->nowY -= data->my;
    }
    Box2Obj_SetItemIconPosition(syswk->app, (s16)(data->nowX >> 8), (s16)(data->nowY >> 8));
    Box2Obj_MoveItemOutline(syswk->app);
    data->cnt++;
    return TRUE;
}

static BOOL Box2Main_VFunctionItemIconMoveHand(Box2SystemWork *syswk) {
    return ItemIconMoveMain(syswk, TRUE);
}

static BOOL Box2Main_VFunctionItemIconMove(Box2SystemWork *syswk) {
    return ItemIconMoveMain(syswk, FALSE);
}

// Moves the box list's scroll by mv boxes, around the boxes that are open
u8 Box2Main_GetTrayScroll(Box2SystemWork *syswk, s8 mv) {
    s8 pos = (s8)syswk->trayScroll + mv;

    if (pos < 0) {
        pos = pos + (s8)syswk->trayMax;
    } else if (pos >= syswk->trayMax) {
        pos = pos - (s8)syswk->trayMax;
    }
    return pos;
}

static void WallCharLoad(Box2SystemWork *syswk, u32 wallpaper, u32 offset) {
    NNSG2dCharacterData *character;
    void *buf = GFL_G2DIOReadBGNCGR(ARCID_BOX2, wallpaper + 14, TRUE, &character, HEAPID_BOX2_APP);

    GFL_BGSystemLoadChar(3, character->pRawData, character->szByte, offset);
    GFL_HeapFree(buf);
}

static void WallPaletteLoad(Box2SystemWork *syswk, u32 wallpaper, u32 palette) {
    GFL_BGSystemLoadNCLRDefault(ARCID_BOX2, wallpaper + 38, 0, palette * 32, 0x20, HEAPID_BOX2_APP);
}

static void WallScreenLoad(Box2SystemWork *syswk, u32 wallpaper, u32 x, u32 charOffset, u32 palette) {
    NNSG2dScreenData *script;
    void *buf;
    u16 *raw;
    u32 px;
    u8 y, i;
    u16 tile;

    buf = GFL_G2DIOReadNSCR(ARCID_BOX2, 13, TRUE, &script, HEAPID_BOX2_APP);
    raw = (u16 *)script->rawData;
    for (y = 0; y < 20; y++) {
        u16 *row = &raw[y * 21];
        px = x;
        for (i = 0; i < 21; i++) {
            tile = charOffset + ((palette << 12) + (row[i] & 0xfff));
            GFL_BGSystemLoadScriptAreaAll(3, &tile, px, y + 1, 1, 1);
            px++;
            if (px >= 64) {
                px = 0;
            }
        }
    }
    GFL_HeapFree(buf);
    GFL_BGSystemFillScriptArea(3, 0xe287, px, 0, 2, 20, 17);
    GFL_BGSystemFillScriptArea(3, 0xe287 + 41, px, 5, 2, 1, 17);
}

static void WallGraphicSet(Box2SystemWork *syswk, u32 wallpaper, u32 x, u32 charOffset, u32 palette) {
    WallCharLoad(syswk, wallpaper, charOffset);
    WallPaletteLoad(syswk, wallpaper, palette);
    WallScreenLoad(syswk, wallpaper, x, charOffset, palette);
    GFL_BGSystemQueueScriptLoad(3);
}

// Puts a box's wallpaper on the other half of BG 3, which then scrolls to it
void Box2Main_WallPaperSet(Box2SystemWork *syswk, u32 wallpaper, u32 dir) {
    u32 charOffset;
    u32 palette;
    u32 frame;

    if (dir == BOX2_TRAY_SCROLL_L) {
        syswk->app->wallPx -= 23;
        if (syswk->app->wallPx < 0) {
            syswk->app->wallPx += 64;
        }
    } else if (dir == BOX2_TRAY_SCROLL_R) {
        syswk->app->wallPx += 23;
        if (syswk->app->wallPx >= 64) {
            syswk->app->wallPx -= 64;
        }
    }
    if (syswk->app->wallArea == 0) {
        charOffset = 0x25c;
        palette = 14;
    } else {
        charOffset = 0xb8;
        palette = 15;
    }
    syswk->app->wallArea ^= 1;
    WallGraphicSet(syswk, wallpaper, syswk->app->wallPx, charOffset, palette);
    if (dir == BOX2_TRAY_SCROLL_NONE) {
        Box2Bmp_PutTrayName(syswk, syswk->tray, BOX2_FONT_OAM_TRAY_NAME_FIRST);
        Box2Obj_SetFontOamVisible(syswk->app, BOX2_FONT_OAM_TRAY_NAME_SECOND, FALSE);
    } else {
        frame = BOX2_FONT_OAM_TRAY_NAME_FIRST;
        if (Box2Obj_IsFontOamVisible(syswk->app, BOX2_FONT_OAM_TRAY_NAME_FIRST) == TRUE) {
            frame = BOX2_FONT_OAM_TRAY_NAME_SECOND;
        }
        Box2Bmp_PutTrayName(syswk, syswk->tray, frame);
        Box2Obj_PutFontOamOffscreen(syswk->app, frame, dir);
        Box2Obj_SetFontOamVisible(syswk->app, frame, TRUE);
    }
}

// Changes the shown box's wallpaper, with its palette faded in
void Box2Main_WallPaperChange(Box2SystemWork *syswk, u32 wallpaper) {
    u32 charOffset;
    u32 palette;

    if (syswk->app->wallArea == 0) {
        charOffset = 0x25c;
        palette = 14;
    } else {
        charOffset = 0xb8;
        palette = 15;
    }
    syswk->app->wallArea ^= 1;
    WallCharLoad(syswk, wallpaper, charOffset);
    PaletteFade_LoadNCLR(syswk->app->paletteFade, ARCID_BOX2, wallpaper + 38, HEAPID_BOX2_APP, 0, 0x20, palette << 4);
    WallScreenLoad(syswk, wallpaper, syswk->app->wallPx, charOffset, palette);
    GFL_BGSystemQueueScriptLoad(3);
}

u32 Box2Main_GetWallPaperNumber(Box2SystemWork *syswk, u32 tray) {
    return getBoxNumberFromIdx(syswk->param->boxes, tray);
}

// Reads the data of a Pokémon that the upper screen shows; NULL if there is none
static Box2PokemonInfo *PokemonInfoDataMake(BoxPkm *pkm) {
    Box2PokemonInfo *info;
    u32 i;

    if (PML_PkmGetParam(pkm, PKM_PARAM_SPECIES_VALID, NULL) != 0) {
        info = GFL_HeapAllocate(HEAPID_BOX2_APP, sizeof(Box2PokemonInfo), FALSE, "box2_main.c", 4070);
        info->pkm = pkm;
        info->species = PML_PkmGetParam(pkm, PKM_PARAM_SPECIES, NULL);
        info->item = PML_PkmGetParam(pkm, PKM_PARAM_ITEM, NULL);
        info->pid = PML_PkmGetParam(pkm, PKM_PARAM_PID, NULL);
        info->type1 = PML_PkmGetParam(pkm, PKM_PARAM_TYPE1, NULL);
        info->type2 = PML_PkmGetParam(pkm, PKM_PARAM_TYPE2, NULL);
        info->ability = PML_PkmGetParam(pkm, PKM_PARAM_ABILITY, NULL);
        info->nature = PML_PkmGetNature(pkm);
        info->mark = PML_PkmGetParam(pkm, PKM_PARAM_MARKINGS, NULL);
        info->level = PML_PkmGetParam(pkm, PKM_PARAM_LEVEL, NULL);
        info->egg = PML_PkmGetParam(pkm, PKM_PARAM_IS_EGG, NULL);
        if (info->egg == 0) {
            info->sex = PML_PkmGetSex(pkm);
        } else {
            info->sex = 0;
        }
        if (PML_PkmIsRare(pkm) == TRUE) {
            info->rare = 1;
        } else {
            info->rare = 0;
        }
        if (doesPokerusHaveDuration(pkm) == TRUE) {
            info->pokerus = BOX2_POKERUS_ACTIVE;
        } else if (doesPokemonHavePokerus(pkm) == TRUE) {
            info->pokerus = BOX2_POKERUS_CURED;
        } else {
            info->pokerus = BOX2_POKERUS_NONE;
        }
        // Nidoran's names already say their sex
        if (info->species != SPECIES_NIDORAN_F && info->species != SPECIES_NIDORAN_M && info->egg == 0) {
            info->sexPut = 1;
        } else {
            info->sexPut = 0;
        }
        for (i = 0; i < 4; i++) {
            info->moveId[i] = PML_PkmGetParam(pkm, PKM_PARAM_MOVE1 + i, NULL);
        }
    } else {
        info = NULL;
    }
    return info;
}

static void PokemonInfoDataFree(Box2PokemonInfo *info) {
    GFL_HeapFree(info);
}

static void PokemonInfoPutModeNormal(Box2SystemWork *syswk, Box2PokemonInfo *info) {
    Box2Obj_ShowPokemonGraphic(syswk, info, BOX2_ACTOR_POKEMON_GRAPHIC_FIRST);
    Box2Obj_PutTypeIcons(syswk->app, info);
    Box2Bmp_PrintPokemonInfo(syswk, info);
    Box2Main_MarkingPutSub(syswk, info->mark);
    PokemonInfoIconPut(syswk->app, info);
    GFL_BGSystemMoveBGRequest(5, BG_MOVE_SET_Y, 0);
}

// Shows the Pokémon at a position on the upper screen; FALSE if there is none
BOOL Box2Main_PokemonInfoPutCore(Box2SystemWork *syswk, u32 tray, u32 pos) {
    BoxPkm *pkm = Box2Main_GetBoxPkm(syswk, tray, pos);
    BOOL encrypted;
    Box2PokemonInfo *info;

    if (pkm != NULL) {
        encrypted = PML_PkmDecrypt(pkm);
        info = PokemonInfoDataMake(pkm);
        if (info != NULL) {
            PokemonInfoPutModeNormal(syswk, info);
            PokemonInfoDataFree(info);
            PML_PkmReEncrypt(pkm, encrypted);
        } else {
            Box2Main_PokemonInfoOff(syswk);
            PML_PkmReEncrypt(pkm, encrypted);
            return FALSE;
        }
    } else {
        Box2Main_PokemonInfoOff(syswk);
        return FALSE;
    }
    return TRUE;
}

BOOL Box2Main_PokemonInfoPut(Box2SystemWork *syswk, u32 pos) {
    return Box2Main_PokemonInfoPutCore(syswk, syswk->tray, pos);
}

// Redraws the upper screen's Pokémon, as after its item changed
void Box2Main_PokemonInfoRewrite(Box2SystemWork *syswk, u32 pos) {
    BoxPkm *pkm = Box2Main_GetBoxPkm(syswk, syswk->tray, pos);
    BOOL encrypted = PML_PkmDecrypt(pkm);
    Box2PokemonInfo *info = PokemonInfoDataMake(pkm);

    Box2Obj_ShowPokemonGraphic(syswk, info, BOX2_ACTOR_POKEMON_GRAPHIC_FIRST);
    Box2Obj_PutTypeIcons(syswk->app, info);
    Box2Bmp_PrintPokemonInfo(syswk, info);
    PokemonInfoDataFree(info);
    PML_PkmReEncrypt(pkm, encrypted);
}

void Box2Main_PokemonInfoOff(Box2SystemWork *syswk) {
    u32 i;

    if (syswk->app->actors[BOX2_ACTOR_POKEMON_GRAPHIC_FIRST] != NULL) {
        Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_POKEMON_GRAPHIC_FIRST, FALSE);
    }
    if (syswk->app->actors[BOX2_ACTOR_POKEMON_GRAPHIC_SECOND] != NULL) {
        Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_POKEMON_GRAPHIC_SECOND, FALSE);
    }
    for (i = 32; i < 49; i++) {
        Box2Obj_SetVisible(syswk->app, i, FALSE);
    }
    Box2Bmp_ClearPokemonInfo(syswk->app);
    Box2Main_MarkingOff(syswk->app);
    Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_SHINY, FALSE);
    Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_POKERUS_CURED, FALSE);
    Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_POKERUS_ACTIVE, FALSE);
    GFL_BGSystemMoveBGRequest(5, BG_MOVE_SET_Y, 192);
}

void Box2Main_PokemonSelectOff(Box2SystemWork *syswk) {
    Box2Main_PokemonInfoOff(syswk);
    Box2Obj_ShowPokemonOutline(syswk, FALSE);
    syswk->pos = BOX2_GET_NONE;
}

// Shows the six marks of a Pokémon from actor base on, each lit if it is set
static void MarkingPut(Box2SystemWork *syswk, u32 base, u32 mark) {
    u16 i;
    u16 anim;

    for (i = 0; i < BOX2_MARK_COUNT; i++) {
        if (mark & (1 << i)) {
            anim = i * 2 + 1;
        } else {
            anim = i * 2;
        }
        Box2Obj_SetAnim(syswk->app, base + i, anim);
        Box2Obj_SetVisible(syswk->app, base + i, TRUE);
    }
}

void Box2Main_MarkingPutMain(Box2SystemWork *syswk, u32 mark) {
    MarkingPut(syswk, BOX2_ACTOR_MARK_MAIN, mark);
}

void Box2Main_MarkingPutSub(Box2SystemWork *syswk, u32 mark) {
    MarkingPut(syswk, BOX2_ACTOR_MARK_SUB, mark);
}

static void Box2Main_MarkingOff(Box2AppWork *app) {
    u32 i;

    for (i = 0; i < BOX2_MARK_COUNT; i++) {
        Box2Obj_SetVisible(app, i + BOX2_ACTOR_MARK_SUB, FALSE);
    }
}

// Shows the shiny star and the Pokérus marks of the upper screen's Pokémon
static void PokemonInfoIconPut(Box2AppWork *app, Box2PokemonInfo *info) {
    if (info->rare == 0 || info->egg == 1) {
        Box2Obj_SetVisible(app, BOX2_ACTOR_SHINY, FALSE);
    } else {
        Box2Obj_SetVisible(app, BOX2_ACTOR_SHINY, TRUE);
    }
    if (info->pokerus == BOX2_POKERUS_NONE) {
        Box2Obj_SetVisible(app, BOX2_ACTOR_POKERUS_CURED, FALSE);
        Box2Obj_SetVisible(app, BOX2_ACTOR_POKERUS_ACTIVE, FALSE);
    } else if (info->pokerus == BOX2_POKERUS_ACTIVE) {
        Box2Obj_SetVisible(app, BOX2_ACTOR_POKERUS_CURED, FALSE);
        Box2Obj_SetVisible(app, BOX2_ACTOR_POKERUS_ACTIVE, TRUE);
    } else {
        Box2Obj_SetVisible(app, BOX2_ACTOR_POKERUS_CURED, TRUE);
        Box2Obj_SetVisible(app, BOX2_ACTOR_POKERUS_ACTIVE, FALSE);
    }
}

static BOOL AreaCheck(int x, int y, const Box2Area *area) {
    if (x >= area->left && x <= area->right && y >= area->top && y < area->bottom) {
        return TRUE;
    }
    return FALSE;
}

// The tray position at (x, y), or BOX2_GET_NONE
static u32 TrayPokemonPutAreaCheck(s16 x, s16 y) {
    if (AreaCheck(x, y, &sTrayPokemonArea) == TRUE) {
        if (x < 12) {
            x = 0;
        } else if (x >= 156) {
            x = 5;
        } else {
            x = (x - 12) / 24;
        }
        y = (y - 40) / 24;
        return x + y * 6;
    }
    return BOX2_GET_NONE;
}

// The party position at (x, y), or BOX2_GET_NONE
static u32 PartyPokemonPutAreaCheck(s16 x, s16 y, const Box2Area *areas) {
    u32 i;

    for (i = 0; i < 6; i++) {
        if (AreaCheck(x, y, &areas[i]) == TRUE) {
            return i + BOX2_PARTY_POSITION;
        }
    }
    return BOX2_GET_NONE;
}

// The box of the box list under the touch, or BOX2_GET_NONE for none or the shown box
static u32 BoxMovePutAreaCheck(Box2SystemWork *syswk, s16 x, s16 y) {
    u32 pos = Box2Ui_GetBoxListPositionAt(syswk->app->tpx, syswk->app->tpy);
    u32 tray;

    if (pos != BOX2_GET_NONE) {
        tray = pos - BOX2_BOXLIST_POSITION + syswk->trayScroll;
        if (tray >= syswk->trayMax) {
            tray -= syswk->trayMax;
        }
        if (tray == syswk->tray) {
            pos = BOX2_GET_NONE;
        }
    }
    return pos;
}

int Box2Main_PokemonStatusCall(Box2SystemWork *syswk) {
    PokemonStatusParam *param = GFL_HeapAllocate(HEAPID_BOX2, sizeof(PokemonStatusParam), FALSE, "box2_main.c", 4544);

    if (syswk->pos < BOX2_PARTY_POSITION) {
        param->party = (PokemonParty *)Box2Main_GetBoxPkm(syswk, syswk->getTray, 0);
        param->dataType = PSTATUS_DATA_BOX;
        param->partyCount = BOX2_TRAY_POKEMON_MAX;
        param->partyIndex = syswk->pos;
    } else {
        param->party = syswk->param->party;
        param->dataType = PSTATUS_DATA_PARTY;
        param->partyCount = PokemonParty_GetPkmCount(syswk->param->party);
        param->partyIndex = syswk->pos - BOX2_PARTY_POSITION;
    }
    param->page = PSTATUS_PAGE_INFO;
    param->gameData = syswk->param->gameData;
    param->trainerData = syswk->param->trainerData;
    param->isNationalDex = syswk->param->isNationalDex;
    if (syswk->param->battleBoxLocked == 1) {
        param->mode = PSTATUS_MODE_LOCK_MARKINGS;
    } else {
        param->mode = PSTATUS_MODE_NORMAL;
    }
    QueueGameProc(syswk->procManager, OVERLAY_PSTATUS, &PSTATUS_PROC_FUNCTIONS, param);
    syswk->subProcWork = param;
    return 0;
}

int Box2Main_PokemonStatusExit(Box2SystemWork *syswk) {
    PokemonStatusParam *param = syswk->subProcWork;

    if (syswk->pickState == BOX2_PICK_NONE) {
        if (syswk->pos < BOX2_PARTY_POSITION) {
            syswk->pos = param->partyIndex;
        } else {
            syswk->pos = param->partyIndex + BOX2_PARTY_POSITION;
        }
    }
    GFL_HeapFree(syswk->subProcWork);
    return 0;
}

int Box2Main_BagCall(Box2SystemWork *syswk) {
    BagProcessData *bag = BagParam_Create(syswk->param->gameData, NULL, 2, HEAPID_BOX2);

    QueueGameProc(syswk->procManager, OVERLAY_BAG, &BAG_PROC_FUNCTIONS, bag);
    syswk->subProcWork = bag;
    return 0;
}

int Box2Main_BagExit(Box2SystemWork *syswk) {
    BagProcessData *bag = syswk->subProcWork;

    syswk->subRet = bag->item;
    GFL_HeapFree(bag);
    return 0;
}

int Box2Main_NameInputCall(Box2SystemWork *syswk) {
    TrainerGameInfoSave *gameInfo = getTrainerGameInfoAddress(GameData_GetSaveControl(syswk->param->gameData));
    Box2NameInputWork *data = GFL_HeapAllocate(HEAPID_BOX2, sizeof(Box2NameInputWork), TRUE, "box2_main.c", 4659);

    data->name = GFL_StringBufCreate(20, HEAPID_BOX2);
    loadBoxNameToStringBuffer(syswk->param->boxes, syswk->tray, data->name);
    data->param = setupNameEntry(HEAPID_BOX2, NAME_ENTRY_BOX, 0, 0, 8, data->name, gameInfo);
    data->param->skipChecks = NAME_ENTRY_SKIP_DIGIT_LIMIT;
    QueueGameProc(syswk->procManager, OVERLAY_ID(280), &NAME_ENTRY_PROC_FUNCTIONS, data->param);
    syswk->subProcWork = data;
    return 0;
}

int Box2Main_NameInputExit(Box2SystemWork *syswk) {
    Box2NameInputWork *data = syswk->subProcWork;

    if (data->param->canceled == 0) {
        getBoxNameFromStringBuffer(syswk->param->boxes, syswk->tray, data->param->name);
    }
    syswk->subRet = data->param->canceled;
    NameEntryParam_Free(data->param);
    GFL_StringBufFree(data->name);
    GFL_HeapFree(syswk->subProcWork);
    Box2Main_InitSettings(syswk);
    return 0;
}

int Box2Main_BoxSearchCall(Box2SystemWork *syswk) {
    BoxSearchParam *param = GFL_HeapAllocate(HEAPID_BOX2, sizeof(BoxSearchParam), TRUE, "box2_main.c", 4716);

    param->syswk = syswk;
    param->param = syswk->param;
    QueueGameProc(syswk->procManager, 0, &BOX_SEARCH_PROC_FUNCTIONS, param);
    syswk->subProcWork = param;
    return 0;
}

int Box2Main_BoxSearchExit(Box2SystemWork *syswk) {
    syswk->subRet = 0;
    GFL_HeapFree(syswk->subProcWork);
    return 0;
}

// Moves the icons of the held range to follow the touch at (x, y)
static void PokemonIconRangeTouchMove(Box2SystemWork *syswk, u32 x, u32 y) {
    s16 row, col;

    for (row = 0; row < syswk->app->rangeHeight; row++) {
        for (col = 0; col < syswk->app->rangeWidth; col++) {
            Box2Obj_SetPosition(syswk->app,
                                syswk->app->pokemonIconId[BOX2_BOXLIST_POSITION + row * syswk->app->rangeWidth + col],
                                (s16)x + col * 24, (s16)y - 8 + row * 24, CELL_ACTOR_SURFACE_MAIN);
        }
    }
    Box2Obj_PutRangeCount(syswk->app, x, y);
    Box2Obj_MoveOutlineToIcon(syswk->app, BOX2_BOXLIST_POSITION);
    syswk->app->tpx = x;
    syswk->app->tpy = y;
}

// Moves a Pokémon of the party held by touch, with the party's frame out
BOOL Box2Main_VFunctionPokemonMoveTouchParty(Box2SystemWork *syswk) {
    Box2IrqWork *vf = &syswk->app->vfunk;
    BOOL frameMove = Box2Frame_PartyMoveStep(syswk);
    BOOL frameMove2 = Box2Frame_MenuMoveStep(syswk->app->bgWindowFrame);
    u32 x, y;
    u32 pos;
    u32 res;

    switch (vf->seq) {
    case BOX2_POKEMON_DRAG_CLOSE_MENU:
        if (GFL_HIDIsTouchHeld() == TRUE) {
            Box2Frame_SlideMenuOut(syswk->app->bgWindowFrame);
        }
        vf->seq = BOX2_POKEMON_DRAG_HELD;
        break;
    case BOX2_POKEMON_DRAG_HELD:
        if (GFL_HIDGetTouchHeldPoint(&x, &y) == FALSE) {
            syswk->app->switchButtonHeld = 0;
            vf->cnt = 0;
            pos = BOX2_GET_NONE;
            if (Box2Frame_IsBoxListIn(syswk->app->bgWindowFrame) == TRUE) {
                Box2Obj_ShowBoxNameFrame(syswk, 0, FALSE);
                pos = BoxMovePutAreaCheck(syswk, syswk->app->tpx, syswk->app->tpy);
                if (pos == BOX2_GET_NONE || PokemonIconMoveDataMake(syswk, syswk->pos, pos) == FALSE) {
                    Box2Frame_SlideBoxListOut(syswk->app->bgWindowFrame);
                    GFL_SoundSEPlay(SEQ_SE_SYS_42);
                    vf->seq = BOX2_POKEMON_DRAG_CANCEL_CLOSE_BOX_LIST;
                    break;
                }
            }
            if (Box2Frame_IsPartyAtRight(syswk->app->bgWindowFrame) == TRUE) {
                pos = PartyPokemonPutAreaCheck(syswk->app->tpx, syswk->app->tpy, sPartyPokemonDropAreasRight);
                if (pos == BOX2_GET_NONE) {
                    pos = TrayPokemonPutAreaCheck(syswk->app->tpx, syswk->app->tpy);
                }
            }
            if (Box2Frame_IsPartyAtLeft(syswk->app->bgWindowFrame) == TRUE) {
                pos = PartyPokemonPutAreaCheck(syswk->app->tpx, syswk->app->tpy, sPartyPokemonDropAreasLeft);
            }
            if (syswk->param->mode == BOX2_MODE_BATTLE_BOX && syswk->param->battleBoxLocked == 1) {
                pos = BOX2_GET_NONE;
                syswk->app->moveErr = BOX2_MOVE_ERR_BATTLE_BOX_LOCKED;
            }
            PokemonIconMoveDataMake(syswk, syswk->pos, pos);
            if (Box2Frame_IsMenuIn(syswk->app->bgWindowFrame) == FALSE) {
                Box2Obj_ShowPokemonOutline(syswk, FALSE);
            }
            if (pos != BOX2_GET_NONE) {
                syswk->pos = Box2Main_GetPokemonMoveDest(syswk, BOX2_BOXLIST_POSITION);
            }
            if (Box2Frame_IsPartyAtRight(syswk->app->bgWindowFrame) == FALSE &&
                Box2Frame_IsBoxListIn(syswk->app->bgWindowFrame) == FALSE && frameMove == FALSE) {
                Box2Frame_SlideMenuIn(syswk->app->bgWindowFrame);
            }
            vf->seq = BOX2_POKEMON_DRAG_PLACE_ICONS;
            break;
        }
        if (vf->cnt != 0) {
            vf->cnt--;
        }
        if (frameMove == FALSE && frameMove2 == FALSE) {
            if (Box2Frame_IsPartyAtRight(syswk->app->bgWindowFrame) == FALSE &&
                Box2Frame_IsBoxListIn(syswk->app->bgWindowFrame) == FALSE && Box2Ui_IsPartyLeftHeld() == FALSE) {
                syswk->getTray = BOX2_GET_NONE;
                syswk->iconPositionMode = BOX2_ICON_POSITION_PARTY_RIGHT;
                Box2Frame_SlidePartyRight(syswk->app->bgWindowFrame);
                GFL_SoundSEPlay(SEQ_SE_SYS_42);
                Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY, FALSE);
                Box2Obj_ShowScrollArrows(syswk->app, TRUE);
                Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_MOVE_PARTY, syswk->pos);
                if (syswk->param->mode == BOX2_MODE_BATTLE_BOX) {
                    CursorMove_DisablePosition(syswk->app->cursorMove, BOX2_MOVE_PARTY_INPUT_BOXES);
                }
                Box2Obj_SetButtons(syswk, BOX2_BUTTON_DISABLED, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_DISABLED,
                                   BOX2_BUTTON_DISABLED);
                syswk->app->oldCurPosition = syswk->pos;
                syswk->app->vfuncNextSequence = BOX2_SEQUENCE_ARRANGE_MOVE_END;
            }
            if (vf->cnt == 0) {
                res = Box2Ui_GetTrayArrowHeld();
                if (res == BOX2_TRAY_SCROLL_L) {
                    GFL_SoundSEPlay(SEQ_SE_SELECT1);
                    Box2Main_ScrollTray(syswk, FALSE);
                    vf->seq = BOX2_POKEMON_DRAG_SCROLL_LEFT;
                } else if (res == BOX2_TRAY_SCROLL_R) {
                    GFL_SoundSEPlay(SEQ_SE_SELECT1);
                    Box2Main_ScrollTray(syswk, TRUE);
                    vf->seq = BOX2_POKEMON_DRAG_SCROLL_RIGHT;
                }
            }
            if (syswk->param->mode != BOX2_MODE_BATTLE_BOX) {
                if (Box2Ui_GetSwitchButtonHeld() != CURSORMOVE_NONE) {
                    if (syswk->app->switchButtonHeld == 0) {
                        if (Box2Frame_IsBoxListIn(syswk->app->bgWindowFrame) == TRUE) {
                            Box2Frame_SlideBoxListOut(syswk->app->bgWindowFrame);
                            Box2Main_SetFrameButtonAnim(syswk, BOX2_FRAME_PARTY_BUTTON);
                            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                            GFL_SoundSEPlay(SEQ_SE_SYS_42);
                            syswk->app->switchButtonHeld = 1;
                            vf->seq = BOX2_POKEMON_DRAG_CLOSE_BOX_LIST;
                        }
                        if (Box2Frame_IsPartyAtRight(syswk->app->bgWindowFrame) == TRUE) {
                            Box2Frame_SlidePartyDown(syswk->app->bgWindowFrame);
                            Box2Main_SetFrameButtonAnim(syswk, BOX2_FRAME_BOX_LIST_BUTTON);
                            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                            GFL_SoundSEPlay(SEQ_SE_SYS_42);
                            syswk->app->switchButtonHeld = 1;
                            vf->seq = BOX2_POKEMON_DRAG_CLOSE_PARTY;
                        }
                    }
                } else {
                    syswk->app->switchButtonHeld = 0;
                }
            }
            if (Box2Frame_IsBoxListIn(syswk->app->bgWindowFrame) == TRUE) {
                res = Box2Ui_GetBoxListArrowHeld();
                if (res == BOX2_BOX_LIST_ARROW_UP) {
                    GFL_SoundSEPlay(SEQ_SE_SELECT1);
                    Box2Main_StartBoxListScroll(syswk, -1);
                    vf->seq = BOX2_POKEMON_DRAG_LIST_SCROLL_UP;
                    vf->cnt = 0;
                } else if (res == BOX2_BOX_LIST_ARROW_DOWN) {
                    GFL_SoundSEPlay(SEQ_SE_SELECT1);
                    Box2Main_StartBoxListScroll(syswk, 1);
                    vf->seq = BOX2_POKEMON_DRAG_LIST_SCROLL_DOWN;
                    vf->cnt = 0;
                }
            }
            if (Box2Frame_IsBoxListIn(syswk->app->bgWindowFrame) == TRUE) {
                pos = Box2Ui_GetBoxListPositionAt(x, y);
                if (pos != BOX2_GET_NONE) {
                    Box2Obj_ShowBoxNameFrame(syswk, pos - BOX2_BOXLIST_POSITION, TRUE);
                } else {
                    Box2Obj_ShowBoxNameFrame(syswk, 0, FALSE);
                }
            }
        }
        PokemonIconRangeTouchMove(syswk, x, y);
        break;
    case BOX2_POKEMON_DRAG_PLACE_ICONS:
        if (Box2Main_VFunctionGetPokemonMove(syswk) == FALSE) {
            GFL_SoundSEPlay(SEQ_SE_SYS_40);
            vf->seq = BOX2_POKEMON_DRAG_WAIT_FRAMES;
        }
        break;
    case BOX2_POKEMON_DRAG_WAIT_FRAMES:
        if (frameMove == FALSE && frameMove2 == FALSE) {
            vf->seq = BOX2_POKEMON_DRAG_FINISH;
        }
        break;
    case BOX2_POKEMON_DRAG_SCROLL_LEFT:
        if (Box2Main_VFunctionTrayScrollLeft(syswk) == FALSE) {
            vf->cnt = 16;
            vf->seq = BOX2_POKEMON_DRAG_HELD;
        }
        if (GFL_HIDGetTouchHeldPoint(&x, &y) == TRUE) {
            PokemonIconRangeTouchMove(syswk, x, y);
        }
        break;
    case BOX2_POKEMON_DRAG_SCROLL_RIGHT:
        if (Box2Main_VFunctionTrayScrollRight(syswk) == FALSE) {
            vf->cnt = 16;
            vf->seq = BOX2_POKEMON_DRAG_HELD;
        }
        if (GFL_HIDGetTouchHeldPoint(&x, &y) == TRUE) {
            PokemonIconRangeTouchMove(syswk, x, y);
        }
        break;
    case BOX2_POKEMON_DRAG_LIST_SCROLL_UP:
        if (Box2Main_VFunctionBoxListScrollPrevious(syswk) == FALSE) {
            vf->seq = BOX2_POKEMON_DRAG_HELD;
        }
        if (GFL_HIDGetTouchHeldPoint(&x, &y) == TRUE) {
            PokemonIconRangeTouchMove(syswk, x, y);
        }
        break;
    case BOX2_POKEMON_DRAG_LIST_SCROLL_DOWN:
        if (Box2Main_VFunctionBoxListScrollNext(syswk) == FALSE) {
            vf->seq = BOX2_POKEMON_DRAG_HELD;
        }
        if (GFL_HIDGetTouchHeldPoint(&x, &y) == TRUE) {
            PokemonIconRangeTouchMove(syswk, x, y);
        }
        break;
    case BOX2_POKEMON_DRAG_OPEN_BOX_LIST:
        if (Box2Main_VFunctionBoxListSlideOut(syswk) == FALSE) {
            vf->seq = BOX2_POKEMON_DRAG_HELD;
        }
        if (GFL_HIDGetTouchHeldPoint(&x, &y) == TRUE) {
            PokemonIconRangeTouchMove(syswk, x, y);
        }
        break;
    case BOX2_POKEMON_DRAG_CLOSE_BOX_LIST:
        Box2Main_ButtonAnimMain(syswk);
        if (Box2Main_VFunctionBoxListSlideIn(syswk) == FALSE) {
            Box2Frame_PutPartyRightBelow(syswk->app->bgWindowFrame);
            Box2Frame_SlidePartyUp(syswk->app->bgWindowFrame);
            Box2Obj_PutPartyIconsLeftBelow(syswk, TRUE);
            Box2Frame_HidePartyButton(syswk->app);
            Box2Frame_ShowBoxListButton(syswk->app);
            GFL_SoundSEPlay(SEQ_SE_SYS_42);
            vf->seq = BOX2_POKEMON_DRAG_OPEN_PARTY;
        }
        if (GFL_HIDGetTouchHeldPoint(&x, &y) == TRUE) {
            PokemonIconRangeTouchMove(syswk, x, y);
        }
        break;
    case BOX2_POKEMON_DRAG_OPEN_PARTY:
        if (frameMove == FALSE) {
            vf->seq = BOX2_POKEMON_DRAG_HELD;
        }
        if (GFL_HIDGetTouchHeldPoint(&x, &y) == TRUE) {
            PokemonIconRangeTouchMove(syswk, x, y);
        }
        break;
    case BOX2_POKEMON_DRAG_CLOSE_PARTY:
        Box2Main_ButtonAnimMain(syswk);
        if (frameMove == FALSE) {
            Box2Main_OpenBoxList(syswk);
            Box2Frame_HideBoxListButton(syswk->app);
            Box2Frame_ShowPartyButton(syswk->app);
            GFL_SoundSEPlay(SEQ_SE_SYS_42);
            vf->seq = BOX2_POKEMON_DRAG_OPEN_BOX_LIST;
        }
        if (GFL_HIDGetTouchHeldPoint(&x, &y) == TRUE) {
            PokemonIconRangeTouchMove(syswk, x, y);
        }
        break;
    case BOX2_POKEMON_DRAG_FINISH:
        PokemonIconBufPositionChangeAll(syswk, vf->work);
        if (Box2Frame_IsPartyAtLeft(syswk->app->bgWindowFrame) == TRUE) {
            Box2Obj_MoveOutlineToIcon(syswk->app, syswk->pos);
            Box2Obj_ShowPokemonOutline(syswk, TRUE);
        } else {
            Box2Obj_ShowPokemonOutline(syswk, FALSE);
            CursorMove_SetPosition(syswk->app->cursorMove, syswk->pos);
            Box2Ui_PlaceCursorActor(syswk, syswk->pos);
            Box2Obj_ShowCursor(syswk, TRUE);
        }
        vf->seq = BOX2_POKEMON_DRAG_CLOSE_MENU;
        return FALSE;
    case BOX2_POKEMON_DRAG_CANCEL_CLOSE_BOX_LIST:
        if (Box2Main_VFunctionBoxListSlideIn(syswk) == FALSE) {
            Box2Frame_PutPartyRightBelow(syswk->app->bgWindowFrame);
            Box2Frame_SlidePartyUp(syswk->app->bgWindowFrame);
            GFL_SoundSEPlay(SEQ_SE_SYS_42);
            vf->seq = BOX2_POKEMON_DRAG_CANCEL_OPEN_PARTY;
        }
        break;
    case BOX2_POKEMON_DRAG_CANCEL_OPEN_PARTY:
        if (frameMove == FALSE) {
            syswk->iconPositionMode = BOX2_ICON_POSITION_PARTY_RIGHT;
            PokemonIconMoveDataMake(syswk, syswk->pos, TrayPokemonPutAreaCheck(syswk->app->tpx, syswk->app->tpy));
            Box2Obj_ShowPokemonOutline(syswk, FALSE);
            vf->seq = BOX2_POKEMON_DRAG_PLACE_ICONS;
        }
        break;
    }
    return TRUE;
}

// Moves a Pokémon held by touch
BOOL Box2Main_VFunctionPokemonMoveTouch(Box2SystemWork *syswk) {
    Box2IrqWork *vf = &syswk->app->vfunk;
    BOOL frameMove = FALSE;
    BOOL frameMove2;
    u32 x, y;
    u32 pos;
    u32 res;
    BOOL dir;

    if (vf->seq != BOX2_POKEMON_DRAG_OPEN_BOX_LIST && vf->seq != BOX2_POKEMON_DRAG_CLOSE_BOX_LIST &&
        vf->seq != BOX2_POKEMON_DRAG_CANCEL_CLOSE_BOX_LIST &&
        BGWindowFrame_IsMoving(syswk->app->bgWindowFrame, BOX2_FRAME_BOX_LIST) == TRUE) {
        frameMove = Box2Main_VFunctionBoxListSlideOut(syswk);
    }
    frameMove2 = Box2Frame_MenuMoveStep(syswk->app->bgWindowFrame);

    switch (vf->seq) {
    case BOX2_POKEMON_DRAG_CLOSE_MENU:
        if (GFL_HIDIsTouchHeld() == TRUE) {
            Box2Frame_SlideMenuOut(syswk->app->bgWindowFrame);
        }
        vf->seq = BOX2_POKEMON_DRAG_HELD;
        break;
    case BOX2_POKEMON_DRAG_HELD:
        if (GFL_HIDGetTouchHeldPoint(&x, &y) == FALSE) {
            syswk->app->switchButtonHeld = 0;
            pos = BOX2_GET_NONE;
            if (syswk->moveMode == BOX2_MOVE_MODE_RANGE) {
                if (Box2Frame_IsBoxListIn(syswk->app->bgWindowFrame) == TRUE) {
                    pos = BoxMovePutAreaCheck(syswk, syswk->app->tpx, syswk->app->tpy);
                    if (syswk->pos >= BOX2_PARTY_POSITION &&
                        (pos == BOX2_GET_NONE || PokemonIconMoveDataMake(syswk, syswk->pos, pos) == FALSE)) {
                        Box2Frame_SlideBoxListOut(syswk->app->bgWindowFrame);
                        Box2Obj_ShowBoxNameFrame(syswk, 0, FALSE);
                        Box2Obj_ShowRangeIcons(syswk, FALSE);
                        Box2Obj_SetRangeAnim(syswk, 0);
                        GFL_SoundSEPlay(SEQ_SE_SYS_42);
                        vf->seq = BOX2_POKEMON_DRAG_CANCEL_CLOSE_BOX_LIST;
                        break;
                    }
                }
                if (Box2Frame_IsPartyAtRight(syswk->app->bgWindowFrame) == TRUE) {
                    pos = PartyPokemonPutAreaCheck(syswk->app->tpx, syswk->app->tpy, sPartyPokemonDropAreasRight);
                }
                if (pos == BOX2_GET_NONE) {
                    pos = TrayPokemonPutAreaCheck(syswk->app->tpx, syswk->app->tpy);
                }
                if (PokemonIconMoveDataMake(syswk, syswk->pos, pos) == FALSE) {
                    pos = BOX2_GET_NONE;
                }
                if (Box2Frame_IsMenuIn(syswk->app->bgWindowFrame) == FALSE) {
                    Box2Obj_ShowPokemonOutline(syswk, FALSE);
                }
                if (pos == BOX2_GET_NONE) {
                    Box2Obj_ShowRangeIcons(syswk, FALSE);
                }
                Box2Obj_SetRangeAnim(syswk, 0);
            } else {
                if (Box2Frame_IsBoxListIn(syswk->app->bgWindowFrame) == TRUE) {
                    pos = BoxMovePutAreaCheck(syswk, syswk->app->tpx, syswk->app->tpy);
                    if (syswk->pos >= BOX2_PARTY_POSITION &&
                        (pos == BOX2_GET_NONE || PokemonIconMoveDataMake(syswk, syswk->pos, pos) == FALSE)) {
                        Box2Frame_SlideBoxListOut(syswk->app->bgWindowFrame);
                        Box2Obj_ShowBoxNameFrame(syswk, 0, FALSE);
                        GFL_SoundSEPlay(SEQ_SE_SYS_42);
                        vf->seq = BOX2_POKEMON_DRAG_CANCEL_CLOSE_BOX_LIST;
                        break;
                    }
                }
                if (Box2Frame_IsPartyAtRight(syswk->app->bgWindowFrame) == TRUE) {
                    pos = PartyPokemonPutAreaCheck(syswk->app->tpx, syswk->app->tpy, sPartyPokemonDropAreasRight);
                }
                if (pos == BOX2_GET_NONE) {
                    pos = TrayPokemonPutAreaCheck(syswk->app->tpx, syswk->app->tpy);
                }
                if (PokemonIconMoveDataMake(syswk, syswk->pos, pos) == FALSE) {
                    pos = BOX2_GET_NONE;
                }
                if (Box2Frame_IsMenuIn(syswk->app->bgWindowFrame) == FALSE) {
                    Box2Obj_ShowPokemonOutline(syswk, FALSE);
                }
            }
            if (pos != BOX2_GET_NONE) {
                if (pos >= BOX2_BOXLIST_POSITION) {
                    syswk->pos = pos - 2;
                } else {
                    syswk->pos = Box2Main_GetPokemonMoveDest(syswk, BOX2_BOXLIST_POSITION);
                }
            } else {
                Box2Obj_ShowBoxNameFrame(syswk, 0, FALSE);
            }
            if (Box2Frame_IsBoxListIn(syswk->app->bgWindowFrame) == FALSE &&
                Box2Frame_IsPartyAtRight(syswk->app->bgWindowFrame) == FALSE && frameMove == FALSE) {
                Box2Frame_SlideMenuIn(syswk->app->bgWindowFrame);
            }
            // A Pokémon dropped nowhere goes back to its own box
            if (pos == BOX2_GET_NONE && syswk->pos < BOX2_PARTY_POSITION && syswk->tray != syswk->getTray) {
                dir = Box2Main_IsTrayScrollRight(syswk, syswk->tray, syswk->getTray);
                syswk->tray = syswk->getTray;
                Box2Obj_LoadTrayPokemonIcons(syswk, syswk->tray);
                Box2Main_WallPaperSet(syswk, Box2Main_GetWallPaperNumber(syswk, syswk->tray), dir);
                if (dir == FALSE) {
                    vf->seq = BOX2_POKEMON_DRAG_RETURN_SCROLL_LEFT;
                } else {
                    vf->seq = BOX2_POKEMON_DRAG_RETURN_SCROLL_RIGHT;
                }
            } else {
                vf->seq = BOX2_POKEMON_DRAG_PLACE_ICONS;
            }
            vf->cnt = 0;
            break;
        }
        if (vf->cnt != 0) {
            vf->cnt--;
        }
        if (frameMove == FALSE && frameMove2 == FALSE && Box2Frame_IsBoxListIn(syswk->app->bgWindowFrame) == FALSE &&
            Box2Frame_IsPartyAtRight(syswk->app->bgWindowFrame) == FALSE &&
            syswk->pos != Box2Ui_GetTrayPokemonAt(x, y)) {
            syswk->trayScroll = syswk->tray;
            Box2Main_OpenBoxList(syswk);
            GFL_SoundSEPlay(SEQ_SE_SYS_42);
            Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_MOVE_BOXLIST, syswk->pos);
            Box2Obj_SetButtons(syswk, BOX2_BUTTON_DISABLED, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_DISABLED,
                               BOX2_BUTTON_DISABLED);
            syswk->app->oldCurPosition = syswk->pos;
            syswk->app->vfuncNextSequence = BOX2_SEQUENCE_ARRANGE_MOVE_END;
        }
        if (vf->cnt == 0) {
            res = Box2Ui_GetTrayArrowHeld();
            if (res == BOX2_TRAY_SCROLL_L) {
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
                Box2Main_ScrollTray(syswk, FALSE);
                vf->seq = BOX2_POKEMON_DRAG_SCROLL_LEFT;
            } else if (res == BOX2_TRAY_SCROLL_R) {
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
                Box2Main_ScrollTray(syswk, TRUE);
                vf->seq = BOX2_POKEMON_DRAG_SCROLL_RIGHT;
            }
        }
        if (frameMove == FALSE && frameMove2 == FALSE) {
            if (Box2Ui_GetSwitchButtonHeld() != CURSORMOVE_NONE && syswk->param->mode != BOX2_MODE_BATTLE_BOX) {
                if (syswk->app->switchButtonHeld == 0) {
                    if (Box2Frame_IsBoxListIn(syswk->app->bgWindowFrame) == TRUE) {
                        Box2Frame_SlideBoxListOut(syswk->app->bgWindowFrame);
                        Box2Main_SetFrameButtonAnim(syswk, BOX2_FRAME_PARTY_BUTTON);
                        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                        GFL_SoundSEPlay(SEQ_SE_SYS_42);
                        syswk->app->switchButtonHeld = 1;
                        vf->seq = BOX2_POKEMON_DRAG_CLOSE_BOX_LIST;
                    }
                    if (Box2Frame_IsPartyAtRight(syswk->app->bgWindowFrame) == TRUE) {
                        Box2Frame_SlidePartyDown(syswk->app->bgWindowFrame);
                        Box2Main_SetFrameButtonAnim(syswk, BOX2_FRAME_BOX_LIST_BUTTON);
                        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                        GFL_SoundSEPlay(SEQ_SE_SYS_42);
                        syswk->app->switchButtonHeld = 1;
                        vf->seq = BOX2_POKEMON_DRAG_CLOSE_PARTY;
                    }
                }
            } else {
                syswk->app->switchButtonHeld = 0;
            }
        }
        if (Box2Frame_IsBoxListIn(syswk->app->bgWindowFrame) == TRUE) {
            res = Box2Ui_GetBoxListArrowHeld();
            if (res == BOX2_BOX_LIST_ARROW_UP) {
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
                Box2Main_StartBoxListScroll(syswk, -1);
                vf->seq = BOX2_POKEMON_DRAG_LIST_SCROLL_UP;
                vf->cnt = 0;
            } else if (res == BOX2_BOX_LIST_ARROW_DOWN) {
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
                Box2Main_StartBoxListScroll(syswk, 1);
                vf->seq = BOX2_POKEMON_DRAG_LIST_SCROLL_DOWN;
                vf->cnt = 0;
            }
        }
        if (Box2Frame_IsBoxListIn(syswk->app->bgWindowFrame) == TRUE) {
            pos = Box2Ui_GetBoxListPositionAt(x, y);
            if (pos != BOX2_GET_NONE) {
                Box2Obj_ShowBoxNameFrame(syswk, pos - BOX2_BOXLIST_POSITION, TRUE);
            } else {
                Box2Obj_ShowBoxNameFrame(syswk, 0, FALSE);
            }
        }
        PokemonIconRangeTouchMove(syswk, x, y);
        Box2Main_UpdateRangeIconsTouch(syswk);
        break;
    case BOX2_POKEMON_DRAG_RETURN_SCROLL_LEFT:
        if (Box2Main_VFunctionTrayScrollLeft(syswk) == FALSE) {
            vf->seq = BOX2_POKEMON_DRAG_PLACE_ICONS;
        }
        break;
    case BOX2_POKEMON_DRAG_RETURN_SCROLL_RIGHT:
        if (Box2Main_VFunctionTrayScrollRight(syswk) == FALSE) {
            vf->seq = BOX2_POKEMON_DRAG_PLACE_ICONS;
        }
        break;
    case BOX2_POKEMON_DRAG_PLACE_ICONS:
        if (Box2Main_VFunctionGetPokemonMove(syswk) == FALSE) {
            GFL_SoundSEPlay(SEQ_SE_SYS_40);
            vf->seq = BOX2_POKEMON_DRAG_WAIT_FRAMES;
        }
        break;
    case BOX2_POKEMON_DRAG_WAIT_FRAMES:
        if (frameMove == FALSE && frameMove2 == FALSE) {
            vf->seq = BOX2_POKEMON_DRAG_FINISH;
        }
        break;
    case BOX2_POKEMON_DRAG_SCROLL_LEFT:
        if (Box2Main_VFunctionTrayScrollLeft(syswk) == FALSE) {
            vf->cnt = 16;
            vf->seq = BOX2_POKEMON_DRAG_HELD;
        }
        if (GFL_HIDGetTouchHeldPoint(&x, &y) == TRUE) {
            PokemonIconRangeTouchMove(syswk, x, y);
        }
        break;
    case BOX2_POKEMON_DRAG_SCROLL_RIGHT:
        if (Box2Main_VFunctionTrayScrollRight(syswk) == FALSE) {
            vf->cnt = 16;
            vf->seq = BOX2_POKEMON_DRAG_HELD;
        }
        if (GFL_HIDGetTouchHeldPoint(&x, &y) == TRUE) {
            PokemonIconRangeTouchMove(syswk, x, y);
        }
        break;
    case BOX2_POKEMON_DRAG_LIST_SCROLL_UP:
        if (Box2Main_VFunctionBoxListScrollPrevious(syswk) == FALSE) {
            vf->seq = BOX2_POKEMON_DRAG_HELD;
        }
        if (GFL_HIDGetTouchHeldPoint(&x, &y) == TRUE) {
            PokemonIconRangeTouchMove(syswk, x, y);
        }
        break;
    case BOX2_POKEMON_DRAG_LIST_SCROLL_DOWN:
        if (Box2Main_VFunctionBoxListScrollNext(syswk) == FALSE) {
            vf->seq = BOX2_POKEMON_DRAG_HELD;
        }
        if (GFL_HIDGetTouchHeldPoint(&x, &y) == TRUE) {
            PokemonIconRangeTouchMove(syswk, x, y);
        }
        break;
    case BOX2_POKEMON_DRAG_OPEN_BOX_LIST:
        if (Box2Main_VFunctionBoxListSlideOut(syswk) == FALSE) {
            vf->seq = BOX2_POKEMON_DRAG_HELD;
        }
        if (GFL_HIDGetTouchHeldPoint(&x, &y) == TRUE) {
            PokemonIconRangeTouchMove(syswk, x, y);
        }
        break;
    case BOX2_POKEMON_DRAG_CLOSE_BOX_LIST:
        Box2Main_ButtonAnimMain(syswk);
        if (Box2Main_VFunctionBoxListSlideIn(syswk) == FALSE) {
            Box2Frame_PutPartyRightBelow(syswk->app->bgWindowFrame);
            Box2Frame_SlidePartyUp(syswk->app->bgWindowFrame);
            Box2Obj_PutPartyIconsLeftBelow(syswk, TRUE);
            Box2Frame_HidePartyButton(syswk->app);
            Box2Frame_ShowBoxListButton(syswk->app);
            GFL_SoundSEPlay(SEQ_SE_SYS_42);
            vf->seq = BOX2_POKEMON_DRAG_OPEN_PARTY;
        }
        if (GFL_HIDGetTouchHeldPoint(&x, &y) == TRUE) {
            PokemonIconRangeTouchMove(syswk, x, y);
        }
        break;
    case BOX2_POKEMON_DRAG_OPEN_PARTY:
        if (Box2Frame_PartyMoveStep(syswk) == FALSE) {
            syswk->iconPositionMode = BOX2_ICON_POSITION_PARTY_RIGHT;
            vf->seq = BOX2_POKEMON_DRAG_HELD;
        }
        if (GFL_HIDGetTouchHeldPoint(&x, &y) == TRUE) {
            PokemonIconRangeTouchMove(syswk, x, y);
        }
        break;
    case BOX2_POKEMON_DRAG_CLOSE_PARTY:
        Box2Main_ButtonAnimMain(syswk);
        if (Box2Frame_PartyMoveStep(syswk) == FALSE) {
            Box2Main_OpenBoxList(syswk);
            Box2Frame_HideBoxListButton(syswk->app);
            Box2Frame_ShowPartyButton(syswk->app);
            GFL_SoundSEPlay(SEQ_SE_SYS_42);
            vf->seq = BOX2_POKEMON_DRAG_OPEN_BOX_LIST;
        }
        if (GFL_HIDGetTouchHeldPoint(&x, &y) == TRUE) {
            PokemonIconRangeTouchMove(syswk, x, y);
        }
        break;
    case BOX2_POKEMON_DRAG_CANCEL_CLOSE_BOX_LIST:
        if (Box2Main_VFunctionBoxListSlideIn(syswk) == FALSE) {
            Box2Frame_PutPartyRightBelow(syswk->app->bgWindowFrame);
            Box2Frame_SlidePartyUp(syswk->app->bgWindowFrame);
            GFL_SoundSEPlay(SEQ_SE_SYS_42);
            vf->seq = BOX2_POKEMON_DRAG_CANCEL_OPEN_PARTY;
        }
        break;
    case BOX2_POKEMON_DRAG_CANCEL_OPEN_PARTY:
        if (Box2Frame_PartyMoveStep(syswk) == FALSE) {
            PokemonIconMoveDataMake(syswk, syswk->pos, TrayPokemonPutAreaCheck(syswk->app->tpx, syswk->app->tpy));
            Box2Obj_ShowPokemonOutline(syswk, FALSE);
            vf->seq = BOX2_POKEMON_DRAG_PLACE_ICONS;
        }
        break;
    case BOX2_POKEMON_DRAG_FINISH:
        PokemonIconBufPositionChangeAll(syswk, vf->work);
        if (Box2Frame_IsBoxListIn(syswk->app->bgWindowFrame) == FALSE &&
            Box2Frame_IsPartyAtRight(syswk->app->bgWindowFrame) == FALSE) {
            Box2Obj_MoveOutlineToIcon(syswk->app, syswk->pos);
            Box2Obj_ShowPokemonOutline(syswk, TRUE);
        } else {
            Box2Obj_ShowPokemonOutline(syswk, FALSE);
            CursorMove_SetPosition(syswk->app->cursorMove, syswk->pos);
            Box2Ui_PlaceCursorActor(syswk, syswk->pos);
            Box2Obj_ShowCursor(syswk, TRUE);
        }
        vf->seq = BOX2_POKEMON_DRAG_CLOSE_MENU;
        return FALSE;
    }
    return TRUE;
}

// Moves the party up behind a released Pokémon
BOOL Box2Main_VFunctionPartyPokemonFreeSort(Box2SystemWork *syswk) {
    Box2IrqWork *vf = &syswk->app->vfunk;

    switch (vf->seq) {
    case BOX2_POKEMON_ANIMATION_PREPARE:
        PokemonIconFreeDataMake(syswk, syswk->pos);
        vf->seq++;
    case BOX2_POKEMON_ANIMATION_ANIMATE:
        if (Box2Main_VFunctionGetPokemonMove(syswk) == FALSE) {
            PokemonIconBufPositionChangeAll(syswk, vf->work);
            vf->seq = BOX2_POKEMON_ANIMATION_PREPARE;
            return FALSE;
        }
    }
    return TRUE;
}

// Moves the held Pokémon to the end of the party
BOOL Box2Main_VFunctionPartyInPokemonMove(Box2SystemWork *syswk) {
    Box2IrqWork *vf = &syswk->app->vfunk;
    u32 putPosition;

    switch (vf->seq) {
    case BOX2_POKEMON_ANIMATION_PREPARE:
        // The Pokémon goes to the end of the party
        putPosition = PokemonParty_GetPkmCount(syswk->param->party) + BOX2_PARTY_POSITION;
        PokemonIconMoveDataMake(syswk, syswk->pos, putPosition);
        Box2Obj_ShowPokemonOutline(syswk, FALSE);
        vf->seq++;
        break;
    case BOX2_POKEMON_ANIMATION_ANIMATE:
        if (Box2Main_VFunctionGetPokemonMove(syswk) == FALSE) {
            PokemonIconBufPositionChangeAll(syswk, vf->work);
            GFL_SoundSEPlay(SEQ_SE_SYS_40);
            vf->seq = BOX2_POKEMON_ANIMATION_PREPARE;
            return FALSE;
        }
        break;
    }
    return TRUE;
}

BOOL Box2Main_VFunctionTrayScrollLeft(Box2SystemWork *syswk) {
    if (syswk->app->vfunk.cnt == 23) {
        Box2Obj_ShowCursor(syswk, TRUE);
        if (Box2Frame_IsBoxListIn(syswk->app->bgWindowFrame) == TRUE) {
            Box2Obj_PlaceTrayHighlight(syswk);
        }
        syswk->app->vfunk.cnt = 0;
        return FALSE;
    }
    GFL_BGSystemMoveBGRequest(3, BG_MOVE_LEFT, 8);
    Box2Obj_ScrollTrayIcons(syswk, 8);
    Box2Obj_ScrollFontOams(syswk->app, 8);
    Box2Frame_MenuMoveStep(syswk->app->bgWindowFrame);
    syswk->app->vfunk.cnt++;
    return TRUE;
}

BOOL Box2Main_VFunctionTrayScrollRight(Box2SystemWork *syswk) {
    if (syswk->app->vfunk.cnt == 23) {
        Box2Obj_ShowCursor(syswk, TRUE);
        if (Box2Frame_IsBoxListIn(syswk->app->bgWindowFrame) == TRUE) {
            Box2Obj_PlaceTrayHighlight(syswk);
        }
        syswk->app->vfunk.cnt = 0;
        return FALSE;
    }
    GFL_BGSystemMoveBGRequest(3, BG_MOVE_RIGHT, 8);
    Box2Obj_ScrollTrayIcons(syswk, -8);
    Box2Obj_ScrollFontOams(syswk->app, -8);
    Box2Frame_MenuMoveStep(syswk->app->bgWindowFrame);
    syswk->app->vfunk.cnt++;
    return TRUE;
}

BOOL Box2Main_VFunctionFrameMove(Box2SystemWork *syswk) {
    if (Box2Frame_MenuMoveStep(syswk->app->bgWindowFrame) != FALSE) {
        return TRUE;
    }
    return FALSE;
}

BOOL Box2Main_VFunctionMarkingFrameMove(Box2SystemWork *syswk) {
    return Box2Frame_MarkingMoveStep(syswk);
}

BOOL Box2Main_VFunctionPartyFrameMove(Box2SystemWork *syswk) {
    if (Box2Frame_PartyMoveStep(syswk) != FALSE) {
        return TRUE;
    }
    return FALSE;
}

BOOL Box2Main_VFunctionBoxListSlideOut(Box2SystemWork *syswk) {
    BOOL moving = BGWindowFrame_MoveStep(syswk->app->bgWindowFrame, BOX2_FRAME_BOX_LIST);

    Box2Obj_ScrollBoxListX(syswk, 8);
    return moving;
}

BOOL Box2Main_VFunctionBoxListSlideIn(Box2SystemWork *syswk) {
    BOOL moving = BGWindowFrame_MoveStep(syswk->app->bgWindowFrame, BOX2_FRAME_BOX_LIST);

    Box2Obj_ScrollBoxListX(syswk, -8);
    return moving;
}

// Moves a party Pokémon held by touch out to the box
BOOL Box2Main_VFunctionPartyOutTouch(Box2SystemWork *syswk) {
    Box2IrqWork *vf = &syswk->app->vfunk;
    BOOL frameMove2 = Box2Frame_MenuMoveStep(syswk->app->bgWindowFrame);
    BOOL frameMove = Box2Frame_PartyMoveStep(syswk);
    u32 x, y;
    u32 pos;
    u32 res;

    switch (vf->seq) {
    case BOX2_PARTY_OUT_DRAG_CLOSE_MENU:
        if (GFL_HIDIsTouchHeld() == TRUE) {
            Box2Frame_SlideMenuOut(syswk->app->bgWindowFrame);
        }
        vf->seq = BOX2_PARTY_OUT_DRAG_HELD;
        break;
    case BOX2_PARTY_OUT_DRAG_HELD:
        if (Box2Frame_IsPartyAtLeft(syswk->app->bgWindowFrame) == FALSE) {
            Box2Obj_ShowScrollArrows(syswk->app, TRUE);
        }
        if (GFL_HIDGetTouchHeldPoint(&x, &y) == FALSE) {
            pos = BOX2_GET_NONE;
            if (Box2Frame_IsPartyAtLeft(syswk->app->bgWindowFrame) == FALSE && frameMove == FALSE) {
                pos = TrayPokemonPutAreaCheck(syswk->app->tpx, syswk->app->tpy);
            }
            PokemonIconPartyOutDataMake(syswk, syswk->pos, pos);
            if (Box2Frame_IsMenuIn(syswk->app->bgWindowFrame) == FALSE) {
                Box2Obj_ShowPokemonOutline(syswk, FALSE);
            }
            syswk->pos = Box2Main_GetPokemonMoveDest(syswk, BOX2_BOXLIST_POSITION);
            if (syswk->pos < BOX2_PARTY_POSITION) {
                vf->seq = BOX2_PARTY_OUT_DRAG_MOVE_TO_TRAY;
            } else {
                if (Box2Frame_IsPartyAtLeft(syswk->app->bgWindowFrame) == FALSE) {
                    GFL_SoundSEPlay(SEQ_SE_SYS_42);
                }
                Box2Frame_SlidePartyUp(syswk->app->bgWindowFrame);
                Box2Frame_SlideMenuIn(syswk->app->bgWindowFrame);
                vf->seq = BOX2_PARTY_OUT_DRAG_RETURN_ICONS;
            }
            vf->cnt = 0;
            break;
        }
        if (vf->cnt != 0) {
            vf->cnt--;
        }
        if (frameMove2 == FALSE && frameMove == FALSE) {
            if (Box2Frame_IsPartyAtLeft(syswk->app->bgWindowFrame) == TRUE) {
                if (Box2Ui_IsPartyLeftHeld() == FALSE) {
                    syswk->getTray = BOX2_GET_NONE;
                    syswk->iconPositionMode = BOX2_ICON_POSITION_TRAY;
                    Box2Frame_SlidePartyDown(syswk->app->bgWindowFrame);
                    GFL_SoundSEPlay(SEQ_SE_SYS_42);
                }
            } else if (vf->cnt == 0) {
                res = Box2Ui_GetTrayArrowHeld();
                if (res == BOX2_TRAY_SCROLL_L) {
                    GFL_SoundSEPlay(SEQ_SE_SELECT1);
                    Box2Main_ScrollTray(syswk, FALSE);
                    vf->seq = BOX2_PARTY_OUT_DRAG_SCROLL_LEFT;
                } else if (res == BOX2_TRAY_SCROLL_R) {
                    GFL_SoundSEPlay(SEQ_SE_SELECT1);
                    Box2Main_ScrollTray(syswk, TRUE);
                    vf->seq = BOX2_PARTY_OUT_DRAG_SCROLL_RIGHT;
                }
            }
        }
        PokemonIconRangeTouchMove(syswk, x, y);
        break;
    case BOX2_PARTY_OUT_DRAG_SCROLL_LEFT:
        if (Box2Main_VFunctionTrayScrollLeft(syswk) == FALSE) {
            vf->cnt = 16;
            vf->seq = BOX2_PARTY_OUT_DRAG_HELD;
        }
        if (GFL_HIDGetTouchHeldPoint(&x, &y) == TRUE) {
            PokemonIconRangeTouchMove(syswk, x, y);
        }
        break;
    case BOX2_PARTY_OUT_DRAG_SCROLL_RIGHT:
        if (Box2Main_VFunctionTrayScrollRight(syswk) == FALSE) {
            vf->cnt = 16;
            vf->seq = BOX2_PARTY_OUT_DRAG_HELD;
        }
        if (GFL_HIDGetTouchHeldPoint(&x, &y) == TRUE) {
            PokemonIconRangeTouchMove(syswk, x, y);
        }
        break;
    case BOX2_PARTY_OUT_DRAG_RETURN_ICONS:
        if (Box2Main_VFunctionGetPokemonMove(syswk) == FALSE) {
            GFL_SoundSEPlay(SEQ_SE_SYS_40);
            vf->seq = BOX2_PARTY_OUT_DRAG_WAIT_MENU_RETURN;
        }
        break;
    case BOX2_PARTY_OUT_DRAG_WAIT_MENU_RETURN:
        if (frameMove == FALSE && frameMove2 == FALSE) {
            PokemonIconBufPositionChangeAll(syswk, vf->work);
            Box2Obj_MoveOutlineToIcon(syswk->app, syswk->pos);
            Box2Obj_ShowPokemonOutline(syswk, TRUE);
            vf->seq = BOX2_PARTY_OUT_DRAG_FINISH;
        }
        break;
    case BOX2_PARTY_OUT_DRAG_MOVE_TO_TRAY:
        if (Box2Main_VFunctionPokemonMoveParty(syswk) == FALSE) {
            PokemonIconBufPositionChangeAll(syswk, vf->work);
            Box2Main_PokemonInfoOff(syswk);
            GFL_SoundSEPlay(SEQ_SE_SYS_40);
            GFL_SoundSEPlay(SEQ_SE_SYS_42);
            Box2Frame_SlidePartyUp(syswk->app->bgWindowFrame);
            syswk->pos = BOX2_GET_NONE;
            vf->seq = BOX2_PARTY_OUT_DRAG_WAIT_PARTY;
        }
        break;
    case BOX2_PARTY_OUT_DRAG_WAIT_PARTY:
        if (frameMove == FALSE) {
            vf->seq = BOX2_PARTY_OUT_DRAG_FINISH;
        }
        break;
    case BOX2_PARTY_OUT_DRAG_FINISH:
        Box2Obj_ShowScrollArrows(syswk->app, FALSE);
        Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY, TRUE);
        Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_PARTY_AND_HELD, FALSE);
        vf->seq = BOX2_PARTY_OUT_DRAG_CLOSE_MENU;
        return FALSE;
    }
    return TRUE;
}

// Moves a box Pokémon held by touch into the party
BOOL Box2Main_VFunctionPartyInTouch(Box2SystemWork *syswk) {
    Box2IrqWork *vf = &syswk->app->vfunk;
    BOOL frameMove2 = Box2Frame_MenuMoveStep(syswk->app->bgWindowFrame);
    BOOL frameMove = Box2Frame_PartyMoveStep(syswk);
    u32 x, y;
    u32 pos;

    switch (vf->seq) {
    case BOX2_PARTY_IN_DRAG_CLOSE_MENU:
        if (GFL_HIDIsTouchHeld() == TRUE) {
            Box2Frame_SlideMenuOut(syswk->app->bgWindowFrame);
        }
        vf->seq = BOX2_PARTY_IN_DRAG_HELD;
        break;
    case BOX2_PARTY_IN_DRAG_HELD:
        if (GFL_HIDGetTouchHeldPoint(&x, &y) == FALSE) {
            pos = BOX2_GET_NONE;
            if (Box2Frame_IsPartyAtRight(syswk->app->bgWindowFrame) == TRUE) {
                pos = PartyPokemonPutAreaCheck(syswk->app->tpx, syswk->app->tpy, sPartyPokemonDropAreasRight);
            }
            PokemonIconPartyInDataMake(syswk, syswk->pos, pos);
            if (Box2Frame_IsMenuIn(syswk->app->bgWindowFrame) == FALSE) {
                Box2Obj_ShowPokemonOutline(syswk, FALSE);
            }
            syswk->pos = Box2Main_GetPokemonMoveDest(syswk, BOX2_BOXLIST_POSITION);
            if (syswk->pos >= BOX2_PARTY_POSITION) {
                vf->seq = BOX2_PARTY_IN_DRAG_MOVE_TO_PARTY;
                break;
            }
            if (frameMove == TRUE || Box2Frame_IsPartyAtRight(syswk->app->bgWindowFrame) == TRUE) {
                GFL_SoundSEPlay(SEQ_SE_SYS_42);
                Box2Frame_SlidePartyDown(syswk->app->bgWindowFrame);
            }
            vf->seq = BOX2_PARTY_IN_DRAG_RETURN_ICONS;
            break;
        }
        if (frameMove2 == FALSE && frameMove == FALSE && Box2Frame_IsPartyAtRight(syswk->app->bgWindowFrame) == FALSE &&
            syswk->pos != Box2Ui_GetTrayPokemonAt(x, y)) {
            GFL_SoundSEPlay(SEQ_SE_SYS_42);
            Box2Frame_PutPartyRightBelow(syswk->app->bgWindowFrame);
            Box2Frame_SlidePartyUp(syswk->app->bgWindowFrame);
            Box2Obj_SetButtons(syswk, BOX2_BUTTON_DISABLED, BOX2_BUTTON_DISABLED, BOX2_BUTTON_HIDDEN,
                               BOX2_BUTTON_HIDDEN);
            syswk->app->oldCurPosition = syswk->pos;
        }
        PokemonIconRangeTouchMove(syswk, x, y);
        break;
    case BOX2_PARTY_IN_DRAG_RETURN_ICONS:
        if (Box2Main_VFunctionGetPokemonMove(syswk) == FALSE) {
            GFL_SoundSEPlay(SEQ_SE_SYS_40);
            vf->seq = BOX2_PARTY_IN_DRAG_REOPEN_MENU;
        }
        if (frameMove == FALSE) {
            Box2Frame_SlideMenuIn(syswk->app->bgWindowFrame);
        }
        break;
    case BOX2_PARTY_IN_DRAG_REOPEN_MENU:
        if (frameMove == FALSE) {
            Box2Frame_SlideMenuIn(syswk->app->bgWindowFrame);
            vf->seq = BOX2_PARTY_IN_DRAG_WAIT_MENU;
        }
        break;
    case BOX2_PARTY_IN_DRAG_WAIT_MENU:
        if (frameMove2 == FALSE) {
            PokemonIconBufPositionChangeAll(syswk, vf->work);
            Box2Obj_MoveOutlineToIcon(syswk->app, syswk->pos);
            Box2Obj_ShowPokemonOutline(syswk, TRUE);
            vf->seq = BOX2_PARTY_IN_DRAG_FINISH;
        }
        break;
    case BOX2_PARTY_IN_DRAG_MOVE_TO_PARTY:
        if (Box2Main_VFunctionGetPokemonMove(syswk) == FALSE) {
            PokemonIconBufPositionChangeAll(syswk, vf->work);
            GFL_SoundSEPlay(SEQ_SE_SYS_40);
            GFL_SoundSEPlay(SEQ_SE_SYS_42);
            syswk->pos = BOX2_GET_NONE;
            Box2Frame_SlidePartyDown(syswk->app->bgWindowFrame);
            vf->seq = BOX2_PARTY_IN_DRAG_WAIT_PARTY;
        }
        break;
    case BOX2_PARTY_IN_DRAG_WAIT_PARTY:
        if (frameMove == FALSE) {
            Box2Main_PokemonInfoOff(syswk);
            vf->seq = BOX2_PARTY_IN_DRAG_FINISH;
        }
        break;
    case BOX2_PARTY_IN_DRAG_FINISH:
        Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY, FALSE);
        Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_PARTY_AND_HELD, FALSE);
        vf->seq = BOX2_PARTY_IN_DRAG_CLOSE_MENU;
        return FALSE;
    }
    return TRUE;
}

BOOL Box2Main_VFunctionCursorMove(Box2SystemWork *syswk) {
    Box2CursorMoveWork *data = syswk->app->vfunk.work;
    s16 x, y;

    if (data->cnt == 0) {
        Box2Obj_SetPosition(syswk->app, BOX2_ACTOR_CURSOR, data->px, data->py, CELL_ACTOR_SURFACE_MAIN);
        Box2Obj_MoveHeldIcons(syswk);
        Box2Main_UpdateRangeIconsPosition(syswk, CursorMove_GetPosition(syswk->app->cursorMove));
        return FALSE;
    }
    data->cnt--;
    Box2Obj_GetPosition(syswk->app, BOX2_ACTOR_CURSOR, &x, &y, CELL_ACTOR_SURFACE_MAIN);
    if (data->mx == 0) {
        x += data->vx;
    } else {
        x -= data->vx;
    }
    if (data->my == 0) {
        y += data->vy;
    } else {
        y -= data->vy;
    }
    Box2Obj_SetPosition(syswk->app, BOX2_ACTOR_CURSOR, x, y, CELL_ACTOR_SURFACE_MAIN);
    Box2Obj_MoveHeldIcons(syswk);
    return TRUE;
}

BOOL Box2Main_VFunctionCursorMoveFrame(Box2SystemWork *syswk) {
    if (Box2Main_VFunctionCursorMove(syswk) == FALSE && Box2Frame_MenuMoveStep(syswk->app->bgWindowFrame) == FALSE) {
        return FALSE;
    }
    return TRUE;
}

// Puts the held Pokémon's icon in the hand
void Box2Main_HandGetPokemonSet(Box2SystemWork *syswk) {
    s16 x, y;

    Box2Obj_SetCursorAnim(syswk, BOX2_CURSOR_ANIM_HOLDING);
    Box2Obj_GetPosition(syswk->app, BOX2_ACTOR_CURSOR, &x, &y, CELL_ACTOR_SURFACE_MAIN);
    Box2Obj_SetPosition(syswk->app, syswk->app->pokemonIconId[BOX2_BOXLIST_POSITION], x, y + 4,
                        CELL_ACTOR_SURFACE_MAIN);
    Box2Obj_SetIconPriority(syswk->app, BOX2_BOXLIST_POSITION, FALSE);
}

// The hand takes the Pokémon under the cursor
BOOL Box2Main_VFunctionPokemonMoveGetKey(Box2SystemWork *syswk) {
    Box2IrqWork *vf = &syswk->app->vfunk;
    s16 x, y;
    int row, col;
    u8 id;

    switch (vf->seq) {
    case BOX2_POKEMON_PICK_KEY_START:
        Box2Obj_SetCursorAnim(syswk, BOX2_CURSOR_ANIM_INTERACT);
        vf->seq++;
    case BOX2_POKEMON_PICK_KEY_LOWER_HAND:
        if (vf->cnt == 4) {
            vf->cnt = 0;
            vf->seq++;
        } else {
            Box2Obj_GetPosition(syswk->app, BOX2_ACTOR_CURSOR, &x, &y, CELL_ACTOR_SURFACE_MAIN);
            Box2Obj_SetPosition(syswk->app, BOX2_ACTOR_CURSOR, x, y + 2, CELL_ACTOR_SURFACE_MAIN);
            vf->cnt++;
        }
        break;
    case BOX2_POKEMON_PICK_KEY_GRAB:
        GFL_SoundSEPlay(SEQ_SE_SYS_39);
        Box2Obj_SetCursorAnim(syswk, BOX2_CURSOR_ANIM_HOLDING);
        vf->seq++;
    case BOX2_POKEMON_PICK_KEY_RAISE_HAND:
        if (vf->cnt == 4) {
            Box2Obj_MoveHeldIcons(syswk);
            if (syswk->moveMode == BOX2_MOVE_MODE_RANGE) {
                Box2Obj_SetRangeRect(syswk, syswk->app->rangeSelect.startPosition, syswk->app->rangeSelect.endPosition,
                                     1);
            }
            vf->cnt = 0;
            vf->seq = BOX2_POKEMON_PICK_KEY_START;
            return FALSE;
        }
        Box2Obj_GetPosition(syswk->app, BOX2_ACTOR_CURSOR, &x, &y, CELL_ACTOR_SURFACE_MAIN);
        Box2Obj_SetPosition(syswk->app, BOX2_ACTOR_CURSOR, x, y - 2, CELL_ACTOR_SURFACE_MAIN);
        for (row = 0; row < syswk->app->rangeHeight; row++) {
            for (col = 0; col < syswk->app->rangeWidth; col++) {
                id = syswk->app->pokemonIconId[BOX2_BOXLIST_POSITION + row * syswk->app->rangeWidth + col];
                Box2Obj_GetPosition(syswk->app, id, &x, &y, CELL_ACTOR_SURFACE_MAIN);
                Box2Obj_SetPosition(syswk->app, id, x, y - 2, CELL_ACTOR_SURFACE_MAIN);
            }
        }
        if (syswk->moveMode != BOX2_MOVE_MODE_RANGE) {
            Box2Obj_MoveOutlineToIcon(syswk->app, BOX2_BOXLIST_POSITION);
        }
        vf->cnt++;
        break;
    }
    return TRUE;
}

// The hand puts the held Pokémon at the cursor
BOOL Box2Main_VFunctionPokemonMovePutKey(Box2SystemWork *syswk) {
    Box2IrqWork *vf = &syswk->app->vfunk;
    BOOL dir;

    switch (vf->seq) {
    case BOX2_POKEMON_DROP_KEY_CHECK_DESTINATION:
        if (syswk->pos >= BOX2_PARTY_POSITION && Box2Frame_IsBoxListIn(syswk->app->bgWindowFrame) == TRUE) {
            if (syswk->app->pokemonPutKey < BOX2_PARTY_POSITION || syswk->app->pokemonPutKey == BOX2_GET_NONE ||
                PokemonIconMoveDataMake(syswk, syswk->pos, syswk->app->pokemonPutKey) == FALSE) {
                Box2Obj_ShowBoxNameFrame(syswk, 0, FALSE);
                Box2Frame_SlideBoxListOut(syswk->app->bgWindowFrame);
                Box2Obj_ShowRangeIcons(syswk, FALSE);
                Box2Obj_SetRangeAnim(syswk, 0);
                GFL_SoundSEPlay(SEQ_SE_SYS_42);
                vf->seq = BOX2_POKEMON_DROP_KEY_CLOSE_BOX_LIST;
                break;
            }
        }
        if (syswk->pos < BOX2_PARTY_POSITION && syswk->tray != syswk->getTray &&
            (syswk->app->pokemonPutKey == BOX2_GET_NONE ||
             PokemonIconMoveDataMake(syswk, syswk->pos, syswk->app->pokemonPutKey) == FALSE)) {
            dir = Box2Main_IsTrayScrollRight(syswk, syswk->tray, syswk->getTray);
            syswk->tray = syswk->getTray;
            Box2Obj_LoadTrayPokemonIcons(syswk, syswk->tray);
            Box2Main_WallPaperSet(syswk, Box2Main_GetWallPaperNumber(syswk, syswk->tray), dir);
            Box2Obj_ShowRangeIcons(syswk, FALSE);
            Box2Obj_SetRangeAnim(syswk, 0);
            if (dir == FALSE) {
                vf->seq = BOX2_POKEMON_DROP_KEY_RETURN_SCROLL_LEFT;
            } else {
                vf->seq = BOX2_POKEMON_DROP_KEY_RETURN_SCROLL_RIGHT;
            }
            break;
        }
        if (syswk->app->pokemonPutKey == BOX2_GET_NONE) {
            Box2Obj_ShowRangeIcons(syswk, FALSE);
            Box2Obj_SetRangeAnim(syswk, 0);
        }
    case BOX2_POKEMON_DROP_KEY_BEGIN_MOVE:
        Box2Obj_SetCursorAnim(syswk, BOX2_CURSOR_ANIM_INTERACT);
        PokemonIconMoveDataMake(syswk, syswk->pos, syswk->app->pokemonPutKey);
        vf->seq = BOX2_POKEMON_DROP_KEY_MOVE_ICONS;
        break;
    case BOX2_POKEMON_DROP_KEY_RETURN_SCROLL_LEFT:
        if (Box2Main_VFunctionTrayScrollLeft(syswk) == FALSE) {
            vf->seq = BOX2_POKEMON_DROP_KEY_BEGIN_MOVE;
        }
        break;
    case BOX2_POKEMON_DROP_KEY_RETURN_SCROLL_RIGHT:
        if (Box2Main_VFunctionTrayScrollRight(syswk) == FALSE) {
            vf->seq = BOX2_POKEMON_DROP_KEY_BEGIN_MOVE;
        }
        break;
    case BOX2_POKEMON_DROP_KEY_MOVE_ICONS:
        if (Box2Main_VFunctionGetPokemonMove(syswk) == FALSE) {
            PokemonIconBufPositionChangeAll(syswk, vf->work);
            Box2Obj_SetCursorAnim(syswk, BOX2_CURSOR_ANIM_READY);
            Box2Obj_ShowPokemonOutline(syswk, FALSE);
            GFL_SoundSEPlay(SEQ_SE_SYS_40);
            vf->seq = BOX2_POKEMON_DROP_KEY_CHECK_DESTINATION;
            return FALSE;
        }
        break;
    case BOX2_POKEMON_DROP_KEY_CLOSE_BOX_LIST:
        if (Box2Main_VFunctionBoxListSlideIn(syswk) == FALSE) {
            Box2Frame_PutPartyRightBelow(syswk->app->bgWindowFrame);
            Box2Frame_SlidePartyUp(syswk->app->bgWindowFrame);
            GFL_SoundSEPlay(SEQ_SE_SYS_42);
            vf->seq = BOX2_POKEMON_DROP_KEY_OPEN_PARTY;
        }
        break;
    case BOX2_POKEMON_DROP_KEY_OPEN_PARTY:
        if (Box2Main_VFunctionPartyFrameMove(syswk) == FALSE) {
            vf->seq = BOX2_POKEMON_DROP_KEY_BEGIN_MOVE;
        }
        break;
    }
    return TRUE;
}

// The hand puts the held party Pokémon in the box
BOOL Box2Main_VFunctionPartyOutPutKey(Box2SystemWork *syswk) {
    Box2IrqWork *vf = &syswk->app->vfunk;

    switch (vf->seq) {
    case BOX2_POKEMON_ANIMATION_PREPARE:
        Box2Obj_SetCursorAnim(syswk, BOX2_CURSOR_ANIM_INTERACT);
        PokemonIconPartyOutDataMake(syswk, syswk->pos, syswk->app->pokemonPutKey);
        vf->seq = BOX2_POKEMON_ANIMATION_ANIMATE;
        break;
    case BOX2_POKEMON_ANIMATION_ANIMATE:
        if (Box2Main_VFunctionPokemonMoveParty(syswk) == FALSE) {
            PokemonIconBufPositionChangeAll(syswk, vf->work);
            Box2Obj_SetCursorAnim(syswk, BOX2_CURSOR_ANIM_READY);
            GFL_SoundSEPlay(SEQ_SE_SYS_40);
            vf->seq = BOX2_POKEMON_ANIMATION_PREPARE;
            return FALSE;
        }
        break;
    }
    return TRUE;
}

BOOL Box2Main_VFunctionItemArrangeMenuClose(Box2SystemWork *syswk) {
    Box2IrqWork *vf = &syswk->app->vfunk;
    BOOL moving;
    BOOL frameMove;

    switch (vf->seq) {
    case BOX2_ITEM_MENU_CLOSE_SHOW_ICON:
        if (syswk->app->getItem != 0) {
            Box2Obj_SetItemIconAffine(syswk->app, TRUE);
            Box2Obj_SetAnim(syswk->app, BOX2_ACTOR_ITEM_ICON, 1);
            Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_ITEM_ICON, TRUE);
        }
        vf->seq++;
    case BOX2_ITEM_MENU_CLOSE_WAIT_MOVE:
        moving = Box2Main_VFunctionCursorMove(syswk);
        frameMove = Box2Frame_MenuMoveStep(syswk->app->bgWindowFrame);
        if (moving == FALSE && frameMove == FALSE) {
            if (syswk->app->getItem != 0) {
                Box2Obj_SetItemIconAffine(syswk->app, FALSE);
                Box2Obj_ShowItemOutline(syswk->app);
            }
            vf->seq = BOX2_ITEM_MENU_CLOSE_SHOW_ICON;
            return FALSE;
        }
    }
    return TRUE;
}

// Moves an item held by touch
BOOL Box2Main_VFunctionItemArrangeGetTouch(Box2SystemWork *syswk) {
    Box2IrqWork *vf = &syswk->app->vfunk;
    BOOL frameMove2 = Box2Frame_MenuMoveStep(syswk->app->bgWindowFrame);
    BOOL frameMove = Box2Frame_PartyMoveStep(syswk);
    u32 x, y;
    u16 setPosition;
    BOOL party;
    u16 pos;
    BOOL cancel;
    BOOL dir;
    u32 res;

    switch (vf->seq) {
    case BOX2_ITEM_DRAG_SHOW_ICON:
        Box2Sequence_OpenItemMenu(syswk, syswk->app->getItem);
        if (syswk->app->getItem != 0) {
            Box2Obj_SetItemIconAffine(syswk->app, TRUE);
            Box2Obj_SetAnim(syswk->app, BOX2_ACTOR_ITEM_ICON, 1);
            Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_ITEM_ICON, TRUE);
            vf->seq = BOX2_ITEM_DRAG_WAIT_ICON_SHOW;
        } else {
            Box2Frame_SlideMenuIn(syswk->app->bgWindowFrame);
            vf->seq = BOX2_ITEM_DRAG_WAIT_FRAMES;
        }
        break;
    case BOX2_ITEM_DRAG_WAIT_ICON_SHOW:
        if (Box2Obj_IsAnimActive(syswk->app, BOX2_ACTOR_ITEM_ICON) == TRUE) {
            break;
        }
        Box2Obj_SetItemIconAffine(syswk->app, FALSE);
        Box2Obj_ShowItemOutline(syswk->app);
        vf->seq = BOX2_ITEM_DRAG_HELD;
    case BOX2_ITEM_DRAG_HELD:
        if (GFL_HIDGetTouchHeldPoint(&x, &y) == FALSE) {
            if (frameMove == TRUE || Box2Frame_IsPartyAtRight(syswk->app->bgWindowFrame) == TRUE) {
                party = TRUE;
            } else {
                party = FALSE;
            }
            pos = TrayPokemonPutAreaCheck(syswk->app->tpx, syswk->app->tpy);
            if (frameMove == FALSE && Box2Frame_IsPartyAtRight(syswk->app->bgWindowFrame) == TRUE &&
                pos == BOX2_GET_NONE) {
                pos = PartyPokemonPutAreaCheck(syswk->app->tpx, syswk->app->tpy, sPartyPokemonDropAreasRight);
            }
            cancel = FALSE;
            setPosition = pos;
            if (pos == BOX2_GET_NONE) {
                pos = syswk->pos;
                cancel = TRUE;
            } else if (Box2Main_PokemonItemMoveCheck(syswk, syswk->pos, pos) == FALSE) {
                pos = syswk->pos;
                cancel = TRUE;
            }
            if (party == TRUE) {
                Box2Main_ItemIconMoveMakeHand(syswk, setPosition, pos, 2);
                if (cancel == TRUE && syswk->getTray != BOX2_GET_NONE && syswk->getTray != syswk->tray) {
                    dir = Box2Main_IsTrayScrollRight(syswk, syswk->tray, syswk->getTray);
                    syswk->tray = syswk->getTray;
                    Box2Obj_LoadTrayPokemonIcons(syswk, syswk->tray);
                    Box2Main_WallPaperSet(syswk, Box2Main_GetWallPaperNumber(syswk, syswk->tray), dir);
                    if (dir == FALSE) {
                        vf->seq = BOX2_ITEM_DRAG_RETURN_SCROLL_LEFT;
                    } else {
                        vf->seq = BOX2_ITEM_DRAG_RETURN_SCROLL_RIGHT;
                    }
                } else {
                    vf->seq = BOX2_ITEM_DRAG_PLACE_WITH_PARTY;
                }
            } else {
                Box2Main_ItemIconMoveMakeHand(syswk, setPosition, pos, 0);
                Box2Frame_SlideMenuIn(syswk->app->bgWindowFrame);
                vf->seq = BOX2_ITEM_DRAG_PLACE_WITH_MENU;
            }
            vf->cnt = 0;
            break;
        }
        if (vf->cnt != 0) {
            vf->cnt--;
        }
        if (frameMove2 == FALSE && frameMove == FALSE && Box2Frame_IsPartyAtRight(syswk->app->bgWindowFrame) == FALSE &&
            syswk->pos != Box2Ui_GetTrayPokemonAt(x, y)) {
            Box2Frame_PutPartyRightBelow(syswk->app->bgWindowFrame);
            Box2Frame_SlidePartyUp(syswk->app->bgWindowFrame);
            Box2Obj_PutPartyIconsLeftBelow(syswk, TRUE);
            Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_PARTY_AND_HELD | BOX2_ICON_CHECK_ELIGIBILITY, TRUE);
            GFL_SoundSEPlay(SEQ_SE_SYS_42);
            Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_MOVE_PARTY, syswk->pos);
            CursorMove_DisablePosition(syswk->app->cursorMove, BOX2_MOVE_PARTY_INPUT_BOXES);
            CursorMove_DisablePosition(syswk->app->cursorMove, BOX2_MOVE_PARTY_INPUT_SUMMARY);
            Box2Obj_SetButtons(syswk, BOX2_BUTTON_DISABLED, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_HIDDEN);
            syswk->partyWasLeft = 0;
            syswk->app->menuMessagePending = 0;
            syswk->app->oldCurPosition = syswk->pos;
            syswk->app->vfuncNextSequence = BOX2_SEQUENCE_ITEM_DROP_KEY;
        }
        if (vf->cnt == 0) {
            res = Box2Ui_GetTrayArrowHeld();
            if (res == BOX2_TRAY_SCROLL_L) {
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
                Box2Main_ScrollTray(syswk, FALSE);
                vf->seq = BOX2_ITEM_DRAG_SCROLL_LEFT;
            } else if (res == BOX2_TRAY_SCROLL_R) {
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
                Box2Main_ScrollTray(syswk, TRUE);
                vf->seq = BOX2_ITEM_DRAG_SCROLL_RIGHT;
            }
        }
        Box2Main_ItemIconTouchMove(syswk->app, x, y);
        break;
    case BOX2_ITEM_DRAG_SCROLL_LEFT:
        if (Box2Main_VFunctionTrayScrollLeft(syswk) == FALSE) {
            vf->cnt = 16;
            vf->seq = BOX2_ITEM_DRAG_HELD;
        }
        if (GFL_HIDGetTouchHeldPoint(&x, &y) == TRUE) {
            Box2Main_ItemIconTouchMove(syswk->app, x, y);
        }
        break;
    case BOX2_ITEM_DRAG_SCROLL_RIGHT:
        if (Box2Main_VFunctionTrayScrollRight(syswk) == FALSE) {
            vf->cnt = 16;
            vf->seq = BOX2_ITEM_DRAG_HELD;
        }
        if (GFL_HIDGetTouchHeldPoint(&x, &y) == TRUE) {
            Box2Main_ItemIconTouchMove(syswk->app, x, y);
        }
        break;
    case BOX2_ITEM_DRAG_RETURN_SCROLL_LEFT:
        if (Box2Main_VFunctionTrayScrollLeft(syswk) == FALSE) {
            vf->seq = BOX2_ITEM_DRAG_PLACE_WITH_PARTY;
        }
        break;
    case BOX2_ITEM_DRAG_RETURN_SCROLL_RIGHT:
        if (Box2Main_VFunctionTrayScrollRight(syswk) == FALSE) {
            vf->seq = BOX2_ITEM_DRAG_PLACE_WITH_PARTY;
        }
        break;
    case BOX2_ITEM_DRAG_PLACE_WITH_PARTY:
        if (Box2Main_VFunctionItemIconMoveHand(syswk) == FALSE) {
            GFL_SoundSEPlay(SEQ_SE_SYS_40);
            vf->seq = BOX2_ITEM_DRAG_HIDE_ICON;
        }
        break;
    case BOX2_ITEM_DRAG_PLACE_WITH_MENU:
        if (Box2Main_VFunctionItemIconMoveHand(syswk) == FALSE) {
            GFL_SoundSEPlay(SEQ_SE_SYS_40);
            if (syswk->app->getItem != 0) {
                Box2Obj_SetItemIconAffine(syswk->app, FALSE);
                Box2Obj_ShowItemOutline(syswk->app);
            }
            Box2Obj_SetButtons(syswk, BOX2_BUTTON_ENABLED, BOX2_BUTTON_ENABLED, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_HIDDEN);
            vf->seq = BOX2_ITEM_DRAG_WAIT_FRAMES;
        }
        break;
    case BOX2_ITEM_DRAG_HIDE_ICON:
        Box2Obj_SetItemIconAffine(syswk->app, TRUE);
        Box2Obj_SetAnim(syswk->app, BOX2_ACTOR_ITEM_ICON, 2);
        Box2Obj_ShowPokemonOutline(syswk, FALSE);
        vf->seq = BOX2_ITEM_DRAG_WAIT_ICON_HIDE;
        break;
    case BOX2_ITEM_DRAG_WAIT_ICON_HIDE:
        if (Box2Obj_IsAnimActive(syswk->app, BOX2_ACTOR_ITEM_ICON) == FALSE) {
            Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_ITEM_ICON, FALSE);
            Box2Obj_SetItemIconAffine(syswk->app, FALSE);
            vf->seq = BOX2_ITEM_DRAG_WAIT_FRAMES;
        }
        break;
    case BOX2_ITEM_DRAG_WAIT_FRAMES:
        if (frameMove2 == FALSE && frameMove == FALSE) {
            vf->seq = BOX2_ITEM_DRAG_SHOW_ICON;
            return FALSE;
        }
        break;
    }
    return TRUE;
}

BOOL Box2Main_VFunctionItemArrangeMenuOpen(Box2SystemWork *syswk) {
    Box2IrqWork *vf = &syswk->app->vfunk;
    BOOL moving;
    BOOL frameMove;

    switch (vf->seq) {
    case BOX2_ITEM_MENU_TRANSITION_HIDE_ICON:
        if (Box2Obj_IsVisible(syswk->app, BOX2_ACTOR_ITEM_ICON) == TRUE) {
            Box2Obj_SetItemIconAffine(syswk->app, TRUE);
            Box2Obj_SetAnim(syswk->app, BOX2_ACTOR_ITEM_ICON, 2);
        }
        vf->seq++;
    case BOX2_ITEM_MENU_TRANSITION_WAIT_MOVE:
        moving = Box2Main_VFunctionCursorMove(syswk);
        frameMove = Box2Main_VFunctionFrameMove(syswk);
        if (moving == FALSE && frameMove == FALSE) {
            vf->seq++;
        }
        break;
    case BOX2_ITEM_MENU_TRANSITION_FINISH:
        if (Box2Obj_IsVisible(syswk->app, BOX2_ACTOR_ITEM_ICON) == TRUE) {
            Box2Obj_SetItemIconAffine(syswk->app, FALSE);
            Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_ITEM_ICON, FALSE);
        }
        vf->seq = BOX2_ITEM_MENU_TRANSITION_HIDE_ICON;
        return FALSE;
    }
    return TRUE;
}

BOOL Box2Main_VFunctionItemArrangeFrameMove(Box2SystemWork *syswk) {
    Box2IrqWork *vf = &syswk->app->vfunk;

    switch (vf->seq) {
    case BOX2_ITEM_MENU_TRANSITION_HIDE_ICON:
        if (Box2Obj_IsVisible(syswk->app, BOX2_ACTOR_ITEM_ICON) == TRUE) {
            Box2Obj_SetItemIconAffine(syswk->app, TRUE);
            Box2Obj_SetAnim(syswk->app, BOX2_ACTOR_ITEM_ICON, 2);
        }
        vf->seq++;
    case BOX2_ITEM_MENU_TRANSITION_WAIT_MOVE:
        if (Box2Main_VFunctionFrameMove(syswk) == FALSE) {
            vf->seq++;
        }
        break;
    case BOX2_ITEM_MENU_TRANSITION_FINISH:
        if (Box2Obj_IsVisible(syswk->app, BOX2_ACTOR_ITEM_ICON) == TRUE) {
            Box2Obj_SetItemIconAffine(syswk->app, FALSE);
            Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_ITEM_ICON, FALSE);
        }
        vf->seq = BOX2_ITEM_MENU_TRANSITION_HIDE_ICON;
        return FALSE;
    }
    return TRUE;
}

BOOL Box2Main_VFunctionItemIconHide(Box2SystemWork *syswk) {
    Box2IrqWork *vf = &syswk->app->vfunk;

    switch (vf->seq) {
    case BOX2_ITEM_HIDE_START:
        if (Box2Obj_IsVisible(syswk->app, BOX2_ACTOR_ITEM_ICON) == TRUE) {
            Box2Obj_SetItemIconAffine(syswk->app, TRUE);
            Box2Obj_SetAnim(syswk->app, BOX2_ACTOR_ITEM_ICON, 2);
        }
        vf->seq++;
        break;
    case BOX2_ITEM_HIDE_WAIT_ANIMATION:
        if (Box2Obj_IsAnimActive(syswk->app, BOX2_ACTOR_ITEM_ICON) == FALSE) {
            Box2Obj_SetItemIconAffine(syswk->app, FALSE);
            Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_ITEM_ICON, FALSE);
        }
        vf->seq = BOX2_ITEM_HIDE_START;
        return FALSE;
    }
    return TRUE;
}

// Moves the item icon to follow the touch
static void Box2Main_ItemIconTouchMove(Box2AppWork *app, u32 x, u32 y) {
    Box2Obj_SetItemIconPosition(app, x, y);
    Box2Obj_MoveItemOutline(app);
    app->tpx = x;
    app->tpy = y;
}

// Moves an item held by touch, with the party's frame out
BOOL Box2Main_VFunctionItemArrangePartyGetTouch(Box2SystemWork *syswk) {
    Box2IrqWork *vf = &syswk->app->vfunk;
    u32 x, y;
    u16 pos;
    u32 setPosition;
    BOOL cancel;
    BOOL dir;
    u32 res;

    switch (vf->seq) {
    case BOX2_ITEM_PARTY_DRAG_SHOW_ICON:
        Box2Obj_SetItemIconAffine(syswk->app, TRUE);
        Box2Obj_SetAnim(syswk->app, BOX2_ACTOR_ITEM_ICON, 1);
        Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_ITEM_ICON, TRUE);
        vf->seq = BOX2_ITEM_PARTY_DRAG_WAIT_ICON_SHOW;
        break;
    case BOX2_ITEM_PARTY_DRAG_WAIT_ICON_SHOW:
        if (Box2Obj_IsAnimActive(syswk->app, BOX2_ACTOR_ITEM_ICON) != FALSE) {
            break;
        }
        Box2Obj_SetItemIconAffine(syswk->app, FALSE);
        Box2Obj_ShowItemOutline(syswk->app);
        vf->seq = BOX2_ITEM_PARTY_DRAG_HELD;
        break;
    case BOX2_ITEM_PARTY_DRAG_HELD:
        if (GFL_HIDGetTouchHeldPoint(&x, &y) == FALSE) {
            pos = TrayPokemonPutAreaCheck(syswk->app->tpx, syswk->app->tpy);
            if (pos == BOX2_GET_NONE) {
                pos = PartyPokemonPutAreaCheck(syswk->app->tpx, syswk->app->tpy, sPartyPokemonDropAreasRight);
            }
            cancel = FALSE;
            setPosition = pos;
            if (pos == BOX2_GET_NONE) {
                pos = syswk->pos;
                cancel = TRUE;
            } else if (Box2Main_PokemonItemMoveCheck(syswk, syswk->pos, pos) == FALSE) {
                pos = syswk->pos;
                cancel = TRUE;
            }
            Box2Main_ItemIconMoveMakeHand(syswk, setPosition, pos, 2);
            if (cancel == TRUE && syswk->getTray != BOX2_GET_NONE && syswk->getTray != syswk->tray) {
                dir = Box2Main_IsTrayScrollRight(syswk, syswk->tray, syswk->getTray);
                syswk->tray = syswk->getTray;
                Box2Obj_LoadTrayPokemonIcons(syswk, syswk->tray);
                Box2Main_WallPaperSet(syswk, Box2Main_GetWallPaperNumber(syswk, syswk->tray), dir);
                if (dir == FALSE) {
                    vf->seq = BOX2_ITEM_PARTY_DRAG_RETURN_SCROLL_LEFT;
                } else {
                    vf->seq = BOX2_ITEM_PARTY_DRAG_RETURN_SCROLL_RIGHT;
                }
            } else {
                vf->seq = BOX2_ITEM_PARTY_DRAG_PLACE;
            }
            vf->cnt = 0;
            break;
        }
        if (vf->cnt != 0) {
            vf->cnt--;
        }
        if (vf->cnt == 0) {
            res = Box2Ui_GetTrayArrowHeld();
            if (res == BOX2_TRAY_SCROLL_L) {
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
                Box2Main_ScrollTray(syswk, FALSE);
                vf->seq = BOX2_ITEM_PARTY_DRAG_SCROLL_LEFT;
            } else if (res == BOX2_TRAY_SCROLL_R) {
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
                Box2Main_ScrollTray(syswk, TRUE);
                vf->seq = BOX2_ITEM_PARTY_DRAG_SCROLL_RIGHT;
            }
        }
        Box2Main_ItemIconTouchMove(syswk->app, x, y);
        break;
    case BOX2_ITEM_PARTY_DRAG_SCROLL_LEFT:
        if (Box2Main_VFunctionTrayScrollLeft(syswk) == FALSE) {
            vf->cnt = 16;
            vf->seq = BOX2_ITEM_PARTY_DRAG_HELD;
        }
        if (GFL_HIDGetTouchHeldPoint(&x, &y) == TRUE) {
            Box2Main_ItemIconTouchMove(syswk->app, x, y);
        }
        break;
    case BOX2_ITEM_PARTY_DRAG_SCROLL_RIGHT:
        if (Box2Main_VFunctionTrayScrollRight(syswk) == FALSE) {
            vf->cnt = 16;
            vf->seq = BOX2_ITEM_PARTY_DRAG_HELD;
        }
        if (GFL_HIDGetTouchHeldPoint(&x, &y) == TRUE) {
            Box2Main_ItemIconTouchMove(syswk->app, x, y);
        }
        break;
    case BOX2_ITEM_PARTY_DRAG_RETURN_SCROLL_LEFT:
    case BOX2_ITEM_PARTY_DRAG_RETURN_SCROLL_RIGHT:
        if (vf->seq == BOX2_ITEM_PARTY_DRAG_RETURN_SCROLL_LEFT && Box2Main_VFunctionTrayScrollLeft(syswk) == FALSE) {
            vf->seq = BOX2_ITEM_PARTY_DRAG_PLACE;
        }
        if (vf->seq == BOX2_ITEM_PARTY_DRAG_RETURN_SCROLL_RIGHT && Box2Main_VFunctionTrayScrollRight(syswk) == FALSE) {
            vf->seq = BOX2_ITEM_PARTY_DRAG_PLACE;
        }
    case BOX2_ITEM_PARTY_DRAG_PLACE:
        if (Box2Main_VFunctionItemIconMoveHand(syswk) == FALSE && vf->seq == BOX2_ITEM_PARTY_DRAG_PLACE) {
            GFL_SoundSEPlay(SEQ_SE_SYS_40);
            vf->seq = BOX2_ITEM_PARTY_DRAG_HIDE_ICON;
        }
        break;
    case BOX2_ITEM_PARTY_DRAG_HIDE_ICON:
        Box2Obj_SetItemIconAffine(syswk->app, TRUE);
        Box2Obj_SetAnim(syswk->app, BOX2_ACTOR_ITEM_ICON, 2);
        Box2Obj_ShowPokemonOutline(syswk, FALSE);
        vf->seq = BOX2_ITEM_PARTY_DRAG_WAIT_ICON_HIDE;
        break;
    case BOX2_ITEM_PARTY_DRAG_WAIT_ICON_HIDE:
        if (Box2Obj_IsAnimActive(syswk->app, BOX2_ACTOR_ITEM_ICON) == FALSE) {
            Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_ITEM_ICON, FALSE);
            Box2Obj_SetItemIconAffine(syswk->app, FALSE);
            vf->seq = BOX2_ITEM_PARTY_DRAG_FINISH;
        }
        break;
    case BOX2_ITEM_PARTY_DRAG_FINISH:
        vf->seq = BOX2_ITEM_PARTY_DRAG_SHOW_ICON;
        return FALSE;
    }
    return TRUE;
}

// Puts the held item back on its Pokémon
BOOL Box2Main_VFunctionItemIconPutBack(Box2SystemWork *syswk) {
    Box2IrqWork *vf = &syswk->app->vfunk;
    u8 pos;

    switch (vf->seq) {
    case BOX2_ITEM_PUT_BACK_SHOW_ICON:
        Box2Obj_SetItemIconAffine(syswk->app, TRUE);
        Box2Obj_SetAnim(syswk->app, BOX2_ACTOR_ITEM_ICON, 1);
        Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_ITEM_ICON, TRUE);
        vf->seq = BOX2_ITEM_PUT_BACK_WAIT_ICON_SHOW;
        break;
    case BOX2_ITEM_PUT_BACK_WAIT_ICON_SHOW:
        if (Box2Obj_IsAnimActive(syswk->app, BOX2_ACTOR_ITEM_ICON) == FALSE) {
            Box2Obj_SetItemIconAffine(syswk->app, FALSE);
            vf->seq = BOX2_ITEM_PUT_BACK_BEGIN_RETURN;
        }
        break;
    case BOX2_ITEM_PUT_BACK_BEGIN_RETURN:
        pos = syswk->pos;
        syswk->pos = ((Box2ItemMoveWork *)vf->work)->putPosition;
        if (syswk->getTray != BOX2_GET_NONE && syswk->getTray != syswk->tray) {
            Box2Main_ItemIconMoveMakeScroll(syswk, 2);
        } else {
            Box2Main_ItemIconMoveMakeHand(syswk, pos, pos, 2);
        }
        vf->seq = BOX2_ITEM_PUT_BACK_WAIT_RETURN;
        break;
    case BOX2_ITEM_PUT_BACK_WAIT_RETURN:
        if (Box2Main_VFunctionItemIconMoveHand(syswk) != FALSE) {
            break;
        }
        if (syswk->getTray != BOX2_GET_NONE && syswk->getTray != syswk->tray) {
            vf->seq = BOX2_ITEM_PUT_BACK_WAIT_ICON_HIDE;
        } else {
            GFL_SoundSEPlay(SEQ_SE_SYS_40);
            vf->seq = BOX2_ITEM_PUT_BACK_HIDE_ICON;
        }
        break;
    case BOX2_ITEM_PUT_BACK_HIDE_ICON:
        Box2Obj_SetItemIconAffine(syswk->app, TRUE);
        Box2Obj_SetAnim(syswk->app, BOX2_ACTOR_ITEM_ICON, 2);
        vf->seq = BOX2_ITEM_PUT_BACK_WAIT_ICON_HIDE;
        break;
    case BOX2_ITEM_PUT_BACK_WAIT_ICON_HIDE:
        if (Box2Obj_IsAnimActive(syswk->app, BOX2_ACTOR_ITEM_ICON) == FALSE) {
            Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_ITEM_ICON, FALSE);
            Box2Obj_SetItemIconAffine(syswk->app, FALSE);
            vf->seq = BOX2_ITEM_PUT_BACK_FINISH;
        }
        break;
    case BOX2_ITEM_PUT_BACK_FINISH:
        vf->seq = BOX2_ITEM_PUT_BACK_SHOW_ICON;
        return FALSE;
    }
    return TRUE;
}

// The hand takes the item of the Pokémon under the cursor
BOOL Box2Main_VFunctionItemArrangeGetKey(Box2SystemWork *syswk) {
    Box2IrqWork *vf = &syswk->app->vfunk;
    s16 x, y;

    switch (vf->seq) {
    case BOX2_ITEM_PICK_KEY_SHOW_ICON:
        Box2Obj_SetItemIconAffine(syswk->app, TRUE);
        Box2Obj_SetAnim(syswk->app, BOX2_ACTOR_ITEM_ICON, 1);
        Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_ITEM_ICON, TRUE);
        vf->seq++;
        break;
    case BOX2_ITEM_PICK_KEY_WAIT_ICON_SHOW:
        if (Box2Obj_IsAnimActive(syswk->app, BOX2_ACTOR_ITEM_ICON) == FALSE) {
            Box2Obj_SetItemIconAffine(syswk->app, FALSE);
            vf->seq++;
        }
        break;
    case BOX2_ITEM_PICK_KEY_START_PICK:
        Box2Obj_SetCursorAnim(syswk, BOX2_CURSOR_ANIM_INTERACT);
        vf->seq++;
    case BOX2_ITEM_PICK_KEY_LOWER_HAND:
        if (vf->cnt == 4) {
            vf->cnt = 0;
            vf->seq++;
        } else {
            Box2Obj_GetPosition(syswk->app, BOX2_ACTOR_CURSOR, &x, &y, CELL_ACTOR_SURFACE_MAIN);
            Box2Obj_SetPosition(syswk->app, BOX2_ACTOR_CURSOR, x, y + 2, CELL_ACTOR_SURFACE_MAIN);
            vf->cnt++;
        }
        break;
    case BOX2_ITEM_PICK_KEY_GRAB:
        GFL_SoundSEPlay(SEQ_SE_SYS_39);
        Box2Obj_SetCursorAnim(syswk, BOX2_CURSOR_ANIM_HOLDING);
        vf->seq++;
    case BOX2_ITEM_PICK_KEY_RAISE_HAND:
        if (vf->cnt == 4) {
            Box2Obj_InitItemOutline(syswk->app);
            Box2Obj_ShowItemOutline(syswk->app);
            vf->cnt = 0;
            vf->seq = BOX2_ITEM_PICK_KEY_SHOW_ICON;
            return FALSE;
        }
        Box2Obj_GetPosition(syswk->app, BOX2_ACTOR_CURSOR, &x, &y, CELL_ACTOR_SURFACE_MAIN);
        Box2Obj_SetPosition(syswk->app, BOX2_ACTOR_CURSOR, x, y - 2, CELL_ACTOR_SURFACE_MAIN);
        Box2Obj_GetPosition(syswk->app, BOX2_ACTOR_ITEM_ICON, &x, &y, CELL_ACTOR_SURFACE_MAIN);
        Box2Obj_SetPosition(syswk->app, BOX2_ACTOR_ITEM_ICON, x, y - 2, CELL_ACTOR_SURFACE_MAIN);
        vf->cnt++;
        break;
    }
    return TRUE;
}

// The hand gives the held item to the Pokémon under the cursor
BOOL Box2Main_VFunctionItemArrangePutKey(Box2SystemWork *syswk) {
    Box2IrqWork *vf = &syswk->app->vfunk;
    s16 x, y;

    switch (vf->seq) {
    case BOX2_ITEM_DROP_KEY_START:
        Box2Obj_SetCursorAnim(syswk, BOX2_CURSOR_ANIM_INTERACT);
        vf->seq = BOX2_ITEM_DROP_KEY_LOWER_ITEM;
    case BOX2_ITEM_DROP_KEY_LOWER_ITEM:
        if (vf->cnt == 4) {
            vf->cnt = 0;
            vf->seq = BOX2_ITEM_DROP_KEY_RELEASE;
        } else {
            Box2Obj_GetPosition(syswk->app, BOX2_ACTOR_ITEM_ICON, &x, &y, CELL_ACTOR_SURFACE_MAIN);
            Box2Obj_SetPosition(syswk->app, BOX2_ACTOR_ITEM_ICON, x, y + 2, CELL_ACTOR_SURFACE_MAIN);
            vf->cnt++;
        }
        break;
    case BOX2_ITEM_DROP_KEY_RELEASE:
        GFL_SoundSEPlay(SEQ_SE_SYS_40);
        Box2Obj_SetCursorAnim(syswk, BOX2_CURSOR_ANIM_READY);
        Box2Obj_SetItemIconAffine(syswk->app, TRUE);
        Box2Obj_SetAnim(syswk->app, BOX2_ACTOR_ITEM_ICON, 2);
        vf->seq = BOX2_ITEM_DROP_KEY_WAIT_ICON_HIDE;
        break;
    case BOX2_ITEM_DROP_KEY_WAIT_ICON_HIDE:
        if (Box2Obj_IsAnimActive(syswk->app, BOX2_ACTOR_ITEM_ICON) == FALSE) {
            Box2Obj_SetItemIconAffine(syswk->app, FALSE);
            Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_ITEM_ICON, FALSE);
            vf->seq = BOX2_ITEM_DROP_KEY_FINISH;
        }
        break;
    case BOX2_ITEM_DROP_KEY_FINISH:
        Box2Obj_SetCursorAnim(syswk, BOX2_CURSOR_ANIM_READY);
        vf->seq = BOX2_ITEM_DROP_KEY_START;
        return FALSE;
    }
    return TRUE;
}

// The hand takes the held item back to where it was taken from
BOOL Box2Main_VFunctionItemArrangeKeyCancel(Box2SystemWork *syswk) {
    Box2IrqWork *vf = &syswk->app->vfunk;
    BOOL dir;

    switch (vf->seq) {
    case BOX2_ITEM_CANCEL_KEY_CHECK_TRAY:
        if (syswk->getTray != BOX2_GET_NONE && syswk->getTray != syswk->tray) {
            dir = Box2Main_IsTrayScrollRight(syswk, syswk->tray, syswk->getTray);
            syswk->tray = syswk->getTray;
            Box2Obj_LoadTrayPokemonIcons(syswk, syswk->tray);
            Box2Main_WallPaperSet(syswk, Box2Main_GetWallPaperNumber(syswk, syswk->tray), dir);
            if (dir == FALSE) {
                vf->seq = BOX2_ITEM_CANCEL_KEY_RETURN_SCROLL_LEFT;
            } else {
                vf->seq = BOX2_ITEM_CANCEL_KEY_RETURN_SCROLL_RIGHT;
            }
            break;
        }
    case BOX2_ITEM_CANCEL_KEY_BEGIN_RETURN:
        Box2Obj_SetCursorAnim(syswk, BOX2_CURSOR_ANIM_INTERACT);
        Box2Main_ItemIconMoveMake(syswk, syswk->app->getItemInitPosition, 2);
        vf->seq = BOX2_ITEM_CANCEL_KEY_WAIT_RETURN;
        break;
    case BOX2_ITEM_CANCEL_KEY_RETURN_SCROLL_LEFT:
        if (Box2Main_VFunctionTrayScrollLeft(syswk) == FALSE) {
            vf->seq = BOX2_ITEM_CANCEL_KEY_BEGIN_RETURN;
        }
        break;
    case BOX2_ITEM_CANCEL_KEY_RETURN_SCROLL_RIGHT:
        if (Box2Main_VFunctionTrayScrollRight(syswk) == FALSE) {
            vf->seq = BOX2_ITEM_CANCEL_KEY_BEGIN_RETURN;
        }
        break;
    case BOX2_ITEM_CANCEL_KEY_WAIT_RETURN:
        if (Box2Main_VFunctionItemIconMove(syswk) == FALSE) {
            GFL_SoundSEPlay(SEQ_SE_SYS_40);
            vf->seq = BOX2_ITEM_CANCEL_KEY_HIDE_ICON;
        }
        break;
    case BOX2_ITEM_CANCEL_KEY_HIDE_ICON:
        Box2Obj_SetItemIconAffine(syswk->app, TRUE);
        Box2Obj_SetAnim(syswk->app, BOX2_ACTOR_ITEM_ICON, 2);
        vf->seq = BOX2_ITEM_CANCEL_KEY_WAIT_ICON_HIDE;
        break;
    case BOX2_ITEM_CANCEL_KEY_WAIT_ICON_HIDE:
        if (Box2Obj_IsAnimActive(syswk->app, BOX2_ACTOR_ITEM_ICON) == FALSE) {
            Box2Obj_SetItemIconAffine(syswk->app, FALSE);
            Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_ITEM_ICON, FALSE);
            vf->seq = BOX2_ITEM_CANCEL_KEY_FINISH;
        }
        break;
    case BOX2_ITEM_CANCEL_KEY_FINISH:
        Box2Obj_SetCursorAnim(syswk, BOX2_CURSOR_ANIM_READY);
        vf->seq = BOX2_ITEM_CANCEL_KEY_CHECK_TRAY;
        return FALSE;
    }
    return TRUE;
}

// Moves an item held by touch between the box and the party
BOOL Box2Main_VFunctionItemArrangeBoxPartyGetTouch(Box2SystemWork *syswk) {
    Box2IrqWork *vf = &syswk->app->vfunk;
    BOOL frameMove2 = Box2Frame_MenuMoveStep(syswk->app->bgWindowFrame);
    BOOL frameMove = Box2Frame_PartyMoveStep(syswk);
    u32 x, y;
    BOOL party;
    u16 pos;
    u16 setPosition;
    u32 res;

    switch (vf->seq) {
    case BOX2_ITEM_DRAG_SHOW_ICON:
        Box2Sequence_OpenItemMenu(syswk, syswk->app->getItem);
        if (syswk->app->getItem != 0) {
            Box2Obj_SetItemIconAffine(syswk->app, TRUE);
            Box2Obj_SetAnim(syswk->app, BOX2_ACTOR_ITEM_ICON, 1);
            Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_ITEM_ICON, TRUE);
            vf->seq = BOX2_ITEM_DRAG_WAIT_ICON_SHOW;
        } else {
            Box2Frame_SlideMenuIn(syswk->app->bgWindowFrame);
            vf->seq = BOX2_ITEM_DRAG_WAIT_FRAMES;
        }
        break;
    case BOX2_ITEM_DRAG_WAIT_ICON_SHOW:
        if (Box2Obj_IsAnimActive(syswk->app, BOX2_ACTOR_ITEM_ICON) == TRUE) {
            break;
        }
        Box2Obj_SetItemIconAffine(syswk->app, FALSE);
        Box2Obj_ShowItemOutline(syswk->app);
        vf->seq = BOX2_ITEM_DRAG_HELD;
    case BOX2_ITEM_DRAG_HELD:
        if (Box2Frame_IsPartyAtRight(syswk->app->bgWindowFrame) == TRUE) {
            Box2Obj_ShowScrollArrows(syswk->app, TRUE);
        }
        if (GFL_HIDGetTouchHeldPoint(&x, &y) == FALSE) {
            if (frameMove == TRUE || Box2Frame_IsPartyAtRight(syswk->app->bgWindowFrame) == TRUE) {
                party = TRUE;
            } else {
                party = FALSE;
            }
            if (frameMove == FALSE && Box2Frame_IsPartyAtRight(syswk->app->bgWindowFrame) == TRUE) {
                pos = TrayPokemonPutAreaCheck(syswk->app->tpx, syswk->app->tpy);
                if (pos == BOX2_GET_NONE) {
                    pos = PartyPokemonPutAreaCheck(syswk->app->tpx, syswk->app->tpy, sPartyPokemonDropAreasRight);
                }
            } else {
                pos = PartyPokemonPutAreaCheck(syswk->app->tpx, syswk->app->tpy, sPartyPokemonDropAreasLeft);
            }
            setPosition = pos;
            if (pos == BOX2_GET_NONE) {
                pos = syswk->pos;
            } else if (Box2Main_PokemonItemMoveCheck(syswk, syswk->pos, pos) == FALSE) {
                pos = syswk->pos;
            }
            if (party == TRUE) {
                Box2Main_ItemIconMoveMakeHand(syswk, setPosition, pos, 2);
                vf->seq = BOX2_ITEM_DRAG_PLACE_WITH_PARTY;
            } else {
                Box2Main_ItemIconMoveMakeHand(syswk, setPosition, pos, 1);
                if (pos == syswk->pos && (PML_ItemIsMail(syswk->app->getItem) == FALSE || setPosition == syswk->pos)) {
                    Box2Frame_SlideMenuIn(syswk->app->bgWindowFrame);
                }
                vf->seq = BOX2_ITEM_DRAG_PLACE_WITH_MENU;
            }
            vf->cnt = 0;
            break;
        }
        if (vf->cnt != 0) {
            vf->cnt--;
        }
        if (frameMove2 == FALSE && frameMove == FALSE && Box2Frame_IsPartyAtRight(syswk->app->bgWindowFrame) == FALSE &&
            Box2Ui_IsPartyLeftHeld() == FALSE) {
            Box2Frame_SlidePartyRight(syswk->app->bgWindowFrame);
            Box2Obj_SetIconsBlend(syswk, BOX2_ICON_GROUP_TRAY | BOX2_ICON_CHECK_ELIGIBILITY, TRUE);
            GFL_SoundSEPlay(SEQ_SE_SYS_42);
            Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_MOVE_PARTY, syswk->pos);
            CursorMove_DisablePosition(syswk->app->cursorMove, BOX2_MOVE_PARTY_INPUT_BOXES);
            CursorMove_DisablePosition(syswk->app->cursorMove, BOX2_MOVE_PARTY_INPUT_SUMMARY);
            Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_CURSOR, FALSE);
            Box2Obj_SetButtons(syswk, BOX2_BUTTON_DISABLED, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_HIDDEN);
            syswk->partyWasLeft = 1;
            syswk->app->oldCurPosition = syswk->pos;
            syswk->app->vfuncNextSequence = BOX2_SEQUENCE_ITEM_DROP_KEY;
        }
        if (vf->cnt == 0) {
            res = Box2Ui_GetTrayArrowHeld();
            if (res == BOX2_TRAY_SCROLL_L) {
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
                Box2Main_ScrollTray(syswk, FALSE);
                vf->seq = BOX2_ITEM_DRAG_SCROLL_LEFT;
            } else if (res == BOX2_TRAY_SCROLL_R) {
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
                Box2Main_ScrollTray(syswk, TRUE);
                vf->seq = BOX2_ITEM_DRAG_SCROLL_RIGHT;
            }
        }
        Box2Main_ItemIconTouchMove(syswk->app, x, y);
        break;
    case BOX2_ITEM_DRAG_SCROLL_LEFT:
        if (Box2Main_VFunctionTrayScrollLeft(syswk) == FALSE) {
            vf->cnt = 16;
            vf->seq = BOX2_ITEM_DRAG_HELD;
        }
        if (GFL_HIDGetTouchHeldPoint(&x, &y) == TRUE) {
            Box2Main_ItemIconTouchMove(syswk->app, x, y);
        }
        break;
    case BOX2_ITEM_DRAG_SCROLL_RIGHT:
        if (Box2Main_VFunctionTrayScrollRight(syswk) == FALSE) {
            vf->cnt = 16;
            vf->seq = BOX2_ITEM_DRAG_HELD;
        }
        if (GFL_HIDGetTouchHeldPoint(&x, &y) == TRUE) {
            Box2Main_ItemIconTouchMove(syswk->app, x, y);
        }
        break;
    case BOX2_ITEM_DRAG_PLACE_WITH_PARTY:
    case BOX2_ITEM_DRAG_PLACE_WITH_MENU:
        if (Box2Main_VFunctionItemIconMoveHand(syswk) == FALSE) {
            GFL_SoundSEPlay(SEQ_SE_SYS_40);
            if (vf->seq == BOX2_ITEM_DRAG_PLACE_WITH_PARTY) {
                vf->seq = BOX2_ITEM_DRAG_HIDE_ICON;
            } else if (vf->seq == BOX2_ITEM_DRAG_PLACE_WITH_MENU) {
                if (syswk->app->getItem != 0) {
                    Box2Obj_SetItemIconAffine(syswk->app, FALSE);
                    Box2Obj_ShowItemOutline(syswk->app);
                }
                Box2Obj_SetButtons(syswk, BOX2_BUTTON_ENABLED, BOX2_BUTTON_ENABLED, BOX2_BUTTON_HIDDEN,
                                   BOX2_BUTTON_HIDDEN);
                vf->seq = BOX2_ITEM_DRAG_WAIT_FRAMES;
            }
        }
        break;
    case BOX2_ITEM_DRAG_HIDE_ICON:
        Box2Obj_SetItemIconAffine(syswk->app, TRUE);
        Box2Obj_SetAnim(syswk->app, BOX2_ACTOR_ITEM_ICON, 2);
        Box2Obj_ShowPokemonOutline(syswk, FALSE);
        vf->seq = BOX2_ITEM_DRAG_WAIT_ICON_HIDE;
        break;
    case BOX2_ITEM_DRAG_WAIT_ICON_HIDE:
        if (Box2Obj_IsAnimActive(syswk->app, BOX2_ACTOR_ITEM_ICON) == FALSE) {
            Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_ITEM_ICON, FALSE);
            Box2Obj_SetItemIconAffine(syswk->app, FALSE);
            vf->seq = BOX2_ITEM_DRAG_WAIT_FRAMES;
        }
        break;
    case BOX2_ITEM_DRAG_WAIT_FRAMES:
        if (frameMove2 == FALSE && frameMove == FALSE) {
            vf->seq = BOX2_ITEM_DRAG_SHOW_ICON;
            return FALSE;
        }
        break;
    }
    return TRUE;
}

// Moves the held item back to its Pokémon after the menu
BOOL Box2Main_VFunctionItemArrangeMenuCancel(Box2SystemWork *syswk) {
    Box2IrqWork *vf = &syswk->app->vfunk;
    u8 pos;

    switch (vf->seq) {
    case BOX2_ITEM_MENU_CANCEL_WAIT_ICON:
        if (Box2Obj_IsAnimActive(syswk->app, BOX2_ACTOR_ITEM_ICON) == FALSE) {
            pos = syswk->pos;
            syswk->pos = ((Box2ItemMoveWork *)vf->work)->putPosition;
            Box2Main_ItemIconMoveMakeHand(syswk, pos, pos, 1);
            vf->seq = BOX2_ITEM_MENU_CANCEL_RETURN_ITEM;
        }
        break;
    case BOX2_ITEM_MENU_CANCEL_RETURN_ITEM:
        if (Box2Main_VFunctionItemIconMoveHand(syswk) == FALSE) {
            vf->seq = BOX2_ITEM_MENU_CANCEL_WAIT_ICON;
            return FALSE;
        }
        break;
    }
    return TRUE;
}

// Scrolls the box list's tray icons, and puts the cursor on them
BOOL Box2Main_VFunctionBoxListScrollNext(Box2SystemWork *syswk) {
    Box2IrqWork *vf = &syswk->app->vfunk;
    u8 pos;

    if (vf->cnt == 5) {
        pos = CursorMove_GetPosition(syswk->app->cursorMove);
        if (pos >= BOX2_MOVE_BOXLIST_INPUT_BOX_ROW_FIRST && pos <= BOX2_MOVE_BOXLIST_INPUT_BOX_ROW_LAST) {
            Box2Obj_ShowBoxNameFrame(syswk, pos - BOX2_MOVE_BOXLIST_INPUT_BOX_ROW_FIRST, TRUE);
        } else {
            Box2Obj_ShowBoxNameFrame(syswk, 0, FALSE);
        }
        Box2Obj_PlaceTrayHighlight(syswk);
        vf->cnt = 0;
        return FALSE;
    }
    vf->cnt++;
    Box2Obj_ScrollBoxListY(syswk, -vf->cnt);
    return TRUE;
}

BOOL Box2Main_VFunctionBoxListScrollPrevious(Box2SystemWork *syswk) {
    Box2IrqWork *vf = &syswk->app->vfunk;
    u8 pos;

    if (vf->cnt == 5) {
        pos = CursorMove_GetPosition(syswk->app->cursorMove);
        if (pos >= BOX2_MOVE_BOXLIST_INPUT_BOX_ROW_FIRST && pos <= BOX2_MOVE_BOXLIST_INPUT_BOX_ROW_LAST) {
            Box2Obj_ShowBoxNameFrame(syswk, pos - BOX2_MOVE_BOXLIST_INPUT_BOX_ROW_FIRST, TRUE);
        } else {
            Box2Obj_ShowBoxNameFrame(syswk, 0, FALSE);
        }
        Box2Obj_PlaceTrayHighlight(syswk);
        vf->cnt = 0;
        return FALSE;
    }
    vf->cnt++;
    Box2Obj_ScrollBoxListY(syswk, vf->cnt);
    return TRUE;
}

BOOL Box2Main_VFunctionBoxJumpScrollNext(Box2SystemWork *syswk) {
    Box2IrqWork *vf = &syswk->app->vfunk;
    u8 pos;

    if (vf->cnt == 5) {
        pos = CursorMove_GetPosition(syswk->app->cursorMove);
        if (pos >= BOX2_BOX_JUMP_INPUT_BOX_ROW_FIRST && pos <= BOX2_BOX_JUMP_INPUT_BOX_ROW_LAST) {
            Box2Obj_ShowBoxNameFrame(syswk, pos - BOX2_BOX_JUMP_INPUT_BOX_ROW_FIRST, TRUE);
        } else {
            Box2Obj_ShowBoxNameFrame(syswk, 0, FALSE);
        }
        Box2Obj_PlaceTrayHighlight(syswk);
        vf->cnt = 0;
        return FALSE;
    }
    vf->cnt++;
    Box2Obj_ScrollBoxListY(syswk, -vf->cnt);
    return TRUE;
}

BOOL Box2Main_VFunctionBoxJumpScrollPrevious(Box2SystemWork *syswk) {
    Box2IrqWork *vf = &syswk->app->vfunk;
    u8 pos;

    if (vf->cnt == 5) {
        pos = CursorMove_GetPosition(syswk->app->cursorMove);
        if (pos >= BOX2_BOX_JUMP_INPUT_BOX_ROW_FIRST && pos <= BOX2_BOX_JUMP_INPUT_BOX_ROW_LAST) {
            Box2Obj_ShowBoxNameFrame(syswk, pos - BOX2_BOX_JUMP_INPUT_BOX_ROW_FIRST, TRUE);
        } else {
            Box2Obj_ShowBoxNameFrame(syswk, 0, FALSE);
        }
        Box2Obj_PlaceTrayHighlight(syswk);
        vf->cnt = 0;
        return FALSE;
    }
    vf->cnt++;
    Box2Obj_ScrollBoxListY(syswk, vf->cnt);
    return TRUE;
}

// Moves a range of Pokémon held by touch
BOOL Box2Main_VFunctionRangeMoveTouch(Box2SystemWork *syswk) {
    Box2IrqWork *vf = &syswk->app->vfunk;
    BOOL frameMove;
    BOOL frameMove2;
    u32 x, y;
    u32 pos;
    u32 res;
    BOOL dir;

    if (BGWindowFrame_IsMoving(syswk->app->bgWindowFrame, BOX2_FRAME_PARTY) == TRUE) {
        frameMove = Box2Main_VFunctionPartyFrameMove(syswk);
    } else {
        frameMove = FALSE;
    }
    frameMove2 = Box2Frame_MenuMoveStep(syswk->app->bgWindowFrame);

    switch (vf->seq) {
    case BOX2_POKEMON_DRAG_CLOSE_MENU:
        if (GFL_HIDIsTouchHeld() == TRUE) {
            Box2Frame_SlideMenuOut(syswk->app->bgWindowFrame);
        }
        vf->seq = BOX2_POKEMON_DRAG_HELD;
        break;
    case BOX2_POKEMON_DRAG_HELD:
        if (GFL_HIDGetTouchHeldPoint(&x, &y) == FALSE) {
            pos = BOX2_GET_NONE;
            if (Box2Frame_IsPartyAtRight(syswk->app->bgWindowFrame) == TRUE) {
                pos = PartyPokemonPutAreaCheck(syswk->app->tpx, syswk->app->tpy, sPartyPokemonDropAreasRight);
            }
            if (pos == BOX2_GET_NONE) {
                pos = TrayPokemonPutAreaCheck(syswk->app->tpx, syswk->app->tpy);
            }
            if (syswk->param->mode == BOX2_MODE_BATTLE_BOX && syswk->param->battleBoxLocked == 1) {
                pos = BOX2_GET_NONE;
                syswk->app->moveErr = BOX2_MOVE_ERR_BATTLE_BOX_LOCKED;
            }
            if (PokemonIconMoveDataMake(syswk, syswk->pos, pos) == FALSE) {
                pos = BOX2_GET_NONE;
            }
            if (Box2Frame_IsMenuIn(syswk->app->bgWindowFrame) == FALSE) {
                Box2Obj_ShowPokemonOutline(syswk, FALSE);
            }
            if (pos != BOX2_GET_NONE) {
                syswk->pos = Box2Main_GetPokemonMoveDest(syswk, BOX2_BOXLIST_POSITION);
            }
            if (Box2Frame_IsPartyAtRight(syswk->app->bgWindowFrame) == FALSE && frameMove == FALSE) {
                Box2Frame_SlideMenuIn(syswk->app->bgWindowFrame);
            }
            if (pos == BOX2_GET_NONE && syswk->tray != syswk->getTray) {
                dir = Box2Main_IsTrayScrollRight(syswk, syswk->tray, syswk->getTray);
                syswk->tray = syswk->getTray;
                Box2Obj_LoadTrayPokemonIcons(syswk, syswk->tray);
                Box2Main_WallPaperSet(syswk, Box2Main_GetWallPaperNumber(syswk, syswk->tray), dir);
                if (dir == FALSE) {
                    vf->seq = BOX2_POKEMON_DRAG_RETURN_SCROLL_LEFT;
                } else {
                    vf->seq = BOX2_POKEMON_DRAG_RETURN_SCROLL_RIGHT;
                }
            } else {
                vf->seq = BOX2_POKEMON_DRAG_PLACE_ICONS;
            }
            vf->cnt = 0;
            break;
        }
        if (vf->cnt != 0) {
            vf->cnt--;
        }
        if (frameMove == FALSE && frameMove2 == FALSE && Box2Frame_IsPartyAtRight(syswk->app->bgWindowFrame) == FALSE &&
            syswk->pos != Box2Ui_GetTrayPokemonAt(x, y)) {
            syswk->iconPositionMode = BOX2_ICON_POSITION_PARTY_RIGHT;
            Box2Frame_PutPartyRightBelow(syswk->app->bgWindowFrame);
            Box2Frame_SlidePartyUp(syswk->app->bgWindowFrame);
            Box2Obj_PutPartyIconsLeftBelow(syswk, TRUE);
            GFL_SoundSEPlay(SEQ_SE_SYS_42);
            Box2Ui_ChangeCursor(syswk, BOX2_CURSOR_MOVE_PARTY, syswk->pos);
            Box2Obj_SetButtons(syswk, BOX2_BUTTON_DISABLED, BOX2_BUTTON_HIDDEN, BOX2_BUTTON_DISABLED,
                               BOX2_BUTTON_DISABLED);
            syswk->app->oldCurPosition = syswk->pos;
            syswk->app->vfuncNextSequence = BOX2_SEQUENCE_ARRANGE_MOVE_END;
        }
        if (vf->cnt == 0) {
            res = Box2Ui_GetTrayArrowHeld();
            if (res == BOX2_TRAY_SCROLL_L) {
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
                Box2Main_ScrollTray(syswk, FALSE);
                vf->seq = BOX2_POKEMON_DRAG_SCROLL_LEFT;
            } else if (res == BOX2_TRAY_SCROLL_R) {
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
                Box2Main_ScrollTray(syswk, TRUE);
                vf->seq = BOX2_POKEMON_DRAG_SCROLL_RIGHT;
            }
        }
        PokemonIconRangeTouchMove(syswk, x, y);
        break;
    case BOX2_POKEMON_DRAG_RETURN_SCROLL_LEFT:
        if (Box2Main_VFunctionTrayScrollLeft(syswk) == FALSE) {
            vf->seq = BOX2_POKEMON_DRAG_PLACE_ICONS;
        }
        break;
    case BOX2_POKEMON_DRAG_RETURN_SCROLL_RIGHT:
        if (Box2Main_VFunctionTrayScrollRight(syswk) == FALSE) {
            vf->seq = BOX2_POKEMON_DRAG_PLACE_ICONS;
        }
        break;
    case BOX2_POKEMON_DRAG_PLACE_ICONS:
        if (Box2Main_VFunctionGetPokemonMove(syswk) == FALSE) {
            GFL_SoundSEPlay(SEQ_SE_SYS_40);
            vf->seq = BOX2_POKEMON_DRAG_WAIT_FRAMES;
        }
        break;
    case BOX2_POKEMON_DRAG_WAIT_FRAMES:
        if (frameMove == FALSE && frameMove2 == FALSE) {
            vf->seq = BOX2_POKEMON_DRAG_FINISH;
        }
        break;
    case BOX2_POKEMON_DRAG_SCROLL_LEFT:
        if (Box2Main_VFunctionTrayScrollLeft(syswk) == FALSE) {
            vf->cnt = 16;
            vf->seq = BOX2_POKEMON_DRAG_HELD;
        }
        if (GFL_HIDGetTouchHeldPoint(&x, &y) == TRUE) {
            PokemonIconRangeTouchMove(syswk, x, y);
        }
        break;
    case BOX2_POKEMON_DRAG_SCROLL_RIGHT:
        if (Box2Main_VFunctionTrayScrollRight(syswk) == FALSE) {
            vf->cnt = 16;
            vf->seq = BOX2_POKEMON_DRAG_HELD;
        }
        if (GFL_HIDGetTouchHeldPoint(&x, &y) == TRUE) {
            PokemonIconRangeTouchMove(syswk, x, y);
        }
        break;
    case BOX2_POKEMON_DRAG_FINISH:
        PokemonIconBufPositionChangeAll(syswk, vf->work);
        if (Box2Frame_IsBoxListIn(syswk->app->bgWindowFrame) == FALSE &&
            Box2Frame_IsPartyAtRight(syswk->app->bgWindowFrame) == FALSE) {
            Box2Obj_MoveOutlineToIcon(syswk->app, syswk->pos);
            Box2Obj_ShowPokemonOutline(syswk, TRUE);
        } else {
            Box2Obj_ShowPokemonOutline(syswk, FALSE);
            CursorMove_SetPosition(syswk->app->cursorMove, syswk->pos);
            Box2Ui_PlaceCursorActor(syswk, syswk->pos);
        }
        vf->seq = BOX2_POKEMON_DRAG_CLOSE_MENU;
        return FALSE;
    }
    return TRUE;
}

void Box2Main_ClearRangeFlags(Box2SystemWork *syswk) {
    MI_CpuFill8(syswk->app->rangeFlags, 0, sizeof(syswk->app->rangeFlags));
}

// Marks which positions of the picked range hold a Pokémon
void Box2Main_SetRangeFlags(Box2SystemWork *syswk) {
    int x, y;
    u32 width;

    Box2Main_ClearRangeFlags(syswk);
    width = Box2Main_GetRowWidth(syswk, syswk->pos);
    for (y = 0; y < syswk->app->rangeHeight; y++) {
        for (x = 0; x < syswk->app->rangeWidth; x++) {
            syswk->app->rangeFlags[y * width + x] = Box2Main_GetPokemonParam(
                syswk, x + (syswk->pos + y * width), syswk->getTray, PKM_PARAM_SPECIES_VALID, NULL);
        }
    }
}

u32 Box2Main_GetRangeCount(Box2AppWork *app) {
    int i;
    u32 count = 0;

    for (i = 0; i < BOX2_TRAY_POKEMON_MAX; i++) {
        if (app->rangeFlags[i] != 0) {
            count++;
        }
    }
    return count;
}

// Whether the picked range fits at pos of a tray, or of the party, around the Pokémon there
BOOL Box2Main_RangePutCheck(Box2SystemWork *syswk, u32 tray, int pos) {
    int x, y;
    u32 positionWidth;
    int count;
    u16 i;

    if (syswk->getTray == tray && syswk->pos == pos) {
        return TRUE;
    }
    positionWidth = Box2Main_GetRowWidth(syswk, syswk->pos);
    if (pos < BOX2_PARTY_POSITION) {
        for (y = 0; y < syswk->app->rangeHeight; y++) {
            for (x = 0; x < syswk->app->rangeWidth; x++) {
                if (syswk->app->rangeFlags[y * positionWidth + x] != 0) {
                    u32 slot;

                    if (pos / 6 + y >= 5 || pos % 6 + x >= 6) {
                        return FALSE;
                    }
                    slot = x + (pos + y * 6);
                    if (BoxSaveAccessor_GetPkmParam(syswk->param->boxes, tray, slot, PKM_PARAM_SPECIES_VALID, NULL) ==
                        1) {
                        u16 slot16;

                        if (syswk->pos >= BOX2_PARTY_POSITION) {
                            return FALSE;
                        }
                        if (syswk->tray != syswk->getTray) {
                            return FALSE;
                        }
                        slot16 = slot;
                        for (i = 0; i < syswk->app->rangeHeight; i++) {
                            if (slot16 >= syswk->pos + i * 6 &&
                                slot16 < syswk->app->rangeWidth + (syswk->pos + i * 6)) {
                                break;
                            }
                        }
                        if (i == syswk->app->rangeHeight) {
                            return FALSE;
                        }
                    }
                }
            }
        }
    } else {
        int n;

        count = PokemonParty_GetPkmCount(syswk->param->party);
        n = Box2Main_GetRangeCount(syswk->app);
        if (syswk->pos < BOX2_PARTY_POSITION && n > 6 - count) {
            return FALSE;
        }
        for (y = 0; y < syswk->app->rangeHeight; y++) {
            for (x = 0; x < syswk->app->rangeWidth; x++) {
                if (syswk->app->rangeFlags[y * positionWidth + x] != 0) {
                    if ((pos - BOX2_PARTY_POSITION) / 2 + y >= 3 || (pos - BOX2_PARTY_POSITION) % 2 + x >= 2) {
                        return FALSE;
                    }
                    if ((pos - BOX2_PARTY_POSITION) % 2 + x + ((pos - BOX2_PARTY_POSITION) / 2 + y) * 2 < count) {
                        u16 slot16;
                        u16 base;
                        u32 j;

                        if (syswk->pos < BOX2_PARTY_POSITION) {
                            return FALSE;
                        }
                        slot16 = x + (pos - BOX2_PARTY_POSITION + y * 2);
                        base = syswk->pos - BOX2_PARTY_POSITION;
                        for (j = 0; j < syswk->app->rangeHeight; j++) {
                            u32 start = base + j * 2;
                            if (slot16 >= start && slot16 < syswk->app->rangeWidth + start) {
                                break;
                            }
                        }
                        if (j == syswk->app->rangeHeight) {
                            return FALSE;
                        }
                    }
                }
            }
        }
    }
    return TRUE;
}

// Moves the picked range from one box to a position of the shown box
static void PokemonDataRangeMoveBox(Box2SystemWork *syswk, u32 getPosition, u32 putPosition) {
    BoxPkm *pkms[BOX2_TRAY_POKEMON_MAX];
    int x, y;
    int i;

    MI_CpuFill8(pkms, 0, sizeof(pkms));
    for (y = 0; y < syswk->app->rangeHeight; y++) {
        for (x = 0; x < syswk->app->rangeWidth; x++) {
            i = x + y * 6;
            if (syswk->app->rangeFlags[i] != 0) {
                pkms[i] = copyBoxedPkmToBuf(syswk->param->boxes, syswk->getTray, getPosition + i,
                                            HEAPID_TAIL(HEAPID_BOX2_APP));
                BoxSaveAccessor_ClearPkm(syswk->param->boxes, syswk->getTray, getPosition + i);
            }
        }
    }
    for (y = 0; y < syswk->app->rangeHeight; y++) {
        for (x = 0; x < syswk->app->rangeWidth; x++) {
            i = x + y * 6;
            if (syswk->app->rangeFlags[i] != 0) {
                BoxSaveAccessor_SetPkm(syswk->param->boxes, syswk->tray, putPosition + i, pkms[i]);
            }
        }
    }
    for (i = 0; i < BOX2_TRAY_POKEMON_MAX; i++) {
        if (pkms[i] != NULL) {
            BoxSaveAccessor_FreePkmCopy(pkms[i]);
        }
    }
}

// Whether a party Pokémon of the range picked from index holds mail
static BOOL Box2Main_RangeMailCheck(Box2SystemWork *syswk, u32 index) {
    u32 count = PokemonParty_GetPkmCount(syswk->param->party);
    u16 x, y;

    for (y = 0; y < syswk->app->rangeHeight; y++) {
        for (x = 0; x < syswk->app->rangeWidth; x++) {
            if (x + (index + y * 2) < count &&
                PML_ItemIsMail(PokemonParty_GetParam(PokemonParty_GetPkm(syswk->param->party, x + (index + y * 2)),
                                                     PKM_PARAM_ITEM, NULL)) == TRUE) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

// The width of the grid of a position: 6 in a tray, 2 in the party
u32 Box2Main_GetRowWidth(Box2SystemWork *syswk, u32 pos) {
    u32 width = 6;

    if (pos >= BOX2_PARTY_POSITION) {
        width = 2;
    }
    return width;
}

void Box2Main_UpdateRangeIconsTouch(Box2SystemWork *syswk) {
    if (syswk->moveMode == BOX2_MOVE_MODE_RANGE && syswk->pickState == BOX2_PICK_RANGE_HELD) {
        if (Box2Ui_IsTrayHeld() == TRUE) {
            Box2Obj_ShowRangeIcons(syswk, FALSE);
            return;
        }
        if (Box2Frame_IsPartyAtRight(syswk->app->bgWindowFrame) == TRUE && Box2Ui_IsPartyRightHeld() == TRUE) {
            Box2Obj_ShowRangeIcons(syswk, FALSE);
            return;
        }
        Box2Obj_ShowRangeIcons(syswk, TRUE);
    }
}

void Box2Main_UpdateRangeIconsPosition(Box2SystemWork *syswk, u32 pos) {
    if (syswk->moveMode == BOX2_MOVE_MODE_RANGE && syswk->pickState == BOX2_PICK_RANGE_HELD) {
        if (Box2Frame_IsPartyAtRight(syswk->app->bgWindowFrame) == TRUE) {
            if (pos < BOX2_BOXLIST_POSITION) {
                Box2Obj_ShowRangeIcons(syswk, FALSE);
            } else {
                Box2Obj_ShowRangeIcons(syswk, TRUE);
            }
        } else if (pos < BOX2_PARTY_POSITION) {
            Box2Obj_ShowRangeIcons(syswk, FALSE);
        } else {
            Box2Obj_ShowRangeIcons(syswk, TRUE);
        }
    }
}
