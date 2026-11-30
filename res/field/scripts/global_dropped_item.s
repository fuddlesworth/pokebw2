#include "asm/field_script.inc"
#include "text/script/global_dropped_item.h"

    ScriptEntry DroppedItem_Global_ReturnLostItem
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8025, 0
    WorkSetConst 0x8026, 0

DroppedItem_Global_ReturnLostItem:
    ActorsPauseAll
    DebugPrint EVENT_WORK_NIMBASA_CITY_2_LOST_ITEM_RETURN_STATE
    WorkCmpConst EVENT_WORK_NIMBASA_CITY_2_LOST_ITEM_RETURN_STATE, 2
    VMJumpIf CMP_EQ, L_0049
    VMJump L_0096

L_0049:
    WorkSetConst 0x8027, 0
    HollowRivalGetCounter 0x8027
    VMStackPush 0x8027
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0072
    VMCall L_0B62
    VMJump L_008E

L_0072:
    TrainerCardGetSex 0x8010
    WorkSetConst 0x8026, 4
    WorkAdd 0x8026, 0x8010
    WorkSetConst 0x8023, 373
    VMCall L_0161

L_008E:
    HollowRivalSetMet
    VMJump L_0155

L_0096:
    WorkCmpConst EVENT_WORK_NIMBASA_CITY_2_LOST_ITEM_RETURN_STATE, 1
    VMJumpIf CMP_EQ, L_00A9
    VMJump L_014F

L_00A9:
    RTCGetWeekDay 0x8010
    WorkCmpConst 0x8010, 2
    VMJumpIf CMP_EQ, L_00C0
    VMJump L_00CC

L_00C0:
    WorkSetConst 0x8026, 0
    VMJump L_0133

L_00CC:
    WorkCmpConst 0x8010, 3
    VMJumpIf CMP_EQ, L_00DF
    VMJump L_00EB

L_00DF:
    WorkSetConst 0x8026, 1
    VMJump L_0133

L_00EB:
    WorkCmpConst 0x8010, 5
    VMJumpIf CMP_EQ, L_00FE
    VMJump L_010E

L_00FE:
    WorkSetConst 0x8026, 2
    FlagSet EVENT_FLAG_DROPPED_ITEM_RETURNED
    VMJump L_0133

L_010E:
    WorkCmpConst 0x8010, 6
    VMJumpIf CMP_EQ, L_0121
    VMJump L_012D

L_0121:
    WorkSetConst 0x8026, 3
    VMJump L_0133

L_012D:
    WorkSetConst 0x8026, 0

L_0133:
    WorkSetConst 0x8023, 369
    WorkAdd 0x8023, 0x8026
    VMCall L_0161
    FlagSet EVENT_FLAG_DAILY_0x0ad5
    VMJump L_0155

L_014F:
    VMCall L_069B

L_0155:
    WorkSetConst 0x8027, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_0161:
    WorkSetConst 0x8028, 0
    FlagGet 0x8023, 0x8025
    DebugPrint 0x8023
    DebugPrint 0x8026
    DebugPrint 0x8025
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush 0x8000
    VMStackPush 0x8001
    VMStackPush 0x8002
    WorkSet 0x8000, 80
    WorkSet 0x8001, 0x8026
    WorkSet 0x8002, 0x8025
    WorkMul 0x8001, 4
    WorkMul 0x8002, 2
    WorkAdd 0x8000, 0x8001
    WorkAdd 0x8000, 0x8002
    WordSetPlayerName 0
    ParentActorMessage MSGFILE_SCRIPT, 0x8000, 0, 0
    VMStackPop 0x8002
    VMStackPop 0x8001
    VMStackPop 0x8000
    ActorMessageClose
    BGMPlay SEQ_BGM_E_KANRANSYA
    ActorCommandExec 0x8011, DroppedItem_Movement_ReturnLostItem_Actor_1
    ActorCommandWait
    WorkSetConst 0x8028, 9
    WorkAdd 0x8028, 0x8026
    VMStackPush EVENT_WORK_NIMBASA_CITY_2_LOST_ITEM_RETURN_STATE
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0216
    VMStackPush 0x8025
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0216
    WorkAdd 0x8028, 2

L_0216:
    FadeOutBlackQ
    FadeWait
    FieldClose
    Call3DDemo 3, 0x8028
    FieldOpen
    ActorSetGPosition 255, 54, 1, 16, 0
    ActorSetGPosition 0x8011, 54, 1, 15, 1
    ActorSetEyeToEye
    FadeInBlackQ
    FadeWait
    BGMChangeMap
    WorkSetConst 0x8029, 0
    HollowRivalGetCounter 0x8029
    VMStackPush EVENT_WORK_NIMBASA_CITY_2_LOST_ITEM_RETURN_STATE
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_028E
    PokemonDexHaveNational 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush 0x8029
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_028E
    VMCall L_045E

L_028E:
    WorkSetConst 0x8029, 0
    VMStackPush 0x8000
    VMStackPush 0x8001
    VMStackPush 0x8002
    WorkSet 0x8000, 81
    WorkSet 0x8001, 0x8026
    WorkSet 0x8002, 0x8025
    WorkMul 0x8001, 4
    WorkMul 0x8002, 2
    WorkAdd 0x8000, 0x8001
    WorkAdd 0x8000, 0x8002
    WordSetPlayerName 0
    ParentActorMessage MSGFILE_SCRIPT, 0x8000, 0, 0
    VMStackPop 0x8002
    VMStackPop 0x8001
    VMStackPop 0x8000
    LastKeyWait
    ActorMessageClose
    ActorWalkRoute 0x8011, 45, 15, 0, 8, 1
    VMStackPush EVENT_WORK_NIMBASA_CITY_2_LOST_ITEM_RETURN_STATE
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0314
    VMSleep 20
    ActorCommandExec 255, DroppedItem_Movement_ReturnLostItem_Player

L_0314:
    ActorCommandWait
    ActorDelete 0x8011
    FlagSet 0x8023
    JoinAvenueRecordActivity 21
    VMCall L_0A10
    VMStackPush 0x8026
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_03D2
    VMStackPushFlag EVENT_FLAG_0x01a1
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_0x01eb
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_037A
    HollowRivalSetValue 1, 41
    VMJump L_03D2

L_037A:
    VMStackPushFlag EVENT_FLAG_0x01a1
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_0x01eb
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_03A9
    HollowRivalSetValue 1, 42
    VMJump L_03D2

L_03A9:
    VMStackPushFlag EVENT_FLAG_0x01a1
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_0x01eb
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_03D2
    HollowRivalSetValue 1, 43

L_03D2:
    VMStackPush 0x8026
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_03FB
    HollowRivalSetValue 3, 0

L_03FB:
    VMStackPush 0x8026
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0456
    VMStackPush EVENT_WORK_PINWHEEL_FOREST_2_GORM_CHEREN_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_043D
    HollowRivalSetValue 2, 14
    VMJump L_0456

L_043D:
    VMStackPush EVENT_WORK_PINWHEEL_FOREST_2_GORM_CHEREN_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0456
    HollowRivalSetValue 2, 0

L_0456:
    WorkSetConst 0x8028, 0
    VMReturn

L_045E:
    WorkSetConst 0x802a, 0
    WorkSetConst 0x802b, 0
    WorkSetConst 0x802c, 0
    TrainerCardGetSex 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0493
    WorkSetConst 0x802a, 104
    VMJump L_0499

L_0493:
    WorkSetConst 0x802a, 107

L_0499:
    TrainerCardGetSex 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_04BC
    WorkSetConst 0x802b, 12
    VMJump L_04C2

L_04BC:
    WorkSetConst 0x802b, 0

L_04C2:
    WorkAdd 0x802b, EVENT_WORK_DROPPED_ITEM_RETURN_COUNTER
    FieldTradeGetSpecies 0x802c, 0x802b
    WordSetPokemonSpecies 1, 0x802c
    WordSetPlayerName 0
    ParentActorMessage MSGFILE_SCRIPT, 0x802a, 0, 0
    YesNoWindow 0x8010
    ActorMessageClose
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0623
    WorkSetConst 0x802d, 0
    WorkSetConst 0x802e, 0
    WorkSetConst 0x802f, 0
    WorkSetConst 0x8030, 0
    WorkSetConst 0x8030, 1

L_0517:
    VMStackPush 0x8030
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_05BD
    CallPokemonSelect 0, 0x802f, 0x802d, 0
    VMStackPush 0x802f
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_05AB
    WorkSetConst 0x8031, 0
    FieldTradeCheck 0x8031, 0x802b, 0x802d
    VMStackPush 0x8031
    VMStackPushConst 4
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_059D
    WordSetPartyPokemonSpecies 2, 0x802d
    WordSetPokemonSpecies 1, 0x802c
    // "Trade [f000]ā\u0001\u0002 for [f000]ā\u0001\u0001?[f000]븁\u0000"
    SystemMessage GlobalDroppedItem_Text_Trade, 2
    YesNoWindow 0x8010
    SystemMessageClose
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0597
    WorkSetConst 0x8030, 0

L_0597:
    VMJump L_05A5

L_059D:
    // "That Pokémon can't be traded.[f000]븁\u0000"
    SystemMessage GlobalDroppedItem_Text_PokemonCantTraded, 2
    SystemMessageClose

L_05A5:
    VMJump L_05B1

L_05AB:
    WorkSetConst 0x8030, 0

L_05B1:
    WorkSetConst 0x8031, 0
    VMJump L_0517

L_05BD:
    VMStackPush 0x802f
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_061D
    WordSetPokemonSpecies 1, 0x802c
    WordSetPlayerName 0
    WorkAdd 0x802a, 1
    ParentActorMessage MSGFILE_SCRIPT, 0x802a, 0, 0
    ActorMessageClose
    PokemonPartyGetParam 0x802e, 0x802d, 5
    FieldTradeStart 0x802b, 0x802d
    WorkAdd EVENT_WORK_DROPPED_ITEM_RETURN_COUNTER, 1
    VMStackPush EVENT_WORK_DROPPED_ITEM_RETURN_COUNTER
    VMStackPushConst 12
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_0617
    WorkSetConst EVENT_WORK_DROPPED_ITEM_RETURN_COUNTER, 0

L_0617:
    HollowRivalSetSpecies 0x802e
    VMReturn

L_061D:
    VMJump L_0623

L_0623:
    WordSetPokemonSpecies 1, 0x802c
    WordSetPlayerName 0
    WorkAdd 0x802a, 2
    ParentActorMessage MSGFILE_SCRIPT, 0x802a, 0, 0
    LastKeyWait
    ActorMessageClose
    WorkSetConst 0x8030, 0
    WorkSetConst 0x802f, 0
    WorkSetConst 0x802e, 0
    WorkSetConst 0x802d, 0
    WorkSetConst 0x802c, 0
    WorkSetConst 0x802b, 0
    WorkSetConst 0x802a, 0
    VMReturn
    WorkSetConst 0x8032, 0
    WorkSetConst 0x8033, 0
    WorkSetConst 0x8034, 0
    CallPokemonSelect 0, 0x8034, 0x8032, 0
    WorkSetConst 0x8034, 0
    WorkSetConst 0x8033, 0
    WorkSetConst 0x8032, 0
    VMReturn

L_069B:
    WorkSetConst 0x8035, 0
    VMStackPush 0x8000
    VMStackPush 0x8001
    RTCGetSeason 0x8000
    TrainerCardGetSex 0x8001
    WorkSet 0x8021, 0x8000
    WorkMul 0x8021, 2
    WorkAdd 0x8021, 0x8001
    VMStackPop 0x8001
    VMStackPop 0x8000
    SeasonTrainerGetTrainerID 0x8021, 0x8022
    TrainerFlagGet 0x8022, 0x8024
    RTCGetSeason 0x8035
    WorkSetConst 0x8023, 229
    WorkAdd 0x8023, 0x8035
    FlagGet 0x8023, 0x8025
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMCall L_0701
    WorkSetConst 0x8035, 0
    VMReturn

L_0701:
    WorkSetConst 0x8036, 0
    WorkSetConst 0x8037, 0
    DebugPrint 0x8021
    DebugPrint 0x8024
    DebugPrint 0x8025
    FlagGet EVENT_FLAG_DAILY_0x0ab4, 0x8036
    VMStackPush 0x8036
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0787
    VMStackPush 0x8000
    VMStackPush 0x8001
    VMStackPush 0x8002
    WorkSet 0x8000, 4
    WorkSet 0x8001, 0x8021
    WorkSet 0x8002, 0x8025
    WorkMul 0x8001, 10
    WorkMul 0x8002, 5
    WorkAdd 0x8000, 0x8001
    WorkAdd 0x8000, 0x8002
    WordSetPlayerName 0
    ParentActorMessage MSGFILE_SCRIPT, 0x8000, 0, 0
    VMStackPop 0x8002
    VMStackPop 0x8001
    VMStackPop 0x8000
    LastKeyWait
    ActorMessageClose
    VMReturn

L_0787:
    VMStackPush 0x8000
    VMStackPush 0x8001
    VMStackPush 0x8002
    WorkSet 0x8000, 0
    WorkSet 0x8001, 0x8021
    WorkSet 0x8002, 0x8024
    WorkMul 0x8001, 10
    WorkMul 0x8002, 5
    WorkAdd 0x8000, 0x8001
    WorkAdd 0x8000, 0x8002
    WordSetPlayerName 0
    ParentActorMessage MSGFILE_SCRIPT, 0x8000, 0, 0
    VMStackPop 0x8002
    VMStackPop 0x8001
    VMStackPop 0x8000
    YesNoWindow 0x8036
    VMStackPush 0x8036
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0842
    VMStackPush 0x8000
    VMStackPush 0x8001
    VMStackPush 0x8002
    WorkSet 0x8000, 2
    WorkSet 0x8001, 0x8021
    WorkSet 0x8002, 0x8024
    WorkMul 0x8001, 10
    WorkMul 0x8002, 5
    WorkAdd 0x8000, 0x8001
    WorkAdd 0x8000, 0x8002
    WordSetPlayerName 0
    ParentActorMessage MSGFILE_SCRIPT, 0x8000, 0, 0
    VMStackPop 0x8002
    VMStackPop 0x8001
    VMStackPop 0x8000
    LastKeyWait
    ActorMessageClose
    VMReturn

L_0842:
    VMStackPush 0x8000
    VMStackPush 0x8001
    VMStackPush 0x8002
    WorkSet 0x8000, 1
    WorkSet 0x8001, 0x8021
    WorkSet 0x8002, 0x8024
    WorkMul 0x8001, 10
    WorkMul 0x8002, 5
    WorkAdd 0x8000, 0x8001
    WorkAdd 0x8000, 0x8002
    WordSetPlayerName 0
    ParentActorMessage MSGFILE_SCRIPT, 0x8000, 0, 0
    VMStackPop 0x8002
    VMStackPop 0x8001
    VMStackPop 0x8000
    ActorMessageClose
    CallTrainerBattle 0x8022, 0, 0
    TrainerBattleIsVictory 0x8036
    VMStackPush 0x8036
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_08BC
    CallTrainerLose
    VMReturn
    VMJump L_08BE

L_08BC:
    CallTrainerBattleEnd

L_08BE:
    VMStackPush 0x8000
    VMStackPush 0x8001
    VMStackPush 0x8002
    WorkSet 0x8000, 3
    WorkSet 0x8001, 0x8021
    WorkSet 0x8002, 0x8024
    WorkMul 0x8001, 10
    WorkMul 0x8002, 5
    WorkAdd 0x8000, 0x8001
    WorkAdd 0x8000, 0x8002
    WordSetPlayerName 0
    ParentActorMessage MSGFILE_SCRIPT, 0x8000, 0, 0
    VMStackPop 0x8002
    VMStackPop 0x8001
    VMStackPop 0x8000
    ActorMessageClose
    BGMPlay SEQ_BGM_E_KANRANSYA
    ActorCommandExec 0x8011, DroppedItem_Movement_ReturnLostItem_Actor_1
    ActorCommandWait
    WorkGet 0x8037, 0x8021
    WorkAdd 0x8037, 1
    FadeOutBlackQ
    FadeWait
    FieldClose
    Call3DDemo 3, 0x8037
    FieldOpen
    ActorSetGPosition 0x8011, 54, 1, 15, 1
    ActorSetEyeToEye
    FadeInBlackQ
    FadeWait
    BGMChangeMap
    VMStackPush 0x8000
    VMStackPush 0x8001
    VMStackPush 0x8002
    WorkSet 0x8000, 4
    WorkSet 0x8001, 0x8021
    WorkSet 0x8002, 0x8024
    WorkMul 0x8001, 10
    WorkMul 0x8002, 5
    WorkAdd 0x8000, 0x8001
    WorkAdd 0x8000, 0x8002
    WordSetPlayerName 0
    ParentActorMessage MSGFILE_SCRIPT, 0x8000, 0, 0
    VMStackPop 0x8002
    VMStackPop 0x8001
    VMStackPop 0x8000
    LastKeyWait
    ActorMessageClose
    JoinAvenueRecordActivity 21
    FlagSet EVENT_FLAG_DAILY_0x0ab4
    TrainerFlagGet 0x8022, 0x8036
    VMStackPush 0x8036
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_09C9
    FlagSet 0x8023
    VMJump L_09CD

L_09C9:
    TrainerFlagSet 0x8022

L_09CD:
    VMCall L_0A10
    WorkSetConst 0x8037, 0
    WorkSetConst 0x8036, 0
    VMReturn
    .balign 4, 0

DroppedItem_Movement_ReturnLostItem_Actor_1:
    Move MOVEMENT_WALK_UP_16F, 1
    MoveEnd
    WorkSetConst 0x8026, 0
    WorkSetConst 0x8025, 0
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8021, 0

L_0A10:
    WorkSetConst 0x8038, 0
    WorkSetConst 0x8039, 0
    WorkSetConst 0x803a, 0
    WorkSetConst 0x803b, 0
    WorkSetConst 0x803c, 0
    TrainerCardGetSex 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0A7B
    SeasonTrainerGetTrainerID 0, 0x803c
    TrainerFlagGet 0x803c, 0x8038
    SeasonTrainerGetTrainerID 2, 0x803c
    TrainerFlagGet 0x803c, 0x8039
    SeasonTrainerGetTrainerID 4, 0x803c
    TrainerFlagGet 0x803c, 0x803a
    SeasonTrainerGetTrainerID 6, 0x803c
    TrainerFlagGet 0x803c, 0x803b
    VMJump L_0AAB

L_0A7B:
    SeasonTrainerGetTrainerID 1, 0x803c
    TrainerFlagGet 0x803c, 0x8038
    SeasonTrainerGetTrainerID 3, 0x803c
    TrainerFlagGet 0x803c, 0x8039
    SeasonTrainerGetTrainerID 5, 0x803c
    TrainerFlagGet 0x803c, 0x803a
    SeasonTrainerGetTrainerID 7, 0x803c
    TrainerFlagGet 0x803c, 0x803b

L_0AAB:
    VMStackPush 0x8038
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush 0x8039
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush 0x803a
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush 0x803b
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_LOST_ITEM_RETURN_SLOT_1
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_LOST_ITEM_RETURN_SLOT_2
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_LOST_ITEM_RETURN_SLOT_3
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_LOST_ITEM_RETURN_SLOT_4
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_LOST_ITEM_RETURN_SLOT_5
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0B42
    MedalGive 181

L_0B42:
    WorkSetConst 0x803c, 0
    WorkSetConst 0x803b, 0
    WorkSetConst 0x803a, 0
    WorkSetConst 0x8039, 0
    WorkSetConst 0x8038, 0
    VMReturn

L_0B62:
    WorkSetConst 0x803d, 0
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    WordSetPlayerName 0
    ActorCommandExec 0x8011, DroppedItem_Movement_ReturnLostItem_Actor_2
    ActorCommandWait
    // "No! I'm not who you think![f000]븁\u0000\n...What?\nYou're [f000]Ā\u0001\u0000?[f000]븁\u0000\nI'm so sorry![f000]븁\u0000\nI thought you were someone else.[f000]븁\u0000\nWell, uh...\nIt's nice to meet you.[f000]븁\u0000\nI'm Yancy![f000]븁\u0000\nYou were different than I imagined,\nso I was a little surprised...[f000]븁\u0000\nAh ha ha...[f000]븁\u0000\n...[f000]븁\u0000\nI suppose so!\nWe can just talk normally![f000]븁\u0000\nHee hee![f000]븁\u0000"
    // "No! I'm not who you think![f000]븁\u0000\n...What?\nYou're [f000]Ā\u0001\u0000?[f000]븁\u0000\nI'm so sorry![f000]븁\u0000\nI thought you were someone else.[f000]븁\u0000\nWell, uh...\nI guess, um, nice to meet you![f000]븁\u0000\nI'm Curtis![f000]븁\u0000\nYou were different than I imagined,\nso I was a little surprised...[f000]븁\u0000\nAh ha ha...[f000]븁\u0000\n...[f000]븁\u0000\nI suppose so!\nWe can just talk normally![f000]븁\u0000"
    ActorMessageGendered 1024, GlobalDroppedItem_Text_NoImNotWho, GlobalDroppedItem_Text_NoImNotWho_2, 0x8011, 0, 0
    MessageWindowCloseAll
    TrainerCardGetSex 0x803d
    SEPlay SEQ_SE_ARDEMO_01
    WorkCmpConst 0x803d, 0
    VMJumpIf CMP_EQ, L_0BA6
    VMJump L_0BB2

L_0BA6:
    // "[f000]Ā\u0001\u0000 handed over\nYancy's Dropped Item![f000]븁\u0000"
    SystemMessage GlobalDroppedItem_Text_HandedOverYancysDropped, 2
    VMJump L_0BD1

L_0BB2:
    WorkCmpConst 0x803d, 1
    VMJumpIf CMP_EQ, L_0BC5
    VMJump L_0BD1

L_0BC5:
    // "[f000]Ā\u0001\u0000 handed over\nCurtis's Dropped Item![f000]븁\u0000"
    SystemMessage GlobalDroppedItem_Text_HandedOverCurtissDropped, 2
    VMJump L_0BD1

L_0BD1:
    SystemMessageClose
    SEWait
    WorkCmpConst 0x803d, 0
    VMJumpIf CMP_EQ, L_0BE8
    VMJump L_0BF6

L_0BE8:
    ItemSub ITEM_DROPPED_ITEM_FEMALE, 1, 0x8010
    VMJump L_0C17

L_0BF6:
    WorkCmpConst 0x803d, 1
    VMJumpIf CMP_EQ, L_0C09
    VMJump L_0C17

L_0C09:
    ItemSub ITEM_DROPPED_ITEM_MALE, 1, 0x8010
    VMJump L_0C17

L_0C17:
    // "Thank you, [f000]Ā\u0001\u0000.[f000]븁\u0000\nI'm sorry I couldn't find\nthe time to pick it up earlier.[f000]븁\u0000\nBut I really enjoyed talking with you,\nso maybe I was a little lucky![f000]븁\u0000\nAh ha ha...[f000]븁\u0000\nUm... If you don't mind\ncan I still call you sometime?[f000]븁\u0000\n...[f000]븁\u0000\nPhew.\nI was really scared you might say no.[f000]븁\u0000"
    // "Thank you, [f000]Ā\u0001\u0000.[f000]븁\u0000\nI'm sorry I couldn't find\nthe time to pick it up earlier.[f000]븁\u0000\nBut I really enjoyed talking with you,\nso maybe I was a little lucky![f000]븁\u0000\nAh ha ha...[f000]븁\u0000\nUm... If you don't mind,\ncan I still call you sometime?[f000]븁\u0000\n...[f000]븁\u0000\nPhew.\nI was really scared you might say no![f000]븁\u0000"
    ActorMessageGendered 1024, GlobalDroppedItem_Text_ThankImSorryCouldnt, GlobalDroppedItem_Text_ThankImSorryCouldnt_2, 0x8011, 0, 0
    MessageWindowCloseAll
    WorkCmpConst 0x803d, 0
    VMJumpIf CMP_EQ, L_0C3A
    VMJump L_0C46

L_0C3A:
    // "Reregistered Yancy\nin the Xtransceiver![f000]븁\u0000"
    SystemMessage GlobalDroppedItem_Text_ReregisteredYancyXtransceiver, 2
    VMJump L_0C65

L_0C46:
    WorkCmpConst 0x803d, 1
    VMJumpIf CMP_EQ, L_0C59
    VMJump L_0C65

L_0C59:
    // "Reregistered Curtis\nin the Xtransceiver![f000]븁\u0000"
    SystemMessage GlobalDroppedItem_Text_ReregisteredCurtisXtransceiver, 2
    VMJump L_0C65

L_0C65:
    SEPlay SEQ_SE_SW_LC_NO
    SEWait
    SystemMessageClose
    // "Can I ask you one more thing?[f000]븁\u0000\nI called you on the Xtransceiver\ntoo often, and Ma...[f000]븀\u0000\nI mean one of my coworkers...[f000]븀\u0000\ngot really mad at me...[f000]븁\u0000\nSo, [f000]Ā\u0001\u0000,\ncould you call me?[f000]븁\u0000\n...[f000]븁\u0000\nWhat? Really? Thanks...[f000]븁\u0000\n[f000]Ā\u0001\u0000, you're really nice.[f000]븁\u0000\nHee hee...[f000]븁\u0000\nI'm usually at work, and sometimes\nI have trouble picking up a signal...[f000]븁\u0000\nBut I'd like it if you check your\nXtransceiver often and give me a call...[f000]븁\u0000\nAh ha ha![f000]븁\u0000\nWell, I'll be heading home!\nGood-bye, [f000]Ā\u0001\u0000![f000]븁\u0000"
    // "Can I ask you one more thing?[f000]븁\u0000\nI called you on the Xtransceiver\ntoo often, and Ma...[f000]븀\u0000\nI mean one of my coworkers...[f000]븀\u0000\ngot really mad at me...[f000]븁\u0000\nSo, [f000]Ā\u0001\u0000,\ncould you call me?[f000]븁\u0000\n...[f000]븁\u0000\nWhat? Really? Thanks...[f000]븁\u0000\n[f000]Ā\u0001\u0000, you're really nice.[f000]븁\u0000\nI'm usually at work, and sometimes\nI have trouble picking up a signal...[f000]븁\u0000\nBut I'd like it if you check your\nXtransceiver often, and give me a call...[f000]븁\u0000\nAh ha ha![f000]븁\u0000\nWell, I'll be heading home!\nGood-bye, [f000]Ā\u0001\u0000![f000]븁\u0000"
    ActorMessageGendered 1024, GlobalDroppedItem_Text_CanAskOneMore, GlobalDroppedItem_Text_CanAskOneMore_2, 0x8011, 0, 0
    MessageWindowCloseAll
    PlayerGetDirection 0x8010
    WorkCmpConst 0x8010, 3
    VMJumpIf CMP_EQ, L_0C94
    VMJump L_0CA8

L_0C94:
    ActorWalkRoute 0x8011, 45, 16, 0, 8, 1
    VMJump L_0CB6

L_0CA8:
    ActorWalkRoute 0x8011, 45, 15, 0, 8, 1

L_0CB6:
    VMSleep 20
    ActorCommandExec 255, DroppedItem_Movement_ReturnLostItem_Player
    ActorCommandWait
    ActorDelete 0x8011
    WorkSetConst 0x803d, 0
    VMReturn
    Move MOVEMENT_FACE_UP, 1
    MoveEnd
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

DroppedItem_Movement_ReturnLostItem_Player:
    Move MOVEMENT_FACE_LEFT, 1
    MoveEnd
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd

DroppedItem_Movement_ReturnLostItem_Actor_2:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
