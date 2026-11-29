#ifndef POKEBW2_COMMUNICATION_WORLD_TRADE_WORLD_TRADE_H
#define POKEBW2_COMMUNICATION_WORLD_TRADE_WORLD_TRADE_H

#include "types.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "struct_decls.h"

// The Global Trade Station
#define OVERLAY_WORLD_TRADE OVERLAY_ID(214)

// worldTrade_data, systemdata, myparty, mybox, wifilist, wifihistory, mystatus, config, record and savedata keep the
// names that worldtrade.c's asserts print. config is the options save block, which TrainerDataSave names here
typedef struct {
    WorldTradeData *worldTrade_data;
    AdventureSave *systemdata;
    PokemonParty *myparty;
    BoxSaveAccessor *mybox;
    PokemonDexSave *pokedex;
    WifiList *wifilist;
    UnityTowerSurveySave *wifihistory;
    PlayerInfo *mystatus;
    TrainerDataSave *config;
    GameRecords *record;
    BagSave *bag;
    BOOL isNationalDex;
    s32 profileId;
    u32 unk34;
    u32 unk38;
    SaveControl *savedata;
    GameSystem *gsys;
} WorldTradeParam;

extern const GameProcFunctions WORLD_TRADE_PROC_FUNCTIONS;

#endif // POKEBW2_COMMUNICATION_WORLD_TRADE_WORLD_TRADE_H
