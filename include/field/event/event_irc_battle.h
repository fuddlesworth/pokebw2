#ifndef POKEBW2_FIELD_EVENT_EVENT_IRC_BATTLE_H
#define POKEBW2_FIELD_EVENT_EVENT_IRC_BATTLE_H

#include "types.h"
#include "battle/battle_proc.h"
#include "communication/irc/irc_battle_match.h"
#include "communication/pokemon_trade/pokemon_trade.h"
#include "gfl/task/task_proc_system.h"
#include "struct_decls.h"
#include "system/game/game_event.h"

// The infrared event of overlay 12's event_ircbattle.c: battles and trades with nearby players. Function names from
// swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0) where it has them

// The event's work, which overlay 36's infrared menu takes as its parameter
struct EventIRCWork {
    GameSystem *gsys;
    GameData *gameData;
    PokemonTradeParam trade;
    PokemonParty *party;
    // The parties of the players, by net ID
    PokemonParty *parties[4];
    SaveControl *save;
    // What the infrared menu chose
    u32 mode;
    // The music to bring back after the battle
    u32 bgm;
    BOOL useBattleBox;
    GameSystem *ov175Param;
    IrcBattleMatchParam ircMatch;
    u32 unk88;
    BattleSetup *battleSetup;
    BattlePlayers players;
    u8 paddinge0[4];
    GameRecords *records;
    u32 counter;
};

// The infrared menu, in overlay 36
extern const GameProcFunctions IRC_MENU_PROC;

void setPartyLv50(PokemonParty *party);
void battleBoxToLv50Party(BOOL useBattleBox, EventIRCWork *work);
void TrimPartyTo3Members(PokemonParty *party);
void TrimPartiesTo3Members(EventIRCWork *work);
void EventIRC_RecordFriendBattles(EventIRCWork *work, GameData *gameData);
void EventIRC_SetBattlePlayers(EventIRCWork *work, GameSystem *gsys);
GameEventReturnCode EventIRC_Callback(GameEvent *event, u32 *state, void *data);
// Starts the event, as a new event or in place of event's callback
GameEvent *CallIRC(GameSystem *gsys, Field *field, GameEvent *event, BOOL create);
void EventIRC_FreeParties(EventIRCWork *work);
void EventIRC_RestoreBgm(EventIRCWork *work);
// Accessors for the infrared menu of overlay 36
void EventIRC_SetMode(EventIRCWork *work, u32 mode);
GameSystem *EventIRC_GetGameSystem(EventIRCWork *work);
SaveControl *EventIRC_GetSaveControl(EventIRCWork *work);

#endif // POKEBW2_FIELD_EVENT_EVENT_IRC_BATTLE_H
