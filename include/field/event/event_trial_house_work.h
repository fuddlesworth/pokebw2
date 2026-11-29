#ifndef POKEBW2_FIELD_EVENT_EVENT_TRIAL_HOUSE_WORK_H
#define POKEBW2_FIELD_EVENT_EVENT_TRIAL_HOUSE_WORK_H

// Function names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)

#include "types.h"
#include "communication/delivery/delivery_beacon.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"
#include "system/game/game_event.h"
#include "tournament/battle_subway/battle_subway_script.h"

struct TrialHouseWork {
    BSubwayTrainer trainer;
    u16 heapId;
    u8 padding122[2];
    u32 capacity;
    PokemonParty *party;
    u32 battleType;
    u32 selectionFlag;
    // The battle's statistics, which TrialHouseCalculationPointScore scores
    u16 stats[12];
    BattleExaminationSave *saveBuffer;
    u32 initState;
};

struct TrialHouseEventData {
    // How the Battle Test's data is received
    DeliveryInit init;
    DeliveryBeaconWork *subwork;
    GameSystem *gsys;
    TrialHouseWork *work;
    u16 *result;
    s32 timeout;
};

struct TrialHouseEffectEvent {
    GameSystem *gsys;
    void *buffer;
    u32 mode;
    FieldSaveAnim *effect;
};

extern const char data_ov033_0217c630[];

struct TrialHouseWork *CreateTrialHouseWork(GameSystem *gsys);
void TrialHouse_LoadDeliveryState(GameSystem *gsys, struct TrialHouseWork *work);
void TrialHouseWorkDelete(void *unused, struct TrialHouseWork **work);
void TrialHouse_SetBattleMode(TrialHouseWork *work, u32 mode);
void TrialHouse_SetSelectionFlag(TrialHouseWork *work, u32 selectionFlag);
u32 TrialHouse_LoadTrainer(GameSystem *gsys, TrialHouseWork *work, u32 trainerIndex);
void TrialHouse_BuildTrainerFromMode(TrialHouseWork *work, u32 trainerIndex);
void TrialHouse_LoadDeliveredTrainer(GameSystem *gsys, TrialHouseWork *work, u32 trainerIndex);
u32 TrialHouse_GetTrainerObjCode(TrialHouseWork *work);
// The Trainer's message in a balloon over the actor
GameEvent *TrialHouse_CreateTrainerMessageEvent(GameSystem *gsys, TrialHouseWork *work, u32 index, u32 actorId);
GameEvent *TrialHouse_CreateDeliveryTask(GameSystem *gsys, TrialHouseWork *work, u16 *result);
GameEventReturnCode TrialHouse_DeliveryTaskMain(GameEvent *event, u32 *state, void *data);
u8 TrialHouse_IsDeliveryIdReceived(TrialHouseSave *save, u32 index);
void TrialHouse_MarkDeliveryIdReceived(TrialHouseSave *save, u32 index);
void TrialHouseCalculationPointScore(GameSystem *gsys, TrialHouseWork *work, u16 *rankOut, u16 *pointsOut);
u32 TrialHouse_GetDeliveryState(GameSystem *gsys, TrialHouseWork *work);
GameEvent *TrialHouse_CreateSaveTask(GameSystem *gsys, TrialHouseWork *work, u32 mode);
u32 TrialHouse_GetRecordSlotsState(GameSystem *gsys);
GameEventReturnCode TrialHouse_SaveTaskMain(GameEvent *event, u32 *state, void *data);

// Overlay 12's event_trial_house.c
// The party screen for picking the Pokémon to enter, from the party or the Battle Box; result is set to whether
// Pokémon were picked
GameEvent *CallTrialHouseTeamSelect(GameSystem *gsys, TrialHouseWork *work, u32 mode, BOOL battleBox, u16 *result);
GameEvent *CallTrialHouseBattle(GameSystem *gsys, TrialHouseWork *work);
void SyncTrialHouseWorkStatsFromBattle(TrialHouseWork *work, BattleSetup *setup);
// Overlay 313's results screen
GameEvent *CallTrialHouseResults(GameSystem *gsys, u32 downloaded, u32 playJingle);

// Which valid examination was found in the downloaded save block.
enum {
    TRIAL_HOUSE_DELIVERY_NONE = 0,
    TRIAL_HOUSE_DELIVERY_SINGLE = 1,
    TRIAL_HOUSE_DELIVERY_DOUBLE = 2,
};

// The delivery task result: no examination, accepted data, duplicate data or B cancellation.
enum {
    TRIAL_HOUSE_RECEIVE_NOT_RECEIVED = 0,
    TRIAL_HOUSE_RECEIVE_RECEIVED = 1,
    TRIAL_HOUSE_RECEIVE_ALREADY_RECEIVED = 2,
    TRIAL_HOUSE_RECEIVE_CANCELED = 3,
};

// Which regular/downloaded result slots are present; the two presence bits combine.
enum {
    TRIAL_HOUSE_RECORDS_NONE = 0,
    TRIAL_HOUSE_RECORDS_REGULAR = 1,
    TRIAL_HOUSE_RECORDS_DOWNLOADED = 2,
    TRIAL_HOUSE_RECORDS_BOTH = 3,
};

#endif // POKEBW2_FIELD_EVENT_EVENT_TRIAL_HOUSE_WORK_H
