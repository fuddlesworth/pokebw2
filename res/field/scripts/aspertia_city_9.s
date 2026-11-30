#include "asm/field_script.inc"
#include "text/script/aspertia_city_9.h"

    ScriptEntry AspertiaCity9_Npc_Youngster
    ScriptEntry AspertiaCity9_Npc_YoungsterNormalType
    ScriptEntry AspertiaCity9_Npc_BackersF
    ScriptEntry AspertiaCity9_Npc_SchoolKidMChat
    ScriptEntry AspertiaCity9_Bg_BlackboardStatus
    ScriptEntry AspertiaCity9_Npc_SchoolKidF
    ScriptEntry AspertiaCity9_Bg_GymSign
    ScriptEntry AspertiaCity9_Npc_GymGuide
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0

AspertiaCity9_Npc_SchoolKidMChat:
    ActorsPauseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    VMStackPush 0x8002
    VMStackPush 0x8003
    VMStackPush 0x8004
    VMStackPush 0x8005
    VMStackPush 0x8006
    WorkSet 0x8000, 58
    WorkSet 0x8001, 1
    WorkSet 0x8002, 269
    WorkSet 0x8003, 1
    WorkSet 0x8004, 2
    WorkSet 0x8005, 2
    RTGetTextFile 0x8006
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpaceFlag)
    VMStackPop 0x8006
    VMStackPop 0x8005
    VMStackPop 0x8004
    VMStackPop 0x8003
    VMStackPop 0x8002
    VMStackPop 0x8001
    VMStackPop 0x8000
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AspertiaCity9_Npc_BackersF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I asked Alder from Floccesy Town\nto teach here.[f000]븁\u0000\nHe declined, saying it was the\nera of young people now."
    ParentActorMessage MSGFILE_SCRIPT, AspertiaCity9_Text_AskedAlderFromFloccesy, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AspertiaCity9_Npc_SchoolKidF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "There's a technique that enables you\nto cancel evolution![f000]븁\u0000\nHere, I'll read the textbook to you.[f000]븁\u0000\n“You can surprise a Pokémon and stop\nits evolution by pressing the B Button[f000]븀\u0000\nwhen a Pokémon is evolving.\""
    ParentActorMessage MSGFILE_SCRIPT, AspertiaCity9_Text_TheresTechniqueEnablesCancel, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AspertiaCity9_Bg_GymSign:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    TrainerCardHasBadge 0x8008, 0
    VMStackPush 0x8008
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0108
    // "Aspertia Pokémon Gym[f000]븁\u0000\nGym Leader: Cheren\nCertified Trainers:"
    InfoMessage AspertiaCity9_Text_AspertiaPokemonGymGym, 2
    VMJump L_012B

L_0108:
    VMStackPush EVENT_WORK_ROUTE_20_CHEREN_HIKER_STATE
    VMStackPushConst 3
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_0126
    // "Aspertia Pokémon Gym[f000]븁\u0000\nGym Leader: Cheren\nCertified Trainers:[f000]븀\u0000\n[f000]Ā\u0001\u0000, [f000]Ā\u0001\u0001"
    InfoMessage AspertiaCity9_Text_AspertiaPokemonGymGym_3, 2
    VMJump L_012B

L_0126:
    // "Aspertia Pokémon Gym[f000]븁\u0000\nGym Leader: Cheren\nCertified Trainers:[f000]븀\u0000\n[f000]Ā\u0001\u0000"
    InfoMessage AspertiaCity9_Text_AspertiaPokemonGymGym_2, 2

L_012B:
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AspertiaCity9_Npc_Youngster:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "You know how you can have\nyour Pokémon hold items?[f000]븁\u0000\nWell, it seems like they don't know\nhow to use items made by people,[f000]븀\u0000\nlike Potions."
    ParentActorMessage MSGFILE_SCRIPT, AspertiaCity9_Text_KnowHowCanHave, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AspertiaCity9_Npc_YoungsterNormalType:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Normal-type Pokémon are weak\nto Fighting-type Pokémon.[f000]븁\u0000\nBut the only Pokémon around here like\nthat are the Riolu in Floccesy Ranch...[f000]븁\u0000\nIf you're going to battle with a Fire-,\nWater-, or Grass-type Pokémon,[f000]븀\u0000\nit'll be a simple test of strength!"
    ParentActorMessage MSGFILE_SCRIPT, AspertiaCity9_Text_NormalTypePokemonWeak, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AspertiaCity9_Npc_GymGuide:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The Gym Leader is in the middle\nof a heated battle right now!"
    ParentActorMessage MSGFILE_SCRIPT, AspertiaCity9_Text_GymLeaderMiddleHeated, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AspertiaCity9_Bg_BlackboardStatus:
    ActorsPauseAll
    WorkSetConst 0x8023, 0
    SEPlay SEQ_SE_MESSAGE
    // "The blackboard explains Pokémon\nstatus changes in battle.[f000]븁\u0000"
    SystemMessage AspertiaCity9_Text_BlackboardExplainsPokemonStatus, 2

L_019B:
    VMStackPush 0x8023
    VMStackPushConst 5
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_0296
    // "What do you want to read about?"
    SystemMessage AspertiaCity9_Text_WhatWantReadAbout, 2
    ListMenuAnchorTopRight 31, 1, 0, 1, 32803
    ListMenuAdd 13, 65535, 0
    ListMenuAdd 14, 65535, 1
    ListMenuAdd 15, 65535, 2
    ListMenuAdd 16, 65535, 3
    ListMenuAdd 17, 65535, 4
    ListMenuAdd 18, 65535, 5
    ListMenuShow
    VMStackPush 0x8023
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_020E
    // "If poisoned, a Pokémon steadily loses HP\nwhen battling.[f000]븁\u0000\nThe poison lingers after the battle.\nTo cure it, use an Antidote.[f000]븁\u0000"
    SystemMessage AspertiaCity9_Text_IfPoisonedPokemonSteadily, 2
    VMJump L_0290

L_020E:
    VMStackPush 0x8023
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_022D
    // "Paralysis reduces the Speed stat\nand may prevent movement.[f000]븁\u0000\nIt remains after battle, so use a\nParlyz Heal.[f000]븁\u0000"
    SystemMessage AspertiaCity9_Text_ParalysisReducesSpeedStat, 2
    VMJump L_0290

L_022D:
    VMStackPush 0x8023
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_024C
    // "If a Pokémon falls asleep, it will be\nunable to attack.[f000]븁\u0000\nThe Pokémon may wake up on its own,\nbut if a battle ends while it is[f000]븀\u0000\nsleeping, it will stay asleep.[f000]븁\u0000\nWake it up using an Awakening.[f000]븁\u0000"
    SystemMessage AspertiaCity9_Text_IfPokemonFallsAsleep, 2
    VMJump L_0290

L_024C:
    VMStackPush 0x8023
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_026B
    // "A burn reduces the Attack stat and\nsteadily reduces the victim's HP.[f000]븁\u0000\nA burn lingers after battle.\nCure a burn using a Burn Heal.[f000]븁\u0000"
    SystemMessage AspertiaCity9_Text_BurnReducesAttackStat, 2
    VMJump L_0290

L_026B:
    VMStackPush 0x8023
    VMStackPushConst 4
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_028A
    // "If a Pokémon is frozen, it becomes\ncompletely helpless.[f000]븁\u0000\nThe Pokémon may thaw out on its own,\nbut if a battle ends while it is[f000]븀\u0000\nfrozen, it will stay frozen.[f000]븁\u0000\nThaw it out using an Ice Heal.[f000]븁\u0000"
    SystemMessage AspertiaCity9_Text_IfPokemonFrozenBecomes, 2
    VMJump L_0290

L_028A:
    WorkSetConst 0x8023, 5

L_0290:
    VMJump L_019B

L_0296:
    SystemMessageClose
    WorkSetConst 0x8023, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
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
