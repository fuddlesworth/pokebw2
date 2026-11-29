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

void PokemonListParam_Setup(PokemonListParam *param, GameData *gameData, u32 mode, PokemonParty *party) {
    SaveControl *save = GameData_GetSaveControl(gameData);

    MIi_CpuClear32(0, param, sizeof(PokemonListParam));
    param->mode = mode;
    param->party = party;
    param->bag = GameData_GetBag(gameData);
    param->mailbox = MailBox_GetFromGameData(gameData);
    param->trainerData = getTrainerDataBlkAddress(save);
    param->reshiramZekrom = getReshiramZekromBlkAddress(save);
    param->pokedex = GameData_GetPokedex(gameData);
    param->shortcut = SaveControl_GetShortcutSaveCore(save);
    param->trainerCard = getTrainerCardDataBlkAddress(gameData);
    param->playerInfo = GetGameDataPlayerInfo(gameData);
    param->season = GameData_GetSeason(gameData);
    param->unk48 = 0;
    param->result = PARTY_LIST_RESULT_DONE;
    param->keyItemRegistered = FALSE;
}

PokemonListParam *PokemonListParam_Create(GameData *gameData, u32 mode, PokemonParty *party, HeapID heapId) {
    PokemonListParam *param = GFL_HeapAllocate(heapId, sizeof(PokemonListParam), FALSE, "plist_data_setup.c", 84);

    PokemonListParam_Setup(param, gameData, mode, party);
    return param;
}
