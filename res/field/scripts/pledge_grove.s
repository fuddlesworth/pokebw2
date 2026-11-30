#include "asm/field_script.inc"
#include "text/script/pledge_grove.h"

// Script plugin 16, from the zones that use this file

    ScriptEntry PledgeGrove_Bg_SecretSword
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0

PledgeGrove_Bg_SecretSword:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    PokemonPartyFindEx 647, 0, 0x8020, 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0074
    // "Three sharp marks are deeply\ncut into the rock."
    InfoMessage PledgeGrove_Text_ThreeSharpMarksDeeply, 2
    MessageWaitAdvance
    WordSetPartyPokemonName 0, 0x8020
    // "[f000]Ă\u0001\u0000 seems to want to get out of\nthe Poké Ball![f000]븁\u0000\nWill you let it out?"
    InfoMessage PledgeGrove_Text_SeemsWantGetOut, 2
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0065
    InfoMessageClose
    VMCall L_0083
    VMJump L_006E

L_0065:
    // "The Poké Ball has stopped moving..."
    InfoMessage PledgeGrove_Text_PokeBallHasStopped, 2
    LastKeyWait
    InfoMessageClose

L_006E:
    VMJump L_007D

L_0074:
    // "Three sharp marks are deeply\ncut into the rock."
    InfoMessage PledgeGrove_Text_ThreeSharpMarksDeeply, 2
    LastKeyWait
    InfoMessageClose

L_007D:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_0083:
    ActorCommandExec 255, PledgeGrove_Movement_SecretSword_Player_1
    ActorCommandWait
    VMCall L_01A1
    PVPlay 647, 0
    PVWait
    ActorCommandExec 251, PledgeGrove_Movement_SecretSword_Npc251_1
    ActorCommandWait
    ActorCommandExec 251, PledgeGrove_Movement_SecretSword_Npc251_2
    VMSleep 16
    ActorCommandExec 255, PledgeGrove_Movement_SecretSword_Player_2
    ActorCommandWait
    ActorCommandExec 251, PledgeGrove_Movement_SecretSword_Npc251_3
    VMSleep 16
    ActorCommandExec 255, PledgeGrove_Movement_SecretSword_Player_1
    ActorCommandWait
    ActorCommandExec 251, PledgeGrove_Movement_SecretSword_Npc251_4
    ActorCommandExec 255, PledgeGrove_Movement_SecretSword_Player_3
    ActorCommandWait
    ActorCommandExec 251, PledgeGrove_Movement_SecretSword_Npc251_5
    VMSleep 60
    ActorCommandExec 255, PledgeGrove_Movement_SecretSword_Player_2
    ActorCommandWait
    ActorCommandExec 255, PledgeGrove_Movement_SecretSword_Player_4
    VMSleep 8
    ActorCommandExec 251, PledgeGrove_Movement_SecretSword_Player_1
    ActorCommandWait
    VMSleep 8
    ActorCommandExec 251, PledgeGrove_Movement_SecretSword_Npc251_6
    ActorCommandWait
    PVPlay 647, 0
    PVWait
    ActorCommandExec 251, PledgeGrove_Movement_SecretSword_Npc251_7
    ActorCommandWait
    ActorCommandExec 251, PledgeGrove_Movement_SecretSword_Player_1
    ActorCommandWait
    PokemonPartyHasMove 0x8010, 548, 0x8020
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0160
    VMCall L_0227
    VMJump L_0199

L_0160:
    // "The determination carved into the rock\nby Cobalion, Virizion, and Terrakion[f000]븀\u0000\nreminded [f000]Ă\u0001\u0000 of Secret Sword!"
    SystemMessage PledgeGrove_Text_DeterminationCarvedIntoRock, 2
    MessageWaitAdvance
    WorkGet 0x8000, 0x8020
    WorkSetConst 0x8001, 548
    VMCall L_02C5
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0199
    VMCall L_0227
    VMJump L_0199

L_0199:
    VMCall L_01E9
    VMReturn

L_01A1:
    SpecialPokemonJump 0, 15, 3, 15, 3, 8
    SpecialPokemonAppear 0, 15, 3, 15
    SpecialPokemonWaitFrame 0
    FadeEx 12, 0, 16, 2
    FadeExWait
    ActorNew 15, 15, 1, 251, 122, 0
    FadeEx 12, 16, 0, 2
    FadeExWait
    SpecialPokemonWaitAnimEnd 0
    VMReturn

L_01E9:
    SpecialPokemonAppear 1, 15, 4, 13
    SpecialPokemonWaitFrame 1
    FadeEx 12, 0, 16, 2
    FadeExWait
    ActorDelete 251
    FadeEx 12, 16, 0, 2
    FadeExWait
    SpecialPokemonWaitAnimEnd 1
    SpecialPokemonJump 1, 15, 0, 15, 3, 8
    VMReturn

L_0227:
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 7768, 0, 0xed000, 0xf8000, 45056, 0xbb000, 40
    EvCameraWait
    // "What?\n[f000]Ă\u0001\u0000 is...[f000]븁\u0000"
    InfoMessage PledgeGrove_Text_What, 2
    InfoMessageClose
    CallFormEvent
    FadeEx 12, 0, 16, 4
    FadeExWait
    HideActor2
    ActorDelete 251
    ActorNew 15, 13, 1, 251, 373, 0
    PlayFieldEffect FIELD_3D_CUTIN_KELDEO_RESOLUTE_FORM
    PVPlay 647, 1
    FadeEx 12, 16, 0, 4
    FadeExWait
    PVWait
    PokemonPartySetForme 0x8020, 1
    // "[f000]Ă\u0001\u0000 has resolved to battle\nand has changed into Resolute Form!"
    InfoMessage PledgeGrove_Text_HasResolvedBattleHas, 2
    LastKeyWait
    InfoMessageClose
    EvCameraReturn 30
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    VMReturn
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8025, 0
    WorkSetConst 0x8026, 0

L_02C5:
    WorkGet 0x8021, 0x8000
    WorkGet 0x8022, 0x8001
    PokemonPartyGetMoveCount 0x8010, 0x8021
    VMStackPush 0x8010
    VMStackPushConst 4
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_030F
    WordSetPartyPokemonName 0, 0x8021
    // "[f000]Ă\u0001\u0000 remembered the move\nSecret Sword!"
    SystemMessage PledgeGrove_Text_RememberedMoveSecretSword, 0
    MEPlay SEQ_ME_LVUP
    MEWait
    MessageWaitAdvance
    SystemMessageClose
    PokemonPartyLearnMove 0x8021, 0x8010, 0x8022
    WorkSetConst 0x8010, 1
    VMReturn

L_030F:
    WorkSetConst 0x8025, 1

L_0315:
    VMStackPush 0x8025
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_037E
    VMCall L_03BA
    VMStackPush 0x8026
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0353
    WorkSetConst 0x8010, 1
    WorkSetConst 0x8025, 0
    VMJump L_0378

L_0353:
    VMCall L_0380
    VMStackPush 0x8026
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0378
    WorkSetConst 0x8010, 0
    WorkSetConst 0x8025, 0

L_0378:
    VMJump L_0315

L_037E:
    VMReturn

L_0380:
    // "Give up on remembering the\nmove Secret Sword?"
    SystemMessage PledgeGrove_Text_GiveUpRememberingMove, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03B2
    WordSetPartyPokemonName 0, 0x8021
    // "[f000]Ă\u0001\u0000 did not remember the\nmove Secret Sword.[f000]븁\u0000"
    SystemMessage PledgeGrove_Text_DidNotRememberMove, 0
    SystemMessageClose
    WorkSetConst 0x8026, 1
    VMReturn

L_03B2:
    WorkSetConst 0x8026, 0
    VMReturn

L_03BA:
    WorkSetConst 0x8026, 0
    WordSetPartyPokemonName 0, 0x8021
    // "But [f000]Ă\u0001\u0000 can't know more\nthan four moves.[f000]븁\u0000\nDelete an existing move to make\nroom for Secret Sword?[f000]븁\u0000"
    SystemMessage PledgeGrove_Text_ButCantKnowMore, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03E4
    VMReturn

L_03E4:
    SystemMessageClose
    CallPokemonMoveReplace 0x8010, 0x8023, 0x8021, 0x8022
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0405
    VMReturn

L_0405:
    PokemonPartyGetMove 0x8024, 0x8021, 0x8023
    WordSetMoveName 1, 0x8024
    // "Is it OK to forget the\nmove [f000]ć\u0001\u0001?"
    SystemMessage PledgeGrove_Text_OkForgetMove, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0431
    VMReturn

L_0431:
    PokemonPartyGetMove 0x8024, 0x8021, 0x8023
    WordSetPartyPokemonName 0, 0x8021
    WordSetMoveName 1, 0x8024
    // "1, [f000]븂\u0001\u00142, and[f000]븂\u0001\u0014... [f000]븂\u0001\u0014... [f000]븂\u0001\u0014... Ta-da![f000]븅\u0001\u0003[f000]븆\u0001\u0002[f000]븇\u0000[f000]븄\u0000[f000]븁\u0000\n[f000]Ă\u0001\u0000 forgot how to\nuse [f000]ć\u0001\u0001.[f000]븁\u0000\nAnd...[f000]븁\u0000"
    SystemMessage PledgeGrove_Text_12TaDa, 0
    // "[f000]Ă\u0001\u0000 remembered the move\nSecret Sword!"
    SystemMessage PledgeGrove_Text_RememberedMoveSecretSword, 0
    MEPlay SEQ_ME_LVUP
    MEWait
    MessageWaitAdvance
    SystemMessageClose
    PokemonPartyLearnMove 0x8021, 0x8023, 0x8022
    WorkSetConst 0x8026, 1
    VMReturn
    .byte 0x28
    .byte 0x00
    .byte 0x26
    .byte 0x80
    .byte 0x00
    .byte 0x00
    .byte 0x28
    .byte 0x00
    .byte 0x25
    .byte 0x80
    .byte 0x00
    .byte 0x00
    .byte 0x28
    .byte 0x00
    .byte 0x24
    .byte 0x80
    .byte 0x00
    .byte 0x00
    .byte 0x28
    .byte 0x00
    .byte 0x23
    .byte 0x80
    .byte 0x00
    .byte 0x00
    .byte 0x28
    .byte 0x00
    .byte 0x22
    .byte 0x80
    .byte 0x00
    .byte 0x00
    .byte 0x28
    .byte 0x00
    .byte 0x21
    .byte 0x80
    .balign 4, 0
    Move MOVEMENT_FACE_UP, 0
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

PledgeGrove_Movement_SecretSword_Player_1:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

PledgeGrove_Movement_SecretSword_Player_2:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

PledgeGrove_Movement_SecretSword_Player_3:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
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

PledgeGrove_Movement_SecretSword_Npc251_1:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    Move MOVEMENT_WAIT_16F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    Move MOVEMENT_WAIT_16F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    Move MOVEMENT_WAIT_16F, 1
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

PledgeGrove_Movement_SecretSword_Npc251_2:
    Move MOVEMENT_WALK_LEFT_4F, 3
    Move MOVEMENT_WALK_UP_4F, 3
    Move MOVEMENT_WAIT_16F, 2
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    Move MOVEMENT_JUMP_DOWN_1_G8F, 1
    Move MOVEMENT_WAIT_16F, 2
    MoveEnd

PledgeGrove_Movement_SecretSword_Npc251_3:
    Move MOVEMENT_WALK_DOWN_4F, 2
    Move MOVEMENT_WALK_RIGHT_4F, 6
    MoveEnd

PledgeGrove_Movement_SecretSword_Npc251_4:
    Move MOVEMENT_WALK_UP_4F, 2
    Move MOVEMENT_WAIT_16F, 2
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    Move MOVEMENT_WAIT_16F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    Move MOVEMENT_WAIT_16F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    Move MOVEMENT_WAIT_16F, 2
    MoveEnd

PledgeGrove_Movement_SecretSword_Npc251_5:
    Move MOVEMENT_WALK_DOWN_4F, 1
    Move MOVEMENT_WALK_LEFT_4F, 2
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    Move MOVEMENT_WAIT_16F, 2
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    Move MOVEMENT_WAIT_16F, 1
    Move MOVEMENT_WALK_DOWN_4F, 1
    Move MOVEMENT_WALK_LEFT_4F, 2
    Move MOVEMENT_WALK_UP_4F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    Move MOVEMENT_WAIT_16F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    Move MOVEMENT_WAIT_16F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    Move MOVEMENT_WAIT_16F, 3
    MoveEnd

PledgeGrove_Movement_SecretSword_Npc251_6:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

PledgeGrove_Movement_SecretSword_Npc251_7:
    Move MOVEMENT_WAIT_16F, 3
    Move MOVEMENT_DASH_UP_6F, 1
    Move MOVEMENT_WAIT_16F, 5
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

PledgeGrove_Movement_SecretSword_Player_4:
    Move MOVEMENT_WALK_DOWN_8F, 2
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd
