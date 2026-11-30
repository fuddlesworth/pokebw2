#ifndef POKEBW2_APP_UI_UI_TOUCH_BAR_H
#define POKEBW2_APP_UI_UI_TOUCH_BAR_H

#include "types.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"

// touchbar.c: The bar of icons at the bottom of the lower screen, such as the return button
typedef struct TouchBar TouchBar;
typedef struct TouchBarIcon TouchBarIcon;

// The sequences of the touch bar's cell file, which the bar's icons and the screens that draw their own buttons
// with it share: each icon at rest, pressed and inactive. The check icon is off or on, and 20 is none of these
enum {
    TOUCHBAR_SEQUENCE_CLOSE = 0,
    TOUCHBAR_SEQUENCE_RETURN,
    TOUCHBAR_SEQUENCE_DOWN,
    TOUCHBAR_SEQUENCE_UP,
    TOUCHBAR_SEQUENCE_LEFT,
    TOUCHBAR_SEQUENCE_RIGHT,
    TOUCHBAR_SEQUENCE_CHECK_OFF,
    TOUCHBAR_SEQUENCE_CHECK_ON,
    TOUCHBAR_SEQUENCE_CLOSE_PRESSED,
    TOUCHBAR_SEQUENCE_RETURN_PRESSED,
    TOUCHBAR_SEQUENCE_DOWN_PRESSED,
    TOUCHBAR_SEQUENCE_UP_PRESSED,
    TOUCHBAR_SEQUENCE_LEFT_PRESSED,
    TOUCHBAR_SEQUENCE_RIGHT_PRESSED,
    TOUCHBAR_SEQUENCE_CLOSE_INACTIVE,
    TOUCHBAR_SEQUENCE_RETURN_INACTIVE,
    TOUCHBAR_SEQUENCE_DOWN_INACTIVE,
    TOUCHBAR_SEQUENCE_UP_INACTIVE,
    TOUCHBAR_SEQUENCE_LEFT_INACTIVE,
    TOUCHBAR_SEQUENCE_RIGHT_INACTIVE,
    TOUCHBAR_SEQUENCE_CHECK_OFF_INACTIVE = 21,
    TOUCHBAR_SEQUENCE_CHECK_ON_INACTIVE,
};

// An icon of the bar: one of the bar's own, by the key that does what touching it does (X, B, the four directions of
// the + Control Pad and Y), or from TOUCHBAR_ICON_CUSTOM on, one drawn from the caller's resources and animations.
// TouchBar_GetDecided and TouchBar_GetTouched return TOUCHBAR_ICON_NONE when there is none
enum {
    TOUCHBAR_ICON_NONE = -1,
    TOUCHBAR_ICON_CLOSE,
    TOUCHBAR_ICON_RETURN,
    TOUCHBAR_ICON_DOWN,
    TOUCHBAR_ICON_UP,
    TOUCHBAR_ICON_LEFT,
    TOUCHBAR_ICON_RIGHT,
    // The one that toggles between two states
    TOUCHBAR_ICON_CHECK,
    TOUCHBAR_ICON_CUSTOM,
};

typedef struct {
    s32 icon;
    CellActorPosition pos;
    u16 charResource;
    u16 plttResource;
    u16 cellResource;
    // The animations of the icon at rest, inactive, pressed and, for an icon that toggles, toggled
    u16 anims[4];
    u16 padding16;
    u32 key;
    u32 se;
} TouchBarItem;

typedef struct {
    TouchBarItem *items;
    u32 count;
    CellActorUnit *unit;
    u32 bg;
    u32 bgPalette;
    u32 objPalette;
    u32 vramType;
    // Whether the bar's BG is left alone: only its icons are loaded
    BOOL noBg;
} TouchBarSetup;

// An icon of the bar: its sprite, its state and what to do when it is touched, which depends on its kind
struct TouchBarIcon {
    CellActor *actor;
    BOOL active;
    u32 anim;
    void (*onTouch)(TouchBarIcon *icon);
    void (*setActive)(TouchBarIcon *icon, BOOL active);
    u32 kind;
    TouchBarItem item;
};

// The resources the bar loads: its icons' palette, characters, and cells and animations, and its BG
typedef struct {
    u32 res[3];
    u32 bg;
    u32 bgChars;
} TouchBarGfx;

struct TouchBar {
    s32 selected;
    u32 count;
    u32 state;
    TouchBarGfx gfx;
    TouchBarIcon icons[];
};

TouchBar *TouchBar_Create(TouchBarSetup *setup, HeapID heapId);
void TouchBar_Free(TouchBar *bar);
void TouchBar_Main(TouchBar *bar);
// The icon whose touch animation has ended, or TOUCHBAR_ICON_NONE
int TouchBar_GetDecided(TouchBar *bar);
// The icon being touched, or TOUCHBAR_ICON_NONE
u32 TouchBar_GetTouched(TouchBar *bar);
// Whether an icon is being touched
BOOL TouchBar_IsTouching(TouchBar *bar);
void TouchBar_SetActive(TouchBar *bar, BOOL active);
void TouchBar_SetVisible(TouchBar *bar, BOOL visible);
void TouchBar_SetBgPriority(TouchBar *bar, u8 bgPriority);
void TouchBar_SetPriority(TouchBar *bar, u8 priority);
void TouchBar_SetIconActive(TouchBar *bar, u32 icon, BOOL active);
void TouchBar_SetIconVisible(TouchBar *bar, u32 icon, BOOL visible);
void TouchBar_SetIconSe(TouchBar *bar, u32 icon, u32 se);
void TouchBar_SetIconKey(TouchBar *bar, u32 icon, u32 key);
void TouchBar_SetIconBgPriority(TouchBar *bar, u32 icon, u8 bgPriority);
void TouchBar_SetIconPressed(TouchBar *bar, u32 icon, BOOL pressed);
BOOL TouchBar_IsIconPressed(TouchBar *bar, u32 icon);
void TouchBar_Reset(TouchBar *bar, u32 icon);

// Where the touch bar is on the screen, in tiles
#define TOUCH_BAR_HEIGHT 3
#define TOUCH_BAR_Y 21

#endif // POKEBW2_APP_UI_UI_TOUCH_BAR_H
