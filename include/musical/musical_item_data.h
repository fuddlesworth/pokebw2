#ifndef POKEBW2_MUSICAL_MUSICAL_ITEM_DATA_H
#define POKEBW2_MUSICAL_MUSICAL_ITEM_DATA_H

// Overlay 210's mus_item_data.c (named after its string): the table of the musical's props, file 101 of
// ARCID_MUSICAL_ITEM, with each prop's texture size, offset, the positions it can be worn at and its effect

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// The active prop record categories, named by the category text; the two face records share a displayed name
enum {
    MUSICAL_ITEM_CATEGORY_EAR = 0,
    MUSICAL_ITEM_CATEGORY_HEAD = 1,
    MUSICAL_ITEM_CATEGORY_FACE = 2,
    MUSICAL_ITEM_CATEGORY_FACE_2 = 3,
    MUSICAL_ITEM_CATEGORY_BODY = 4,
    MUSICAL_ITEM_CATEGORY_WAIST = 5,
    MUSICAL_ITEM_CATEGORY_ARM = 6,
};

// Combinable equip flags and numeric depth/marker-flip choices
#define MUSICAL_ITEM_FLAG_EQUIP_EAR 0x1
#define MUSICAL_ITEM_FLAG_EQUIP_HEAD 0x2
#define MUSICAL_ITEM_FLAG_EQUIP_FACE 0x4
#define MUSICAL_ITEM_FLAG_EQUIP_FACE_2 0x8
#define MUSICAL_ITEM_FLAG_EQUIP_BODY 0x10
#define MUSICAL_ITEM_FLAG_EQUIP_WAIST 0x20
#define MUSICAL_ITEM_FLAG_EQUIP_ARM 0x40
#define MUSICAL_ITEM_FLAG_LOWER_DRAW_DEPTH 0x80
#define MUSICAL_ITEM_FLAG_MARKER_FLIP 0x200

// The kinds of prop, which the category messages are named after; the second of the ears and of the arms is its own
enum {
    DRESS_UP_FITTING_CATEGORY_EAR,
    DRESS_UP_FITTING_CATEGORY_EAR_2,
    DRESS_UP_FITTING_CATEGORY_HEAD,
    DRESS_UP_FITTING_CATEGORY_FACE,
    DRESS_UP_FITTING_CATEGORY_BODY,
    DRESS_UP_FITTING_CATEGORY_WAIST,
    DRESS_UP_FITTING_CATEGORY_ARM,
    DRESS_UP_FITTING_CATEGORY_ARM_2,
};

// The category that shows the props in the order they are kept in
#define DRESS_UP_FITTING_CATEGORY_ORIGINAL 8

// The kinds of prop, which the program gives points for and which each bring their own audience: the four words of
// musical_info_words.txt that MusicalInfoWords_Text_Cool starts, and none, which a show with no points of a kind has
enum {
    MUSICAL_PROP_KIND_COOL,
    MUSICAL_PROP_KIND_CUTE,
    MUSICAL_PROP_KIND_ELEGANT,
    MUSICAL_PROP_KIND_UNIQUE,
    MUSICAL_PROP_KIND_NONE = 4,
};

// A prop's entry in the table, 12 bytes
typedef struct MusicalItemData {
    // The BillboardActor size of its texture
    u32 texSize;
    // Its offset from where it is worn
    s8 offsetX;
    s8 offsetY;
    // The positions it can be worn at
    u16 flags;
    // The kind of position it is worn at
    u8 category;
    // The kind of prop it is, which the program gives points for
    u8 kind;
    // The kind of its effect when it is used
    u8 effect;
} MusicalItemData;

// The loaded table
typedef struct {
    void *data;
    MusicalItemData *items;
} MusicalItemTable;

MusicalItemTable *MusicalItemData_Init(HeapID heapId);
void MusicalItemData_Free(MusicalItemTable *items);
MusicalItemData *MusicalItemData_GetItem(MusicalItemTable *items, u16 itemId);
// The prop's offset from where it is worn, x then y
void MusicalItemData_GetOffset(MusicalItemData *item, s32 *offset);
// The BillboardActor size of its texture
u32 MusicalItemData_GetTexSize(MusicalItemData *item);
// Whether the prop can be worn at a position, by its flags
BOOL MusicalItemData_CanEquipAtPosition(MusicalItemData *item, s32 pos);
BOOL MusicalItemData_CanEquipInGroup(MusicalItemData *item, s32 group);
// Whether the prop record category matches a conflict/sort group
BOOL MusicalItemData_IsCategoryOfGroup(MusicalItemData *item, s32 group);
// Whether it selects the lower numeric draw depth or follows a mirrored marker
BOOL MusicalItemData_UsesLowerDrawDepth(MusicalItemData *item);
BOOL MusicalItemData_UsesMarkerFlip(MusicalItemData *item);
s32 MusicalItemData_GetPositionGroup(s32 pos);
u32 MusicalItemData_GetKind(MusicalItemTable *items, u16 itemId);
// The kind of a prop's effect when it is used
u8 MusicalItemData_GetEffect(MusicalItemTable *items, u16 itemId);
u8 MusicalItemData_GetCategory(MusicalItemTable *items, u16 itemId);

#endif // POKEBW2_MUSICAL_MUSICAL_ITEM_DATA_H
