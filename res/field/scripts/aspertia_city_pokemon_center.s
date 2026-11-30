#include "asm/field_script.inc"
#include "text/script/aspertia_city_pokemon_center.h"

// Script plugin 13, from the zones that use this file

    ScriptEntry AspertiaCityPokemonCenter_Npc_NurseCounterRight
    ScriptEntry AspertiaCityPokemonCenter_Npc_NurseCounterLeft
    ScriptEntry AspertiaCityPokemonCenter_Event_BiancaTutorial
    ScriptEntry AspertiaCityPokemonCenter_Npc_PersonNature
    ScriptEntry AspertiaCityPokemonCenter_Npc_PersonGift
    ScriptEntry AspertiaCityPokemonCenter_Init_PlaceActors
    ScriptEntriesEnd

AspertiaCityPokemonCenter_Init_PlaceActors:
    VMStackPush EVENT_WORK_ASPERTIA_CITY_BIANCA_INTRO_STATE
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_POKEMON_CENTER_HIDE_BREEDER
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0049
    ActorSetGPosition 11, 1, 0, 12, 1

L_0049:
    VMHalt

AspertiaCityPokemonCenter_Event_BiancaTutorial:
    ActorsPauseAll
    // "Bianca: OK! I'll show you around\nthe Pokémon Center![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, AspertiaCityPokemonCenter_Text_BiancaOkIllShow, 8, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 255, 7, 12, 1, 8, 0
    ActorCommandExec 8, AspertiaCityPokemonCenter_Movement_BiancaTutorial_Npc8_1
    ActorCommandWait
    ActorCommandExec 8, AspertiaCityPokemonCenter_Movement_BiancaTutorial_Npc8_2
    ActorCommandWait
    // "The Pokémon Center heals\nPokémon for free![f000]븁\u0000\nYou should bring your Pokémon here\nanytime they are weak.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, AspertiaCityPokemonCenter_Text_PokemonCenterHealsPokemon, 8, 0, 0
    MessageWindowCloseAll
    // "I'll heal your Pokémon.\nHand me your Poké Ball for a sec![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, AspertiaCityPokemonCenter_Text_IllHealPokemonHand, 6, 0, 0
    MessageWindowCloseAll
    PlayerSetSpecialSequence 64
    ActorCommandExec 255, AspertiaCityPokemonCenter_Movement_BiancaTutorial_Player_1
    ActorCommandWait
    PlayerSetSpecialSequence 8
    ActorCommandExec 255, AspertiaCityPokemonCenter_Movement_BiancaTutorial_Player_2
    ActorCommandWait
    VMCall L_0378
    PokemonPartyRecoverAll
    RecordAdd 11, 1
    PlayerSetSpecialSequence 64
    ActorCommandExec 255, AspertiaCityPokemonCenter_Movement_BiancaTutorial_Player_3
    ActorCommandWait
    PlayerSetSpecialSequence 8
    ActorCommandExec 8, AspertiaCityPokemonCenter_Movement_BiancaTutorial_Npc8_3
    VMSleep 8
    ActorCommandExec 255, AspertiaCityPokemonCenter_Movement_BiancaTutorial_Npc8_3
    ActorCommandWait
    // "Next, I'll explain the PC![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, AspertiaCityPokemonCenter_Text_NextIllExplainPc, 8, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 255, 4, 12, 1, 8, 0
    ActorCommandExec 8, AspertiaCityPokemonCenter_Movement_BiancaTutorial_Npc8_4
    ActorCommandWait
    ActorCommandExec 255, AspertiaCityPokemonCenter_Movement_BiancaTutorial_Npc8_2
    ActorCommandExec 8, AspertiaCityPokemonCenter_Movement_BiancaTutorial_Npc8_2
    ActorCommandWait
    // "This square thing is a PC!\nAny Trainer is free to use it![f000]븁\u0000\nYou can deposit Pokémon in it.[f000]븁\u0000\nAlso, you can withdraw\nPokémon from it![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, AspertiaCityPokemonCenter_Text_SquareThingPcAny, 8, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 8, AspertiaCityPokemonCenter_Movement_BiancaTutorial_Npc8_5
    ActorCommandExec 255, AspertiaCityPokemonCenter_Movement_BiancaTutorial_Npc8_5
    ActorCommandWait
    // "The next thing is over here![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, AspertiaCityPokemonCenter_Text_NextThingOverHere, 8, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 8, 4, 13, 1, 8, 1
    ActorCommandWait
    ActorCommandExec 8, AspertiaCityPokemonCenter_Movement_BiancaTutorial_Npc8_2
    ActorCommandExec 255, AspertiaCityPokemonCenter_Movement_BiancaTutorial_Player_4
    ActorCommandWait
    ActorCommandExec 8, AspertiaCityPokemonCenter_Movement_BiancaTutorial_Npc8_6
    ActorCommandExec 255, AspertiaCityPokemonCenter_Movement_BiancaTutorial_Player_5
    ActorCommandWait
    ActorWalkRoute 8, 9, 17, 1, 8, 0
    VMSleep 4
    ActorWalkRoute 255, 9, 16, 1, 8, 0
    ActorCommandWait
    ActorCommandExec 255, AspertiaCityPokemonCenter_Movement_BiancaTutorial_Player_6
    ActorCommandExec 8, AspertiaCityPokemonCenter_Movement_BiancaTutorial_Player_6
    ActorCommandWait
    // "This is the Poké Mart![f000]븁\u0000\nHere you can buy and\nsell many different items![f000]븁\u0000\nThe Poké Balls you use\nto catch Pokémon can also[f000]븀\u0000\nbe bought at the Poké Mart![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, AspertiaCityPokemonCenter_Text_PokeMartHereCan, 8, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 8, AspertiaCityPokemonCenter_Movement_BiancaTutorial_Npc8_2
    ActorCommandExec 255, AspertiaCityPokemonCenter_Movement_BiancaTutorial_Npc8_5
    ActorCommandWait
    WordSetPlayerName 0
    // "Here, [f000]Ā\u0001\u0000,\nI'll give you some Poké Balls![f000]븁\u0000"
    // "Here, [f000]Ā\u0001\u0000,\nI'll give you some Poké Balls![f000]븁\u0000"
    ActorMessageGendered 1024, AspertiaCityPokemonCenter_Text_HereIllGiveSome, AspertiaCityPokemonCenter_Text_HereIllGiveSome_2, 8, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 4
    WorkSet 0x8001, 10
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    // "Bianca: Next up![f000]븁\u0000\nI'll show you how\nto use those Poké Balls![f000]븀\u0000\nFollow me![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, AspertiaCityPokemonCenter_Text_BiancaNextUpIll, 8, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 8, AspertiaCityPokemonCenter_Movement_BiancaTutorial_Npc8_7
    ActorCommandWait
    SEPlay SEQ_SE_KAIDAN
    ActorDelete 8
    SEWait
    FlagReset EVENT_FLAG_0x097e
    BGMChangeMap
    WorkSetConst EVENT_WORK_ASPERTIA_CITY_BIANCA_INTRO_STATE, 6
    FlagSet EVENT_FLAG_ASPERTIA_CITY_POKEMON_CENTER_HIDE_BIANCA_PASSERBY
    FlagReset EVENT_FLAG_ASPERTIA_CITY_HIDE_TWINS_SISTER
    FlagReset EVENT_FLAG_ASPERTIA_CITY_HIDE_MOM_BON_VOYAGE
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AspertiaCityPokemonCenter_Movement_BiancaTutorial_Npc8_1:
    Move MOVEMENT_WALK_UP_8F, 4
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

AspertiaCityPokemonCenter_Movement_BiancaTutorial_Npc8_4:
    Move MOVEMENT_WALK_LEFT_8F, 3
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
    VMStackDiv
    VMReturn
    VMStackSub
    VMReturn
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd

AspertiaCityPokemonCenter_Movement_BiancaTutorial_Npc8_7:
    Move MOVEMENT_WALK_LEFT_8F, 2
    Move MOVEMENT_WALK_DOWN_8F, 3
    MoveEnd

AspertiaCityPokemonCenter_Npc_NurseCounterRight:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 255
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(Shop_Global_ClerkMenu)
    VMStackPop 0x8001
    VMStackPop 0x8000
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AspertiaCityPokemonCenter_Npc_NurseCounterLeft:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 21
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(Shop_Global_ClerkMenu)
    VMStackPop 0x8001
    VMStackPop 0x8000
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    Move MOVEMENT_FACE_UP, 1
    MoveEnd

AspertiaCityPokemonCenter_Movement_BiancaTutorial_Player_4:
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd
    VMHalt
    .byte 0x01
    .byte 0x00
    .byte 0xfe
    .balign 4, 0
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd

AspertiaCityPokemonCenter_Movement_BiancaTutorial_Npc8_2:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

AspertiaCityPokemonCenter_Movement_BiancaTutorial_Npc8_5:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

AspertiaCityPokemonCenter_Movement_BiancaTutorial_Npc8_3:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

AspertiaCityPokemonCenter_Movement_BiancaTutorial_Player_6:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

AspertiaCityPokemonCenter_Movement_BiancaTutorial_Player_5:
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

AspertiaCityPokemonCenter_Movement_BiancaTutorial_Npc8_6:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd
    VMStackMul
    VMNop2
    PokemonPartyGetSpecies 0, 75
    VMNop2
    PokemonPartyGetSpecies 0, 100
    DebugPrint 4
    VMNop
    ActorCommandWait
    VMReturn
    Move MOVEMENT_STAY_WALK_32F_40F, 1
    Move MOVEMENT_WAIT_15F, 1
    MoveEnd

AspertiaCityPokemonCenter_Movement_BiancaTutorial_Player_1:
    Move MOVEMENT_STAY_WALK_16F_41F, 1
    MoveEnd

AspertiaCityPokemonCenter_Movement_BiancaTutorial_Player_2:
    Move MOVEMENT_FACE_UP, 1
    MoveEnd

AspertiaCityPokemonCenter_Movement_BiancaTutorial_Player_3:
    Move MOVEMENT_STEP_DOWN_FACE_RIGHT_8F, 1
    MoveEnd

L_0378:
    WorkSetConst 0x8020, 0
    ActorCommandExec 6, AspertiaCityPokemonCenter_Movement_NurseCounterLeft_Npc6_1
    ActorCommandWait
    PokemonPartyGetCount 0x8020, 1
    PokecenPlayHealingSequence 0x8020
    ActorCommandExec 6, AspertiaCityPokemonCenter_Movement_NurseCounterLeft_Npc6_2
    ActorCommandWait
    VMReturn
    .byte 0x28
    .byte 0x00
    .byte 0x20
    .byte 0x80
    .balign 4, 0

AspertiaCityPokemonCenter_Movement_NurseCounterLeft_Npc6_1:
    Move MOVEMENT_FACE_UP, 1
    MoveEnd

AspertiaCityPokemonCenter_Movement_NurseCounterLeft_Npc6_2:
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

AspertiaCityPokemonCenter_Npc_PersonNature:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    PokemonPartyGetMemberByType 0x8021, 2
    PokemonPartyGetParam 0x8022, 0x8021, 112
    WordSetPlayerName 0
    WordSetPartyPokemonSpecies 1, 0x8021
    WordSetLoadNature 2, 0x8022
    // "Oh?\nYour [f000]ā\u0001\u0001...[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, AspertiaCityPokemonCenter_Text_Oh, 0, 0
    // "Its Nature is [f000]Ĉ\u0001\u0002![f000]븁\u0000\nWith a Pokémon like that by your side,\nI'm sure you'll have a fun journey!"
    ParentActorMessage MSGFILE_SCRIPT, AspertiaCityPokemonCenter_Text_ItsNaturePokemonLike, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AspertiaCityPokemonCenter_Npc_PersonGift:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "All right! Here's some advice from a\nguy who spends all of his time[f000]븀\u0000\nin Pokémon Centers![f000]븁\u0000\nWhen your Pokémon's HP goes down,\nmake sure to restore it!"
    ParentActorMessage MSGFILE_SCRIPT, AspertiaCityPokemonCenter_Text_AllRightHeresSome, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
