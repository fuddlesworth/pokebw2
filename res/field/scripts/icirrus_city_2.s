#include "asm/field_script.inc"
#include "text/script/icirrus_city_2.h"

    ScriptEntry IcirrusCity2_Npc_Scientist
    ScriptEntry IcirrusCity2_Npc_GymGuide
    ScriptEntry IcirrusCity2_Event_GymSign
    ScriptEntry IcirrusCity2_Trigger_Switch1
    ScriptEntry IcirrusCity2_Trigger_Switch2
    ScriptEntry IcirrusCity2_Trigger_Switch3
    ScriptEntry IcirrusCity2_Trigger_Ice1
    ScriptEntry IcirrusCity2_Trigger_Ice2
    ScriptEntry IcirrusCity2_Trigger_Ice3
    ScriptEntry IcirrusCity2_Trigger_Ice4
    ScriptEntry IcirrusCity2_Trigger_Ice5
    ScriptEntry IcirrusCity2_Trigger_Ice6
    ScriptEntry IcirrusCity2_Trigger_Ice7
    ScriptEntry IcirrusCity2_Trigger_Ice8
    ScriptEntry IcirrusCity2_Init_Flags
    ScriptEntry IcirrusCity2_Event_BrycenThanks
    ScriptEntry IcirrusCity2_Init_Actors
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0

IcirrusCity2_Init_Actors:
    VMCall L_00D4
    VMHalt

IcirrusCity2_Init_Flags:
    MemoryLinkCheckFlag 0, EVENT_WORK_LOCAL_0C
    VMStackPush EVENT_WORK_LOCAL_0C
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_ICIRRUS_CITY_SCIENTIST_TALK
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_008D
    FlagReset EVENT_FLAG_ICIRRUS_CITY_2_HIDE_SCIENTIST

L_008D:
    VMCall L_0095
    VMHalt

L_0095:
    MemoryLinkCheckFlag 0, EVENT_WORK_LOCAL_0C
    VMStackPushFlag EVENT_FLAG_ICIRRUS_CITY_2_BRYCEN_THANKED_PLAYER
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_LOCAL_0C
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_ICIRRUS_CITY_SCIENTIST_TALK
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_00D2
    FlagSet EVENT_FLAG_ICIRRUS_CITY_2_HIDE_SCIENTIST

L_00D2:
    VMReturn

L_00D4:
    MemoryLinkCheckFlag 0, EVENT_WORK_LOCAL_0C
    VMStackPushFlag EVENT_FLAG_ICIRRUS_CITY_2_BRYCEN_THANKED_PLAYER
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_LOCAL_0C
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_ICIRRUS_CITY_SCIENTIST_TALK
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0128
    VMStackPushFlag EVENT_FLAG_ICIRRUS_CITY_2_HIDE_SCIENTIST
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0124
    ActorDelete 10

L_0124:
    FlagSet EVENT_FLAG_ICIRRUS_CITY_2_HIDE_SCIENTIST

L_0128:
    VMReturn

IcirrusCity2_Npc_Scientist:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    MemoryLinkCheckFlag 0, EVENT_WORK_LOCAL_0F
    VMStackPush EVENT_WORK_LOCAL_0F
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_ICIRRUS_CITY_SCIENTIST_TALK
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0167
    VMCall L_01B5
    VMJump L_01AF

L_0167:
    VMStackPushFlag EVENT_FLAG_ICIRRUS_CITY_2_BRYCEN_THANKED_PLAYER
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0186
    VMCall L_0218
    VMJump L_01AF

L_0186:
    VMStackPushFlag EVENT_FLAG_ICIRRUS_CITY_2_BRYCEN_THANKED_PLAYER
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_LOCAL_0F
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_01AF
    VMCall L_0218

L_01AF:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_01B5:
    // "Well, since you came all the way here...[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, IcirrusCity2_Text_WellSinceCameAll, 0, 0
    MessageWindowCloseAll
    FadeOutBlack
    RTReserveScript SCRIPT_ID(FloccesyTown5_Event_SageMeeting)
    FadeWait
    MapChangeCore ZONE_FLOCCESY_TOWN_5, 6, 0, 3, 1
    WorkSetConst EVENT_WORK_ICIRRUS_CITY_SCIENTIST_TALK, 1
    VMReturn

IcirrusCity2_Event_BrycenThanks:
    ActorsPauseAll
    FadeInBlackQ
    FadeWait
    // "I'm grateful for everyone's support..."
    ActorMessage MSGFILE_SCRIPT, IcirrusCity2_Text_ImGratefulEveryonesSupport, 10, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    VMStackPushFlag EVENT_FLAG_ICIRRUS_CITY_2_BRYCEN_THANKED_PLAYER
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_020C
    VMCall L_0218

L_020C:
    VMCall L_0375
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_0218:
    // "Brycen: In the past, when I was hurt and\ndepressed, Alder shared this with me...[f000]븁\u0000\nThere is strength in being with other\npeople and Pokémon.[f000]븁\u0000\nReceiving their support makes\nyou stronger.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity2_Text_BrycenPastWhenHurt, 10, 0, 0
    MessageWindowCloseAll
    PlayerGetDirection 0x8020
    WorkCmpConst 0x8020, 0
    VMJumpIf CMP_EQ, L_023D
    VMJump L_024B

L_023D:
    ActorCommandExec 10, IcirrusCity2_Movement_BrycenThanks_Npc10_1
    VMJump L_02AE

L_024B:
    WorkCmpConst 0x8020, 3
    VMJumpIf CMP_EQ, L_025E
    VMJump L_026C

L_025E:
    ActorCommandExec 10, IcirrusCity2_Movement_BrycenThanks_Npc10_2
    VMJump L_02AE

L_026C:
    WorkCmpConst 0x8020, 1
    VMJumpIf CMP_EQ, L_027F
    VMJump L_028D

L_027F:
    ActorCommandExec 10, IcirrusCity2_Movement_BrycenThanks_Npc10_3
    VMJump L_02AE

L_028D:
    WorkCmpConst 0x8020, 2
    VMJumpIf CMP_EQ, L_02A0
    VMJump L_02AE

L_02A0:
    ActorCommandExec 10, IcirrusCity2_Movement_BrycenThanks_Npc10_4
    VMJump L_02AE

L_02AE:
    ActorCommandWait
    // "I worked as a Gym Leader,\nand I came to understand[f000]븀\u0000\nwhat he meant by that.[f000]븁\u0000\nMy desire became to strengthen\nthis relationship that makes everyone[f000]븀\u0000\nstronger--the relationship between[f000]븀\u0000\npeople and Pokémon.[f000]븁\u0000\nBy focusing on the path of an actor,\nI want to make everyone think[f000]븀\u0000\nthat living together with Pokémon[f000]븀\u0000\nis exciting and wonderful.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity2_Text_WorkedGymLeaderCame, 10, 0, 0
    MessageWindowCloseAll
    PlayerGetDirection 0x8020
    WorkCmpConst 0x8020, 0
    VMJumpIf CMP_EQ, L_02D5
    VMJump L_02E3

L_02D5:
    ActorCommandExec 10, IcirrusCity2_Movement_BrycenThanks_Npc10_4
    VMJump L_0346

L_02E3:
    WorkCmpConst 0x8020, 3
    VMJumpIf CMP_EQ, L_02F6
    VMJump L_0304

L_02F6:
    ActorCommandExec 10, IcirrusCity2_Movement_BrycenThanks_Npc10_1
    VMJump L_0346

L_0304:
    WorkCmpConst 0x8020, 1
    VMJumpIf CMP_EQ, L_0317
    VMJump L_0325

L_0317:
    ActorCommandExec 10, IcirrusCity2_Movement_BrycenThanks_Npc10_2
    VMJump L_0346

L_0325:
    WorkCmpConst 0x8020, 2
    VMJumpIf CMP_EQ, L_0338
    VMJump L_0346

L_0338:
    ActorCommandExec 10, IcirrusCity2_Movement_BrycenThanks_Npc10_3
    VMJump L_0346

L_0346:
    ActorCommandWait
    // "Teaching is being taught...\nExcuse me, it's time for training.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity2_Text_TeachingBeingTaughtExcuse, 10, 0, 0
    MessageWindowCloseAll
    VMStackPush EVENT_WORK_ICIRRUS_CITY_SCIENTIST_TALK
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_036F
    VMCall L_0375

L_036F:
    FlagSet EVENT_FLAG_ICIRRUS_CITY_2_BRYCEN_THANKED_PLAYER
    VMReturn

L_0375:
    PlayerGetGPosition 0x8021, 0x8022
    VMStackPush 0x8021
    VMStackPushConst 17
    VMStackCmp CMP_EQ
    VMStackPush 0x8022
    VMStackPushConst 15
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_03BE
    ActorWalkRoute 10, 16, 23, 1, 8, 0
    VMSleep 16
    ActorCommandExec 255, IcirrusCity2_Movement_BrycenThanks_Npc10_4
    VMJump L_03D8

L_03BE:
    ActorWalkRoute 10, 17, 23, 1, 8, 1
    VMSleep 8
    ActorCommandExec 255, IcirrusCity2_Movement_BrycenThanks_Npc10_4

L_03D8:
    ActorCommandWait
    ActorDelete 10
    FlagSet EVENT_FLAG_ICIRRUS_CITY_2_HIDE_SCIENTIST
    VMReturn

IcirrusCity2_Npc_GymGuide:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_ICIRRUS_CITY_2_HIDE_SCIENTIST
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0413
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "So cool, isn't it?[f000]븁\u0000\nThat strong figure standing\nthere in the background!"
    ParentActorMessage MSGFILE_SCRIPT, IcirrusCity2_Text_CoolIsntStrongFigure, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0427

L_0413:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Oh, I'm so sorry.[f000]븁\u0000\nBrycen decided to try to\nreturn to his acting roots.[f000]븁\u0000\nCurrently, he's working hard at\nPokéstar Studios!"
    ParentActorMessage MSGFILE_SCRIPT, IcirrusCity2_Text_OhImSorryBrycen, 0, 0
    LastKeyWait
    ActorMessageClose

L_0427:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

IcirrusCity2_Event_GymSign:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Former Icirrus City\nPokémon Gym"
    InfoMessage IcirrusCity2_Text_FormerIcirrusCityPokemon, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

IcirrusCity2_Trigger_Switch1:
    ActorsPauseAll
    SEPlay SEQ_SE_FLD_64
    IcirrusGymCallSwitchAnim 0
    IcirrusGymCallFlipSwitch 0
    VMStackPush EVENT_WORK_LOCAL_01
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0487
    ActorSetGPosition 2, 19, 0, 54, 1
    ActorSetGPosition 3, 18, 0, 53, 1
    WorkSetConst EVENT_WORK_LOCAL_01, 1
    VMJump L_04A5

L_0487:
    ActorSetGPosition 2, 18, 0, 55, 1
    ActorSetGPosition 3, 17, 0, 54, 1
    WorkSetConst EVENT_WORK_LOCAL_01, 0

L_04A5:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

IcirrusCity2_Trigger_Switch2:
    ActorsPauseAll
    SEPlay SEQ_SE_FLD_64
    IcirrusGymCallSwitchAnim 1
    IcirrusGymCallFlipSwitch 1
    VMStackPush EVENT_WORK_LOCAL_02
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_04F0
    ActorSetGPosition 5, 55, 3, 42, 1
    ActorSetGPosition 6, 54, 3, 43, 1
    WorkSetConst EVENT_WORK_LOCAL_02, 1
    VMJump L_050E

L_04F0:
    ActorSetGPosition 5, 55, 3, 44, 1
    ActorSetGPosition 6, 56, 3, 43, 1
    WorkSetConst EVENT_WORK_LOCAL_02, 0

L_050E:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

IcirrusCity2_Trigger_Switch3:
    ActorsPauseAll
    SEPlay SEQ_SE_FLD_64
    IcirrusGymCallSwitchAnim 2
    IcirrusGymCallFlipSwitch 2
    VMStackPush EVENT_WORK_LOCAL_03
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0559
    ActorSetGPosition 8, 17, 6, 32, 1
    ActorSetGPosition 9, 18, 6, 33, 1
    WorkSetConst EVENT_WORK_LOCAL_03, 1
    VMJump L_0577

L_0559:
    ActorSetGPosition 8, 16, 6, 33, 1
    ActorSetGPosition 9, 17, 6, 34, 1
    WorkSetConst EVENT_WORK_LOCAL_03, 0

L_0577:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

IcirrusCity2_Trigger_Ice1:
    ActorsPauseAll
    PlayerTurnByTrigger
    IcirrusGymToggleMovementAtPlace 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

IcirrusCity2_Trigger_Ice2:
    ActorsPauseAll
    PlayerTurnByTrigger
    IcirrusGymToggleMovementAtPlace 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

IcirrusCity2_Trigger_Ice3:
    ActorsPauseAll
    PlayerTurnByTrigger
    IcirrusGymToggleMovementAtPlace 2
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

IcirrusCity2_Trigger_Ice4:
    ActorsPauseAll
    PlayerTurnByTrigger
    IcirrusGymToggleMovementAtPlace 3
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

IcirrusCity2_Trigger_Ice5:
    ActorsPauseAll
    PlayerTurnByTrigger
    IcirrusGymToggleMovementAtPlace 5
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

IcirrusCity2_Trigger_Ice6:
    ActorsPauseAll
    PlayerTurnByTrigger
    IcirrusGymToggleMovementAtPlace 4
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

IcirrusCity2_Trigger_Ice7:
    ActorsPauseAll
    PlayerTurnByTrigger
    IcirrusGymToggleMovementAtPlace 7
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

IcirrusCity2_Trigger_Ice8:
    ActorsPauseAll
    PlayerTurnByTrigger
    IcirrusGymToggleMovementAtPlace 6
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

IcirrusCity2_Movement_BrycenThanks_Npc10_3:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

IcirrusCity2_Movement_BrycenThanks_Npc10_1:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

IcirrusCity2_Movement_BrycenThanks_Npc10_2:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

IcirrusCity2_Movement_BrycenThanks_Npc10_4:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
