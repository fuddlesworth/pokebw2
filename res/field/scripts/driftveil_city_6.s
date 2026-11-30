#include "asm/field_script.inc"
#include "text/script/driftveil_city_6.h"

    ScriptEntry DriftveilCity6_Event_RoodApology
    ScriptEntry DriftveilCity6_Npc_RoodGiveZorua
    ScriptEntry DriftveilCity6_Npc_SageA
    ScriptEntry DriftveilCity6_Npc_SageB
    ScriptEntry DriftveilCity6_Npc_GruntWaitingN
    ScriptEntry DriftveilCity6_Npc_PlasmaMemberA
    ScriptEntry DriftveilCity6_Npc_Hiker
    ScriptEntry DriftveilCity6_Npc_PlasmaMemberB
    ScriptEntry DriftveilCity6_Npc_PokemonBwoaf
    ScriptEntry DriftveilCity6_Npc_PokemonSwwaaa
    ScriptEntry DriftveilCity6_Npc_PokemonScrarara
    ScriptEntry DriftveilCity6_Npc_PokemonSkreeree
    ScriptEntry DriftveilCity6_Npc_PokemonYeowwln
    ScriptEntry DriftveilCity6_Npc_RivalBattle
    ScriptEntry DriftveilCity6_Init_Setup
    ScriptEntry DriftveilCity6_Init_PokemonLeave
    ScriptEntry DriftveilCity6_Event_FadeIn
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0

DriftveilCity6_Init_Setup:
    MemoryLinkCheckFlag 0, EVENT_WORK_LOCAL_0F
    DebugPrint EVENT_WORK_LOCAL_0F
    VMStackPush EVENT_WORK_LOCAL_0F
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_DRIFTVEIL_CITY_FADE_IN_SCENE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_DRIFTVEIL_CITY_6_POKEMON_LEAVE_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_00AB
    FlagSet EVENT_FLAG_DRIFTVEIL_CITY_6_HIDE_YEOWWLN_POKEMON
    FlagSet EVENT_FLAG_DRIFTVEIL_CITY_6_HIDE_ROOD_SCENE_NPCS
    FlagSet EVENT_FLAG_DRIFTVEIL_CITY_6_HIDE_RIVAL_BATTLE
    FlagReset EVENT_FLAG_DRIFTVEIL_CITY_HIDE_PLASMA_PASSERBY
    WorkSetConst EVENT_WORK_DRIFTVEIL_CITY_6_POKEMON_LEAVE_STATE, 2

L_00AB:
    VMStackPushFlag EVENT_FLAG_0x01a1
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_0x01eb
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_00DA
    HollowRivalSetValue 1, 43
    VMJump L_0103

L_00DA:
    VMStackPushFlag EVENT_FLAG_0x01a1
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_0x01eb
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0103
    HollowRivalSetValue 1, 42

L_0103:
    VMHalt

DriftveilCity6_Init_PokemonLeave:
    ActorsPauseAll
    ActorWalkRoute 13, 7, 21, 1, 16, 1
    ActorCommandWait
    // "Kwip yip!"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity6_Text_KwipYip, 13, 0, 0
    PVPlay 571, 0
    PVWait
    MessageWaitAdvance
    MessageWindowCloseAll
    FadeOutBlack
    RTReserveScript SCRIPT_ID(DriftveilCity17_Event_GruntsConversation)
    FadeWait
    MapChangeCore ZONE_DRIFTVEIL_CITY_17, 7, 0, 18, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity6_Event_FadeIn:
    ActorsPauseAll
    FadeInBlack
    FadeWait
    WorkSetConst EVENT_WORK_DRIFTVEIL_CITY_6_POKEMON_LEAVE_STATE, 3
    WorkSetConst EVENT_WORK_DRIFTVEIL_CITY_FADE_IN_SCENE, 1
    FlagReset EVENT_FLAG_DRIFTVEIL_CITY_6_HIDE_ROOD_SCENE_NPCS
    VMStackPushFlag EVENT_FLAG_DRIFTVEIL_CITY_6_RECEIVED_ZORUA
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0176
    FlagReset EVENT_FLAG_DRIFTVEIL_CITY_6_HIDE_YEOWWLN_POKEMON

L_0176:
    VMStackPushFlag EVENT_FLAG_0x01a1
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_018D
    FlagReset EVENT_FLAG_DRIFTVEIL_CITY_6_HIDE_RIVAL_BATTLE

L_018D:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity6_Event_RoodApology:
    ActorsPauseAll
    ActorWalkRoute 255, 7, 20, 1, 8, 0
    VMSleep 16
    SEPlay SEQ_SE_KAIDAN
    ActorNew 7, 25, 0, 251, 291, 0
    SEWait
    ActorCommandWait
    ActorWalkRoute 251, 6, 20, 1, 8, 0
    ActorCommandWait
    // "Let me introduce myself again.\nMy name is Rood.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity6_Text_LetIntroduceMyselfAgain, 0, 3, 0
    MessageWindowCloseAll
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    // "[f000]Ā\u0001\u0001: You guys are all\nTeam Plasma too, right?[f000]븁\u0000\nTell me, what makes you different\nfrom the Team Plasma back there?![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity6_Text_GuysAllTeamPlasma, 251, 0, 0
    MessageWindowCloseAll
    // "Rood: More accurately, we're\nformer members of Team Plasma.[f000]븁\u0000\nBecause of the incident two years ago,\nwe started taking care of the Pokémon[f000]븀\u0000\nthat were separated from their Trainers[f000]븀\u0000\nas a way to atone for our misdeeds.[f000]븁\u0000\nAnd you are?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity6_Text_RoodMoreAccuratelyWere, 0, 3, 0
    MessageWindowCloseAll
    // "I'm [f000]Ā\u0001\u0001.\nFrom Aspertia City...[f000]븁\u0000\nFive years ago, Team Plasma--I mean\nyou--stole my little sister's Pokémon.[f000]븁\u0000\nI'm the pathetic Trainer who wasn't able\nto stop you.[f000]븁\u0000\n“Separated?\" What a joke!\nYOU were the thieves who STOLE them![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity6_Text_ImFromAspertiaCity, 251, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, DriftveilCity6_Movement_RoodApology_Npc0_1
    ActorCommandWait
    // "Rood: Is that so...\nMy sincerest apologies...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity6_Text_RoodSincerestApologies, 0, 3, 0
    MessageWindowCloseAll
    ActorCommandExec 251, DriftveilCity6_Movement_RoodApology_Npc251_1
    ActorCommandWait
    // "[f000]Ā\u0001\u0001: Just an apology?\nThat's it?![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity6_Text_JustApologyThats, 251, 0, 0
    MessageWindowCloseAll
    // "Where's my sister's Pokémon?![f000]븁\u0000\nPurrloin! WHERE'S PURRLOIN?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity6_Text_WheresSistersPokemonPurrloin, 251, 0, 1
    MessageWindowCloseAll
    // "Rood: The Pokémon you speak of\nis not in this place.[f000]븁\u0000\nI imagine it is still being\nused by Team Plasma now.[f000]븁\u0000\nJust as you say, our apologizing\ndoesn't solve anything.[f000]븁\u0000\nBut you can't move forward unless\nyou admit you were wrong and apologize...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity6_Text_RoodPokemonSpeakNot, 0, 3, 0
    MessageWindowCloseAll
    WordSetPlayerName 0
    // "[f000]Ā\u0001\u0001: Enough already![f000]븁\u0000\nApologizing isn't going to get\nmy sister's Pokémon back![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity6_Text_EnoughAlreadyApologizingIsnt, 251, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 251, DriftveilCity6_Movement_RoodApology_Npc251_2
    VMSleep 4
    ActorCommandExec 255, DriftveilCity6_Movement_RoodApology_Player_1
    ActorCommandWait
    // "[f000]Ā\u0001\u0000!\nI'm going to the Pokémon Gym![f000]븁\u0000\nI'll get stronger and crush every\nsingle member of Team Plasma![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity6_Text_ImGoingPokemonGym, 251, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 251, 6, 25, 1, 4, 0
    VMSleep 8
    ActorCommandExec 255, DriftveilCity6_Movement_RoodApology_Player_2
    ActorCommandWait
    SEPlay SEQ_SE_KAIDAN
    ActorDelete 251
    SEWait
    ActorCommandExec 0, DriftveilCity6_Movement_RoodApology_Npc0_2
    VMSleep 8
    ActorCommandExec 255, DriftveilCity6_Movement_RoodApology_Player_3
    ActorCommandWait
    // "Rood: Team Plasma made\nTrainers like him suffer...[f000]븁\u0000\nI feel terrible about it...\nHow foolish we were...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity6_Text_RoodTeamPlasmaMade, 0, 3, 0
    WordSetPlayerName 0
    // "[f000]Ā\u0001\u0000, as you can see,\nI can't do anything to thank you.[f000]븁\u0000\nActually, I have a favor to ask of you.[f000]븁\u0000\nCould you please look after this\nPokémon, Zorua?"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity6_Text_CanSeeCantAnything, 0, 3, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0310
    // "Rood: If you change your mind,\nplease come speak to me again."
    ActorMessage MSGFILE_SCRIPT, DriftveilCity6_Text_RoodIfChangeMind, 0, 3, 0
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_0316

L_0310:
    VMCall L_03A6

L_0316:
    FlagSet EVENT_FLAG_DRIFTVEIL_CITY_HIDE_GYM_WORKER_CLAY
    WorkSetConst EVENT_WORK_DRIFTVEIL_CITY_6_POKEMON_LEAVE_STATE, 1
    HollowRivalSetValue 1, 10
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity6_Npc_RoodGiveZorua:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_DRIFTVEIL_CITY_6_RECEIVED_ZORUA
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_038C
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Rood: Could you please look after this\nPokémon, Zorua?"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity6_Text_RoodCouldPleaseLook, 0, 3, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0380
    // "Rood: If you change your mind,\nplease come speak to me again."
    ActorMessage MSGFILE_SCRIPT, DriftveilCity6_Text_RoodIfChangeMind, 0, 3, 0
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_0386

L_0380:
    VMCall L_03A6

L_0386:
    VMJump L_03A0

L_038C:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "My lord N is a wonderful person\nwho has the power to understand[f000]븀\u0000\nthe hearts of Pokémon.[f000]븁\u0000\nBut still, he has much to learn about\nunderstanding the hearts of people...[f000]븁\u0000\nI hope he will develop this skill while\nhe travels with the legendary Pokémon[f000]븀\u0000\nto atone for the trouble he caused[f000]븀\u0000\nin Unova as the king of Team Plasma."
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity6_Text_LordNWonderfulPerson, 0, 0
    LastKeyWait
    ActorMessageClose

L_03A0:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_03A6:
    WorkSetConst 0x8023, 0
    PokemonPartyGetCount 0x8023, 0
    VMStackPush 0x8023
    VMStackPushConst 6
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03DB
    // "Rood: Oh! Thank you![f000]븁\u0000\n...But what's this? It seems you can't\ntake any more Pokémon with you."
    ActorMessage MSGFILE_SCRIPT, DriftveilCity6_Text_RoodOhThankBut, 0, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_0695

L_03DB:
    ActorCommandExec 0, DriftveilCity6_Movement_RoodApology_Npc251_2
    ActorCommandWait
    // "Rood: Oh! Thank you![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity6_Text_RoodOhThank, 0, 3, 0
    MessageWindowCloseAll
    PlayerGetGPosition 0x8021, 0x8022
    VMStackPush 0x8021
    VMStackPushConst 7
    VMStackCmp CMP_EQ
    VMStackPush 0x8022
    VMStackPushConst 20
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0430
    ActorWalkRoute 1, 7, 19, 1, 8, 1
    VMJump L_047B

L_0430:
    VMStackPush 0x8021
    VMStackPushConst 6
    VMStackCmp CMP_EQ
    VMStackPush 0x8022
    VMStackPushConst 18
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0467
    ActorWalkRoute 1, 6, 17, 1, 8, 1
    VMJump L_047B

L_0467:
    WorkAdd 0x8021, 1
    ActorWalkRoute 1, 0x8021, 0x8022, 1, 8, 1

L_047B:
    ActorCommandWait
    PlayerGetGPosition 0x8021, 0x8022
    VMStackPush 0x8021
    VMStackPushConst 6
    VMStackCmp CMP_EQ
    VMStackPush 0x8022
    VMStackPushConst 18
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_04B4
    ActorCommandExec 0, DriftveilCity6_Movement_RoodApology_Player_1
    VMJump L_051E

L_04B4:
    VMStackPush 0x8021
    VMStackPushConst 7
    VMStackCmp CMP_EQ
    VMStackPush 0x8022
    VMStackPushConst 17
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_04E5
    ActorCommandExec 0, DriftveilCity6_Movement_RoodApology_Player_3
    VMJump L_051E

L_04E5:
    VMStackPush 0x8021
    VMStackPushConst 7
    VMStackCmp CMP_EQ
    VMStackPush 0x8022
    VMStackPushConst 19
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0516
    ActorCommandExec 0, DriftveilCity6_Movement_RoodApology_Player_2
    VMJump L_051E

L_0516:
    ActorCommandExec 0, DriftveilCity6_Movement_RoodApology_Player_2

L_051E:
    VMStackPush 0x8021
    VMStackPushConst 7
    VMStackCmp CMP_EQ
    VMStackPush 0x8022
    VMStackPushConst 20
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_054F
    ActorCommandExec 1, DriftveilCity6_Movement_RoodApology_Player_2
    VMJump L_0598

L_054F:
    VMStackPush 0x8021
    VMStackPushConst 6
    VMStackCmp CMP_EQ
    VMStackPush 0x8022
    VMStackPushConst 18
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0588
    ActorCommandExec 1, DriftveilCity6_Movement_RoodApology_Player_2
    ActorCommandExec 255, DriftveilCity6_Movement_RoodApology_Player_3
    VMJump L_0598

L_0588:
    ActorCommandExec 1, DriftveilCity6_Movement_RoodApology_Player_1
    ActorCommandExec 255, DriftveilCity6_Movement_RoodApology_Npc251_2

L_0598:
    ActorCommandWait
    VMSleep 32
    ActorDelete 1
    PokemonPartyAddNPokemon 0x8010, 570, 25, 11, 0, 0
    WordSetPlayerName 0
    MEPlay SEQ_ME_POKEGET
    // "[f000]Ā\u0001\u0000 received Zorua!"
    SystemMessage DriftveilCity6_Text_ReceivedZorua, 0
    MEWait
    MessageWaitAdvance
    SystemMessageClose
    VMStackPush 0x8021
    VMStackPushConst 6
    VMStackCmp CMP_EQ
    VMStackPush 0x8022
    VMStackPushConst 18
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_05F4
    ActorCommandExec 255, DriftveilCity6_Movement_RoodApology_Npc251_2
    VMJump L_0650

L_05F4:
    VMStackPush 0x8021
    VMStackPushConst 7
    VMStackCmp CMP_EQ
    VMStackPush 0x8022
    VMStackPushConst 17
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0625
    ActorCommandExec 255, DriftveilCity6_Movement_RoodApology_Player_2
    VMJump L_0650

L_0625:
    VMStackPush 0x8021
    VMStackPushConst 7
    VMStackCmp CMP_EQ
    VMStackPush 0x8022
    VMStackPushConst 19
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0650
    ActorCommandExec 255, DriftveilCity6_Movement_RoodApology_Player_3

L_0650:
    ActorCommandWait
    MemoryLinkCheckFlag 0, EVENT_WORK_LOCAL_0F
    VMStackPush EVENT_WORK_LOCAL_0F
    VMStackPushConst 1
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_067D
    // "This Zorua was one of my lord N's friends,\nand it supported him.[f000]븁\u0000\nIn the Unova region, there are many\nother Pokémon that helped my lord N[f000]븀\u0000\nbesides this Zorua."
    ActorMessage MSGFILE_SCRIPT, DriftveilCity6_Text_ZoruaOneLordNs, 0, 3, 0
    VMJump L_0689

L_067D:
    // "That Zorua is one of the Pokémon\nthat my lord N relied on as a friend[f000]븀\u0000\nduring his journey."
    ActorMessage MSGFILE_SCRIPT, DriftveilCity6_Text_ZoruaOnePokemonLord, 0, 3, 0

L_0689:
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_DRIFTVEIL_CITY_6_RECEIVED_ZORUA
    FlagSet EVENT_FLAG_DRIFTVEIL_CITY_6_HIDE_YEOWWLN_POKEMON

L_0695:
    WorkSetConst 0x8023, 0
    VMReturn
    PlayerGetGPosition 0x8021, 0x8022
    SpecialPokemonAppear 1, 8, 3, 18
    SpecialPokemonWaitFrame 1
    FadeEx 12, 0, 16, 2
    FadeExWait
    ActorDelete 1
    FadeEx 12, 16, 0, 2
    FadeExWait
    SpecialPokemonWaitAnimEnd 1
    SpecialPokemonJump 1, 0x8021, 3, 0x8022, 3, 8
    VMReturn
    .balign 4, 0

DriftveilCity6_Movement_RoodApology_Npc251_1:
    Move MOVEMENT_STAY_WALK_UP_4F, 2
    MoveEnd

DriftveilCity6_Npc_SageA:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_071B
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Team Plasma is an organization\ncreated by a man named Ghetsis[f000]븀\u0000\nto help him take over the Unova region.[f000]븁\u0000\nThe one he groomed to help him\nfurther his nefarious aims was N.[f000]븁\u0000\nN was a strange boy who was\ncalled the child of the Pokémon."
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity6_Text_TeamPlasmaOrganizationCreated, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_072F

L_071B:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I wonder if N understands now.[f000]븁\u0000\nTrainers battle with Pokémon not to hurt\nthem, but so Trainers and Pokémon can[f000]븀\u0000\nunderstand one another better![f000]븁\u0000\nIt's the simplest way\nfor them to do this.[f000]븁\u0000\nThe more serious the battle,\nthe more the true nature of Pokémon[f000]븀\u0000\nand people becomes apparent!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity6_Text_WonderIfNUnderstands, 0, 0
    LastKeyWait
    ActorMessageClose

L_072F:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity6_Npc_SageB:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0764
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "N was an orphan.[f000]븁\u0000\nI heard that right after he was born,\nhe upset people with behavior that[f000]븀\u0000\nsuggested he could talk to Pokémon.[f000]븁\u0000\nWhen he was living in the woods\nwith Darmanitan and Zorua,[f000]븀\u0000\nGhetsis took him in.[f000]븁\u0000\nWe are also orphans Ghetsis took in.\nOur task was to take care of N."
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity6_Text_NOrphanHeardRight, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0778

L_0764:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I don't understand N's\npure and innocent feelings.[f000]븁\u0000\nBut I will be very happy if he\nfigured out what he wants to do[f000]븀\u0000\non his own during his travels[f000]븀\u0000\nwith the legendary Pokémon."
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity6_Text_DontUnderstandNsPure, 0, 0
    LastKeyWait
    ActorMessageClose

L_0778:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity6_Npc_GruntWaitingN:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I'm waiting for my lord N to return.\nHe can talk to Pokémon.[f000]븁\u0000\nIf he comes back, we can find out\nwhat the Pokémon here want."
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity6_Text_ImWaitingLordN, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity6_Npc_PlasmaMemberA:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "We're taking care of the Pokémon\nwhose Trainers we can't find.[f000]븁\u0000\nI know it seems arrogant,\nbut it's a small way to make up[f000]븀\u0000\nfor what we've done."
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity6_Text_WereTakingCarePokemon, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity6_Npc_Hiker:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "You can't change the past,\nbut you can change the future![f000]븁\u0000\nThat's why I changed my outfit.\nI can still fit into the old one, though![f000]븀\u0000\nReally!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity6_Text_CantChangePastBut, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity6_Npc_PlasmaMemberB:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "This Pokémon has become attached to me.[f000]븁\u0000\nThat's why I'm treating it like\na friend and not like a tool!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity6_Text_PokemonHasBecomeAttached, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity6_Npc_PokemonBwoaf:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 507, 0
    // "Bwoaf bowoaf!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity6_Text_BwoafBowoaf, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity6_Npc_PokemonSwwaaa:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 596, 0
    // "Swwaaa!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity6_Text_Swwaaa, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity6_Npc_PokemonScrarara:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 559, 0
    // "Scrarara!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity6_Text_Scrarara, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity6_Npc_PokemonSkreeree:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 504, 0
    // "Skreeree..."
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity6_Text_Skreeree, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity6_Npc_PokemonYeowwln:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 570, 0
    // "Yeowwln!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity6_Text_Yeowwln, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity6_Npc_RivalBattle:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    VMStackPushFlag EVENT_FLAG_DRIFTVEIL_CITY_6_RIVAL_BATTLE_DONE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0912
    FlagSet EVENT_FLAG_DRIFTVEIL_CITY_6_RIVAL_BATTLE_DONE
    // "[f000]Ā\u0001\u0001: What?[f000]븁\u0000\nI heard that Team Plasma left\nmany Pokémon behind when they fled.[f000]븁\u0000\nAnd I'm helping find their\nreal Trainers...[f000]븁\u0000\nThat aside...[f000]븁\u0000\nSince you're here, you should have a\nbattle with me before you go!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity6_Text_WhatHeardTeamPlasma, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_08FE
    VMCall L_097A
    HollowRivalSetValue 1, 43
    FlagSet EVENT_FLAG_0x01eb
    VMJump L_090C

L_08FE:
    // "[f000]Ā\u0001\u0001: Well, that's all right\ntoo, I guess!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity6_Text_WellThatsAllRight, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_090C:
    VMJump L_0974

L_0912:
    VMStackPushFlag EVENT_FLAG_DAILY_DRIFTVEIL_CITY_6_RIVAL_BATTLE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0966
    // "[f000]Ā\u0001\u0001: Hey, [f000]Ā\u0001\u0000,\nhave a battle with me before you go!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity6_Text_HeyHaveBattleBefore, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0952
    VMCall L_097A
    VMJump L_0960

L_0952:
    // "[f000]Ā\u0001\u0001: Well, that's all right\ntoo, I guess!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity6_Text_WellThatsAllRight, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_0960:
    VMJump L_0974

L_0966:
    // "[f000]Ā\u0001\u0001: I suppose that's it.[f000]븁\u0000\nIf winning in battles is strength,\nthen believing that your Pokémon[f000]븀\u0000\nwill come back and waiting for its return[f000]븀\u0000\nis also strength.[f000]븁\u0000\nDoing what you think is right\nno matter what anyone else says,[f000]븀\u0000\nlike these guys do, is strength, too.[f000]븁\u0000\n[f000]Ā\u0001\u0000!\nCome back tomorrow![f000]븁\u0000\nI'll take you on again!\nThat's my way of saying thanks!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity6_Text_SupposeThatsIfWinning, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_0974:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_097A:
    // "[f000]Ā\u0001\u0001: Here I come![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity6_Text_HereCome, 0, 0
    MessageWindowCloseAll
    VMStackPush EVENT_WORK_STARTER
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_09A7
    CallTrainerBattle TRAINER_RIVAL_22, 0, 0
    VMJump L_09D0

L_09A7:
    VMStackPush EVENT_WORK_STARTER
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_09C8
    CallTrainerBattle TRAINER_RIVAL_23, 0, 0
    VMJump L_09D0

L_09C8:
    CallTrainerBattle TRAINER_RIVAL_24, 0, 0

L_09D0:
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_09EF
    CallTrainerBattleEnd
    VMJump L_09F1

L_09EF:
    CallTrainerLose

L_09F1:
    // "[f000]Ā\u0001\u0001: I suppose that's it.[f000]븁\u0000\nIf winning in battles is strength,\nthen believing that your Pokémon[f000]븀\u0000\nwill come back and waiting for its return[f000]븀\u0000\nis also strength.[f000]븁\u0000\nDoing what you think is right\nno matter what anyone else says,[f000]븀\u0000\nlike these guys do, is strength, too.[f000]븁\u0000\n[f000]Ā\u0001\u0000!\nCome back tomorrow![f000]븁\u0000\nI'll take you on again!\nThat's my way of saying thanks!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity6_Text_SupposeThatsIfWinning, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_DAILY_DRIFTVEIL_CITY_6_RIVAL_BATTLE
    VMReturn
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

DriftveilCity6_Movement_RoodApology_Player_3:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

DriftveilCity6_Movement_RoodApology_Player_2:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

DriftveilCity6_Movement_RoodApology_Player_1:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

DriftveilCity6_Movement_RoodApology_Npc251_2:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

DriftveilCity6_Movement_RoodApology_Npc0_1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd

DriftveilCity6_Movement_RoodApology_Npc0_2:
    Move MOVEMENT_DASH_UP_6F, 1
    MoveEnd
