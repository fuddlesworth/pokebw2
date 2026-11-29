// The script VM's own commands (0x00 to 0x32), the readers of their arguments, and the table of every field script
// command (a descriptive name). Function and data names from swan (https://github.com/ds-pokemon-hacking/swan,
// GPL-3.0)
//
// The tables' place here is inferred from MWCC's size sort: VM_CMP_LUT is read only here, the larger tables after it
// can't be script_plugin.c's, which starts with 2-byte tables, and EVCMD_MAX counts EVCMD_TABLE

#include "types.h"
#include "constants/field_script.h"
#include "entralink/entralink_entree_scripts.h"
#include "entralink/entralink_pdw_postman.h"
#include "entralink/funfest/funfest_script_command_funfest.h"
#include "entralink/hidden_hollow/hidden_hollow.h"
#include "field/actor/actor_animation.h"
#include "field/actor/actor_pair_system.h"
#include "field/effect/effect_wipe_3d_obj.h"
#include "field/event/event_phrase_input.h"
#include "field/event/event_pleasure_boat.h"
#include "field/event/event_survey.h"
#include "field/gimmick/gimmick_gate.h"
#include "field/player/player_state.h"
#include "field/script/script.h"
#include "field/script/script_command_actor_move.h"
#include "field/script/script_command_build_model.h"
#include "field/script/script_command_camera.h"
#include "field/script/script_command_download_data.h"
#include "field/script/script_command_encounter.h"
#include "field/script/script_command_entree_forest.h"
#include "field/script/script_command_fade.h"
#include "field/script/script_command_field.h"
#include "field/script/script_command_field_actor.h"
#include "field/script/script_command_field_battle.h"
#include "field/script/script_command_field_move.h"
#include "field/script/script_command_game_state.h"
#include "field/script/script_command_gym.h"
#include "field/script/script_command_hidden_hollow.h"
#include "field/script/script_command_hollow_rival.h"
#include "field/script/script_command_item.h"
#include "field/script/script_command_join_avenue_store.h"
#include "field/script/script_command_key_system.h"
#include "field/script/script_command_map_change.h"
#include "field/script/script_command_medal.h"
#include "field/script/script_command_menu.h"
#include "field/script/script_command_message.h"
#include "field/script/script_command_misc.h"
#include "field/script/script_command_musical.h"
#include "field/script/script_command_net.h"
#include "field/script/script_command_pedometer.h"
#include "field/script/script_command_pep_quiz.h"
#include "field/script/script_command_place_name.h"
#include "field/script/script_command_pokemon.h"
#include "field/script/script_command_pokemon_display.h"
#include "field/script/script_command_pokemon_misc.h"
#include "field/script/script_command_proc.h"
#include "field/script/script_command_proc_field.h"
#include "field/script/script_command_save.h"
#include "field/script/script_command_shop.h"
#include "field/script/script_command_sound.h"
#include "field/script/script_command_special_pokemon.h"
#include "field/script/script_command_special_pokemon_gimmick.h"
#include "field/script/script_command_stadium.h"
#include "field/script/script_command_trainer.h"
#include "field/script/script_command_trial_house.h"
#include "field/script/script_command_word.h"
#include "field/script/script_network.h"
#include "gfl/input/input_key.h"
#include "system/game/game_data.h"
#include "system/game/game_event_work.h"
#include "system/game/game_system.h"
#include "system/game/game_vm.h"
#include "system/save_data/save_data_unity_tower.h"
#include "system/sound/sound_event_sound.h"
#include "system/sound/sound_field_sound.h"
#include "system/zone/zone_field_status.h"

// Whether a comparison's result meets each condition of the conditional jumps and calls, by VMCmp's result (less,
// equal, greater)
static const u8 VM_CMP_LUT[][3] = {
    { 1, 0, 0 }, // less
    { 0, 1, 0 }, // equal
    { 0, 0, 1 }, // greater
    { 1, 1, 0 }, // less or equal
    { 0, 1, 1 }, // greater or equal
    { 1, 0, 1 }, // not equal
};

// What finishes each of the script's sub events when it ends, by the IDs of FieldScriptSubEvent_Register
const FieldScriptSubEventFinishFunction FIELD_SCRIPT_SUB_EVENT_FINISH_FUNCS[SCRIPT_SUB_EVENT_MAX] = {
    FieldScriptSubEventFinish_EvCamera,
    FieldScriptSubEventFinish_SystemMessage,
    FieldScriptSubEventFinish_ActorMessage,
    FieldScriptSubEventFinish_InfoMessage,
    FieldScriptSubEventFinish_Sign,
    FieldScriptSubEventFinish_MultiMessage,
    FieldScriptSubEventFinish_CheckerMessage,
    FieldScriptSubEventFinish_NDemo,
    FieldScriptSubEventFinish_Subscreen,
    ActorMessageWindow_CleanupAutoMode,
    FieldScriptSubEventFinish_MEPlayback,
    GameCommPause_Finish,
    ScriptWork_RestoreBgmVolumeEvent,
    FieldScriptSubEventFinish_BGMPlayback,
    NULL,
};

// The field script commands, by their IDs. An ID with no command is NULL: EVCMD_PERM_TABLE allows it at no level, so
// FieldScript_OpcodeGuard stops the script before the VM would call it
const FieldScriptCommand EVCMD_TABLE[] = {
    ScriptCommand_Vm_VMNop,                                        // 0x000
    ScriptCommand_Vm_VMNop2,                                       // 0x001
    ScriptCommand_Vm_VMHalt,                                       // 0x002
    ScriptCommand_Vm_VMSleep,                                      // 0x003
    ScriptCommand_Vm_VMCall,                                       // 0x004
    ScriptCommand_Vm_VMReturn,                                     // 0x005
    ScriptCommand_Vm_DebugPrint,                                   // 0x006
    ScriptCommand_Vm_DebugStack,                                   // 0x007
    ScriptCommand_Vm_VMStackPushConst,                             // 0x008
    ScriptCommand_Vm_VMStackPush,                                  // 0x009
    ScriptCommand_Vm_VMStackPop,                                   // 0x00a
    ScriptCommand_Vm_VMStackDiscard,                               // 0x00b
    ScriptCommand_Vm_VMStackAdd,                                   // 0x00c
    ScriptCommand_Vm_VMStackSub,                                   // 0x00d
    ScriptCommand_Vm_VMStackMul,                                   // 0x00e
    ScriptCommand_Vm_VMStackDiv,                                   // 0x00f
    ScriptCommand_Vm_VMStackPushFlag,                              // 0x010
    ScriptCommand_Vm_VMStackCmp,                                   // 0x011
    ScriptCommand_Vm_WorkAnd,                                      // 0x012
    ScriptCommand_Vm_WorkOr,                                       // 0x013
    ScriptCommand_Vm_VMRegSet8,                                    // 0x014
    ScriptCommand_Vm_VMRegSet32,                                   // 0x015
    ScriptCommand_Vm_VMRegMov,                                     // 0x016
    ScriptCommand_Vm_VMRegCmp8,                                    // 0x017
    ScriptCommand_Vm_VMRegCmpConst8,                               // 0x018
    ScriptCommand_Vm_WorkCmpConst,                                 // 0x019
    ScriptCommand_Vm_WorkCmpWork,                                  // 0x01a
    ScriptCommand_Vm_RTCallGlobalAsync,                            // 0x01b
    ScriptCommand_Vm_RTCallGlobal,                                 // 0x01c
    ScriptCommand_Vm_RTEndGlobal,                                  // 0x01d
    ScriptCommand_Vm_VMJump,                                       // 0x01e
    ScriptCommand_Vm_VMJumpIf,                                     // 0x01f
    ScriptCommand_Vm_VMCallIf,                                     // 0x020
    ScriptCommand_Vm_RTReserveScript,                              // 0x021
    ScriptCommand_Vm_FieldGetContinueFlag,                         // 0x022
    ScriptCommand_Vm_FlagSet,                                      // 0x023
    ScriptCommand_Vm_FlagReset,                                    // 0x024
    ScriptCommand_Vm_FlagGet,                                      // 0x025
    ScriptCommand_Vm_WorkAdd,                                      // 0x026
    ScriptCommand_Vm_WorkSub,                                      // 0x027
    ScriptCommand_Vm_WorkSetConst,                                 // 0x028
    ScriptCommand_Vm_WorkGet,                                      // 0x029
    ScriptCommand_Vm_WorkSet,                                      // 0x02a
    ScriptCommand_Vm_WorkMul,                                      // 0x02b
    ScriptCommand_Vm_WorkDiv,                                      // 0x02c
    ScriptCommand_Vm_WorkMod,                                      // 0x02d
    ScriptCommand_Vm_ActorsPauseAll,                               // 0x02e
    ScriptCommand_Vm_ActorsUnpauseAll,                             // 0x02f
    ScriptCommand_Vm_FinishAllEvents,                              // 0x030
    ScriptCommand_Vm_ABKeyWait,                                    // 0x031
    ScriptCommand_Vm_LastKeyWait,                                  // 0x032
    ScriptCommand_Message_MessageSetAutoscrolls,                   // 0x033
    ScriptCommand_Message_SystemMessage,                           // 0x034
    ScriptCommand_Message_SystemMessageAsync,                      // 0x035
    ScriptCommand_Message_SystemMessageClose,                      // 0x036
    ScriptCommand_Message_MessageSetLoadingSpinner,                // 0x037
    ScriptCommand_Message_InfoMessage,                             // 0x038
    ScriptCommand_Message_InfoMessageClose,                        // 0x039
    ScriptCommand_Message_MultiMessage,                            // 0x03a
    ScriptCommand_Message_MessageWindowCloseNumber,                // 0x03b
    ScriptCommand_Message_ActorMessage,                            // 0x03c
    ScriptCommand_Message_ParentActorMessage,                      // 0x03d
    ScriptCommand_Message_ActorMessageClose,                       // 0x03e
    ScriptCommand_Message_MessageWindowCloseAll,                   // 0x03f
    ScriptCommand_Message_MoneyWindowDisplay,                      // 0x040
    ScriptCommand_Message_MoneyWindowClose,                        // 0x041
    ScriptCommand_Message_MoneyWindowUpdate,                       // 0x042
    ScriptCommand_Message_MessagePlaceSign,                        // 0x043
    ScriptCommand_Message_MessagePlaceSignClose,                   // 0x044
    ScriptCommand_Message_CheckerMessage,                          // 0x045
    ScriptCommand_Message_CheckerMessageClose,                     // 0x046
    ScriptCommand_Menu_YesNoWindow,                                // 0x047
    ScriptCommand_Message_ActorMessageGendered,                    // 0x048
    ScriptCommand_Message_ActorMessageVersioned,                   // 0x049
    ScriptCommand_Message_ScreamMessage,                           // 0x04a
    ScriptCommand_Message_MessageWaitAdvance,                      // 0x04b
    ScriptCommand_Word_WordSetPlayerName,                          // 0x04c
    ScriptCommand_Word_WordSetItemName,                            // 0x04d
    ScriptCommand_Word_WordSetItemNameEx,                          // 0x04e
    ScriptCommand_Word_WordSetItemNameWithArticle,                 // 0x04f
    ScriptCommand_Word_WordSetTMMoveName,                          // 0x050
    ScriptCommand_Word_WordSetMoveName,                            // 0x051
    ScriptCommand_Word_WordSetItemPocketName,                      // 0x052
    ScriptCommand_Word_WordSetPartyPokemonSpecies,                 // 0x053
    ScriptCommand_Word_WordSetPartyPokemonName,                    // 0x054
    ScriptCommand_Word_WordSetDaycarePokemonSpecies,               // 0x055
    ScriptCommand_Word_WordSetPokemonTypeName,                     // 0x056
    ScriptCommand_Word_WordSetPokemonSpecies,                      // 0x057
    ScriptCommand_Word_WordSetPokemonSpeciesWithArticle,           // 0x058
    ScriptCommand_Word_WordSetPlaceName,                           // 0x059
    ScriptCommand_Word_WordSetTrendName,                           // 0x05a
    ScriptCommand_Word_WordSetDaycarePokemonName,                  // 0x05b
    ScriptCommand_Word_WordSetNumber,                              // 0x05c
    ScriptCommand_Musical_WordSetMusicalInfo,                      // 0x05d
    ScriptCommand_Word_WordSetCountry,                             // 0x05e
    ScriptCommand_Word_WordSetHobbyName,                           // 0x05f
    ScriptCommand_Word_WordSetPassPowerName,                       // 0x060
    ScriptCommand_Word_WordSetTrainerClassName,                    // 0x061
    ScriptCommand_Word_WordSetTrainerClassNameWithArticle,         // 0x062
    ScriptCommand_Word_WordSetSurveyAnswer,                        // 0x063
    ScriptCommand_FieldActor_ActorCommandExec,                     // 0x064
    ScriptCommand_FieldActor_ActorCommandWait,                     // 0x065
    ScriptCommand_FieldActor_ActorGetMoveCode,                     // 0x066
    ScriptCommand_FieldActor_ActorGetGPosition,                    // 0x067
    ScriptCommand_FieldActor_PlayerGetGPosition,                   // 0x068
    ScriptCommand_FieldActor_ActorNew,                             // 0x069
    ScriptCommand_FieldActor_ActorGetSpawnFlag,                    // 0x06a
    ScriptCommand_FieldActor_ActorAdd,                             // 0x06b
    ScriptCommand_FieldActor_ActorDelete,                          // 0x06c
    ScriptCommand_FieldActor_ActorSetGPosition,                    // 0x06d
    ScriptCommand_FieldActor_PlayerGetDirection,                   // 0x06e
    ScriptCommand_FieldActor_PlayerGetActorInFront,                // 0x06f
    ScriptCommand_FieldActor_ActorFindByGPosition,                 // 0x070
    ScriptCommand_FieldActor_PlayerGetRailPosition,                // 0x071
    ScriptCommand_FieldActor_ActorGetRailPosition,                 // 0x072
    ScriptCommand_FieldActor_ActorSetMoveCode,                     // 0x073
    ScriptCommand_FieldActor_ActorSetEyeToEye,                     // 0x074
    ScriptCommand_FieldActor_PlayerSetSpecialSequence,             // 0x075
    ScriptCommand_FieldActor_PlayerMoveToYAsync,                   // 0x076
    ScriptCommand_FieldActor_PlayerTurnByTrigger,                  // 0x077
    ScriptCommand_FieldActor_PlayerGetExState,                     // 0x078
    ScriptCommand_FieldActor_ActorGetUserParam,                    // 0x079
    ScriptCommand_FieldActor_ActorPlayRailSlipdown,                // 0x07a
    ScriptCommand_FieldActor_ActorJumpToGPosition,                 // 0x07b
    ScriptCommand_FieldActor_PlayerSetRailPosition,                // 0x07c
    ScriptCommand_FieldActor_ActorSetRailPosition,                 // 0x07d
    ScriptCommand_FieldActor_ActorPlayTeleportSequence,            // 0x07e
    ScriptCommand_Trainer_TrainerEyeGetTrainerID,                  // 0x07f
    ScriptCommand_Trainer_TrainerEyeEventInit,                     // 0x080
    ScriptCommand_Trainer_TrainerEyeEventStart,                    // 0x081
    ScriptCommand_Trainer_TrainerGetActorID,                       // 0x082
    ScriptCommand_Trainer_TrainerEyeGetBattleType,                 // 0x083
    ScriptCommand_Trainer_ActorGetTrainerID,                       // 0x084
    ScriptCommand_Trainer_CallTrainerBattle,                       // 0x085
    ScriptCommand_Trainer_CallTrainerMultiBattle,                  // 0x086, which swan's name numbers 0x085
    ScriptCommand_Message_TrainerSayMessage,                       // 0x087
    ScriptCommand_Trainer_TrainerGetMessageTypes,                  // 0x088
    NULL,                                                          // 0x089
    ScriptCommand_Trainer_TrainerGetBattleType,                    // 0x08a
    ScriptCommand_Trainer_TrainerBGMPlayPush,                      // 0x08b
    ScriptCommand_GameState_CallTrainerLose,                       // 0x08c
    ScriptCommand_GameState_TrainerBattleIsVictory,                // 0x08d
    ScriptCommand_Trainer_CallTrainerBattleEnd,                    // 0x08e
    ScriptCommand_Trainer_TrainerClassBGMPlayPush,                 // 0x08f
    ScriptCommand_Trainer_TrainerBGMPlay,                          // 0x090
    NULL,                                                          // 0x091
    ScriptCommand_Trainer_TrainerGetFieldAction,                   // 0x092
    ScriptCommand_Trainer_TrainerGetPrizeItem,                     // 0x093
    ScriptCommand_Trainer_CallTradedPokemonBattle,                 // 0x094
    ScriptCommand_GameState_TrainerFlagSet,                        // 0x095
    ScriptCommand_GameState_TrainerFlagReset,                      // 0x096
    ScriptCommand_GameState_TrainerFlagGet,                        // 0x097
    ScriptCommand_Sound_BGMPlay,                                   // 0x098
    NULL,                                                          // 0x099
    NULL,                                                          // 0x09a
    ScriptCommand_Sound_BGMIsPlaying,                              // 0x09b
    NULL,                                                          // 0x09c
    NULL,                                                          // 0x09d
    ScriptCommand_Sound_BGMChangeMap,                              // 0x09e
    ScriptCommand_Sound_BGMPlayPush,                               // 0x09f
    ScriptCommand_Sound_BGMWait,                                   // 0x0a0
    ScriptCommand_Sound_BGMPush,                                   // 0x0a1
    ScriptCommand_Sound_BGMPop,                                    // 0x0a2
    ScriptCommand_Sound_InteractiveSoundSwitchEnable,              // 0x0a3
    ScriptCommand_Sound_InteractiveSoundSwitchDisable,             // 0x0a4
    ScriptCommand_Sound_InteractiveSoundSwitchQuery,               // 0x0a5
    ScriptCommand_Sound_SEPlay,                                    // 0x0a6
    ScriptCommand_Sound_SEStop,                                    // 0x0a7
    ScriptCommand_Sound_SEWait,                                    // 0x0a8
    ScriptCommand_Sound_MEPlay,                                    // 0x0a9
    ScriptCommand_Sound_MEWait,                                    // 0x0aa
    ScriptCommand_Sound_PVPlay,                                    // 0x0ab
    ScriptCommand_Sound_PVWait,                                    // 0x0ac
    ScriptCommand_Menu_ListMenuInitCommon,                         // 0x0ad
    ScriptCommand_Menu_ListMenuAnchorTopLeft,                      // 0x0ae
    ScriptCommand_Menu_ListMenuAdd,                                // 0x0af
    ScriptCommand_Menu_ListMenuShow,                               // 0x0b0
    ScriptCommand_Menu_ListMenuShow2,                              // 0x0b1
    ScriptCommand_Menu_ListMenuAnchorTopRight,                     // 0x0b2
    ScriptCommand_Fade_FadeEx,                                     // 0x0b3
    ScriptCommand_Fade_FadeExWait,                                 // 0x0b4
    ScriptCommand_Item_ItemAdd,                                    // 0x0b5
    ScriptCommand_Item_ItemSub,                                    // 0x0b6
    ScriptCommand_Item_ItemCheckSpace,                             // 0x0b7
    ScriptCommand_Item_ItemCheckAmount,                            // 0x0b8
    ScriptCommand_Item_ItemGetCount,                               // 0x0b9
    ScriptCommand_Item_ItemIsTMHM,                                 // 0x0ba
    ScriptCommand_Item_ItemGetPocket,                              // 0x0bb
    ScriptCommand_Encounter_PhenomenonGetItemID,                   // 0x0bc
    ScriptCommand_Item_ItemGetClass,                               // 0x0bd
    ScriptCommand_MapChange_MapChangeFake,                         // 0x0be
    ScriptCommand_MapChange_MapChangeWarpPad,                      // 0x0bf
    ScriptCommand_MapChange_MapChangeWarpRail,                     // 0x0c0
    ScriptCommand_MapChange_MapChangeQuicksand,                    // 0x0c1
    ScriptCommand_MapChange_MapChangeWarp,                         // 0x0c2
    ScriptCommand_MapChange_MapChangeUnionRoom,                    // 0x0c3
    ScriptCommand_MapChange_MapChangeCore,                         // 0x0c4
    ScriptCommand_FieldMove_CallSurf,                              // 0x0c5
    ScriptCommand_FieldMove_CallWaterfall,                         // 0x0c6
    ScriptCommand_FieldMove_CallCut,                               // 0x0c7
    ScriptCommand_FieldMove_CallDiving,                            // 0x0c8
    ScriptCommand_GameState_ConfigToggleKanji,                     // 0x0c9
    ScriptCommand_GameState_ConfigGetKanji,                        // 0x0ca
    ScriptCommand_GameState_Random,                                // 0x0cb
    ScriptCommand_GameState_RTGetTextFile,                         // 0x0cc
    ScriptCommand_GameState_RTCGetDayPart,                         // 0x0cd
    ScriptCommand_GameState_TrainerCardGetStars,                   // 0x0ce
    ScriptCommand_GameState_RTCGetWeekDay,                         // 0x0cf
    ScriptCommand_GameState_RTCGetDate,                            // 0x0d0
    ScriptCommand_GameState_RTCGetTime,                            // 0x0d1
    ScriptCommand_GameState_RTCGetSeason,                          // 0x0d2
    ScriptCommand_GameState_RTGetZoneID,                           // 0x0d3
    ScriptCommand_GameState_TrainerCardGetBirthDate,               // 0x0d4
    ScriptCommand_GameState_TrainerCardHasBadge,                   // 0x0d5
    ScriptCommand_GameState_TrainerCardAddBadge,                   // 0x0d6
    ScriptCommand_GameState_TrainerCardGetBadgeCount,              // 0x0d7
    ScriptCommand_GameState_MapReplaceIsEventSet,                  // 0x0d8
    ScriptCommand_GameState_FieldSetTeleportZone,                  // 0x0d9
    ScriptCommand_GameState_MapReplaceSetEvent,                    // 0x0da
    ScriptCommand_GameState_FieldSetNextZoneHere,                  // 0x0db
    ScriptCommand_GameState_FieldSetNextZone,                      // 0x0dc
    ScriptCommand_GameState_PokemonDexGetCount,                    // 0x0dd
    ScriptCommand_GameState_PokemonDexRegist,                      // 0x0de
    ScriptCommand_GameState_PokemonDexIsRegist,                    // 0x0df
    ScriptCommand_GameState_GameGetVersion,                        // 0x0e0
    ScriptCommand_GameState_TrainerCardGetSex,                     // 0x0e1
    ScriptCommand_GameState_SaveDataCheckRequired,                 // 0x0e2
    ScriptCommand_GameState_GiveRunningShoes,                      // 0x0e3
    ScriptCommand_GameState_BoxUnlockWallpapers,                   // 0x0e4
    ScriptCommand_GameState_GetTrainerViewGroupAndMarkSeen,        // 0x0e5
    ScriptCommand_GameState_StartMenuIsItemUnlocked,               // 0x0e6
    ScriptCommand_GameState_StartMenuUnlockItem,                   // 0x0e7
    ScriptCommand_GameState_StartMenuIsItemSelected,               // 0x0e8
    NULL,                                                          // 0x0e9
    ScriptCommand_GameState_HOFCheckIntegrity,                     // 0x0ea
    ScriptCommand_DayCare_DayCareCheckSpawnFlag,                   // 0x0eb
    ScriptCommand_DayCare_DayCareBreed,                            // 0x0ec
    ScriptCommand_DayCare_DayCareResetSeed,                        // 0x0ed
    ScriptCommand_DayCare_DayCareGetPkmCount,                      // 0x0ee
    ScriptCommand_DayCare_DayCareCalculationEggSpawnChance,        // 0x0ef
    ScriptCommand_DayCare_DayCareDeposit,                          // 0x0f0
    ScriptCommand_DayCare_DayCareWithdraw,                         // 0x0f1
    ScriptCommand_DayCare_DayCareGetSpecies,                       // 0x0f2
    ScriptCommand_DayCare_DayCareGetForme,                         // 0x0f3
    ScriptCommand_DayCare_DayCareCalculationNewLevel,              // 0x0f4
    ScriptCommand_DayCare_DayCareCalculationLevelGain,             // 0x0f5
    ScriptCommand_DayCare_DayCareCalculationWithdrawCost,          // 0x0f6
    ScriptCommand_DayCare_DayCareCallPokemonSelect,                // 0x0f7
    ScriptCommand_DayCare_DayCareGetSex,                           // 0x0f8
    ScriptCommand_Pokemon_MoneyAdd,                                // 0x0f9
    ScriptCommand_Pokemon_MoneySub,                                // 0x0fa
    ScriptCommand_Pokemon_MoneyCheck,                              // 0x0fb
    ScriptCommand_Pokemon_PokemonPartyGetHappiness,                // 0x0fc
    ScriptCommand_Pokemon_PokemonPartyAdjustHappiness,             // 0x0fd
    ScriptCommand_Pokemon_PokemonPartyGetSpecies,                  // 0x0fe
    ScriptCommand_Pokemon_PokemonPartyGetForme,                    // 0x0ff
    ScriptCommand_PokemonMisc_PokemonPartyCheckPokerus,            // 0x100
    ScriptCommand_Pokemon_PokemonPartyIsFullHP,                    // 0x101
    ScriptCommand_Pokemon_PokemonPartyIsEgg,                       // 0x102
    ScriptCommand_Pokemon_PokemonPartyGetCount,                    // 0x103
    ScriptCommand_Pokemon_PokemonPartyRecoverAll,                  // 0x104
    ScriptCommand_PokemonMisc_CallPokemonNameInput,                // 0x105
    ScriptCommand_PokemonMisc_CallEggHatch,                        // 0x106
    ScriptCommand_PokemonMisc_CallPokemonSelect,                   // 0x107
    ScriptCommand_Pokemon_PokemonPartyGetMoveCount,                // 0x108
    ScriptCommand_PokemonMisc_CallPokemonMoveReplace,              // 0x109
    ScriptCommand_Pokemon_PokemonPartyGetMove,                     // 0x10a
    ScriptCommand_Pokemon_PokemonPartyLearnMove,                   // 0x10b
    ScriptCommand_Pokemon_PokemonPartyAdd,                         // 0x10c
    ScriptCommand_Pokemon_PokemonPartyGetMemberByType,             // 0x10d
    ScriptCommand_Pokemon_PokemonPartyAddEx,                       // 0x10e
    ScriptCommand_Pokemon_PokemonPartyAddEgg,                      // 0x10f
    ScriptCommand_Pokemon_PokemonPartyGetParam,                    // 0x110
    ScriptCommand_Pokemon_PokemonPartySetIV,                       // 0x111
    ScriptCommand_Pokemon_PokemonPartyGetEVTotal,                  // 0x112
    ScriptCommand_Pokemon_PokemonPartyIsOriginGame,                // 0x113
    ScriptCommand_Pokemon_PokemonPartyGetCountBySpecies,           // 0x114
    ScriptCommand_Pokemon_PokemonPartyHasMove,                     // 0x115
    ScriptCommand_Pokemon_PokemonPartyHasMoveAny,                  // 0x116
    ScriptCommand_Pokemon_PokemonPartySetForme,                    // 0x117
    ScriptCommand_Pokemon_PokemonPartyFindBySpecies,               // 0x118
    ScriptCommand_Pokemon_PokemonPartyIsFromWhiteForest,           // 0x119
    ScriptCommand_Pokemon_PokemonPartyGetMetDate,                  // 0x11a
    ScriptCommand_Pokemon_PokemonPartyGetTypes,                    // 0x11b
    ScriptCommand_Pokemon_PokemonPartyChangeRotomForme,            // 0x11c
    ScriptCommand_PokemonMisc_TrainerCardSetFavePokemon,           // 0x11d
    ScriptCommand_PokemonMisc_TrainerCardSaveGymVictoryParty,      // 0x11e
    ScriptCommand_PokemonMisc_WordSetGymVictoryParty,              // 0x11f
    ScriptCommand_PokemonMisc_FieldTradeSavePokemon,               // 0x120
    ScriptCommand_Pokemon_BoxGetCount,                             // 0x121
    ScriptCommand_Pokemon_BoxAdd,                                  // 0x122
    ScriptCommand_Pokemon_BoxAddEx,                                // 0x123
    ScriptCommand_Buildmodel_BMHndAnimPlay,                        // 0x124
    ScriptCommand_Buildmodel_BMPlayHOFMachineSequence,             // 0x125
    ScriptCommand_Buildmodel_BMChangeMdlID,                        // 0x126
    ScriptCommand_Buildmodel_BMCreateHandleByGPosition,            // 0x127
    ScriptCommand_Buildmodel_BMReleaseHandle,                      // 0x128
    ScriptCommand_Buildmodel_BMHndAudioVisualAnimPlay,             // 0x129
    ScriptCommand_Buildmodel_BMHndAnimWait,                        // 0x12a
    ScriptCommand_Buildmodel_BMAnimPlayInv,                        // 0x12b
    ScriptCommand_Buildmodel_BMHndAnimPause,                       // 0x12c
    ScriptCommand_Buildmodel_BMSetVisible,                         // 0x12d
    ScriptCommand_Buildmodel_BMAnimPlayLoop,                       // 0x12e
    ScriptCommand_Buildmodel_PokecenPlayHealingSequence,           // 0x12f
    ScriptCommand_Buildmodel_PokecenPCOpen,                        // 0x130
    ScriptCommand_Buildmodel_PokecenPCIdle,                        // 0x131
    ScriptCommand_Buildmodel_PokecenPCClose,                       // 0x132
    NULL,                                                          // 0x133
    ScriptCommand_Misc_CasteliaRushInit,                           // 0x134
    NULL,                                                          // 0x135
    ScriptCommand_Weather_FieldSetWeather,                         // 0x136
    ScriptCommand_Save_SaveDataWrite,                              // 0x137
    ScriptCommand_GameState_SaveDataGetStatus,                     // 0x138
    ScriptCommand_Network_GameCommDisconnect,                      // 0x139
    ScriptCommand_Net_GameCommGetStatus,                           // 0x13a
    ScriptCommand_Network_GameCommCheckDSiWiFi,                    // 0x13b
    ScriptCommand_Network_GameCommTryBoot,                         // 0x13c
    ScriptCommand_Network_GameCommPause,                           // 0x13d
    ScriptCommand_Network_GameCommResume,                          // 0x13e
    ScriptCommand_Camera_EvCameraInit,                             // 0x13f
    ScriptCommand_Camera_EvCameraEnd,                              // 0x140
    ScriptCommand_Camera_EvCameraUnbind,                           // 0x141
    ScriptCommand_Camera_EvCameraRebind,                           // 0x142
    ScriptCommand_Camera_EvCameraMoveTo,                           // 0x143
    ScriptCommand_Camera_EvCameraReturn,                           // 0x144
    ScriptCommand_Camera_EvCameraWait,                             // 0x145
    ScriptCommand_Camera_EvCameraMoveToCommon,                     // 0x146
    ScriptCommand_Camera_EvCameraMoveToDefault,                    // 0x147
    ScriptCommand_Camera_EvCameraShake,                            // 0x148
    ScriptCommand_Shop_CallFriendlyShopBuy,                        // 0x149
    ScriptCommand_Proc_FieldOpen,                                  // 0x14a
    ScriptCommand_Proc_FieldClose,                                 // 0x14b
    ScriptCommand_Proc_RTFreeUserHeap,                             // 0x14c
    ScriptCommand_ProcField_CallRecordSystem,                      // 0x14d
    ScriptCommand_Proc_CallBag,                                    // 0x14e
    ScriptCommand_ProcField_CallPC,                                // 0x14f
    ScriptCommand_Proc_CallMailbox,                                // 0x150
    ScriptCommand_Proc_CallPokedexDiploma,                         // 0x151
    ScriptCommand_ProcField_CallGeonet,                            // 0x152
    ScriptCommand_Proc_callPokemon3Select,                         // 0x153
    ScriptCommand_Proc_Call3DDemo,                                 // 0x154
    ScriptCommand_ProcField_CallXTransceiver,                      // 0x155
    ScriptCommand_ProcField_CallGameClear,                         // 0x156
    ScriptCommand_FieldActorAnimation_ActorAnimationInit,          // 0x157
    ScriptCommand_FieldActorAnimation_ActorAnimationFree,          // 0x158
    ScriptCommand_FieldActorAnimation_ActorAnimationPlay,          // 0x159
    ScriptCommand_FieldActorAnimation_ActorAnimationWait,          // 0x15a
    ScriptCommand_Net_WifiListHasValidProfile,                     // 0x15b
    ScriptCommand_Net_WifiListCountFriends,                        // 0x15c
    ScriptCommand_Net_NetConnectWiFiClub,                          // 0x15d
    ScriptCommand_Net_NetConnectGTS,                               // 0x15e
    ScriptCommand_Proc_Nop,                                        // 0x15f
    ScriptCommand_Proc_NetConnectWiFiBattle,                       // 0x160
    ScriptCommand_Proc_NetConnectBattleVideo,                      // 0x161
    ScriptCommand_Net_NetConnectGTSNegotiation,                    // 0x162
    ScriptCommand_Musical_MusicalCall,                             // 0x163
    ScriptCommand_Musical_MusicalCallDressUp,                      // 0x164
    ScriptCommand_Musical_MusicalGetInfo,                          // 0x165
    ScriptCommand_Musical_MusicalGetAudienceGift,                  // 0x166
    ScriptCommand_Musical_MusicalComm,                             // 0x167
    ScriptCommand_Musical_MusicalAddProp,                          // 0x168
    ScriptCommand_Musical_MusicalClearAudienceGift,                // 0x169
    ScriptCommand_Musical_MusicalSelectPokemon,                    // 0x16a
    NULL,                                                          // 0x16b
    NULL,                                                          // 0x16c
    NULL,                                                          // 0x16d
    ScriptCommand_Proc_CallMonolith,                               // 0x16e
    NULL,                                                          // 0x16f
    ScriptCommand_Funfest_HasPassPower,                            // 0x170
    NULL,                                                          // 0x171
    ScriptCommand_Funfest_IsFunfestMissionAvailable,               // 0x172
    NULL,                                                          // 0x173
    ScriptCommand_Encounter_CallWildBattle,                        // 0x174
    ScriptCommand_Encounter_CallWildBattleEnd,                     // 0x175
    ScriptCommand_GameState_CallWildLose,                          // 0x176
    ScriptCommand_GameState_WildBattleIsVictory,                   // 0x177
    ScriptCommand_GameState_WildBattleGetResult,                   // 0x178
    ScriptCommand_Encounter_CallCaptureDemo,                       // 0x179
    ScriptCommand_FieldGimmickGate_GimmickGateViewBoard,           // 0x17a
    ScriptCommand_Proc_GimmickSetNimbasaFlags,                     // 0x17b
    ScriptCommand_Gym_RollerCoasterCallSwitch,                     // 0x17c
    ScriptCommand_Gym_RollerCoasterSetCarIntroSeen,                // 0x17d
    NULL,                                                          // 0x17e
    NULL,                                                          // 0x17f
    NULL,                                                          // 0x180
    NULL,                                                          // 0x181
    NULL,                                                          // 0x182
    NULL,                                                          // 0x183
    NULL,                                                          // 0x184
    NULL,                                                          // 0x185
    ScriptCommand_Gym_DriftveilGymPrepareFreight,                  // 0x186
    ScriptCommand_Gym_DriftveilLiftPlaceAtBottom,                  // 0x187
    NULL,                                                          // 0x188
    NULL,                                                          // 0x189
    NULL,                                                          // 0x18a
    NULL,                                                          // 0x18b
    ScriptCommand_Gym_DriftveilGymCallElevator,                    // 0x18c
    ScriptCommand_Gym_DriftveilGymCallFreight,                     // 0x18d
    ScriptCommand_Gym_DriftveilLiftCallMove,                       // 0x18e
    ScriptCommand_Gym_IcirrusGymCallSwitchAnim,                    // 0x18f
    ScriptCommand_Gym_IcirrusGymCallFlipSwitch,                    // 0x190
    ScriptCommand_Gym_IcirrusGymToggleMovementAtPlace,             // 0x191
    NULL,                                                          // 0x192
    NULL,                                                          // 0x193
    NULL,                                                          // 0x194
    NULL,                                                          // 0x195
    NULL,                                                          // 0x196
    ScriptCommand_ProcField_CGearPowerOn,                          // 0x197
    ScriptCommand_Field_FieldSubscreenChange,                      // 0x198
    ScriptCommand_Field_FieldSubscreenReturn,                      // 0x199
    ScriptCommand_PokemonDisplay_CGearControlWarning,              // 0x19a
    ScriptCommand_FieldWipe3dobj_PlayFieldEffect,                  // 0x19b
    ScriptCommand_FieldWipe3dobj_PlayHMCutInEffect,                // 0x19c
    ScriptCommand_FieldWipe3dobj_PlayAlderFlyEffect,               // 0x19d
    NULL,                                                          // 0x19e
    NULL,                                                          // 0x19f
    NULL,                                                          // 0x1a0
    ScriptCommand_RoyalUnova_PleasureBoatGetRoomInfo,              // 0x1a1
    ScriptCommand_RoyalUnova_CallRoyalUnovaView,                   // 0x1a2
    ScriptCommand_Fade_FadeInBlackQ,                               // 0x1a3
    ScriptCommand_Fade_FadeOutBlackQ,                              // 0x1a4
    ScriptCommand_Fade_FadeInWhiteQ,                               // 0x1a5
    ScriptCommand_Fade_FadeOutWhiteQ,                              // 0x1a6
    ScriptCommand_Fade_FadeWait,                                   // 0x1a7
    ScriptCommand_Fade_FadeInBlackQ_01A8,                          // 0x1a8
    NULL,                                                          // 0x1a9
    ScriptCommand_Fade_CallSeasonBanner,                           // 0x1aa
    ScriptCommand_Fade_FadeInBlack,                                // 0x1ab
    ScriptCommand_Fade_FadeOutBlack,                               // 0x1ac
    ScriptCommand_Fade_FadeInWhite,                                // 0x1ad
    ScriptCommand_Fade_FadeOutWhite,                               // 0x1ae
    ScriptCommand_FieldBattle_RegisterAllowedSpecies,              // 0x1af
    ScriptCommand_FieldBattle_CheckPartyRegulation,                // 0x1b0
    ScriptCommand_FieldEffectCut_CallLeagueLiftWarp,               // 0x1b1
    ScriptCommand_Encounter_SpawnMovePokemonIfInactive,            // 0x1b2
    ScriptCommand_SpecialPokemonGimmick_ReadSaveByte,              // 0x1b3
    ScriptCommand_PokemonMisc_FieldTradeStart,                     // 0x1b4
    ScriptCommand_PokemonMisc_FieldTradeCheck,                     // 0x1b5
    NULL,                                                          // 0x1b6
    NULL,                                                          // 0x1b7
    NULL,                                                          // 0x1b8
    NULL,                                                          // 0x1b9
    NULL,                                                          // 0x1ba
    NULL,                                                          // 0x1bb
    NULL,                                                          // 0x1bc
    NULL,                                                          // 0x1bd
    NULL,                                                          // 0x1be
    NULL,                                                          // 0x1bf
    NULL,                                                          // 0x1c0
    ScriptCommand_Misc_ElevatorSetTablePtr,                        // 0x1c1
    ScriptCommand_Misc_ElevatorBuildListMenu,                      // 0x1c2
    ScriptCommand_Misc_ElevatorChangeMap,                          // 0x1c3, which swan's name numbers 0x1c2
    ScriptCommand_PokemonMisc_PokemonDexIsComplete,                // 0x1c4
    ScriptCommand_PokemonMisc_PokemonDexGetEvaluationParams,       // 0x1c5
    ScriptCommand_GameState_PokemonDexGiveNational,                // 0x1c6
    ScriptCommand_GameState_PokemonDexHaveNational,                // 0x1c7
    ScriptCommand_GameState_PokemonDexEnable,                      // 0x1c8
    ScriptCommand_NDemo_NDemoStart,                                // 0x1c9
    ScriptCommand_NDemo_NDemoEnd,                                  // 0x1ca
    ScriptCommand_NDemo_NDemoReadyTalkMotion,                      // 0x1cb
    ScriptCommand_Misc_ElevatorGetMysteryEntryCount,               // 0x1cc
    ScriptCommand_Misc_ElevatorRegisterBirthdayEntry,              // 0x1cd
    ScriptCommand_UnityTower_UnityTowerGetTrainerClass,            // 0x1ce
    ScriptCommand_UnityTower_UnityTowerGetStateParam,              // 0x1cf
    ScriptCommand_UnityTower_UnityTowerCallFloorSelect,            // 0x1d0
    ScriptCommand_PokemonMisc_MoveTutorCheckParty,                 // 0x1d1
    ScriptCommand_PokemonMisc_MoveTutorCheckPkm,                   // 0x1d2
    ScriptCommand_PokemonMisc_MoveTutorGetMoveID,                  // 0x1d3
    ScriptCommand_PokemonMisc_MoveTutorCallPokemonSelect,          // 0x1d4
    ScriptCommand_Pokemon_MoveReminderCheckPkm,                    // 0x1d5
    ScriptCommand_Proc_MoveReminderCallMoveSelect,                 // 0x1d6
    ScriptCommand_GameState_ObjInitPointGPosition,                 // 0x1d7
    ScriptCommand_GameState_ObjInitWarpGPosition,                  // 0x1d8
    ScriptCommand_GameState_ObjInitNPCGPosition,                   // 0x1d9
    ScriptCommand_PhraseSelect_CallPhraseSelect,                   // 0x1da
    ScriptCommand_PdwPostman_MysteryGifts,                         // 0x1db
    ScriptCommand_Musical_DreamWorldItems,                         // 0x1dc
    ScriptCommand_FieldEffectCut_BroadcastGameBeacon,              // 0x1dd
    ScriptCommand_FieldEffectCut_PassPowerPopDepletedID,           // 0x1de
    ScriptCommand_FieldEffectCut_CallPassPowerFlash,               // 0x1df
    ScriptCommand_Stadium_StadiumSetupActorsDouble,                // 0x1e0
    ScriptCommand_Stadium_StadiumLoadTrainerTable,                 // 0x1e1
    ScriptCommand_Stadium_StadiumFreeTrainerTable,                 // 0x1e2
    ScriptCommand_Stadium_StadiumSetupActorSingle,                 // 0x1e3
    ScriptCommand_Stadium_StadiumSetupActorsTriple,                // 0x1e4, which swan's name numbers 0x1e0
    ScriptCommand_Stadium_StadiumResetTrainerFlags,                // 0x1e5
    ScriptCommand_TrialHouse_TrialHouseWorkInit,                   // 0x1e6
    ScriptCommand_TrialHouse_TrialHouseWorkDelete,                 // 0x1e7
    ScriptCommand_TrialHouse_TrialHousePrepareParty,               // 0x1e8
    ScriptCommand_TrialHouse_TrialHouseCallTeamSelect,             // 0x1e9
    ScriptCommand_TrialHouse_TrialHouseSetTrainer,                 // 0x1ea
    ScriptCommand_TrialHouse_TrialHouseMessageDisplay,             // 0x1eb
    ScriptCommand_TrialHouse_TrialHouseStartBattle,                // 0x1ec
    ScriptCommand_TrialHouse_TrialHouseSetDownloadMode,            // 0x1ed
    ScriptCommand_TrialHouse_TrialHouseSetBattleTestRank,          // 0x1ee
    ScriptCommand_TrialHouse_TrialHouseGetBattleTestRank,          // 0x1ef
    ScriptCommand_TrialHouse_TrialHouseDownloadExamination,        // 0x1f0
    ScriptCommand_TrialHouse_TrialHouseCalculationPointsStars,     // 0x1f1
    ScriptCommand_TrialHouse_TrialHouseGetExaminationType,         // 0x1f2
    ScriptCommand_TrialHouse_TrialHouseSaveData,                   // 0x1f3
    ScriptCommand_TrialHouse_TrialHouseCallResults,                // 0x1f4
    ScriptCommand_TrialHouse_TrialHouseGetRecordMask,              // 0x1f5
    ScriptCommand_PhraseInput_CheckWifiListFlags,                  // 0x1f6
    ScriptCommand_PhraseInput_WifiListOperation,                   // 0x1f7
    ScriptCommand_PhraseInput_SetWifiFriendNameWord,               // 0x1f8
    ScriptCommand_Field_CheckEasyChatWordPair,                     // 0x1f9
    ScriptCommand_PepQuiz_PepQuizGenerate,                         // 0x1fa
    ScriptCommand_Misc_ItemCollectorCheckGroup,                    // 0x1fb
    ScriptCommand_Misc_ItemCollectorGetPrice,                      // 0x1fc
    ScriptCommand_Survey_SurveyStart,                              // 0x1fd
    ScriptCommand_Survey_SurveyClear,                              // 0x1fe
    ScriptCommand_Survey_SurveyGetCurrentQuestionID,               // 0x1ff
    ScriptCommand_Survey_SurveyGetCurrentAnswerIDs,                // 0x200
    ScriptCommand_Survey_SurveyGetPopularOptionMessageID,          // 0x201
    ScriptCommand_Survey_SurveyGetQuestionState,                   // 0x202
    ScriptCommand_Survey_SurveyGetCurrentRemaining,                // 0x203
    ScriptCommand_Survey_SurveyGetTime,                            // 0x204
    ScriptCommand_ProcField_CallGreetingPhraseInput,               // 0x205
    ScriptCommand_ProcField_CallThanksPhraseInput,                 // 0x206
    ScriptCommand_Word_WordSetPasserbyCount,                       // 0x207
    ScriptCommand_Word_WordSetThankedCount,                        // 0x208
    ScriptCommand_Survey_SurveyWriteOwnAnswer,                     // 0x209
    ScriptCommand_Survey_SurveyShowRankMessage,                    // 0x20a
    ScriptCommand_Survey_SurveyGetRank,                            // 0x20b
    ScriptCommand_Survey_SurveyRaiseRank,                          // 0x20c
    ScriptCommand_SpecialPokemonGimmick_PokemonPartyFindEx,        // 0x20d
    ScriptCommand_SpecialPokemonGimmick_SpecialPokemonJump,        // 0x20e
    ScriptCommand_SpecialPokemonGimmick_SpecialPokemonAppear,      // 0x20f
    ScriptCommand_SpecialPokemonGimmick_SpecialPokemonWaitAnimEnd, // 0x210
    ScriptCommand_SpecialPokemonGimmick_SpecialPokemonWaitFrame,   // 0x211
    ScriptCommand_ActorMove_ActorMoveToHeight,                     // 0x212
    ScriptCommand_ActorMove_ActorHoldPosition,                     // 0x213
    ScriptCommand_PokemonDisplay_CallPokemonPreview,               // 0x214
    ScriptCommand_SpecialPokemonGimmick_SetSpecialTransferUsed,    // 0x215
    ScriptCommand_PokemonDisplay_IsOneShotDRObtained,              // 0x216
    ScriptCommand_EntreeForest_MapChangeEntreeForest,              // 0x217
    ScriptCommand_EntreeForest_EntreeForestGetInfo,                // 0x218
    ScriptCommand_EntreeForest_EntreeForestToggleKeepPkm,          // 0x219
    ScriptCommand_EntreeForest_WordSetLoadEntreeForestPkmName,     // 0x21a
    ScriptCommand_EntreeForest_EntreeForestSpawnAllPkm,            // 0x21b
    ScriptCommand_EntreeForest_EntreeForestStartBattle,            // 0x21c
    ScriptCommand_EntreeForest_EntreeForestRemovePkm,              // 0x21d
    ScriptCommand_Encounter_FishingChallengeGetRandomPkm,          // 0x21e
    ScriptCommand_GameState_SeasonTrainerGetObjCode,               // 0x21f
    ScriptCommand_GameState_SeasonTrainerGetTrainerID,             // 0x220
    ScriptCommand_Misc_AnvilleTrainGetModelID,                     // 0x221
    ScriptCommand_Misc_AnvilleTrainGetDailyIndex,                  // 0x222
    ScriptCommand_PokemonMisc_PokemonPartyGetHiddenPowerType,      // 0x223
    ScriptCommand_PokemonMisc_PokemonPartyGetIV,                   // 0x224
    ScriptCommand_PokemonMisc_ItemGetRandomOwnedTMMove,            // 0x225
    ScriptCommand_EncounterEffect_StartCountOtherOtIdsTask,        // 0x226
    ScriptCommand_PokemonDisplay_RecordAdd,                        // 0x227
    ScriptCommand_PokemonDisplay_RecordGet,                        // 0x228
    NULL,                                                          // 0x229
    ScriptCommand_PokemonDisplay_TVGenProgramMessageID,            // 0x22a
    ScriptCommand_PokemonDisplay_StartSwapNpcEvent,                // 0x22b
    NULL,                                                          // 0x22c
    ScriptCommand_FieldWipe3dobj_FieldEffect,                      // 0x22d
    ScriptCommand_FieldActor_SetActorZoneDeleteOff,                // 0x22e
    ScriptCommand_PokemonMisc_WordSetLoadPastTradePkmName,         // 0x22f
    ScriptCommand_Message_MessagePlaceSignFont4,                   // 0x230
    ScriptCommand_ProcField_CallGameManual,                        // 0x231
    ScriptCommand_PokemonMisc_ControlLegendMon,                    // 0x232
    ScriptCommand_Leaves_UnityTowerGetVisitorCountry,              // 0x233
    ScriptCommand_FieldActor_ActorFallDownToXZ,                    // 0x234
    ScriptCommand_Sound_BGMPlayEx,                                 // 0x235
    ScriptCommand_Misc_WordSetLoadItemCollectorPrice,              // 0x236
    ScriptCommand_Misc_ItemCollectorSell,                          // 0x237
    ScriptCommand_Sound_BGMChangeMapEx,                            // 0x238
    ScriptCommand_FieldActor_CheckPlayerFormModel,                 // 0x239
    ScriptCommand_Sound_PokemonVoicePlay,                          // 0x23a
    ScriptCommand_SpecialPokemon_NuvemaGimmickSetVisible,          // 0x23b
    ScriptCommand_SpecialPokemon_NuvemaGimmickPlay,                // 0x23c
    ScriptCommand_SpecialPokemon_NuvemaGimmickWaitAnim,            // 0x23d
    ScriptCommand_DayCare_DayCareGetSexForNamePrint,               // 0x23e
    ScriptCommand_PlaceName_CallPlaceNameDisplay,                  // 0x23f
    ScriptCommand_Sound_FadeBgmVolume,                             // 0x240
    ScriptCommand_Sound_RestoreBgmVolume,                          // 0x241
    NULL,                                                          // 0x242
    NULL,                                                          // 0x243
    NULL,                                                          // 0x244
    ScriptCommand_Sound_BGMFadeOut,                                // 0x245
    ScriptCommand_Sound_BGMFadeOutAll,                             // 0x246
    ScriptCommand_MapChange_MapChangeRail,                         // 0x247
    ScriptCommand_FieldActor_PlayerMoveToYAsync_0248,              // 0x248
    ScriptCommand_Stadium_GetRandomDistinctSix,                    // 0x249
    ScriptCommand_Network_FieldSubscreenIsEnabled,                 // 0x24a
    ScriptCommand_Network_FieldSubscreenDisable,                   // 0x24b
    ScriptCommand_Sound_BGMAmbienceResume,                         // 0x24c
    ScriptCommand_Gym_RollerCoasterAmbienceStart,                  // 0x24d
    ScriptCommand_Pokemon_PokemonPartyIsFullPP,                    // 0x24e
    ScriptCommand_FieldActor_ActorWalkRoute,                       // 0x24f
    ScriptCommand_PairSystem_ActorPairSet,                         // 0x250
    ScriptCommand_PairSystem_ActorPairEnd,                         // 0x251
    ScriptCommand_PairSystem_ActorPairGetTrainerID,                // 0x252
    ScriptCommand_PairSystem_ActorPairSetMoveEnable,               // 0x253
    NULL,                                                          // 0x254
    NULL,                                                          // 0x255
    NULL,                                                          // 0x256
    NULL,                                                          // 0x257
    NULL,                                                          // 0x258
    NULL,                                                          // 0x259
    ScriptCommand_Proc_GimmickSetNimbasaGym,                       // 0x25a
    ScriptCommand_Gym_GymElecReapplyProgress,                      // 0x25b
    ScriptCommand_Gym_GymElecSetFollower,                          // 0x25c
    ScriptCommand_Gym_GymElecSetProgress,                          // 0x25d
    NULL,                                                          // 0x25e
    ScriptCommand_Gym_GymElecSetStage,                             // 0x25f
    NULL,                                                          // 0x260
    NULL,                                                          // 0x261
    ScriptCommand_HollowRival_HollowRivalSetValue,                 // 0x262
    ScriptCommand_HollowRival_HollowRivalSetFlag,                  // 0x263
    ScriptCommand_HollowRival_HollowRivalCheckCount,               // 0x264
    ScriptCommand_ProcField_CallXTransceiverSecret,                // 0x265
    ScriptCommand_HollowRival_HollowRivalGetCounter,               // 0x266
    ScriptCommand_HollowRival_HollowRivalSetMet,                   // 0x267
    ScriptCommand_Gym_GymInsectPlayObject,                         // 0x268
    ScriptCommand_Gym_GymInsectShowEffect,                         // 0x269
    NULL,                                                          // 0x26a
    NULL,                                                          // 0x26b
    ScriptCommand_Word_WordSetMedalName,                           // 0x26c
    ScriptCommand_Word_WordSetMedalRank,                           // 0x26d
    ScriptCommand_Medal_MedalGetCount,                             // 0x26e
    NULL,                                                          // 0x26f
    NULL,                                                          // 0x270
    ScriptCommand_Medal_MedalAcknowledge,                          // 0x271
    ScriptCommand_Medal_MedalGetSpinTradeActor,                    // 0x272
    ScriptCommand_Medal_MedalGive,                                 // 0x273
    ScriptCommand_Funfest_FunfestMissionStart,                     // 0x274
    ScriptCommand_Word_WordSetFunfestMission,                      // 0x275
    ScriptCommand_Funfest_FunfestMissionBroadcast,                 // 0x276
    ScriptCommand_Funfest_FunfestActorDelete,                      // 0x277
    ScriptCommand_Message_FunfestDisplaySalesmanMessage,           // 0x278
    ScriptCommand_Funfest_FunfestBGMReturn,                        // 0x279
    ScriptCommand_Funfest_FunfestGetGenericInfo,                   // 0x27a
    ScriptCommand_Funfest_FunfestGetItemExchangeInfo,              // 0x27b
    ScriptCommand_Funfest_FunfestGetItemSaleInfo,                  // 0x27c
    ScriptCommand_Funfest_FunfestGetPokemonQuizInfo,               // 0x27d
    ScriptCommand_Funfest_FunfestGetPokemonQuizSpecies,            // 0x27e
    ScriptCommand_Funfest_FunfestGetPokemonQuizBogusSpecies,       // 0x27f
    NULL,                                                          // 0x280
    NULL,                                                          // 0x281
    NULL,                                                          // 0x282
    NULL,                                                          // 0x283
    ScriptCommand_ProcField_CallPlaceSelect,                       // 0x284
    ScriptCommand_ProcField_CallWordSetPokemonNameInput,           // 0x285
    NULL,                                                          // 0x286
    NULL,                                                          // 0x287
    NULL,                                                          // 0x288
    NULL,                                                          // 0x289
    ScriptCommand_MapChange_MapChangeFlyWarp,                      // 0x28a
    ScriptCommand_Funfest_CallEntralinkWarpOut,                    // 0x28b
    NULL,                                                          // 0x28c
    NULL,                                                          // 0x28d
    ScriptCommand_Gym_MistraltonGymFireCannon,                     // 0x28e
    ScriptCommand_ProcField_CallRivalNameInput,                    // 0x28f
    ScriptCommand_Word_WordSetLoadRivalName,                       // 0x290
    ScriptCommand_Gym_VirbankGymStopModelAnimations,               // 0x291
    ScriptCommand_Gym_VirbankGymSetActorFlag,                      // 0x292
    ScriptCommand_HiddenHollow_HiddenHollowCallWarpIn,             // 0x293
    ScriptCommand_HiddenHollow_HiddenHollowGetParam,               // 0x294
    ScriptCommand_HiddenHollow_HiddenHollowReset,                  // 0x295
    ScriptCommand_HiddenHollow_HiddenHollowCallWarpOut,            // 0x296
    ScriptCommand_Encounter_CallWildBattleEx,                      // 0x297
    ScriptCommand_Word_WordSetEmptyFileMessage,                    // 0x298
    ScriptCommand_Word_WordSetLoadAbility,                         // 0x299
    ScriptCommand_Word_WordSetLoadNature,                          // 0x29a
    ScriptCommand_Word_WordSetLoadJoinAvenueName,                  // 0x29b
    NULL,                                                          // 0x29c
    NULL,                                                          // 0x29d
    ScriptCommand_Medal_MedalGetFieldEffectID,                     // 0x29e
    ScriptCommand_Medal_MedalDiscover,                             // 0x29f
    ScriptCommand_Medal_MedalIsObtained,                           // 0x2a0
    ScriptCommand_Medal_MedalGetMostCompleteCategory,              // 0x2a1
    ScriptCommand_Gym_HumilauGymPlayLeaderSplash,                  // 0x2a2
    ScriptCommand_Gym_HumilauGymPlayLeaderWaves,                   // 0x2a3
    ScriptCommand_Proc_GimmickResetOpelucid,                       // 0x2a4
    ScriptCommand_Gym_OpelucidGymCallMove,                         // 0x2a5
    ScriptCommand_Gym_OpelucidGymRefreshVars,                      // 0x2a6
    ScriptCommand_Gym_OpelucidGymCallButton,                       // 0x2a7
    ScriptCommand_Gym_OpelucidGymFreeHeap,                         // 0x2a8
    ScriptCommand_Gym_OpelucidGymCreateHeap,                       // 0x2a9
    NULL,                                                          // 0x2aa
    NULL,                                                          // 0x2ab
    ScriptCommand_FieldEffectLeaves_CallLeafPileStuck,             // 0x2ac
    NULL,                                                          // 0x2ad
    ScriptCommand_Keysystem_GameGetMyCity,                         // 0x2ae
    ScriptCommand_Keysystem_GameGetDifficulty,                     // 0x2af
    ScriptCommand_Keysystem_CallUnovaLinkKeyUnlock,                // 0x2b0
    ScriptCommand_Keysystem_KeyInfoGetChamberKey,                  // 0x2b1
    ScriptCommand_DownloadData_MemoryLinkCheckFlag,                // 0x2b2
    ScriptCommand_DownloadData_MemoryLinkGetVar,                   // 0x2b3
    ScriptCommand_DownloadData_MemoryLinkIsPlayerLinked,           // 0x2b4
    ScriptCommand_DownloadData_WordSetMemoryLinkPlayerName,        // 0x2b5
    ScriptCommand_DownloadData_MemoryLinkCheckMusical,             // 0x2b6
    ScriptCommand_DownloadData_MemoryLinkAddMusicalProps,          // 0x2b7
    ScriptCommand_Pedometer_PedometerStart,                        // 0x2b8
    ScriptCommand_Pedometer_PedometerEnd,                          // 0x2b9
    ScriptCommand_Pedometer_PedometerGet,                          // 0x2ba
    ScriptCommand_Gym_Gym0601FanAmbienceStart,                     // 0x2bb
    ScriptCommand_PokemonDisplay_TVCheckCommercial,                // 0x2bc
    ScriptCommand_PokemonDisplay_TVGenCommercialMessageID,         // 0x2bd
    ScriptCommand_FieldActor_ActorMoveLinear,                      // 0x2be
    NULL,                                                          // 0x2bf
    ScriptCommand_PokemonMisc_FieldTradeGetSpecies,                // 0x2c0
    NULL,                                                          // 0x2c1
    ScriptCommand_Encounter_RepelRearm,                            // 0x2c2
    ScriptCommand_HollowRival_HollowRivalSetSpecies,               // 0x2c3
    ScriptCommand_HiddenHollow_HiddenHollowSetPeriod,              // 0x2c4
    ScriptCommand_PokemonDisplay_JoinAvenueRecordActivity,         // 0x2c5
    ScriptCommand_JoinAvenueStore_JoinAvenueStoreStart,            // 0x2c6
    ScriptCommand_JoinAvenueStore_JoinAvenueStoreEnd,              // 0x2c7, which swan's name numbers 0x2c6
    NULL,                                                          // 0x2c8
    NULL,                                                          // 0x2c9
    ScriptCommand_ProcField_CallHappyPhraseInput,                  // 0x2ca
    ScriptCommand_JoinAvenueStore_PokestarGetLevel,                // 0x2cb
    NULL,                                                          // 0x2cc
    NULL,                                                          // 0x2cd
    NULL,                                                          // 0x2ce
    ScriptCommand_Leaves_PokemonDexCheckHabitatList,               // 0x2cf
    ScriptCommand_GameState_PokemonDexEnableHabitatList,           // 0x2d0
    ScriptCommand_Leaves_KeyInfoGetMyCityProgress,                 // 0x2d1
    ScriptCommand_GameState_FieldOpenRestoreLCD,                   // 0x2d2
    ScriptCommand_HollowRival_HollowRivalGetValue,                 // 0x2d3
    ScriptCommand_Item_ItemGetTMCount,                             // 0x2d4
    ScriptCommand_Leaves_WorldTournamentIsTrainerBeaten,           // 0x2d5
    NULL,                                                          // 0x2d6
    ScriptCommand_Leaves_GetWifiHistoryCountryCount,               // 0x2d7
    ScriptCommand_Leaves_MarkPartnerCandidate,                     // 0x2d8
    ScriptCommand_Leaves_UnityTowerGetVisitorParam,                // 0x2d9
    ScriptCommand_Leaves_UnityTowerSetRatingLevel,                 // 0x2da
    ScriptCommand_Leaves_UnityTowerSetFloor,                       // 0x2db
    ScriptCommand_Leaves_UnityTowerInitVisitorMessage,             // 0x2dc
    ScriptCommand_Leaves_UnityTowerGetVisitorCount,                // 0x2dd
    ScriptCommand_Leaves_UnityTowerSetHobby,                       // 0x2de
    ScriptCommand_Leaves_UnityTowerGetHobby,                       // 0x2df
    NULL,                                                          // 0x2e0
    ScriptCommand_Medal_MedalDiscoverInitial,                      // 0x2e1
    NULL,                                                          // 0x2e2
    ScriptCommand_JoinAvenueStore_LensFlareRequest,                // 0x2e3
    NULL,                                                          // 0x2e4
    ScriptCommand_HiddenHollow_HiddenHollowSet,                    // 0x2e5
    ScriptCommand_HiddenHollow_HiddenHollowCreateEvents,           // 0x2e6
    NULL,                                                          // 0x2e7
    ScriptCommand_Fade_CallFieldFadeOut,                           // 0x2e8
    ScriptCommand_Fade_CallFieldFadeIn,                            // 0x2e9
    ScriptCommand_Pokemon_PokemonPartyAddNPokemon,                 // 0x2ea
    NULL,                                                          // 0x2eb
    NULL,                                                          // 0x2ec
    ScriptCommand_GameState_SetSoftResetBlocked,                   // 0x2ed
    ScriptCommand_Musical_MusicalIsPropOwned,                      // 0x2ee
    ScriptCommand_Musical_MusicalGetOwnedPropCount,                // 0x2ef
    NULL,                                                          // 0x2f0
    ScriptCommand_GameState_SetOneShotDRObtained,                  // 0x2f1
    ScriptCommand_GameState_IsOneShotDRObtained_02F2,              // 0x2f2
};

// MWCC lays the file's data out by size, so the count comes first in the ROM, ahead of the tables
const u32 EVCMD_MAX = NELEMS(EVCMD_TABLE);

BOOL ScriptCommand_Vm_VMNop(VM *vm, FieldScriptEnv *env) {
    return FALSE;
}

BOOL ScriptCommand_Vm_VMNop2(VM *vm, FieldScriptEnv *env) {
    return FALSE;
}

BOOL ScriptCommand_Vm_VMHalt(VM *vm, FieldScriptEnv *env) {
    VM_Halt(vm);
    return TRUE;
}

BOOL swapToScriptCommandEnvirDecPauseCtr(VM *vm, void *env) {
    return FieldScriptEnv_UpdateWaitCounter(env);
}

BOOL ScriptCommand_Vm_VMSleep(VM *vm, FieldScriptEnv *env) {
    FieldScriptEnv_SetWaitCounter(env, VM_Read16(vm));
    VM_SetNativeCallback(vm, swapToScriptCommandEnvirDecPauseCtr);
    return TRUE;
}

BOOL ScriptCommand_Vm_VMCall(VM *vm, FieldScriptEnv *env) {
    u32 offset = VM_Read32(vm);

    VM_Call(vm, vm->pc + offset);
    return FALSE;
}

BOOL ScriptCommand_Vm_VMReturn(VM *vm, FieldScriptEnv *env) {
    VM_Return(vm);
    return FALSE;
}

BOOL ScriptCommand_Vm_DebugPrint(VM *vm, FieldScriptEnv *env) {
    FieldScriptEnv_GetGameData(env);
    ScriptReadAny(vm, env);
    return FALSE;
}

BOOL ScriptCommand_Vm_DebugStack(VM *vm, FieldScriptEnv *env) {
    VM_StackPop(vm);
    ScriptReadAny(vm, env);
    return FALSE;
}

BOOL ScriptCommand_Vm_VMRegSet8(VM *vm, FieldScriptEnv *env) {
    u8 index = VM_Read8(vm);
    u8 value = VM_Read8(vm);

    vm->work[index] = value;
    return FALSE;
}

BOOL ScriptCommand_Vm_VMRegSet32(VM *vm, FieldScriptEnv *env) {
    u8 index = VM_Read8(vm);
    u32 value = VM_Read32(vm);

    vm->work[index] = value;
    return FALSE;
}

BOOL ScriptCommand_Vm_VMRegMov(VM *vm, FieldScriptEnv *env) {
    u8 dst = VM_Read8(vm);
    u8 src = VM_Read8(vm);

    vm->work[dst] = vm->work[src];
    return FALSE;
}

u8 VMCmp(u32 left, u32 right) {
    if (left < right) {
        return 0;
    }
    if (left == right) {
        return 1;
    }
    return 2;
}

BOOL ScriptCommand_Vm_VMRegCmp8(VM *vm, FieldScriptEnv *env) {
    u8 left = vm->work[VM_Read8(vm)];
    u8 right = vm->work[VM_Read8(vm)];

    vm->cmpResult = VMCmp(left, right);
    return FALSE;
}

BOOL ScriptCommand_Vm_VMRegCmpConst8(VM *vm, FieldScriptEnv *env) {
    u8 left = vm->work[VM_Read8(vm)];
    u8 right = VM_Read8(vm);

    vm->cmpResult = VMCmp(left, right);
    return FALSE;
}

BOOL ScriptCommand_Vm_WorkCmpConst(VM *vm, FieldScriptEnv *env) {
    u16 left = *ScriptReadVar(vm, env);
    u16 right = VM_Read16(vm);

    vm->cmpResult = VMCmp(left, right);
    return FALSE;
}

BOOL ScriptCommand_Vm_WorkCmpWork(VM *vm, FieldScriptEnv *env) {
    u16 *left = ScriptReadVar(vm, env);
    u16 *right = ScriptReadVar(vm, env);

    vm->cmpResult = VMCmp(*left, *right);
    return FALSE;
}

BOOL ScriptCommand_Vm_VMStackPushConst(VM *vm, FieldScriptEnv *env) {
    VM_StackPush(vm, VM_Read16(vm));
    return FALSE;
}

BOOL ScriptCommand_Vm_VMStackPush(VM *vm, FieldScriptEnv *env) {
    VM_StackPush(vm, ScriptReadAny(vm, env));
    return FALSE;
}

BOOL ScriptCommand_Vm_VMStackPop(VM *vm, FieldScriptEnv *env) {
    u32 value = VM_StackPop(vm);

    *ScriptReadVar(vm, env) = value;
    return FALSE;
}

BOOL ScriptCommand_Vm_VMStackDiscard(VM *vm, FieldScriptEnv *env) {
    VM_StackPop(vm);
    return FALSE;
}

BOOL ScriptCommand_Vm_VMStackAdd(VM *vm, FieldScriptEnv *env) {
    u32 right = VM_StackPop(vm);
    u32 left = VM_StackPop(vm);

    VM_StackPush(vm, left + right);
    return FALSE;
}

BOOL ScriptCommand_Vm_VMStackSub(VM *vm, FieldScriptEnv *env) {
    u32 right = VM_StackPop(vm);
    u32 left = VM_StackPop(vm);

    VM_StackPush(vm, left - right);
    return FALSE;
}

BOOL ScriptCommand_Vm_VMStackMul(VM *vm, FieldScriptEnv *env) {
    u32 right = VM_StackPop(vm);
    u32 left = VM_StackPop(vm);

    VM_StackPush(vm, left * right);
    return FALSE;
}

BOOL ScriptCommand_Vm_VMStackDiv(VM *vm, FieldScriptEnv *env) {
    u32 right = VM_StackPop(vm);
    u32 left = VM_StackPop(vm);

    VM_StackPush(vm, left / right);
    return FALSE;
}

BOOL ScriptCommand_Vm_VMStackPushFlag(VM *vm, FieldScriptEnv *env) {
    EventWork *eventWork = GameData_GetEventWork(FieldScriptEnv_GetGameData(env));
    u16 flag = ScriptReadAny(vm, env);

    VM_StackPush(vm, EventWork_FlagGet(eventWork, flag));
    return FALSE;
}

BOOL ScriptCommand_Vm_VMStackCmp(VM *vm, FieldScriptEnv *env) {
    u32 right = VM_StackPop(vm);
    u32 left = VM_StackPop(vm);
    u16 comparison = VM_Read16(vm);
    BOOL result;

    switch (comparison) {
    case CMP_LT:
        result = left < right;
        break;
    case CMP_EQ:
        result = left == right;
        break;
    case CMP_GT:
        result = left > right;
        break;
    case CMP_LE:
        result = left <= right;
        break;
    case CMP_GE:
        result = left >= right;
        break;
    case CMP_NE:
        result = left != right;
        break;
    case CMP_OR:
        result = left == 1 || right == 1;
        break;
    case CMP_AND:
        result = left == 1 && right == 1;
        break;
    default:
        result = FALSE;
        break;
    }
    VM_StackPush(vm, result);
    return FALSE;
}

BOOL ScriptCommand_Vm_RTCallGlobalAsync(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work;
    u16 scriptId;
    u16 zoneId;

    FieldScriptEnv_GetGameSystem(env);
    work = FieldScriptEnv_GetScriptWork(env);
    scriptId = VM_Read16(vm);
    zoneId = FieldScriptEnv_GetZoneID(env);
    ScriptWork_AddVM(work, zoneId, scriptId);
    return TRUE;
}

BOOL ScriptNative_WaitFinishSubScript(VM *vm, void *data) {
    FieldScriptEnv *env = data;
    ScriptWork *work;
    u8 index;

    work = FieldScriptEnv_GetScriptWork(env);
    index = FieldScriptEnv_GetVMIndex(env);
    if (!FieldScript_VMExists(work, index)) {
        FieldScriptEnv_Restore(env);
        return TRUE;
    }
    return FALSE;
}

BOOL ScriptCommand_Vm_RTCallGlobal(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys;
    ScriptWork *work;
    u16 scriptId;
    u32 level;
    u32 index;

    gsys = FieldScriptEnv_GetGameSystem(env);
    work = FieldScriptEnv_GetScriptWork(env);
    scriptId = VM_Read16(vm);
    if (!FieldScriptEnv_IsReducedFeatureLevel(env)) {
        index = ScriptWork_AddVM(work, FieldScriptEnv_GetZoneID(env), scriptId);
        SetScriptEnvVMIndex(env, index);
        FieldScriptEnv_Save(env);
        VM_SetNativeCallback(vm, ScriptNative_WaitFinishSubScript);
        return TRUE;
    }
    FieldScriptEnv_Save(env);
    level = FieldScriptEnv_GetFeatureLevel(env);
    FieldScript_Run(gsys, work, scriptId, level);
    FieldScriptEnv_Restore(env);
    return FALSE;
}

BOOL ScriptCommand_Vm_RTEndGlobal(VM *vm, FieldScriptEnv *env) {
    FieldScriptEnv_GetScriptWork(env);
    VM_Halt(vm);
    return TRUE;
}

BOOL ScriptCommand_Vm_VMJump(VM *vm, FieldScriptEnv *env) {
    u32 offset = VM_Read32(vm);

    VM_Jump(vm, vm->pc + offset);
    return FALSE;
}

BOOL ScriptCommand_Vm_VMJumpIf(VM *vm, FieldScriptEnv *env) {
    u8 condition = VM_Read8(vm);
    u32 offset = VM_Read32(vm);

    if (condition == CMP_STACK) {
        if (VM_StackPop(vm) != 1) {
            VM_Jump(vm, vm->pc + offset);
        }
    } else if (VM_CMP_LUT[condition][vm->cmpResult] == 1) {
        VM_Jump(vm, vm->pc + offset);
    }
    return FALSE;
}

BOOL ScriptCommand_Vm_VMCallIf(VM *vm, FieldScriptEnv *env) {
    u8 condition = VM_Read8(vm);
    u32 offset = VM_Read32(vm);

    if (VM_CMP_LUT[condition][vm->cmpResult] == 1) {
        VM_Call(vm, vm->pc + offset);
    }
    return FALSE;
}

BOOL ScriptCommand_Vm_RTReserveScript(VM *vm, FieldScriptEnv *env) {
    u16 scriptId = VM_Read16(vm);
    FieldStatus *status = GameData_GetFieldStatus(FieldScriptEnv_GetGameData(env));

    FieldStatus_ReserveScript(status, scriptId);
    return FALSE;
}

BOOL ScriptCommand_Vm_FieldGetContinueFlag(VM *vm, FieldScriptEnv *env) {
    u16 *value = ScriptReadVar(vm, env);
    FieldStatus *status = GameData_GetFieldStatus(FieldScriptEnv_GetGameData(env));

    *value = FieldStatus_CheckContinueFlag(status);
    return FALSE;
}

BOOL ScriptCommand_Vm_FlagSet(VM *vm, FieldScriptEnv *env) {
    EventWork *eventWork = GameData_GetEventWork(FieldScriptEnv_GetGameData(env));
    u16 flag = ScriptReadAny(vm, env);

    EventWork_FlagSet(eventWork, flag);
    return FALSE;
}

BOOL ScriptCommand_Vm_FlagReset(VM *vm, FieldScriptEnv *env) {
    EventWork *eventWork = GameData_GetEventWork(FieldScriptEnv_GetGameData(env));
    u16 flag = ScriptReadAny(vm, env);

    EventWork_FlagReset(eventWork, flag);
    return FALSE;
}

BOOL ScriptCommand_Vm_FlagGet(VM *vm, FieldScriptEnv *env) {
    EventWork *eventWork = GameData_GetEventWork(FieldScriptEnv_GetGameData(env));
    u16 flag = ScriptReadAny(vm, env);
    u16 *value = ScriptReadVar(vm, env);

    *value = EventWork_FlagGet(eventWork, flag);
    return FALSE;
}

BOOL ScriptCommand_Vm_WorkAdd(VM *vm, FieldScriptEnv *env) {
    u16 *value = ScriptReadVar(vm, env);
    u16 operand = ScriptReadAny(vm, env);

    *value += operand;
    return FALSE;
}

BOOL ScriptCommand_Vm_WorkSub(VM *vm, FieldScriptEnv *env) {
    u16 *value = ScriptReadVar(vm, env);
    u16 operand = ScriptReadAny(vm, env);

    *value -= operand;
    return FALSE;
}

BOOL ScriptCommand_Vm_WorkMul(VM *vm, FieldScriptEnv *env) {
    u16 *value = ScriptReadVar(vm, env);
    u16 operand = ScriptReadAny(vm, env);

    *value *= operand;
    return FALSE;
}

BOOL ScriptCommand_Vm_WorkDiv(VM *vm, FieldScriptEnv *env) {
    u16 *value = ScriptReadVar(vm, env);
    u16 operand = ScriptReadAny(vm, env);

    *value /= operand;
    return FALSE;
}

BOOL ScriptCommand_Vm_WorkMod(VM *vm, FieldScriptEnv *env) {
    u16 *value = ScriptReadVar(vm, env);
    u16 operand = ScriptReadAny(vm, env);

    *value %= operand;
    return FALSE;
}

BOOL ScriptCommand_Vm_WorkAnd(VM *vm, FieldScriptEnv *env) {
    u16 *value = ScriptReadVar(vm, env);
    u16 operand = ScriptReadAny(vm, env);

    *value &= operand;
    return FALSE;
}

BOOL ScriptCommand_Vm_WorkOr(VM *vm, FieldScriptEnv *env) {
    u16 *value = ScriptReadVar(vm, env);
    u16 operand = ScriptReadAny(vm, env);

    *value |= operand;
    return FALSE;
}

BOOL ScriptCommand_Vm_WorkSetConst(VM *vm, FieldScriptEnv *env) {
    u16 *value = ScriptReadVar(vm, env);

    *value = VM_Read16(vm);
    return FALSE;
}

BOOL ScriptCommand_Vm_WorkGet(VM *vm, FieldScriptEnv *env) {
    u16 *dst = ScriptReadVar(vm, env);
    u16 *src = ScriptReadVar(vm, env);

    *dst = *src;
    return FALSE;
}

BOOL ScriptCommand_Vm_WorkSet(VM *vm, FieldScriptEnv *env) {
    u16 *value = ScriptReadVar(vm, env);

    *value = ScriptReadAny(vm, env);
    return FALSE;
}

BOOL ScriptCommand_Vm_ActorsPauseAll(VM *vm, FieldScriptEnv *env) {
    return PauseEventMModels(vm, env);
}

BOOL ScriptCommand_Vm_ActorsUnpauseAll(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    GameData *gameData = GSYS_GetGameData(gsys);
    BOOL wait = FALSE;

    EnableAllActorsMovementScript(env);
    if (FieldSound_BGMGetStackIndex(GameData_GetFieldSoundSystem(gameData)) != 0) {
        ScriptWork_CallEvent(work, EventBGMPopAll_Create(gsys, 0));
        wait = TRUE;
    }
    return wait;
}

BOOL ScriptCommand_Vm_FinishAllEvents(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameEvent *event;

    FieldScriptEnv_GetGameSystem(env);
    event = EventFinishScriptSubEvents_Create(env);
    if (event == NULL) {
        return TRUE;
    }
    ScriptWork_CallEvent(work, event);
    return TRUE;
}

BOOL testAB(VM *vm, void *env) {
    return (GCTX_HIDGetPressedKeys() & 3) != 0;
}

BOOL ScriptCommand_Vm_ABKeyWait(VM *vm, FieldScriptEnv *env) {
    VM_SetNativeCallback(vm, testAB);
    return TRUE;
}

BOOL ScriptNative_LastKeyWait(VM *vm, void *env) {
    return (GCTX_HIDGetPressedKeys() & 0xf3) != 0;
}

BOOL ScriptCommand_Vm_LastKeyWait(VM *vm, FieldScriptEnv *env) {
    VM_SetNativeCallback(vm, ScriptNative_LastKeyWait);
    return TRUE;
}

u16 *ScriptReadVar(VM *vm, FieldScriptEnv *env) {
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    u16 id = VM_Read16(vm);

    return ScriptWork_GetWorkAddr(work, gameData, id);
}

u16 ScriptReadAny(VM *vm, FieldScriptEnv *env) {
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    u16 value = VM_Read16(vm);

    return ScriptWork_ResolveHybridValue(work, gameData, value);
}

u16 FieldScriptEnv_GetZoneID(FieldScriptEnv *env) {
    return PlayerState_GetZoneID(GameData_GetPlayerState(FieldScriptEnv_GetGameData(env)));
}
