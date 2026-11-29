// The ROM names this file plist_data_setup.c.
#include "types.h"
#include "app/party_list/party_list.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "system/game/game_data.h"
#include "system/player/player_mail.h"
#include "system/save_data/save_data_save_control.h"
#include "system/save_data/save_data_shortcut.h"

// Sets up the Pokémon list's parameters. Our names

void PokeListParam_Setup(PokeListParam *param, GameData *gameData, u32 mode, PokeParty *party) {
    SaveControl *save = GameData_GetSaveControl(gameData);

    MIi_CpuClear32(0, param, sizeof(PokeListParam));
    param->mode = mode;
    param->party = party;
    param->bag = GameData_GetBag(gameData);
    param->mailbox = MailBox_GetFromGameData(gameData);
    param->trainerData = getTrainerDataBlkAddress(save);
    param->reshZek = getReshiramZekromBlkAddress(save);
    param->pokedex = GameData_GetPokedex(gameData);
    param->shortcut = SaveControl_GetShortcutSaveCore(save);
    param->trainerCard = getTrainerCardDataBlkAddress(gameData);
    param->playerInfo = GetGameDataPlayerInfo(gameData);
    param->season = GameData_GetSeason(gameData);
    param->unk48 = 0;
    param->result = POKELIST_RESULT_DONE;
    param->keyItemRegistered = FALSE;
}

PokeListParam *PokeListParam_Create(GameData *gameData, u32 mode, PokeParty *party, HeapID heapId) {
    PokeListParam *param = GFL_HeapAllocate(heapId, sizeof(PokeListParam), FALSE, "plist_data_setup.c", 84);

    PokeListParam_Setup(param, gameData, mode, party);
    return param;
}
