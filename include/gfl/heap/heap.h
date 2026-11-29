#ifndef POKEBW2_GFL_HEAP_HEAP_H
#define POKEBW2_GFL_HEAP_HEAP_H

// Names, layouts and constants from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)

#include "types.h"
#include "nnsys/fnd.h"

typedef u16 HeapID;

// No heap
#define HEAPID_NONE 0xffff

enum {
    HEAPID_SYSTEM = 0x0,
    HEAPID_USER = 0x1,
    HEAPID_GAME_SYSTEM = 0x3,
    HEAPID_GAME_EVENT = 0x4,
    // A small heap that lives as long as the game system, for the field features' own allocations: the beacon
    // search, the pleasure boat, the Trial House and the Union Room. swan calls it the Trial House's
    HEAPID_GAME_SYSTEM_SMALL = 0x5,
    HEAPID_SAVE_DATA = 0x7,
    HEAPID_NET = 0x8,
    HEAPID_DEVICE_ALLOC = 0x9,
    HEAPID_START_MENU = 0xb,
    HEAPID_DOWNLOAD_PLAY = 0xc,
    // Not from swan: the bag's heap, overlay 142
    HEAPID_BAG = 0xe,
    // Not from swan: the heap of the Nintendo Wi-Fi Connection settings, overlay 182
    HEAPID_DWC_UTILITY = 0xf,
    // Not from swan: the battle's heap, which overlay 167 allocates its Pokémon and parties from
    HEAPID_BATTLE = 0x12,
    HEAPID_FIELD_MAP = 0x15,
    HEAPID_TITLE = 0x16,
    HEAPID_PARTY_LIST = 0x17,
    HEAPID_CONFIG_PANEL = 0x1c,
    // Mystery Gift's (not from swan)
    HEAPID_MYSTERY = 0x1d,
    HEAPID_NAME_INPUT = 0x1e,
    HEAPID_IRC_BATTLE_MENU = 0x1f,
    // The Xtransceiver's field screen, a feature that never runs with the infrared battle menu
    HEAPID_COMM_XTRANSCEIVER_FIELD = 0x1f,
    HEAPID_TRAINER_CARD = 0x26,
    HEAPID_EASY_CHAT_INPUT_SYSTEM = 0x29,
    HEAPID_EASY_CHAT_INPUT = 0x2a,
    HEAPID_MUSICAL_EVENT = 0x2c,
    HEAPID_MUSICAL_DRESS_UP = 0x2d,
    HEAPID_MUSICAL = 0x2e,
    HEAPID_IRC_SYNC_CHECK = 0x37,
    HEAPID_IRC_RHYTHM_CHECK = 0x38,
    HEAPID_DEBUG_GENDER_SELECT = 0x39,
    HEAPID_IRC_COMPATIBLE = 0x3a,
    HEAPID_IRC_COMPATIBILITY_MENU = 0x3b,
    // Not from swan: the compatibility result's, overlay 179
    HEAPID_IRC_COMPATIBILITY = 0x3c,
    // The Union Room's, a child of HEAPID_GAME_EVENT (union_comm.c)
    HEAPID_UNION = 0x41,
    // Not from swan: the summary screen's heap
    HEAPID_POKEMON_STATUS = 0x42,
    HEAPID_IRC_RANKING = 0x43,
    // Not from swan: the Global Trade Station's heap
    HEAPID_WORLD_TRADE = 0x48,
    HEAPID_MICROPHONE_TEST = 0x49,
    // Not from swan: the musical photo's heap, overlay 209
    HEAPID_MUSICAL_SHOT = 0x4a,
    HEAPID_BOX = 0x4b,
    HEAPID_BOX_APP = 0x4c,
    HEAPID_BATTLE_CHAMPIONSHIP_FLOW = 0x4e,
    HEAPID_MOVE_TUTOR = 0x4f,
    HEAPID_FIELD_PARTICLE = 0x50,
    // Not from swan: the phrase select's heap
    HEAPID_EASY_CHAT_SELECT = 0x51,
    HEAPID_BATTLE_RETURN = 0x52,
    // Not from swan: the heap of the Hall of Fame's save screen and of the lost battle's message, overlay 295
    HEAPID_GAME_CLEAR_SAVE = 0x54,
    HEAPID_WIFI_BATTLE_MATCH = 0x56,
    HEAPID_WIFI_BATTLE_MATCH_BATTLE = 0x58,
    HEAPID_WIFI_BATTLE_MATCH_SUB_PROC = 0x58,
    // Not from swan: the Battle Recorder's heaps, br_main.c's and the one its screens share
    HEAPID_BATTLE_RECORDER_SYSTEM = 0x59,
    HEAPID_BATTLE_RECORDER = 0x5a,
    HEAPID_BATTLE_VIDEO = 0x5b,
    // Not from swan: the DS Download Play parent's heap, overlay 181
    HEAPID_MULTIBOOT_PARENT = 0x5d,
    // Not from swan: the Entralink monolith's heap
    HEAPID_MONOLITH = 0x61,
    HEAPID_GAME_SYNC = 0x62,
    HEAPID_GAME_SYNC_SETTINGS = 0x67,
    // The evolution demo's graphics, which it frees while another screen runs
    HEAPID_EVOLUTION_DEMO_GRAPHIC = 0x68,
    // Not from swan: the Pokédex's heap, overlay 302
    HEAPID_POKEDEX = 0x69,
    // Not from swan: the Pokédex registration's heap, overlay 297
    HEAPID_POKEDEX_REGISTRATION = 0x6a,
    HEAPID_DEMO_3D = 0x6c,
    // Not from swan: the Xtransceiver's heap, and the heap of its camera
    HEAPID_COMM_XTRANSCEIVER = 0x6d,
    HEAPID_XTRANSCEIVER_COMM_CAMERA = 0x6e,
    HEAPID_INTRO = 0x6f,
    HEAPID_FIELD_MENU = 0x70,
    // Not from swan: the heap of the multi battle's list of both teams (overlay 171)
    HEAPID_VS_MULTI_LIST = 0x71,
    HEAPID_BATTLE_LOAD = 0x76,
    // The battle process's, the same heap the battle loads into
    HEAPID_BATTLE_PROC = 0x76,
    HEAPID_WIFI_LOGIN = 0x78,
    HEAPID_WIFI_LOGOUT = 0x79,
    // Not from swan: the Unity Tower's floor select, overlay 311
    HEAPID_UNITY_TOWER_FLOOR_SELECT = 0x7a,
    HEAPID_GEONET = 0x7c,
    // Not from swan: the Pokédex opening's
    HEAPID_POKEDEX_OPEN = 0x7e,
    HEAPID_SCRIPTED_DEMO = 0x7f,
    // Not from swan: the heap of the Battle Subway's records screen (overlay 141)
    HEAPID_BATTLE_SUBWAY_RECORDS = 0x80,
    HEAPID_SAVE_DATA_DELETE = 0x81,
    // Not from swan: the heap of the diplomas, overlays 313 to 315
    HEAPID_AWARD = 0x83,
    HEAPID_ENTREE_FOREST_CAPTURE = 0x85,
    // Not from swan: the heap of the "THE END" picture (overlay 267) and of the subway map (overlay 317), which never
    // run together
    HEAPID_THE_END = 0x88,
    HEAPID_SUBWAY_MAP = 0x88,
    HEAPID_FIELD_CELL_ACTOR = 0x89,
    // Not from swan: the C-Gear's help screens' heap, overlay 200
    HEAPID_C_GEAR_HELP = 0x8a,
    HEAPID_ENTREE_FOREST_CAPTURE_RETURN = 0x8b,
    // Not from swan: the credits' heap, overlay 266
    HEAPID_STAFF_ROLL = 0x8e,
    HEAPID_EGG_DEMO = 0x8f,
    // Not from swan: the trade's, in overlay 194's own memory
    HEAPID_POKEMON_TRADE = 0x91,
    HEAPID_FIELD_WEATHER = 0x92,
    HEAPID_FIELD_PLACE_NAME = 0x93,
    HEAPID_EVOLUTION_DEMO = 0x94,
    HEAPID_POKEDEX_DETAIL = 0x95,
    HEAPID_FIELD_SCENE_AREA = 0x96,
    HEAPID_MEDAL_BOX = 0x97,
    HEAPID_BOX_SEARCH = 0x98,
    HEAPID_MEDAL_INFO = 0x99,
    // Not from swan: the heap of the Pokéstar Studios movie's opening, overlay 321
    HEAPID_POKESTAR_COUNT = 0x9a,
    // Unova Link's (not from swan)
    HEAPID_KEY_SYSTEM = 0x9b,
    // Not from swan: the Opelucid City gym's, overlay 99
    HEAPID_GYM_OPELUCID = 0x9c,
    // Not from swan: the heap of the Pokémon World Tournament's win record and downloaded tournaments, overlay 326
    HEAPID_WORLD_TOURNAMENT_RECORD = 0x9e,
    HEAPID_PASS_POWER_APP = 0xa0,
    // Not from swan: the tournament download's, overlay 327: the process's own and the one of its Wi-Fi download
    HEAPID_WORLD_TOURNAMENT_DOWNLOAD_NET = 0xa2,
    HEAPID_WORLD_TOURNAMENT_DOWNLOAD_NET_WIFI = 0xa3,
    // Not from swan: the Marine Tube board's
    HEAPID_MARINE_TUBE_BOARD = 0xa8,
};

// Allocates from the end of the heap instead of the start
#define HEAPID_TAIL_BIT 0x8000
#define HEAPID_TAIL(heapId) ((HeapID)(((heapId) & (HEAPID_TAIL_BIT - 1)) | HEAPID_TAIL_BIT))

// A heap that GFL_MemInit creates from the main arena
typedef struct {
    u32 size;
    u32 unk4;
} HeapDef;

// Creates the root heaps, after reserving reserveSize bytes of the arena, with room for maxHeapIds heap IDs
void GFL_MemInit(const HeapDef *defs, u32 rootCount, u32 maxHeapIds, u32 reserveSize);
void GFL_HeapCreateChild(HeapID parentHeapId, HeapID heapId, u32 size);
// Creates a heap in memory the caller owns
void GFL_HeapCreateRoot(void *memory, u32 size, HeapID heapId);
void GFL_HeapDelete(HeapID heapId);
void *GFL_HeapAllocate(HeapID heapId, u32 size, BOOL clear, const char *file, u16 line);
void GFL_HeapFree(void *ptr);
void GFL_HeapCreateAllocator(NNSFndAllocator *allocator, HeapID heapId, int alignment);
// Shrinks or grows a block in place
void GFL_HeapResize(void *ptr, u32 size);
u32 GFL_HeapGetFreeSize(HeapID heapId);
void GFL_HeapCreateRoot(void *memory, u32 size, HeapID heapId);
BOOL GFL_HeapStatusValidate(HeapID heapId);
void GFL_HeapDumpOnFailure(HeapID heapId);
void GFL_HeapDTCMInit(u32 size);
void *GFL_HeapDTCMAllocate(u32 size);
void _freeBlkFromDTCM(void *ptr);

#endif // POKEBW2_GFL_HEAP_HEAP_H
