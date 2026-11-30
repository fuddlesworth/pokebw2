#include "asm/field_script.inc"
#include "text/script/musical_theater_3.h"

    ScriptEntry MusicalTheater3_Event_PropCase
    ScriptEntriesEnd

MusicalTheater3_Event_PropCase:
    ActorsPauseAll
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0xed000, 0xe8000, 0x5d000, 0xf8000, 1
    EvCameraWait
    ActorCommandExec 255, MusicalTheater3_Movement_PropCase_Player
    ActorCommandWait
    FadeInBlackQ
    EvCameraReturn 60
    EvCameraWait
    FadeWait
    WordSetMemoryLinkPlayerName 1, 0
    // "Leaving the Prop Case behind...\nHuh. Did [f000]Ā\u0001\u0000 do that[f000]븀\u0000\naccidentally or on purpose?[f000]븁\u0000\nWhatever the reason, there's no doubt\nthat [f000]Ā\u0001\u0000 had a great talent[f000]븀\u0000\nfor coordinating Pokémon Props![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MusicalTheater3_Text_LeavingPropCaseBehind, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, MusicalTheater3_Movement_PropCase_Npc0_1
    ActorCommandWait
    // "Open the Prop Case--and voilà!\nColorful Props for Pokémon![f000]븁\u0000\nAw, yeah! It is time to play Dress Up![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MusicalTheater3_Text_OpenPropCaseVoil, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, MusicalTheater3_Movement_PropCase_Npc0_2
    ActorCommandWait
    // "The Top Hat is an elegant Prop that\nadds class to any Pokémon's head![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MusicalTheater3_Text_TopHatElegantProp, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, MusicalTheater3_Movement_PropCase_Npc0_3
    ActorCommandWait
    // "How about popping some cute\nBlue Barrettes on a Pokémon's ears?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MusicalTheater3_Text_HowAboutPoppingSome, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, MusicalTheater3_Movement_PropCase_Npc0_4
    ActorCommandWait
    // "The Square Glasses are eye catching.\nThey nicely frame a Pokémon's face![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MusicalTheater3_Text_SquareGlassesEyeCatching, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, MusicalTheater3_Movement_PropCase_Npc0_5
    ActorCommandWait
    // "Maraca, Maraca, Maraca!\nIt's a sharp look for a Pokémon's arm.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MusicalTheater3_Text_MaracaMaracaMaracaIts, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, MusicalTheater3_Movement_PropCase_Npc0_6
    ActorCommandWait
    // "The Umber Belt accentuates a waistline!\nBelts are decorative as well as useful.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MusicalTheater3_Text_UmberBeltAccentuatesWaistline, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, MusicalTheater3_Movement_PropCase_Npc0_7
    ActorCommandWait
    // "Putting a Tie on a Pokémon's body makes\nit look dignified or charming--or both![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MusicalTheater3_Text_PuttingTiePokemonsBody, 0, 0, 0
    // "There's nothing to worry about.[f000]븁\u0000\nIf [f000]Ā\u0001\u0000 comes back, we'll return\nthis trusty Prop Case in a trice.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MusicalTheater3_Text_TheresNothingWorryAbout, 0, 0, 0
    // "In the meantime, we see in you a\nworthy successor to [f000]Ā\u0001\u0000.[f000]븁\u0000\nYes! You'll do!\nWith your talent and this Prop Case,[f000]븀\u0000\nwe foresee the rising of a future star![f000]븁\u0000\nProps to you![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MusicalTheater3_Text_MeantimeWeSeeWorthy, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, MusicalTheater3_Movement_PropCase_Npc0_8
    EvCameraMoveTo 9688, 0, 0xed000, 0xe8000, 0x5d000, 0xf8000, 30
    FadeOutBlack
    FadeWait
    EvCameraWait
    ActorCommandWait
    VMStackPush EVENT_WORK_MUSICAL_THEATER_OWNER_INTRODUCTION_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0153
    RTReserveScript 17
    VMJump L_0157

L_0153:
    RTReserveScript 18

L_0157:
    EvCameraRebind
    EvCameraEnd
    VMStackPush EVENT_WORK_MUSICAL_THEATER_OWNER_INTRODUCTION_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0180
    MapChangeCore ZONE_MUSICAL_THEATER, 14, 0, 16, 0
    VMJump L_018C

L_0180:
    MapChangeCore ZONE_MUSICAL_THEATER, 17, 0, 4, 0

L_018C:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

MusicalTheater3_Movement_PropCase_Npc0_1:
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
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_STAY_WALK_22F_INIT, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd

MusicalTheater3_Movement_PropCase_Player:
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    MoveEnd

MusicalTheater3_Movement_PropCase_Npc0_2:
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

MusicalTheater3_Movement_PropCase_Npc0_3:
    Move MOVEMENT_WALK_RIGHT_8F, 2
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

MusicalTheater3_Movement_PropCase_Npc0_4:
    Move MOVEMENT_WALK_UP_8F, 2
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_WALK_LEFT_8F, 2
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

MusicalTheater3_Movement_PropCase_Npc0_5:
    Move MOVEMENT_WALK_LEFT_8F, 2
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

MusicalTheater3_Movement_PropCase_Npc0_6:
    Move MOVEMENT_WALK_DOWN_8F, 2
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

MusicalTheater3_Movement_PropCase_Npc0_7:
    Move MOVEMENT_WALK_RIGHT_8F, 2
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

MusicalTheater3_Movement_PropCase_Npc0_8:
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd
