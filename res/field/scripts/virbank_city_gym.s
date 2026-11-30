#include "asm/field_script.inc"
#include "text/script/virbank_city_gym.h"

    ScriptEntry VirbankCityGym_Init_Setup
    ScriptEntry VirbankCityGym_Init_Position
    ScriptEntry VirbankCityGym_Trigger_GymEntrance
    ScriptEntry VirbankCityGym_Npc_GymGuide
    ScriptEntry VirbankCityGym_Bg_GymSign
    ScriptEntry VirbankCityGym_Bg_Poster
    ScriptEntriesEnd

VirbankCityGym_Init_Setup:
    VMStackPushFlag EVENT_FLAG_VIRBANK_CITY_GYM_2_HIDE_ROXIE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_004B
    WorkSetConst EVENT_WORK_LOCAL_00, 1
    WorkSetConst EVENT_WORK_LOCAL_01, 1
    WorkSetConst EVENT_WORK_LOCAL_02, 1
    WorkSetConst EVENT_WORK_LOCAL_03, 1
    VMJump L_0063

L_004B:
    WorkSetConst EVENT_WORK_LOCAL_00, 0
    WorkSetConst EVENT_WORK_LOCAL_01, 1
    WorkSetConst EVENT_WORK_LOCAL_02, 1
    WorkSetConst EVENT_WORK_LOCAL_03, 1

L_0063:
    VMHalt

VirbankCityGym_Init_Position:
    VMHalt

VirbankCityGym_Trigger_GymEntrance:
    ActorsPauseAll
    VMStackPush EVENT_WORK_VIRBANK_CITY_GYM_ENTRANCE_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01E2
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    PlayerGetGPosition 0x8020, 0x8021
    WorkCmpConst 0x8020, 8
    VMJumpIf CMP_EQ, L_00A1
    VMJump L_00B1

L_00A1:
    ActorCommandExec 0, VirbankCityGym_Movement_GymEntrance_Npc0_1
    ActorCommandWait
    VMJump L_0101

L_00B1:
    WorkCmpConst 0x8020, 9
    VMJumpIf CMP_EQ, L_00C4
    VMJump L_00D4

L_00C4:
    ActorCommandExec 0, VirbankCityGym_Movement_GymEntrance_Npc0_2
    ActorCommandWait
    VMJump L_0101

L_00D4:
    WorkCmpConst 0x8020, 10
    VMJumpIf CMP_EQ, L_00E7
    VMJump L_00F7

L_00E7:
    ActorCommandExec 0, VirbankCityGym_Movement_GymEntrance_Npc0_3
    ActorCommandWait
    VMJump L_0101

L_00F7:
    ActorCommandExec 0, VirbankCityGym_Movement_GymEntrance_Npc0_1
    ActorCommandWait

L_0101:
    ActorCommandExec 255, VirbankCityGym_Movement_GymEntrance_Player
    ActorCommandWait
    VMStackPushFlag EVENT_FLAG_VIRBANK_CITY_GYM_SEEN_ENTRANCE_SCENE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0150
    // "This is a Pokémon Gym, and\nit's also a rock club![f000]븁\u0000\nThe Gym Leader and the others\nare practicing inside, but please[f000]븀\u0000\nfeel free to challenge all of them![f000]븁\u0000\nOh! You'll need to stay hydrated.\nHere you go![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, VirbankCityGym_Text_PokemonGymItsAlso, 0, 0, 0
    ActorMessageClose
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 30
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    FlagSet EVENT_FLAG_VIRBANK_CITY_GYM_SEEN_ENTRANCE_SCENE

L_0150:
    WorkCmpConst 0x8020, 8
    VMJumpIf CMP_EQ, L_0163
    VMJump L_0173

L_0163:
    ActorCommandExec 0, VirbankCityGym_Movement_GymEntrance_Npc0_4
    ActorCommandWait
    VMJump L_01DC

L_0173:
    WorkCmpConst 0x8020, 9
    VMJumpIf CMP_EQ, L_0186
    VMJump L_0196

L_0186:
    ActorCommandExec 0, VirbankCityGym_Movement_GymEntrance_Npc0_5
    ActorCommandWait
    VMJump L_01DC

L_0196:
    WorkCmpConst 0x8020, 10
    VMJumpIf CMP_EQ, L_01A9
    VMJump L_01B9

L_01A9:
    ActorCommandExec 0, VirbankCityGym_Movement_GymEntrance_Npc0_6
    ActorCommandWait
    VMJump L_01DC

L_01B9:
    WorkCmpConst 0x8020, 8
    VMJumpIf CMP_EQ, L_01CC
    VMJump L_01DC

L_01CC:
    ActorCommandExec 0, VirbankCityGym_Movement_GymEntrance_Npc0_4
    ActorCommandWait
    VMJump L_01DC

L_01DC:
    WorkSetConst EVENT_WORK_VIRBANK_CITY_GYM_ENTRANCE_STATE, 1

L_01E2:
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8020, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VirbankCityGym_Movement_GymEntrance_Npc0_1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd

VirbankCityGym_Movement_GymEntrance_Npc0_2:
    Move MOVEMENT_WALK_DOWN_6F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd

VirbankCityGym_Movement_GymEntrance_Npc0_3:
    Move MOVEMENT_WALK_DOWN_6F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 2
    MoveEnd

VirbankCityGym_Movement_GymEntrance_Npc0_4:
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

VirbankCityGym_Movement_GymEntrance_Npc0_5:
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

VirbankCityGym_Movement_GymEntrance_Npc0_6:
    Move MOVEMENT_WALK_LEFT_8F, 2
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

VirbankCityGym_Movement_GymEntrance_Player:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

VirbankCityGym_Npc_GymGuide:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    TrainerCardHasBadge 0x8008, 1
    VMStackPush 0x8008
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0275
    // "The Trainers in this Pokémon Gym\nall use Poison-type Pokémon![f000]븁\u0000\nGrass- and Bug-type attacks\ndon't work well against Poison types,[f000]븀\u0000\nso be careful![f000]븁\u0000\nAlso, if your Pokémon are poisoned,\ntheir HP will keep decreasing. Watch out![f000]븁\u0000\nAnd you should know that Poison-type\nPokémon can't be poisoned!"
    ParentActorMessage MSGFILE_SCRIPT, VirbankCityGym_Text_TrainersPokemonGymAll, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0283

L_0275:
    // "The shining Gym Badge is important\nbecause you and your Pokémon[f000]븀\u0000\nwon it together![f000]븀\u0000\nPlease remember that always!"
    ParentActorMessage MSGFILE_SCRIPT, VirbankCityGym_Text_ShiningGymBadgeImportant, 0, 0
    LastKeyWait
    ActorMessageClose

L_0283:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VirbankCityGym_Bg_GymSign:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    TrainerCardHasBadge 0x8008, 1
    VMStackPush 0x8008
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02B9
    // "Virbank City Pokémon Gym[f000]븁\u0000\nLeader: Roxie\nCertified Trainers:"
    InfoMessage VirbankCityGym_Text_VirbankCityPokemonGym, 2
    VMJump L_02DC

L_02B9:
    VMStackPush EVENT_WORK_VIRBANK_CITY_STORY_STATE
    VMStackPushConst 4
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_02D7
    // "Virbank City Pokémon Gym[f000]븁\u0000\nLeader: Roxie\nCertified Trainers:[f000]븀\u0000\n[f000]Ā\u0001\u0000, [f000]Ā\u0001\u0001"
    InfoMessage VirbankCityGym_Text_VirbankCityPokemonGym_3, 2
    VMJump L_02DC

L_02D7:
    // "Virbank City Pokémon Gym[f000]븁\u0000\nLeader: Roxie\nCertified Trainers:[f000]븀\u0000\n[f000]Ā\u0001\u0000"
    InfoMessage VirbankCityGym_Text_VirbankCityPokemonGym_2, 2

L_02DC:
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VirbankCityGym_Bg_Poster:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "I can sing!\nWanted: The rest of a band!"
    InfoMessage VirbankCityGym_Text_CanSingWantedRest, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
