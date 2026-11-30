#include "asm/field_script.inc"
#include "text/script/royal_unova.h"

// Script plugin 2, from the zones that use this file

    ScriptEntry RoyalUnova_Event_CruiseEnd
    ScriptEntry RoyalUnova_Npc_TrainerCount
    ScriptEntry RoyalUnova_Npc_CabinHint
    ScriptEntry RoyalUnova_Npc_Attendant
    ScriptEntry RoyalUnova_Npc_Attendant_2
    ScriptEntry RoyalUnova_Npc_CabinInfo
    ScriptEntry RoyalUnova_Npc_Youngster
    ScriptEntry RoyalUnova_Npc_Passenger
    ScriptEntry RoyalUnova_Npc_Musician
    ScriptEntry RoyalUnova_Npc_SchoolKid
    ScriptEntry RoyalUnova_Npc_OldMan
    ScriptEntry RoyalUnova_Npc_ShipTrainer
    ScriptEntry RoyalUnova_Npc_ShipTrainer_2
    ScriptEntry RoyalUnova_Npc_ShipTrainer_3
    ScriptEntry RoyalUnova_Npc_ShipTrainer_4
    ScriptEntry RoyalUnova_Npc_ShipTrainer_5
    ScriptEntry RoyalUnova_Npc_ShipTrainer_6
    ScriptEntry RoyalUnova_Npc_ShipTrainer_7
    ScriptEntry RoyalUnova_Npc_ShipTrainer_8
    ScriptEntry RoyalUnova_Npc_ShipTrainer_9
    ScriptEntry RoyalUnova_Npc_ShipTrainer_10
    ScriptEntry RoyalUnova_Npc_ShipTrainer_11
    ScriptEntry RoyalUnova_Npc_ShipTrainer_12
    ScriptEntry RoyalUnova_Npc_ShipTrainer_13
    ScriptEntry RoyalUnova_Npc_ShipTrainer_14
    ScriptEntry RoyalUnova_Npc_ShipBattle
    ScriptEntry RoyalUnova_Init_ShipRooms
    ScriptEntry RoyalUnova_Trigger_CruiseEnd
    ScriptEntry RoyalUnova_Event_DepartToCastelia
    ScriptEntry RoyalUnova_Init_SetActorPosition
    ScriptEntriesEnd

RoyalUnova_Init_SetActorPosition:
    VMStackPush EVENT_WORK_ROYAL_UNOVA_DEPARTURE_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0099
    ActorSetGPosition 0, 29, 3, 28, 1

L_0099:
    VMHalt

RoyalUnova_Init_ShipRooms:
    PleasureBoatGetRoomInfo 0, 4, 0, EVENT_WORK_0x4020
    PleasureBoatGetRoomInfo 1, 4, 0, EVENT_WORK_0x4021
    PleasureBoatGetRoomInfo 2, 4, 0, EVENT_WORK_0x4022
    PleasureBoatGetRoomInfo 3, 4, 0, EVENT_WORK_0x4023
    PleasureBoatGetRoomInfo 4, 4, 0, EVENT_WORK_0x4024
    PleasureBoatGetRoomInfo 5, 4, 0, EVENT_WORK_0x4025
    PleasureBoatGetRoomInfo 6, 4, 0, EVENT_WORK_0x4026
    PleasureBoatGetRoomInfo 7, 4, 0, EVENT_WORK_0x4027
    PleasureBoatGetRoomInfo 8, 4, 0, EVENT_WORK_0x4028
    PleasureBoatGetRoomInfo 9, 4, 0, EVENT_WORK_0x4029
    PleasureBoatGetRoomInfo 10, 4, 0, EVENT_WORK_0x402a
    PleasureBoatGetRoomInfo 11, 4, 0, EVENT_WORK_0x402b
    PleasureBoatGetRoomInfo 12, 4, 0, EVENT_WORK_0x402c
    PleasureBoatGetRoomInfo 13, 4, 0, EVENT_WORK_0x402d
    PleasureBoatGetRoomInfo 14, 4, 0, EVENT_WORK_0x402e
    VMHalt

RoyalUnova_Event_CruiseEnd:
    ActorsPauseAll
    SEWait
    // "Thank you for sailing with us.[f000]븁\u0000\nThis cruise ship will arrive\nin Castelia City shortly.[f000]븁\u0000"
    SystemMessage RoyalUnova_Text_ThankSailingUsCruise, 2
    SystemMessageClose
    StopClock
    FadeOutBlack
    FadeWait
    VMCall L_083D
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

RoyalUnova_Npc_TrainerCount:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    PleasureBoat_GetInfo 4, 0x8020
    PleasureBoat_GetInfo 5, 0x8021
    WordSetNumber 3, 0x8020, 1
    WordSetNumber 4, 0x8021, 1
    VMStackPush 0x8020
    VMStackPush 0x8021
    VMStackCmp CMP_LE
    VMJumpIf CMP_STACK, L_01AD
    // "The number of Trainers aboard the\nRoyal Unova today is [f000]Ȁ\u0001\u0003.[f000]븀\u0000\nYou... Congratulations![f000]븁\u0000\nYou've won against every Trainer\non the ship![f000]븁\u0000\nThe ship is nearing the port.\nWould you like to get off the ship?"
    ParentActorMessage MSGFILE_SCRIPT, RoyalUnova_Text_NumberTrainersAboardRoyal, 0, 0
    VMJump L_01DA

L_01AD:
    VMStackPush 0x8021
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01D0
    // "The number of Trainers on the\nRoyal Unova today is [f000]Ȁ\u0001\u0003.[f000]븁\u0000\nThe ship is nearing the port.\nWould you like to get off the ship?"
    ParentActorMessage MSGFILE_SCRIPT, RoyalUnova_Text_NumberTrainersRoyalUnova_2, 0, 0
    VMJump L_01DA

L_01D0:
    // "The number of Trainers on the\nRoyal Unova today is [f000]Ȁ\u0001\u0003.[f000]븀\u0000\nAnd you've won against [f000]Ȁ\u0001\u0004.[f000]븁\u0000\nThe ship is nearing the port.\nWould you like to get off the ship?"
    ParentActorMessage MSGFILE_SCRIPT, RoyalUnova_Text_NumberTrainersRoyalUnova, 0, 0

L_01DA:
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_020F
    // "Certainly. Just a moment, please.[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, RoyalUnova_Text_CertainlyJustMomentPlease, 0, 0
    ActorMessageClose
    StopClock
    FadeOutBlack
    FadeWait
    VMCall L_083D
    VMJump L_021D

L_020F:
    // "Certainly.\nPlease continue to have a great time!"
    ParentActorMessage MSGFILE_SCRIPT, RoyalUnova_Text_CertainlyPleaseContinueHave, 0, 0
    LastKeyWait
    ActorMessageClose

L_021D:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

RoyalUnova_Npc_CabinHint:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPushFlag EVENT_FLAG_ROYAL_UNOVA_HEARD_CABIN_HINT
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0252
    // "There are a lot of cabins in this big ship!\nI would like to give you advice 'cause[f000]븀\u0000\nyou need help finding Trainers![f000]븁\u0000\nDo you want to listen to my hint?"
    ParentActorMessage MSGFILE_SCRIPT, RoyalUnova_Text_ThereLotCabinsBig, 0, 0
    FlagSet EVENT_FLAG_ROYAL_UNOVA_HEARD_CABIN_HINT
    VMJump L_025C

L_0252:
    // "Do you want to know a hint\nabout looking for Trainers?"
    ParentActorMessage MSGFILE_SCRIPT, RoyalUnova_Text_WantKnowHintAbout, 0, 0

L_025C:
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02FB
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0
    PleasureBoat_GetInfo 0, 0x8022
    PleasureBoat_GetInfo 1, 0x8023
    WordSetNumber 0, 0x8022, 1
    WordSetNumber 1, 0x8023, 1
    VMStackPush 0x8022
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02C0
    // "Today...[f000]븁\u0000\nThe number of people on the starboard\nside is [f000]Ȁ\u0001\u0001, and...none on the port side."
    ParentActorMessage MSGFILE_SCRIPT, RoyalUnova_Text_TodayNumberPeopleStarboard, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_02F5

L_02C0:
    VMStackPush 0x8023
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02E7
    // "Today...[f000]븁\u0000\nThe number of people on the port side is\n[f000]Ȁ\u0001\u0000, and...none on the starboard side."
    ParentActorMessage MSGFILE_SCRIPT, RoyalUnova_Text_TodayNumberPeoplePort, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_02F5

L_02E7:
    // "Today...[f000]븁\u0000\nAs for people, we have [f000]Ȁ\u0001\u0000 on the\nport side and [f000]Ȁ\u0001\u0001 on the starboard side."
    ParentActorMessage MSGFILE_SCRIPT, RoyalUnova_Text_TodayPeopleWeHave, 0, 0
    LastKeyWait
    ActorMessageClose

L_02F5:
    VMJump L_0309

L_02FB:
    // "If you're so inclined, speak to me.\nI will give you a hint anytime."
    ParentActorMessage MSGFILE_SCRIPT, RoyalUnova_Text_IfYoureInclinedSpeak, 0, 0
    LastKeyWait
    ActorMessageClose

L_0309:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

RoyalUnova_Npc_Attendant:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Some guests like to tell really long\nstories, and they just keep talking[f000]븀\u0000\nuntil they hear a whistle!"
    ParentActorMessage MSGFILE_SCRIPT, RoyalUnova_Text_SomeGuestsLikeTell, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

RoyalUnova_Npc_Attendant_2:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The Royal Unova's renowned observation\ndeck is just ahead."
    ParentActorMessage MSGFILE_SCRIPT, RoyalUnova_Text_RoyalUnovasRenownedObservation, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

RoyalUnova_Npc_CabinInfo:
    ActorsPauseAll
    WorkSetConst 0x8024, 0
    PleasureBoat_GetInfo 3, 0x8024
    VMStackPush 0x8024
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0382
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "If you’re looking in the cabins with\nblue doors for someone to battle,[f000]븀\u0000\nyou’ll find only one Trainer there today."
    ParentActorMessage MSGFILE_SCRIPT, RoyalUnova_Text_IfYoureLookingCabins, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_039D

L_0382:
    WordSetNumber 2, 0x8024, 1
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "It seems the number of Trainers in the\ncabins with blue doors today is [f000]Ȁ\u0001\u0002."
    ParentActorMessage MSGFILE_SCRIPT, RoyalUnova_Text_SeemsNumberTrainersCabins, 0, 0
    LastKeyWait
    ActorMessageClose

L_039D:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

RoyalUnova_Npc_Youngster:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "It's running on the ocean!\nWhat a peculiar thing to see!"
    ParentActorMessage MSGFILE_SCRIPT, RoyalUnova_Text_ItsRunningOceanWhat, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

RoyalUnova_Npc_Passenger:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I can't make up my mind whether to go to\nthe observation deck or battle some[f000]븀\u0000\nTrainers in the cabins."
    ParentActorMessage MSGFILE_SCRIPT, RoyalUnova_Text_CantMakeUpMind, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

RoyalUnova_Npc_Musician:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I'm running with the rhythm of the waves,\nbut it's a real challenge!"
    ParentActorMessage MSGFILE_SCRIPT, RoyalUnova_Text_ImRunningRhythmWaves, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

RoyalUnova_Npc_SchoolKid:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Having battles on the ship and seeing\nthe scenery from the deck...[f000]븀\u0000\nThis ship is the best!"
    ParentActorMessage MSGFILE_SCRIPT, RoyalUnova_Text_HavingBattlesShipSeeing, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

RoyalUnova_Npc_OldMan:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I've been wondering which cabin to enter\nthis whole time!"
    ParentActorMessage MSGFILE_SCRIPT, RoyalUnova_Text_IveBeenWonderingWhich, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

RoyalUnova_Npc_ShipTrainer:
    ActorsPauseAll
    WorkSetConst EVENT_WORK_LOCAL_00, 0
    VMCall L_055B
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

RoyalUnova_Npc_ShipTrainer_2:
    ActorsPauseAll
    WorkSetConst EVENT_WORK_LOCAL_00, 1
    VMCall L_055B
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

RoyalUnova_Npc_ShipTrainer_3:
    ActorsPauseAll
    WorkSetConst EVENT_WORK_LOCAL_00, 2
    VMCall L_055B
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

RoyalUnova_Npc_ShipTrainer_4:
    ActorsPauseAll
    WorkSetConst EVENT_WORK_LOCAL_00, 3
    VMCall L_055B
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

RoyalUnova_Npc_ShipTrainer_5:
    ActorsPauseAll
    WorkSetConst EVENT_WORK_LOCAL_00, 4
    VMCall L_055B
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

RoyalUnova_Npc_ShipTrainer_6:
    ActorsPauseAll
    WorkSetConst EVENT_WORK_LOCAL_00, 5
    VMCall L_055B
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

RoyalUnova_Npc_ShipTrainer_7:
    ActorsPauseAll
    WorkSetConst EVENT_WORK_LOCAL_00, 6
    VMCall L_055B
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

RoyalUnova_Npc_ShipTrainer_8:
    ActorsPauseAll
    WorkSetConst EVENT_WORK_LOCAL_00, 7
    VMCall L_055B
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

RoyalUnova_Npc_ShipTrainer_9:
    ActorsPauseAll
    WorkSetConst EVENT_WORK_LOCAL_00, 8
    VMCall L_055B
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

RoyalUnova_Npc_ShipTrainer_10:
    ActorsPauseAll
    WorkSetConst EVENT_WORK_LOCAL_00, 9
    VMCall L_055B
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

RoyalUnova_Npc_ShipTrainer_11:
    ActorsPauseAll
    WorkSetConst EVENT_WORK_LOCAL_00, 10
    VMCall L_055B
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

RoyalUnova_Npc_ShipTrainer_12:
    ActorsPauseAll
    WorkSetConst EVENT_WORK_LOCAL_00, 11
    VMCall L_055B
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

RoyalUnova_Npc_ShipTrainer_13:
    ActorsPauseAll
    WorkSetConst EVENT_WORK_LOCAL_00, 12
    VMCall L_055B
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

RoyalUnova_Npc_ShipTrainer_14:
    ActorsPauseAll
    WorkSetConst EVENT_WORK_LOCAL_00, 13
    VMCall L_055B
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

RoyalUnova_Npc_ShipBattle:
    ActorsPauseAll
    WorkSetConst EVENT_WORK_LOCAL_00, 14
    VMCall L_055B
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_055B:
    WorkSetConst 0x8025, 0
    PleasureBoatGetRoomInfo EVENT_WORK_LOCAL_00, 5, 0, 0x8025
    DebugPrint 0x8025
    VMStackPush 0x8025
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_058E
    VMCall L_05CE
    VMJump L_05CC

L_058E:
    VMStackPush 0x8025
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_05AD
    VMCall L_06FE
    VMJump L_05CC

L_05AD:
    VMStackPush 0x8025
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_05CC
    VMCall L_072E
    VMJump L_05CC

L_05CC:
    VMReturn

L_05CE:
    WorkSetConst 0x8026, 0
    WorkSetConst 0x8027, 0
    WorkSetConst 0x8028, 0
    PleasureBoatGetRoomInfo EVENT_WORK_LOCAL_00, 8, 0, 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0627
    WorkSetConst 0x8028, 1
    PleasureBoatGetRoomInfo EVENT_WORK_LOCAL_00, 7, 0x8028, 0x8026
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    ParentActorMessage MSGFILE_SCRIPT, 0x8026, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_06FC

L_0627:
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_06D8
    WorkSetConst 0x8028, 0
    PleasureBoatGetRoomInfo EVENT_WORK_LOCAL_00, 7, 0x8028, 0x8026
    PleasureBoatGetRoomInfo EVENT_WORK_LOCAL_00, 6, 0, 0x8027
    DebugPrint 0x8027
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    ParentActorMessage MSGFILE_SCRIPT, 0x8026, 0, 0
    ActorMessageClose
    CallTrainerBattle 0x8027, 0, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0691
    CallTrainerBattleEnd
    VMJump L_0693

L_0691:
    CallTrainerLose

L_0693:
    SetTrainerInfo EVENT_WORK_LOCAL_00, 8, 0, 1
    WorkSetConst 0x8029, 0
    WorkSetConst 0x802a, 0
    PleasureBoat_GetInfo 4, 0x8029
    PleasureBoat_GetInfo 5, 0x802a
    VMStackPush 0x8029
    VMStackPush 0x802a
    VMStackCmp CMP_LE
    VMJumpIf CMP_STACK, L_06D2
    // "Won against every Trainer on the ship!"
    SystemMessage RoyalUnova_Text_WonAgainstEveryTrainer, 2
    LastKeyWait
    SystemMessageClose

L_06D2:
    VMJump L_06FC

L_06D8:
    WorkSetConst 0x8028, 1
    PleasureBoatGetRoomInfo EVENT_WORK_LOCAL_00, 7, 0x8028, 0x8026
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    ParentActorMessage MSGFILE_SCRIPT, 0x8026, 0, 0
    LastKeyWait
    ActorMessageClose

L_06FC:
    VMReturn

L_06FE:
    WorkSetConst 0x802b, 0
    PleasureBoatGetRoomInfo EVENT_WORK_LOCAL_00, 7, 0, 0x802b
    DebugPrint 0x802b
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    ParentActorMessage MSGFILE_SCRIPT, 0x802b, 0, 0
    LastKeyWait
    ActorMessageClose
    AdvanceClock 10, 1
    VMReturn

L_072E:
    WorkSetConst 0x802c, 0
    PleasureBoatGetRoomInfo EVENT_WORK_LOCAL_00, 7, 0, 0x802c
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    ParentActorMessage MSGFILE_SCRIPT, 0x802c, 0, 0
    ActorMessageClose
    SEPlay SEQ_SE_FLD_78
    SEWait
    PleasureBoatGetRoomInfo EVENT_WORK_LOCAL_00, 7, 1, 0x802c
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    ParentActorMessage MSGFILE_SCRIPT, 0x802c, 0, 0
    LastKeyWait
    ActorMessageClose
    AdvanceClock 45, 0
    VMReturn

RoyalUnova_Trigger_CruiseEnd:
    ActorsPauseAll
    SEPlay SEQ_SE_KAIDAN
    FadeOutBlackQ
    SEWait
    FadeWait
    FieldClose
    CallRoyalUnovaView 0x8010
    FieldOpen
    FadeInBlackQ
    ActorCommandExec 255, RoyalUnova_Movement_CruiseEnd_Player
    ActorCommandWait
    FadeWait
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_07CB
    SEPlay SEQ_SE_FLD_78
    SEWait
    // "Thank you for sailing with us.[f000]븁\u0000\nThis cruise ship will arrive\nin Castelia City shortly.[f000]븁\u0000"
    SystemMessage RoyalUnova_Text_ThankSailingUsCruise, 2
    SystemMessageClose
    StopClock
    FadeOutBlack
    FadeWait
    VMCall L_083D

L_07CB:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

RoyalUnova_Movement_CruiseEnd_Player:
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

RoyalUnova_Event_DepartToCastelia:
    ActorsPauseAll
    WorkSetConst 0x802d, 0
    PleasureBoat_Create EVENT_FLAG_GAME_CLEARED
    PleasureBoat_GetInfo 4, 0x802d
    ActorCommandExec 0, RoyalUnova_Movement_DepartToCastelia_Npc0
    ActorCommandExec 255, RoyalUnova_Movement_DepartToCastelia_Player
    ActorCommandWait
    WordSetNumber 3, 0x802d, 1
    // "Thank you very much for sailing with us\non the Royal Unova.[f000]븁\u0000\nThe number of Trainers aboard the\nRoyal Unova today is [f000]Ȁ\u0001\u0003.[f000]븀\u0000\nPlease enjoy the trip.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, RoyalUnova_Text_ThankVeryMuchSailing, 0, 0, 0
    ActorMessageClose
    WorkSetConst 0x802d, 0
    FadeOutBlackQ
    FadeWait
    FadeExWait
    FieldClose
    Call3DDemo 2, 0
    FieldOpen
    FadeInBlackQ
    FadeWait
    FadeExWait
    WorkSetConst EVENT_WORK_ROYAL_UNOVA_DEPARTURE_STATE, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_083D:
    WorkSetConst 0x802e, 0
    WorkSetConst 0x802f, 0
    PleasureBoat_GetInfo 4, 0x802e
    PleasureBoat_GetInfo 5, 0x802f
    VMStackPush 0x802e
    VMStackPush 0x802f
    VMStackCmp CMP_LE
    VMJumpIf CMP_STACK, L_086E
    WorkSetConst EVENT_WORK_ROYAL_UNOVA_DEPARTURE_STATE, 2

L_086E:
    PleasureBoat_Free
    RTReserveScript SCRIPT_ID(CasteliaCity11_Event_RoyalUnovaFinish)
    MapChangeCore ZONE_CASTELIA_CITY_11, 19, 0, 16, 2
    VMReturn
    .balign 4, 0

RoyalUnova_Movement_DepartToCastelia_Npc0:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_UP_8F, 8
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WAIT_16F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_UP_8F, 2
    MoveEnd

RoyalUnova_Movement_DepartToCastelia_Player:
    Move MOVEMENT_WAIT_16F, 1
    Move MOVEMENT_WALK_UP_8F, 12
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd
