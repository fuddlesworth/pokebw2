#include "asm/field_script.inc"
#include "text/script/castelia_city_4.h"

    ScriptEntry CasteliaCity4_Sign_Route4
    ScriptEntry CasteliaCity4_Init_RushLoad
    ScriptEntry CasteliaCity4_Init_RushEnter
    ScriptEntry CasteliaCity4_Npc_ClerkM
    ScriptEntry CasteliaCity4_Npc_AceTrainerPokemon
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0

CasteliaCity4_Init_RushLoad:
    WorkSetConst EVENT_WORK_CASTELIA_CITY_28_FRISK_UPSTAIRS_STATE, 0
    CasteliaRushInit
    VMHalt

CasteliaCity4_Init_RushEnter:
    CasteliaRushInit
    VMHalt
    .balign 4, 0
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

CasteliaCity4_Sign_Route4:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Route 4 Ahead"
    MessagePlaceSign CasteliaCity4_Text_Route4Ahead, 3
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity4_Npc_ClerkM:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Nimbasa City has\nthe Pokémon Musical.[f000]븁\u0000\nI've tried it several times.\nSigh. It never seems to go well.[f000]븁\u0000\nBut I'll keep trying until I get\nthe perfect Props for my Pokémon!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity4_Text_NimbasaCityHasPokemon, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity4_Npc_AceTrainerPokemon:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Trainers and Pokémon make\nan amazing combination![f000]븁\u0000\nThey were responsible for\nexcavating the ruins on Route 4!"
    // "Trainers and Pokémon make\nan amazing combination![f000]븁\u0000\nThey were responsible for the row of\nbrand-new buildings on Route 4!"
    ActorMessageVersioned 1024, CasteliaCity4_Text_TrainersPokemonMakeAmazing, CasteliaCity4_Text_TrainersPokemonMakeAmazing_2, 1, 0, 0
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
