#include "asm/field_script.inc"
#include "text/script/dragonspiral_tower_2.h"

    ScriptEntry DragonspiralTower2_Npc_CedricJuniper
    ScriptEntry DragonspiralTower2_Trigger_CedricJuniper
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0

DragonspiralTower2_Npc_CedricJuniper:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Cedric Juniper: Two years ago...\nOn the top floor of this tower...[f000]븁\u0000\nOne lone man faced\na legendary Pokémon.[f000]븁\u0000\nHis name was N.[f000]븁\u0000\nHe sought Reshiram in order to\nunderstand the meaning of truth.[f000]븁\u0000\nI wonder if he succeeded\nin finding his own truth."
    // "Cedric Juniper: Two years ago...\nOn the top floor of this tower...[f000]븁\u0000\nOne lone man faced\na legendary Pokémon.[f000]븁\u0000\nHis name was N.[f000]븁\u0000\nHe sought Zekrom in order to\nunderstand his ideals.[f000]븁\u0000\nI wonder if he succeeded in\ndiscovering his ideals."
    ActorMessageVersioned 1024, DragonspiralTower2_Text_CedricJuniperTwoYears_2, DragonspiralTower2_Text_CedricJuniperTwoYears, 1, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DragonspiralTower2_Trigger_CedricJuniper:
    ActorsPauseAll
    // "We still don't know anything about it.[f000]븁\u0000\nCould the Dragonspiral Tower somehow\nsymbolize ideals?[f000]븀\u0000\nCould it somehow represent truth?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DragonspiralTower2_Text_WeStillDontKnow, 1, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 1, DragonspiralTower2_Movement_CedricJuniper_Npc1_1
    ActorCommandWait
    ActorCommandExec 1, DragonspiralTower2_Movement_CedricJuniper_Npc1_2
    ActorCommandWait
    PlayerGetGPosition 0x8020, 0x8021
    WorkSub 0x8021, 1
    ActorWalkRoute 1, 0x8020, 0x8021, 1, 8, 0
    ActorCommandWait
    VMStackPush 0x8020
    VMStackPushConst 22
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_0089

L_0089:
    // "Cedric Juniper: So you came\nhere as well![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DragonspiralTower2_Text_CedricJuniperCameHere, 1, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 1, DragonspiralTower2_Movement_CedricJuniper_Npc1_3
    ActorCommandWait
    VMSleep 20
    // "It was two years ago...[f000]븁\u0000\nIn this tower, a certain man and\na certain Pokémon came face-to-face.[f000]븁\u0000\nThis man sought the truth\nso he could change the world.[f000]븁\u0000"
    // "It was two years ago...[f000]븁\u0000\nIn this tower, a certain man and\na certain Pokémon came face-to-face.[f000]븁\u0000\nThis man pursued his ideals\nso he could change the world.[f000]븁\u0000"
    ActorMessageVersioned 1024, DragonspiralTower2_Text_TwoYearsAgoTower_2, DragonspiralTower2_Text_TwoYearsAgoTower, 1, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 1, DragonspiralTower2_Movement_CedricJuniper_Npc1_1
    ActorCommandWait
    // "That's right. This building\nrising serenely into the sky[f000]븀\u0000\nis the Dragonspiral Tower.[f000]븁\u0000\nIt has towered over this land\nsince before Unova was founded.[f000]븁\u0000\nOn the highest floor, the legendary\nDragon-type Pokémon was waiting for[f000]븀\u0000\nthe appearance of a person seeking[f000]븀\u0000\nthe truth...[f000]븁\u0000\nIt was exactly how the legends said\nit would be...[f000]븁\u0000"
    // "That's right. This building\nrising serenely into the sky[f000]븀\u0000\nis the Dragonspiral Tower.[f000]븁\u0000\nIt has towered over this land\nsince before Unova was founded.[f000]븁\u0000\nOn the highest floor, the legendary\nDragon-type Pokémon was waiting for[f000]븀\u0000\nthe appearance of a person seeking[f000]븀\u0000\nhis or her ideals...[f000]븁\u0000\nIt was exactly how the legends said\nit would be...[f000]븁\u0000"
    ActorMessageVersioned 1024, DragonspiralTower2_Text_ThatsRightBuildingRising_2, DragonspiralTower2_Text_ThatsRightBuildingRising, 1, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 1, DragonspiralTower2_Movement_CedricJuniper_Npc1_2
    ActorCommandWait
    // "Ah!\nThe Light Stone![f000]븁\u0000\nIf that's the case, you must\nbe headed to the top floor.[f000]븁\u0000\nChanging the world...[f000]븁\u0000\nThat's an outrageous idea,\nbut it is possible to change yourself.[f000]븀\u0000\n...As long as you seek the truth.[f000]븁\u0000"
    // "Ah!\nThe Dark Stone![f000]븁\u0000\nIf that's the case, you must\nbe headed to the top floor.[f000]븁\u0000\nChanging the world...[f000]븁\u0000\nThat's an outrageous idea,\nbut it is possible to change yourself.[f000]븀\u0000\n...As long as you pursue your ideals.[f000]븁\u0000"
    ActorMessageVersioned 1024, DragonspiralTower2_Text_AhLightStoneIf, DragonspiralTower2_Text_AhDarkStoneIf, 1, 0, 0
    // "My! That conversation\nsure took a serious turn![f000]븁\u0000\nMaybe something light and sweet\nwould help balance things out![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DragonspiralTower2_Text_ConversationSureTookSerious, 1, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 54
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    // "Be seeing you![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DragonspiralTower2_Text_Seeing, 1, 0, 0
    MessageWindowCloseAll
    WorkSetConst 0x8021, 51
    VMStackPush 0x8020
    VMStackPushConst 21
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_0150
    ActorWalkRoute 1, 21, 0x8021, 2, 8, 0
    VMJump L_0168

L_0150:
    ActorCommandExec 1, DragonspiralTower2_Movement_CedricJuniper_Npc1_4
    ActorCommandWait
    ActorWalkRoute 1, 22, 0x8021, 2, 8, 1

L_0168:
    WorkCmpConst 0x8020, 20
    VMJumpIf CMP_EQ, L_017B
    VMJump L_0185

L_017B:
    VMSleep 24
    VMJump L_01DC

L_0185:
    WorkCmpConst 0x8020, 21
    VMJumpIf CMP_EQ, L_0198
    VMJump L_01A2

L_0198:
    VMSleep 18
    VMJump L_01DC

L_01A2:
    WorkCmpConst 0x8020, 22
    VMJumpIf CMP_EQ, L_01B5
    VMJump L_01BF

L_01B5:
    VMSleep 24
    VMJump L_01DC

L_01BF:
    WorkCmpConst 0x8020, 23
    VMJumpIf CMP_EQ, L_01D2
    VMJump L_01DC

L_01D2:
    VMSleep 30
    VMJump L_01DC

L_01DC:
    ActorCommandExec 255, DragonspiralTower2_Movement_CedricJuniper_Npc1_1
    ActorCommandWait
    SEPlay SEQ_SE_KAIDAN
    ActorDelete 1
    SEWait
    FlagSet EVENT_FLAG_DRAGONSPIRAL_TOWER_2_HIDE_CEDRIC_JUNIPER
    WorkSetConst EVENT_WORK_DRAGONSPIRAL_TOWER_2_CEDRIC_JUNIPER_STATE, 2
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

DragonspiralTower2_Movement_CedricJuniper_Npc1_4:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd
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

DragonspiralTower2_Movement_CedricJuniper_Npc1_3:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

DragonspiralTower2_Movement_CedricJuniper_Npc1_1:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

DragonspiralTower2_Movement_CedricJuniper_Npc1_2:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd
    Move MOVEMENT_DASH_UP_6F, 1
    MoveEnd
    Move MOVEMENT_STAY_IDLE_8F, 1
    MoveEnd
