#ifndef POKEBW2_WIFI_2D_MAP_2D_MAP_CHARACTER_H
#define POKEBW2_WIFI_2D_MAP_2D_MAP_CHARACTER_H

// The characters of the Wi-Fi Club's 2D map (overlay 203): their graphics and their cell actors with a shadow, named
// after the ROM's "wifi_2dchar.c". The older games have the same file; names follow its style

#include "types.h"
#include "gfl/graphics/graphics_cell_actor.h"

// The characters. The Union Room ones are 0 to 15; that the other two are the male and female player is a guess
#define WIFI_2D_CHARACTER_UNION_CHARACTER_NUMBER 16
#define WIFI_2D_CHARACTER_CHARACTER_HERO 16
#define WIFI_2D_CHARACTER_CHARACTER_HEROINE 17
#define WIFI_2D_CHARACTER_CHARACTER_NUMBER 18

// How a character is animated. Names from the older games; the code shows that _NORMAL starts on another frame and
// that _TURN only ever stands
enum {
    WIFI_2D_CHARACTER_MOVERUN,
    WIFI_2D_CHARACTER_MOVENORMAL,
    WIFI_2D_CHARACTER_MOVETURN,
};

// The animations. The number in a name is how many frames it lasts
enum {
    // Stand
    WIFI_2D_CHARACTER_ANIM_WAY,
    // Spin until another animation starts
    WIFI_2D_CHARACTER_ANMROTA,
    WIFI_2D_CHARACTER_ANMWALK,
    WIFI_2D_CHARACTER_ANMTURN,
    WIFI_2D_CHARACTER_ANIM_RUN,
    WIFI_2D_CHARACTER_ANMWALLWALK,
    WIFI_2D_CHARACTER_ANMSLOWWALK,
    WIFI_2D_CHARACTER_ANMHIGHWALK2,
    WIFI_2D_CHARACTER_ANMHIGHWALK4,
    WIFI_2D_CHARACTER_ANMNONE,
    WIFI_2D_CHARACTER_ANIM_COUNT,
};

typedef struct {
    s16 x;
    s16 y;
    s16 priority;
    s16 bgPriority;
} Wifi2DCharacterWorkData;

typedef struct Wifi2DCharacterSystem Wifi2DCharacterSystem;
typedef struct Wifi2DCharacterWork Wifi2DCharacterWork;

// unused is never read
Wifi2DCharacterSystem *Wifi2DCharacter_SystemInit(CellActorUnit *unit, void *unused, u32 objNumber, u32 heapId);
void Wifi2DCharacter_SystemExit(Wifi2DCharacterSystem *sys);
void Wifi2DCharacter_ResourceSet(Wifi2DCharacterSystem *sys, u32 characterId, u32 vramType, u32 moveType, u32 heapId);
void Wifi2DCharacter_AllResourceDelete(Wifi2DCharacterSystem *sys);
// Loads the Union Room characters, whose palettes go to plttOffset
void Wifi2DCharacter_UnionResourceSet(Wifi2DCharacterSystem *sys, u32 vramType, u32 moveType, u32 plttOffset,
                                      u32 heapId);
void Wifi2DCharacter_UnionResourceDelete(Wifi2DCharacterSystem *sys);
void Wifi2DCharacter_ShadowResourceSet(Wifi2DCharacterSystem *sys, u32 vramType, u32 priority, u32 heapId);
void Wifi2DCharacter_ShadowResourceDelete(Wifi2DCharacterSystem *sys);
Wifi2DCharacterWork *Wifi2DCharacter_WorkAdd(Wifi2DCharacterSystem *sys, const Wifi2DCharacterWorkData *data,
                                             u32 characterId, u32 heapId);
void Wifi2DCharacter_WorkDelete(Wifi2DCharacterWork *work);
void Wifi2DCharacter_WorkMatrixSet(Wifi2DCharacterWork *work, s16 x, s16 y);
void Wifi2DCharacter_WorkDrawPriSet(Wifi2DCharacterWork *work, u16 priority);
u32 Wifi2DCharacter_WorkDrawPriGet(const Wifi2DCharacterWork *work);
void Wifi2DCharacter_WorkDrawFlagSet(Wifi2DCharacterWork *work, BOOL flag);
void Wifi2DCharacter_WorkShadowDrawFlagSet(Wifi2DCharacterWork *work, BOOL flag);
BOOL Wifi2DCharacter_WorkDrawFlagGet(const Wifi2DCharacterWork *work);
// WF_2DC_MOVE*
u32 Wifi2DCharacter_WorkMoveTypeGet(const Wifi2DCharacterWork *work);
// WF_2DC_ANM*
u32 Wifi2DCharacter_WorkAnimTypeGet(const Wifi2DCharacterWork *work);
void Wifi2DCharacter_WorkAnimFrameSet(Wifi2DCharacterWork *work, u16 frame);
u16 Wifi2DCharacter_WorkAnimFrameGet(const Wifi2DCharacterWork *work);
// x and y are the character's: the shadow goes under its feet
void Wifi2DCharacter_WorkShadowMatrixSet(Wifi2DCharacterWork *work, s16 x, s16 y);
void Wifi2DCharacter_WorkPatAnimStart(Wifi2DCharacterWork *work, u32 animType, u32 way);
void Wifi2DCharacter_WorkPatAnimMain(Wifi2DCharacterWork *work);

#endif // POKEBW2_WIFI_2D_MAP_2D_MAP_CHARACTER_H
