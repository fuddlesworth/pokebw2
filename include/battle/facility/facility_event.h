#ifndef POKEBW2_BATTLE_FACILITY_FACILITY_EVENT_H
#define POKEBW2_BATTLE_FACILITY_FACILITY_EVENT_H

// Overlay 12's events of the battle facilities (fld_btl_inst_event.c, a guess after fld_btl_inst_tool.c beside it):
// picking the Pokémon to enter, and a Trainer's message in a balloon

#include "types.h"
#include "struct_decls.h"
#include "tournament/battle_subway/battle_subway_script.h"

// The party screen for picking the Pokémon to enter, under the regulation of the file. The picked slots go to
// picked, the screen's choice and result to choice and result, and the Pokémon picked are added to entered
GameEvent *EventBattleInstPokemonSelect_Create(GameSystem *gsys, u32 battleType, u32 mode, u32 regulationId,
                                               PokemonParty *party, u8 *picked, u32 *choice, u32 *result,
                                               PokemonParty *entered);
// The message of trainers[0], or of trainers[index] when it has a phrase, in a balloon over the actor
GameEvent *EventBattleInstTrainerMessage_Create(GameSystem *gsys, BSubwayTrainer *trainers, u32 index, u16 actorId);

#endif // POKEBW2_BATTLE_FACILITY_FACILITY_EVENT_H
