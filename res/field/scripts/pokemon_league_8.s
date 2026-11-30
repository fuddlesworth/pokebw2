#include "asm/field_script.inc"
#include "text/script/pokemon_league_8.h"

// Script plugin 3, from the zones that use this file

    ScriptEntry PokemonLeague8_Init_Empty
    ScriptEntry PokemonLeague8_Init_SetPosition
    ScriptEntry PokemonLeague8_Init_SetCamera
    ScriptEntry PokemonLeague8_Npc_CaitlinBattle
    ScriptEntry PokemonLeague8_Trigger_CaitlinModels
    ScriptEntry PokemonLeague8_Trigger_CaitlinRoomChange
    ScriptEntry PokemonLeague8_Trigger_WarpPad
    ScriptEntriesEnd

PokemonLeague8_Init_Empty:
    VMStackPushFlag EVENT_FLAG_POKEMON_LEAGUE_BEAT_CAITLIN
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0037
    WorkSetConst EVENT_WORK_LOCAL_0A, 555

L_0037:
    VMHalt

PokemonLeague8_Init_SetPosition:
    PlayCaitlinAmbience
    VMStackPush EVENT_WORK_LOCAL_01
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_005A
    ActorSetGPosition 0, 15, 15, 7, 1

L_005A:
    VMStackPushFlag EVENT_FLAG_POKEMON_LEAGUE_BEAT_CAITLIN
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0075
    BMAnimPlayLoop 7, 18, 5

L_0075:
    VMHalt

PokemonLeague8_Init_SetCamera:
    PlayCaitlinAmbience
    VMStackPush EVENT_WORK_LOCAL_01
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_009A
    DisableRailLines 4
    SetCamera 4
    VMJump L_00A6

L_009A:
    ActorSetGPosition 0, 15, 15, 7, 1

L_00A6:
    VMStackPushFlag EVENT_FLAG_POKEMON_LEAGUE_BEAT_CAITLIN
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00C1
    BMAnimPlayLoop 7, 18, 5

L_00C1:
    VMHalt

PokemonLeague8_Npc_CaitlinBattle:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0239
    VMStackPushFlag EVENT_FLAG_POKEMON_LEAGUE_BEAT_CAITLIN
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01CE
    // "It's me who appeared\nwhen the flower opened up.[f000]븁\u0000\nYou, standing over there...[f000]븁\u0000\nYou look like a Pokémon Trainer\nwith strength and kindness.[f000]븁\u0000\nWhat I look for in my opponent is\nsuperb strength...[f000]븁\u0000\nI'm counting on you![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PokemonLeague8_Text_ItsWhoAppearedWhen, 0, 1, 0
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_POKEMON_LEAGUE_BEAT_CAITLIN
    WorkSetConst EVENT_WORK_LOCAL_0A, 555
    WorkSetConst 0x8020, 0
    GameGetDifficulty 0x8020
    VMStackPush 0x8020
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0134
    CallTrainerBattle TRAINER_ELITE_FOUR_CAITLIN_3, 0, 0
    VMJump L_013C

L_0134:
    CallTrainerBattle TRAINER_ELITE_FOUR_CAITLIN, 0, 0

L_013C:
    WorkSetConst 0x8020, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0161
    CallTrainerBattleEnd
    VMJump L_0163

L_0161:
    CallTrainerLose

L_0163:
    VMStackPushFlag EVENT_FLAG_POKEMON_LEAGUE_BEAT_SHAUNTAL
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_POKEMON_LEAGUE_BEAT_GRIMSLEY
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_POKEMON_LEAGUE_BEAT_MARSHAL
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_POKEMON_LEAGUE_BEAT_CAITLIN
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_01B8
    // "Somehow, you managed to defeat the\nentire Elite Four of the Pokémon League.[f000]븁\u0000\nCheck the statue in the center of the\nplaza for the way to the Champion's room."
    ActorMessage MSGFILE_SCRIPT, PokemonLeague8_Text_SomehowManagedDefeatEntire, 0, 1, 0
    VMJump L_01C4

L_01B8:
    // "You haven't faced all of the members\nof the Elite Four yet, have you?[f000]븁\u0000\nDon't concern yourself about me.\nGo on ahead."
    ActorMessage MSGFILE_SCRIPT, PokemonLeague8_Text_HaventFacedAllMembers, 0, 1, 0

L_01C4:
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_0233

L_01CE:
    VMStackPushFlag EVENT_FLAG_POKEMON_LEAGUE_BEAT_SHAUNTAL
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_POKEMON_LEAGUE_BEAT_GRIMSLEY
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_POKEMON_LEAGUE_BEAT_MARSHAL
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_POKEMON_LEAGUE_BEAT_CAITLIN
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0223
    // "Somehow, you managed to defeat the\nentire Elite Four of the Pokémon League.[f000]븁\u0000\nCheck the statue in the center of the\nplaza for the way to the Champion's room."
    ActorMessage MSGFILE_SCRIPT, PokemonLeague8_Text_SomehowManagedDefeatEntire, 0, 1, 0
    VMJump L_022F

L_0223:
    // "Winning is important,\nbut what's more important is[f000]븀\u0000\nwhether I've done better this time.[f000]븁\u0000\nBecause if I can't surpass myself,\nI can't get close to my ideals.[f000]븁\u0000\nI want to improve and win more elegantly,\nso I invite you to be my opponent[f000]븀\u0000\nagain in the future, if you wish."
    ActorMessage MSGFILE_SCRIPT, PokemonLeague8_Text_WinningImportantButWhats, 0, 1, 0

L_022F:
    LastKeyWait
    MessageWindowCloseAll

L_0233:
    VMJump L_038E

L_0239:
    VMStackPushFlag EVENT_FLAG_POKEMON_LEAGUE_BEAT_CAITLIN
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0329
    // "It's me who appeared\nwhen the flower opened up.[f000]븁\u0000\nYou who have been waiting...[f000]븁\u0000\nYou look like a Pokémon Trainer\nwith refined strength and[f000]븀\u0000\ndeepened kindness.[f000]븁\u0000\nWhat I look for in my opponent is\nsuperb strength...[f000]븁\u0000\nPlease unleash your power\nto the fullest![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PokemonLeague8_Text_ItsWhoAppearedWhen_2, 0, 1, 0
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_POKEMON_LEAGUE_BEAT_CAITLIN
    WorkSetConst EVENT_WORK_LOCAL_0A, 555
    WorkSetConst 0x8021, 0
    GameGetDifficulty 0x8021
    VMStackPush 0x8021
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_028F
    CallTrainerBattle TRAINER_ELITE_FOUR_CAITLIN_4, 0, 0
    VMJump L_0297

L_028F:
    CallTrainerBattle TRAINER_ELITE_FOUR_CAITLIN_2, 0, 0

L_0297:
    WorkSetConst 0x8021, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02BC
    CallTrainerBattleEnd
    VMJump L_02BE

L_02BC:
    CallTrainerLose

L_02BE:
    VMStackPushFlag EVENT_FLAG_POKEMON_LEAGUE_BEAT_SHAUNTAL
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_POKEMON_LEAGUE_BEAT_GRIMSLEY
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_POKEMON_LEAGUE_BEAT_MARSHAL
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_POKEMON_LEAGUE_BEAT_CAITLIN
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0313
    // "You have defeated the\nPokémon League's Elite Four.[f000]븁\u0000\nYou have earned the right to\nproceed to the Champion's room.[f000]븁\u0000\nMaking an entrance is not the point.[f000]븁\u0000\nOnce you're there, you'll need to\nunleash your power to the fullest!"
    ActorMessage MSGFILE_SCRIPT, PokemonLeague8_Text_HaveDefeatedPokemonLeagues, 0, 1, 0
    VMJump L_031F

L_0313:
    // "Alas! Even with the knowledge and skill\npassed down in my family of Trainers,[f000]븀\u0000\nI still can't win.[f000]븁\u0000\nThe reason I came here in the first place\nwas to encounter Trainers like you..."
    ActorMessage MSGFILE_SCRIPT, PokemonLeague8_Text_AlasEvenKnowledgeSkill, 0, 1, 0

L_031F:
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_038E

L_0329:
    VMStackPushFlag EVENT_FLAG_POKEMON_LEAGUE_BEAT_SHAUNTAL
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_POKEMON_LEAGUE_BEAT_GRIMSLEY
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_POKEMON_LEAGUE_BEAT_MARSHAL
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_POKEMON_LEAGUE_BEAT_CAITLIN
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_037E
    // "You have defeated the\nPokémon League's Elite Four.[f000]븁\u0000\nYou have earned the right to\nproceed to the Champion's room.[f000]븁\u0000\nMaking an entrance is not the point.[f000]븁\u0000\nOnce you're there, you'll need to\nunleash your power to the fullest!"
    ActorMessage MSGFILE_SCRIPT, PokemonLeague8_Text_HaveDefeatedPokemonLeagues, 0, 1, 0
    VMJump L_038A

L_037E:
    // "When I battle you,\nI can't help but smile...[f000]븁\u0000\nBecause I was able to improve myself,\nand because you're an excellent Trainer.[f000]븁\u0000\nI want to improve and win more elegantly,\nso I invite you to be my opponent[f000]븀\u0000\nagain in the future, if you wish."
    ActorMessage MSGFILE_SCRIPT, PokemonLeague8_Text_WhenBattleCantHelp, 0, 1, 0

L_038A:
    LastKeyWait
    MessageWindowCloseAll

L_038E:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokemonLeague8_Trigger_CaitlinModels:
    ActorsPauseAll
    VMSleep 10
    PlayCaitlinModels34Or5 0
    SEPlay SEQ_SE_SW_CATTLEYA_01
    VMSleep 40
    WorkSetConst EVENT_WORK_LOCAL_00, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokemonLeague8_Trigger_CaitlinRoomChange:
    ActorsPauseAll
    DisableRailLines 4
    SetCamera 4
    VMSleep 5
    PlayCaitlinModels34Or5 1
    VMSleep 40
    CallCaitlinModel1Event
    SEPlay SEQ_SE_SW_CATTLEYA_02
    VMSleep 30
    PlayCaitlinModel0
    VMSleep 30
    DropCaitlinActor 0, 15
    VMSleep 60
    WorkSetConst EVENT_WORK_LOCAL_01, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokemonLeague8_Trigger_WarpPad:
    ActorsPauseAll
    MapChangeWarpPad ZONE_POKEMON_LEAGUE_2, 31, 48, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
