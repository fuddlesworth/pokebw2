#include "asm/field_script.inc"
#include "text/script/castelia_city_15.h"

    ScriptEntry CasteliaCity15_Sign_BattleCompany
    ScriptEntry CasteliaCity15_Event_BurghSignature
    ScriptEntry CasteliaCity15_Npc_AttendantElevator
    ScriptEntry CasteliaCity15_Npc_ClerkM
    ScriptEntry CasteliaCity15_Npc_AceTrainerStarter
    ScriptEntry CasteliaCity15_Npc_JanitorBuilding
    ScriptEntry CasteliaCity15_Trigger_JanitorExpShare
    ScriptEntry CasteliaCity15_Npc_HarlequinCompany
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0

CasteliaCity15_Sign_BattleCompany:
    ActorsPauseAll
    // "This is Battle Company.\nResearch and Development of Items!"
    InfoMessage CasteliaCity15_Text_BattleCompanyResearchDevelopment, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity15_Event_BurghSignature:
    ActorsPauseAll
    // "Burgh's signature is scrawled in the\ncorner of the painting."
    InfoMessage CasteliaCity15_Text_BurghsSignatureScrawledCorner, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity15_Npc_AttendantElevator:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Welcome![f000]븁\u0000\nIf you use the elevator, please use the\nbuttons on the door or next to the door."
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity15_Text_WelcomeIfUseElevator, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity15_Npc_ClerkM:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Every morning, my Pokémon wakes me\nwith Uproar, so I always look like[f000]븀\u0000\na wreck.[f000]븁\u0000\nBut I appreciate its good intentions.\nI'll work my hardest to provide for it[f000]븀\u0000\ntoday, as always."
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity15_Text_EveryMorningPokemonWakes, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity15_Npc_AceTrainerStarter:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPushFlag EVENT_FLAG_CASTELIA_CITY_15_RECEIVED_STARTER_FROM_ACE_TRAINER
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02E9
    // "That thing you have is a Pokédex,\nisn't it?[f000]븁\u0000\nWow! Coooooool! You collect Pokémon!\nOK! I'll help you.[f000]븁\u0000\nWhich Pokémon did you choose at the\nbeginning of your journey?"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity15_Text_ThingHavePokedexIsnt, 2, 2, 0
    WorkSetConst 0x8024, 0

L_00C7:
    VMStackPush 0x8024
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02E3
    ListMenuAnchorTopRight 31, 5, 0, 1, 32803
    ListMenuAdd 11, 65535, 0
    ListMenuAdd 12, 65535, 1
    ListMenuAdd 13, 65535, 2
    ListMenuAdd 14, 65535, 3
    ListMenuShow
    VMStackPush 0x8023
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_019B
    // "Do you have Snivy?"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity15_Text_HaveSnivy, 2, 2, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0189
    // "You have Snivy! Then I will give you this![f000]븁\u0000\nWhen you have your Pokémon hold it, it\ncan raise the power of Grass-type moves![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity15_Text_HaveSnivyThenWill, 2, 2, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 239
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    FlagSet EVENT_FLAG_CASTELIA_CITY_15_RECEIVED_STARTER_FROM_ACE_TRAINER
    // "A lot of items have effects when Pokémon\nhold them, so be on the lookout for[f000]븀\u0000\nthese items![f000]븁\u0000\nWell, work hard to fill up your Pokédex!\nGood luck!"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity15_Text_LotItemsHaveEffects, 2, 2, 0
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst 0x8024, 1
    VMJump L_0195

L_0189:
    // "Then, what is the Pokémon you chose\nat the beginning of your journey?"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity15_Text_ThenWhatPokemonChose, 2, 2, 0

L_0195:
    VMJump L_02DD

L_019B:
    VMStackPush 0x8023
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0231
    // "Do you have Oshawott?"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity15_Text_HaveOshawott, 2, 2, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_021F
    // "You have Oshawott! Then I will give\nyou this![f000]븁\u0000\nWhen you have your Pokémon hold it, it\ncan raise the power of Water-type moves![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity15_Text_HaveOshawottThenWill, 2, 2, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 243
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    FlagSet EVENT_FLAG_CASTELIA_CITY_15_RECEIVED_STARTER_FROM_ACE_TRAINER
    // "A lot of items have effects when Pokémon\nhold them, so be on the lookout for[f000]븀\u0000\nthese items![f000]븁\u0000\nWell, work hard to fill up your Pokédex!\nGood luck!"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity15_Text_LotItemsHaveEffects, 2, 2, 0
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst 0x8024, 1
    VMJump L_022B

L_021F:
    // "Then, what is the Pokémon you chose\nat the beginning of your journey?"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity15_Text_ThenWhatPokemonChose, 2, 2, 0

L_022B:
    VMJump L_02DD

L_0231:
    VMStackPush 0x8023
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02C7
    // "Do you have Tepig?"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity15_Text_HaveTepig, 2, 2, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02B5
    // "You have Tepig! Then I will give you this![f000]븁\u0000\nWhen you have your Pokémon hold it, it\ncan raise the power of Fire-type moves![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity15_Text_HaveTepigThenWill, 2, 2, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 249
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    FlagSet EVENT_FLAG_CASTELIA_CITY_15_RECEIVED_STARTER_FROM_ACE_TRAINER
    // "A lot of items have effects when Pokémon\nhold them, so be on the lookout for[f000]븀\u0000\nthese items![f000]븁\u0000\nWell, work hard to fill up your Pokédex!\nGood luck!"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity15_Text_LotItemsHaveEffects, 2, 2, 0
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst 0x8024, 1
    VMJump L_02C1

L_02B5:
    // "Then, what is the Pokémon you chose\nat the beginning of your journey?"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity15_Text_ThenWhatPokemonChose, 2, 2, 0

L_02C1:
    VMJump L_02DD

L_02C7:
    // "If you want to tell me, please speak\nto me!"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity15_Text_IfWantTellPlease, 2, 2, 0
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst 0x8024, 1

L_02DD:
    VMJump L_00C7

L_02E3:
    VMJump L_02F9

L_02E9:
    // "A lot of items have effects when Pokémon\nhold them, so be on the lookout for[f000]븀\u0000\nthese items![f000]븁\u0000\nWell, work hard to fill up your Pokédex!\nGood luck!"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity15_Text_LotItemsHaveEffects, 2, 2, 0
    LastKeyWait
    MessageWindowCloseAll

L_02F9:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity15_Npc_JanitorBuilding:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I am a janitorial man. ♪\nI make everything spick and span. ♪[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity15_Text_AmJanitorialManMake, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity15_Trigger_JanitorExpShare:
    ActorsPauseAll
    ActorCommandExec 3, CasteliaCity15_Movement_JanitorExpShare_Janitor_1
    ActorCommandWait
    PlayerGetGPosition 0x8021, 0x8022
    WorkSub 0x8022, 1
    ActorWalkRoute 3, 0x8021, 0x8022, 1, 8, 1
    ActorCommandWait
    ActorCommandExec 3, CasteliaCity15_Movement_JanitorExpShare_Janitor_2
    ActorCommandWait
    // "People who work in this building have\nPokémon battles, not opinion battles.[f000]븁\u0000\nYou appear to be strong, but if you go\nupstairs, please be extra careful.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity15_Text_PeopleWhoWorkBuilding, 3, 0, 0
    // "Oh, yes! If you'd like, you should\nhave your Pokémon hold this![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity15_Text_OhYesIfYoud, 3, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 216
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    // "That's the Exp. Share![f000]븁\u0000\nA Pokémon holding an Exp. Share gets\nsome of the Exp. Points from every[f000]븀\u0000\nbattle, even if it's not involved.[f000]븁\u0000\nIt may be useful for\nraising weak Pokémon![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity15_Text_ThatsExpSharePokemon, 3, 0, 0
    // "I am a janitorial man. ♪\nI make everything spick and span. ♪[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity15_Text_AmJanitorialManMake, 3, 0, 0
    MessageWindowCloseAll
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9777, 0, 0xecba0, 0x78000, 0, 0x59000, 30
    ActorWalkRoute 3, 7, 2, 1, 8, 1
    EvCameraWait
    ActorCommandWait
    VMStackPush 0x8021
    VMStackPushConst 7
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_03EC
    ActorCommandExec 3, CasteliaCity15_Movement_JanitorExpShare_Janitor_3
    ActorCommandWait

L_03EC:
    VMSleep 12
    SEPlay SEQ_SE_FLD_87
    SEWait
    WorkSetConst 0x8025, 0
    BMCreateHandleByGPosition 0x8025, 1, 7, 1
    BMHndAudioVisualAnimPlay 0x8025, 0
    BMHndAnimWait 0x8025
    ActorCommandExec 3, CasteliaCity15_Movement_JanitorExpShare_Janitor_4
    ActorCommandWait
    BMHndAudioVisualAnimPlay 0x8025, 1
    BMHndAnimWait 0x8025
    BMReleaseHandle 0x8025
    ActorDelete 3
    EvCameraReturn 30
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    FlagSet EVENT_FLAG_CASTELIA_CITY_15_HIDE_JANITOR_BUILDING
    WorkSetConst EVENT_WORK_CASTELIA_CITY_15_JANITOR_EXP_SHARE_STATE, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

CasteliaCity15_Movement_JanitorExpShare_Janitor_4:
    Move MOVEMENT_WALK_UP_8F, 2
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd

CasteliaCity15_Movement_JanitorExpShare_Janitor_3:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

CasteliaCity15_Movement_JanitorExpShare_Janitor_2:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

CasteliaCity15_Movement_JanitorExpShare_Janitor_1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

CasteliaCity15_Npc_HarlequinCompany:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush EVENT_WORK_CASTELIA_CITY_WELCOME_STATE
    VMStackPushConst 6
    VMStackCmp CMP_NE
    VMStackPushFlag EVENT_FLAG_FOUND_HARLEQUIN_CASTELIA_CITY_15_COMPANY
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_04DB
    SEPlay SEQ_SE_FLD_41
    // "I'm from the Castelia Harlequin Hunt![f000]븁\u0000\nYou found the Battle Company\nHarlequin! All riiight!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity15_Text_ImFromCasteliaHarlequin, 0, 0
    FlagSet EVENT_FLAG_FOUND_HARLEQUIN_CASTELIA_CITY_15_COMPANY
    WorkAdd EVENT_WORK_CASTELIA_CITY_WELCOME_STATE, 1
    SEWait
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_04E9

L_04DB:
    // "Battle Company develops many\ndifferent items for Pokémon and Trainers!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity15_Text_BattleCompanyDevelopsMany, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_04E9:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
