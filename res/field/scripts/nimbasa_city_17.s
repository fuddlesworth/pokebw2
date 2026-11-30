#include "asm/field_script.inc"
#include "text/script/nimbasa_city_17.h"

    ScriptEntry NimbasaCity17_Init_Setup
    ScriptEntry NimbasaCity17_Trigger_CoasterSwitch1
    ScriptEntry NimbasaCity17_Trigger_CoasterSwitch2
    ScriptEntry NimbasaCity17_Trigger_CoasterSwitch3
    ScriptEntry NimbasaCity17_Trigger_CoasterSwitch4
    ScriptEntry NimbasaCity17_Event_CoasterRideIntro
    ScriptEntry NimbasaCity17_Event_CoasterTrainerBattles
    ScriptEntry NimbasaCity17_Npc_RichBoy
    ScriptEntry NimbasaCity17_Npc_Lady
    ScriptEntry NimbasaCity17_Event_Unused1
    ScriptEntry NimbasaCity17_Event_Unused2
    ScriptEntry NimbasaCity17_Event_AddActor
    ScriptEntry NimbasaCity17_Init_PlaceNpcs
    ScriptEntry NimbasaCity17_Init_CoasterAmbience
    ScriptEntry NimbasaCity17_Npc_GymLeaderFan
    ScriptEntry NimbasaCity17_Npc_Woman
    ScriptEntry NimbasaCity17_Npc_Youngster
    ScriptEntry NimbasaCity17_Npc_Man
    ScriptEntriesEnd

NimbasaCity17_Init_Setup:
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    VMStackPushFlag EVENT_FLAG_NIMBASA_CITY_17_COASTER_TRAINERS_BEATEN_A
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0075
    WorkSetConst 0x8020, 1
    VMJump L_007B

L_0075:
    WorkSetConst 0x8020, 0

L_007B:
    VMStackPushFlag EVENT_FLAG_NIMBASA_CITY_17_COASTER_TRAINERS_BEATEN_B
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_009A
    WorkSetConst 0x8021, 1
    VMJump L_00A0

L_009A:
    WorkSetConst 0x8021, 0

L_00A0:
    GimmickSetNimbasaFlags 0x8020, 0x8021
    VMHalt

NimbasaCity17_Init_PlaceNpcs:
    VMStackPushFlag EVENT_FLAG_NIMBASA_CITY_17_COASTER_TRAINERS_BEATEN_A
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00C7
    ActorSetGPosition 1, 17, 2, 17, 2

L_00C7:
    VMStackPushFlag EVENT_FLAG_NIMBASA_CITY_17_COASTER_TRAINERS_BEATEN_B
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00E6
    ActorSetGPosition 0, 51, 2, 42, 2

L_00E6:
    VMHalt

NimbasaCity17_Init_CoasterAmbience:
    FieldGetContinueFlag 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0101
    RollerCoasterAmbienceStart

L_0101:
    VMHalt

NimbasaCity17_Event_Unused1:
    ActorsPauseAll
    ActorCommandExec 255, NimbasaCity17_Movement_Unused1_Player
    ActorCommandWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

NimbasaCity17_Movement_Unused1_Player:
    Move MOVEMENT_JUMP_LEFT_2_G16F, 1
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

NimbasaCity17_Event_Unused2:
    ActorsPauseAll
    ActorCommandExec 255, NimbasaCity17_Movement_Unused2_Player
    ActorCommandWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

NimbasaCity17_Movement_Unused2_Player:
    Move MOVEMENT_JUMP_RIGHT_2_G16F, 1
    MoveEnd

NimbasaCity17_Event_AddActor:
    ActorsPauseAll
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0
    PlayerGetGPosition 0x8022, 0x8023
    VMStackPush 0x8022
    VMStackPushConst 16
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0173
    VMCall L_018B
    VMJump L_0179

L_0173:
    VMCall L_0195

L_0179:
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8022, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_018B:
    FlagReset EVENT_FLAG_NIMBASA_CITY_17_HIDE_RICH_BOY
    ActorAdd 1
    VMReturn

L_0195:
    FlagReset EVENT_FLAG_NIMBASA_CITY_17_HIDE_LADY
    ActorAdd 0
    VMReturn

NimbasaCity17_Trigger_CoasterSwitch1:
    ActorsPauseAll
    RollerCoasterCallSwitch 0
    VMCall L_01E7
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity17_Trigger_CoasterSwitch2:
    ActorsPauseAll
    RollerCoasterCallSwitch 1
    VMCall L_01E7
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity17_Trigger_CoasterSwitch3:
    ActorsPauseAll
    RollerCoasterCallSwitch 2
    VMCall L_01E7
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity17_Trigger_CoasterSwitch4:
    ActorsPauseAll
    RollerCoasterCallSwitch 3
    VMCall L_01E7
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_01E7:
    WordSetPlayerName 0
    // "[f000]Ā\u0001\u0000 pressed the switch.[f000]븁\u0000\nThe roller coaster's path\nhas been changed!"
    SystemMessage NimbasaCity17_Text_PressedSwitchRollerCoasters, 2
    LastKeyWait
    SystemMessageClose
    VMReturn

NimbasaCity17_Event_CoasterRideIntro:
    ActorsPauseAll
    ActorCommandExec 255, NimbasaCity17_Movement_CoasterRideIntro_Player_1
    ActorCommandWait
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8025, 0
    PlayerGetGPosition 0x8024, 0x8025
    VMStackPush 0x8024
    VMStackPushConst 16
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0233
    VMCall L_024B
    VMJump L_0239

L_0233:
    VMCall L_026D

L_0239:
    WorkSetConst 0x8025, 0
    WorkSetConst 0x8024, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_024B:
    ActorCommandExec 255, NimbasaCity17_Movement_CoasterRideIntro_Player_2
    ActorCommandExec 1, NimbasaCity17_Movement_CoasterRideIntro_RichBoy
    ActorCommandWait
    // "Hey there!\nAre you cool riding a roller coaster?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NimbasaCity17_Text_HeyThereCoolRiding, 1, 0, 0
    ActorMessageClose
    VMReturn

L_026D:
    ActorCommandExec 255, NimbasaCity17_Movement_CoasterRideIntro_Player_2
    ActorCommandExec 0, NimbasaCity17_Movement_CoasterRideIntro_RichBoy
    ActorCommandWait
    // "Your roller-coaster ride is finally\nnearing its finale.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NimbasaCity17_Text_RollerCoasterRideFinally, 0, 0, 0
    ActorMessageClose
    VMReturn

NimbasaCity17_Event_CoasterTrainerBattles:
    ActorsPauseAll
    WorkSetConst 0x8026, 0
    WorkSetConst 0x8027, 0
    PlayerGetGPosition 0x8026, 0x8027
    VMStackPush 0x8026
    VMStackPushConst 16
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02C6
    VMCall L_02E2
    RollerCoasterSetCarIntroSeen 1
    VMJump L_02D0

L_02C6:
    VMCall L_0349
    RollerCoasterSetCarIntroSeen 2

L_02D0:
    WorkSetConst 0x8027, 0
    WorkSetConst 0x8026, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_02E2:
    TrainerBGMPlayPush TRAINER_RICH_BOY_ROLAN
    ActorCommandExec 1, NimbasaCity17_Movement_CoasterTrainerBattles_RichBoy_1
    ActorCommandWait
    // "I'm going to overwhelm you with the speed\nI learned riding the roller coaster![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NimbasaCity17_Text_ImGoingOverwhelmSpeed, 1, 0, 0
    ActorMessageClose
    CallTrainerBattle TRAINER_RICH_BOY_ROLAN, 0, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0325
    CallTrainerBattleEnd
    VMJump L_032B

L_0325:
    FlagSet EVENT_FLAG_NIMBASA_CITY_17_HIDE_RICH_BOY
    CallTrainerLose

L_032B:
    // "Your way of battling...\nIt's elegant! You've got style![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NimbasaCity17_Text_WayBattlingItsElegant, 1, 0, 0
    ActorMessageClose
    ActorCommandExec 1, NimbasaCity17_Movement_CoasterTrainerBattles_RichBoy_2
    ActorCommandWait
    FlagSet EVENT_FLAG_NIMBASA_CITY_17_COASTER_TRAINERS_BEATEN_A
    VMReturn

L_0349:
    TrainerBGMPlayPush TRAINER_LADY_COLETTE
    ActorCommandExec 0, NimbasaCity17_Movement_CoasterTrainerBattles_RichBoy_1
    ActorCommandWait
    // "I'm also a Pokémon Trainer who was\ntoughened up by Ms. Elesa.[f000]븀\u0000\nI won't give up easily![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NimbasaCity17_Text_ImAlsoPokemonTrainer, 0, 0, 0
    ActorMessageClose
    CallTrainerBattle TRAINER_LADY_COLETTE, 0, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_038C
    CallTrainerBattleEnd
    VMJump L_0392

L_038C:
    FlagSet EVENT_FLAG_NIMBASA_CITY_17_HIDE_LADY
    CallTrainerLose

L_0392:
    // "It pleases me to be the opponent of a\nstrong and honorable Trainer like you![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NimbasaCity17_Text_PleasesOpponentStrongHonorable, 0, 0, 0
    ActorMessageClose
    ActorCommandExec 0, NimbasaCity17_Movement_CoasterTrainerBattles_RichBoy_2
    ActorCommandWait
    FlagSet EVENT_FLAG_NIMBASA_CITY_17_COASTER_TRAINERS_BEATEN_B
    VMReturn

NimbasaCity17_Movement_CoasterRideIntro_Player_1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

NimbasaCity17_Movement_CoasterRideIntro_RichBoy:
    Move MOVEMENT_JUMP_RIGHT_2_G16F, 1
    MoveEnd

NimbasaCity17_Movement_CoasterRideIntro_Player_2:
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_DOWN_4F, 2
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd

NimbasaCity17_Movement_CoasterTrainerBattles_RichBoy_1:
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

NimbasaCity17_Movement_CoasterTrainerBattles_RichBoy_2:
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd

NimbasaCity17_Npc_RichBoy:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "If you press the switches, the\nroller coaster's path will change."
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity17_Text_IfPressSwitchesRoller, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity17_Npc_Lady:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "In other places, roller coasters\nare called jet coasters."
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity17_Text_OtherPlacesRollerCoasters, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity17_Npc_GymLeaderFan:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_NIMBASA_CITY_17_TALKED_TO_GYM_LEADER_FAN
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0453
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "So, I hear the Gym Leader\nlikes the thrill of this roller coaster."
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity17_Text_HearGymLeaderLikes, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_049B

L_0453:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Oh my! Did you come here\nlooking for the Gym Leader?[f000]븁\u0000\nI'm sorry, you just missed her.\nShe just left for the Gym.[f000]븁\u0000\nTake this for making it\nall the way here![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity17_Text_OhDidComeHere, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 22
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    // "So, I hear the Gym Leader\nlikes the thrill of this roller coaster."
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity17_Text_HearGymLeaderLikes, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_NIMBASA_CITY_17_TALKED_TO_GYM_LEADER_FAN
    FlagSet EVENT_FLAG_NIMBASA_CITY_2_HIDE_CHALLENGER

L_049B:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity17_Npc_Woman:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "To ride this roller coaster,\nthe first step is to get in the car.[f000]븁\u0000\nNext comes the platform!\nThere, you can change[f000]븀\u0000\nwhere the coaster is going![f000]븁\u0000\nSometimes you continue by riding\nthe cars of opponents you defeat.[f000]븀\u0000\nThat's how you aim for the back!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity17_Text_RideRollerCoasterFirst, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity17_Npc_Youngster:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Elesa's really amazing![f000]븁\u0000\nUsually, you just remodel the Gym,\nbut she built a completely new one![f000]븁\u0000\nElesa's really amazing!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity17_Text_ElesasReallyAmazingUsually, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity17_Npc_Man:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Faster! Faster!\nA speed boost makes you feel great!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity17_Text_FasterFasterSpeedBoost, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
