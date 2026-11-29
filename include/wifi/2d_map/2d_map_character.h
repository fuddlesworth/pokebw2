#ifndef POKEBW2_WIFI_2D_MAP_2D_MAP_CHARACTER_H
#define POKEBW2_WIFI_2D_MAP_2D_MAP_CHARACTER_H

// The characters of the Wi-Fi Club's 2D map (overlay 203): their graphics and their cell actors with a shadow, named
// after the ROM's "wifi_2dchar.c". The older games have the same file; names follow its style

#include "types.h"
#include "gfl/graphics/graphics_cell_actor.h"

// The characters. The Union Room ones are 0 to 15; that the other two are the male and female player is a guess
#define WIFI_2DC_UNIONCHARA_NUMBER 16
#define WIFI_2DC_CHARACTER_HERO 16
#define WIFI_2DC_CHARACTER_HEROINE 17
#define WIFI_2DC_CHARACTER_NUMBER 18

// How a character is animated. Names from the older games; the code shows that _NORMAL starts on another frame and
// that _TURN only ever stands
enum {
    WIFI_2DC_MOVERUN,
    WIFI_2DC_MOVENORMAL,
    WIFI_2DC_MOVETURN,
};

// The animations. The number in a name is how many frames it lasts
enum {
    // Stand
    WIFI_2DC_ANMWAY,
    // Spin until another animation starts
    WIFI_2DC_ANMROTA,
    WIFI_2DC_ANMWALK,
    WIFI_2DC_ANMTURN,
    WIFI_2DC_ANMRUN,
    WIFI_2DC_ANMWALLWALK,
    WIFI_2DC_ANMSLOWWALK,
    WIFI_2DC_ANMHIGHWALK2,
    WIFI_2DC_ANMHIGHWALK4,
    WIFI_2DC_ANMNONE,
    WIFI_2DC_ANMNUM,
};

typedef struct {
    s16 x;
    s16 y;
    s16 priority;
    s16 bgPriority;
} WIFI_2DC_WKDATA;

typedef struct WIFI_2DCSYS WIFI_2DCSYS;
typedef struct WIFI_2DCWK WIFI_2DCWK;

// unused is never read
WIFI_2DCSYS *Wifi_2DC_SystemInit(CellActorUnit *unit, void *unused, u32 objNumber, u32 heapId);
void Wifi_2DC_SystemExit(WIFI_2DCSYS *sys);
void Wifi_2DC_ResourceSet(WIFI_2DCSYS *sys, u32 characterId, u32 vramType, u32 moveType, u32 heapId);
void Wifi_2DC_AllResourceDel(WIFI_2DCSYS *sys);
// Loads the Union Room characters, whose palettes go to plttOffset
void Wifi_2DC_UnionResourceSet(WIFI_2DCSYS *sys, u32 vramType, u32 moveType, u32 plttOffset, u32 heapId);
void Wifi_2DC_UnionResourceDel(WIFI_2DCSYS *sys);
void Wifi_2DC_ShadowResourceSet(WIFI_2DCSYS *sys, u32 vramType, u32 priority, u32 heapId);
void Wifi_2DC_ShadowResourceDel(WIFI_2DCSYS *sys);
WIFI_2DCWK *Wifi_2DC_WorkAdd(WIFI_2DCSYS *sys, const WIFI_2DC_WKDATA *data, u32 characterId, u32 heapId);
void Wifi_2DC_WorkDel(WIFI_2DCWK *work);
void Wifi_2DC_WorkMatrixSet(WIFI_2DCWK *work, s16 x, s16 y);
void Wifi_2DC_WorkDrawPriSet(WIFI_2DCWK *work, u16 priority);
u32 Wifi_2DC_WorkDrawPriGet(const WIFI_2DCWK *work);
void Wifi_2DC_WorkDrawFlagSet(WIFI_2DCWK *work, BOOL flag);
void Wifi_2DC_WorkShadowDrawFlagSet(WIFI_2DCWK *work, BOOL flag);
BOOL Wifi_2DC_WorkDrawFlagGet(const WIFI_2DCWK *work);
// WF_2DC_MOVE*
u32 Wifi_2DC_WorkMoveTypeGet(const WIFI_2DCWK *work);
// WF_2DC_ANM*
u32 Wifi_2DC_WorkAnimTypeGet(const WIFI_2DCWK *work);
void Wifi_2DC_WorkAnimFrameSet(WIFI_2DCWK *work, u16 frame);
u16 Wifi_2DC_WorkAnimFrameGet(const WIFI_2DCWK *work);
// x and y are the character's: the shadow goes under its feet
void Wifi_2DC_WorkShadowMatrixSet(WIFI_2DCWK *work, s16 x, s16 y);
void Wifi_2DC_WorkPatAnimStart(WIFI_2DCWK *work, u32 animType, u32 way);
void Wifi_2DC_WorkPatAnimMain(WIFI_2DCWK *work);

#endif // POKEBW2_WIFI_2D_MAP_2D_MAP_CHARACTER_H
