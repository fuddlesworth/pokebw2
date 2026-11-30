#include "asm/field_script.inc"
#include "text/script/castelia_city_12.h"

    ScriptEntry CasteliaCity12_Init_IrisSewers
    ScriptEntry CasteliaCity12_Npc_IrisSewers
    ScriptEntry CasteliaCity12_Npc_WorkerSewers
    ScriptEntry CasteliaCity12_Init_Setup
    ScriptEntry CasteliaCity12_Init_PlaceActors
    ScriptEntry CasteliaCity12_Trigger_IrisFriend
    ScriptEntry CasteliaCity12_Trigger_IrisFriend2
    ScriptEntry CasteliaCity12_Npc_RoughneckThumbs
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0

CasteliaCity12_Init_Setup:
    VMHalt

CasteliaCity12_Init_PlaceActors:
    VMStackPush EVENT_WORK_CASTELIA_CITY_12_IRIS_SEWERS_STATE
    VMStackPushConst 1
    VMStackCmp CMP_LT
    VMJumpIf CMP_STACK, L_0055
    ActorSetGPosition 0, 11, 65535, 21, 3

L_0055:
    VMHalt

CasteliaCity12_Init_IrisSewers:
    ActorsPauseAll
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9467, 0, 0x123000, 0x81000, 0, 0xdb000, 40
    ActorWalkRoute 255, 8, 14, 0, 8, 1
    ActorCommandWait
    EvCameraWait
    // "Iris: You can go inside\nthe sewers from here![f000]븁\u0000\nWhaddaya think?\nSeems pretty suspicious, right?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity12_Text_IrisCanGoInside, 1, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 1, CasteliaCity12_Movement_IrisSewers_Npc1_1
    EvCameraMoveTo 9688, 4480, 0xed000, 0x114000, 0, 0x11a000, 50
    VMSleep 120
    EvCameraMoveTo 9467, 0, 0x123000, 0x81000, 0, 0xdb000, 40
    ActorCommandWait
    FlagReset EVENT_FLAG_CASTELIA_CITY_12_HIDE_RIVAL_PASSERBY
    ActorAdd 2
    ActorCommandExec 1, CasteliaCity12_Movement_IrisSewers_Npc1_2
    ActorWalkRoute 2, 8, 15, 0, 4, 1
    ActorCommandWait
    ActorCommandExec 2, CasteliaCity12_Movement_IrisSewers_Npc2_1
    ActorCommandExec 255, CasteliaCity12_Movement_IrisSewers_Player
    ActorCommandWait
    WordSetPlayerName 0
    // "[f000]Ā\u0001\u0001: [f000]Ā\u0001\u0000!\nDid you find Team Plasma?!"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity12_Text_DidFindTeamPlasma, 2, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0143
    // "Uh, thanks...[f000]븁\u0000\nBut you don't need to lie just\nso I won't be disappointed![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity12_Text_UhThanksButDont, 2, 0, 0
    VMJump L_014F

L_0143:
    // "Augh! Those dirty Pokémon thieves![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity12_Text_AughThoseDirtyPokemon, 2, 0, 0

L_014F:
    // "That means the only place\nI still haven't checked is...[f000]븁\u0000\n[f000]Ā\u0001\u0000!\nHelp me out![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity12_Text_MeansOnlyPlaceStill, 2, 0, 0
    MessageWindowCloseAll
    EvCameraMoveToDefault 40
    ActorCommandExec 2, CasteliaCity12_Movement_IrisSewers_Npc2_2
    VMSleep 16
    ActorCommandExec 1, CasteliaCity12_Movement_IrisSewers_Player
    ActorCommandWait
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    SEPlay SEQ_SE_KAIDAN
    ActorDelete 2
    SEWait
    ActorCommandExec 1, CasteliaCity12_Movement_IrisSewers_Npc1_2
    ActorCommandExec 255, CasteliaCity12_Movement_IrisSewers_Npc1_1
    ActorCommandWait
    // "Iris: Yep! The sewers are\na perfect place for hiding!"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity12_Text_IrisYepSewersPerfect, 1, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_CASTELIA_CITY_12_IRIS_SEWERS_STATE, 2
    FlagSet EVENT_FLAG_CASTELIA_CITY_12_HIDE_RIVAL_PASSERBY
    HollowRivalSetValue 1, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

CasteliaCity12_Movement_IrisSewers_Npc2_2:
    Move MOVEMENT_WALK_DOWN_4F, 2
    Move MOVEMENT_WALK_RIGHT_4F, 2
    Move MOVEMENT_WALK_DOWN_4F, 4
    Move MOVEMENT_WALK_RIGHT_4F, 9
    Move MOVEMENT_WALK_UP_4F, 4
    Move MOVEMENT_WALK_LEFT_4F, 1
    MoveEnd

CasteliaCity12_Trigger_IrisFriend:
    ActorsPauseAll
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    ActorCommandExec 1, CasteliaCity12_Movement_IrisFriend_Npc1
    ActorCommandWait
    PlayerGetGPosition 0x8021, 0x8022
    WorkSub 0x8022, 2
    ActorWalkRoute 1, 0x8021, 0x8022, 0, 8, 0
    ActorCommandWait
    // "Iris: Your friend...[f000]븁\u0000\nHe seemed pretty mad.\nDid everything go OK in the sewers?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity12_Text_IrisFriendHeSeemed, 1, 0, 0
    // "So what are you going to do now?[f000]븁\u0000\nYou ran into Gym Leader Burgh\nin the sewers, didn't you?[f000]븁\u0000\nMaybe you should go to the Pokémon Gym\nand see how far you've come![f000]븁\u0000\nI'm sure battling will help your Pokémon\ncome to understand you better[f000]븀\u0000\nas a Trainer, too!"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity12_Text_WhatGoingNowRan, 1, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_CASTELIA_CITY_12_IRIS_SEWERS_STATE, 4
    FlagSet EVENT_FLAG_CASTELIA_CITY_3_HIDE_GYM_GUIDE
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity12_Trigger_IrisFriend2:
    ActorsPauseAll
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    ActorCommandExec 1, CasteliaCity12_Movement_IrisFriend_Npc1
    ActorCommandWait
    PlayerGetGPosition 0x8021, 0x8022
    ActorWalkRoute 1, 6, 0x8022, 0, 8, 0
    ActorCommandWait
    ActorCommandExec 1, CasteliaCity12_Movement_IrisSewers_Npc1_2
    ActorCommandWait
    // "Iris: Your friend...[f000]븁\u0000\nHe seemed pretty mad.\nDid everything go OK in the sewers?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity12_Text_IrisFriendHeSeemed, 1, 0, 0
    // "So what are you going to do now?[f000]븁\u0000\nYou ran into Gym Leader Burgh\nin the sewers, didn't you?[f000]븁\u0000\nMaybe you should go to the Pokémon Gym\nand see how far you've come![f000]븁\u0000\nI'm sure battling will help your Pokémon\ncome to understand you better[f000]븀\u0000\nas a Trainer, too!"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity12_Text_WhatGoingNowRan, 1, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_CASTELIA_CITY_12_IRIS_SEWERS_STATE, 4
    FlagSet EVENT_FLAG_CASTELIA_CITY_3_HIDE_GYM_GUIDE
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity12_Npc_IrisSewers:
    ActorsPauseAll
    VMStackPush EVENT_WORK_CASTELIA_CITY_12_IRIS_SEWERS_STATE
    VMStackPushConst 3
    VMStackCmp CMP_GT
    VMJumpIf CMP_STACK, L_02C3
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "So what are you going to do now?[f000]븁\u0000\nYou ran into Gym Leader Burgh\nin the sewers, didn't you?[f000]븁\u0000\nMaybe you should go to the Pokémon Gym\nand see how far you've come![f000]븁\u0000\nI'm sure battling will help your Pokémon\ncome to understand you better[f000]븀\u0000\nas a Trainer, too!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity12_Text_WhatGoingNowRan, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_02D7

L_02C3:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Iris: Yep! The sewers are\na perfect place for hiding!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity12_Text_IrisYepSewersPerfect, 0, 0
    LastKeyWait
    ActorMessageClose

L_02D7:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity12_Npc_RoughneckThumbs:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Stick up your thumbs, and curl in\nyour fingers.[f000]븁\u0000\nThis is a thumbs-up pose. That means OK!\nIn some places, it also means well done!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity12_Text_StickUpThumbsCurl, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity12_Npc_WorkerSewers:
    ActorsPauseAll
    VMStackPush EVENT_WORK_CASTELIA_CITY_12_IRIS_SEWERS_STATE
    VMStackPushConst 1
    VMStackCmp CMP_LT
    VMJumpIf CMP_STACK, L_0328
    SEPlay SEQ_SE_MESSAGE
    // "Some Trainers even toughen up\ntheir Pokémon in the sewers..."
    ActorMessage MSGFILE_SCRIPT, CasteliaCity12_Text_SomeTrainersEvenToughen, 0, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_0369

L_0328:
    VMStackPush EVENT_WORK_CASTELIA_CITY_12_IRIS_SEWERS_STATE
    VMStackPushConst 4
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0355
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Because of the tide, you sometimes\nmight not be able to get into[f000]븀\u0000\nthe Castelia Sewers.[f000]븀\u0000\nIt depends on the season."
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity12_Text_BecauseTideSometimesMight, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0369

L_0355:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "What?\nYou want to go into the sewers?[f000]븁\u0000\nWell, OK... But watch out\nfor wild Pokémon."
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity12_Text_WhatWantGoInto, 0, 0
    LastKeyWait
    ActorMessageClose

L_0369:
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

CasteliaCity12_Movement_IrisSewers_Npc2_1:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

CasteliaCity12_Movement_IrisSewers_Player:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

CasteliaCity12_Movement_IrisSewers_Npc1_2:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

CasteliaCity12_Movement_IrisSewers_Npc1_1:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

CasteliaCity12_Movement_IrisFriend_Npc1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd
