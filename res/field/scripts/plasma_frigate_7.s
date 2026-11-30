#include "asm/field_script.inc"
#include "text/script/plasma_frigate_7.h"

// Script plugin 12, from the zones that use this file

    ScriptEntry PlasmaFrigate7_Npc_GruntOrders
    ScriptEntry PlasmaFrigate7_Init_SetFlags
    ScriptEntry PlasmaFrigate7_Init_SetPosition
    ScriptEntry PlasmaFrigate7_Init_Empty
    ScriptEntry PlasmaFrigate7_Init_DisguiseScene
    ScriptEntry PlasmaFrigate7_Npc_GruntJoined
    ScriptEntry PlasmaFrigate7_Npc_GruntDisbanded
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8025, 0

PlasmaFrigate7_Init_SetFlags:
    GameGetVersion 0x8020
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_5_ZINZOLIN_SCENE_STATE
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0063
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_7_HIDE_GRUNT_ORDERS
    VMJump L_00B7

L_0063:
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_5_ZINZOLIN_SCENE_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0090
    FlagReset EVENT_FLAG_PLASMA_FRIGATE_7_HIDE_GRUNT_ORDERS
    VMJump L_00B7

L_0090:
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_5_ZINZOLIN_SCENE_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush 0x8020
    VMStackPushConst 22
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_00B7
    FlagReset EVENT_FLAG_PLASMA_FRIGATE_7_HIDE_GRUNT_ORDERS

L_00B7:
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_5_ZINZOLIN_SCENE_STATE
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00D8
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_7_HIDE_GRUNT_DISBANDED
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_7_HIDE_GRUNT_JOINED
    VMJump L_0114

L_00D8:
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00F9
    FlagReset EVENT_FLAG_PLASMA_FRIGATE_7_HIDE_GRUNT_DISBANDED
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_7_HIDE_GRUNT_JOINED
    VMJump L_0114

L_00F9:
    VMStackPush 0x8020
    VMStackPushConst 22
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0114
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_7_HIDE_GRUNT_DISBANDED
    FlagReset EVENT_FLAG_PLASMA_FRIGATE_7_HIDE_GRUNT_JOINED

L_0114:
    VMHalt

PlasmaFrigate7_Init_SetPosition:
    GameGetVersion 0x8020
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_7_DISGUISE_SCENE_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0149
    ActorSetGPosition 7, 16, 0, 25, 1

L_0149:
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_5_ZINZOLIN_SCENE_STATE
    VMStackPushConst 2
    VMStackCmp CMP_NE
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0178
    ActorSetGPosition 0, 16, 0, 27, 0

L_0178:
    VMHalt

PlasmaFrigate7_Init_Empty:
    VMHalt

PlasmaFrigate7_Init_DisguiseScene:
    ActorsPauseAll
    GameGetVersion 0x8020
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01A9
    ActorCommandExec 255, PlasmaFrigate7_Movement_DisguiseScene_Player_1
    VMJump L_01B1

L_01A9:
    ActorCommandExec 255, PlasmaFrigate7_Movement_DisguiseScene_Player_2

L_01B1:
    ActorCommandWait
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01D8
    // "[f000]Ā\u0001\u0001: Again?![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate7_Text_Again, 7, 5, 0
    VMJump L_01E4

L_01D8:
    // "[f000]Ā\u0001\u0001: Again?![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate7_Text_Again, 7, 4, 0

L_01E4:
    MessageWindowCloseAll
    ActorCommandExec 0, PlasmaFrigate7_Movement_DisguiseScene_TeamPlasmaGruntM_1
    ActorCommandWait
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0215
    // "Team Plasma: Wait![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate7_Text_TeamPlasmaWait, 0, 6, 0
    VMJump L_0221

L_0215:
    // "Team Plasma: Wait![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate7_Text_TeamPlasmaWait, 0, 3, 0

L_0221:
    MessageWindowCloseAll
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0248
    // "No need to be suspicious![f000]븁\u0000\nThis uniform is just a disguise.\nI'm ex-Team Plasma![f000]븁\u0000\nWhat I am now is a spy, to guard against\nanything bad they might cook up.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate7_Text_NoNeedSuspiciousUniform, 0, 6, 0
    VMJump L_0254

L_0248:
    // "No need to be suspicious![f000]븁\u0000\nThis uniform is just a disguise.\nI'm ex-Team Plasma![f000]븁\u0000\nWhat I am now is a spy, to guard against\nanything bad they might cook up.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate7_Text_NoNeedSuspiciousUniform, 0, 3, 0

L_0254:
    MessageWindowCloseAll
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_027B
    // "[f000]Ā\u0001\u0001: It must be a hard job,\nkeeping an eye on your former allies.[f000]븁\u0000\nSay, you don't know anything about a\nPurrloin stolen in Aspertia, do you?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate7_Text_MustHardJobKeeping, 7, 5, 0
    VMJump L_0287

L_027B:
    // "[f000]Ā\u0001\u0001: It must be a hard job,\nkeeping an eye on your former allies.[f000]븁\u0000\nSay, you don't know anything about a\nPurrloin stolen in Aspertia, do you?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate7_Text_MustHardJobKeeping, 7, 4, 0

L_0287:
    MessageWindowCloseAll
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02AE
    // "S-sorry, but I don't know\nanything about that...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate7_Text_SSorryButDont, 0, 6, 0
    VMJump L_02BA

L_02AE:
    // "S-sorry, but I don't know\nanything about that...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate7_Text_SSorryButDont, 0, 3, 0

L_02BA:
    MessageWindowCloseAll
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02E1
    // "[f000]Ā\u0001\u0001: That's what I figured.[f000]븁\u0000\nI wouldn't expect someone from a\ngroup bent on world domination[f000]븀\u0000\nto be all that quick on the uptake.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate7_Text_ThatsWhatFiguredWouldnt, 7, 5, 0
    VMJump L_02ED

L_02E1:
    // "[f000]Ā\u0001\u0001: That's what I figured.[f000]븁\u0000\nI wouldn't expect someone from a\ngroup bent on world domination[f000]븀\u0000\nto be all that quick on the uptake.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate7_Text_ThatsWhatFiguredWouldnt, 7, 4, 0

L_02ED:
    MessageWindowCloseAll
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0322
    ActorCommandExec 7, PlasmaFrigate7_Movement_DisguiseScene_Npc7_1
    VMSleep 4
    ActorCommandExec 255, PlasmaFrigate7_Movement_DisguiseScene_Player_3
    ActorCommandWait
    SEPlay SEQ_SE_KAIDAN
    VMJump L_0338

L_0322:
    ActorCommandExec 7, PlasmaFrigate7_Movement_DisguiseScene_Npc7_2
    VMSleep 16
    ActorCommandExec 255, PlasmaFrigate7_Movement_DisguiseScene_Player_4
    ActorCommandWait

L_0338:
    ActorDelete 7
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0351
    SEWait

L_0351:
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0372
    ActorCommandExec 255, PlasmaFrigate7_Movement_DisguiseScene_Player_4
    VMJump L_037A

L_0372:
    ActorCommandExec 255, PlasmaFrigate7_Movement_DisguiseScene_Player_5

L_037A:
    ActorCommandWait
    ActorCommandExec 0, PlasmaFrigate7_Movement_DisguiseScene_TeamPlasmaGruntM_2
    ActorCommandWait
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03AB
    // "Oh...[f000]븁\u0000\nBut I honestly wanted\nto save Pokémon..."
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate7_Text_OhButHonestlyWanted, 0, 6, 0
    VMJump L_03B7

L_03AB:
    // "Oh...[f000]븁\u0000\nBut I honestly wanted\nto save Pokémon..."
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate7_Text_OhButHonestlyWanted, 0, 3, 0

L_03B7:
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_7_DISGUISE_SCENE_STATE, 2
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_INTRUDER_WARNING_STATE, 1
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_7_HIDE_RIVAL_DISGUISE_SCENE
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

PlasmaFrigate7_Movement_DisguiseScene_Player_2:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

PlasmaFrigate7_Movement_DisguiseScene_Player_1:
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_UP_8F, 4
    MoveEnd
    Move MOVEMENT_WALK_DOWN_8F, 4
    MoveEnd

PlasmaFrigate7_Movement_DisguiseScene_Npc7_2:
    Move MOVEMENT_WALK_LEFT_4F, 3
    Move MOVEMENT_WALK_DOWN_4F, 7
    MoveEnd

PlasmaFrigate7_Movement_DisguiseScene_Npc7_1:
    Move MOVEMENT_WALK_RIGHT_4F, 3
    Move MOVEMENT_WALK_DOWN_4F, 3
    Move MOVEMENT_WALK_RIGHT_4F, 2
    MoveEnd

PlasmaFrigate7_Npc_GruntOrders:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "In order to reach the heart of\nthis ship, you need a password.[f000]븁\u0000\nPlease get the password from\nthe members of Team Plasma."
    // "In this ship, the Plasma Frigate,\nyou move around by using warp panels.[f000]븀\u0000\nLook sharp!"
    ActorMessageVersioned 1024, PlasmaFrigate7_Text_OrderReachHeartShip, PlasmaFrigate7_Text_ShipPlasmaFrigateMove, 0, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate7_Npc_GruntJoined:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0467
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Team Plasma has disbanded...[f000]븁\u0000\nAnd I finally just learned how to\nuse the warp panels to get around![f000]븁\u0000\nI'm so frustrated![f000]븁\u0000\nSo I'm going to stay here and use\nthe warp panels as much as I want!"
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate7_Text_TeamPlasmaHasDisbanded, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_047B

L_0467:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I just joined Team Plasma, and\nthey won't give me a Pokémon yet.[f000]븁\u0000\nBut even a guy like me has\nsomething useful to share.[f000]븁\u0000\nYou need the Plasma Card\nto enter the password!"
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate7_Text_JustJoinedTeamPlasma, 0, 0
    LastKeyWait
    ActorMessageClose

L_047B:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate7_Npc_GruntDisbanded:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_04B0
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Team Plasma has disbanded...[f000]븁\u0000\nAnd I finally just learned how to\nuse the warp panels to get around![f000]븁\u0000\nI'm so frustrated![f000]븁\u0000\nSo I'm going to stay here and use\nthe warp panels as much as I want!"
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate7_Text_TeamPlasmaHasDisbanded, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_04C4

L_04B0:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I can't remember how to use\nthe warp panels to get around.[f000]븀\u0000\nAnd they won't give me a Pokémon yet...[f000]븁\u0000\nBut even a guy like me has\nsomething useful to share.[f000]븁\u0000\nYou step on four switches\nto remove the barrier!"
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate7_Text_CantRememberHowUse, 0, 0
    LastKeyWait
    ActorMessageClose

L_04C4:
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

PlasmaFrigate7_Movement_DisguiseScene_Player_5:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

PlasmaFrigate7_Movement_DisguiseScene_Player_4:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

PlasmaFrigate7_Movement_DisguiseScene_Player_3:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

PlasmaFrigate7_Movement_DisguiseScene_TeamPlasmaGruntM_1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd

PlasmaFrigate7_Movement_DisguiseScene_TeamPlasmaGruntM_2:
    Move MOVEMENT_DASH_UP_6F, 1
    MoveEnd
