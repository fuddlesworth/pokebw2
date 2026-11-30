#include "asm/field_script.inc"
#include "text/script/plasma_frigate_5.h"

    ScriptEntry PlasmaFrigate5_Init_Empty
    ScriptEntry PlasmaFrigate5_Init_EmptySecond
    ScriptEntry PlasmaFrigate5_Init_EmptyThird
    ScriptEntry PlasmaFrigate5_Trigger_ZinzolinScene
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0

L_002A:
    GameGetVersion 0x8020
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0051
    ObjInitWarpGPosition 1, 0, 0, 0
    VMJump L_005B

L_0051:
    ObjInitWarpGPosition 0, 0, 0, 0

L_005B:
    VMReturn

PlasmaFrigate5_Init_Empty:
    VMCall L_002A
    VMHalt

PlasmaFrigate5_Init_EmptySecond:
    VMHalt

PlasmaFrigate5_Init_EmptyThird:
    VMCall L_002A
    VMHalt

PlasmaFrigate5_Trigger_ZinzolinScene:
    ActorsPauseAll
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    FlagReset EVENT_FLAG_PLASMA_FRIGATE_5_HIDE_ZINZOLIN_SCENE_ACTORS
    FlagReset EVENT_FLAG_PLASMA_FRIGATE_5_HIDE_SHADOW_TRIAD_SCENE
    PlayerGetGPosition 0x8022, 0x8023
    BGMPlayPush SEQ_BGM_E_7_SAGE
    ActorCommandExec 4, PlasmaFrigate5_Movement_ZinzolinScene_TeamPlasmaGruntM_1
    ActorCommandWait
    // "Zinzolin: You're an impressive\nTrainer to have made it this far.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate5_Text_ZinzolinYoureImpressiveTrainer, 1, 3, 0
    MessageWindowCloseAll
    VMStackPush 0x8022
    VMStackPushConst 11
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00C2
    ActorCommandExec 255, PlasmaFrigate5_Movement_ZinzolinScene_Player_1
    VMJump L_00DD

L_00C2:
    VMStackPush 0x8022
    VMStackPushConst 13
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00DD
    ActorCommandExec 255, PlasmaFrigate5_Movement_ZinzolinScene_Player_2

L_00DD:
    ActorCommandWait
    ActorCommandExec 1, PlasmaFrigate5_Movement_ZinzolinScene_TeamPlasmaGruntM_1
    ActorCommandWait
    // "Since you went to such trouble\nto come here, I'll show you something.[f000]븁\u0000\nThis is...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate5_Text_SinceWentSuchTrouble, 1, 3, 0
    MessageWindowCloseAll
    ActorCommandExec 1, PlasmaFrigate5_Movement_ZinzolinScene_Npc1
    ActorCommandWait
    // "The legendary Pokémon of ice!\nIts name is Kyurem![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate5_Text_LegendaryPokemonIceIts, 1, 3, 1
    ActorMessageClose
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0x9d000, 0xc8000, 0, 0xfc000, 24
    EvCameraWait
    VMSleep 12
    PVPlay 646, 0
    // "Haaahraa..."
    ScreamMessage PlasmaFrigate5_Text_Haaahraa, 2
    PVWait
    MessageWaitAdvance
    InfoMessageClose
    EvCameraMoveToDefault 32
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    // "The ice missiles we fired\ninto Opelucid City were[f000]븀\u0000\ncreated with Kyurem's power[f000]븀\u0000\nand Team Plasma's technology![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate5_Text_IceMissilesWeFired, 1, 3, 0
    MessageWindowCloseAll
    ActorCommandExec 1, PlasmaFrigate5_Movement_ZinzolinScene_TeamPlasmaGruntM_1
    ActorCommandWait
    // "Well...[f000]븁\u0000\nYou could become a\nthreat to Team Plasma,[f000]븀\u0000\nso we will eliminate you here![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate5_Text_WellCouldBecomeThreat, 1, 3, 0
    MessageWindowCloseAll
    VMSleep 12
    ActorNew 12, 20, 0, 251, 291, 0
    ActorCommandExec 251, PlasmaFrigate5_Movement_ZinzolinScene_Npc251_1
    ActorCommandWait
    // "Not with me around, you won't![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate5_Text_NotAroundWont, 251, 6, 0
    MessageWindowCloseAll
    ActorCommandExec 251, PlasmaFrigate5_Movement_ZinzolinScene_Npc251_2
    VMSleep 4
    ActorCommandExec 255, PlasmaFrigate5_Movement_ZinzolinScene_Player_3
    ActorCommandWait
    // "Thanks for removing the barrier!\nThat was a big help![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate5_Text_ThanksRemovingBarrierBig, 251, 6, 0
    MessageWindowCloseAll
    // "Zinzolin: Hmph!\nWe'll simply eliminate both of you![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate5_Text_ZinzolinHmphWellSimply, 1, 3, 0
    MessageWindowCloseAll
    ActorCommandExec 251, PlasmaFrigate5_Movement_ZinzolinScene_Npc251_3
    ActorCommandExec 255, PlasmaFrigate5_Movement_ZinzolinScene_Npc251_3
    ActorCommandExec 4, PlasmaFrigate5_Movement_ZinzolinScene_TeamPlasmaGruntM_2
    ActorCommandWait
    ActorCommandExec 255, PlasmaFrigate5_Movement_ZinzolinScene_Player_2
    ActorCommandWait
    VMStackPush EVENT_WORK_STARTER
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0215
    CallTrainerMultiBattle 794, 797, 347, 0
    VMJump L_0242

L_0215:
    VMStackPush EVENT_WORK_STARTER
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0238
    CallTrainerMultiBattle 795, 797, 347, 0
    VMJump L_0242

L_0238:
    CallTrainerMultiBattle 796, 797, 347, 0

L_0242:
    VMCall L_0358
    // "[f000]Ā\u0001\u0001: I'm not going\nto lose to Team Plasma![f000]븁\u0000\nBy the way, what is this place?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate5_Text_ImNotGoingLose, 251, 6, 0
    MessageWindowCloseAll
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    ActorCommandExec 251, PlasmaFrigate5_Movement_ZinzolinScene_Npc251_4
    ActorCommandWait
    // "That Pokémon...[f000]븁\u0000\nIt's so icy...[f000]븁\u0000\nCould that be the source of\nthe attack on Opelucid City?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate5_Text_PokemonItsIcyCould, 251, 6, 0
    MessageWindowCloseAll
    // "Zinzolin: Hmph. You're a smarter\nTrainer than I expected.[f000]븁\u0000\nIf you've got that much sense,\nwhy did you do something as[f000]븀\u0000\ndangerous as sneaking into our base?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate5_Text_ZinzolinHmphYoureSmarter, 1, 3, 0
    MessageWindowCloseAll
    // "[f000]Ā\u0001\u0001: That should be obvious![f000]븁\u0000\nI'll do whatever it takes to get\nmy sister's Pokémon back![f000]븁\u0000\nAre YOU the one who stole a\nPurrloin in Aspertia five years ago?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate5_Text_ShouldObviousIllWhatever, 251, 6, 0
    MessageWindowCloseAll
    // "Zinzolin: If it's just a Purrloin,\nsomeone probably stole it[f000]븀\u0000\nand is using it.[f000]븁\u0000\nWhy can't you understand?[f000]븁\u0000\nThere are other Purrloin.\nWhy are you so fixated on this one?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate5_Text_ZinzolinIfItsJust, 1, 3, 0
    MessageWindowCloseAll
    // "[f000]Ā\u0001\u0001: That's the ONLY Purrloin\nin the world that my late grandpa[f000]븀\u0000\ncaught for my little sister![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate5_Text_ThatsOnlyPurrloinWorld, 251, 6, 0
    MessageWindowCloseAll
    // "Zinzolin: An individual's feelings...[f000]븁\u0000\nTo you, that's probably a\nmatter of great importance.[f000]븁\u0000\nBut from the perspective of other\npeople, it is a trifling matter indeed.[f000]븁\u0000\nCompare those feelings against\nthe majesty of this ship![f000]븁\u0000\nThis ship itself is a device that\nuses the Pokémon Kyurem's power![f000]븁\u0000\nWith this ship, this time we will\nconquer Unova![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate5_Text_ZinzolinIndividualsFeelingsThats, 1, 3, 0
    // "It looks like Kyurem\nhas fully recovered.[f000]븁\u0000\nWe'll put the DNA Splicers\nto good use.[f000]븁\u0000\nI'll let you take care of them,\nShadow Triad![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate5_Text_LooksLikeKyuremHas, 1, 3, 0
    MessageWindowCloseAll
    // "[f000]Ā\u0001\u0001: Don't mess with me!\nYou were the one who lost![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate5_Text_DontMessWereOne, 251, 6, 0
    MessageWindowCloseAll
    ActorAdd 2
    ActorAdd 3
    ActorCommandExec 2, PlasmaFrigate5_Movement_ZinzolinScene_Npc2
    ActorCommandExec 3, PlasmaFrigate5_Movement_ZinzolinScene_Npc2
    VMSleep 8
    ActorCommandExec 255, PlasmaFrigate5_Movement_ZinzolinScene_Npc251_2
    ActorCommandExec 251, PlasmaFrigate5_Movement_ZinzolinScene_Player_3
    ActorCommandWait
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_5_HIDE_ZINZOLIN_SCENE_ACTORS
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_5_HIDE_SHADOW_TRIAD_SCENE
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_5_ZINZOLIN_SCENE_STATE, 2
    FlagReset EVENT_FLAG_ROUTE_21_HIDE_RIVAL_SCENE
    WorkSetConst EVENT_WORK_ROUTE_21_GANGPLANK_STATE, 4
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_LOCATION, 2
    MapReplaceSetEvent 5, 0, 0
    MapReplaceSetEvent 6, 0, 0
    FadeOutBlackQ
    BGMFadeOut 6
    FadeWait
    FieldClose
    Call3DDemo 13, 0
    FieldOpen
    RTReserveScript SCRIPT_ID(Route21_Event_KyuremChasm)
    MapChangeCore ZONE_ROUTE_21, 798, 65531, 242, 3
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_0358:
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0392
    PokemonPartyGetCount 0x8008, 2
    VMStackPush 0x8008
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_038A
    PokemonPartyRecoverAll

L_038A:
    CallTrainerBattleEnd
    VMJump L_0398

L_0392:
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_5_HIDE_SHADOW_TRIAD_SCENE
    CallTrainerLose

L_0398:
    VMReturn
    .balign 4, 0

PlasmaFrigate5_Movement_ZinzolinScene_Player_1:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

PlasmaFrigate5_Movement_ZinzolinScene_Player_2:
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

PlasmaFrigate5_Movement_ZinzolinScene_Npc1:
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_LEFT_16F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd
    Move MOVEMENT_WALK_RIGHT_16F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

PlasmaFrigate5_Movement_ZinzolinScene_TeamPlasmaGruntM_2:
    Move MOVEMENT_WALK_LEFT_8F, 3
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
    MessagePlaceSignClose
    VMNop2
    VMStackAdd
    VMHalt
    .byte 0xfe
    .balign 4, 0

PlasmaFrigate5_Movement_ZinzolinScene_Npc251_1:
    Move MOVEMENT_CLEAR_HIDDEN_FLAG, 1
    Move MOVEMENT_WALK_RIGHT_4F, 1
    Move MOVEMENT_WALK_UP_4F, 2
    MoveEnd
    WorkOr 1, 16
    VMHalt
    WorkOr 1, 16
    VMHalt
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_RIGHT_16F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

PlasmaFrigate5_Movement_ZinzolinScene_Npc2:
    Move MOVEMENT_ANIM_WAIT_END_INIT12_ANIM_WAIT_END_STOP, 1
    MoveEnd
    Move MOVEMENT_ANIM_WAIT_END_INIT12_ANIM_WAIT_END, 1
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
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

PlasmaFrigate5_Movement_ZinzolinScene_Npc251_3:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

PlasmaFrigate5_Movement_ZinzolinScene_TeamPlasmaGruntM_1:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

PlasmaFrigate5_Movement_ZinzolinScene_Npc251_2:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

PlasmaFrigate5_Movement_ZinzolinScene_Player_3:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

PlasmaFrigate5_Movement_ZinzolinScene_Npc251_4:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_32F_40F, 1
    MoveEnd
