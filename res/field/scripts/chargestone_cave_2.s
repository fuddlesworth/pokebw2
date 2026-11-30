#include "asm/field_script.inc"
#include "text/script/chargestone_cave_2.h"

    ScriptEntry ChargestoneCave2_Init_SetFlag
    ScriptEntry ChargestoneCave2_Init_SetPosition
    ScriptEntry ChargestoneCave2_Trigger_BiancaMeet
    ScriptEntry ChargestoneCave2_Trigger_BiancaLeave
    ScriptEntry ChargestoneCave2_Npc_BiancaBridge
    ScriptEntry ChargestoneCave2_Npc_Worker
    ScriptEntry ChargestoneCave2_Npc_LadyFunfestMission
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0

ChargestoneCave2_Init_SetFlag:
    VMStackPush EVENT_WORK_CHARGESTONE_CAVE_2_BIANCA_MEET_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_CHEREN_DISGUISE_STATE
    VMStackPushConst 4
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0070
    VMStackPushFlag EVENT_FLAG_CHARGESTONE_CAVE_2_HIDE_BIANCA
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_006A
    FlagSet EVENT_FLAG_CHARGESTONE_CAVE_2_HIDE_BIANCA

L_006A:
    VMJump L_0089

L_0070:
    VMStackPush EVENT_WORK_CHARGESTONE_CAVE_2_BIANCA_MEET_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0089
    HollowRivalSetValue 3, 2

L_0089:
    VMHalt

ChargestoneCave2_Init_SetPosition:
    VMStackPush EVENT_WORK_CHARGESTONE_CAVE_2_BIANCA_MEET_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00AA
    ActorSetGPosition 13, 11, 0, 48, 3

L_00AA:
    VMHalt

ChargestoneCave2_Trigger_BiancaMeet:
    ActorsPauseAll
    ActorCommandExec 13, ChargestoneCave2_Movement_BiancaMeet_Npc13_1
    ActorCommandWait
    // "Heeey![f000]븁\u0000"
    // "Hi there![f000]븁\u0000"
    ActorMessageGendered 1024, ChargestoneCave2_Text_Heeey, ChargestoneCave2_Text_HiThere, 13, 0, 0
    MessageWindowCloseAll
    PlayerGetGPosition 0x8021, 0x8022
    VMStackPush 0x8021
    VMStackPushConst 11
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00FD
    WorkSub 0x8022, 1
    ActorWalkRoute 13, 0x8021, 0x8022, 1, 8, 1
    ActorCommandWait
    VMJump L_011D

L_00FD:
    WorkSub 0x8022, 1
    ActorWalkRoute 13, 0x8021, 0x8022, 1, 8, 1
    ActorCommandWait
    ActorCommandExec 13, ChargestoneCave2_Movement_BiancaMeet_Npc13_2
    ActorCommandWait

L_011D:
    WordSetPlayerName 0
    // "Bianca: Did you know this?[f000]븁\u0000\nIf you push the floating stones,\nthey move![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, ChargestoneCave2_Text_BiancaDidKnowIf, 13, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 13, ChargestoneCave2_Movement_BiancaMeet_Npc13_3
    ActorCommandWait
    VMSleep 8
    ActorCommandExec 13, ChargestoneCave2_Movement_BiancaMeet_Npc13_2
    ActorCommandWait
    // "As always, this place is charged with\nlots of electricity that Pokémon like![f000]븁\u0000\nThe electric charges react from one\nstone to another, so that's why[f000]븀\u0000\nthere are floating stones![f000]븁\u0000\nYou can't push all of them, though.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, ChargestoneCave2_Text_AlwaysPlaceChargedLots, 13, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 13, ChargestoneCave2_Movement_BiancaMeet_Npc13_4
    ActorCommandWait
    // "Oh, that's right!\nI came here to research something![f000]븁\u0000\nBe seeing you![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, ChargestoneCave2_Text_OhThatsRightCame, 13, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 13, 14, 45, 1, 8, 1
    ActorCommandWait
    ActorWalkRoute 13, 15, 40, 1, 8, 0
    ActorCommandWait
    WorkSetConst EVENT_WORK_CHARGESTONE_CAVE_2_BIANCA_MEET_STATE, 1
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_CHEREN_DISGUISE_STATE
    VMStackPushConst 4
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01B3
    ActorDelete 13
    FlagSet EVENT_FLAG_CHARGESTONE_CAVE_2_HIDE_BIANCA
    VMJump L_01BF

L_01B3:
    ActorSetGPosition 13, 37, 0, 37, 3

L_01BF:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

ChargestoneCave2_Trigger_BiancaLeave:
    ActorsPauseAll
    // "[f000]븉\u0001\u0001Chargestone Cave--\nI really like it here.[f000]븁\u0000\nFormulas express the\nforces behind electricity,[f000]븀\u0000\nits connection to Pokémon,[f000]븀\u0000\nand humans and Pokémon themselves.[f000]븁\u0000\nThis--this is my ideal place.[f000]븉\u0001\u0000[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, ChargestoneCave2_Text_ChargestoneCaveReallyLike, 11, 0, 0
    // "[f000]븉\u0001\u0001I have to go...[f000]븁\u0000\nI have to go in order to save\nPokémon and protect the very[f000]븀\u0000\nfriend that I have to stop![f000]븉\u0001\u0000[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, ChargestoneCave2_Text_HaveGoHaveGo, 11, 0, 0
    MessageWindowCloseAll
    SEPlay SEQ_SE_KAIDAN
    ActorDelete 11
    SEWait
    FlagSet EVENT_FLAG_CHARGESTONE_CAVE_2_HIDE_PASSERBY
    WorkSetConst EVENT_WORK_CHARGESTONE_CAVE_2_BIANCA_LEAVE_STATE, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

ChargestoneCave2_Npc_BiancaBridge:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Bianca: The bridge fell apart,\nbut it's being fixed right now!"
    ParentActorMessage MSGFILE_SCRIPT, ChargestoneCave2_Text_BiancaBridgeFellApart, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

ChargestoneCave2_Npc_Worker:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "What could have happened?\nMaybe wild Pokémon ran into it.[f000]븁\u0000\nAt any rate, it's going to take some\ntime to fix. Go wait around Driftveil!"
    ParentActorMessage MSGFILE_SCRIPT, ChargestoneCave2_Text_WhatCouldHaveHappened, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

ChargestoneCave2_Movement_BiancaMeet_Npc13_2:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

ChargestoneCave2_Movement_BiancaMeet_Npc13_3:
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    Move MOVEMENT_WAIT_8F, 1
    MoveEnd

ChargestoneCave2_Movement_BiancaMeet_Npc13_4:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

ChargestoneCave2_Movement_BiancaMeet_Npc13_1:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

ChargestoneCave2_Npc_LadyFunfestMission:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_FUNFEST_MISSION_LADY_CHARGESTONE_CAVE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02FC
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "What beautiful stones![f000]븁\u0000\nWouldn't it be lovely if I could\nhave such pretty gems on the[f000]븀\u0000\nwalls of my room?[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, ChargestoneCave2_Text_WhatBeautifulStonesWouldnt, 0, 0
    MessageWindowCloseAll
    SEPlay SEQ_SE_FLD_133
    GameGetVersion 0x8010
    VMStackPush 0x8010
    VMStackPushConst 22
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02D1
    WordSetFunfestMission 0, 18, 0
    // "The Funfest Mission\n“[f000]ŀ\u0001\u0000\"[f000]븀\u0000\nhas been added to the Entralink."
    SystemMessage ChargestoneCave2_Text_FunfestMissionHasBeen_2, 0
    VMJump L_02DE

L_02D1:
    WordSetFunfestMission 0, 17, 0
    // "The Funfest Mission\n“[f000]ŀ\u0001\u0000\"[f000]븀\u0000\nhas been added to the Entralink."
    SystemMessage ChargestoneCave2_Text_FunfestMissionHasBeen, 0

L_02DE:
    SEWait
    MessageWaitAdvance
    MessageWindowCloseAll
    // "I'll live here![f000]븁\u0000\nFrom today on, my home will be here,\namong the beautiful stones!"
    ParentActorMessage MSGFILE_SCRIPT, ChargestoneCave2_Text_IllLiveHereFrom, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_FUNFEST_MISSION_LADY_CHARGESTONE_CAVE
    VMJump L_0310

L_02FC:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I'll live here![f000]븁\u0000\nFrom today on, my home will be here,\namong the beautiful stones!"
    ParentActorMessage MSGFILE_SCRIPT, ChargestoneCave2_Text_IllLiveHereFrom, 0, 0
    LastKeyWait
    ActorMessageClose

L_0310:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
