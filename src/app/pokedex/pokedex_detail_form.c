// The ROM names this file zukan_detail_form.c.
#include "types.h"
#include "app/pokedex/pokedex_detail.h"
#include "constants/arc.h"
#include "constants/pokemon.h"
#include "constants/sound.h"
#include "constants/species.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nnsys/g2d.h"
#include "pml/pml_multi_cell_sprite.h"
#include "pml/pml_pokemon_graphic.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_pokemon_personal.h"
#include "pml/pml_species_names.h"
#include "system/game/game_data.h"
#include "system/save_data/save_data_pokedex.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"
#include "text/system/pokedex_detail.h"

// The detail screen's forms page, pokedex_detail_form.c, zukan_detail_form.c by the ROM's own string: the Pokémon's
// sprite on the top screen in each sex, color and form that the Pokédex has seen, one at a time or two side by side to
// compare them, with its icon, the names of the forms shown and a slider to pick the second one on the touch screen.
// The one in front is the one that the Pokédex shows of the species

enum {
    FORM_SEQUENCE_INIT,
    FORM_SEQUENCE_FADE_IN,
    FORM_SEQUENCE_WAIT_BLEND,
    FORM_SEQUENCE_START_PALFADE,
    FORM_SEQUENCE_WAIT_FADE_IN,
    FORM_SEQUENCE_MAIN,
    FORM_SEQUENCE_FADE_OUT_POKEMON,
    FORM_SEQUENCE_WAIT_FADE_OUT,
    FORM_SEQUENCE_FADE_OUT,
    FORM_SEQUENCE_EXIT,
};

// How the page ends
enum {
    FORM_EXIT_NONE,
    FORM_EXIT_PAGE,
    FORM_EXIT_SCREEN,
};

// The page shows one entry, or the one in front and a second one side by side. The arrows slide to the next or
// previous entry, and A or a touch of the top screen opens the comparison, where the form button brings the second
// one to the front
enum {
    FORM_MODE_SINGLE,
    FORM_MODE_SLIDE,
    FORM_MODE_OPEN,
    FORM_MODE_OPENED,
    FORM_MODE_COMPARE,
    FORM_MODE_SELECT,
    FORM_MODE_CLOSE,
    FORM_MODE_CLOSED,
};

// The sprites: the front and back of the entry in front, and of the second one
enum {
    SPRITE_CUR_FRONT,
    SPRITE_CUR_BACK,
    SPRITE_NEXT_FRONT,
    SPRITE_NEXT_BACK,
    SPRITE_COUNT,
    SPRITE_NONE = SPRITE_COUNT,
};

// Where a sprite stands: alone in the middle, off the screen to the left or right while it slides in, or on the left
// or right side of the comparison
enum {
    POSITION_CENTER,
    POSITION_LEFT_OUT,
    POSITION_RIGHT_OUT,
    POSITION_LEFT,
    POSITION_RIGHT,
    POSITION_COUNT,
};

// The places of PokedexDetailForm_GetPlacePosition
enum {
    PLACE_SINGLE,
    PLACE_LEFT,
    PLACE_RIGHT,
};

// The sprite's animation plays twice when it is started
#define ANIM_LOOPS 2

// The name of an entry: the species', the sex's or the form's
enum {
    ENTRY_NAME_SPECIES,
    ENTRY_NAME_SEX,
    ENTRY_NAME_FORM,
};

enum {
    ENTRY_COLOR_NONE,
    ENTRY_COLOR_NORMAL,
    ENTRY_COLOR_RARE,
};

// The lines of an entry's text: its name alone in the middle of the window, or its name above its color. A type of
// its own, so that MWCC keeps the color's line as a variable and narrows it at the call
// The pixel rows of the entry's text lines
typedef enum {
    ENTRY_LINE_TOP = 1,
    ENTRY_LINE_MIDDLE = 9,
    ENTRY_LINE_BOTTOM = 17,
} EntryLine;

#define ENTRY_MAX 64

// The text: the species' name, the counts of forms and of shiny colors, their labels, and the names of the two
// entries shown
enum {
    WINDOW_NAME,
    WINDOW_COUNTS,
    WINDOW_LABELS,
    WINDOW_CUR,
    WINDOW_NEXT,
    WINDOW_COUNT,
};

enum {
    STRING_BUFFER_FORM_COUNT,
    STRING_BUFFER_RARE_COUNT,
    STRING_BUFFER_SPECIES,
    STRING_BUFFER_MALE,
    STRING_BUFFER_FEMALE,
    STRING_BUFFER_RARE,
    STRING_BUFFER_COUNT,
};

// The slider's bar and knob, and the color marks of the two entries shown
enum {
    ACTOR_SLIDER_BAR,
    ACTOR_SLIDER_KNOB,
    ACTOR_COLOR_CUR,
    ACTOR_COLOR_NEXT,
    ACTOR_COUNT,
};

// The buttons on the touch screen: turn the Pokémon around, play its animation, and the arrows to the previous and
// next entry. PokedexDetailForm_GetButtonInput also returns BUTTON_NONE, or BUTTON_BUSY while one plays its animation
typedef enum {
    BUTTON_TURN,
    BUTTON_PLAY,
    BUTTON_ARROW_L,
    BUTTON_ARROW_R,
    BUTTON_COUNT,
    BUTTON_NONE = 5,
    BUTTON_BUSY,
} FormButton;

// Whether a color mark is shown, a type of its own, so that MWCC keeps the first one's constant in a register
typedef enum {
    MARK_HIDDEN,
    MARK_SHOWN,
} MarkState;

enum {
    BUTTON_STATE_NONE,
    BUTTON_STATE_PUSHED,
    BUTTON_STATE_ANIMATING,
    BUTTON_STATE_DONE,
};

// The slider spans 65 pixels from x 156, with its knob at y 48
#define SLIDER_X 156
#define SLIDER_WIDTH 65
#define SLIDER_KNOB_Y 48

// The time that the form button's move takes, half a turn of the sine
#define SELECT_TIME 0x8000
#define SELECT_STEP 0x400

// The slide to the next entry: none, moving, and in place
enum {
    FORM_SLIDE_NONE,
    FORM_SLIDE_MOVING,
    FORM_SLIDE_DONE,
};
// The sex that a sprite position is for, if it is for any
#define SPRITE_SEX_ANY 3

typedef struct PokedexDetailFormWork PokedexDetailFormWork;

typedef struct {
    u32 species;
    u32 form;
    // 3 for any sex
    u32 sex;
    u32 rare;
    u32 egg;
    BOOL back;
    u32 personality;
    PokedexDetailFormPosition pos[POSITION_COUNT];
} SpritePositions;

// The data of a sprite's animation callback, which stops it after ANIM_LOOPS loops
typedef struct {
    int sprite;
    PokedexDetailFormWork *work;
    u8 loops;
    BOOL stop;
} SpriteAnim;

typedef struct {
    MultiCellSprite *multiCellSprite;
    SpriteAnim *anim;
    PokedexDetailFormPosition pos[POSITION_COUNT];
} Sprite;

typedef struct {
    // ENTRY_NAME_*
    int name;
    // ENTRY_COLOR_*
    int color;
    // The sex's message, or the form
    u16 value;
    u8 sex;
    u8 rare;
    u16 form;
} FormEntry;

typedef struct {
    s16 x;
    s16 y;
    // POKEDEX_DETAIL_FORM_RES_*
    u32 chars;
    u32 palette;
    u32 cellAnims;
    // The area that is touched
    u8 rectX;
    u8 rectY;
    u8 rectWidth;
    u8 rectHeight;
    u8 activeAnim;
    u8 pushedAnim;
    u32 key;
    u32 se;
    int state;
    CellActor *actor;
} PokedexDetailFormButton;

struct PokedexDetailFormWork {
    CellActorUnit *unit;
    Font *font;
    MultiCellSpriteSystem *multiCellSpriteSystem;
    Sprite sprites[SPRITE_COUNT];
    void *tcbBuffer;
    TCBManager *tcbManager;
    // Whether the front sprites are shown, or the back ones
    BOOL front;
    // The icon of the entry in front, two to switch between
    ArcTool *iconArc;
    u32 iconChars[2];
    u32 iconPalette;
    u32 iconCellAnims;
    CellActor *iconActors[2];
    int icon;
    // Every sex, color and form of the species that the Pokédex has seen, the count of their names and of shiny
    // ones, the entry in front and the second one
    FormEntry entries[ENTRY_MAX];
    u16 count;
    u16 nameCount;
    u16 rareCount;
    u16 cur;
    u16 next;
    BmpWindow *windows[WINDOW_COUNT];
    BOOL flushPending[WINDOW_COUNT];
    PrintQueue *printQueues[WINDOW_COUNT];
    MessageData *messageData;
    u16 *formNameTable;
    MessageData *formMessageData;
    StringBuf *strbufs[STRING_BUFFER_COUNT];
    u32 bgChars;
    PokedexDetailBackground *backgroundMain;
    PokedexDetailBackground *backgroundSub;
    u32 resources[POKEDEX_DETAIL_FORM_RESOURCE_COUNT];
    CellActor *actors[ACTOR_COUNT];
    PokedexDetailFormButton buttons[BUTTON_COUNT];
    // The BUTTON_* playing its animation, or BUTTON_NONE
    int pushed;
    // Whether the slider's knob jumps to the second entry's place, and whether it is held
    BOOL sliderSnap;
    BOOL dragging;
    TCB *vblankTcb;
    PokedexDetailBlend *blendMain;
    PokedexDetailBlend *blendSub;
    PokedexDetailPaletteFade *paletteFade;
    int exit;
    BOOL inputEnabled;
    int mode;
    // The form button's move of the second entry to the front
    BOOL selectMoving;
    int selectTime;
    // The slide to the next entry: 1 while it slides, 2 once it is in place
    int slide;
    BOOL slideFromRight;
    // Whether the entry in front and the second one have reached their places as the comparison opens or closes
    BOOL currentInPlace;
    BOOL nextInPlace;
    // Whether the slider is checked after the second entry has changed, outside the comparison's own input
    BOOL sliderActive;
    // The touch bar is unlocked once both the form button's animation and the move have ended
    BOOL selectPending;
    BOOL selectMoved;
    BOOL selectButtonDone;
};

static BOOL PokedexDetailForm_Init(PokedexDetailProcSystem *sys, int *seq, void *param_, void *work,
                                   PokedexDetailCommon *common);
static BOOL PokedexDetailForm_Exit(PokedexDetailProcSystem *sys, int *seq, void *param, void *work,
                                   PokedexDetailCommon *common);
static BOOL PokedexDetailForm_Main(PokedexDetailProcSystem *sys, int *seq, void *param, void *work,
                                   PokedexDetailCommon *common);
static void PokedexDetailForm_Command(PokedexDetailProcSystem *sys, int *seq, void *param, void *work,
                                      PokedexDetailCommon *common, int command);
static void PokedexDetailForm_Draw(PokedexDetailProcSystem *sys, int *seq, void *param, void *work,
                                   PokedexDetailCommon *common);
static void PokedexDetailForm_VBlank(TCB *tcb, void *data);
static void PokedexDetailForm_GetEntryText(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                           PokedexDetailCommon *common, StringBuf **name, StringBuf **color,
                                           BOOL *freeName, BOOL *freeColor, u16 index);
static void PokedexDetailForm_CreateText(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                         PokedexDetailCommon *common);
static void PokedexDetailForm_FreeText(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                       PokedexDetailCommon *common);
static void PokedexDetailForm_CreatePrintQueues(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                                PokedexDetailCommon *common);
static void PokedexDetailForm_FreePrintQueues(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                              PokedexDetailCommon *common);
static void PokedexDetailForm_UpdateText(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                         PokedexDetailCommon *common);
static void PokedexDetailForm_FlushWindow(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                          PokedexDetailCommon *common, u8 window);
static void PokedexDetailForm_PrintName(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                        PokedexDetailCommon *common);
static void PokedexDetailForm_PrintEntry(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                         PokedexDetailCommon *common, u8 window, PrintQueue *printQueue,
                                         BmpWindow *bmpWindow, BOOL *flushPending, u16 index);
static void PokedexDetailForm_PrintCur(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                       PokedexDetailCommon *common);
static void PokedexDetailForm_PrintNext(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                        PokedexDetailCommon *common);
static void PokedexDetailForm_ScrollNextBG(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                           PokedexDetailCommon *common);
static void PokedexDetailForm_CreateMultiCellSprite(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                                    PokedexDetailCommon *common);
static void PokedexDetailForm_FreeMultiCellSprite(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                                  PokedexDetailCommon *common);
static MultiCellSprite *PokedexDetailForm_AddMultiCellSprite(MultiCellSpriteSystem *system, u32 species, u32 form,
                                                             u32 sex, u32 rare, u32 egg, u32 back, u32 personality);
static void PokedexDetailForm_RemoveMultiCellSprite(MultiCellSpriteSystem *system, MultiCellSprite *multiCellSprite);
static void PokedexDetailForm_SetShadow(MultiCellSprite *multiCellSprite);
static void PokedexDetailForm_GetBesidePosition(MultiCellSprite *multiCellSprite, VecFx32 *pos);
static void PokedexDetailForm_CreateSprite(Sprite *sprite, HeapID heapId, MultiCellSpriteSystem *system, u32 species,
                                           u32 form, u32 sex, u32 rare, u32 egg, u32 back, u32 personality);
static void PokedexDetailForm_FreeSprite(Sprite *sprite, MultiCellSpriteSystem *system);
static void PokedexDetailForm_InitSpriteAnim(SpriteAnim *anim, int sprite, PokedexDetailFormWork *work);
static void PokedexDetailForm_PlaySpriteAnim(Sprite *sprite);
static void PokedexDetailForm_StopSpriteAnim(Sprite *sprite);
static void PokedexDetailForm_UpdateSprite(Sprite *sprite);
static void PokedexDetailForm_SpriteAnimEnd(u32 param, fx32 frame);
static void PokedexDetailForm_Turn(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                   PokedexDetailCommon *common);
static void PokedexDetailForm_LoadIconResources(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                                PokedexDetailCommon *common);
static void PokedexDetailForm_FreeIconResources(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                                PokedexDetailCommon *common);
static CellActor *PokedexDetailForm_CreateIcon(ArcTool *arc, u32 *chars, u32 palette, u32 cellAnims,
                                               CellActorUnit *unit, HeapID heapId, u32 species, u32 form, u32 sex,
                                               BOOL egg);
static void PokedexDetailForm_FreeIcon(u32 chars, CellActor *actor);
static void PokedexDetailForm_GatherEntries(PokedexDetailFormParam *param, PokedexDetailCommon *common,
                                            FormEntry *entries, u16 *count, u16 *nameCount, u16 *rareCount, u16 *cur,
                                            u16 *next);
static void PokedexDetailForm_LoadEntries(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                          PokedexDetailCommon *common);
static void PokedexDetailForm_CreateSprites(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                            PokedexDetailCommon *common, int frontSprite, int backSprite, int place,
                                            u16 index);
static void PokedexDetailForm_CreateCurIcon(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                            PokedexDetailCommon *common, u16 index);
static void PokedexDetailForm_ChangePokemon(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                            PokedexDetailCommon *common);
static void PokedexDetailForm_LoadTurnedSprites(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                                PokedexDetailCommon *common);
static void PokedexDetailForm_LoadAllSprites(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                             PokedexDetailCommon *common);
static void PokedexDetailForm_ChangeNext(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                         PokedexDetailCommon *common);
static void PokedexDetailForm_ChangeIcon(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                         PokedexDetailCommon *common);
static void PokedexDetailForm_CheckInput(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                         PokedexDetailCommon *common);
static void PokedexDetailForm_SetMode(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                      PokedexDetailCommon *common, int mode);
static void PokedexDetailForm_CreateActors(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                           PokedexDetailCommon *common);
static void PokedexDetailForm_FreeActors(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                         PokedexDetailCommon *common);
static FormButton PokedexDetailForm_GetButtonInput(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                                   PokedexDetailCommon *common);
static void PokedexDetailForm_UpdateArrows(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                           PokedexDetailCommon *common);
static void PokedexDetailForm_UpdateButtons(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                            PokedexDetailCommon *common);
static void PokedexDetailForm_UpdateColorMarks(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                               PokedexDetailCommon *common);
static void PokedexDetailForm_UpdateSlider(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                           PokedexDetailCommon *common);
static void PokedexDetailForm_CheckSlider(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                          PokedexDetailCommon *common);
static BOOL PokedexDetailForm_DragSlider(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                         PokedexDetailCommon *common);
static BOOL PokedexDetailForm_SnapSlider(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                         PokedexDetailCommon *common);
static void PokedexDetailForm_GetSliderSpan(u16 count, u16 index, u8 *start, u8 *center, u8 *end);
static u16 PokedexDetailForm_GetSliderIndex(u16 count, u8 x);
static u16 PokedexDetailForm_GetSliderPosition(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                               PokedexDetailCommon *common, u16 cur, u16 next);
static u16 PokedexDetailForm_GetSliderEntry(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                            PokedexDetailCommon *common, u16 cur, u16 pos);
static void PokedexDetailForm_UpdateSelect(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                           PokedexDetailCommon *common);
static void PokedexDetailForm_StepNext(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                       PokedexDetailCommon *common);
static void PokedexDetailForm_PlaceNext(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                        PokedexDetailCommon *common);
static void PokedexDetailForm_UpdateSlide(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                          PokedexDetailCommon *common);
static void PokedexDetailForm_UpdateOpenClose(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                              PokedexDetailCommon *common);
static void PokedexDetailForm_LoadNext(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                       PokedexDetailCommon *common);
static void PokedexDetailForm_SwapCurNext(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                          PokedexDetailCommon *common);
static void PokedexDetailForm_SetActorsOpaque(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                              PokedexDetailCommon *common);
static void PokedexDetailForm_SetActorsBlended(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                               PokedexDetailCommon *common);
static void PokedexDetailForm_InitSpritePositions(PokedexDetailFormPosition *pos, u32 species, u32 form, u32 sex,
                                                  u32 rare, u32 egg, u32 back, u32 personality);
static void PokedexDetailForm_GetSpritePosition(Sprite *sprite, int pos, VecFx32 *out);
static void PokedexDetailForm_GetPlacePosition(Sprite *sprite, int place, VecFx32 *out);
static void PokedexDetailForm_GetSpritePositionF32(Sprite *sprite, int pos, PokedexDetailFormPosition *out);

// Sprite positions, of which the code only uses the last: the offset from a sprite of the one beside it in the
// comparison
static VecFx32 sPokedexDetailFormOffsets[3] = {
    { 0, FX32_CONST(-13.9), 0 },
    { FX32_CONST(-16), FX32_CONST(-13.9), 0 },
    { FX32_CONST(32), 0, 0 },
};

// The sprites whose drawing is off center
static const SpritePositions sPokedexDetailFormSpritePositions[] = {
    { SPECIES_UNOWN,
      17,
      3,
      0,
      0,
      TRUE,
      0,
      { { -0.2f, -13.9f, 0.0f },
        { -64.2f, -13.9f, 0.0f },
        { 63.8f, -13.9f, 0.0f },
        { -16.2f, -13.9f, 0.0f },
        { 15.8f, -13.9f, 0.0f } } },
    { SPECIES_MILOTIC,
      0,
      3,
      0,
      0,
      TRUE,
      0,
      { { -0.02f, -13.9f, 0.0f },
        { -64.02f, -13.9f, 0.0f },
        { 63.98f, -13.9f, 0.0f },
        { -16.11f, -13.9f, 0.0f },
        { 15.89f, -13.9f, 0.0f } } },
    { SPECIES_KARRABLAST,
      0,
      3,
      0,
      0,
      TRUE,
      0,
      { { 0.0f, -13.7f, 0.0f },
        { -64.0f, -13.7f, 0.0f },
        { 64.0f, -13.7f, 0.0f },
        { -16.4f, -13.7f, 0.0f },
        { 15.9f, -13.7f, 0.0f } } },
    { SPECIES_THROH,
      0,
      3,
      0,
      0,
      FALSE,
      0,
      { { 0.1f, -13.9f, 0.0f },
        { -63.9f, -13.9f, 0.0f },
        { 64.1f, -13.9f, 0.0f },
        { -16.0f, -13.9f, 0.0f },
        { 16.0f, -13.9f, 0.0f } } },
    { SPECIES_OSHAWOTT,
      0,
      3,
      0,
      0,
      TRUE,
      0,
      { { -0.3f, -13.9f, 0.0f },
        { -64.3f, -13.9f, 0.0f },
        { 63.7f, -13.9f, 0.0f },
        { -16.3f, -13.9f, 0.0f },
        { 15.7f, -13.9f, 0.0f } } },
    { SPECIES_AXEW,
      0,
      3,
      0,
      0,
      FALSE,
      0,
      { { -0.3f, -13.9f, 0.0f },
        { -64.3f, -13.9f, 0.0f },
        { 63.7f, -13.9f, 0.0f },
        { -15.7f, -13.9f, 0.0f },
        { 16.0f, -13.9f, 0.0f } } },
    { SPECIES_AXEW,
      0,
      3,
      0,
      0,
      TRUE,
      0,
      { { 0.0f, -13.8f, 0.0f },
        { -64.0f, -13.8f, 0.0f },
        { 64.0f, -13.8f, 0.0f },
        { -16.0f, -13.8f, 0.0f },
        { 16.0f, -13.8f, 0.0f } } },
    { SPECIES_HEATMOR,
      0,
      3,
      0,
      0,
      TRUE,
      0,
      { { 0.0f, -13.8f, 0.0f },
        { -64.0f, -13.8f, 0.0f },
        { 64.0f, -13.8f, 0.0f },
        { -16.0f, -13.8f, 0.0f },
        { 16.0f, -13.8f, 0.0f } } },
    { SPECIES_SEEL,
      0,
      3,
      0,
      0,
      TRUE,
      0,
      { { -0.2f, -13.9f, 0.0f },
        { -64.2f, -13.9f, 0.0f },
        { 63.8f, -13.9f, 0.0f },
        { -16.4f, -13.9f, 0.0f },
        { 15.9f, -13.9f, 0.0f } } },
    { SPECIES_BALTOY,
      0,
      3,
      0,
      0,
      FALSE,
      0,
      { { 0.0f, -13.8f, 0.0f },
        { -64.0f, -13.8f, 0.0f },
        { 64.0f, -13.8f, 0.0f },
        { -16.0f, -13.8f, 0.0f },
        { 16.0f, -13.8f, 0.0f } } },
    { SPECIES_MAWILE,
      0,
      3,
      0,
      0,
      TRUE,
      0,
      { { 0.0f, -13.8f, 0.0f },
        { -64.0f, -13.8f, 0.0f },
        { 64.0f, -13.8f, 0.0f },
        { -16.0f, -13.8f, 0.0f },
        { 16.0f, -13.8f, 0.0f } } },
    { SPECIES_PONYTA,
      0,
      3,
      0,
      0,
      FALSE,
      0,
      { { 0.13f, -13.9f, 0.0f },
        { -63.87f, -13.9f, 0.0f },
        { 64.13f, -13.9f, 0.0f },
        { -16.0f, -13.9f, 0.0f },
        { 16.01f, -13.9f, 0.0f } } },
    { SPECIES_HORSEA,
      0,
      3,
      0,
      0,
      FALSE,
      0,
      { { 0.0f, -13.9f, 0.0f },
        { -64.0f, -13.9f, 0.0f },
        { 64.0f, -13.9f, 0.0f },
        { -16.0f, -13.9f, 0.0f },
        { 16.02f, -13.9f, 0.0f } } },
    { SPECIES_MAGBY,
      0,
      3,
      0,
      0,
      FALSE,
      0,
      { { 0.07f, -13.9f, 0.0f },
        { -63.3f, -13.9f, 0.0f },
        { 64.7f, -13.9f, 0.0f },
        { -16.07f, -13.9f, 0.0f },
        { 16.22f, -13.9f, 0.0f } } },
    { SPECIES_RIOLU,
      0,
      3,
      0,
      0,
      FALSE,
      0,
      { { 0.0f, -13.92f, 0.0f },
        { -64.0f, -13.92f, 0.0f },
        { 64.0f, -13.92f, 0.0f },
        { -16.0f, -13.92f, 0.0f },
        { 16.0f, -13.92f, 0.0f } } },
};

const PokedexDetailProcFuncs POKEDEX_DETAIL_FORM_PROC_FUNCS = {
    PokedexDetailForm_Init,    PokedexDetailForm_Main, PokedexDetailForm_Exit,
    PokedexDetailForm_Command, PokedexDetailForm_Draw,
};

void PokedexDetailForm_InitParam(PokedexDetailFormParam *param, HeapID heapId) {
    param->heapId = heapId;
}

static BOOL PokedexDetailForm_Init(PokedexDetailProcSystem *sys, int *seq, void *param_, void *data,
                                   PokedexDetailCommon *common) {
    PokedexDetailFormParam *param = param_;
    PokedexDetailFormWork *work = PokedexDetailProcSystem_AllocWork(sys, sizeof(PokedexDetailFormWork), param->heapId);
    u8 i;

    MI_CpuFill8(work, 0, sizeof(PokedexDetailFormWork));
    work->unit = PokedexDetailGraphic_GetCellActorUnit(PokedexDetailCommon_GetGraphic(common));
    work->font = PokedexDetailCommon_GetFont(common);
    for (i = 0; i < SPRITE_COUNT; i++) {
        work->sprites[i].multiCellSprite = NULL;
        work->sprites[i].anim = NULL;
    }
    for (i = 0; i < 2; i++) {
        work->iconActors[i] = NULL;
    }
    work->icon = 0;
    work->front = TRUE;
    work->vblankTcb = GFL_VBlankTCBAdd(PokedexDetailForm_VBlank, work, 1);
    PokedexDetailForm_CreatePrintQueues(param, work, common);
    work->blendMain = PokedexDetailBlend_Create(param->heapId);
    work->blendSub = PokedexDetailBlend_Create(param->heapId);
    PokedexDetailBlend_InitPlanes(work->blendMain);
    PokedexDetailBlend_InitPlanes(work->blendSub);
    PokedexDetailBlend_SetOut(0, work->blendMain);
    PokedexDetailBlend_SetOut(1, work->blendSub);
    work->paletteFade = PokedexDetailPaletteFade_Create(param->heapId);
    work->exit = FORM_EXIT_NONE;
    work->inputEnabled = TRUE;
    work->mode = FORM_MODE_SINGLE;
    work->sliderActive = FALSE;
    work->selectPending = FALSE;
    work->selectMoved = TRUE;
    work->selectButtonDone = TRUE;
    return TRUE;
}

static BOOL PokedexDetailForm_Exit(PokedexDetailProcSystem *sys, int *seq, void *param_, void *data,
                                   PokedexDetailCommon *common) {
    PokedexDetailFormParam *param = param_;
    PokedexDetailFormWork *work = data;
    PokedexDetailTouchbar *touchbar = PokedexDetailCommon_GetTouchbar(common);
    u8 i;

    PokedexDetailBackground_Free(work->backgroundSub);
    PokedexDetailBackground_Free(work->backgroundMain);
    PokedexDetail_FreeBG(7, work->bgChars);
    PokedexDetailForm_FreeActors(param, work, common);
    for (i = 0; i < 2; i++) {
        if (work->iconActors[i] != NULL) {
            PokedexDetailForm_FreeIcon(work->iconChars[i], work->iconActors[i]);
        }
        work->iconActors[i] = NULL;
    }
    PokedexDetailForm_FreeIconResources(param, work, common);
    PokedexDetailForm_FreeText(param, work, common);
    PokedexDetailTouchbar_SetBGPriority(touchbar, 0);
    PokedexDetailPaletteFade_Free(work->paletteFade);
    PokedexDetailBlend_Free(work->blendSub);
    PokedexDetailBlend_Free(work->blendMain);
    PokedexDetailForm_FreePrintQueues(param, work, common);
    GFL_TCBRemove(work->vblankTcb);
    PokedexDetailProcSystem_FreeWork(sys);
    return TRUE;
}

static BOOL PokedexDetailForm_Main(PokedexDetailProcSystem *sys, int *seq, void *param_, void *data,
                                   PokedexDetailCommon *common) {
    PokedexDetailFormParam *param = param_;
    PokedexDetailFormWork *work = data;
    PokedexDetailGraphic *graphic = PokedexDetailCommon_GetGraphic(common);
    PokedexDetailTouchbar *touchbar = PokedexDetailCommon_GetTouchbar(common);
    PokedexDetailHeadbar *headbar = PokedexDetailCommon_GetHeadbar(common);

    switch (*seq) {
    case FORM_SEQUENCE_INIT: {
        u8 bg;

        *seq = FORM_SEQUENCE_FADE_IN;
        for (bg = 0; bg <= 7; bg++) {
            if (bg != 1 && bg != 5) {
                GFL_BGSystemMoveBG(bg, BG_MOVE_SET_X, 0);
                GFL_BGSystemMoveBG(bg, BG_MOVE_SET_Y, 0);
                GFL_BGSystemClearBG(bg);
            }
        }
        GFL_BGSystemSetBGPriority(0, 0);
        GFL_BGSystemSetBGPriority(2, 2);
        GFL_BGSystemSetBGPriority(3, 3);
        GFL_BGSystemSetBGPriority(6, 1);
        GFL_BGSystemSetBGPriority(4, 3);
        GFL_BGSystemSetBGPriority(7, 2);
        PokedexDetailTouchbar_SetBGPriority(touchbar, 2);
        GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BG0_AS_3D);
        PokedexDetailGraphic_Create3D(graphic, param->heapId);
        PokedexDetailForm_CreateMultiCellSprite(param, work, common);
        PokedexDetailForm_CreateText(param, work, common);
        PokedexDetailForm_CreateActors(param, work, common);
        PokedexDetailForm_LoadEntries(param, work, common);
        PokedexDetailForm_LoadIconResources(param, work, common);
        PokedexDetailForm_ChangePokemon(param, work, common);
        CellActor_SetObjMode(work->iconActors[work->icon], 1);
        MultiCellSprite_Hide(work->sprites[SPRITE_CUR_FRONT].multiCellSprite);
        MultiCellSprite_StartFade(work->sprites[SPRITE_CUR_FRONT].multiCellSprite, 16, 16, 0, 0);
        if (work->sprites[SPRITE_NEXT_FRONT].multiCellSprite != NULL) {
            MultiCellSprite_Hide(work->sprites[SPRITE_NEXT_FRONT].multiCellSprite);
            MultiCellSprite_StartFade(work->sprites[SPRITE_NEXT_FRONT].multiCellSprite, 16, 16, 0, 0);
        }
        work->bgChars = PokedexDetail_LoadBG(FALSE, param->heapId, 7, 1, 1, 0, ARCID_POKEDEX_GRA, 2, 12, 36, 0);
        work->backgroundMain = PokedexDetailBackground_Create(param->heapId, POKEDEX_DETAIL_PAGE_FORM - 1, 3, 1, 2);
        work->backgroundSub = PokedexDetailBackground_Create(param->heapId, POKEDEX_DETAIL_PAGE_FORM - 1, 4, 2, 3);
        PokedexDetailPaletteFade_ReadPalettes(work->paletteFade);
        PokedexDetailPaletteFade_SetHidden(work->paletteFade);
        break;
    }
    case FORM_SEQUENCE_FADE_IN:
        *seq = FORM_SEQUENCE_WAIT_BLEND;
        PokedexDetailBlend_SetIn(0, work->blendMain);
        PokedexDetailBlend_SetIn(1, work->blendSub);
        PokedexDetailForm_SetActorsOpaque(param, work, common);
        break;
    case FORM_SEQUENCE_WAIT_BLEND:
        *seq = FORM_SEQUENCE_START_PALFADE;
        break;
    case FORM_SEQUENCE_START_PALFADE: {
        BOOL ready = TRUE;

        if (MultiCellSprite_IsFading(work->sprites[SPRITE_CUR_FRONT].multiCellSprite)) {
            ready = FALSE;
        }
        if (work->sprites[SPRITE_NEXT_FRONT].multiCellSprite != NULL &&
            MultiCellSprite_IsFading(work->sprites[SPRITE_NEXT_FRONT].multiCellSprite)) {
            ready = FALSE;
        }
        if (ready) {
            *seq = FORM_SEQUENCE_WAIT_FADE_IN;
            PokedexDetailPaletteFade_StartIn(work->paletteFade);
            if (PokedexDetailTouchbar_GetState(touchbar) != POKEDEX_DETAIL_TOUCHBAR_SHOWN) {
                PokedexDetailTouchbar_SetType(touchbar, POKEDEX_DETAIL_TOUCHBAR_GENERAL, POKEDEX_DETAIL_PAGE_FORM - 1,
                                              PokedexDetailCommon_GetCount(common) > 1 ? TRUE : FALSE);
                PokedexDetailTouchbar_Appear(touchbar, 0);
            } else {
                PokedexDetailTouchbar_SetPage(touchbar, POKEDEX_DETAIL_PAGE_FORM - 1);
            }
            PokedexDetailTouchbar_SetActive(touchbar, FALSE);
            PokedexDetailTouchbar_SetCheck(
                touchbar,
                GameData_IsShortcutRegistered(PokedexDetailCommon_GetGameData(common), SHORTCUT_POKEDEX_FORM));
            if (PokedexDetailHeadbar_GetState(headbar) != POKEDEX_DETAIL_TOUCHBAR_SHOWN) {
                PokedexDetailHeadbar_SetTitle(headbar, 3);
                PokedexDetailHeadbar_Appear(headbar);
            }
            MultiCellSprite_Show(work->sprites[SPRITE_CUR_FRONT].multiCellSprite);
            MultiCellSprite_StartFade(work->sprites[SPRITE_CUR_FRONT].multiCellSprite, 16, 0, -2, 0);
            if (work->sprites[SPRITE_NEXT_FRONT].multiCellSprite != NULL) {
                MultiCellSprite_Show(work->sprites[SPRITE_NEXT_FRONT].multiCellSprite);
                MultiCellSprite_StartFade(work->sprites[SPRITE_NEXT_FRONT].multiCellSprite, 16, 0, -2, 0);
            }
        }
        break;
    }
    case FORM_SEQUENCE_WAIT_FADE_IN: {
        BOOL ready = TRUE;

        if (MultiCellSprite_IsFading(work->sprites[SPRITE_CUR_FRONT].multiCellSprite)) {
            ready = FALSE;
        }
        if (work->sprites[SPRITE_NEXT_FRONT].multiCellSprite != NULL &&
            MultiCellSprite_IsFading(work->sprites[SPRITE_NEXT_FRONT].multiCellSprite)) {
            ready = FALSE;
        }
        if (!PokedexDetailPaletteFade_IsFading(work->paletteFade) &&
            PokedexDetailTouchbar_GetState(touchbar) == POKEDEX_DETAIL_TOUCHBAR_SHOWN &&
            PokedexDetailHeadbar_GetState(headbar) == POKEDEX_DETAIL_TOUCHBAR_SHOWN && ready) {
            PokedexDetailTouchbar_Unlock(touchbar);
            PokedexDetailTouchbar_SetActive(touchbar, TRUE);
            *seq = FORM_SEQUENCE_MAIN;
        }
        break;
    }
    case FORM_SEQUENCE_MAIN:
        if (work->exit != FORM_EXIT_NONE) {
            u8 i;

            *seq = FORM_SEQUENCE_FADE_OUT_POKEMON;
            for (i = 0; i < SPRITE_COUNT; i++) {
                if (work->sprites[i].multiCellSprite != NULL) {
                    MultiCellSprite_StartFade(work->sprites[i].multiCellSprite, 0, 0, 0, 0);
                }
            }
        } else {
            PokedexDetailForm_CheckInput(param, work, common);
        }
        break;
    case FORM_SEQUENCE_FADE_OUT_POKEMON: {
        BOOL ready = TRUE;
        u8 i;

        for (i = 0; i < SPRITE_COUNT; i++) {
            if (work->sprites[i].multiCellSprite != NULL &&
                MultiCellSprite_IsFading(work->sprites[i].multiCellSprite)) {
                ready = FALSE;
                break;
            }
        }
        if (ready) {
            *seq = FORM_SEQUENCE_WAIT_FADE_OUT;
            PokedexDetailPaletteFade_StartOut(work->paletteFade);
            PokedexDetailHeadbar_Disappear(headbar);
            if (work->exit == FORM_EXIT_SCREEN) {
                PokedexDetailTouchbar_Disappear(touchbar, 0);
            }
            for (i = 0; i < SPRITE_COUNT; i++) {
                if (work->sprites[i].multiCellSprite != NULL) {
                    MultiCellSprite_StartFade(work->sprites[i].multiCellSprite, 0, 16, -2, 0);
                }
            }
        }
        break;
    }
    case FORM_SEQUENCE_WAIT_FADE_OUT: {
        BOOL done = FALSE;
        BOOL ready = TRUE;
        u8 i;

        for (i = 0; i < SPRITE_COUNT; i++) {
            if (work->sprites[i].multiCellSprite != NULL &&
                MultiCellSprite_IsFading(work->sprites[i].multiCellSprite)) {
                ready = FALSE;
                break;
            }
        }
        if (!PokedexDetailPaletteFade_IsFading(work->paletteFade) &&
            PokedexDetailHeadbar_GetState(headbar) == POKEDEX_DETAIL_TOUCHBAR_HIDDEN && ready) {
            if (work->exit == FORM_EXIT_SCREEN) {
                if (PokedexDetailTouchbar_GetState(touchbar) == POKEDEX_DETAIL_TOUCHBAR_HIDDEN) {
                    done = TRUE;
                }
            } else {
                done = TRUE;
            }
        }
        if (done) {
            *seq = FORM_SEQUENCE_FADE_OUT;
        }
        break;
    }
    case FORM_SEQUENCE_FADE_OUT:
        *seq = FORM_SEQUENCE_EXIT;
        PokedexDetailForm_SetActorsBlended(param, work, common);
        PokedexDetailBlend_SetOut(0, work->blendMain);
        PokedexDetailBlend_SetOut(1, work->blendSub);
        break;
    case FORM_SEQUENCE_EXIT: {
        u8 i;

        for (i = 0; i < SPRITE_COUNT; i++) {
            PokedexDetailForm_FreeSprite(&work->sprites[i], work->multiCellSpriteSystem);
        }
        PokedexDetailForm_FreeMultiCellSprite(param, work, common);
        PokedexDetailGraphic_Free3D(graphic);
        GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BG0_AS_2D);
        return TRUE;
    }
    }

    if (work->multiCellSpriteSystem != NULL) {
        u8 i;

        GFL_TCBManagerUpdate(work->tcbManager);
        MultiCellSpriteSystem_Update(work->multiCellSpriteSystem);
        for (i = 0; i < SPRITE_COUNT; i++) {
            PokedexDetailForm_UpdateSprite(&work->sprites[i]);
        }
    }
    if (*seq >= FORM_SEQUENCE_START_PALFADE) {
        PokedexDetailForm_UpdateButtons(param, work, common);
        PokedexDetailForm_UpdateSelect(param, work, common);
        PokedexDetailForm_CheckSlider(param, work, common);
        PokedexDetailForm_UpdateSlide(param, work, common);
        PokedexDetailForm_UpdateOpenClose(param, work, common);
        PokedexDetailBackground_Update(work->backgroundMain);
        PokedexDetailBackground_Update(work->backgroundSub);
    }
    PokedexDetailBlend_Update(work->blendMain, work->blendSub);
    PokedexDetailPaletteFade_Update(work->paletteFade);
    PokedexDetailForm_UpdateText(param, work, common);
    return FALSE;
}

// Moves the next entry's index around the entries
static inline void PokedexDetailForm_AddNext(PokedexDetailFormWork *work, u16 add) {
    work->next += add;
    work->next %= work->count;
}

static void PokedexDetailForm_Command(PokedexDetailProcSystem *sys, int *seq, void *param, void *data,
                                      PokedexDetailCommon *common, int command) {
    PokedexDetailFormWork *work = data;

    if (work != NULL) {
        PokedexDetailTouchbar *touchbar = PokedexDetailCommon_GetTouchbar(common);
        BOOL unlock = FALSE;

        work->sliderSnap = FALSE;
        work->sliderActive = FALSE;

        // Input waits while the bar's icons play their animations
        switch (command) {
        case POKEDEX_DETAIL_COMMAND_CLOSE_TOUCH:
        case POKEDEX_DETAIL_COMMAND_RETURN_TOUCH:
        case POKEDEX_DETAIL_COMMAND_CUR_D_TOUCH:
        case POKEDEX_DETAIL_COMMAND_CUR_U_TOUCH:
        case POKEDEX_DETAIL_COMMAND_CHECK_TOUCH:
        case POKEDEX_DETAIL_COMMAND_INFO_TOUCH:
        case POKEDEX_DETAIL_COMMAND_MAP_TOUCH:
        case POKEDEX_DETAIL_COMMAND_VOICE_TOUCH:
        case POKEDEX_DETAIL_COMMAND_FORM_CUR_R_TOUCH:
        case POKEDEX_DETAIL_COMMAND_FORM_CUR_L_TOUCH:
        case POKEDEX_DETAIL_COMMAND_FORM_CUR_D_TOUCH:
        case POKEDEX_DETAIL_COMMAND_FORM_CUR_U_TOUCH:
        case POKEDEX_DETAIL_COMMAND_FORM_BUTTON_TOUCH:
            work->inputEnabled = FALSE;
            break;
        }
        switch (command) {
        case POKEDEX_DETAIL_COMMAND_CLOSE:
        case POKEDEX_DETAIL_COMMAND_RETURN:
        case POKEDEX_DETAIL_COMMAND_CUR_D:
        case POKEDEX_DETAIL_COMMAND_CUR_U:
        case POKEDEX_DETAIL_COMMAND_CHECK:
        case POKEDEX_DETAIL_COMMAND_INFO:
        case POKEDEX_DETAIL_COMMAND_MAP:
        case POKEDEX_DETAIL_COMMAND_VOICE:
        case POKEDEX_DETAIL_COMMAND_FORM_CUR_R:
        case POKEDEX_DETAIL_COMMAND_FORM_CUR_L:
        case POKEDEX_DETAIL_COMMAND_FORM_CUR_D:
        case POKEDEX_DETAIL_COMMAND_FORM_CUR_U:
        case POKEDEX_DETAIL_COMMAND_FORM_BUTTON:
            unlock = TRUE;
            work->inputEnabled = TRUE;
            break;
        }

        switch (command) {
        case POKEDEX_DETAIL_COMMAND_CUR_D_TOUCH:
        case POKEDEX_DETAIL_COMMAND_FORM_CUR_D_TOUCH:
            if (work->mode == FORM_MODE_SINGLE) {
                u16 species = PokedexDetailCommon_GetSpecies(common);

                PokedexDetailCommon_GoNext(common);
                if (species != PokedexDetailCommon_GetSpecies(common)) {
                    PokedexDetailForm_ChangePokemon(param, work, common);
                }
            } else if (work->mode == FORM_MODE_COMPARE) {
                // Only Pokémon with two entries or more to compare
                FormEntry entries[ENTRY_MAX];
                u16 count;
                u16 nameCount;
                u16 rareCount;
                u16 cur;
                u16 next;
                u16 species = PokedexDetailCommon_GetSpecies(common);
                u16 newSpecies;

                PokedexDetailCommon_GoNext(common);
                newSpecies = PokedexDetailCommon_GetSpecies(common);
                while (species != newSpecies) {
                    PokedexDetailForm_GatherEntries(param, common, entries, &count, &nameCount, &rareCount, &cur,
                                                    &next);
                    if (count >= 2) {
                        break;
                    }
                    PokedexDetailCommon_GoNext(common);
                    newSpecies = PokedexDetailCommon_GetSpecies(common);
                }
                if (species != newSpecies) {
                    PokedexDetailForm_ChangePokemon(param, work, common);
                    if (count >= 3) {
                        PokedexDetailTouchbar_SetFormArrowsVisible(touchbar, TRUE);
                    } else {
                        PokedexDetailTouchbar_SetFormArrowsVisible(touchbar, FALSE);
                    }
                }
            }
            break;
        case POKEDEX_DETAIL_COMMAND_CUR_U_TOUCH:
        case POKEDEX_DETAIL_COMMAND_FORM_CUR_U_TOUCH:
            if (work->mode == FORM_MODE_SINGLE) {
                u16 species = PokedexDetailCommon_GetSpecies(common);

                PokedexDetailCommon_GoPrevious(common);
                if (species != PokedexDetailCommon_GetSpecies(common)) {
                    PokedexDetailForm_ChangePokemon(param, work, common);
                }
            } else if (work->mode == FORM_MODE_COMPARE) {
                FormEntry entries[ENTRY_MAX];
                u16 count;
                u16 nameCount;
                u16 rareCount;
                u16 cur;
                u16 next;
                u16 species = PokedexDetailCommon_GetSpecies(common);
                u16 newSpecies;

                PokedexDetailCommon_GoPrevious(common);
                newSpecies = PokedexDetailCommon_GetSpecies(common);
                while (species != newSpecies) {
                    PokedexDetailForm_GatherEntries(param, common, entries, &count, &nameCount, &rareCount, &cur,
                                                    &next);
                    if (count >= 2) {
                        break;
                    }
                    PokedexDetailCommon_GoPrevious(common);
                    newSpecies = PokedexDetailCommon_GetSpecies(common);
                }
                if (species != newSpecies) {
                    PokedexDetailForm_ChangePokemon(param, work, common);
                    if (count >= 3) {
                        PokedexDetailTouchbar_SetFormArrowsVisible(touchbar, TRUE);
                    } else {
                        PokedexDetailTouchbar_SetFormArrowsVisible(touchbar, FALSE);
                    }
                }
            }
            break;
        case POKEDEX_DETAIL_COMMAND_FORM_CUR_R_TOUCH:
            if (work->count >= 3) {
                PokedexDetailForm_AddNext(work, 1);
                if (work->cur == work->next) {
                    PokedexDetailForm_AddNext(work, 1);
                }
                PokedexDetailForm_ChangeNext(param, work, common);
                work->sliderSnap = TRUE;
                work->sliderActive = TRUE;
            }
            break;
        case POKEDEX_DETAIL_COMMAND_FORM_CUR_L_TOUCH:
            if (work->count >= 3) {
                PokedexDetailForm_AddNext(work, work->count - 1);
                if (work->cur == work->next) {
                    PokedexDetailForm_AddNext(work, work->count - 1);
                }
                PokedexDetailForm_ChangeNext(param, work, common);
                work->sliderSnap = TRUE;
                work->sliderActive = TRUE;
            }
            break;
        case POKEDEX_DETAIL_COMMAND_FORM_BUTTON_TOUCH:
            if (work->count >= 2) {
                PokedexDetailForm_SetMode(param, work, common, FORM_MODE_SELECT);
                work->selectPending = TRUE;
                work->selectMoved = FALSE;
                work->selectButtonDone = FALSE;
            } else {
                work->selectPending = TRUE;
                work->selectMoved = TRUE;
                work->selectButtonDone = FALSE;
            }
            break;
        }

        switch (command) {
        case POKEDEX_DETAIL_COMMAND_NONE:
            break;
        case POKEDEX_DETAIL_COMMAND_CLOSE:
        case POKEDEX_DETAIL_COMMAND_RETURN:
            work->exit = FORM_EXIT_SCREEN;
            break;
        case POKEDEX_DETAIL_COMMAND_INFO:
        case POKEDEX_DETAIL_COMMAND_MAP:
        case POKEDEX_DETAIL_COMMAND_VOICE:
            work->exit = FORM_EXIT_PAGE;
            break;
        case POKEDEX_DETAIL_COMMAND_CUR_D:
        case POKEDEX_DETAIL_COMMAND_FORM_CUR_D:
            PokedexDetailTouchbar_Unlock(touchbar);
            break;
        case POKEDEX_DETAIL_COMMAND_CUR_U:
        case POKEDEX_DETAIL_COMMAND_FORM_CUR_U:
            PokedexDetailTouchbar_Unlock(touchbar);
            break;
        case POKEDEX_DETAIL_COMMAND_CHECK:
            GameData_SetKeyItemRegistration(PokedexDetailCommon_GetGameData(common), SHORTCUT_POKEDEX_FORM,
                                            PokedexDetailTouchbar_GetCheck(touchbar));
            PokedexDetailTouchbar_Unlock(touchbar);
            break;
        case POKEDEX_DETAIL_COMMAND_FORM_CUR_R:
            PokedexDetailTouchbar_Unlock(touchbar);
            break;
        case POKEDEX_DETAIL_COMMAND_FORM_CUR_L:
            PokedexDetailTouchbar_Unlock(touchbar);
            break;
        case POKEDEX_DETAIL_COMMAND_FORM_RETURN:
            if (work->mode == FORM_MODE_COMPARE) {
                PokedexDetailForm_SetMode(param, work, common, FORM_MODE_CLOSE);
            }
            break;
        case POKEDEX_DETAIL_COMMAND_FORM_BUTTON:
            if (work->selectPending) {
                work->selectButtonDone = TRUE;
                if (work->selectMoved) {
                    work->selectPending = FALSE;
                    PokedexDetailTouchbar_Unlock(touchbar);
                }
            }
            break;
        default:
            if (unlock) {
                PokedexDetailTouchbar_Unlock(touchbar);
            }
            break;
        }
    }
}

static void PokedexDetailForm_Draw(PokedexDetailProcSystem *sys, int *seq, void *param, void *data,
                                   PokedexDetailCommon *common) {
    PokedexDetailFormWork *work = data;

    if (work != NULL && work->multiCellSpriteSystem != NULL) {
        MultiCellSpriteSystem_Draw(work->multiCellSpriteSystem);
    }
}

static void PokedexDetailForm_VBlank(TCB *tcb, void *data) {
    PokedexDetailFormWork *work = data;

    PokedexDetailPaletteFade_VBlank(work->paletteFade);
}

static void PokedexDetailForm_GetEntryText(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                           PokedexDetailCommon *common, StringBuf **name, StringBuf **color,
                                           BOOL *freeName, BOOL *freeColor, u16 index) {
    StringBuf *nameString = NULL;
    StringBuf *colorString = NULL;
    BOOL nameNew = FALSE;
    BOOL colorNew = FALSE;
    u16 species = PokedexDetailCommon_GetSpecies(common);

    switch (work->entries[index].name) {
    case ENTRY_NAME_SPECIES: {
        WordSet *wordSet = GFL_WordSetSystemCreateDefault(param->heapId);
        StringBuf *template = work->strbufs[STRING_BUFFER_SPECIES];

        nameString = GFL_StringBufCreate(64, param->heapId);
        WordSet_LoadSpeciesName(wordSet, 0, species);
        GFL_WordSetFormatStringBuffer(wordSet, nameString, template);
        GFL_WordSetSystemFree(wordSet);
        nameNew = TRUE;
        break;
    }
    case ENTRY_NAME_SEX:
        switch (work->entries[index].value) {
        case GENDER_MALE:
            nameString = work->strbufs[STRING_BUFFER_MALE];
            break;
        case GENDER_FEMALE:
            nameString = work->strbufs[STRING_BUFFER_FEMALE];
            break;
        }
        break;
    case ENTRY_NAME_FORM: {
        u16 form = work->entries[index].value;
        u16 i;

        for (i = 0; i != form; i++) {
            species = work->formNameTable[species];
            if (species == 0) {
                break;
            }
        }
        nameString = GFL_MessageDataLoadStringBufferNew(work->formMessageData, species);
        nameNew = TRUE;
        break;
    }
    }

    switch (work->entries[index].color) {
    case ENTRY_COLOR_NONE:
    case ENTRY_COLOR_NORMAL:
        break;
    case ENTRY_COLOR_RARE:
        colorString = work->strbufs[STRING_BUFFER_RARE];
        colorNew = FALSE;
        break;
    }

    *name = nameString;
    *color = colorString;
    *freeName = nameNew;
    *freeColor = colorNew;
}

static void PokedexDetailForm_CreateText(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                         PokedexDetailCommon *common) {
    PokedexDetailWindowData windows[WINDOW_COUNT] = {
        { 6, 19, 16, 8, 2, 0, 1 }, { 6, 27, 19, 2, 4, 0, 1 }, { 6, 3, 19, 23, 4, 0, 1 },
        { 2, 0, 1, 16, 4, 0, 1 },  { 2, 16, 1, 16, 4, 0, 1 },
    };
    u32 size;
    StringBuf *stringBuffer2;
    StringBuf *stringBuffer1;
    GFLBitmap *bitmap;
    u8 i;

    GFL_G2DIOLoadNCLR(ARCID_FONT, 5, PALTYPE_SUB_BG, 0, 0, 0x20, param->heapId);
    GFL_G2DIOLoadNCLR(ARCID_FONT, 5, PALTYPE_MAIN_BG, 0, 0, 0x20, param->heapId);
    for (i = 0; i < WINDOW_COUNT; i++) {
        work->windows[i] = BmpWindow_CreateDynamic(windows[i].bg, windows[i].x, windows[i].y, windows[i].width,
                                                   windows[i].height, windows[i].palette, windows[i].fromEnd);
        GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[i]), 0);
        BmpWindow_FlushChar(work->windows[i]);
    }
    work->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_POKEDEX_DETAIL, param->heapId);
    work->formMessageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_POKEDEX_DETAIL_FORM, param->heapId);
    work->formNameTable = GFL_ArcSystemReadHeapNewLZGetLen(ARCID_POKEDEX_DATA, 0, FALSE, param->heapId, &size);

    bitmap = BmpWindow_GetBitmap(work->windows[WINDOW_LABELS]);
    stringBuffer1 = GFL_MessageDataLoadStringBufferNew(work->messageData, PokedexDetail_Text_FormsSeen);
    PrintQueue_PrintColor(work->printQueues[WINDOW_LABELS], bitmap, 0, 1, stringBuffer1, work->font,
                          PRINT_COLOR(15, 2, 0));
    GFL_StringBufFree(stringBuffer1);
    stringBuffer2 = GFL_MessageDataLoadStringBufferNew(work->messageData, PokedexDetail_Text_ShinySeen);
    PrintQueue_PrintColor(work->printQueues[WINDOW_LABELS], bitmap, 0, 17, stringBuffer2, work->font,
                          PRINT_COLOR(15, 2, 0));
    GFL_StringBufFree(stringBuffer2);
    work->flushPending[WINDOW_LABELS] = TRUE;
    PokedexDetailForm_FlushWindow(param, work, common, WINDOW_LABELS);

    for (i = 0; i < STRING_BUFFER_COUNT; i++) {
        work->strbufs[i] =
            GFL_MessageDataLoadStringBufferNew(work->messageData, POKEDEX_DETAIL_FORM_STRING_BUFFER_MESSAGES[i]);
    }
}

static void PokedexDetailForm_FreeText(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                       PokedexDetailCommon *common) {
    u8 i;

    for (i = 0; i < WINDOW_COUNT; i++) {
        work->flushPending[i] = FALSE;
        PrintQueue_Clear(work->printQueues[i]);
        BmpWindow_Free(work->windows[i]);
    }
    for (i = 0; i < STRING_BUFFER_COUNT; i++) {
        GFL_StringBufFree(work->strbufs[i]);
    }
    GFL_MessageDataFree(work->messageData);
    GFL_MessageDataFree(work->formMessageData);
    GFL_HeapFree(work->formNameTable);
}

static void PokedexDetailForm_CreatePrintQueues(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                                PokedexDetailCommon *common) {
    u8 i;

    for (i = 0; i < WINDOW_COUNT; i++) {
        work->printQueues[i] = PrintQueue_CreateDefault(param->heapId);
        work->flushPending[i] = FALSE;
    }
}

static void PokedexDetailForm_FreePrintQueues(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                              PokedexDetailCommon *common) {
    u8 i;

    for (i = 0; i < WINDOW_COUNT; i++) {
        work->flushPending[i] = FALSE;
        PrintQueue_Clear(work->printQueues[i]);
        PrintQueue_Free(work->printQueues[i]);
    }
}

static void PokedexDetailForm_UpdateText(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                         PokedexDetailCommon *common) {
    u8 i;

    for (i = 0; i < WINDOW_COUNT; i++) {
        PrintQueue_Main(work->printQueues[i]);
        PokedexDetailForm_FlushWindow(param, work, common, i);
    }
}

static void PokedexDetailForm_FlushWindow(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                          PokedexDetailCommon *common, u8 window) {
    if (work->flushPending[window] &&
        !PrintQueue_IsBitmapPending(work->printQueues[window], BmpWindow_GetBitmap(work->windows[window]))) {
        BmpWindow_Transfer(work->windows[window]);
        work->flushPending[window] = FALSE;
    }
}

static void PokedexDetailForm_PrintName(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                        PokedexDetailCommon *common) {
    u8 i;

    for (i = WINDOW_NAME; i <= WINDOW_COUNTS; i++) {
        work->flushPending[i] = FALSE;
        PrintQueue_Clear(work->printQueues[i]);
        GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[i]), 0);
    }

    {
        u16 species = PokedexDetailCommon_GetSpecies(common);
        GFLBitmap *bitmap = BmpWindow_GetBitmap(work->windows[WINDOW_NAME]);
        StringBuf *name = GFL_MessageDataLoadStringBufferNew(g_PMLSpeciesNamesResident, species);
        u16 width = GFL_FontGetBlockWidth(name, work->font, 0);
        int windowWidth = GFL_BitmapGetWidth(bitmap);
        u16 x = (windowWidth - width) / 2;

        PrintQueue_PrintColor(work->printQueues[WINDOW_NAME], bitmap, x, 1, name, work->font, PRINT_COLOR(15, 2, 0));
        work->flushPending[WINDOW_NAME] = TRUE;
        GFL_StringBufFree(name);
    }

    {
        GFLBitmap *bitmap = BmpWindow_GetBitmap(work->windows[WINDOW_COUNTS]);

        {
            WordSet *wordSet = GFL_WordSetSystemCreateDefault(param->heapId);
            StringBuf *template = work->strbufs[STRING_BUFFER_FORM_COUNT];
            StringBuf *stringBuffer = GFL_StringBufCreate(8, param->heapId);

            WordSetNumber(wordSet, 0, work->nameCount, 2, 1, TRUE);
            GFL_WordSetFormatStringBuffer(wordSet, stringBuffer, template);
            PrintQueue_PrintColor(work->printQueues[WINDOW_COUNTS], bitmap, 0, 1, stringBuffer, work->font,
                                  PRINT_COLOR(15, 2, 0));
            GFL_StringBufFree(stringBuffer);
            GFL_WordSetSystemFree(wordSet);
        }
        {
            WordSet *wordSet = GFL_WordSetSystemCreateDefault(param->heapId);
            StringBuf *template = work->strbufs[STRING_BUFFER_RARE_COUNT];
            StringBuf *stringBuffer = GFL_StringBufCreate(8, param->heapId);

            WordSetNumber(wordSet, 0, work->rareCount, 2, 1, TRUE);
            GFL_WordSetFormatStringBuffer(wordSet, stringBuffer, template);
            PrintQueue_PrintColor(work->printQueues[WINDOW_COUNTS], bitmap, 0, 17, stringBuffer, work->font,
                                  PRINT_COLOR(15, 2, 0));
            GFL_StringBufFree(stringBuffer);
            GFL_WordSetSystemFree(wordSet);
        }
        work->flushPending[WINDOW_COUNTS] = TRUE;
    }

    for (i = WINDOW_NAME; i <= WINDOW_COUNTS; i++) {
        PokedexDetailForm_FlushWindow(param, work, common, i);
    }
}

static void PokedexDetailForm_PrintEntry(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                         PokedexDetailCommon *common, u8 window, PrintQueue *printQueue,
                                         BmpWindow *bmpWindow, BOOL *flushPending, u16 index) {
    GFLBitmap *bitmap = BmpWindow_GetBitmap(bmpWindow);
    int windowWidth = GFL_BitmapGetWidth(bitmap);
    StringBuf *name;
    StringBuf *color;
    BOOL freeName;
    BOOL freeColor;
    EntryLine y;
    EntryLine colorY = ENTRY_LINE_BOTTOM;

    PokedexDetailForm_GetEntryText(param, work, common, &name, &color, &freeName, &freeColor, index);
    // The name alone is printed in the middle of the window
    y = ENTRY_LINE_TOP;
    if (color == NULL) {
        y = ENTRY_LINE_MIDDLE;
    }
    {
        u16 width = GFL_FontGetBlockWidth(name, work->font, 0);
        u16 x = (windowWidth - width) / 2;

        PrintQueue_PrintColor(printQueue, bitmap, x, y, name, work->font, PRINT_COLOR(15, 2, 0));
    }
    if (color != NULL) {
        u16 width = GFL_FontGetBlockWidth(color, work->font, 0);
        u16 x = (windowWidth - width) / 2;

        PrintQueue_PrintColor(printQueue, bitmap, x, colorY, color, work->font, PRINT_COLOR(15, 2, 0));
    }
    if (name != NULL && freeName) {
        GFL_StringBufFree(name);
    }
    if (color != NULL && freeColor) {
        GFL_StringBufFree(color);
    }
    *flushPending = TRUE;
    PokedexDetailForm_FlushWindow(param, work, common, window);
}

static void PokedexDetailForm_PrintCur(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                       PokedexDetailCommon *common) {
    work->flushPending[WINDOW_CUR] = FALSE;
    PrintQueue_Clear(work->printQueues[WINDOW_CUR]);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[WINDOW_CUR]), 0);
    PokedexDetailForm_PrintEntry(param, work, common, WINDOW_CUR, work->printQueues[WINDOW_CUR],
                                 work->windows[WINDOW_CUR], &work->flushPending[WINDOW_CUR], work->cur);
}

static void PokedexDetailForm_PrintNext(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                        PokedexDetailCommon *common) {
    work->flushPending[WINDOW_NEXT] = FALSE;
    PrintQueue_Clear(work->printQueues[WINDOW_NEXT]);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[WINDOW_NEXT]), 0);
    switch (work->mode) {
    case FORM_MODE_SINGLE:
        BmpWindow_FlushChar(work->windows[WINDOW_NEXT]);
        break;
    case FORM_MODE_COMPARE:
        if (work->count >= 2) {
            PokedexDetailForm_PrintEntry(param, work, common, WINDOW_NEXT, work->printQueues[WINDOW_NEXT],
                                         work->windows[WINDOW_NEXT], &work->flushPending[WINDOW_NEXT], work->next);
        }
        break;
    }
}

// The second entry's name shows on the BG beside the first one's in the comparison
static void PokedexDetailForm_ScrollNextBG(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                           PokedexDetailCommon *common) {
    switch (work->mode) {
    case FORM_MODE_SINGLE:
        GFL_BGSystemMoveBGRequest(2, BG_MOVE_SET_X, -64);
        break;
    case FORM_MODE_COMPARE:
        if (work->count >= 2) {
            GFL_BGSystemMoveBGRequest(2, BG_MOVE_SET_X, 0);
        } else {
            GFL_BGSystemMoveBGRequest(2, BG_MOVE_SET_X, -64);
        }
        break;
    }
}

static void PokedexDetailForm_CreateMultiCellSprite(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                                    PokedexDetailCommon *common) {
    work->multiCellSpriteSystem = MultiCellSpriteSystem_Create(SPRITE_COUNT, param->heapId);
    MultiCellSpriteSystem_SetTexBase(work->multiCellSpriteSystem, 0);
    MultiCellSpriteSystem_EnableOrtho(work->multiCellSpriteSystem);
    MultiCellSpriteSystem_OpenArc(work->multiCellSpriteSystem, GetPokemonGraphicsARCID());
    work->tcbBuffer = GFL_HeapAllocate(param->heapId, GFL_TCBManagerCalculationAllocSize(SPRITE_COUNT), FALSE,
                                       "zukan_detail_form.c", 2643);
    work->tcbManager = GFL_TCBManagerCreate(SPRITE_COUNT, work->tcbBuffer);
    MultiCellSpriteSystem_SetTCBManager(work->multiCellSpriteSystem, work->tcbManager);
}

static void PokedexDetailForm_FreeMultiCellSprite(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                                  PokedexDetailCommon *common) {
    MultiCellSpriteSystem_CloseArc(work->multiCellSpriteSystem);
    MultiCellSpriteSystem_Free(work->multiCellSpriteSystem);
    GFL_TCBManagerDelete(work->tcbManager);
    GFL_HeapFree(work->tcbBuffer);
}

static MultiCellSprite *PokedexDetailForm_AddMultiCellSprite(MultiCellSpriteSystem *system, u32 species, u32 form,
                                                             u32 sex, u32 rare, u32 egg, u32 back, u32 personality) {
    VecFx32 scale = { FX32_ONE * 16, FX32_ONE * 16, FX32_ONE };
    MultiCellSpriteLoadInfo info;
    MultiCellSprite *multiCellSprite;

    if (species == SPECIES_SPINDA) {
        MultiCellSpriteSystem_SetSpindaLoadCallback(system, personality);
    }
    SetupPokemonLoaderFSTool(species, form, sex, rare, egg, &info, back);
    multiCellSprite = MultiCellSpriteSystem_Add(system, 0, 0, 0, &info);
    MultiCellSprite_SetNoShadow(multiCellSprite, 1);
    MultiCellSprite_PauseAnimation(multiCellSprite);
    MultiCellSprite_SetScale(multiCellSprite, &scale);
    PokedexDetailForm_SetShadow(multiCellSprite);
    return multiCellSprite;
}

static void PokedexDetailForm_RemoveMultiCellSprite(MultiCellSpriteSystem *system, MultiCellSprite *multiCellSprite) {
    MultiCellSprite_Hide(multiCellSprite);
    MultiCellSpriteSystem_Remove(system, multiCellSprite);
}

static void PokedexDetailForm_SetShadow(MultiCellSprite *multiCellSprite) {
    f32 x = -(f32)MultiCellSprite_GetOffsetX(multiCellSprite) * 0.25f;
    VecFx32 offset;

    offset.x = FX32_CONST(x);
    offset.y = 0;
    offset.z = 0;
    MultiCellSprite_SetPositionOffset(multiCellSprite, &offset);
}

static void PokedexDetailForm_GetBesidePosition(MultiCellSprite *multiCellSprite, VecFx32 *pos) {
    VecFx32 cur;

    MultiCellSprite_GetPosition(multiCellSprite, &cur);
    pos->x = cur.x + sPokedexDetailFormOffsets[2].x;
    pos->y = cur.y + sPokedexDetailFormOffsets[2].y;
    pos->z = cur.z + sPokedexDetailFormOffsets[2].z;
}

static void PokedexDetailForm_CreateSprite(Sprite *sprite, HeapID heapId, MultiCellSpriteSystem *system, u32 species,
                                           u32 form, u32 sex, u32 rare, u32 egg, u32 back, u32 personality) {
    sprite->multiCellSprite =
        PokedexDetailForm_AddMultiCellSprite(system, species, form, sex, rare, egg, back, personality);
    sprite->anim = GFL_HeapAllocate(heapId, sizeof(SpriteAnim), TRUE, "zukan_detail_form.c", 2737);
    NNS_G2dSetAnimCtrlCallBackFunctor(&MultiCellSprite_GetMultiCellAnimation(sprite->multiCellSprite)->animCtrl,
                                      NNS_G2D_ANMCALLBACKTYPE_LAST_FRM, (u32)sprite->anim,
                                      PokedexDetailForm_SpriteAnimEnd);
    PokedexDetailForm_InitSpritePositions(sprite->pos, species, form, sex, rare, egg, back, personality);
}

static void PokedexDetailForm_FreeSprite(Sprite *sprite, MultiCellSpriteSystem *system) {
    if (sprite->multiCellSprite != NULL) {
        PokedexDetailForm_RemoveMultiCellSprite(system, sprite->multiCellSprite);
    }
    sprite->multiCellSprite = NULL;
    if (sprite->anim != NULL) {
        GFL_HeapFree(sprite->anim);
    }
    sprite->anim = NULL;
}

static void PokedexDetailForm_InitSpriteAnim(SpriteAnim *anim, int sprite, PokedexDetailFormWork *work) {
    anim->sprite = sprite;
    anim->work = work;
    anim->loops = 0;
    anim->stop = FALSE;
}

static void PokedexDetailForm_PlaySpriteAnim(Sprite *sprite) {
    if (sprite->multiCellSprite != NULL && sprite->anim != NULL) {
        NNSG2dMultiCellAnimation *mcAnim = MultiCellSprite_GetMultiCellAnimation(sprite->multiCellSprite);

        sprite->anim->loops = 0;
        sprite->anim->stop = FALSE;
        NNS_G2dRestartMCAnimation(mcAnim);
        MultiCellSprite_ResumeAnimation(sprite->multiCellSprite);
    }
}

static void PokedexDetailForm_StopSpriteAnim(Sprite *sprite) {
    if (sprite->multiCellSprite != NULL && sprite->anim != NULL) {
        sprite->anim->stop = TRUE;
    }
}

static void PokedexDetailForm_UpdateSprite(Sprite *sprite) {
    if (sprite->multiCellSprite != NULL && sprite->anim != NULL) {
        NNSG2dMultiCellAnimation *mcAnim = MultiCellSprite_GetMultiCellAnimation(sprite->multiCellSprite);

        if (sprite->anim->stop) {
            MultiCellSprite_PauseAnimation(sprite->multiCellSprite);
            NNS_G2dRestartMCAnimation(mcAnim);
            sprite->anim->stop = FALSE;
        }
    }
}

static void PokedexDetailForm_SpriteAnimEnd(u32 param, fx32 frame) {
    SpriteAnim *anim = (SpriteAnim *)param;
    PokedexDetailFormWork *work = anim->work;

    anim->loops++;
    if (anim->loops >= ANIM_LOOPS) {
        anim->stop = TRUE;
    }
    MultiCellSprite_RequestRestart(work->sprites[anim->sprite].multiCellSprite);
}

static void PokedexDetailForm_Turn(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                   PokedexDetailCommon *common) {
    if (work->front) {
        MultiCellSprite_Hide(work->sprites[SPRITE_CUR_FRONT].multiCellSprite);
        if (work->sprites[SPRITE_NEXT_FRONT].multiCellSprite != NULL) {
            MultiCellSprite_Hide(work->sprites[SPRITE_NEXT_FRONT].multiCellSprite);
        }
        work->front = FALSE;
    } else {
        MultiCellSprite_Hide(work->sprites[SPRITE_CUR_BACK].multiCellSprite);
        if (work->sprites[SPRITE_NEXT_BACK].multiCellSprite != NULL) {
            MultiCellSprite_Hide(work->sprites[SPRITE_NEXT_BACK].multiCellSprite);
        }
        work->front = TRUE;
    }
    PokedexDetailForm_LoadTurnedSprites(param, work, common);
    if (work->front) {
        MultiCellSprite_Show(work->sprites[SPRITE_CUR_FRONT].multiCellSprite);
        if (work->sprites[SPRITE_NEXT_FRONT].multiCellSprite != NULL) {
            MultiCellSprite_Show(work->sprites[SPRITE_NEXT_FRONT].multiCellSprite);
        }
    } else {
        MultiCellSprite_Show(work->sprites[SPRITE_CUR_BACK].multiCellSprite);
        if (work->sprites[SPRITE_NEXT_BACK].multiCellSprite != NULL) {
            MultiCellSprite_Show(work->sprites[SPRITE_NEXT_BACK].multiCellSprite);
        }
    }
}

static void PokedexDetailForm_LoadIconResources(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                                PokedexDetailCommon *common) {
    work->iconArc = GFL_ArcSystemCreateFileHandle(ARCID_POKEICON, param->heapId);
    work->iconPalette =
        CellActorSystem_LoadPlttEx(work->iconArc, PokemonIcon_GetPaletteFile(), CELL_ACTOR_VRAM_SUB, 0, param->heapId);
    work->iconCellAnims = CellActorSystem_LoadCellAnims(work->iconArc, PokemonIcon_GetCellFile_Sub(),
                                                        getOBJTileMapping_SubEng(), param->heapId);
}

static void PokedexDetailForm_FreeIconResources(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                                PokedexDetailCommon *common) {
    CellActorSystem_FreeCellAnims(work->iconCellAnims);
    CellActorSystem_FreePltt(work->iconPalette);
    GFL_ArcToolFree(work->iconArc);
}

static CellActor *PokedexDetailForm_CreateIcon(ArcTool *arc, u32 *chars, u32 palette, u32 cellAnims,
                                               CellActorUnit *unit, HeapID heapId, u32 species, u32 form, u32 sex,
                                               BOOL egg) {
    CellActorSetup setup;
    CellActor *actor;

    setup.x = 128;
    setup.y = 128;
    setup.sequence = 1;
    setup.priority = 1;
    setup.bgPriority = 0;
    *chars = CellActorSystem_LoadChars(arc, PokemonParty_GetIconIndex(species, form, sex, egg), FALSE,
                                       CELL_ACTOR_VRAM_SUB, heapId);
    actor = CellActor_Create(unit, *chars, palette, cellAnims, &setup, CELL_ACTOR_SURFACE_SUB, heapId);
    CellActor_SetAutoAnim(actor, FALSE);
    CellActor_SetPalette(actor, PokemonIcon_GetPalette(species, form, sex, egg), 0);
    CellActor_SetObjMode(actor, 0);
    return actor;
}

static void PokedexDetailForm_FreeIcon(u32 chars, CellActor *actor) {
    CellActor_Delete(actor);
    CellActorSystem_FreeChars(chars);
}

// Lists every sex, color and form of the species that the Pokédex has seen. The one that it shows comes first, with
// the next one as the second entry
static void PokedexDetailForm_GatherEntries(PokedexDetailFormParam *param, PokedexDetailCommon *common,
                                            FormEntry *entries, u16 *count, u16 *nameCount, u16 *rareCount, u16 *cur,
                                            u16 *next) {
    u32 sexes[3] = { 0, 1, 2 };
    BOOL rares[2] = { FALSE, TRUE };
    u32 shownSex;
    u32 shownRare;
    u32 shownForm;
    u16 species = PokedexDetailCommon_GetSpecies(common);
    PokemonDexSave *pokedex = GameData_GetPokedex(PokedexDetailCommon_GetGameData(common));
    u32 sexRatio;
    u16 shownEntry;
    u8 i;
    u8 j;
    BOOL found;
    u16 previousValue;
    u32 form;
    u16 n = 0;
    PersonalData *personal = PML_PersonalLoad(species, 0, param->heapId);
    // The personal data's count of forms is read, but the Pokédex's own count is used
    u32 formCount = PML_PersonalGetParam(personal, PERSONAL_FORM_COUNT);

    sexRatio = PML_PersonalGetParam(personal, PERSONAL_SEX_RATIO);
    PML_PersonalFree(personal);
    formCount = getNumberOfForms(species);
    PokemonDex_GetShownSexRareForm(pokedex, species, &shownSex, &shownRare, &shownForm, param->heapId);
    shownEntry = 0;
    {
        BOOL hasSex[3] = { FALSE, FALSE, FALSE };

        switch (sexRatio) {
        case GENDER_RATIO_MALE_ONLY:
            hasSex[0] = TRUE;
            break;
        case GENDER_RATIO_FEMALE_ONLY:
            hasSex[1] = TRUE;
            break;
        case GENDER_RATIO_GENDERLESS:
            hasSex[2] = TRUE;
            break;
        default:
            hasSex[0] = TRUE;
            hasSex[1] = TRUE;
            break;
        }

        for (form = 0; form < formCount; form++) {
            BOOL seenRare[2] = { FALSE, FALSE };

            for (i = 0; i < 3; i++) {
                if (hasSex[i]) {
                    u32 sex = sexes[i];

                    for (j = 0; j < 2; j++) {
                        BOOL rare;

                        found = FALSE;
                        rare = rares[j];
                        if (shownForm == form && shownRare == rare && shownSex == sex) {
                            shownEntry = n;
                            found = TRUE;
                        } else if (formCount >= 2 && shownForm == form && shownRare == rare) {
                            // Every form is listed once in each color, as the one shown
                        } else if (PokemonDex_HasSeenVariant(pokedex, species, sex, rare, form)) {
                            found = TRUE;
                        }
                        if (found && ((formCount >= 2 && !seenRare[j]) || formCount < 2)) {
                            seenRare[j] = TRUE;
                            if (formCount >= 2) {
                                entries[n].name = ENTRY_NAME_FORM;
                                entries[n].color = rare ? ENTRY_COLOR_RARE : ENTRY_COLOR_NORMAL;
                                entries[n].value = form;
                            } else {
                                entries[n].name =
                                    sexRatio == GENDER_RATIO_GENDERLESS ? ENTRY_NAME_SPECIES : ENTRY_NAME_SEX;
                                entries[n].color = rare ? ENTRY_COLOR_RARE : ENTRY_COLOR_NORMAL;
                                entries[n].value = sex == 1 ? 1 : 0;
                            }
                            entries[n].sex = sex;
                            entries[n].rare = rare;
                            entries[n].form = form;
                            n++;
                        }
                    }
                }
            }
        }
    }

    *count = n;
    *cur = shownEntry;
    *next = (shownEntry + 1) % n;
    *nameCount = 0;
    *rareCount = 0;
    for (i = 0; i < *count; i++) {
        if (entries[i].color == ENTRY_COLOR_RARE) {
            (*rareCount)++;
        }
    }
    for (i = 0; i < *count; i++) {
        if (entries[i].name == ENTRY_NAME_SPECIES) {
            *nameCount = 1;
        } else if (i == 0 || previousValue != entries[i].value) {
            previousValue = entries[i].value;
            (*nameCount)++;
        }
    }
}

static void PokedexDetailForm_LoadEntries(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                          PokedexDetailCommon *common) {
    PokedexDetailForm_GatherEntries(param, common, work->entries, &work->count, &work->nameCount, &work->rareCount,
                                    &work->cur, &work->next);
}

// Adds the entry's front and back sprites, unless SPRITE_NONE
static void PokedexDetailForm_CreateSprites(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                            PokedexDetailCommon *common, int frontSprite, int backSprite, int place,
                                            u16 index) {
    u32 personality = 0;
    u16 species = PokedexDetailCommon_GetSpecies(common);
    u32 form = work->entries[index].form;
    u32 sex = work->entries[index].sex;
    u32 rare = work->entries[index].rare;
    VecFx32 pos;

    if (species == SPECIES_SPINDA) {
        personality = PokemonDex_GetSpindaPersonality(GameData_GetPokedex(PokedexDetailCommon_GetGameData(common)), 0);
    }
    if (frontSprite != SPRITE_NONE) {
        PokedexDetailForm_CreateSprite(&work->sprites[frontSprite], param->heapId, work->multiCellSpriteSystem, species,
                                       form, sex, rare, 0, 0, personality);
        PokedexDetailForm_GetPlacePosition(&work->sprites[frontSprite], place, &pos);
        MultiCellSprite_SetPosition(work->sprites[frontSprite].multiCellSprite, &pos);
        if (!work->front) {
            MultiCellSprite_Hide(work->sprites[frontSprite].multiCellSprite);
        }
    }
    if (backSprite != SPRITE_NONE) {
        PokedexDetailForm_CreateSprite(&work->sprites[backSprite], param->heapId, work->multiCellSpriteSystem, species,
                                       form, sex, rare, 0, 1, personality);
        PokedexDetailForm_GetPlacePosition(&work->sprites[backSprite], place, &pos);
        MultiCellSprite_SetPosition(work->sprites[backSprite].multiCellSprite, &pos);
        if (work->front) {
            MultiCellSprite_Hide(work->sprites[backSprite].multiCellSprite);
        }
    }
}

static void PokedexDetailForm_CreateCurIcon(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                            PokedexDetailCommon *common, u16 index) {
    u16 species = PokedexDetailCommon_GetSpecies(common);

    work->iconActors[work->icon] = PokedexDetailForm_CreateIcon(
        work->iconArc, &work->iconChars[work->icon], work->iconPalette, work->iconCellAnims, work->unit, param->heapId,
        species, work->entries[index].form, work->entries[index].sex, FALSE);
}

// Whether the comparison shows the second entry
static inline BOOL PokedexDetailForm_IsComparing(PokedexDetailFormWork *work) {
    BOOL comparing = FALSE;

    if (work->mode == FORM_MODE_COMPARE && work->count >= 2) {
        comparing = TRUE;
    }
    return comparing;
}

static void PokedexDetailForm_ChangePokemon(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                            PokedexDetailCommon *common) {
    u8 i;
    int frontSprite;
    int backSprite;
    int place;

    for (i = 0; i < SPRITE_COUNT; i++) {
        PokedexDetailForm_FreeSprite(&work->sprites[i], work->multiCellSpriteSystem);
    }
    PokedexDetailForm_LoadEntries(param, work, common);
    place = PLACE_SINGLE;
    if (PokedexDetailForm_IsComparing(work)) {
        place = PLACE_LEFT;
    }
    frontSprite = work->front ? SPRITE_CUR_FRONT : SPRITE_NONE;
    backSprite = work->front ? SPRITE_NONE : SPRITE_CUR_BACK;
    PokedexDetailForm_CreateSprites(param, work, common, frontSprite, backSprite, place, work->cur);
    if (frontSprite != SPRITE_NONE) {
        PokedexDetailForm_InitSpriteAnim(work->sprites[SPRITE_CUR_FRONT].anim, SPRITE_CUR_FRONT, work);
    }
    if (backSprite != SPRITE_NONE) {
        PokedexDetailForm_InitSpriteAnim(work->sprites[SPRITE_CUR_BACK].anim, SPRITE_CUR_BACK, work);
    }
    if (PokedexDetailForm_IsComparing(work)) {
        frontSprite = work->front ? SPRITE_NEXT_FRONT : SPRITE_NONE;
        backSprite = work->front ? SPRITE_NONE : SPRITE_NEXT_BACK;
        PokedexDetailForm_CreateSprites(param, work, common, frontSprite, backSprite, PLACE_RIGHT, work->next);
        if (frontSprite != SPRITE_NONE) {
            PokedexDetailForm_InitSpriteAnim(work->sprites[SPRITE_NEXT_FRONT].anim, SPRITE_NEXT_FRONT, work);
        }
        if (backSprite != SPRITE_NONE) {
            PokedexDetailForm_InitSpriteAnim(work->sprites[SPRITE_NEXT_BACK].anim, SPRITE_NEXT_BACK, work);
        }
    }
    PokedexDetailForm_ChangeIcon(param, work, common);
    PokedexDetailForm_PrintName(param, work, common);
    PokedexDetailForm_ScrollNextBG(param, work, common);
    PokedexDetailForm_PrintCur(param, work, common);
    PokedexDetailForm_PrintNext(param, work, common);
    PokedexDetailForm_UpdateColorMarks(param, work, common);
    PokedexDetailForm_UpdateSlider(param, work, common);
    PokedexDetailForm_UpdateArrows(param, work, common);
}

// Adds the sprites of the side now shown that have not been loaded yet, and places the others
static void PokedexDetailForm_LoadTurnedSprites(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                                PokedexDetailCommon *common) {
    int frontSprite;
    int backSprite;
    int place;
    VecFx32 pos;

    MultiCellSpriteSystem_SetTCBManager(work->multiCellSpriteSystem, NULL);
    frontSprite = SPRITE_CUR_FRONT;
    if (work->sprites[SPRITE_CUR_FRONT].multiCellSprite != NULL) {
        frontSprite = SPRITE_NONE;
    }
    backSprite = SPRITE_CUR_BACK;
    if (work->sprites[SPRITE_CUR_BACK].multiCellSprite != NULL) {
        backSprite = SPRITE_NONE;
    }
    if (work->front) {
        backSprite = SPRITE_NONE;
    } else {
        frontSprite = SPRITE_NONE;
    }
    place = PLACE_SINGLE;
    if (PokedexDetailForm_IsComparing(work)) {
        place = PLACE_LEFT;
    }
    PokedexDetailForm_CreateSprites(param, work, common, frontSprite, backSprite, place, work->cur);
    if (frontSprite != SPRITE_NONE) {
        PokedexDetailForm_InitSpriteAnim(work->sprites[SPRITE_CUR_FRONT].anim, SPRITE_CUR_FRONT, work);
    } else if (work->sprites[SPRITE_CUR_FRONT].multiCellSprite != NULL) {
        PokedexDetailForm_GetPlacePosition(&work->sprites[SPRITE_CUR_FRONT], place, &pos);
        MultiCellSprite_SetPosition(work->sprites[SPRITE_CUR_FRONT].multiCellSprite, &pos);
    }
    if (backSprite != SPRITE_NONE) {
        PokedexDetailForm_InitSpriteAnim(work->sprites[SPRITE_CUR_BACK].anim, SPRITE_CUR_BACK, work);
    } else if (work->sprites[SPRITE_CUR_BACK].multiCellSprite != NULL) {
        PokedexDetailForm_GetPlacePosition(&work->sprites[SPRITE_CUR_BACK], place, &pos);
        MultiCellSprite_SetPosition(work->sprites[SPRITE_CUR_BACK].multiCellSprite, &pos);
    }
    if (PokedexDetailForm_IsComparing(work)) {
        frontSprite = SPRITE_NEXT_FRONT;
        if (work->sprites[SPRITE_NEXT_FRONT].multiCellSprite != NULL) {
            frontSprite = SPRITE_NONE;
        }
        backSprite = SPRITE_NEXT_BACK;
        if (work->sprites[SPRITE_NEXT_BACK].multiCellSprite != NULL) {
            backSprite = SPRITE_NONE;
        }
        PokedexDetailForm_CreateSprites(param, work, common, frontSprite, backSprite, PLACE_RIGHT, work->next);
        if (frontSprite != SPRITE_NONE) {
            PokedexDetailForm_InitSpriteAnim(work->sprites[SPRITE_NEXT_FRONT].anim, SPRITE_NEXT_FRONT, work);
        } else if (work->sprites[SPRITE_NEXT_FRONT].multiCellSprite != NULL) {
            PokedexDetailForm_GetPlacePosition(&work->sprites[SPRITE_NEXT_FRONT], PLACE_RIGHT, &pos);
            MultiCellSprite_SetPosition(work->sprites[SPRITE_NEXT_FRONT].multiCellSprite, &pos);
        }
        if (backSprite != SPRITE_NONE) {
            PokedexDetailForm_InitSpriteAnim(work->sprites[SPRITE_NEXT_BACK].anim, SPRITE_NEXT_BACK, work);
        } else if (work->sprites[SPRITE_NEXT_BACK].multiCellSprite != NULL) {
            PokedexDetailForm_GetPlacePosition(&work->sprites[SPRITE_NEXT_BACK], PLACE_RIGHT, &pos);
            MultiCellSprite_SetPosition(work->sprites[SPRITE_NEXT_BACK].multiCellSprite, &pos);
        }
    }
    MultiCellSpriteSystem_SetTCBManager(work->multiCellSpriteSystem, work->tcbManager);
    if (work->mode == FORM_MODE_SINGLE) {
        work->slideFromRight = TRUE;
        PokedexDetailForm_PlaceNext(param, work, common);
    }
}

// Adds every sprite not loaded yet, to play their animations
static void PokedexDetailForm_LoadAllSprites(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                             PokedexDetailCommon *common) {
    int frontSprite = SPRITE_CUR_FRONT;
    int backSprite;
    int place;
    VecFx32 pos;

    MultiCellSpriteSystem_SetTCBManager(work->multiCellSpriteSystem, NULL);
    if (work->sprites[SPRITE_CUR_FRONT].multiCellSprite != NULL) {
        frontSprite = SPRITE_NONE;
    }
    backSprite = SPRITE_CUR_BACK;
    if (work->sprites[SPRITE_CUR_BACK].multiCellSprite != NULL) {
        backSprite = SPRITE_NONE;
    }
    place = PLACE_SINGLE;
    if (PokedexDetailForm_IsComparing(work)) {
        place = PLACE_LEFT;
    }
    PokedexDetailForm_CreateSprites(param, work, common, frontSprite, backSprite, place, work->cur);
    if (frontSprite != SPRITE_NONE) {
        PokedexDetailForm_InitSpriteAnim(work->sprites[SPRITE_CUR_FRONT].anim, SPRITE_CUR_FRONT, work);
    } else {
        PokedexDetailForm_GetPlacePosition(&work->sprites[SPRITE_CUR_FRONT], place, &pos);
        MultiCellSprite_SetPosition(work->sprites[SPRITE_CUR_FRONT].multiCellSprite, &pos);
    }
    if (backSprite != SPRITE_NONE) {
        PokedexDetailForm_InitSpriteAnim(work->sprites[SPRITE_CUR_BACK].anim, SPRITE_CUR_BACK, work);
    } else {
        PokedexDetailForm_GetPlacePosition(&work->sprites[SPRITE_CUR_BACK], place, &pos);
        MultiCellSprite_SetPosition(work->sprites[SPRITE_CUR_BACK].multiCellSprite, &pos);
    }
    frontSprite = SPRITE_NEXT_FRONT;
    if (work->sprites[SPRITE_NEXT_FRONT].multiCellSprite != NULL) {
        frontSprite = SPRITE_NONE;
    }
    backSprite = SPRITE_NEXT_BACK;
    if (work->sprites[SPRITE_NEXT_BACK].multiCellSprite != NULL) {
        backSprite = SPRITE_NONE;
    }
    PokedexDetailForm_CreateSprites(param, work, common, frontSprite, backSprite, PLACE_RIGHT, work->next);
    if (frontSprite != SPRITE_NONE) {
        PokedexDetailForm_InitSpriteAnim(work->sprites[SPRITE_NEXT_FRONT].anim, SPRITE_NEXT_FRONT, work);
    } else {
        PokedexDetailForm_GetPlacePosition(&work->sprites[SPRITE_NEXT_FRONT], PLACE_RIGHT, &pos);
        MultiCellSprite_SetPosition(work->sprites[SPRITE_NEXT_FRONT].multiCellSprite, &pos);
    }
    if (backSprite != SPRITE_NONE) {
        PokedexDetailForm_InitSpriteAnim(work->sprites[SPRITE_NEXT_BACK].anim, SPRITE_NEXT_BACK, work);
    } else {
        PokedexDetailForm_GetPlacePosition(&work->sprites[SPRITE_NEXT_BACK], PLACE_RIGHT, &pos);
        MultiCellSprite_SetPosition(work->sprites[SPRITE_NEXT_BACK].multiCellSprite, &pos);
    }
    MultiCellSpriteSystem_SetTCBManager(work->multiCellSpriteSystem, work->tcbManager);
    if (work->mode == FORM_MODE_SINGLE) {
        work->slideFromRight = TRUE;
        PokedexDetailForm_PlaceNext(param, work, common);
    }
}

static void PokedexDetailForm_ChangeNext(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                         PokedexDetailCommon *common) {
    int frontSprite;
    int backSprite;

    PokedexDetailForm_FreeSprite(&work->sprites[SPRITE_NEXT_FRONT], work->multiCellSpriteSystem);
    PokedexDetailForm_FreeSprite(&work->sprites[SPRITE_NEXT_BACK], work->multiCellSpriteSystem);
    frontSprite = work->front ? SPRITE_NEXT_FRONT : SPRITE_NONE;
    backSprite = work->front ? SPRITE_NONE : SPRITE_NEXT_BACK;
    PokedexDetailForm_CreateSprites(param, work, common, frontSprite, backSprite, PLACE_RIGHT, work->next);
    if (frontSprite != SPRITE_NONE) {
        PokedexDetailForm_InitSpriteAnim(work->sprites[SPRITE_NEXT_FRONT].anim, SPRITE_NEXT_FRONT, work);
    }
    if (backSprite != SPRITE_NONE) {
        PokedexDetailForm_InitSpriteAnim(work->sprites[SPRITE_NEXT_BACK].anim, SPRITE_NEXT_BACK, work);
    }
    PokedexDetailForm_PrintNext(param, work, common);
    PokedexDetailForm_UpdateColorMarks(param, work, common);
}

static void PokedexDetailForm_ChangeIcon(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                         PokedexDetailCommon *common) {
    if (work->iconActors[work->icon] != NULL) {
        CellActor_SetVisible(work->iconActors[work->icon], FALSE);
    }
    work->icon = (work->icon + 1) % 2;
    // Frees the other icon as the screen's exit does, testing it again
    if (work->iconActors[work->icon] != NULL) {
        if (work->iconActors[work->icon] != NULL) {
            PokedexDetailForm_FreeIcon(work->iconChars[work->icon], work->iconActors[work->icon]);
        }
        work->iconActors[work->icon] = NULL;
    }
    PokedexDetailForm_CreateCurIcon(param, work, common, work->cur);
}

static void PokedexDetailForm_CheckInput(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                         PokedexDetailCommon *common) {
    PokedexDetailTouchbar *touchbar = PokedexDetailCommon_GetTouchbar(common);

    switch (work->mode) {
    case FORM_MODE_SINGLE:
        if (work->inputEnabled) {
            FormButton input = PokedexDetailForm_GetButtonInput(param, work, common);

            if (input != BUTTON_NONE) {
                switch (input) {
                case BUTTON_TURN:
                    PokedexDetailForm_Turn(param, work, common);
                    break;
                case BUTTON_PLAY: {
                    u8 i;

                    PokedexDetailForm_LoadAllSprites(param, work, common);
                    for (i = 0; i < SPRITE_COUNT; i++) {
                        PokedexDetailForm_PlaySpriteAnim(&work->sprites[i]);
                    }
                    break;
                }
                case BUTTON_ARROW_L:
                    work->slideFromRight = TRUE;
                    PokedexDetailForm_StepNext(param, work, common);
                    PokedexDetailForm_SetMode(param, work, common, FORM_MODE_SLIDE);
                    break;
                case BUTTON_ARROW_R:
                    work->slideFromRight = FALSE;
                    PokedexDetailForm_StepNext(param, work, common);
                    PokedexDetailForm_SetMode(param, work, common, FORM_MODE_SLIDE);
                    break;
                }
            } else {
                BOOL open = FALSE;
                BOOL touch;

                if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
                    open = TRUE;
                    touch = FALSE;
                } else {
                    u32 x;
                    u32 y;

                    if (GFL_HIDGetTouchPressedPoint(&x, &y) && y < 168) {
                        open = TRUE;
                        touch = TRUE;
                    }
                }
                if (open && work->count >= 2) {
                    if ((work->front && work->sprites[SPRITE_NEXT_FRONT].multiCellSprite == NULL) ||
                        (!work->front && work->sprites[SPRITE_NEXT_BACK].multiCellSprite == NULL)) {
                        PokedexDetailForm_LoadNext(param, work, common);
                        work->slideFromRight = TRUE;
                        PokedexDetailForm_PlaceNext(param, work, common);
                    }
                    PokedexDetailForm_SetMode(param, work, common, FORM_MODE_OPEN);
                    GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                    GCTX_HIDSetUsingTouch(touch);
                    PokedexDetailTouchbar_SetActive(touchbar, FALSE);
                }
            }
        }
        break;
    case FORM_MODE_COMPARE:
        if (!PokedexDetailTouchbar_IsFormButtonTriggered(touchbar) && work->inputEnabled && !work->dragging) {
            FormButton input = PokedexDetailForm_GetButtonInput(param, work, common);

            if (input != BUTTON_NONE) {
                switch (input) {
                case BUTTON_TURN:
                    PokedexDetailForm_Turn(param, work, common);
                    break;
                case BUTTON_PLAY: {
                    u8 i;

                    PokedexDetailForm_LoadAllSprites(param, work, common);
                    for (i = 0; i < SPRITE_COUNT; i++) {
                        PokedexDetailForm_PlaySpriteAnim(&work->sprites[i]);
                    }
                    break;
                }
                }
            }
        }
        break;
    }
}

static void PokedexDetailForm_SetMode(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                      PokedexDetailCommon *common, int mode) {
    PokedexDetailTouchbar *touchbar = PokedexDetailCommon_GetTouchbar(common);
    PokedexDetailHeadbar *headbar = PokedexDetailCommon_GetHeadbar(common);
    BOOL changed = FALSE;

    switch (work->mode) {
    case FORM_MODE_SINGLE:
        switch (mode) {
        case FORM_MODE_SLIDE:
            if (work->slide == FORM_SLIDE_NONE) {
                PokedexDetailForm_StopSpriteAnim(&work->sprites[SPRITE_NEXT_FRONT]);
                PokedexDetailForm_StopSpriteAnim(&work->sprites[SPRITE_NEXT_BACK]);
                work->slide = FORM_SLIDE_MOVING;
            }
            break;
        case FORM_MODE_OPEN:
            work->currentInPlace = FALSE;
            work->nextInPlace = FALSE;
            if (work->count >= 2) {
                work->slideFromRight = TRUE;
                PokedexDetailForm_PlaceNext(param, work, common);
            }
            break;
        }
        break;
    case FORM_MODE_SLIDE:
        if (mode == FORM_MODE_SINGLE && work->pushed == BUTTON_NONE) {
            PokedexDetailTouchbar_SetActive(touchbar, TRUE);
        }
        break;
    case FORM_MODE_OPEN:
        if (mode == FORM_MODE_OPENED) {
            PokedexDetailTouchbar_SetVisibleAll(touchbar, FALSE);
        }
        break;
    case FORM_MODE_OPENED:
        if (mode == FORM_MODE_COMPARE) {
            VecFx32 pos;

            changed = TRUE;
            if (work->count >= 2) {
                if (work->sprites[SPRITE_CUR_FRONT].multiCellSprite != NULL) {
                    PokedexDetailForm_GetPlacePosition(&work->sprites[SPRITE_CUR_FRONT], PLACE_LEFT, &pos);
                    MultiCellSprite_SetPosition(work->sprites[SPRITE_CUR_FRONT].multiCellSprite, &pos);
                }
                if (work->sprites[SPRITE_CUR_BACK].multiCellSprite != NULL) {
                    PokedexDetailForm_GetPlacePosition(&work->sprites[SPRITE_CUR_BACK], PLACE_LEFT, &pos);
                    MultiCellSprite_SetPosition(work->sprites[SPRITE_CUR_BACK].multiCellSprite, &pos);
                }
                if (work->sprites[SPRITE_NEXT_FRONT].multiCellSprite != NULL) {
                    PokedexDetailForm_GetPlacePosition(&work->sprites[SPRITE_NEXT_FRONT], PLACE_RIGHT, &pos);
                    MultiCellSprite_SetPosition(work->sprites[SPRITE_NEXT_FRONT].multiCellSprite, &pos);
                }
                if (work->sprites[SPRITE_NEXT_BACK].multiCellSprite != NULL) {
                    PokedexDetailForm_GetPlacePosition(&work->sprites[SPRITE_NEXT_BACK], PLACE_RIGHT, &pos);
                    MultiCellSprite_SetPosition(work->sprites[SPRITE_NEXT_BACK].multiCellSprite, &pos);
                }
            }
            PokedexDetailTouchbar_SetType(touchbar, POKEDEX_DETAIL_TOUCHBAR_FORM, POKEDEX_DETAIL_PAGE_FORM - 1,
                                          PokedexDetailCommon_GetCount(common) > 1 ? TRUE : FALSE);
            if (work->count >= 3) {
                PokedexDetailTouchbar_SetFormArrowsVisible(touchbar, TRUE);
            } else {
                PokedexDetailTouchbar_SetFormArrowsVisible(touchbar, FALSE);
            }
            PokedexDetailHeadbar_SetTitle(headbar, 4);
        }
        break;
    case FORM_MODE_COMPARE:
        switch (mode) {
        case FORM_MODE_SELECT:
            if (!work->selectMoving) {
                work->selectMoving = TRUE;
                work->selectTime = 0;
            }
            break;
        case FORM_MODE_CLOSE:
            work->currentInPlace = FALSE;
            work->nextInPlace = FALSE;
            break;
        }
        break;
    case FORM_MODE_SELECT:
        if (mode == FORM_MODE_COMPARE && work->selectPending) {
            work->selectMoved = TRUE;
            if (work->selectButtonDone) {
                work->selectPending = FALSE;
                PokedexDetailTouchbar_Unlock(touchbar);
            }
        }
        break;
    case FORM_MODE_CLOSE:
        if (mode == FORM_MODE_CLOSED) {
            PokedexDetailTouchbar_SetVisibleAll(touchbar, FALSE);
        }
        break;
    case FORM_MODE_CLOSED:
        if (mode == FORM_MODE_SINGLE) {
            VecFx32 pos;

            changed = TRUE;
            if (work->count >= 2) {
                if (work->sprites[SPRITE_CUR_FRONT].multiCellSprite != NULL) {
                    PokedexDetailForm_GetPlacePosition(&work->sprites[SPRITE_CUR_FRONT], PLACE_SINGLE, &pos);
                    MultiCellSprite_SetPosition(work->sprites[SPRITE_CUR_FRONT].multiCellSprite, &pos);
                }
                if (work->sprites[SPRITE_CUR_BACK].multiCellSprite != NULL) {
                    PokedexDetailForm_GetPlacePosition(&work->sprites[SPRITE_CUR_BACK], PLACE_SINGLE, &pos);
                    MultiCellSprite_SetPosition(work->sprites[SPRITE_CUR_BACK].multiCellSprite, &pos);
                }
                PokedexDetailForm_GetBesidePosition(
                    work->sprites[work->front ? SPRITE_CUR_FRONT : SPRITE_CUR_BACK].multiCellSprite, &pos);
                if (work->sprites[SPRITE_NEXT_FRONT].multiCellSprite != NULL) {
                    PokedexDetailForm_GetPlacePosition(&work->sprites[SPRITE_NEXT_FRONT], PLACE_RIGHT, &pos);
                    MultiCellSprite_SetPosition(work->sprites[SPRITE_NEXT_FRONT].multiCellSprite, &pos);
                }
                if (work->sprites[SPRITE_NEXT_BACK].multiCellSprite != NULL) {
                    PokedexDetailForm_GetPlacePosition(&work->sprites[SPRITE_NEXT_BACK], PLACE_RIGHT, &pos);
                    MultiCellSprite_SetPosition(work->sprites[SPRITE_NEXT_BACK].multiCellSprite, &pos);
                }
            }
            PokedexDetailTouchbar_SetType(touchbar, POKEDEX_DETAIL_TOUCHBAR_GENERAL, POKEDEX_DETAIL_PAGE_FORM - 1,
                                          PokedexDetailCommon_GetCount(common) > 1 ? TRUE : FALSE);
            PokedexDetailTouchbar_SetCheck(
                touchbar,
                GameData_IsShortcutRegistered(PokedexDetailCommon_GetGameData(common), SHORTCUT_POKEDEX_FORM));
            PokedexDetailHeadbar_SetTitle(headbar, 3);
            if (work->count >= 2) {
                work->slideFromRight = TRUE;
                PokedexDetailForm_PlaceNext(param, work, common);
            }
        }
        break;
    }

    work->mode = mode;
    if (changed) {
        PokedexDetailForm_ScrollNextBG(param, work, common);
        PokedexDetailForm_PrintNext(param, work, common);
        PokedexDetailForm_UpdateColorMarks(param, work, common);
        PokedexDetailForm_UpdateSlider(param, work, common);
        PokedexDetailForm_UpdateArrows(param, work, common);
        work->pushed = BUTTON_NONE;
        PokedexDetailTouchbar_SetActive(touchbar, TRUE);
    }
}

static void PokedexDetailForm_CreateActors(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                           PokedexDetailCommon *common) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEDEX_GRA, param->heapId);
    u8 i;

    work->resources[POKEDEX_DETAIL_FORM_RESOURCE_MAIN_PALETTE] =
        CellActorSystem_LoadPlttRange(arc, 3, CELL_ACTOR_VRAM_MAIN, 0, 0, 3, param->heapId);
    work->resources[POKEDEX_DETAIL_FORM_RESOURCE_MAIN_CHARS] =
        CellActorSystem_LoadChars(arc, 13, FALSE, CELL_ACTOR_VRAM_MAIN, param->heapId);
    work->resources[POKEDEX_DETAIL_FORM_RESOURCE_MAIN_CELL_ANIMS] =
        CellActorSystem_LoadCellAnims(arc, 28, 45, param->heapId);
    work->resources[POKEDEX_DETAIL_FORM_RESOURCE_COLOR_PALETTE] =
        CellActorSystem_LoadPlttRange(arc, 0, CELL_ACTOR_VRAM_MAIN, 0x60, 0, 1, param->heapId);
    work->resources[POKEDEX_DETAIL_FORM_RESOURCE_COLOR_CHARS] =
        CellActorSystem_LoadChars(arc, 10, FALSE, CELL_ACTOR_VRAM_MAIN, param->heapId);
    work->resources[POKEDEX_DETAIL_FORM_RESOURCE_COLOR_CELL_ANIMS] =
        CellActorSystem_LoadCellAnims(arc, 27, 44, param->heapId);
    work->resources[POKEDEX_DETAIL_FORM_RESOURCE_ARROW_PALETTE] =
        CellActorSystem_LoadPlttRange(arc, 6, CELL_ACTOR_VRAM_MAIN, 0x80, 0, 2, param->heapId);
    work->resources[POKEDEX_DETAIL_FORM_RESOURCE_ARROW_CHARS] =
        CellActorSystem_LoadChars(arc, 16, FALSE, CELL_ACTOR_VRAM_MAIN, param->heapId);
    work->resources[POKEDEX_DETAIL_FORM_RESOURCE_ARROW_CELL_ANIMS] =
        CellActorSystem_LoadCellAnims(arc, 30, 47, param->heapId);
    GFL_ArcToolFree(arc);

    for (i = 0; i < ACTOR_COUNT; i++) {
        CellActorSetup setup;

        MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
        setup.x = POKEDEX_DETAIL_FORM_ACTORS[i].x;
        setup.y = POKEDEX_DETAIL_FORM_ACTORS[i].y;
        setup.sequence = POKEDEX_DETAIL_FORM_ACTORS[i].sequence;
        setup.priority = POKEDEX_DETAIL_FORM_ACTORS[i].priority;
        setup.bgPriority = POKEDEX_DETAIL_FORM_ACTORS[i].bgPriority;
        work->actors[i] = CellActor_Create(work->unit, work->resources[POKEDEX_DETAIL_FORM_ACTORS[i].chars],
                                           work->resources[POKEDEX_DETAIL_FORM_ACTORS[i].palette],
                                           work->resources[POKEDEX_DETAIL_FORM_ACTORS[i].cellAnims], &setup,
                                           CELL_ACTOR_SURFACE_MAIN, param->heapId);
        CellActor_SetAutoAnim(work->actors[i], TRUE);
        CellActor_SetVisible(work->actors[i], FALSE);
        CellActor_SetObjMode(work->actors[i], 1);
    }

    work->buttons[BUTTON_TURN].x = 64;
    work->buttons[BUTTON_TURN].y = 152;
    work->buttons[BUTTON_TURN].chars = POKEDEX_DETAIL_FORM_RESOURCE_MAIN_CHARS;
    work->buttons[BUTTON_TURN].palette = POKEDEX_DETAIL_FORM_RESOURCE_MAIN_PALETTE;
    work->buttons[BUTTON_TURN].cellAnims = POKEDEX_DETAIL_FORM_RESOURCE_MAIN_CELL_ANIMS;
    work->buttons[BUTTON_TURN].rectX = 64;
    work->buttons[BUTTON_TURN].rectY = 152;
    work->buttons[BUTTON_TURN].rectWidth = 64;
    work->buttons[BUTTON_TURN].rectHeight = 16;
    work->buttons[BUTTON_TURN].activeAnim = 24;
    work->buttons[BUTTON_TURN].pushedAnim = 26;
    work->buttons[BUTTON_TURN].key = PAD_BUTTON_SELECT;
    work->buttons[BUTTON_TURN].se = SEQ_SE_DECIDE1;
    work->buttons[BUTTON_TURN].state = BUTTON_STATE_NONE;
    work->buttons[BUTTON_TURN].actor = NULL;

    work->buttons[BUTTON_PLAY].x = 128;
    work->buttons[BUTTON_PLAY].y = 152;
    work->buttons[BUTTON_PLAY].chars = POKEDEX_DETAIL_FORM_RESOURCE_MAIN_CHARS;
    work->buttons[BUTTON_PLAY].palette = POKEDEX_DETAIL_FORM_RESOURCE_MAIN_PALETTE;
    work->buttons[BUTTON_PLAY].cellAnims = POKEDEX_DETAIL_FORM_RESOURCE_MAIN_CELL_ANIMS;
    work->buttons[BUTTON_PLAY].rectX = 128;
    work->buttons[BUTTON_PLAY].rectY = 152;
    work->buttons[BUTTON_PLAY].rectWidth = 64;
    work->buttons[BUTTON_PLAY].rectHeight = 16;
    work->buttons[BUTTON_PLAY].activeAnim = 23;
    work->buttons[BUTTON_PLAY].pushedAnim = 25;
    work->buttons[BUTTON_PLAY].key = PAD_BUTTON_START;
    work->buttons[BUTTON_PLAY].se = SEQ_SE_DECIDE1;
    work->buttons[BUTTON_PLAY].state = BUTTON_STATE_NONE;
    work->buttons[BUTTON_PLAY].actor = NULL;

    work->buttons[BUTTON_ARROW_L].x = 128;
    work->buttons[BUTTON_ARROW_L].y = 96;
    work->buttons[BUTTON_ARROW_L].chars = POKEDEX_DETAIL_FORM_RESOURCE_ARROW_CHARS;
    work->buttons[BUTTON_ARROW_L].palette = POKEDEX_DETAIL_FORM_RESOURCE_ARROW_PALETTE;
    work->buttons[BUTTON_ARROW_L].cellAnims = POKEDEX_DETAIL_FORM_RESOURCE_ARROW_CELL_ANIMS;
    work->buttons[BUTTON_ARROW_L].rectX = 0;
    work->buttons[BUTTON_ARROW_L].rectY = 0;
    work->buttons[BUTTON_ARROW_L].rectWidth = 24;
    work->buttons[BUTTON_ARROW_L].rectHeight = 16;
    work->buttons[BUTTON_ARROW_L].activeAnim = 4;
    work->buttons[BUTTON_ARROW_L].pushedAnim = 5;
    work->buttons[BUTTON_ARROW_L].key = PAD_BUTTON_L;
    work->buttons[BUTTON_ARROW_L].se = SEQ_SE_SELECT3;
    work->buttons[BUTTON_ARROW_L].state = BUTTON_STATE_NONE;
    work->buttons[BUTTON_ARROW_L].actor = NULL;

    work->buttons[BUTTON_ARROW_R].x = 228;
    work->buttons[BUTTON_ARROW_R].y = 96;
    work->buttons[BUTTON_ARROW_R].chars = POKEDEX_DETAIL_FORM_RESOURCE_ARROW_CHARS;
    work->buttons[BUTTON_ARROW_R].palette = POKEDEX_DETAIL_FORM_RESOURCE_ARROW_PALETTE;
    work->buttons[BUTTON_ARROW_R].cellAnims = POKEDEX_DETAIL_FORM_RESOURCE_ARROW_CELL_ANIMS;
    work->buttons[BUTTON_ARROW_R].rectX = 232;
    work->buttons[BUTTON_ARROW_R].rectY = 0;
    work->buttons[BUTTON_ARROW_R].rectWidth = 24;
    work->buttons[BUTTON_ARROW_R].rectHeight = 16;
    work->buttons[BUTTON_ARROW_R].activeAnim = 2;
    work->buttons[BUTTON_ARROW_R].pushedAnim = 3;
    work->buttons[BUTTON_ARROW_R].key = PAD_BUTTON_R;
    work->buttons[BUTTON_ARROW_R].se = SEQ_SE_SELECT3;
    work->buttons[BUTTON_ARROW_R].state = BUTTON_STATE_NONE;
    work->buttons[BUTTON_ARROW_R].actor = NULL;

    for (i = 0; i < BUTTON_COUNT; i++) {
        CellActorSetup setup;

        MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
        setup.x = work->buttons[i].x;
        setup.y = work->buttons[i].y;
        setup.sequence = work->buttons[i].activeAnim;
        setup.priority = 0;
        setup.bgPriority = 3;
        work->buttons[i].actor = CellActor_Create(
            work->unit, work->resources[work->buttons[i].chars], work->resources[work->buttons[i].palette],
            work->resources[work->buttons[i].cellAnims], &setup, CELL_ACTOR_SURFACE_MAIN, param->heapId);
        CellActor_SetAutoAnim(work->buttons[i].actor, TRUE);
        CellActor_SetObjMode(work->buttons[i].actor, 1);
    }
    work->pushed = BUTTON_NONE;
}

static void PokedexDetailForm_FreeActors(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                         PokedexDetailCommon *common) {
    u8 i;

    for (i = 0; i < BUTTON_COUNT; i++) {
        CellActor_Delete(work->buttons[i].actor);
    }
    for (i = 0; i < ACTOR_COUNT; i++) {
        CellActor_Delete(work->actors[i]);
    }
    CellActorSystem_FreePltt(work->resources[POKEDEX_DETAIL_FORM_RESOURCE_MAIN_PALETTE]);
    CellActorSystem_FreeChars(work->resources[POKEDEX_DETAIL_FORM_RESOURCE_MAIN_CHARS]);
    CellActorSystem_FreeCellAnims(work->resources[POKEDEX_DETAIL_FORM_RESOURCE_MAIN_CELL_ANIMS]);
    CellActorSystem_FreePltt(work->resources[POKEDEX_DETAIL_FORM_RESOURCE_COLOR_PALETTE]);
    CellActorSystem_FreeChars(work->resources[POKEDEX_DETAIL_FORM_RESOURCE_COLOR_CHARS]);
    CellActorSystem_FreeCellAnims(work->resources[POKEDEX_DETAIL_FORM_RESOURCE_COLOR_CELL_ANIMS]);
    CellActorSystem_FreePltt(work->resources[POKEDEX_DETAIL_FORM_RESOURCE_ARROW_PALETTE]);
    CellActorSystem_FreeChars(work->resources[POKEDEX_DETAIL_FORM_RESOURCE_ARROW_CHARS]);
    CellActorSystem_FreeCellAnims(work->resources[POKEDEX_DETAIL_FORM_RESOURCE_ARROW_CELL_ANIMS]);
}

// The button pushed with its key or touched, which starts its animation
static FormButton PokedexDetailForm_GetButtonInput(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                                   PokedexDetailCommon *common) {
    PokedexDetailTouchbar *touchbar = PokedexDetailCommon_GetTouchbar(common);
    FormButton button = BUTTON_NONE;
    BOOL touch;
    u8 i;

    if (button == BUTTON_NONE) {
        for (i = 0; i < BUTTON_COUNT; i++) {
            if (CellActor_IsVisible(work->buttons[i].actor)) {
                if (GCTX_HIDGetPressedKeys() & work->buttons[i].key) {
                    touch = FALSE;
                    button = i;
                    break;
                }
                // The arrows repeat while their keys are held
                if ((i == BUTTON_ARROW_L || i == BUTTON_ARROW_R) && (GCTX_HIDGetTypedKeys() & work->buttons[i].key)) {
                    touch = FALSE;
                    button = i;
                    break;
                }
            }
        }
    }
    if (button == BUTTON_NONE) {
        u32 x;
        u32 y;

        if (GFL_HIDGetTouchPressedPoint(&x, &y)) {
            for (i = 0; i < BUTTON_COUNT; i++) {
                if (CellActor_IsVisible(work->buttons[i].actor) && work->buttons[i].rectX <= x &&
                    x < work->buttons[i].rectX + work->buttons[i].rectWidth && work->buttons[i].rectY <= y &&
                    y < work->buttons[i].rectY + work->buttons[i].rectHeight) {
                    touch = TRUE;
                    button = i;
                    break;
                }
            }
        }
    }
    if (button != BUTTON_NONE) {
        if (work->pushed != BUTTON_NONE) {
            button = BUTTON_BUSY;
        } else {
            int other;

            GCTX_HIDSetUsingTouch(touch);
            PokedexDetailTouchbar_SetActive(touchbar, FALSE);
            work->buttons[button].state = BUTTON_STATE_PUSHED;
            CellActor_SetSequence(work->buttons[button].actor, work->buttons[button].pushedAnim);
            GFL_SoundSEPlay(work->buttons[button].se);
            // Pushing one arrow greys out the other
            other = BUTTON_NONE;
            if (button == BUTTON_ARROW_L) {
                other = BUTTON_ARROW_R;
            } else if (button == BUTTON_ARROW_R) {
                other = BUTTON_ARROW_L;
            }
            if (other != BUTTON_NONE) {
                CellActor_SetAutoAnim(work->buttons[other].actor, FALSE);
                CellActor_SetAnimTime(work->buttons[other].actor, 0);
            }
            work->pushed = button;
        }
    }
    return button;
}

static void PokedexDetailForm_UpdateArrows(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                           PokedexDetailCommon *common) {
    BOOL visible = FALSE;

    switch (work->mode) {
    case FORM_MODE_SINGLE:
        if (work->count >= 2) {
            visible = TRUE;
        }
        break;
    case FORM_MODE_COMPARE:
        break;
    }
    if (visible) {
        CellActor_SetVisible(work->buttons[BUTTON_ARROW_L].actor, TRUE);
        CellActor_SetVisible(work->buttons[BUTTON_ARROW_R].actor, TRUE);
    } else {
        CellActor_SetVisible(work->buttons[BUTTON_ARROW_L].actor, FALSE);
        CellActor_SetVisible(work->buttons[BUTTON_ARROW_R].actor, FALSE);
    }
}

static void PokedexDetailForm_UpdateButtons(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                            PokedexDetailCommon *common) {
    PokedexDetailTouchbar *touchbar = PokedexDetailCommon_GetTouchbar(common);

    if (work->pushed != BUTTON_NONE) {
        switch (work->buttons[work->pushed].state) {
        case BUTTON_STATE_NONE:
            break;
        case BUTTON_STATE_PUSHED:
            work->buttons[work->pushed].state = BUTTON_STATE_ANIMATING;
            break;
        case BUTTON_STATE_ANIMATING:
            if (!CellActor_IsAnimActive(work->buttons[work->pushed].actor)) {
                work->buttons[work->pushed].state = BUTTON_STATE_DONE;
            }
            break;
        case BUTTON_STATE_DONE: {
            int other;

            CellActor_SetSequence(work->buttons[work->pushed].actor, work->buttons[work->pushed].activeAnim);
            work->buttons[work->pushed].state = BUTTON_STATE_NONE;
            other = BUTTON_NONE;
            if (work->pushed == BUTTON_ARROW_L) {
                other = BUTTON_ARROW_R;
            } else if (work->pushed == BUTTON_ARROW_R) {
                other = BUTTON_ARROW_L;
            }
            if (other != BUTTON_NONE && work->buttons[other].state == BUTTON_STATE_NONE) {
                CellActor_SetAutoAnim(work->buttons[other].actor, TRUE);
                CellActor_SetSequence(work->buttons[other].actor, work->buttons[other].activeAnim);
            }
            work->pushed = BUTTON_NONE;
            if (work->mode == FORM_MODE_SINGLE || work->mode == FORM_MODE_COMPARE) {
                PokedexDetailTouchbar_SetActive(touchbar, TRUE);
            }
            break;
        }
        }
    }
}

// Shows whether the entries shown are in their shiny colors
static void PokedexDetailForm_UpdateColorMarks(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                               PokedexDetailCommon *common) {
    MarkState showCur = MARK_SHOWN;
    MarkState showNext = MARK_HIDDEN;
    CellActorPosition pos;

    switch (work->mode) {
    case FORM_MODE_SINGLE:
        break;
    case FORM_MODE_COMPARE:
        if (work->count >= 2) {
            showNext = MARK_SHOWN;
        }
        break;
    }
    if (showCur && showNext) {
        pos.x = 0;
        pos.y = 0;
        CellActor_SetSurfacePosition(work->actors[ACTOR_COLOR_CUR], &pos, CELL_ACTOR_SURFACE_MAIN);
        pos.x = 128;
        pos.y = 0;
        CellActor_SetSurfacePosition(work->actors[ACTOR_COLOR_NEXT], &pos, CELL_ACTOR_SURFACE_MAIN);
    } else if (showCur) {
        pos.x = 64;
        pos.y = 0;
        CellActor_SetSurfacePosition(work->actors[ACTOR_COLOR_CUR], &pos, CELL_ACTOR_SURFACE_MAIN);
    }
    {
        u8 anim = work->entries[work->cur].color == ENTRY_COLOR_RARE ? 1 : 0;

        CellActor_SetVisible(work->actors[ACTOR_COLOR_CUR], TRUE);
        CellActor_SetSequence(work->actors[ACTOR_COLOR_CUR], anim);
    }
    if (showNext) {
        u8 anim = work->entries[work->next].color == ENTRY_COLOR_RARE ? 1 : 0;

        CellActor_SetVisible(work->actors[ACTOR_COLOR_NEXT], TRUE);
        CellActor_SetSequence(work->actors[ACTOR_COLOR_NEXT], anim);
    } else {
        CellActor_SetVisible(work->actors[ACTOR_COLOR_NEXT], FALSE);
    }
}

static void PokedexDetailForm_UpdateSlider(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                           PokedexDetailCommon *common) {
    BOOL visible = FALSE;

    switch (work->mode) {
    case FORM_MODE_SINGLE:
        break;
    case FORM_MODE_COMPARE:
        if (work->count >= 3) {
            visible = TRUE;
        }
        break;
    }
    if (visible) {
        u8 x;
        CellActorPosition pos;

        PokedexDetailForm_GetSliderSpan(work->count - 1,
                                        PokedexDetailForm_GetSliderPosition(param, work, common, work->cur, work->next),
                                        NULL, &x, NULL);
        pos.x = x;
        pos.y = SLIDER_KNOB_Y;
        CellActor_SetSurfacePosition(work->actors[ACTOR_SLIDER_KNOB], &pos, CELL_ACTOR_SURFACE_MAIN);
        CellActor_SetVisible(work->actors[ACTOR_SLIDER_BAR], TRUE);
        CellActor_SetVisible(work->actors[ACTOR_SLIDER_KNOB], TRUE);
        work->sliderSnap = FALSE;
        work->sliderActive = FALSE;
        work->dragging = FALSE;
    } else {
        CellActor_SetVisible(work->actors[ACTOR_SLIDER_BAR], FALSE);
        CellActor_SetVisible(work->actors[ACTOR_SLIDER_KNOB], FALSE);
    }
}

static void PokedexDetailForm_CheckSlider(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                          PokedexDetailCommon *common) {
    if (!PokedexDetailTouchbar_IsFormButtonTriggered(PokedexDetailCommon_GetTouchbar(common)) &&
        ((work->mode == FORM_MODE_COMPARE && work->inputEnabled && work->pushed == BUTTON_NONE) ||
         work->sliderActive)) {
        if (!PokedexDetailForm_SnapSlider(param, work, common)) {
            PokedexDetailForm_DragSlider(param, work, common);
        }
    }
}

// Picks the second entry with the slider's knob
static BOOL PokedexDetailForm_DragSlider(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                         PokedexDetailCommon *common) {
    PokedexDetailTouchbar *touchbar = PokedexDetailCommon_GetTouchbar(common);
    BOOL moved = FALSE;
    u32 x;
    u32 y;

    if (work->dragging) {
        if (!GFL_HIDGetTouchHeldPoint(&x, &y)) {
            work->dragging = FALSE;
            PokedexDetailTouchbar_SetActive(touchbar, TRUE);
        }
    } else if (work->count >= 3) {
        if (GFL_HIDGetTouchPressedPoint(&x, &y) && x >= 144 && x <= 231 && y >= 40 && y <= 63) {
            work->dragging = TRUE;
            PokedexDetailTouchbar_SetActive(touchbar, FALSE);
            moved = TRUE;
        }
    }
    if (work->dragging) {
        u16 next = work->next;
        CellActorPosition pos;

        x = MATH_CLAMP(x, SLIDER_X, SLIDER_X + SLIDER_WIDTH - 1);
        pos.x = x;
        pos.y = SLIDER_KNOB_Y;
        CellActor_SetSurfacePosition(work->actors[ACTOR_SLIDER_KNOB], &pos, CELL_ACTOR_SURFACE_MAIN);
        work->next = PokedexDetailForm_GetSliderEntry(param, work, common, work->cur,
                                                      PokedexDetailForm_GetSliderIndex(work->count - 1, x));
        if (next != work->next) {
            PokedexDetailForm_ChangeNext(param, work, common);
            moved = TRUE;
        }
    }
    if (moved) {
        GFL_SoundSEPlay(SEQ_SE_SYS_06);
    }
    if (work->dragging) {
        GCTX_HIDSetUsingTouch(TRUE);
    }
    return work->dragging;
}

static BOOL PokedexDetailForm_SnapSlider(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                         PokedexDetailCommon *common) {
    BOOL snapped = FALSE;

    if (work->sliderSnap) {
        u8 x;
        CellActorPosition pos;

        PokedexDetailForm_GetSliderSpan(work->count - 1,
                                        PokedexDetailForm_GetSliderPosition(param, work, common, work->cur, work->next),
                                        NULL, &x, NULL);
        pos.x = x;
        pos.y = SLIDER_KNOB_Y;
        CellActor_SetSurfacePosition(work->actors[ACTOR_SLIDER_KNOB], &pos, CELL_ACTOR_SURFACE_MAIN);
        snapped = TRUE;
    }
    return snapped;
}

// The span of the slider for one of count entries, and the knob's place in it
static void PokedexDetailForm_GetSliderSpan(u16 count, u16 index, u8 *start, u8 *center, u8 *end) {
    u8 s = index * SLIDER_WIDTH / count + SLIDER_X;
    u8 e = (index + 1) * SLIDER_WIDTH / count + SLIDER_X;
    u8 c;

    if (index == 0) {
        c = s;
    } else if (index == count - 1) {
        c = e - 1;
    } else if (s >= e) {
        c = s;
    } else {
        c = (s + e - 1) / 2;
    }
    if (start != NULL) {
        *start = s;
    }
    if (end != NULL) {
        *end = e;
    }
    if (center != NULL) {
        *center = c;
    }
}

static u16 PokedexDetailForm_GetSliderIndex(u16 count, u8 x) {
    u16 i;
    u8 start;
    u8 center;
    u8 end;

    for (i = 0; i < count; i++) {
        PokedexDetailForm_GetSliderSpan(count, i, &start, &center, &end);
        if (i == 0) {
            if (x < end) {
                break;
            }
        } else if (i == count - 1) {
            break;
        } else if (start <= x && x < end) {
            break;
        }
    }
    return i;
}

// The second entry's place on the slider, which skips the entry in front
static u16 PokedexDetailForm_GetSliderPosition(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                               PokedexDetailCommon *common, u16 cur, u16 next) {
    u16 pos = 0;
    u16 i;

    for (i = 0; i < work->count; i++) {
        if (i == cur) {
            continue;
        }
        if (i == next) {
            break;
        }
        pos++;
    }
    return pos;
}

static u16 PokedexDetailForm_GetSliderEntry(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                            PokedexDetailCommon *common, u16 cur, u16 pos) {
    u16 entry = 0;
    u16 n = 0;
    u16 i;

    for (i = 0; i < work->count; i++) {
        if (i != cur) {
            if (n == pos) {
                entry = i;
                break;
            }
            n++;
        }
    }
    return entry;
}

// The form button's move: the two entries swap places along half a turn, up and down, and the second one becomes the
// one that the Pokédex shows
static void PokedexDetailForm_UpdateSelect(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                           PokedexDetailCommon *common) {
    if (work->selectMoving == TRUE) {
        work->selectTime += SELECT_STEP;
        if (work->selectTime >= SELECT_TIME) {
            work->selectTime = SELECT_TIME;
            work->selectMoving = FALSE;
            PokedexDetailForm_SetMode(param, work, common, FORM_MODE_COMPARE);
            if (work->count >= 2) {
                VecFx32 pos;

                if (work->sprites[SPRITE_NEXT_FRONT].multiCellSprite != NULL) {
                    PokedexDetailForm_GetPlacePosition(&work->sprites[SPRITE_NEXT_FRONT], PLACE_LEFT, &pos);
                    MultiCellSprite_SetPosition(work->sprites[SPRITE_NEXT_FRONT].multiCellSprite, &pos);
                }
                if (work->sprites[SPRITE_NEXT_BACK].multiCellSprite != NULL) {
                    PokedexDetailForm_GetPlacePosition(&work->sprites[SPRITE_NEXT_BACK], PLACE_LEFT, &pos);
                    MultiCellSprite_SetPosition(work->sprites[SPRITE_NEXT_BACK].multiCellSprite, &pos);
                }
                PokedexDetailForm_GetBesidePosition(
                    work->sprites[work->front ? SPRITE_NEXT_FRONT : SPRITE_NEXT_BACK].multiCellSprite, &pos);
                if (work->sprites[SPRITE_CUR_FRONT].multiCellSprite != NULL) {
                    PokedexDetailForm_GetPlacePosition(&work->sprites[SPRITE_CUR_FRONT], PLACE_RIGHT, &pos);
                    MultiCellSprite_SetPosition(work->sprites[SPRITE_CUR_FRONT].multiCellSprite, &pos);
                }
                if (work->sprites[SPRITE_CUR_BACK].multiCellSprite != NULL) {
                    PokedexDetailForm_GetPlacePosition(&work->sprites[SPRITE_CUR_BACK], PLACE_RIGHT, &pos);
                    MultiCellSprite_SetPosition(work->sprites[SPRITE_CUR_BACK].multiCellSprite, &pos);
                }
                PokedexDetailForm_SwapCurNext(param, work, common);
                PokedexDetailForm_ChangeIcon(param, work, common);
                PokedexDetailForm_PrintCur(param, work, common);
                PokedexDetailForm_PrintNext(param, work, common);
                PokedexDetailForm_UpdateColorMarks(param, work, common);
                {
                    u16 species = PokedexDetailCommon_GetSpecies(common);
                    PokemonDexSave *pokedex = GameData_GetPokedex(PokedexDetailCommon_GetGameData(common));
                    u8 sex = work->entries[work->cur].sex;
                    BOOL rare = work->entries[work->cur].rare ? TRUE : FALSE;

                    addToDex(pokedex, species, sex, rare, work->entries[work->cur].form);
                }
                if (work->count >= 3) {
                    work->sliderSnap = TRUE;
                }
            }
        } else {
            f32 sin = (f32)FX_SinIdx(work->selectTime) / FX32_ONE;
            PokedexDetailFormPosition from;
            PokedexDetailFormPosition to;
            VecFx32 pos;

            if (work->sprites[SPRITE_CUR_FRONT].multiCellSprite != NULL) {
                f32 x;
                f32 y;

                PokedexDetailForm_GetSpritePositionF32(&work->sprites[SPRITE_CUR_FRONT], POSITION_LEFT, &from);
                PokedexDetailForm_GetSpritePositionF32(&work->sprites[SPRITE_CUR_FRONT], POSITION_RIGHT, &to);
                x = from.x + (f32)work->selectTime * (to.x - from.x) / SELECT_TIME;
                y = from.y + 16.0f * sin;
                pos.x = FX32_CONST(x);
                pos.y = FX32_CONST(y);
                pos.z = FX32_CONST(from.z);
                MultiCellSprite_SetPosition(work->sprites[SPRITE_CUR_FRONT].multiCellSprite, &pos);
            }
            if (work->sprites[SPRITE_CUR_BACK].multiCellSprite != NULL) {
                f32 x;
                f32 y;

                PokedexDetailForm_GetSpritePositionF32(&work->sprites[SPRITE_CUR_BACK], POSITION_LEFT, &from);
                PokedexDetailForm_GetSpritePositionF32(&work->sprites[SPRITE_CUR_BACK], POSITION_RIGHT, &to);
                x = from.x + (f32)work->selectTime * (to.x - from.x) / SELECT_TIME;
                y = from.y + 16.0f * sin;
                pos.x = FX32_CONST(x);
                pos.y = FX32_CONST(y);
                pos.z = FX32_CONST(from.z);
                MultiCellSprite_SetPosition(work->sprites[SPRITE_CUR_BACK].multiCellSprite, &pos);
            }
            {
                PokedexDetailFormPosition nextTo;
                PokedexDetailFormPosition nextFrom;
                VecFx32 nextPosition;

                if (work->sprites[SPRITE_NEXT_FRONT].multiCellSprite != NULL) {
                    f32 x;
                    f32 y;

                    PokedexDetailForm_GetSpritePositionF32(&work->sprites[SPRITE_NEXT_FRONT], POSITION_LEFT, &nextTo);
                    PokedexDetailForm_GetSpritePositionF32(&work->sprites[SPRITE_NEXT_FRONT], POSITION_RIGHT,
                                                           &nextFrom);
                    x = nextFrom.x + (f32)work->selectTime * (nextTo.x - nextFrom.x) / SELECT_TIME;
                    y = nextFrom.y + -16.0f * sin;
                    nextPosition.x = FX32_CONST(x);
                    nextPosition.y = FX32_CONST(y);
                    nextPosition.z = FX32_CONST(nextFrom.z);
                    MultiCellSprite_SetPosition(work->sprites[SPRITE_NEXT_FRONT].multiCellSprite, &nextPosition);
                }
                if (work->sprites[SPRITE_NEXT_BACK].multiCellSprite != NULL) {
                    f32 x;
                    f32 y;

                    PokedexDetailForm_GetSpritePositionF32(&work->sprites[SPRITE_NEXT_BACK], POSITION_LEFT, &nextTo);
                    PokedexDetailForm_GetSpritePositionF32(&work->sprites[SPRITE_NEXT_BACK], POSITION_RIGHT, &nextFrom);
                    x = nextFrom.x + (f32)work->selectTime * (nextTo.x - nextFrom.x) / SELECT_TIME;
                    y = nextFrom.y + -16.0f * sin;
                    nextPosition.x = FX32_CONST(x);
                    nextPosition.y = FX32_CONST(y);
                    nextPosition.z = FX32_CONST(nextFrom.z);
                    MultiCellSprite_SetPosition(work->sprites[SPRITE_NEXT_BACK].multiCellSprite, &nextPosition);
                }
            }
        }
    }
}

// The second entry becomes the next or previous one
static void PokedexDetailForm_StepNext(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                       PokedexDetailCommon *common) {
    u16 next = work->next;

    if (!work->slideFromRight) {
        if (work->count >= 3) {
            work->next = work->cur + work->count - 1;
            work->next %= work->count;
        }
    } else if (work->count >= 3) {
        work->next = work->cur + 1;
        work->next %= work->count;
    }
    if ((work->front && work->sprites[SPRITE_NEXT_FRONT].multiCellSprite == NULL) ||
        (!work->front && work->sprites[SPRITE_NEXT_BACK].multiCellSprite == NULL) || work->next != next) {
        int frontSprite;
        int backSprite;

        PokedexDetailForm_FreeSprite(&work->sprites[SPRITE_NEXT_FRONT], work->multiCellSpriteSystem);
        PokedexDetailForm_FreeSprite(&work->sprites[SPRITE_NEXT_BACK], work->multiCellSpriteSystem);
        frontSprite = work->front ? SPRITE_NEXT_FRONT : SPRITE_NONE;
        backSprite = work->front ? SPRITE_NONE : SPRITE_NEXT_BACK;
        PokedexDetailForm_CreateSprites(param, work, common, frontSprite, backSprite, PLACE_RIGHT, work->next);
        if (frontSprite != SPRITE_NONE) {
            PokedexDetailForm_InitSpriteAnim(work->sprites[SPRITE_NEXT_FRONT].anim, SPRITE_NEXT_FRONT, work);
        }
        if (backSprite != SPRITE_NONE) {
            PokedexDetailForm_InitSpriteAnim(work->sprites[SPRITE_NEXT_BACK].anim, SPRITE_NEXT_BACK, work);
        }
    }
    PokedexDetailForm_PlaceNext(param, work, common);
}

// Places the second entry off the screen, where it slides in from
static void PokedexDetailForm_PlaceNext(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                        PokedexDetailCommon *common) {
    VecFx32 pos;

    if (!work->slideFromRight) {
        pos.x = FX32_CONST(-64);
        pos.y = FX32_CONST(-13.9);
        pos.z = 0;
        if (work->sprites[SPRITE_NEXT_FRONT].multiCellSprite != NULL) {
            PokedexDetailForm_GetSpritePosition(&work->sprites[SPRITE_NEXT_FRONT], POSITION_LEFT_OUT, &pos);
            MultiCellSprite_SetPosition(work->sprites[SPRITE_NEXT_FRONT].multiCellSprite, &pos);
        }
        if (work->sprites[SPRITE_NEXT_BACK].multiCellSprite != NULL) {
            PokedexDetailForm_GetSpritePosition(&work->sprites[SPRITE_NEXT_BACK], POSITION_LEFT_OUT, &pos);
            MultiCellSprite_SetPosition(work->sprites[SPRITE_NEXT_BACK].multiCellSprite, &pos);
        }
    } else {
        pos.x = FX32_CONST(64);
        pos.y = FX32_CONST(-13.9);
        pos.z = 0;
        if (work->sprites[SPRITE_NEXT_FRONT].multiCellSprite != NULL) {
            PokedexDetailForm_GetSpritePosition(&work->sprites[SPRITE_NEXT_FRONT], POSITION_RIGHT_OUT, &pos);
            MultiCellSprite_SetPosition(work->sprites[SPRITE_NEXT_FRONT].multiCellSprite, &pos);
        }
        if (work->sprites[SPRITE_NEXT_BACK].multiCellSprite != NULL) {
            PokedexDetailForm_GetSpritePosition(&work->sprites[SPRITE_NEXT_BACK], POSITION_RIGHT_OUT, &pos);
            MultiCellSprite_SetPosition(work->sprites[SPRITE_NEXT_BACK].multiCellSprite, &pos);
        }
    }
}

// The arrows' slide: both entries move 2 a frame until the second one is in the middle
static void PokedexDetailForm_UpdateSlide(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                          PokedexDetailCommon *common) {
    if (work->slide == FORM_SLIDE_MOVING) {
        VecFx32 pos;
        PokedexDetailFormPosition target;
        BOOL done = FALSE;
        int sprite = work->front ? SPRITE_NEXT_FRONT : SPRITE_NEXT_BACK;
        f32 targetX;
        f32 x;

        PokedexDetailForm_GetSpritePositionF32(&work->sprites[sprite], POSITION_CENTER, &target);
        targetX = target.x;
        MultiCellSprite_GetPosition(work->sprites[sprite].multiCellSprite, &pos);
        x = (f32)pos.x / FX32_ONE;
        if (!work->slideFromRight) {
            x += 2.0f;
            if (x >= targetX) {
                done = TRUE;
            }
        } else {
            x -= 2.0f;
            if (x <= targetX) {
                done = TRUE;
            }
        }
        if (done) {
            x = targetX;
            work->slide = FORM_SLIDE_DONE;
        }
        pos.x = FX32_CONST(x);
        if (work->sprites[SPRITE_NEXT_FRONT].multiCellSprite != NULL) {
            MultiCellSprite_SetPosition(work->sprites[SPRITE_NEXT_FRONT].multiCellSprite, &pos);
        }
        if (work->sprites[SPRITE_NEXT_BACK].multiCellSprite != NULL) {
            MultiCellSprite_SetPosition(work->sprites[SPRITE_NEXT_BACK].multiCellSprite, &pos);
        }

        MultiCellSprite_GetPosition(work->sprites[work->front ? SPRITE_CUR_FRONT : SPRITE_CUR_BACK].multiCellSprite,
                                    &pos);
        x = (f32)pos.x / FX32_ONE;
        if (!work->slideFromRight) {
            x += 2.0f;
        } else {
            x -= 2.0f;
        }
        pos.x = FX32_CONST(x);
        if (work->sprites[SPRITE_CUR_FRONT].multiCellSprite != NULL) {
            MultiCellSprite_SetPosition(work->sprites[SPRITE_CUR_FRONT].multiCellSprite, &pos);
        }
        if (work->sprites[SPRITE_CUR_BACK].multiCellSprite != NULL) {
            MultiCellSprite_SetPosition(work->sprites[SPRITE_CUR_BACK].multiCellSprite, &pos);
        }
    } else if (work->slide == FORM_SLIDE_DONE) {
        BOOL rare = FALSE;

        PokedexDetailForm_SetMode(param, work, common, FORM_MODE_SINGLE);
        PokedexDetailForm_SwapCurNext(param, work, common);
        PokedexDetailForm_StopSpriteAnim(&work->sprites[SPRITE_NEXT_FRONT]);
        PokedexDetailForm_StopSpriteAnim(&work->sprites[SPRITE_NEXT_BACK]);
        PokedexDetailForm_ChangeIcon(param, work, common);
        PokedexDetailForm_PrintCur(param, work, common);
        PokedexDetailForm_PrintNext(param, work, common);
        PokedexDetailForm_UpdateColorMarks(param, work, common);
        {
            u16 species = PokedexDetailCommon_GetSpecies(common);
            PokemonDexSave *pokedex = GameData_GetPokedex(PokedexDetailCommon_GetGameData(common));
            u8 sex = work->entries[work->cur].sex;

            if (work->entries[work->cur].rare) {
                rare = TRUE;
            }
            addToDex(pokedex, species, sex, rare, work->entries[work->cur].form);
        }
        if (work->sprites[SPRITE_CUR_FRONT].multiCellSprite != NULL) {
            VecFx32 pos;

            PokedexDetailForm_GetPlacePosition(&work->sprites[SPRITE_CUR_FRONT], PLACE_SINGLE, &pos);
            MultiCellSprite_SetPosition(work->sprites[SPRITE_CUR_FRONT].multiCellSprite, &pos);
        }
        if (work->sprites[SPRITE_CUR_BACK].multiCellSprite != NULL) {
            VecFx32 pos;

            PokedexDetailForm_GetPlacePosition(&work->sprites[SPRITE_CUR_BACK], PLACE_SINGLE, &pos);
            MultiCellSprite_SetPosition(work->sprites[SPRITE_CUR_BACK].multiCellSprite, &pos);
        }
        work->slideFromRight = TRUE;
        PokedexDetailForm_StepNext(param, work, common);
        work->slide = FORM_SLIDE_NONE;
    }
}

// The comparison opens with the entry in front moving left and the second one moving in from the right, and closes
// the other way
static void PokedexDetailForm_UpdateOpenClose(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                              PokedexDetailCommon *common) {
    if (work->count < 2) {
        if (work->mode == FORM_MODE_OPEN) {
            PokedexDetailForm_SetMode(param, work, common, FORM_MODE_OPENED);
        } else if (work->mode == FORM_MODE_CLOSE) {
            PokedexDetailForm_SetMode(param, work, common, FORM_MODE_CLOSED);
        }
    } else if (work->mode == FORM_MODE_OPEN) {
        VecFx32 pos;

        if (!work->currentInPlace) {
            int sprite = work->front ? SPRITE_CUR_FRONT : SPRITE_CUR_BACK;
            PokedexDetailFormPosition target;
            f32 targetX;
            f32 x;

            PokedexDetailForm_GetSpritePositionF32(&work->sprites[sprite], POSITION_LEFT, &target);
            targetX = target.x;
            MultiCellSprite_GetPosition(work->sprites[sprite].multiCellSprite, &pos);
            x = (f32)pos.x / FX32_ONE - 0.5f;
            if (x <= targetX) {
                x = targetX;
                work->currentInPlace = TRUE;
            }
            pos.x = FX32_CONST(x);
            if (work->sprites[SPRITE_CUR_FRONT].multiCellSprite != NULL) {
                MultiCellSprite_SetPosition(work->sprites[SPRITE_CUR_FRONT].multiCellSprite, &pos);
            }
            if (work->sprites[SPRITE_CUR_BACK].multiCellSprite != NULL) {
                MultiCellSprite_SetPosition(work->sprites[SPRITE_CUR_BACK].multiCellSprite, &pos);
            }
            if (work->currentInPlace) {
                VecFx32 place;

                if (work->sprites[SPRITE_CUR_FRONT].multiCellSprite != NULL) {
                    PokedexDetailForm_GetSpritePosition(&work->sprites[SPRITE_CUR_FRONT], POSITION_LEFT, &place);
                    MultiCellSprite_SetPosition(work->sprites[SPRITE_CUR_FRONT].multiCellSprite, &place);
                }
                if (work->sprites[SPRITE_CUR_BACK].multiCellSprite != NULL) {
                    PokedexDetailForm_GetSpritePosition(&work->sprites[SPRITE_CUR_BACK], POSITION_LEFT, &place);
                    MultiCellSprite_SetPosition(work->sprites[SPRITE_CUR_BACK].multiCellSprite, &place);
                }
            }
        }
        if (!work->nextInPlace) {
            int sprite = work->front ? SPRITE_NEXT_FRONT : SPRITE_NEXT_BACK;
            PokedexDetailFormPosition target;
            f32 targetX;
            f32 x;

            PokedexDetailForm_GetSpritePositionF32(&work->sprites[sprite], POSITION_RIGHT, &target);
            targetX = target.x;
            MultiCellSprite_GetPosition(work->sprites[sprite].multiCellSprite, &pos);
            x = (f32)pos.x / FX32_ONE - 1.5f;
            if (x <= targetX) {
                x = targetX;
                work->nextInPlace = TRUE;
            }
            pos.x = FX32_CONST(x);
            if (work->sprites[SPRITE_NEXT_FRONT].multiCellSprite != NULL) {
                MultiCellSprite_SetPosition(work->sprites[SPRITE_NEXT_FRONT].multiCellSprite, &pos);
            }
            if (work->sprites[SPRITE_NEXT_BACK].multiCellSprite != NULL) {
                MultiCellSprite_SetPosition(work->sprites[SPRITE_NEXT_BACK].multiCellSprite, &pos);
            }
            if (work->nextInPlace) {
                VecFx32 place;

                if (work->sprites[SPRITE_NEXT_FRONT].multiCellSprite != NULL) {
                    PokedexDetailForm_GetSpritePosition(&work->sprites[SPRITE_NEXT_FRONT], POSITION_RIGHT, &place);
                    MultiCellSprite_SetPosition(work->sprites[SPRITE_NEXT_FRONT].multiCellSprite, &place);
                }
                if (work->sprites[SPRITE_NEXT_BACK].multiCellSprite != NULL) {
                    PokedexDetailForm_GetSpritePosition(&work->sprites[SPRITE_NEXT_BACK], POSITION_RIGHT, &place);
                    MultiCellSprite_SetPosition(work->sprites[SPRITE_NEXT_BACK].multiCellSprite, &place);
                }
            }
        }
        if (work->currentInPlace && work->nextInPlace) {
            PokedexDetailForm_SetMode(param, work, common, FORM_MODE_OPENED);
        }
    } else if (work->mode == FORM_MODE_OPENED) {
        PokedexDetailForm_SetMode(param, work, common, FORM_MODE_COMPARE);
    } else if (work->mode == FORM_MODE_CLOSE) {
        VecFx32 pos;

        if (!work->currentInPlace) {
            int sprite = work->front ? SPRITE_CUR_FRONT : SPRITE_CUR_BACK;
            PokedexDetailFormPosition target;
            f32 targetX;
            f32 x;

            PokedexDetailForm_GetSpritePositionF32(&work->sprites[sprite], POSITION_CENTER, &target);
            targetX = target.x;
            MultiCellSprite_GetPosition(work->sprites[sprite].multiCellSprite, &pos);
            x = (f32)pos.x / FX32_ONE;
            x += 0.5f;
            if (x >= targetX) {
                x = targetX;
                work->currentInPlace = TRUE;
            }
            pos.x = FX32_CONST(x);
            if (work->sprites[SPRITE_CUR_FRONT].multiCellSprite != NULL) {
                MultiCellSprite_SetPosition(work->sprites[SPRITE_CUR_FRONT].multiCellSprite, &pos);
            }
            if (work->sprites[SPRITE_CUR_BACK].multiCellSprite != NULL) {
                MultiCellSprite_SetPosition(work->sprites[SPRITE_CUR_BACK].multiCellSprite, &pos);
            }
            if (work->currentInPlace) {
                VecFx32 place;

                if (work->sprites[SPRITE_CUR_FRONT].multiCellSprite != NULL) {
                    PokedexDetailForm_GetSpritePosition(&work->sprites[SPRITE_CUR_FRONT], POSITION_CENTER, &place);
                    MultiCellSprite_SetPosition(work->sprites[SPRITE_CUR_FRONT].multiCellSprite, &place);
                }
                if (work->sprites[SPRITE_CUR_BACK].multiCellSprite != NULL) {
                    PokedexDetailForm_GetSpritePosition(&work->sprites[SPRITE_CUR_BACK], POSITION_CENTER, &place);
                    MultiCellSprite_SetPosition(work->sprites[SPRITE_CUR_BACK].multiCellSprite, &place);
                }
            }
        }
        if (!work->nextInPlace) {
            int sprite = work->front ? SPRITE_NEXT_FRONT : SPRITE_NEXT_BACK;
            PokedexDetailFormPosition target;
            f32 targetX;
            f32 x;

            PokedexDetailForm_GetSpritePositionF32(&work->sprites[sprite], POSITION_RIGHT_OUT, &target);
            targetX = target.x;
            MultiCellSprite_GetPosition(work->sprites[sprite].multiCellSprite, &pos);
            x = (f32)pos.x / FX32_ONE;
            x += 1.5f;
            if (x >= targetX) {
                x = targetX;
                work->nextInPlace = TRUE;
            }
            pos.x = FX32_CONST(x);
            if (work->sprites[SPRITE_NEXT_FRONT].multiCellSprite != NULL) {
                MultiCellSprite_SetPosition(work->sprites[SPRITE_NEXT_FRONT].multiCellSprite, &pos);
            }
            if (work->sprites[SPRITE_NEXT_BACK].multiCellSprite != NULL) {
                MultiCellSprite_SetPosition(work->sprites[SPRITE_NEXT_BACK].multiCellSprite, &pos);
            }
            if (work->nextInPlace) {
                VecFx32 place;

                if (work->sprites[SPRITE_NEXT_FRONT].multiCellSprite != NULL) {
                    PokedexDetailForm_GetSpritePosition(&work->sprites[SPRITE_NEXT_FRONT], POSITION_RIGHT_OUT, &place);
                    MultiCellSprite_SetPosition(work->sprites[SPRITE_NEXT_FRONT].multiCellSprite, &place);
                }
                if (work->sprites[SPRITE_NEXT_BACK].multiCellSprite != NULL) {
                    PokedexDetailForm_GetSpritePosition(&work->sprites[SPRITE_NEXT_BACK], POSITION_RIGHT_OUT, &place);
                    MultiCellSprite_SetPosition(work->sprites[SPRITE_NEXT_BACK].multiCellSprite, &place);
                }
            }
        }
        if (work->currentInPlace && work->nextInPlace) {
            PokedexDetailForm_SetMode(param, work, common, FORM_MODE_CLOSED);
        }
    } else if (work->mode == FORM_MODE_CLOSED) {
        PokedexDetailForm_SetMode(param, work, common, FORM_MODE_SINGLE);
    }
}

// Loads the second entry's sprite for the comparison
static void PokedexDetailForm_LoadNext(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                       PokedexDetailCommon *common) {
    if (work->mode == FORM_MODE_SINGLE) {
        int frontSprite;
        int backSprite;

        PokedexDetailForm_FreeSprite(&work->sprites[SPRITE_NEXT_FRONT], work->multiCellSpriteSystem);
        PokedexDetailForm_FreeSprite(&work->sprites[SPRITE_NEXT_BACK], work->multiCellSpriteSystem);
        MultiCellSpriteSystem_SetTCBManager(work->multiCellSpriteSystem, NULL);
        frontSprite = work->front ? SPRITE_NEXT_FRONT : SPRITE_NONE;
        backSprite = work->front ? SPRITE_NONE : SPRITE_NEXT_BACK;
        PokedexDetailForm_CreateSprites(param, work, common, frontSprite, backSprite, PLACE_RIGHT, work->next);
        if (frontSprite != SPRITE_NONE) {
            PokedexDetailForm_InitSpriteAnim(work->sprites[SPRITE_NEXT_FRONT].anim, SPRITE_NEXT_FRONT, work);
        }
        if (backSprite != SPRITE_NONE) {
            PokedexDetailForm_InitSpriteAnim(work->sprites[SPRITE_NEXT_BACK].anim, SPRITE_NEXT_BACK, work);
        }
        MultiCellSpriteSystem_SetTCBManager(work->multiCellSpriteSystem, work->tcbManager);
    }
}

static void PokedexDetailForm_SwapCurNext(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                          PokedexDetailCommon *common) {
    u16 index = work->cur;
    u8 i;

    work->cur = work->next;
    work->next = index;
    {
        MultiCellSprite *multiCellSprite = work->sprites[SPRITE_CUR_FRONT].multiCellSprite;
        SpriteAnim *anim = work->sprites[SPRITE_CUR_FRONT].anim;

        work->sprites[SPRITE_CUR_FRONT].multiCellSprite = work->sprites[SPRITE_NEXT_FRONT].multiCellSprite;
        work->sprites[SPRITE_NEXT_FRONT].multiCellSprite = multiCellSprite;
        work->sprites[SPRITE_CUR_FRONT].anim = work->sprites[SPRITE_NEXT_FRONT].anim;
        work->sprites[SPRITE_NEXT_FRONT].anim = anim;
        if (work->sprites[SPRITE_CUR_FRONT].anim != NULL) {
            work->sprites[SPRITE_CUR_FRONT].anim->sprite = SPRITE_CUR_FRONT;
        }
        if (work->sprites[SPRITE_NEXT_FRONT].anim != NULL) {
            work->sprites[SPRITE_NEXT_FRONT].anim->sprite = SPRITE_NEXT_FRONT;
        }
    }
    {
        MultiCellSprite *multiCellSprite = work->sprites[SPRITE_CUR_BACK].multiCellSprite;
        SpriteAnim *anim = work->sprites[SPRITE_CUR_BACK].anim;

        work->sprites[SPRITE_CUR_BACK].multiCellSprite = work->sprites[SPRITE_NEXT_BACK].multiCellSprite;
        work->sprites[SPRITE_NEXT_BACK].multiCellSprite = multiCellSprite;
        work->sprites[SPRITE_CUR_BACK].anim = work->sprites[SPRITE_NEXT_BACK].anim;
        work->sprites[SPRITE_NEXT_BACK].anim = anim;
        if (work->sprites[SPRITE_CUR_BACK].anim != NULL) {
            work->sprites[SPRITE_CUR_BACK].anim->sprite = SPRITE_CUR_BACK;
        }
        if (work->sprites[SPRITE_NEXT_BACK].anim != NULL) {
            work->sprites[SPRITE_NEXT_BACK].anim->sprite = SPRITE_NEXT_BACK;
        }
    }
    for (i = 0; i < POSITION_COUNT; i++) {
        PokedexDetailFormPosition front = work->sprites[SPRITE_CUR_FRONT].pos[i];
        PokedexDetailFormPosition back;

        work->sprites[SPRITE_CUR_FRONT].pos[i] = work->sprites[SPRITE_NEXT_FRONT].pos[i];
        work->sprites[SPRITE_NEXT_FRONT].pos[i] = front;
        back = work->sprites[SPRITE_CUR_BACK].pos[i];
        work->sprites[SPRITE_CUR_BACK].pos[i] = work->sprites[SPRITE_NEXT_BACK].pos[i];
        work->sprites[SPRITE_NEXT_BACK].pos[i] = back;
    }
}

static void PokedexDetailForm_SetActorsOpaque(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                              PokedexDetailCommon *common) {
    u8 i;

    for (i = 0; i < 2; i++) {
        if (work->iconActors[i] != NULL) {
            CellActor_SetObjMode(work->iconActors[i], 0);
        }
    }
    CellActor_SetObjMode(work->actors[ACTOR_SLIDER_BAR], 0);
    CellActor_SetObjMode(work->actors[ACTOR_SLIDER_KNOB], 0);
    for (i = 0; i < BUTTON_COUNT; i++) {
        CellActor_SetObjMode(work->buttons[i].actor, 0);
    }
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, 0,
                       GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG2 |
                           GX_BLEND_PLANEMASK_BG3 | GX_BLEND_PLANEMASK_OBJ | GX_BLEND_PLANEMASK_BD,
                       12, 4);
    G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG3,
                       GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG2 |
                           GX_BLEND_PLANEMASK_BG3 | GX_BLEND_PLANEMASK_OBJ | GX_BLEND_PLANEMASK_BD,
                       12, 4);
}

static void PokedexDetailForm_SetActorsBlended(PokedexDetailFormParam *param, PokedexDetailFormWork *work,
                                               PokedexDetailCommon *common) {
    u8 i;

    for (i = 0; i < 2; i++) {
        if (work->iconActors[i] != NULL) {
            CellActor_SetObjMode(work->iconActors[i], 1);
        }
    }
    CellActor_SetObjMode(work->actors[ACTOR_SLIDER_BAR], 1);
    CellActor_SetObjMode(work->actors[ACTOR_SLIDER_KNOB], 1);
    for (i = 0; i < BUTTON_COUNT; i++) {
        CellActor_SetObjMode(work->buttons[i].actor, 1);
    }
    PokedexDetailBlend_InitPlanes(work->blendMain);
    PokedexDetailBlend_InitPlanes(work->blendSub);
}

static void PokedexDetailForm_InitSpritePositions(PokedexDetailFormPosition *pos, u32 species, u32 form, u32 sex,
                                                  u32 rare, u32 egg, u32 back, u32 personality) {
    u8 i;
    u16 j;

    for (i = 0; i < POSITION_COUNT; i++) {
        pos[i] = POKEDEX_DETAIL_FORM_DEFAULT_POSITIONS[i];
    }
    for (j = 0; j < NELEMS(sPokedexDetailFormSpritePositions); j++) {
        const SpritePositions *positions = &sPokedexDetailFormSpritePositions[j];

        if (species == positions->species && form == positions->form && back == positions->back &&
            (positions->sex == SPRITE_SEX_ANY || sex == positions->sex)) {
            for (i = 0; i < POSITION_COUNT; i++) {
                pos[i] = positions->pos[i];
            }
            return;
        }
    }
}

static void PokedexDetailForm_GetSpritePosition(Sprite *sprite, int pos, VecFx32 *out) {
    out->x = FX32_CONST(sprite->pos[pos].x);
    out->y = FX32_CONST(sprite->pos[pos].y);
    out->z = FX32_CONST(sprite->pos[pos].z);
}

static void PokedexDetailForm_GetPlacePosition(Sprite *sprite, int place, VecFx32 *out) {
    int pos = POSITION_CENTER;

    switch (place) {
    case PLACE_SINGLE:
        break;
    case PLACE_LEFT:
        pos = POSITION_LEFT;
        break;
    case PLACE_RIGHT:
        pos = POSITION_RIGHT;
        break;
    }
    PokedexDetailForm_GetSpritePosition(sprite, pos, out);
}

static void PokedexDetailForm_GetSpritePositionF32(Sprite *sprite, int pos, PokedexDetailFormPosition *out) {
    *out = sprite->pos[pos];
}
