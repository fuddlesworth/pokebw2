#include "asm/field_script.inc"
#include "text/script/castelia_city_3.h"

    ScriptEntry CasteliaCity3_Sign_PokemonGym
    ScriptEntry CasteliaCity3_Npc_GymGuideBurghMissing
    ScriptEntry CasteliaCity3_Npc_VeteranM
    ScriptEntry CasteliaCity3_Npc_AceTrainerF
    ScriptEntry CasteliaCity3_Npc_ClerkM
    ScriptEntry CasteliaCity3_Npc_ClerkMIfOnly
    ScriptEntry CasteliaCity3_Npc_ClerkF
    ScriptEntriesEnd

CasteliaCity3_Npc_GymGuideBurghMissing:
    ActorsPauseAll
    VMStackPush EVENT_WORK_CASTELIA_CITY_IRIS_HURRY_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0150
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 6917, 0, 0xcc000, 0x178000, 0, 0x308000, 40
    EvCameraWait
    // "If you're looking for the Gym Leader,\nBurgh, he said there might be trouble[f000]븀\u0000\nand then he took off![f000]븁\u0000\nYou can go look for him if you'd like![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity3_Text_IfYoureLookingGym, 0, 0, 0
    MessageWindowCloseAll
    ActorNew 20, 56, 0, 251, 355, 0
    // "???: Huh? Burgh vanished again?[f000]븁\u0000"
    InfoMessage CasteliaCity3_Text_HuhBurghVanishedAgain, 2
    MessageWindowCloseAll
    ActorWalkRoute 251, 21, 48, 0, 8, 1
    ActorCommandExec 0, CasteliaCity3_Movement_GymGuideBurghMissing_Npc0_1
    ActorCommandExec 255, CasteliaCity3_Movement_GymGuideBurghMissing_Player_1
    ActorCommandWait
    // "Clyde: Oh! Hello, Iris.[f000]븁\u0000\nSomething came up, and Burgh\nisn't here right now.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity3_Text_ClydeOhHelloIris, 0, 0, 0
    MessageWindowCloseAll
    // "Iris: Hmm...[f000]븁\u0000\nIsn't Burgh always vanishing, though?[f000]븁\u0000\nHe always says he's got artist's block\nand just goes wandering out of the Gym.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity3_Text_IrisHmmIsntBurgh, 251, 0, 0
    // "Hi there! Who are you?[f000]븁\u0000\n...[f000]븁\u0000\nLooking for Team Plasma?[f000]븁\u0000\nBut Team Plasma disbanded\ntwo years ago![f000]븁\u0000\nI guess that doesn't matter!\nYou're having problems,[f000]븀\u0000\nso I'll help you out![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity3_Text_HiThereWhoLooking, 251, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 251, CasteliaCity3_Movement_GymGuideBurghMissing_Npc251_1
    ActorCommandWait
    // "Hmm... Now where would\nsuspicious people go to hide?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity3_Text_HmmNowWhereWould, 251, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 251, CasteliaCity3_Movement_GymGuideBurghMissing_Npc0_1
    ActorCommandWait
    // "That's it!\nThat might be where they are![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity3_Text_ThatsMightWhereThey, 251, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 251, CasteliaCity3_Movement_GymGuideBurghMissing_Npc251_2
    VMSleep 6
    ActorCommandExec 0, CasteliaCity3_Movement_GymGuideBurghMissing_Npc251_1
    ActorCommandExec 255, CasteliaCity3_Movement_GymGuideBurghMissing_Npc251_1
    ActorCommandWait
    ActorDelete 251
    ActorCommandExec 0, CasteliaCity3_Movement_GymGuideBurghMissing_Npc0_2
    ActorCommandExec 255, CasteliaCity3_Movement_GymGuideBurghMissing_Player_2
    ActorCommandWait
    // "Clyde: Good grief...\nBurgh and Iris are so similar.[f000]븁\u0000\nIt looks like she went around the corner,\ntoward the Pokémon Center.[f000]븁\u0000\nDo you know where the Pokémon Center is?[f000]븁\u0000\nIf you keep following the street\nthat goes around Castelia City,[f000]븀\u0000\nit's right there!"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity3_Text_ClydeGoodGriefBurgh, 0, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    EvCameraMoveToDefault 40
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    WorkSetConst EVENT_WORK_CASTELIA_CITY_IRIS_HURRY_STATE, 1
    FlagReset EVENT_FLAG_CASTELIA_CITY_HIDE_IRIS_PASSERBY
    VMJump L_0164

L_0150:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Clyde: Good grief...\nBurgh and Iris are so similar.[f000]븁\u0000\nIt looks like she went around the corner,\ntoward the Pokémon Center.[f000]븁\u0000\nDo you know where the Pokémon Center is?[f000]븁\u0000\nIf you keep following the street\nthat goes around Castelia City,[f000]븀\u0000\nit's right there!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity3_Text_ClydeGoodGriefBurgh, 0, 0
    LastKeyWait
    ActorMessageClose

L_0164:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity3_Npc_VeteranM:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "When it comes to loving my Pokémon,\nI won't lose to anybody![f000]븁\u0000\nI hope that gets through\nto my Pokémon..."
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity3_Text_WhenComesLovingPokemon, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity3_Npc_AceTrainerF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I've got plenty of Potions!\nWith them, I'll bet I can[f000]븀\u0000\nbeat the Gym Leader!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity3_Text_IveGotPlentyPotions, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity3_Npc_ClerkM:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Wanting to become stronger\nas a Pokémon Trainer is good![f000]븁\u0000\nYou can have a good time playing with\nPokémon or put them to work instead!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity3_Text_WantingBecomeStrongerPokemon, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity3_Npc_ClerkMIfOnly:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "If I only had five Badges,\nI could buy Ultra Balls..."
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity3_Text_IfOnlyHadFive, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity3_Npc_ClerkF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "My little Palpitoad\nis utterly charming![f000]븁\u0000\nWhen I come home tired,\nit makes me feel better!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity3_Text_LittlePalpitoadUtterlyCharming, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity3_Sign_PokemonGym:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Castelia City Pokémon Gym\nLeader: Burgh[f000]븀\u0000\nPremier Insect Artist"
    MessagePlaceSign CasteliaCity3_Text_CasteliaCityPokemonGym, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity3_Movement_GymGuideBurghMissing_Player_1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    Move MOVEMENT_WAIT_16F, 1
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

CasteliaCity3_Movement_GymGuideBurghMissing_Npc251_2:
    Move MOVEMENT_WALK_DOWN_4F, 8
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
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

CasteliaCity3_Movement_GymGuideBurghMissing_Npc251_1:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

CasteliaCity3_Movement_GymGuideBurghMissing_Npc0_2:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

CasteliaCity3_Movement_GymGuideBurghMissing_Player_2:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

CasteliaCity3_Movement_GymGuideBurghMissing_Npc0_1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd
