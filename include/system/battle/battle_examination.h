#ifndef POKEBW2_SYSTEM_BATTLE_BATTLE_EXAMINATION_H
#define POKEBW2_SYSTEM_BATTLE_BATTLE_EXAMINATION_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"
#include "system/save_data/save_data_world_tournament.h"
#include "tournament/battle_subway/battle_subway_script.h"

// Save block 0x3f
// A Pokémon of a recorded team
typedef struct {
    u16 species;
    u8 form;
    u8 sex;
} TrialHousePokemon;

// The result of a challenge
typedef struct {
    u8 valid;
    u8 isDouble;
    u16 points;
    TrialHousePokemon pokemon[4];
} TrialHouseRecord;

struct TrialHouseSave {
    // The challenges against the Trainers of the game and of a downloaded challenge
    TrialHouseRecord records[2];
    u8 bits[16];
    // The downloaded challenge's name, copied from its save
    u8 examinationName[0x22];
    u8 padding5A[2];
    // The Pokémon World Tournament's part (wbt_savedata.c)
    WorldTournamentSave worldTournament;
}; // size: 0xa8

u32 BattleExamination_GetSize(void);
BOOL BattleExamination_IsValid(BattleExaminationSave *saveBuffer);
BOOL BattleExamination_IsSingle(BattleExaminationSave *extraSave);
u32 BattleExamination_GetNumber(BattleExaminationSave *saveBuffer);
// The Trainer of a recorded battle, 0 to 4
BSubwayTrainer *BattleExamination_GetTrainer(BattleExaminationSave *save, u32 index);
void BattleExamination_Load(GameData *gameData, BattleExaminationSave *saveBuffer, HeapID heapId);
// The block's size and its initial state (trial_house_savedata.c)
u32 TrialHouseSave_GetSize(void);
void TrialHouseSave_Init(TrialHouseSave *save);
TrialHouseSave *TrialHouseSave_Get(SaveControl *save);
// Of wbt_savedata.c: clears the Pokémon World Tournament's part
void WorldTournamentSave_Init(WorldTournamentSave *worldTournament);
void BattleExamination_SetUsed(BattleExaminationSave *extraSave);

// Extra save block 5, a downloaded battle examination, which the Trial House plays

// The extra save block, and the size of the buffer it is loaded into
#define SAVE_EXTRA_BLOCK_BATTLE_EXAMINATION 5
#define BATTLE_EXAMINATION_LOAD_SIZE 0x800

#define BATTLE_EXAMINATION_TRAINER_COUNT 5
#define BATTLE_EXAMINATION_SIGNATURE 0xd68
#define BATTLE_EXAMINATION_SIGNATURE_USED 0x7da
#define BATTLE_EXAMINATION_NUMBER_MASK 0x7f
#define BATTLE_EXAMINATION_DOUBLE 0x8000

struct BattleExaminationSave {
    BSubwayTrainer trainers[BATTLE_EXAMINATION_TRAINER_COUNT];
    // The examination's name, which the Trial House copies into its own save block
    u16 name[17];
    // BATTLE_EXAMINATION_SIGNATURE, or BATTLE_EXAMINATION_SIGNATURE_USED once the examination was taken
    u16 signature;
    // The examination's number and BATTLE_EXAMINATION_DOUBLE
    u16 flags;
    // getCRC16 of everything before it
    u16 crc;
}; // size: 0x5c8

void BattleExamination_Init(BattleExaminationSave *examination);

#endif // POKEBW2_SYSTEM_BATTLE_BATTLE_EXAMINATION_H
