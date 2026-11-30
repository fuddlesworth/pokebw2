#include "asm/field_script.inc"
#include "text/script/chargestone_cave_5.h"

    ScriptEntry ChargestoneCave5_Event_TeamPlasmaNScene
    ScriptEntriesEnd

ChargestoneCave5_Event_TeamPlasmaNScene:
    ActorsPauseAll
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0xed000, 0x98000, 0x67000, 0x138000, 1
    EvCameraWait
    ActorCommandExec 255, ChargestoneCave5_Movement_TeamPlasmaNScene_Player
    ActorCommandWait
    FadeInBlackQ
    EvCameraReturn 60
    EvCameraWait
    FadeWait
    VMSleep 45
    ActorCommandExec 0, ChargestoneCave5_Movement_TeamPlasmaNScene_Npc0_1
    ActorCommandWait
    // "N: [f000]븉\u0001\u0001Thank you, my friend.[f000]븁\u0000\nReturn to the peaceful\nlife you lived before.[f000]븉\u0001\u0000[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, ChargestoneCave5_Text_NThankFriendReturn, 0, 1, 0
    MessageWindowCloseAll
    VMSleep 30
    ActorCommandExec 1, ChargestoneCave5_Movement_TeamPlasmaNScene_Npc1_1
    ActorCommandWait
    ActorCommandExec 1, ChargestoneCave5_Movement_TeamPlasmaNScene_Npc1_2
    ActorCommandWait
    VMSleep 30
    ActorCommandExec 1, ChargestoneCave5_Movement_TeamPlasmaNScene_Npc1_3
    ActorCommandWait
    // "Grunt: Lord N.\nWhy are you releasing your Pokémon?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, ChargestoneCave5_Text_GruntLordNWhy, 1, 0, 0
    MessageWindowCloseAll
    VMSleep 30
    ActorCommandExec 0, ChargestoneCave5_Movement_TeamPlasmaNScene_Npc0_2
    ActorCommandWait
    ActorCommandExec 1, ChargestoneCave5_Movement_TeamPlasmaNScene_Npc1_4
    ActorCommandWait
    VMSleep 30
    // "N: [f000]븉\u0001\u0001I can't...[f000]븁\u0000\nI just can't keep Pokémon\nconfined in Poké Balls![f000]븁\u0000\nAlso, if they stay with their Trainers,\nPokémon will battle,[f000]븀\u0000\nand they will be hurt...[f000]븁\u0000\nEven if it is for changing the\nworld to protect Pokémon...[f000]븁\u0000\nIt's too hard for me to put\nthem through such pain...[f000]븉\u0001\u0000[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, ChargestoneCave5_Text_NCantJustCant, 0, 1, 0
    MessageWindowCloseAll
    // "Grunt: But...[f000]븁\u0000\nEver since we were young,\nwe've caught Pokémon and[f000]븀\u0000\nmade them battle.[f000]븁\u0000\nThat's just how the world\nworks, isn't it?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, ChargestoneCave5_Text_GruntButEverSince, 1, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, ChargestoneCave5_Movement_TeamPlasmaNScene_Npc0_3
    ActorCommandWait
    ActorCommandExec 0, ChargestoneCave5_Movement_TeamPlasmaNScene_Npc0_4
    ActorCommandWait
    // "N: [f000]븉\u0001\u0001Who decided that catching Pokémon\nand making them battle each other[f000]븀\u0000\nis how the world works?[f000]븁\u0000\nThat wasn't how things were\nbefore Poké Balls were invented...[f000]븁\u0000\nThe rules that govern\nthis world are wrong![f000]븉\u0001\u0000[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, ChargestoneCave5_Text_NWhoDecidedCatching, 0, 1, 0
    MessageWindowCloseAll
    ActorCommandExec 1, ChargestoneCave5_Movement_TeamPlasmaNScene_Npc1_5
    ActorCommandWait
    ActorCommandExec 1, ChargestoneCave5_Movement_TeamPlasmaNScene_Npc1_6
    ActorCommandWait
    // "Grunt: Th-that's true...[f000]븁\u0000\nWell, I guess I'll let\nmy Pokémon go, then.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, ChargestoneCave5_Text_GruntThThatsTrue, 1, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 1, 9, 17, 1, 8, 0
    ActorCommandWait
    ActorCommandExec 0, ChargestoneCave5_Movement_TeamPlasmaNScene_Npc0_5
    ActorCommandWait
    // "N: [f000]븉\u0001\u0001Not yet!\nThe world hasn't changed yet![f000]븁\u0000\nThe time to free your Pokémon\nwill be when I befriend the Unova region's[f000]븀\u0000\nlegendary Dragon-type Pokémon,[f000]븀\u0000\nsurpass the Champion,[f000]븀\u0000\nand become the hero![f000]븉\u0001\u0000[f000]븁\u0000"
    // "N: [f000]븉\u0001\u0001Not yet!\nThe world hasn't changed yet![f000]븁\u0000\nThe time to free your Pokémon\nwill be when I befriend the Unova region's[f000]븀\u0000\nlegendary Dragon-type Pokémon,[f000]븀\u0000\nsurpass the Champion,[f000]븀\u0000\nand become the hero![f000]븉\u0001\u0000[f000]븁\u0000"
    ActorMessageVersioned 1024, ChargestoneCave5_Text_NNotYetWorld_2, ChargestoneCave5_Text_NNotYetWorld, 0, 1, 0
    MessageWindowCloseAll
    ActorCommandExec 1, ChargestoneCave5_Movement_TeamPlasmaNScene_Npc0_3
    ActorCommandWait
    // "Grunt: Well then, I'll\nhead to the next destination.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, ChargestoneCave5_Text_GruntWellThenIll, 1, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 1, ChargestoneCave5_Movement_TeamPlasmaNScene_Npc1_7
    VMSleep 8
    ActorCommandExec 0, ChargestoneCave5_Movement_TeamPlasmaNScene_Npc0_6
    ActorCommandWait
    ActorDelete 1
    // "[f000]븉\u0001\u0001I will separate Pokémon and people, and\nblack and white will be clearly distinct![f000]븁\u0000\nOnly then will Pokémon become\nperfect beings![f000]븁\u0000\nBut then why...[f000]븁\u0000\nWhy did those Pokémon\nseem so sad to leave me?[f000]븉\u0001\u0000[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, ChargestoneCave5_Text_WillSeparatePokemonPeople, 0, 1, 0
    MessageWindowCloseAll
    ActorCommandExec 0, ChargestoneCave5_Movement_TeamPlasmaNScene_Npc0_7
    ActorCommandWait
    WordSetMemoryLinkPlayerName 0, 0
    // "[f000]븉\u0001\u0001[f000]Ā\u0001\u0000![f000]븁\u0000\nIs it because of that Trainer\nthat my heart wavers now?[f000]븁\u0000\nWere the words of the Pokémon\nin Accumula Town really true?[f000]븁\u0000\nDoes that mean [f000]Ā\u0001\u0000\nis an ideal Trainer?[f000]븉\u0001\u0000[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, ChargestoneCave5_Text_BecauseTrainerHeartWavers, 0, 1, 0
    MessageWindowCloseAll
    ActorCommandExec 0, ChargestoneCave5_Movement_TeamPlasmaNScene_Npc0_8
    ActorCommandWait
    // "[f000]븉\u0001\u0001The cries of the suffering\nPokémon filling that room...[f000]븁\u0000\nThe borderline between Pokémon\nand humans...[f000]븁\u0000\nI exist on that line.\nI live in the margins between everyone,[f000]븀\u0000\nso I will save them![f000]븀\u0000\nI will change the world![f000]븁\u0000\nAnd to that end, I must\nfight to the finish with [f000]Ā\u0001\u0000![f000]븉\u0001\u0000[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, ChargestoneCave5_Text_CriesSufferingPokemonFilling, 0, 1, 0
    MessageWindowCloseAll
    ActorWalkRoute 0, 16, 13, 1, 8, 1
    EvCameraMoveTo 9688, 0, 0xed000, 0x98000, 0x67000, 0x138000, 30
    FadeOutBlack
    FadeWait
    EvCameraWait
    ActorCommandWait
    EvCameraRebind
    EvCameraEnd
    RTReserveScript SCRIPT_ID(PokemonCenter_Global_BattlePoints)
    WorkCmpConst EVENT_WORK_0x4192, 8
    VMJumpIf CMP_EQ, L_01EF
    VMJump L_0201

L_01EF:
    MapChangeCore ZONE_STRIATON_CITY_POKEMON_CENTER, 3, 0, 13, 0
    VMJump L_04C0

L_0201:
    WorkCmpConst EVENT_WORK_0x4192, 20
    VMJumpIf CMP_EQ, L_0214
    VMJump L_0226

L_0214:
    MapChangeCore ZONE_NACRENE_CITY_POKEMON_CENTER, 3, 0, 13, 0
    VMJump L_04C0

L_0226:
    WorkCmpConst EVENT_WORK_0x4192, 41
    VMJumpIf CMP_EQ, L_0239
    VMJump L_024B

L_0239:
    MapChangeCore ZONE_CASTELIA_CITY_POKEMON_CENTER, 3, 0, 13, 0
    VMJump L_04C0

L_024B:
    WorkCmpConst EVENT_WORK_0x4192, 65
    VMJumpIf CMP_EQ, L_025E
    VMJump L_0270

L_025E:
    MapChangeCore ZONE_NIMBASA_CITY_POKEMON_CENTER, 3, 0, 13, 0
    VMJump L_04C0

L_0270:
    WorkCmpConst EVENT_WORK_0x4192, 99
    VMJumpIf CMP_EQ, L_0283
    VMJump L_0295

L_0283:
    MapChangeCore ZONE_DRIFTVEIL_CITY_POKEMON_CENTER, 3, 0, 13, 0
    VMJump L_04C0

L_0295:
    WorkCmpConst EVENT_WORK_0x4192, 109
    VMJumpIf CMP_EQ, L_02A8
    VMJump L_02BA

L_02A8:
    MapChangeCore ZONE_MISTRALTON_CITY_POKEMON_CENTER, 3, 0, 13, 0
    VMJump L_04C0

L_02BA:
    WorkCmpConst EVENT_WORK_0x4192, 115
    VMJumpIf CMP_EQ, L_02CD
    VMJump L_02DF

L_02CD:
    MapChangeCore ZONE_ICIRRUS_CITY_POKEMON_CENTER, 3, 0, 13, 0
    VMJump L_04C0

L_02DF:
    WorkCmpConst EVENT_WORK_0x4192, 122
    VMJumpIf CMP_EQ, L_02F2
    VMJump L_0304

L_02F2:
    MapChangeCore ZONE_OPELUCID_CITY_POKEMON_CENTER, 3, 0, 13, 0
    VMJump L_04C0

L_0304:
    WorkCmpConst EVENT_WORK_0x4192, 146
    VMJumpIf CMP_EQ, L_0317
    VMJump L_0329

L_0317:
    MapChangeCore ZONE_POKEMON_LEAGUE_11, 3, 0, 13, 0
    VMJump L_04C0

L_0329:
    WorkCmpConst EVENT_WORK_0x4192, 1
    VMJumpIf CMP_EQ, L_033C
    VMJump L_034E

L_033C:
    MapChangeCore ZONE_BLACK_CITY_POKEMON_CENTER, 3, 0, 13, 0
    VMJump L_04C0

L_034E:
    WorkCmpConst EVENT_WORK_0x4192, 425
    VMJumpIf CMP_EQ, L_0361
    VMJump L_0373

L_0361:
    MapChangeCore ZONE_WHITE_FOREST_POKEMON_CENTER, 3, 0, 13, 0
    VMJump L_04C0

L_0373:
    WorkCmpConst EVENT_WORK_0x4192, 435
    VMJumpIf CMP_EQ, L_0386
    VMJump L_0398

L_0386:
    MapChangeCore ZONE_ASPERTIA_CITY_POKEMON_CENTER, 3, 0, 13, 0
    VMJump L_04C0

L_0398:
    WorkCmpConst EVENT_WORK_0x4192, 454
    VMJumpIf CMP_EQ, L_03AB
    VMJump L_03BD

L_03AB:
    MapChangeCore ZONE_VIRBANK_CITY_POKEMON_CENTER, 3, 0, 13, 0
    VMJump L_04C0

L_03BD:
    WorkCmpConst EVENT_WORK_0x4192, 472
    VMJumpIf CMP_EQ, L_03D0
    VMJump L_03E2

L_03D0:
    MapChangeCore ZONE_HUMILAU_CITY_POKEMON_CENTER, 3, 0, 13, 0
    VMJump L_04C0

L_03E2:
    WorkCmpConst EVENT_WORK_0x4192, 398
    VMJumpIf CMP_EQ, L_03F5
    VMJump L_0407

L_03F5:
    MapChangeCore ZONE_ACCUMULA_TOWN_POKEMON_CENTER, 3, 0, 13, 0
    VMJump L_04C0

L_0407:
    WorkCmpConst EVENT_WORK_0x4192, 407
    VMJumpIf CMP_EQ, L_041A
    VMJump L_042C

L_041A:
    MapChangeCore ZONE_LACUNOSA_TOWN_POKEMON_CENTER, 3, 0, 13, 0
    VMJump L_04C0

L_042C:
    WorkCmpConst EVENT_WORK_0x4192, 413
    VMJumpIf CMP_EQ, L_043F
    VMJump L_0451

L_043F:
    MapChangeCore ZONE_UNDELLA_TOWN_POKEMON_CENTER, 3, 0, 13, 0
    VMJump L_04C0

L_0451:
    WorkCmpConst EVENT_WORK_0x4192, 443
    VMJumpIf CMP_EQ, L_0464
    VMJump L_0476

L_0464:
    MapChangeCore ZONE_FLOCCESY_TOWN_POKEMON_CENTER, 3, 0, 13, 0
    VMJump L_04C0

L_0476:
    WorkCmpConst EVENT_WORK_0x4192, 460
    VMJumpIf CMP_EQ, L_0489
    VMJump L_049B

L_0489:
    MapChangeCore ZONE_LENTIMAS_TOWN_POKEMON_CENTER, 3, 0, 13, 0
    VMJump L_04C0

L_049B:
    WorkCmpConst EVENT_WORK_0x4192, 602
    VMJumpIf CMP_EQ, L_04AE
    VMJump L_04C0

L_04AE:
    MapChangeCore ZONE_VICTORY_ROAD_27, 3, 0, 13, 0
    VMJump L_04C0

L_04C0:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

ChargestoneCave5_Movement_TeamPlasmaNScene_Npc1_3:
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

ChargestoneCave5_Movement_TeamPlasmaNScene_Npc0_1:
    Move MOVEMENT_WALK_UP_16F, 1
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

ChargestoneCave5_Movement_TeamPlasmaNScene_Npc1_4:
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd

ChargestoneCave5_Movement_TeamPlasmaNScene_Npc0_6:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

ChargestoneCave5_Movement_TeamPlasmaNScene_Npc0_3:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

ChargestoneCave5_Movement_TeamPlasmaNScene_Npc1_1:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

ChargestoneCave5_Movement_TeamPlasmaNScene_Npc1_5:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd

ChargestoneCave5_Movement_TeamPlasmaNScene_Npc1_2:
    Move MOVEMENT_DASH_UP_6F, 1
    MoveEnd
    Move MOVEMENT_STAY_IDLE_8F, 1
    MoveEnd
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_STAY_WALK_22F_INIT, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd

ChargestoneCave5_Movement_TeamPlasmaNScene_Player:
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    MoveEnd

ChargestoneCave5_Movement_TeamPlasmaNScene_Npc0_4:
    Move MOVEMENT_ANIM_WAIT_END_INIT10_SE, 1
    MoveEnd

ChargestoneCave5_Movement_TeamPlasmaNScene_Npc0_2:
    Move MOVEMENT_WALK_RIGHT_16F, 2
    MoveEnd

ChargestoneCave5_Movement_TeamPlasmaNScene_Npc1_6:
    Move MOVEMENT_STAY_WALK_RIGHT_4F, 4
    MoveEnd

ChargestoneCave5_Movement_TeamPlasmaNScene_Npc0_5:
    Move MOVEMENT_WALK_LEFT_16F, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_ANIM_WAIT_END_INIT10_SE, 1
    MoveEnd

ChargestoneCave5_Movement_TeamPlasmaNScene_Npc1_7:
    Move MOVEMENT_WALK_UP_8F, 4
    Move MOVEMENT_WALK_RIGHT_8F, 7
    Move MOVEMENT_WALK_UP_8F, 5
    MoveEnd

ChargestoneCave5_Movement_TeamPlasmaNScene_Npc0_7:
    Move MOVEMENT_WALK_DOWN_16F, 1
    Move MOVEMENT_ANIM_WAIT_END_INIT10_SE, 1
    MoveEnd

ChargestoneCave5_Movement_TeamPlasmaNScene_Npc0_8:
    Move MOVEMENT_WALK_LEFT_16F, 1
    MoveEnd
