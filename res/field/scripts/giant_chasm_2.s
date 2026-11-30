#include "asm/field_script.inc"
#include "text/script/giant_chasm_2.h"

    ScriptEntry GiantChasm2_Init_Setup
    ScriptEntry GiantChasm2_Init_SetPosition
    ScriptEntry GiantChasm2_Npc_PlasmaGruntWait
    ScriptEntry GiantChasm2_Npc_PlasmaGruntThanks
    ScriptEntry GiantChasm2_Npc_PlasmaGruntWatch
    ScriptEntry GiantChasm2_Npc_PlasmaGruntBlock
    ScriptEntry GiantChasm2_Trigger_ExPlasmaScene
    ScriptEntry GiantChasm2_Init_Setup2
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0

L_003A:
    VMStackPushFlag EVENT_FLAG_0x016c
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_005D
    ObjInitWarpGPosition 1, 34, 0, 47
    VMJump L_0067

L_005D:
    ObjInitWarpGPosition 2, 34, 0, 47

L_0067:
    VMReturn

GiantChasm2_Init_Setup:
    VMCall L_003A
    VMHalt

GiantChasm2_Init_Setup2:
    VMCall L_003A
    VMHalt

GiantChasm2_Init_SetPosition:
    VMHalt

GiantChasm2_Trigger_ExPlasmaScene:
    ActorsPauseAll
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    FlagReset EVENT_FLAG_GIANT_CHASM_2_HIDE_PLASMA_GRUNT_THANKS
    FlagReset EVENT_FLAG_GIANT_CHASM_2_HIDE_RIVAL_SCENE
    ActorAdd 9
    ActorAdd 10
    ActorWalkRoute 9, 61, 36, 1, 8, 1
    VMSleep 40
    ActorCommandExec 255, GiantChasm2_Movement_ExPlasmaScene_Player
    ActorCommandWait
    // "[f000]Ā\u0001\u0001: You're already here, huh?[f000]븁\u0000\nAnyone who tries to block us\nwill go running away with[f000]븀\u0000\ntheir tail between their legs![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GiantChasm2_Text_YoureAlreadyHereHuh, 9, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 10, 60, 41, 1, 8, 1
    VMSleep 8
    ActorCommandExec 6, GiantChasm2_Movement_ExPlasmaScene_TeamPlasmaGruntM
    ActorCommandExec 11, GiantChasm2_Movement_ExPlasmaScene_TeamPlasmaGruntM
    VMSleep 16
    ActorCommandExec 9, GiantChasm2_Movement_ExPlasmaScene_Npc9
    ActorCommandExec 255, GiantChasm2_Movement_ExPlasmaScene_TeamPlasmaGruntM
    ActorCommandWait
    // "Hey, it's good! We're all set here![f000]븁\u0000"
    InfoMessage GiantChasm2_Text_HeyItsGoodWere, 2
    MessageWindowCloseAll
    // "It's finally time!\nC'mon! Let's go![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GiantChasm2_Text_ItsFinallyTimeCmon, 6, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 6, 61, 45, 1, 8, 1
    ActorWalkRoute 11, 61, 45, 1, 8, 0
    VMSleep 16
    ActorCommandExec 10, GiantChasm2_Movement_ExPlasmaScene_TeamPlasmaGruntM
    ActorCommandWait
    ActorDelete 11
    ActorDelete 6
    ActorWalkRoute 9, 61, 39, 1, 8, 1
    VMSleep 4
    ActorWalkRoute 255, 60, 39, 1, 8, 1
    ActorCommandWait
    ActorCommandExec 255, GiantChasm2_Movement_ExPlasmaScene_TeamPlasmaGruntM
    ActorCommandWait
    // "[f000]Ā\u0001\u0001: You're all alone now...\nSo, which one of us are you gonna tackle?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GiantChasm2_Text_YoureAllAloneNow, 9, 5, 0
    MessageWindowCloseAll
    ActorCommandExec 10, GiantChasm2_Movement_ExPlasmaScene_Npc9
    ActorCommandWait
    ActorCommandExec 10, GiantChasm2_Movement_ExPlasmaScene_Player
    ActorCommandWait
    // "Oi! It's me! Me!\nThe ex-Team Plasma guy![f000]븀\u0000\nThe one Rood asked to be a spy![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GiantChasm2_Text_OiItsExTeam, 10, 4, 0
    MessageWindowCloseAll
    // "[f000]Ā\u0001\u0001: Oh, yeah...\nI remember you.[f000]븁\u0000\nBeing ex-Team Plasma\nis really rough, eh?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GiantChasm2_Text_OhYeahRememberBeing, 9, 5, 0
    MessageWindowCloseAll
    // "You know, N was so nice to Pokémon...[f000]븁\u0000\nAnd all I wanted to do was protect\nPokémon from bad people...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GiantChasm2_Text_KnowNNicePokemon, 10, 4, 0
    MessageWindowCloseAll
    // "[f000]Ā\u0001\u0001: Well, I suppose...[f000]븁\u0000\nIf we don't crush Team Plasma, then\nguys like you and that N guy[f000]븀\u0000\nwill always be treated like villains.[f000]븁\u0000\nOK!\nI'm outta here, [f000]Ā\u0001\u0000![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GiantChasm2_Text_WellSupposeIfWe, 9, 5, 0
    MessageWindowCloseAll
    ActorWalkRoute 9, 61, 51, 1, 4, 1
    VMSleep 12
    ActorCommandExec 10, GiantChasm2_Movement_ExPlasmaScene_TeamPlasmaGruntM
    ActorCommandWait
    ActorCommandExec 10, GiantChasm2_Movement_ExPlasmaScene_Player
    ActorCommandWait
    // "Oh, thank you.\nThat's so nice.[f000]븁\u0000\nEven if we said it was for Pokémon, in the\nend, we were doing what we wanted to do.[f000]븁\u0000\nPlease excuse me.\nThere's still something I have to do![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GiantChasm2_Text_OhThankThatsNice, 10, 4, 0
    MessageWindowCloseAll
    ActorWalkRoute 10, 60, 51, 1, 8, 1
    ActorCommandWait
    ActorDelete 9
    ActorDelete 10
    FlagSet EVENT_FLAG_GIANT_CHASM_2_HIDE_PLASMA_GRUNT_WAIT
    FlagSet EVENT_FLAG_GIANT_CHASM_2_HIDE_PLASMA_GRUNT_THANKS
    FlagSet EVENT_FLAG_GIANT_CHASM_2_HIDE_RIVAL_SCENE
    FlagSet EVENT_FLAG_ROUTE_21_HIDE_CHEREN
    WorkSetConst EVENT_WORK_GIANT_CHASM_EX_PLASMA_SCENE_STATE, 2
    HollowRivalSetValue 1, 33
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

GiantChasm2_Npc_PlasmaGruntWait:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "How long does “wait until everyone\nelse arrives\" mean, exactly?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GiantChasm2_Text_HowLongDoesWait, 11, 3, 0
    MessageWindowCloseAll
    // "The area past here is important![f000]븁\u0000\nThe people heading to Route 21\nare definitely important, but we have[f000]븀\u0000\nan important role as well!"
    ActorMessage MSGFILE_SCRIPT, GiantChasm2_Text_AreaPastHereImportant, 6, 5, 0
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

GiantChasm2_Npc_PlasmaGruntThanks:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Oh, thank you.\nThat's so nice.[f000]븁\u0000\nEven if we said it was for Pokémon, in the\nend, we were doing what we wanted to do.[f000]븁\u0000\nPlease excuse me.\nThere's still something I have to do![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, GiantChasm2_Text_OhThankThatsNice, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

GiantChasm2_Npc_PlasmaGruntWatch:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "We're standing watch here\nso our allies don't go AWOL!"
    ActorMessage MSGFILE_SCRIPT, GiantChasm2_Text_WereStandingWatchHere, 7, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

GiantChasm2_Npc_PlasmaGruntBlock:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "None shall pass!\nSages' orders!"
    ActorMessage MSGFILE_SCRIPT, GiantChasm2_Text_NoneShallPassSages, 8, 0, 0
    LastKeyWait
    MessageWindowCloseAll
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

GiantChasm2_Movement_ExPlasmaScene_Player:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

GiantChasm2_Movement_ExPlasmaScene_TeamPlasmaGruntM:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

GiantChasm2_Movement_ExPlasmaScene_Npc9:
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd
