#include "asm/field_script.inc"
#include "text/script/nuvema_town_lab.h"

    ScriptEntry NuvemaTownLab_Bg_Photo
    ScriptEntry NuvemaTownLab_Bg_AdventureRule1
    ScriptEntry NuvemaTownLab_Bg_AdventureRule2
    ScriptEntry NuvemaTownLab_Bg_Books
    ScriptEntry NuvemaTownLab_Bg_ResearchMaterials
    ScriptEntry NuvemaTownLab_Npc_JuniperPermit
    ScriptEntry NuvemaTownLab_Npc_CedricSuperRod
    ScriptEntry NuvemaTownLab_Npc_PokemonCry
    ScriptEntry NuvemaTownLab_Npc_PokemonCry_2
    ScriptEntry NuvemaTownLab_Init_Setup
    ScriptEntriesEnd

NuvemaTownLab_Init_Setup:
    HollowRivalSetValue 0, 0
    VMHalt

NuvemaTownLab_Bg_Photo:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Father and daughter...[f000]븁\u0000\nIt's a picture of the two\nProfessor Junipers."
    InfoMessage NuvemaTownLab_Text_FatherDaughterItsPicture, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NuvemaTownLab_Bg_AdventureRule1:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Adventure Rule No. 1\nThe X Button opens the menu."
    InfoMessage NuvemaTownLab_Text_AdventureRuleNo1, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NuvemaTownLab_Bg_AdventureRule2:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Adventure Rule No. 2\nRecord your progress with SAVE."
    InfoMessage NuvemaTownLab_Text_AdventureRuleNo2, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NuvemaTownLab_Bg_Books:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "There are lots of books about Pokémon!"
    InfoMessage NuvemaTownLab_Text_ThereLotsBooksAbout, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NuvemaTownLab_Bg_ResearchMaterials:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "There are lots of materials and\nresearch reports about Pokémon!"
    InfoMessage NuvemaTownLab_Text_ThereLotsMaterialsResearch, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NuvemaTownLab_Npc_JuniperPermit:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPushFlag EVENT_FLAG_NUVEMA_TOWN_LAB_RECEIVED_JUNIPER_PERMIT
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0101
    // "Professor Juniper: Why, hello!\nThanks for coming clear out here![f000]븁\u0000\nIt's surprising how far Nuvema Town is\nfrom Aspertia City, don't you agree?[f000]븁\u0000\nDid you take Skyarrow Bridge and\nencounter a lot of Pokémon?[f000]븁\u0000\nOn that note...[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, NuvemaTownLab_Text_ProfessorJuniperWhyHello, 0, 0
    RTCallGlobal SCRIPT_ID(PokedexRating_Global_ProfessorEvaluation)
    ItemCheckAmount ITEM_PERMIT, 1, 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00F7
    ActorCommandExec 1, NuvemaTownLab_Movement_JuniperPermit_Npc1
    ActorCommandWait
    // "I have something I'd be delighted to\ngive you if you meet every Pokémon[f000]븀\u0000\nregistered in the Unova Pokédex![f000]븁\u0000\nCheck every corner of the Unova region\nfor Pokémon! Do your best!"
    ParentActorMessage MSGFILE_SCRIPT, NuvemaTownLab_Text_HaveSomethingIdDelighted, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_00F7:
    FlagSet EVENT_FLAG_NUVEMA_TOWN_LAB_RECEIVED_JUNIPER_PERMIT
    VMJump L_010F

L_0101:
    // "Professor Juniper: Hi there!\nHow have you been doing lately?[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, NuvemaTownLab_Text_ProfessorJuniperHiThere, 0, 0
    RTCallGlobal SCRIPT_ID(PokedexRating_Global_ProfessorEvaluation)

L_010F:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NuvemaTownLab_Npc_CedricSuperRod:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    WordSetPlayerName 0
    VMStackPushFlag EVENT_FLAG_NUVEMA_TOWN_LAB_RECEIVED_SUPER_ROD
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_014B
    // "Cedric: Hey, [f000]Ā\u0001\u0000!\nAre you meeting lots of Pokémon?[f000]븁\u0000\nThere really are lots of Pokémon in the\nUnova region and the rest of the world![f000]븁\u0000\nI made the Habitat List\nso people would know that![f000]븁\u0000\nI'll bet you're here because...[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, NuvemaTownLab_Text_CedricHeyMeetingLots, 0, 0
    RTCallGlobal SCRIPT_ID(PokedexRating_Global_CaughtGift)
    FlagSet EVENT_FLAG_NUVEMA_TOWN_LAB_RECEIVED_SUPER_ROD
    VMJump L_0159

L_014B:
    // "Cedric: Hey, [f000]Ā\u0001\u0000![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, NuvemaTownLab_Text_CedricHey, 0, 0
    RTCallGlobal SCRIPT_ID(PokedexRating_Global_CaughtGift)

L_0159:
    VMStackPushFlag EVENT_FLAG_RECEIVED_SUPER_ROD
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01B8
    ActorCommandExec 0, NuvemaTownLab_Movement_JuniperPermit_Npc1
    ActorCommandWait
    // "Oh, that's right! I completely forgot\nto give this to you in Aspertia![f000]븁\u0000\nHere, this is the Super Rod![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, NuvemaTownLab_Text_OhThatsRightCompletely, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 447
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    // "With this Super Rod, you can even catch\nPokémon who live underwater![f000]븁\u0000\nHere, I'll read you the directions.[f000]븁\u0000\nFirst...\nFace the water and cast![f000]븁\u0000\nSecond...\nCon-cen-trate![f000]븁\u0000\nWhen a Pokémon bites, you'll see a “!\"\nThat means start reeling in![f000]븁\u0000\nSo cool!"
    ParentActorMessage MSGFILE_SCRIPT, NuvemaTownLab_Text_SuperRodCanEven, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_RECEIVED_SUPER_ROD
    MedalDiscover 23

L_01B8:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NuvemaTownLab_Npc_PokemonCry:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 505, 0
    // "Skreet! Skreet!"
    ParentActorMessage MSGFILE_SCRIPT, NuvemaTownLab_Text_SkreetSkreet, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NuvemaTownLab_Npc_PokemonCry_2:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 573, 0
    // "Pfoooh!"
    ParentActorMessage MSGFILE_SCRIPT, NuvemaTownLab_Text_Pfoooh, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

NuvemaTownLab_Movement_JuniperPermit_Npc1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
