#include "asm/field_script.inc"
#include "text/script/floccesy_ranch_2.h"

    ScriptEntry FloccesyRanch2_Init_Setup
    ScriptEntry FloccesyRanch2_Init_SetPosition
    ScriptEntry FloccesyRanch2_Trigger_RivalBattle
    ScriptEntry FloccesyRanch2_Trigger_HerdierMissing
    ScriptEntry FloccesyRanch2_Trigger_RivalPotion
    ScriptEntry FloccesyRanch2_Trigger_HerdierCry
    ScriptEntry FloccesyRanch2_Trigger_HerdierRescue
    ScriptEntry FloccesyRanch2_Npc_Rival
    ScriptEntry FloccesyRanch2_Npc_BreederOwner
    ScriptEntry FloccesyRanch2_Npc_BreederWife
    ScriptEntry FloccesyRanch2_Npc_HerdierA
    ScriptEntry FloccesyRanch2_Npc_HerdierB
    ScriptEntry FloccesyRanch2_Npc_SheepA
    ScriptEntry FloccesyRanch2_Npc_SheepB
    ScriptEntry FloccesyRanch2_Npc_SheepC
    ScriptEntry FloccesyRanch2_Npc_SheepD
    ScriptEntry FloccesyRanch2_Npc_SheepE
    ScriptEntry FloccesyRanch2_Event_Sheep
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0

FloccesyRanch2_Init_Setup:
    VMHalt

FloccesyRanch2_Init_SetPosition:
    VMStackPush EVENT_WORK_FLOCCESY_RANCH_2_RIVAL_HERDIER_STATE
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0083
    ActorSetGPosition 0, 22, 2, 32, 1
    VMJump L_00CD

L_0083:
    VMStackPush EVENT_WORK_FLOCCESY_RANCH_2_RIVAL_HERDIER_STATE
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00A8
    ActorSetGPosition 0, 22, 3, 13, 1
    VMJump L_00CD

L_00A8:
    VMStackPush EVENT_WORK_FLOCCESY_RANCH_2_RIVAL_HERDIER_STATE
    VMStackPushConst 4
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00CD
    ActorSetGPosition 0, 47, 2, 13, 1
    VMJump L_00CD

L_00CD:
    VMStackPush EVENT_WORK_FLOCCESY_RANCH_2_RIVAL_HERDIER_STATE
    VMStackPushConst 5
    VMStackCmp CMP_LT
    VMStackPush EVENT_WORK_FLOCCESY_RANCH_2_RIVAL_HERDIER_STATE
    VMStackPushConst 0
    VMStackCmp CMP_NE
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_011A
    ActorSetGPosition 1, 43, 2, 46, 2
    ActorSetGPosition 2, 43, 2, 45, 2
    ActorSetGPosition 10, 44, 2, 46, 2
    VMJump L_015D

L_011A:
    VMStackPush EVENT_WORK_FLOCCESY_RANCH_2_RIVAL_HERDIER_STATE
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_015D
    ActorSetGPosition 1, 46, 2, 42, 1
    ActorSetGPosition 2, 47, 2, 42, 1
    ActorSetGPosition 10, 45, 2, 40, 3
    ActorSetGPosition 3, 47, 2, 40, 2

L_015D:
    VMHalt

FloccesyRanch2_Trigger_RivalBattle:
    ActorsPauseAll
    PlayerGetGPosition 0x8021, 0x8022
    ActorSetGPosition 0, 33, 2, 0x8022, 2
    WorkSub 0x8021, 1
    ActorWalkRoute 0, 0x8021, 0x8022, 1, 8, 0
    BGMPlayPush SEQ_BGM_E_HUE
    ActorCommandWait
    WordSetLoadRivalName 1
    // "[f000]Ā\u0001\u0001: Oh! Nice!\nYou've come here to toughen up![f000]븁\u0000\nAll right! Let's see how much\nstronger you've become! Come at me![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyRanch2_Text_OhNiceYouveCome, 0, 0, 0
    MessageWindowCloseAll
    VMStackPush EVENT_WORK_STARTER
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01BF
    CallTrainerBattle TRAINER_RIVAL_4, 0, 0
    VMJump L_01E8

L_01BF:
    VMStackPush EVENT_WORK_STARTER
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01E0
    CallTrainerBattle TRAINER_RIVAL_5, 0, 0
    VMJump L_01E8

L_01E0:
    CallTrainerBattle TRAINER_RIVAL_6, 0, 0

L_01E8:
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_021F
    ActorSetGPosition 0, 42, 2, 46, 0
    ActorSetGPosition 255, 42, 2, 45, 1
    CallTrainerBattleEnd
    VMJump L_0221

L_021F:
    CallTrainerLose

L_0221:
    WordSetLoadRivalName 1
    // "[f000]Ā\u0001\u0001: Not bad...[f000]븁\u0000\nYou're thinking about how to bring out\nyour Pokémon's strength.[f000]븁\u0000\nI should be able to count\non you for backup![f000]븁\u0000\nWhat are you doing here anyway?[f000]븁\u0000\nHuh?\nA Town Map?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyRanch2_Text_NotBadYoureThinking, 0, 0, 0
    MessageWindowCloseAll
    WordSetPlayerName 0
    SEPlay SEQ_SE_ARDEMO_01
    // "[f000]Ā\u0001\u0000 handed over\nthe Town Map![f000]븁\u0000"
    SystemMessage FloccesyRanch2_Text_HandedOverTownMap, 0
    SystemMessageClose
    SEWait
    // "[f000]Ā\u0001\u0001: Tch...\nShe didn't have to do that...[f000]븁\u0000\nThanks to you, too. We just left,\nand you've already helped me out.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyRanch2_Text_TchSheDidntHave, 0, 0, 0
    MessageWindowCloseAll
    FlagReset EVENT_FLAG_FLOCCESY_RANCH_2_HIDE_BREEDER_FAMILY
    ActorAdd 2
    ActorWalkRoute 2, 44, 45, 1, 8, 1
    VMSleep 4
    ActorAdd 1
    ActorWalkRoute 1, 44, 46, 1, 8, 1
    ActorAdd 10
    ActorWalkRoute 10, 45, 46, 1, 8, 1
    VMSleep 24
    ActorCommandExec 255, FloccesyRanch2_Movement_RivalBattle_Player
    ActorCommandExec 0, FloccesyRanch2_Movement_RivalBattle_Player
    ActorCommandWait
    // "???: I thought it was lively around here!\nYou were having a Pokémon battle, huh?[f000]븀\u0000\nIsn't it nice to be young![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyRanch2_Text_ThoughtLivelyAroundHere, 1, 6, 0
    MessageWindowCloseAll
    WordSetLoadRivalName 1
    // "[f000]Ā\u0001\u0001: Who are you?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyRanch2_Text_Who, 0, 4, 0
    MessageWindowCloseAll
    // "???: Who am I?[f000]븁\u0000\nI'm the owner of this ranch!\nAnd this is my wife![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyRanch2_Text_WhoAmImOwner, 1, 6, 0
    MessageWindowCloseAll
    PlayerGetGPosition 0x8021, 0x8022
    ActorWalkRoute 2, 43, 45, 1, 8, 0
    ActorCommandWait
    // "Wife: After a Pokémon battle, you\nshould heal your Pokémon's HP, right?[f000]븀\u0000\nHere, I'll give you this![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyRanch2_Text_WifeAfterPokemonBattle, 2, 5, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 17
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    ActorWalkRoute 2, 43, 46, 1, 8, 0
    ActorCommandWait
    ActorCommandExec 2, FloccesyRanch2_Movement_RivalBattle_PkmnBreederF
    ActorCommandWait
    // "And one for you![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyRanch2_Text_One, 2, 5, 0
    MessageWindowCloseAll
    VMSleep 12
    ActorWalkRoute 2, 44, 45, 1, 8, 1
    ActorCommandWait
    ActorCommandExec 2, FloccesyRanch2_Movement_RivalBattle_PkmnBreederF
    ActorCommandWait
    // "It's nice to have Potions when\nyou're far away from a Pokémon Center.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyRanch2_Text_ItsNiceHavePotions, 2, 5, 0
    MessageWindowCloseAll
    // "Owner: By the way, you didn't happen\nto see a Herdier around here, did you?[f000]븁\u0000\nI can't figure out where it went.[f000]븁\u0000\nOur two Herdier are always together\nand this is the first time one has[f000]븀\u0000\nwandered off, so I'm a little worried...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyRanch2_Text_OwnerByWayDidnt, 1, 6, 0
    MessageWindowCloseAll
    ActorCommandExec 0, FloccesyRanch2_Movement_RivalBattle_Npc0_1
    ActorCommandWait
    WordSetLoadRivalName 1
    // "[f000]Ā\u0001\u0001: You're a little worried?\nAre you KIDDING me?![f000]븁\u0000\nYour Pokémon might be lost forever![f000]븁\u0000\nWhatever! I'll look!\n[f000]Ā\u0001\u0000! Help out![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyRanch2_Text_YoureLittleWorriedKidding, 0, 4, 0
    MessageWindowCloseAll
    ActorCommandExec 255, FloccesyRanch2_Movement_RivalBattle_PkmnBreederF
    ActorCommandExec 0, FloccesyRanch2_Movement_RivalBattle_Npc0_2
    ActorCommandWait
    ActorCommandExec 1, FloccesyRanch2_Movement_RivalBattle_PkmnBreederM
    ActorCommandExec 255, FloccesyRanch2_Movement_RivalBattle_Player
    ActorCommandWait
    // "Owner: Why did he get so mad?[f000]븁\u0000\nI think it's probably just\nplaying somewhere in the ranch.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyRanch2_Text_OwnerWhyDidHe, 1, 6, 0
    MessageWindowCloseAll
    // "Wife: I wonder...[f000]븁\u0000\nBy the way, dear, if your Pokémon\nget hurt, let me know.[f000]븀\u0000\nI'll make them feel better for you!"
    ActorMessage MSGFILE_SCRIPT, FloccesyRanch2_Text_WifeWonderByWay, 2, 5, 0
    LastKeyWait
    MessageWindowCloseAll
    ActorSetGPosition 0, 25, 2, 44, 0
    WorkSetConst EVENT_WORK_FLOCCESY_RANCH_2_RIVAL_HERDIER_STATE, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .byte 0x00
    VMNop
    VMStackSub
    VMNop2
    VMStackDiv
    DebugPrint 254
    VMNop
    VMStackMul
    VMHalt
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

FloccesyRanch2_Movement_RivalBattle_Npc0_2:
    Move MOVEMENT_WALK_LEFT_4F, 11
    MoveEnd

FloccesyRanch2_Trigger_HerdierMissing:
    ActorsPauseAll
    PlayerGetGPosition 0x8021, 0x8022
    WorkAdd 0x8022, 2
    ActorSetGPosition 0, 21, 2, 42, 0
    ActorWalkRoute 0, 0x8021, 0x8022, 1, 8, 0
    VMSleep 24
    ActorCommandExec 255, FloccesyRanch2_Movement_HerdierMissing_Player_1
    ActorCommandWait
    WordSetLoadRivalName 1
    // "[f000]Ā\u0001\u0001: Did Herdier...\nwander somewhere back here?[f000]븁\u0000\nLet's have a look![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyRanch2_Text_DidHerdierWanderSomewhere, 0, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8021
    VMStackPushConst 21
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_047C
    ActorCommandExec 0, FloccesyRanch2_Movement_HerdierMissing_Npc0_1
    VMJump L_0484

L_047C:
    ActorCommandExec 0, FloccesyRanch2_Movement_HerdierMissing_Npc0_2

L_0484:
    VMSleep 8
    ActorCommandExec 255, FloccesyRanch2_Movement_HerdierMissing_Player_2
    ActorCommandWait
    ActorSetGPosition 0, 22, 3, 22, 0
    WorkSetConst EVENT_WORK_FLOCCESY_RANCH_2_RIVAL_HERDIER_STATE, 2
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

FloccesyRanch2_Movement_HerdierMissing_Npc0_1:
    Move MOVEMENT_WALK_RIGHT_4F, 1
    Move MOVEMENT_WALK_UP_4F, 12
    MoveEnd

FloccesyRanch2_Movement_HerdierMissing_Npc0_2:
    Move MOVEMENT_WALK_LEFT_4F, 1
    Move MOVEMENT_WALK_UP_4F, 12
    MoveEnd

FloccesyRanch2_Trigger_RivalPotion:
    ActorsPauseAll
    ActorSetGPosition 0, 22, 3, 19, 0
    PlayerGetGPosition 0x8021, 0x8022
    VMStackPush 0x8022
    VMStackPushConst 11
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_04FD
    ActorCommandExec 0, FloccesyRanch2_Movement_RivalPotion_Npc0_1
    VMSleep 40
    VMJump L_0541

L_04FD:
    VMStackPush 0x8022
    VMStackPushConst 12
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0522
    ActorCommandExec 0, FloccesyRanch2_Movement_RivalPotion_Npc0_2
    VMSleep 32
    VMJump L_0541

L_0522:
    VMStackPush 0x8022
    VMStackPushConst 13
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0541
    ActorCommandExec 0, FloccesyRanch2_Movement_RivalPotion_Npc0_3
    VMSleep 24

L_0541:
    ActorCommandExec 255, FloccesyRanch2_Movement_RivalBattle_PkmnBreederF
    ActorCommandWait
    // "Oh! Here! I'll share something\ngood with you![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyRanch2_Text_OhHereIllShare, 0, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 22
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    WordSetLoadRivalName 1
    // "If your Pokémon is paralyzed,\nuse one of these on it![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyRanch2_Text_IfPokemonParalyzedUse, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, FloccesyRanch2_Movement_RivalPotion_Npc0_4
    ActorCommandWait
    ActorCommandExec 0, FloccesyRanch2_Movement_RivalBattle_Player
    ActorCommandWait
    // "Still, Pokémon don't just wander\noff on their own.[f000]븁\u0000\nIn a worst-case scenario,\nit might be involved in some trouble!"
    ActorMessage MSGFILE_SCRIPT, FloccesyRanch2_Text_StillPokemonDontJust, 0, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_FLOCCESY_RANCH_2_RIVAL_HERDIER_STATE, 3
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

FloccesyRanch2_Movement_RivalPotion_Npc0_1:
    Move MOVEMENT_WALK_UP_4F, 8
    Move MOVEMENT_STAY_WALK_RIGHT_4F, 1
    MoveEnd

FloccesyRanch2_Movement_RivalPotion_Npc0_2:
    Move MOVEMENT_WALK_UP_4F, 7
    Move MOVEMENT_STAY_WALK_RIGHT_4F, 1
    MoveEnd

FloccesyRanch2_Movement_RivalPotion_Npc0_3:
    Move MOVEMENT_WALK_UP_4F, 6
    Move MOVEMENT_STAY_WALK_RIGHT_4F, 1
    MoveEnd

FloccesyRanch2_Movement_RivalPotion_Npc0_4:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    Move MOVEMENT_DASH_UP_6F, 1
    MoveEnd

FloccesyRanch2_Trigger_HerdierCry:
    ActorsPauseAll
    PVPlay 507, 0
    // "Yawrp!"
    InfoMessage FloccesyRanch2_Text_Yawrp, 2
    PVWait
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorSetGPosition 0, 35, 2, 11, 3
    ActorCommandExec 0, FloccesyRanch2_Movement_HerdierCry_Npc0_1
    VMSleep 48
    PlayerGetDirection 0x8020
    WorkCmpConst 0x8020, 3
    VMJumpIf CMP_EQ, L_062E
    VMJump L_063C

L_062E:
    ActorCommandExec 255, FloccesyRanch2_Movement_RivalBattle_PkmnBreederF
    VMJump L_0665

L_063C:
    WorkCmpConst 0x8020, 1
    VMJumpIf CMP_EQ, L_064F
    VMJump L_065D

L_064F:
    ActorCommandExec 255, FloccesyRanch2_Movement_HerdierMissing_Player_2
    VMJump L_0665

L_065D:
    ActorCommandExec 255, FloccesyRanch2_Movement_HerdierMissing_Player_2

L_0665:
    ActorCommandWait
    WordSetLoadRivalName 1
    // "Did you hear that just now?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyRanch2_Text_DidHearJustNow, 0, 0, 0
    MessageWindowCloseAll
    PlayerGetGPosition 0x8021, 0x8022
    VMStackPush 0x8022
    VMStackPushConst 12
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_069F
    ActorCommandExec 0, FloccesyRanch2_Movement_HerdierCry_Npc0_2
    VMJump L_06A7

L_069F:
    ActorCommandExec 0, FloccesyRanch2_Movement_HerdierCry_Npc0_3

L_06A7:
    VMSleep 16
    ActorCommandExec 255, FloccesyRanch2_Movement_RivalBattle_Player
    ActorCommandWait
    // "I'll check this area![f000]븁\u0000\nYou go deeper in the grove\nand look![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyRanch2_Text_IllCheckAreaGo, 0, 0, 0
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_FLOCCESY_RANCH_2_RIVAL_HERDIER_STATE, 4
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

FloccesyRanch2_Movement_HerdierCry_Npc0_1:
    Move MOVEMENT_WALK_RIGHT_4F, 6
    Move MOVEMENT_WALK_DOWN_4F, 1
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

FloccesyRanch2_Movement_HerdierCry_Npc0_2:
    Move MOVEMENT_WALK_DOWN_4F, 1
    Move MOVEMENT_WALK_RIGHT_4F, 5
    MoveEnd

FloccesyRanch2_Movement_HerdierCry_Npc0_3:
    Move MOVEMENT_WALK_RIGHT_4F, 5
    MoveEnd

FloccesyRanch2_Trigger_HerdierRescue:
    ActorsPauseAll
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0xed000, 0x338000, 0x2001f, 0x148000, 40
    PlayerGetGPosition 0x8021, 0x8022
    ActorWalkRoute 255, 51, 23, 1, 8, 1
    ActorCommandWait
    ActorCommandExec 255, FloccesyRanch2_Movement_HerdierMissing_Player_2
    ActorCommandExec 3, FloccesyRanch2_Movement_HerdierRescue_Npc3_1
    ActorCommandExec 16, FloccesyRanch2_Movement_HerdierRescue_TeamPlasmaGruntM_1
    ActorCommandWait
    EvCameraWait
    PVPlay 507, 0
    // "Herdier: Yaarrrp..."
    ActorMessage MSGFILE_SCRIPT, FloccesyRanch2_Text_HerdierYaarrrp, 3, 3, 0
    PVWait
    MessageWaitAdvance
    ActorMessageClose
    WordSetLoadRivalName 1
    // "[f000]Ā\u0001\u0001: That cry!\nYou found it![f000]븁\u0000\nWhat a relief![f000]븁\u0000\nOK, I'll go call its Trainer,\nso you stay here with it![f000]븁\u0000"
    InfoMessage FloccesyRanch2_Text_CryFoundWhatRelief, 1
    MessageWindowCloseAll
    ActorCommandExec 16, FloccesyRanch2_Movement_HerdierMissing_Player_1
    ActorWalkRoute 0, 42, 12, 1, 4, 0
    ActorCommandWait
    // "???: Tch...\nYou little pest![f000]븁\u0000\nI'm a member of a group that strikes\nfear into the hearts of those who[f000]븀\u0000\nstand before it: Team Plasma![f000]븁\u0000\nEver heard of it?"
    ActorMessage MSGFILE_SCRIPT, FloccesyRanch2_Text_TchLittlePestIm, 16, 5, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_07B3
    // "That's right! We're the righteous group\nthat tried to conquer Unova two years[f000]븀\u0000\nback in order to liberate Pokémon![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyRanch2_Text_ThatsRightWereRighteous, 16, 5, 0
    VMJump L_07BF

L_07B3:
    // "Really? We're the righteous group\nthat tried to conquer Unova two years[f000]븀\u0000\nback in order to liberate Pokémon![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyRanch2_Text_ReallyWereRighteousGroup, 16, 5, 0

L_07BF:
    // "Whatever...[f000]븁\u0000\nFools will never understand us...[f000]븁\u0000\nStill...[f000]븁\u0000\nFirst I got lost chasing Herdier...\nand now some nosy kid caught me![f000]븁\u0000\nAll of this is your fault!\nTake this![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyRanch2_Text_WhateverFoolsWillNever, 16, 5, 0
    MessageWindowCloseAll
    ActorNew 51, 20, 1, 251, 110, 0
    VMSleep 4
    ActorWalkRoute 251, 51, 23, 1, 4, 1
    VMSleep 16
    SEPlay SEQ_SE_W003_01
    ActorCommandWait
    SEWait
    ActorDelete 251
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 348
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    // "OK! I'll use this opportunity\nto retreat for now![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyRanch2_Text_OkIllUseOpportunity, 16, 5, 0
    MessageWindowCloseAll
    EvCameraMoveToDefault 32
    ActorCommandExec 16, FloccesyRanch2_Movement_HerdierRescue_TeamPlasmaGruntM_2
    VMSleep 20
    ActorCommandExec 255, FloccesyRanch2_Movement_HerdierMissing_Player_1
    ActorCommandWait
    ActorCommandExec 3, FloccesyRanch2_Movement_HerdierRescue_Npc3_2
    ActorCommandExec 255, FloccesyRanch2_Movement_HerdierMissing_Player_2
    ActorCommandWait
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    PVPlay 507, 0
    // "Yap! Bwoof!"
    ActorMessage MSGFILE_SCRIPT, FloccesyRanch2_Text_YapBwoof, 3, 3, 0
    PVWait
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorSetGPosition 0, 46, 2, 14, 1
    ActorSetGPosition 1, 46, 2, 15, 1
    ActorCommandExec 1, FloccesyRanch2_Movement_HerdierRescue_PkmnBreederM_1
    VMSleep 4
    ActorCommandExec 0, FloccesyRanch2_Movement_HerdierRescue_Npc0_1
    VMSleep 80
    ActorCommandExec 255, FloccesyRanch2_Movement_HerdierMissing_Player_1
    ActorCommandWait
    WordSetLoadRivalName 1
    // "Owner: Herdier![f000]븁\u0000\nWhat made you come all\nthe way back here?[f000]븁\u0000\nWell, at any rate, I'm really grateful\nfor your help, you two![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyRanch2_Text_OwnerHerdierWhatMade, 1, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 3, FloccesyRanch2_Movement_HerdierRescue_Npc3_3
    VMSleep 48
    ActorCommandExec 0, FloccesyRanch2_Movement_RivalBattle_Player
    ActorCommandWait
    // "[f000]Ā\u0001\u0001: You're awfully calm\nabout this![f000]븁\u0000\nYour Pokémon might have\nbeen gone for good![f000]븁\u0000\nTake better care of it![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyRanch2_Text_YoureAwfullyCalmAbout, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, FloccesyRanch2_Movement_HerdierRescue_Npc0_2
    VMSleep 8
    ActorCommandExec 1, FloccesyRanch2_Movement_RivalBattle_PkmnBreederF
    ActorCommandExec 255, FloccesyRanch2_Movement_RivalBattle_PkmnBreederF
    ActorCommandWait
    ActorDelete 0
    ActorDelete 16
    ActorCommandExec 255, FloccesyRanch2_Movement_HerdierMissing_Player_1
    ActorCommandExec 1, FloccesyRanch2_Movement_HerdierMissing_Player_2
    ActorCommandWait
    // "Owner: Hmm...\nI wonder if something happened to him...[f000]븁\u0000\nIt's like he's afraid of\nlosing Pokémon...[f000]븁\u0000\nCome on, Herdier!\nEveryone's waiting! Let's go home![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyRanch2_Text_OwnerHmmWonderIf, 1, 4, 0
    MessageWindowCloseAll
    FadeEx 3, 0, 16, 4
    ActorCommandExec 1, FloccesyRanch2_Movement_HerdierRescue_PkmnBreederM_2
    VMSleep 8
    ActorCommandExec 3, FloccesyRanch2_Movement_HerdierRescue_Npc3_4
    ActorCommandWait
    FadeExWait
    ActorSetGPosition 1, 46, 2, 42, 1
    ActorSetGPosition 2, 47, 2, 42, 1
    ActorSetGPosition 10, 45, 2, 40, 3
    ActorSetGPosition 3, 47, 2, 40, 2
    FadeEx 3, 16, 0, 4
    FadeExWait
    WorkSetConst EVENT_WORK_FLOCCESY_RANCH_2_RIVAL_HERDIER_STATE, 5
    WorkSetConst EVENT_WORK_FLOCCESY_TOWN_ALDER_STATE, 3
    FlagSet EVENT_FLAG_FLOCCESY_RANCH_2_HIDE_RIVAL
    FlagSet EVENT_FLAG_FLOCCESY_RANCH_2_HIDE_PLASMA_GRUNT_PASSERBY
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

FloccesyRanch2_Movement_HerdierRescue_Npc3_1:
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_LEFT_16F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd

FloccesyRanch2_Movement_HerdierRescue_TeamPlasmaGruntM_2:
    Move MOVEMENT_WALK_RIGHT_4F, 1
    Move MOVEMENT_WALK_DOWN_4F, 7
    Move MOVEMENT_WALK_LEFT_4F, 6
    Move MOVEMENT_WALK_UP_4F, 7
    Move MOVEMENT_WALK_LEFT_4F, 6
    MoveEnd
    WorkAnd 1, 17
    DebugPrint 18
    VMReturn
    VMStackPushFlag EVENT_FLAG_LOCAL_0E
    PokemonPartyGetSpecies 0, 34
    VMNop
    FlagSet 0
    MessageWindowCloseAll
    VMNop2
    VMStackCmp CMP_EQ
    PokemonPartyGetSpecies 0, 17
    VMStackPop 19
    VMReturn
    Move MOVEMENT_STAY_WALK_UP_8F, 0
    MoveEnd

FloccesyRanch2_Movement_HerdierRescue_Npc0_2:
    Move MOVEMENT_WALK_DOWN_8F, 2
    Move MOVEMENT_WALK_LEFT_8F, 4
    Move MOVEMENT_WALK_UP_8F, 7
    Move MOVEMENT_WALK_LEFT_8F, 5
    MoveEnd
    VMStackSub
    VMHalt
    VMStackDiv
    VMHalt
    VMStackMul
    VMHalt
    Move MOVEMENT_STAY_WALK_DOWN_8F, 0
    MoveEnd

FloccesyRanch2_Movement_HerdierRescue_Npc3_2:
    Move MOVEMENT_WALK_DOWN_8F, 2
    Move MOVEMENT_WALK_RIGHT_8F, 2
    Move MOVEMENT_WALK_LEFT_8F, 2
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 0
    MoveEnd
    VMStackSub
    VMHalt
    VMStackDiv
    VMHalt
    VMStackMul
    VMHalt
    VMStackDiv
    VMHalt
    Move MOVEMENT_STAY_WALK_DOWN_8F, 0
    MoveEnd

FloccesyRanch2_Movement_HerdierRescue_PkmnBreederM_1:
    Move MOVEMENT_WALK_DOWN_8F, 12
    Move MOVEMENT_WALK_RIGHT_8F, 5
    Move MOVEMENT_WALK_UP_8F, 2
    MoveEnd

FloccesyRanch2_Movement_HerdierRescue_Npc0_1:
    Move MOVEMENT_WALK_DOWN_8F, 13
    Move MOVEMENT_WALK_RIGHT_8F, 4
    Move MOVEMENT_WALK_UP_8F, 2
    MoveEnd
    VMStackDiv
    VMHalt
    Move MOVEMENT_WALK_DOWN_8F, 4
    Move MOVEMENT_STAY_WALK_LEFT_8F, 0
    MoveEnd

FloccesyRanch2_Movement_HerdierRescue_Npc3_3:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 3
    Move MOVEMENT_STAY_WALK_LEFT_8F, 0
    Move MOVEMENT_JUMP_UP_1_G8F, 0
    MoveEnd
    VMStackMul
    VMNop2
    VMStackSub
    VMHalt
    VMStackDiv
    VMNop2
    VMStackSub
    VMHalt
    Move MOVEMENT_STAY_WALK_LEFT_8F, 0
    MoveEnd
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 0
    MoveEnd
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 0
    MoveEnd
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 0
    MoveEnd

FloccesyRanch2_Movement_HerdierRescue_Npc3_4:
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 4
    MoveEnd

FloccesyRanch2_Movement_HerdierRescue_PkmnBreederM_2:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 0
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 4
    MoveEnd

FloccesyRanch2_Npc_Rival:
    ActorsPauseAll
    WordSetLoadRivalName 1
    VMStackPush EVENT_WORK_FLOCCESY_RANCH_2_RIVAL_HERDIER_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0B2E
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Herdier, where did you go?"
    ParentActorMessage MSGFILE_SCRIPT, FloccesyRanch2_Text_HerdierWhereDidGo, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0BAF

L_0B2E:
    VMStackPush EVENT_WORK_FLOCCESY_RANCH_2_RIVAL_HERDIER_STATE
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0B5B
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Wow, this ranch is really big!"
    ParentActorMessage MSGFILE_SCRIPT, FloccesyRanch2_Text_WowRanchReallyBig, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0BAF

L_0B5B:
    VMStackPush EVENT_WORK_FLOCCESY_RANCH_2_RIVAL_HERDIER_STATE
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0B88
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Still, Pokémon don't just wander\noff on their own.[f000]븁\u0000\nIn a worst-case scenario,\nit might be involved in some trouble!"
    ParentActorMessage MSGFILE_SCRIPT, FloccesyRanch2_Text_StillPokemonDontJust, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0BAF

L_0B88:
    VMStackPush EVENT_WORK_FLOCCESY_RANCH_2_RIVAL_HERDIER_STATE
    VMStackPushConst 4
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0BAF
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Look deeper in the grove!"
    ParentActorMessage MSGFILE_SCRIPT, FloccesyRanch2_Text_LookDeeperGrove, 0, 0
    LastKeyWait
    ActorMessageClose

L_0BAF:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FloccesyRanch2_Npc_BreederOwner:
    ActorsPauseAll
    VMStackPush EVENT_WORK_FLOCCESY_RANCH_2_RIVAL_HERDIER_STATE
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_FLOCCESY_RANCH_2_TALKED_TO_BREEDER_OWNER
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0BF8
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Owner: Thanks! It's all thanks\nto you and your Pokémon![f000]븁\u0000\nYou're really great! Hey, is that it?\nDid Alder train you?"
    ParentActorMessage MSGFILE_SCRIPT, FloccesyRanch2_Text_OwnerThanksItsAll, 0, 0
    LastKeyWait
    ActorMessageClose
    FlagSet EVENT_FLAG_FLOCCESY_RANCH_2_TALKED_TO_BREEDER_OWNER
    VMJump L_0C49

L_0BF8:
    VMStackPush EVENT_WORK_FLOCCESY_RANCH_2_RIVAL_HERDIER_STATE
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_FLOCCESY_RANCH_2_TALKED_TO_BREEDER_OWNER
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0C35
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "This ranch started when a fence\nwas made to protect Pokémon!"
    ParentActorMessage MSGFILE_SCRIPT, FloccesyRanch2_Text_RanchStartedWhenFence, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0C49

L_0C35:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Owner: It is strange for Herdier\nto wander off on its own.[f000]븁\u0000\nIt always plays with the other\none or works on the ranch..."
    ParentActorMessage MSGFILE_SCRIPT, FloccesyRanch2_Text_OwnerStrangeHerdierWander, 0, 0
    LastKeyWait
    ActorMessageClose

L_0C49:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FloccesyRanch2_Npc_BreederWife:
    ActorsPauseAll
    VMStackPush EVENT_WORK_FLOCCESY_RANCH_2_RIVAL_HERDIER_STATE
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_FLOCCESY_RANCH_2_TALKED_TO_BREEDER_WIFE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0C92
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "You and your Pokémon\nfound Herdier! Great!"
    ParentActorMessage MSGFILE_SCRIPT, FloccesyRanch2_Text_PokemonFoundHerdierGreat, 0, 0
    LastKeyWait
    ActorMessageClose
    FlagSet EVENT_FLAG_FLOCCESY_RANCH_2_TALKED_TO_BREEDER_WIFE
    VMJump L_0D69

L_0C92:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8025, 0
    WorkSetConst 0x8026, 0
    WorkSetConst 0x8027, 0
    PokemonPartyGetCount 0x8023, 0

L_0CBC:
    VMStackPush 0x8023
    VMStackPush 0x8024
    VMStackCmp CMP_GT
    VMJumpIf CMP_STACK, L_0D10
    PokemonPartyIsFullHP 0x8025, 0x8024
    PokemonPartyIsFullPP 0x8026, 0x8024
    VMStackPush 0x8025
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush 0x8026
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_OR
    VMJumpIf CMP_STACK, L_0D04
    WorkAdd 0x8027, 1

L_0D04:
    WorkAdd 0x8024, 1
    VMJump L_0CBC

L_0D10:
    VMStackPush 0x8027
    VMStackPushConst 1
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_0D5B
    // "You and your Pokémon\nlook a little worn out...[f000]븁\u0000\nRest here a minute--you won't\nget anywhere all tired like that![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, FloccesyRanch2_Text_PokemonLookLittleWorn, 0, 0
    MessageWindowCloseAll
    FadeEx 3, 0, 16, 2
    FadeExWait
    PokemonPartyRecoverAll
    MEPlay SEQ_ME_ASA
    MEWait
    FadeEx 3, 16, 0, 2
    FadeExWait
    WorkSetConst EVENT_WORK_LOCAL_01, 1
    VMJump L_0D69

L_0D5B:
    // "Yup! You and your Pokémon\nare full of energy!"
    ParentActorMessage MSGFILE_SCRIPT, FloccesyRanch2_Text_YupPokemonFullEnergy, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_0D69:
    WorkSetConst 0x8027, 0
    WorkSetConst 0x8026, 0
    WorkSetConst 0x8025, 0
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8023, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FloccesyRanch2_Npc_HerdierA:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 507, 0
    // "Ba woof! Bawoof!"
    ParentActorMessage MSGFILE_SCRIPT, FloccesyRanch2_Text_BaWoofBawoof, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FloccesyRanch2_Npc_HerdierB:
    ActorsPauseAll
    VMStackPush EVENT_WORK_FLOCCESY_RANCH_2_RIVAL_HERDIER_STATE
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0DE8
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 507, 0
    // "Bawoof! Ba woof!"
    ParentActorMessage MSGFILE_SCRIPT, FloccesyRanch2_Text_BawoofBaWoof, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    VMJump L_0E04

L_0DE8:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 507, 0
    // "Herdier: Bawoo..."
    ParentActorMessage MSGFILE_SCRIPT, FloccesyRanch2_Text_HerdierBawoo, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose

L_0E04:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FloccesyRanch2_Npc_SheepA:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 179, 0
    // "Baaah!"
    ParentActorMessage MSGFILE_SCRIPT, FloccesyRanch2_Text_Baaah, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FloccesyRanch2_Npc_SheepB:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 179, 0
    // "Baa!"
    ParentActorMessage MSGFILE_SCRIPT, FloccesyRanch2_Text_Baa, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FloccesyRanch2_Npc_SheepC:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 179, 0
    // "Baawn!"
    ParentActorMessage MSGFILE_SCRIPT, FloccesyRanch2_Text_Baawn, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FloccesyRanch2_Npc_SheepD:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 179, 0
    // "Baa baa!"
    ParentActorMessage MSGFILE_SCRIPT, FloccesyRanch2_Text_BaaBaa, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FloccesyRanch2_Npc_SheepE:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 179, 0
    // "Baa haa!"
    ParentActorMessage MSGFILE_SCRIPT, FloccesyRanch2_Text_BaaHaa, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FloccesyRanch2_Event_Sheep:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 179, 0
    // "Ba baaa!"
    ParentActorMessage MSGFILE_SCRIPT, FloccesyRanch2_Text_BaBaaa, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd

FloccesyRanch2_Movement_HerdierRescue_TeamPlasmaGruntM_1:
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd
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

FloccesyRanch2_Movement_HerdierMissing_Player_2:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

FloccesyRanch2_Movement_HerdierMissing_Player_1:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

FloccesyRanch2_Movement_RivalBattle_PkmnBreederF:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

FloccesyRanch2_Movement_RivalBattle_Player:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

FloccesyRanch2_Movement_RivalBattle_Npc0_1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

FloccesyRanch2_Movement_RivalBattle_PkmnBreederM:
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd
