#include "asm/field_script.inc"
#include "text/script/virbank_city_5.h"

    ScriptEntry VirbankCity5_Npc_Man
    ScriptEntry VirbankCity5_Npc_Veteran
    ScriptEntry VirbankCity5_Npc_FerryAttendant
    ScriptEntry VirbankCity5_Npc_RivalFerry
    ScriptEntry VirbankCity5_Event_FadeIn
    ScriptEntriesEnd

VirbankCity5_Event_FadeIn:
    ActorsPauseAll
    FadeInBlackQ
    FadeWait
    CallPlaceNameDisplay
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VirbankCity5_Npc_Man:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The ship to Castelia City\nleaves from here![f000]븁\u0000\nIt can even cross seas that are too\nrough for Pokémon to get through!"
    ParentActorMessage MSGFILE_SCRIPT, VirbankCity5_Text_ShipCasteliaCityLeaves, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VirbankCity5_Npc_Veteran:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPushFlag EVENT_FLAG_VIRBANK_CITY_5_HIDE_FERRY_ATTENDANT
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_006B
    // "If you want the captain,\nhe's in Pokéstar Studios![f000]븁\u0000\nHis daughter, Roxie, is both a\nGym Leader and a band leader, you know.[f000]븁\u0000\nNot wanting to be outdone, he said he\nneeds to be a captain and an actor!"
    ParentActorMessage MSGFILE_SCRIPT, VirbankCity5_Text_IfWantCaptainHes, 0, 0
    VMJump L_0075

L_006B:
    // "Your life is your own.[f000]븁\u0000\nYou're free to work hard at one thing\nor try many different things!"
    ParentActorMessage MSGFILE_SCRIPT, VirbankCity5_Text_LifeOwnYoureFree, 0, 0

L_0075:
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VirbankCity5_Npc_FerryAttendant:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "What can I do for you?\nShall we set sail for Castelia City?"
    ActorMessage MSGFILE_SCRIPT, VirbankCity5_Text_WhatCanShallWe, 2, 2, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00E0
    // "Of course!\nPlease, step this way![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, VirbankCity5_Text_CoursePleaseStepWay, 2, 2, 0
    MessageWindowCloseAll
    FadeOutBlackQ
    BGMFadeOut 30
    FadeWait
    FieldClose
    Call3DDemo 26, 0
    FieldOpen
    RTReserveScript SCRIPT_ID(CasteliaCity10_Event_ShowPlaceName)
    MapChangeCore ZONE_CASTELIA_CITY_10, 12, 0, 10, 2
    VMJump L_00F0

L_00E0:
    // "OK then! Please come talk to me\nwhenever you'd like to board!"
    ActorMessage MSGFILE_SCRIPT, VirbankCity5_Text_OkThenPleaseCome, 2, 2, 0
    LastKeyWait
    MessageWindowCloseAll

L_00F0:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VirbankCity5_Npc_RivalFerry:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    WordSetLoadRivalName 1
    // "[f000]Ā\u0001\u0001: You're going\nto Castelia City, right?"
    ActorMessage MSGFILE_SCRIPT, VirbankCity5_Text_YoureGoingCasteliaCity, 3, 2, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01C6
    // "I'm going to look for Team Plasma!\nI can't forgive those guys![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, VirbankCity5_Text_ImGoingLookTeam, 3, 2, 0
    MessageWindowCloseAll
    ActorCommandExec 3, VirbankCity5_Movement_RivalFerry_Npc3
    ActorCommandWait
    // "Hey, captain!\nShow us that ship you're so proud of![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, VirbankCity5_Text_HeyCaptainShowUs, 3, 2, 0
    MessageWindowCloseAll
    PlayerGetDirection 0x8010
    WorkCmpConst 0x8010, 2
    VMJumpIf CMP_EQ, L_016E
    WorkCmpConst 0x8010, 3
    VMJumpIf CMP_EQ, L_016E
    VMJump L_017E

L_016E:
    ActorCommandExec 255, VirbankCity5_Movement_RivalFerry_Npc3
    ActorCommandWait
    VMJump L_017E

L_017E:
    // "Of course!\nPlease, step this way![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, VirbankCity5_Text_CoursePleaseStepWay, 2, 2, 0
    MessageWindowCloseAll
    FadeOutBlackQ
    BGMFadeOut 30
    FadeWait
    FieldClose
    Call3DDemo 23, 0
    FieldOpen
    ActorDelete 3
    MapReplaceSetEvent 3, 1, 1
    MapChangeCore ZONE_CASTELIA_CITY_10, 12, 0, 10, 2
    FlagSet EVENT_FLAG_VIRBANK_CITY_5_HIDE_RIVAL_FERRY
    WorkSetConst EVENT_WORK_CASTELIA_CITY_10_ARRIVE_BY_SHIP_STATE, 1
    VMJump L_01D6

L_01C6:
    // "Really?[f000]븁\u0000\nSomething you still need to take care of?\nGo deal with it, then.[f000]븁\u0000\nYou know that even after we go to\nCastelia City, you can come[f000]븀\u0000\nback to Virbank anytime, right?"
    ActorMessage MSGFILE_SCRIPT, VirbankCity5_Text_ReallySomethingStillNeed, 3, 2, 0
    LastKeyWait
    MessageWindowCloseAll

L_01D6:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    Move MOVEMENT_FACE_UP, 1
    MoveEnd
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd
    VMHalt
    .byte 0x01
    .byte 0x00
    .byte 0xfe
    .balign 4, 0
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd

VirbankCity5_Movement_RivalFerry_Npc3:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
