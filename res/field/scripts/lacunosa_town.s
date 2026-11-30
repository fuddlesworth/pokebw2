#include "asm/field_script.inc"
#include "text/script/lacunosa_town.h"

    ScriptEntry LacunosaTown_Init_DayPart
    ScriptEntry LacunosaTown_Init_PlaceNpcs
    ScriptEntry LacunosaTown_Trigger_JuniperBiancaArrival
    ScriptEntry LacunosaTown_Init_JuniperBiancaTalk
    ScriptEntry LacunosaTown_Trigger_ZinzolinChallenge
    ScriptEntry LacunosaTown_Trigger_RivalReady
    ScriptEntry LacunosaTown_Sign_Town
    ScriptEntry LacunosaTown_Npc_OldTale
    ScriptEntry LacunosaTown_Npc_BackersF
    ScriptEntry LacunosaTown_Npc_SchoolKidM
    ScriptEntry LacunosaTown_Npc_BlackBelt
    ScriptEntry LacunosaTown_Npc_ParasolLady
    ScriptEntry LacunosaTown_Npc_Policeman
    ScriptEntry LacunosaTown_Npc_PokemonCry
    ScriptEntry LacunosaTown_Npc_PokemonBreeder
    ScriptEntry LacunosaTown_Npc_RivalReady
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8025, 0

LacunosaTown_Init_DayPart:
    RTCGetDayPart 0x8023
    VMStackPush 0x8023
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMStackPush 0x8023
    VMStackPushConst 4
    VMStackCmp CMP_EQ
    VMStackCmp CMP_OR
    VMJumpIf CMP_STACK, L_009B
    FlagSet EVENT_FLAG_LACUNOSA_TOWN_HIDE_TOWNSPEOPLE
    FlagSet EVENT_FLAG_LACUNOSA_TOWN_HIDE_OLD_TALE_NPC
    VMJump L_00A3

L_009B:
    FlagReset EVENT_FLAG_LACUNOSA_TOWN_HIDE_TOWNSPEOPLE
    FlagReset EVENT_FLAG_LACUNOSA_TOWN_HIDE_OLD_TALE_NPC

L_00A3:
    VMStackPush EVENT_WORK_LACUNOSA_TOWN_JUNIPER_BIANCA_STATE
    VMStackPushConst 4
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_00BE
    DebugPrint 2323
    FlagSet EVENT_FLAG_LACUNOSA_TOWN_HIDE_OLD_TALE_NPC

L_00BE:
    VMStackPush EVENT_WORK_LACUNOSA_TOWN_JUNIPER_BIANCA_STATE
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00E9
    ObjInitNPCGPosition 6, 1, 655, 0, 170
    ObjInitNPCGPosition 9, 0, 655, 0, 171

L_00E9:
    VMStackPush EVENT_WORK_LACUNOSA_TOWN_ZINZOLIN_CHALLENGE_STATE
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0120
    ObjInitNPCGPosition 12, 2, 647, 0, 186
    ObjInitNPCGPosition 10, 3, 645, 0, 186
    ObjInitNPCGPosition 11, 3, 645, 0, 185

L_0120:
    VMHalt

LacunosaTown_Init_PlaceNpcs:
    VMStackPush EVENT_WORK_LACUNOSA_TOWN_JUNIPER_BIANCA_STATE
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_014D
    ActorSetGPosition 6, 655, 0, 170, 1
    ActorSetGPosition 9, 655, 0, 171, 0

L_014D:
    VMStackPush EVENT_WORK_LACUNOSA_TOWN_ZINZOLIN_CHALLENGE_STATE
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0184
    ActorSetGPosition 12, 647, 0, 186, 2
    ActorSetGPosition 10, 645, 0, 186, 3
    ActorSetGPosition 11, 645, 0, 185, 3

L_0184:
    VMHalt

LacunosaTown_Trigger_JuniperBiancaArrival:
    ActorsPauseAll
    WorkSetConst EVENT_WORK_LACUNOSA_TOWN_JUNIPER_BIANCA_STATE, 1
    FlagSet EVENT_FLAG_REVERSAL_MOUNTAIN_HIDE_BIANCA_UNDELLA
    FlagSet EVENT_FLAG_LENTIMAS_TOWN_HIDE_DRAYDEN_FAN
    FlagSet EVENT_FLAG_ARRIVED_LACUNOSA_TOWN
    PlayerGetGPosition 0x8021, 0x8022
    VMStackPush 0x8021
    VMStackPushConst 667
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01DD
    ActorWalkRoute 6, 664, 171, 1, 8, 0
    ActorWalkRoute 9, 664, 170, 1, 8, 0
    ActorCommandWait
    WorkSetConst 0x8025, 0
    VMJump L_0219

L_01DD:
    ActorSetGPosition 6, 669, 0, 173, 1
    ActorSetGPosition 9, 670, 0, 173, 1
    ActorWalkRoute 6, 669, 181, 1, 8, 1
    ActorWalkRoute 9, 670, 181, 1, 8, 1
    ActorCommandWait
    WorkSetConst 0x8025, 3

L_0219:
    WordSetPlayerName 0
    // "Professor Juniper: Hi there, [f000]Ā\u0001\u0000![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LacunosaTown_Text_ProfessorJuniperHiThere, 6, 0x8025, 0
    MessageWindowCloseAll
    VMStackPush 0x8021
    VMStackPushConst 667
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_029F
    PlayerGetExState 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0258
    PlayerSetSpecialSequence 1

L_0258:
    VMStackPush 0x8022
    VMStackPushConst 171
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_027F
    ActorWalkRoute 255, 666, 171, 1, 8, 0
    VMJump L_0297

L_027F:
    ActorWalkRoute 255, 666, 171, 1, 8, 0
    ActorCommandWait
    ActorCommandExec 255, LacunosaTown_Movement_JuniperBiancaArrival_Player_1

L_0297:
    ActorCommandWait
    VMJump L_0301

L_029F:
    ActorCommandExec 255, LacunosaTown_Movement_JuniperBiancaArrival_Player_2
    ActorCommandWait
    PlayerGetExState 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02C4
    PlayerSetSpecialSequence 1

L_02C4:
    VMStackPush 0x8021
    VMStackPushConst 669
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02E7
    ActorCommandExec 255, LacunosaTown_Movement_JuniperBiancaArrival_Player_3
    ActorCommandWait
    VMJump L_0301

L_02E7:
    ActorWalkRoute 255, 669, 183, 1, 8, 1
    ActorCommandWait
    ActorCommandExec 255, LacunosaTown_Movement_JuniperBiancaArrival_Player_3
    ActorCommandWait

L_0301:
    // "Bianca: Hee hee![f000]븁\u0000\nI used Fly, so it looks like\nI beat you here.[f000]븁\u0000\nThanks for your help\nin Reversal Mountain![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LacunosaTown_Text_BiancaHeeHeeUsed, 9, 0, 0
    MessageWindowCloseAll
    // "Professor Juniper: If you go straight\npast Lacunosa Town, you'll reach[f000]븀\u0000\nOpelucid City![f000]븁\u0000\nBut before you go, there's something\nI want you two to hear.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LacunosaTown_Text_ProfessorJuniperIfGo, 6, 0x8025, 0
    MessageWindowCloseAll
    VMStackPush 0x8021
    VMStackPushConst 667
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_033E
    ActorCommandExec 9, LacunosaTown_Movement_JuniperBiancaArrival_Npc9_1
    VMJump L_0346

L_033E:
    ActorCommandExec 9, LacunosaTown_Movement_JuniperBiancaArrival_Player_1

L_0346:
    ActorCommandWait
    // "Bianca: What is it?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LacunosaTown_Text_BiancaWhat, 9, 0, 0
    MessageWindowCloseAll
    // "Professor Juniper: You'll know soon\nenough. Hurry now![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LacunosaTown_Text_ProfessorJuniperYoullKnow, 6, 0x8025, 0
    MessageWindowCloseAll
    RTCGetDayPart 0x8023
    VMStackPush 0x8023
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMStackPush 0x8023
    VMStackPushConst 4
    VMStackCmp CMP_EQ
    VMStackCmp CMP_OR
    VMJumpIf CMP_STACK, L_0391
    VMJump L_039F

L_0391:
    ActorNew 652, 170, 1, 251, 29, 0

L_039F:
    PlayerGetGPosition 0x8021, 0x8022
    VMStackPush 0x8022
    VMStackPushConst 171
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03D8
    ActorCommandExec 6, LacunosaTown_Movement_JuniperBiancaArrival_Npc6_1
    ActorCommandExec 9, LacunosaTown_Movement_JuniperBiancaArrival_Npc9_2
    ActorCommandExec 255, LacunosaTown_Movement_JuniperBiancaArrival_Player_4
    ActorCommandWait
    VMJump L_03F2

L_03D8:
    ActorCommandExec 6, LacunosaTown_Movement_JuniperBiancaArrival_Npc6_2
    ActorCommandExec 9, LacunosaTown_Movement_JuniperBiancaArrival_Npc9_3
    ActorCommandExec 255, LacunosaTown_Movement_JuniperBiancaArrival_Player_5
    ActorCommandWait

L_03F2:
    RTCGetDayPart 0x8023
    VMStackPush 0x8023
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMStackPush 0x8023
    VMStackPushConst 4
    VMStackCmp CMP_EQ
    VMStackCmp CMP_OR
    VMJumpIf CMP_STACK, L_046F
    // "Professor Juniper: This is the place![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LacunosaTown_Text_ProfessorJuniperPlace, 6, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 6, 652, 170, 1, 8, 1
    ActorCommandWait
    ActorCommandExec 6, LacunosaTown_Movement_JuniperBiancaArrival_Player_3
    ActorCommandWait
    BMCreateHandleByGPosition 0x8024, 1, 652, 169
    BMHndAudioVisualAnimPlay 0x8024, 0
    BMHndAnimWait 0x8024
    ActorCommandExec 6, LacunosaTown_Movement_JuniperBiancaArrival_Npc6_3
    ActorCommandWait
    SEPlay SEQ_SE_KAIDAN
    ActorDelete 6
    SEWait
    VMJump L_04F1

L_046F:
    // "You must be the ones who want to hear\nthat old tale about Lacunosa Town."
    ActorMessage MSGFILE_SCRIPT, LacunosaTown_Text_MustOnesWhoWant, 251, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    // "Professor Juniper: That's right.\nPlease tell us.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LacunosaTown_Text_ProfessorJuniperThatsRight, 6, 0, 0
    MessageWindowCloseAll
    // "All right, my dearies.\nPlease come in.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LacunosaTown_Text_AllRightDeariesPlease, 251, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 251, LacunosaTown_Movement_JuniperBiancaArrival_Player_3
    ActorCommandWait
    BMCreateHandleByGPosition 0x8024, 1, 652, 169
    BMHndAudioVisualAnimPlay 0x8024, 0
    BMHndAnimWait 0x8024
    ActorCommandExec 251, LacunosaTown_Movement_JuniperBiancaArrival_Npc6_3
    ActorCommandWait
    SEPlay SEQ_SE_KAIDAN
    ActorDelete 251
    SEWait
    ActorWalkRoute 6, 652, 170, 1, 8, 1
    ActorCommandWait
    ActorCommandExec 6, LacunosaTown_Movement_JuniperBiancaArrival_Npc6_3
    ActorCommandWait
    ActorDelete 6
    SEPlay SEQ_SE_KAIDAN
    SEWait

L_04F1:
    ActorWalkRoute 255, 652, 170, 1, 8, 1
    ActorCommandWait
    ActorCommandExec 255, LacunosaTown_Movement_JuniperBiancaArrival_Npc6_3
    ActorCommandWait
    RTReserveScript SCRIPT_ID(LacunosaTown3_Event_MeteoriteStory)
    FlagSet EVENT_FLAG_LACUNOSA_TOWN_HIDE_OLD_TALE_NPC
    MapChangeWarp ZONE_LACUNOSA_TOWN_3, 6, 9, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

LacunosaTown_Init_JuniperBiancaTalk:
    ActorsPauseAll
    WorkSetConst EVENT_WORK_LACUNOSA_TOWN_JUNIPER_BIANCA_STATE, 3
    ActorWalkRoute 255, 653, 170, 1, 8, 1
    ActorCommandWait
    // "Professor Juniper: Wasn't that\nan interesting folktale?[f000]븁\u0000\nThe Pokémon's true identity may be\nunknown, but the power mentioned[f000]븀\u0000\nin the story is incredible![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LacunosaTown_Text_ProfessorJuniperWasntInteresting, 6, 1, 0
    MessageWindowCloseAll
    // "Bianca: I know...[f000]븁\u0000\nThe power to freeze everything around it\ncould even rival the power of the[f000]븀\u0000\nlegendary Dragon-type Pokémon.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LacunosaTown_Text_BiancaKnowPowerFreeze, 9, 0, 0
    MessageWindowCloseAll
    // "Yes, Bianca.[f000]븁\u0000\nIt's almost like Reshiram, who scorched\nUnova with blazing fire long ago.[f000]븁\u0000"
    // "Yes, Bianca.[f000]븁\u0000\nIt's almost like Zekrom, who scorched\nUnova with intense lightning long ago.[f000]븁\u0000"
    ActorMessageVersioned 1024, LacunosaTown_Text_YesBiancaItsAlmost_2, LacunosaTown_Text_YesBiancaItsAlmost, 6, 1, 0
    MessageWindowCloseAll
    ActorCommandExec 6, LacunosaTown_Movement_JuniperBiancaArrival_Player_1
    VMSleep 8
    ActorCommandExec 9, LacunosaTown_Movement_JuniperBiancaArrival_Player_1
    ActorCommandWait
    WordSetPlayerName 0
    // "By the way, [f000]Ā\u0001\u0000,\ndo you remember the story of Reshiram?"
    // "By the way, [f000]Ā\u0001\u0000,\ndo you remember the story of Zekrom?"
    ActorMessageVersioned 1024, LacunosaTown_Text_ByWayRememberStory_2, LacunosaTown_Text_ByWayRememberStory, 6, 1, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_05BB
    // "So you remember I told you a little\nabout it in Lentimas Town![f000]븁\u0000\nReshiram is a legendary Dragon-type\nPokémon that lends its power to the[f000]븀\u0000\nperson it recognizes as a hero who[f000]븀\u0000\nseeks truth.[f000]븁\u0000\nIt has a white body, and it can send\nforth ferocious flames![f000]븁\u0000"
    // "I told you a little about it in\nLentimas Town, remember?[f000]븁\u0000\nZekrom is a legendary Dragon-type\nPokémon that lends its power to the[f000]븀\u0000\nperson it recognizes as a hero[f000]븀\u0000\npursuing ideals.[f000]븁\u0000\nIt has a black body, and it can\nunleash fearsome lightning![f000]븁\u0000"
    ActorMessageVersioned 1024, LacunosaTown_Text_RememberToldLittleAbout, LacunosaTown_Text_ToldLittleAboutLentimas, 6, 1, 0
    MessageWindowCloseAll
    VMJump L_05CE

L_05BB:
    WordSetPlayerName 0
    // "Oh, [f000]Ā\u0001\u0000...[f000]븁\u0000\nI even told you a little about\nit in Lentimas Town.[f000]븁\u0000\nReshiram is a legendary Dragon-type\nPokémon that lends its power to the[f000]븀\u0000\nperson it recognizes as a hero who[f000]븀\u0000\nseeks truth.[f000]븁\u0000\nIt has a white body, and it can send\nforth ferocious flames![f000]븁\u0000"
    // "Oh, [f000]Ā\u0001\u0000...[f000]븁\u0000\nI even told you a little about\nit in Lentimas Town.[f000]븁\u0000\nZekrom is a legendary Dragon-type\nPokémon that lends its power to the[f000]븀\u0000\nperson it recognizes as a hero[f000]븀\u0000\npursuing ideals.[f000]븁\u0000\nIt has a black body, and it can\nunleash fearsome lightning![f000]븁\u0000"
    ActorMessageVersioned 1024, LacunosaTown_Text_OhEvenToldLittle_2, LacunosaTown_Text_OhEvenToldLittle, 6, 1, 0
    MessageWindowCloseAll

L_05CE:
    ActorCommandExec 9, LacunosaTown_Movement_JuniperBiancaArrival_Player_3
    VMSleep 8
    ActorCommandExec 6, LacunosaTown_Movement_JuniperBiancaArrival_Npc9_1
    ActorCommandWait
    // "Bianca: Professor, do you think\nthere's a connection between[f000]븀\u0000\nthe Pokémon from the old story[f000]븀\u0000\nand the legendary Dragon-type Pokémon?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LacunosaTown_Text_BiancaProfessorThinkTheres, 9, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 6, LacunosaTown_Movement_JuniperBiancaTalk_Npc6_1
    ActorCommandWait
    VMSleep 20
    ActorCommandExec 6, LacunosaTown_Movement_JuniperBiancaTalk_Npc6_2
    ActorCommandWait
    VMSleep 30
    // "Professor Juniper: The meteorite.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LacunosaTown_Text_ProfessorJuniperMeteorite, 6, 1, 0
    MessageWindowCloseAll
    // "Bianca: The meteorite?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LacunosaTown_Text_BiancaMeteorite, 9, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 6, LacunosaTown_Movement_JuniperBiancaTalk_Npc6_3
    ActorCommandWait
    // "Reshiram was revived from a\nrock called the Light Stone.[f000]븁\u0000\nLet's suppose the meteorite\nfrom the story and this stone[f000]븀\u0000\nare one and the same...[f000]븁\u0000\nTake into account that elements\nfrom the same era were found in[f000]븀\u0000\nDragonspiral Tower, where Reshiram was,[f000]븀\u0000\nand in the Giant Chasm...[f000]븁\u0000\nIt doesn't prove anything, but it\ncould be a piece of the puzzle.[f000]븁\u0000\nLet's not write it off as a\ncoincidence just yet...[f000]븁\u0000"
    // "Zekrom was revived from a\nrock called the Dark Stone.[f000]븁\u0000\nLet's suppose the meteorite\nfrom the story and this stone[f000]븀\u0000\nare one and the same...[f000]븁\u0000\nTake into account that elements\nfrom the same era were found in[f000]븀\u0000\nDragonspiral Tower, where Zekrom was,[f000]븀\u0000\nand in the Giant Chasm...[f000]븁\u0000\nIt doesn't prove anything, but it\ncould be a piece of the puzzle.[f000]븁\u0000\nLet's not write it off as a\ncoincidence just yet...[f000]븁\u0000"
    ActorMessageVersioned 1024, LacunosaTown_Text_ReshiramRevivedFromRock, LacunosaTown_Text_ZekromRevivedFromRock, 6, 1, 0
    MessageWindowCloseAll
    // "Bianca: If your theories are true,\nit should be a really strong Pokémon.[f000]븁\u0000\nWhat kind of a reason would there be\nfor it to come out only at night?[f000]븁\u0000\nLike, if, like, it doesn't like sunlight\nor something like that...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LacunosaTown_Text_BiancaIfTheoriesTrue, 9, 0, 0
    MessageWindowCloseAll
    // "Until we look into it more deeply, it would\nbe hard to say anything about that.[f000]븁\u0000\nNow that I think about it, the name\n“Lacunosa\" could be derived from[f000]븀\u0000\nlacunosus clouds, which are clouds[f000]븀\u0000\nthat resemble a net or a fence.[f000]븁\u0000\nI wonder if the name is related to\nthe part of the story where they[f000]븀\u0000\nbuilt walls to protect the town[f000]븀\u0000\nfrom that Pokémon.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LacunosaTown_Text_UntilWeLookInto, 6, 1, 0
    MessageWindowCloseAll
    ActorCommandExec 9, LacunosaTown_Movement_JuniperBiancaArrival_Player_1
    VMSleep 8
    ActorCommandExec 6, LacunosaTown_Movement_JuniperBiancaArrival_Player_1
    ActorCommandWait
    WordSetPlayerName 0
    // "Sorry, I rambled on a bit, didn't I?[f000]븁\u0000\n[f000]Ā\u0001\u0000, could you ask Drayden\nabout this, if you get a chance?[f000]븁\u0000\nI'm going to do a little fieldwork.\nBianca, help out, OK![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LacunosaTown_Text_SorryRambledBitDidnt, 6, 1, 0
    MessageWindowCloseAll
    ActorCommandExec 9, LacunosaTown_Movement_JuniperBiancaArrival_Player_3
    ActorCommandWait
    // "Bianca: Sure thing![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LacunosaTown_Text_BiancaSureThing, 9, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 6, LacunosaTown_Movement_JuniperBiancaTalk_Npc6_4
    ActorCommandWait
    ActorDelete 6
    ActorWalkRoute 9, 653, 171, 1, 8, 1
    ActorCommandWait
    ActorCommandExec 9, LacunosaTown_Movement_JuniperBiancaArrival_Player_3
    VMSleep 3
    ActorCommandExec 255, LacunosaTown_Movement_JuniperBiancaArrival_Npc9_1
    ActorCommandWait
    // "Oh, just so you know, Opelucid City's\nmayor, Drayden, wrestles with his[f000]븀\u0000\nPokémon to toughen them up![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LacunosaTown_Text_OhJustKnowOpelucid, 9, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 9, LacunosaTown_Movement_JuniperBiancaArrival_Npc9_1
    ActorCommandWait
    // "Professor Juniper, wait up![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LacunosaTown_Text_ProfessorJuniperWaitUp, 9, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 9, LacunosaTown_Movement_JuniperBiancaTalk_Npc9
    ActorCommandWait
    ActorDelete 9
    FlagSet EVENT_FLAG_LACUNOSA_TOWN_HIDE_JUNIPER_PASSERBY
    FlagSet EVENT_FLAG_LACUNOSA_TOWN_HIDE_BIANCA_PASSERBY
    HollowRivalSetValue 3, 7
    HollowRivalSetValue 0, 6
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

LacunosaTown_Npc_RivalReady:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush EVENT_WORK_LACUNOSA_TOWN_ZINZOLIN_CHALLENGE_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0748
    VMCall L_0895
    VMJump L_07A2

L_0748:
    WordSetLoadRivalName 1
    // "[f000]Ā\u0001\u0001: Are you ready to pitch in?\nOK, let's go!"
    ActorMessage MSGFILE_SCRIPT, LacunosaTown_Text_ReadyPitchOkLets, 12, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0788
    // "[f000]Ā\u0001\u0001: Just to let you know...[f000]븁\u0000\nYou're about to feel my rage![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LacunosaTown_Text_JustLetKnowYoure, 12, 0, 0
    MessageWindowCloseAll
    VMCall L_0B09
    VMJump L_07A2

L_0788:
    // "[f000]Ā\u0001\u0001: Got it!\nGo get ready and then come back here![f000]븁\u0000\nBeing careful against opponents\nlike these isn't a bad thing!"
    ActorMessage MSGFILE_SCRIPT, LacunosaTown_Text_GotGoGetReady, 12, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 12, LacunosaTown_Movement_JuniperBiancaArrival_Player_1
    ActorCommandWait

L_07A2:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

LacunosaTown_Trigger_RivalReady:
    ActorsPauseAll
    PlayerGetGPosition 0x8021, 0x8022
    WorkCmpConst 0x8022, 185
    VMJumpIf CMP_EQ, L_07C3
    VMJump L_07D9

L_07C3:
    ActorCommandExec 12, LacunosaTown_Movement_JuniperBiancaArrival_Player_3
    ActorCommandExec 255, LacunosaTown_Movement_JuniperBiancaArrival_Npc9_1
    VMJump L_0802

L_07D9:
    WorkCmpConst 0x8022, 187
    VMJumpIf CMP_EQ, L_07EC
    VMJump L_0802

L_07EC:
    ActorCommandExec 12, LacunosaTown_Movement_JuniperBiancaArrival_Npc9_1
    ActorCommandExec 255, LacunosaTown_Movement_JuniperBiancaArrival_Player_3
    VMJump L_0802

L_0802:
    ActorCommandWait
    WordSetLoadRivalName 1
    // "[f000]Ā\u0001\u0001: Are you ready to pitch in?\nOK, let's go!"
    ActorMessage MSGFILE_SCRIPT, LacunosaTown_Text_ReadyPitchOkLets, 12, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_085F
    PlayerGetExState 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0845
    PlayerSetSpecialSequence 1

L_0845:
    // "[f000]Ā\u0001\u0001: Just to let you know...[f000]븁\u0000\nYou're about to feel my rage![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LacunosaTown_Text_JustLetKnowYoure, 12, 0, 0
    MessageWindowCloseAll
    VMCall L_0B09
    VMJump L_0881

L_085F:
    // "[f000]Ā\u0001\u0001: Got it!\nGo get ready and then come back here![f000]븁\u0000\nBeing careful against opponents\nlike these isn't a bad thing!"
    ActorMessage MSGFILE_SCRIPT, LacunosaTown_Text_GotGoGetReady, 12, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 12, LacunosaTown_Movement_JuniperBiancaArrival_Player_1
    ActorCommandExec 255, LacunosaTown_Movement_RivalReady_Player
    ActorCommandWait

L_0881:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

LacunosaTown_Trigger_ZinzolinChallenge:
    ActorsPauseAll
    VMCall L_0895
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_0895:
    PlayerGetGPosition 0x8021, 0x8022
    VMStackPush EVENT_WORK_LACUNOSA_TOWN_ZINZOLIN_CHALLENGE_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0A51
    WorkSetConst EVENT_WORK_LACUNOSA_TOWN_ZINZOLIN_CHALLENGE_STATE, 2
    FlagReset EVENT_FLAG_LACUNOSA_TOWN_HIDE_PLASMA_PASSERBYS
    HollowRivalSetValue 1, 22
    ActorAdd 10
    ActorAdd 11
    VMStackPush 0x8022
    VMStackPushConst 185
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_08E9
    ActorCommandExec 12, LacunosaTown_Movement_ZinzolinChallenge_Npc12_1
    ActorCommandWait
    VMJump L_0940

L_08E9:
    VMStackPush 0x8022
    VMStackPushConst 186
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0916
    ActorCommandExec 12, LacunosaTown_Movement_JuniperBiancaArrival_Player_2
    ActorCommandWait
    ActorCommandExec 255, LacunosaTown_Movement_JuniperBiancaArrival_Player_3
    ActorCommandWait
    VMJump L_0940

L_0916:
    ActorCommandExec 12, LacunosaTown_Movement_JuniperBiancaArrival_Player_2
    ActorCommandWait
    WorkSub 0x8022, 1
    ActorWalkRoute 12, 0x8021, 0x8022, 1, 8, 1
    ActorCommandWait
    ActorCommandExec 255, LacunosaTown_Movement_JuniperBiancaArrival_Player_3
    ActorCommandWait

L_0940:
    PlayerGetExState 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_095B
    PlayerSetSpecialSequence 1

L_095B:
    WordSetLoadRivalName 1
    // "[f000]Ā\u0001\u0001: What's up?[f000]븁\u0000\nHave you seen Team Plasma\nanywhere around here?[f000]븀\u0000\nI heard a rumor to that effect...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LacunosaTown_Text_WhatsUpHaveSeen, 12, 0, 0
    MessageWindowCloseAll
    BGMPlay SEQ_BGM_E_PLASMA
    ActorCommandExec 10, LacunosaTown_Movement_ZinzolinChallenge_Npc10
    ActorCommandExec 11, LacunosaTown_Movement_ZinzolinChallenge_Npc10
    ActorCommandWait
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0xed000, 0x2868000, 0, 0xba8000, 30
    ActorCommandExec 12, LacunosaTown_Movement_JuniperBiancaArrival_Player_1
    ActorCommandExec 255, LacunosaTown_Movement_JuniperBiancaArrival_Player_1
    ActorCommandWait
    EvCameraWait
    // "Zinzolin: Oh, for crying out loud...\nThis is troublesome indeed,[f000]븀\u0000\nmy curious Trainers.[f000]븁\u0000\nPerhaps I should satiate\nyour curiosity somewhat.[f000]븁\u0000\nThe reason I am still part\nof Team Plasma is this:[f000]븁\u0000\nI want to know how the world will change.[f000]븁\u0000\nListen. Pokémon are nature.\nPoké Balls are civilization.[f000]븁\u0000\nHumans who are used to civilization\ndon't relinquish it easily.[f000]븁\u0000\nOf course, both nature and\ncivilization are important.[f000]븁\u0000\nBut what will happen to a world\ntaken over by Team Plasma?[f000]븁\u0000\nPeople will be forced to throw out\nPoké Balls--a product of civilization.[f000]븁\u0000\nI want to know what that looks like!\nAnd I want to enjoy it![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LacunosaTown_Text_ZinzolinOhCryingOut, 10, 2, 0
    MessageWindowCloseAll
    ActorWalkRoute 12, 647, 186, 1, 4, 0
    ActorCommandWait
    ActorCommandExec 12, LacunosaTown_Movement_JuniperBiancaTalk_Npc6_1
    ActorCommandWait
    ActorCommandExec 12, LacunosaTown_Movement_ZinzolinChallenge_Npc12_2
    ActorCommandWait
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    // "[f000]Ā\u0001\u0001: Shut your mouth.[f000]븁\u0000\nAll I want is to get back\na stolen Pokémon![f000]븁\u0000\n[f000]Ā\u0001\u0000! Give me a hand!\nYou ready?"
    ActorMessage MSGFILE_SCRIPT, LacunosaTown_Text_ShutMouthAllWant, 12, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0A31
    // "[f000]Ā\u0001\u0001: Just to let you know...[f000]븁\u0000\nYou're about to feel my rage![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LacunosaTown_Text_JustLetKnowYoure, 12, 0, 0
    MessageWindowCloseAll
    EvCameraReturn 30
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    VMCall L_0B09
    VMJump L_0A4B

L_0A31:
    // "[f000]Ā\u0001\u0001: Got it!\nGo get ready and then come back here![f000]븁\u0000\nBeing careful against opponents\nlike these isn't a bad thing!"
    ActorMessage MSGFILE_SCRIPT, LacunosaTown_Text_GotGoGetReady, 12, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    EvCameraReturn 30
    EvCameraWait
    EvCameraRebind
    EvCameraEnd

L_0A4B:
    VMJump L_0B05

L_0A51:
    PlayerGetGPosition 0x8021, 0x8022
    WorkCmpConst 0x8022, 185
    VMJumpIf CMP_EQ, L_0A6A
    VMJump L_0A80

L_0A6A:
    ActorCommandExec 12, LacunosaTown_Movement_JuniperBiancaArrival_Player_3
    ActorCommandExec 255, LacunosaTown_Movement_JuniperBiancaArrival_Npc9_1
    VMJump L_0AA9

L_0A80:
    WorkCmpConst 0x8022, 187
    VMJumpIf CMP_EQ, L_0A93
    VMJump L_0AA9

L_0A93:
    ActorCommandExec 12, LacunosaTown_Movement_JuniperBiancaArrival_Npc9_1
    ActorCommandExec 255, LacunosaTown_Movement_JuniperBiancaArrival_Player_3
    VMJump L_0AA9

L_0AA9:
    ActorCommandWait
    WordSetLoadRivalName 1
    // "[f000]Ā\u0001\u0001: Are you ready to pitch in?\nOK, let's go!"
    ActorMessage MSGFILE_SCRIPT, LacunosaTown_Text_ReadyPitchOkLets, 12, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0AEB
    // "[f000]Ā\u0001\u0001: Just to let you know...[f000]븁\u0000\nYou're about to feel my rage![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LacunosaTown_Text_JustLetKnowYoure, 12, 0, 0
    MessageWindowCloseAll
    VMCall LacunosaTown_Trigger_RivalReady
    VMJump L_0B05

L_0AEB:
    // "[f000]Ā\u0001\u0001: Got it!\nGo get ready and then come back here![f000]븁\u0000\nBeing careful against opponents\nlike these isn't a bad thing!"
    ActorMessage MSGFILE_SCRIPT, LacunosaTown_Text_GotGoGetReady, 12, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 12, LacunosaTown_Movement_JuniperBiancaArrival_Player_1
    ActorCommandWait

L_0B05:
    BGMChangeMap
    VMReturn

L_0B09:
    PlayerGetGPosition 0x8021, 0x8022
    WorkCmpConst 0x8022, 186
    VMJumpIf CMP_EQ, L_0B22
    VMJump L_0B44

L_0B22:
    ActorWalkRoute 255, 647, 185, 2, 8, 1
    VMSleep 8
    ActorCommandExec 12, LacunosaTown_Movement_JuniperBiancaArrival_Player_1
    ActorCommandWait
    VMJump L_0B83

L_0B44:
    WorkCmpConst 0x8022, 187
    VMJumpIf CMP_EQ, L_0B57
    VMJump L_0B83

L_0B57:
    ActorWalkRoute 255, 648, 185, 2, 8, 0
    VMSleep 8
    ActorCommandExec 12, LacunosaTown_Movement_JuniperBiancaArrival_Player_1
    ActorCommandWait
    ActorCommandExec 255, LacunosaTown_Movement_ZinzolinChallenge_Player
    ActorCommandWait
    VMJump L_0B83

L_0B83:
    VMStackPush 0x8022
    VMStackPushConst 185
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0BCF
    VMStackPush 0x8021
    VMStackPushConst 650
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0BBD
    ActorWalkRoute 255, 647, 185, 2, 8, 0
    VMJump L_0BCD

L_0BBD:
    ActorCommandExec 12, LacunosaTown_Movement_JuniperBiancaArrival_Player_1
    ActorCommandExec 255, LacunosaTown_Movement_JuniperBiancaArrival_Player_1

L_0BCD:
    ActorCommandWait

L_0BCF:
    VMStackPush EVENT_WORK_STARTER
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0BF2
    CallTrainerMultiBattle 701, 705, 704, 0
    VMJump L_0C1F

L_0BF2:
    VMStackPush EVENT_WORK_STARTER
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0C15
    CallTrainerMultiBattle 702, 705, 704, 0
    VMJump L_0C1F

L_0C15:
    CallTrainerMultiBattle 703, 705, 704, 0

L_0C1F:
    VMCall L_0CB0
    // "Team Plasma: What's with these two?\nI'm battling alongside Zinzolin![f000]븀\u0000\nThis shouldn't be happening![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LacunosaTown_Text_TeamPlasmaWhatsThese, 11, 1, 0
    MessageWindowCloseAll
    // "Zinzolin: These Trainers remind me\nof that one from two years ago.[f000]븁\u0000\nMore important, we must continue\nour search.[f000]븁\u0000\nLike that scientist said,\nit might be in Opelucid City![f000]븁\u0000\nWe'll play with you again later![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LacunosaTown_Text_ZinzolinTheseTrainersRemind, 10, 2, 0
    MessageWindowCloseAll
    VMSleep 15
    ActorWalkRoute 10, 637, 186, 1, 4, 0
    VMSleep 8
    ActorWalkRoute 11, 637, 185, 1, 4, 0
    ActorCommandWait
    ActorDelete 10
    ActorDelete 11
    FlagSet EVENT_FLAG_LACUNOSA_TOWN_HIDE_PLASMA_PASSERBYS
    WordSetLoadRivalName 1
    // "[f000]Ā\u0001\u0001: Get back here![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LacunosaTown_Text_GetBackHere, 12, 0, 1
    ActorMessageClose
    ActorWalkRoute 12, 638, 186, 1, 4, 0
    ActorCommandWait
    ActorDelete 12
    FlagSet EVENT_FLAG_LACUNOSA_TOWN_HIDE_RIVAL
    WorkSetConst EVENT_WORK_LACUNOSA_TOWN_ZINZOLIN_CHALLENGE_STATE, 3
    WorkSetConst EVENT_WORK_LACUNOSA_TOWN_JUNIPER_BIANCA_STATE, 4
    HollowRivalSetValue 1, 23
    VMReturn

L_0CB0:
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0CEA
    PokemonPartyGetCount 0x8008, 2
    VMStackPush 0x8008
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0CE2
    PokemonPartyRecoverAll

L_0CE2:
    CallTrainerBattleEnd
    VMJump L_0CEC

L_0CEA:
    CallTrainerLose

L_0CEC:
    VMReturn

LacunosaTown_Sign_Town:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Lacunosa Town\nMethodical and Orderly for Safety"
    MessagePlaceSign LacunosaTown_Text_LacunosaTownMethodicalOrderly, 1
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

LacunosaTown_Npc_OldTale:
    ActorsPauseAll
    PlayerGetGPosition 0x8021, 0x8022
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Do you want to hear that old tale\nof Lacunosa Town again?[f000]븁\u0000\nIt always takes me a little time\nto tell it."
    ParentActorMessage MSGFILE_SCRIPT, LacunosaTown_Text_WantHearOldTale, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0DA2
    // "There's a great big hole behind\nthis town.[f000]븁\u0000\nA long time ago, a huge meteorite fell\nfrom the sky and made the big hole.[f000]븁\u0000\nA very scary monster was hiding\ninside the meteorite![f000]븁\u0000\nPeople say the monster appeared in the\nvillage at night, with a freezing wind,[f000]븀\u0000\nand it stole away people and Pokémon...[f000]븁\u0000\nSo the villagers built big walls to keep\nthe monster out and made a rule that[f000]븀\u0000\nno one could go out after dark.[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, LacunosaTown_Text_TheresGreatBigHole, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, LacunosaTown_Movement_ZinzolinChallenge_Npc12_1
    ActorCommandWait
    VMSleep 60
    VMStackPush 0x8021
    VMStackPushConst 670
    VMStackCmp CMP_EQ
    VMStackPush 0x8022
    VMStackPushConst 167
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0D84
    ActorCommandExec 0, LacunosaTown_Movement_JuniperBiancaArrival_Npc9_1
    ActorCommandWait
    VMJump L_0D8E

L_0D84:
    ActorCommandExec 0, LacunosaTown_Movement_JuniperBiancaArrival_Player_1
    ActorCommandWait

L_0D8E:
    // "Whether you believe it or not\nis up to you...[f000]븁\u0000\nBut even now, the people of this town\nstay inside after dark.[f000]븁\u0000\nThe old stories and legends\ncontinue to influence our lives."
    ParentActorMessage MSGFILE_SCRIPT, LacunosaTown_Text_WhetherBelieveNotUp, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_0DB0

L_0DA2:
    // "Oh, fine, fine.\nCome back again when you have time."
    ParentActorMessage MSGFILE_SCRIPT, LacunosaTown_Text_OhFineFineCome, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_0DB0:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

LacunosaTown_Npc_BackersF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Welcome to Lacunosa Town.[f000]븁\u0000\nIn this town, people live as methodically\nas clockwork from morning to night.[f000]븁\u0000\nIf you live your life soaking up sunlight,\nyou can sleep very well at night."
    ParentActorMessage MSGFILE_SCRIPT, LacunosaTown_Text_WelcomeLacunosaTownTown, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

LacunosaTown_Npc_SchoolKidM:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The big scary monster that\ncomes out at night is[f000]븀\u0000\na Pokémon, right?[f000]븁\u0000\nIt must be a really scary Pokémon\nif everyone believes the legend[f000]븀\u0000\nand follows these rules..."
    ParentActorMessage MSGFILE_SCRIPT, LacunosaTown_Text_BigScaryMonsterComes, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

LacunosaTown_Npc_BlackBelt:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0E1D
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "My grandma's stories were\nreally about Kyurem, it seems.[f000]븁\u0000\nI guess old stories sometimes\nhave a kernel of truth to them."
    ParentActorMessage MSGFILE_SCRIPT, LacunosaTown_Text_GrandmasStoriesWereReally, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0E31

L_0E1D:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "My granny loves old stories![f000]븁\u0000\nI'm always having to listen\nto her really, really long stories."
    ParentActorMessage MSGFILE_SCRIPT, LacunosaTown_Text_GrannyLovesOldStories, 0, 0
    LastKeyWait
    ActorMessageClose

L_0E31:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

LacunosaTown_Npc_ParasolLady:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "There are a lot of people in the world,\nand there are just as many different[f000]븀\u0000\ncharacteristics and ideas."
    ParentActorMessage MSGFILE_SCRIPT, LacunosaTown_Text_ThereLotPeopleWorld, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

LacunosaTown_Npc_Policeman:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0E82
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "So the reason nobody goes outside\nat night and it's so peaceful[f000]븀\u0000\nis because of a Pokémon?[f000]븀\u0000\nI don't know how to feel about that!"
    ParentActorMessage MSGFILE_SCRIPT, LacunosaTown_Text_ReasonNobodyGoesOutside, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0E96

L_0E82:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I don't have anything to do ever since\nI took a post here.[f000]븁\u0000\nSince nobody goes outside at night,\nit's very peaceful."
    ParentActorMessage MSGFILE_SCRIPT, LacunosaTown_Text_DontHaveAnythingEver, 0, 0
    LastKeyWait
    ActorMessageClose

L_0E96:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

LacunosaTown_Npc_PokemonCry:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 572, 0
    // "Gahoo! Gahoo!"
    ParentActorMessage MSGFILE_SCRIPT, LacunosaTown_Text_GahooGahoo, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

LacunosaTown_Npc_PokemonBreeder:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "My Pokémon just runs around on its own.\nMaybe it doesn't need a Trainer?"
    ParentActorMessage MSGFILE_SCRIPT, LacunosaTown_Text_PokemonJustRunsAround, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    Move MOVEMENT_WALK_RIGHT_8F, 6
    MoveEnd
    Move MOVEMENT_WALK_RIGHT_8F, 6
    MoveEnd

LacunosaTown_Movement_JuniperBiancaArrival_Npc6_1:
    Move MOVEMENT_WALK_LEFT_8F, 13
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

LacunosaTown_Movement_JuniperBiancaArrival_Npc9_2:
    Move MOVEMENT_WAIT_16F, 2
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 11
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

LacunosaTown_Movement_JuniperBiancaArrival_Player_4:
    Move MOVEMENT_WALK_LEFT_8F, 14
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_8F, 8
    MoveEnd
    Move MOVEMENT_WALK_DOWN_8F, 8
    MoveEnd

LacunosaTown_Movement_JuniperBiancaArrival_Npc6_2:
    Move MOVEMENT_WALK_UP_8F, 10
    Move MOVEMENT_WALK_LEFT_8F, 18
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

LacunosaTown_Movement_JuniperBiancaArrival_Npc9_3:
    Move MOVEMENT_WAIT_16F, 2
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_UP_8F, 10
    Move MOVEMENT_WALK_LEFT_8F, 16
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

LacunosaTown_Movement_JuniperBiancaArrival_Player_5:
    Move MOVEMENT_WALK_UP_8F, 12
    Move MOVEMENT_WALK_LEFT_8F, 17
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

LacunosaTown_Movement_JuniperBiancaTalk_Npc6_4:
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 4
    MoveEnd

LacunosaTown_Movement_JuniperBiancaTalk_Npc9:
    Move MOVEMENT_WALK_DOWN_4F, 4
    MoveEnd

LacunosaTown_Movement_ZinzolinChallenge_Npc10:
    Move MOVEMENT_WALK_RIGHT_8F, 6
    MoveEnd

LacunosaTown_Movement_ZinzolinChallenge_Npc12_1:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

LacunosaTown_Movement_JuniperBiancaArrival_Player_1:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

LacunosaTown_Movement_JuniperBiancaArrival_Player_3:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

LacunosaTown_Movement_JuniperBiancaArrival_Npc9_1:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

LacunosaTown_Movement_RivalReady_Player:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd

LacunosaTown_Movement_ZinzolinChallenge_Player:
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

LacunosaTown_Movement_JuniperBiancaArrival_Npc6_3:
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_FACE_UP, 1
    MoveEnd

LacunosaTown_Movement_JuniperBiancaTalk_Npc6_3:
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

LacunosaTown_Movement_JuniperBiancaTalk_Npc6_1:
    Move MOVEMENT_FACE_LEFT, 1
    MoveEnd
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd

LacunosaTown_Movement_JuniperBiancaArrival_Player_2:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd

LacunosaTown_Movement_JuniperBiancaTalk_Npc6_2:
    Move MOVEMENT_DASH_UP_6F, 1
    MoveEnd
    Move MOVEMENT_STAY_IDLE_8F, 1
    MoveEnd

LacunosaTown_Movement_ZinzolinChallenge_Npc12_2:
    Move MOVEMENT_STAY_WALK_32F_40F, 1
    MoveEnd
