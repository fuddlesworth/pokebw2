// Script commands of the field: a Pokémon shown on the screen, the C-Gear warning, the records, the TV and the event
// camera's shake. The ROM has no name for the file; scrcmd_poke_disp.c is descriptive, after its first command. It
// is a file of its own because overlay 36's .rodata has its 8-byte actor setup after the 62-byte answer list of
// scrcmd_pep_quiz.c, which one file's size sort can't give. Names from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0), except ScriptCommand_PokemonDisplay_IsOneShotDRObtained,
// ScriptCommand_PokemonDisplay_TVGenProgramMessageID, ScriptCommand_PokemonDisplay_StartSwapNpcEvent and
// ScriptCommand_PokemonDisplay_JoinAvenueRecordActivity, which are ours
#include "types.h"
#include "constants/arc.h"
#include "constants/pokemon.h"
#include "constants/species.h"
#include "constants/text_banks.h"
#include "field/actor/actor.h"
#include "field/camera/camera.h"
#include "field/event/event_one_time_gifts.h"
#include "field/gimmick/gimmick_special_pokemon_event.h"
#include "field/script/script_command_pokemon_display.h"
#include "gfl/gfl_random.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "pml/pml_pokemon_graphic.h"
#include "pml/pml_pokemon_party.h"
#include "system/easy_chat/easy_chat_word.h"
#include "system/game/game_data.h"
#include "system/game/game_record.h"
#include "system/game/game_system.h"
#include "system/game/game_vm.h"
#include "system/join_avenue/join_avenue_data.h"
#include "system/save_data/save_data_hollow_rival.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "text/system/c_gear_power_warning.h"

typedef struct {
    BmpWindow *window;
    CellActorUnit *unit;
    CellActor *actor;
    u32 chars;
    u32 palette;
    u32 cellAnims;
    u32 frames;
} EventFieldPokemonDisplay;

typedef struct {
    FieldTask *task;
    FieldTaskCallback callback;
    FieldCameraShakeSetup setup;
    u32 unk28;
} EventEvCameraShake;

// The steps of the Pokémon's display: show it for 16 frames, wait for A or B, then free its window
enum {
    POKEMON_DISPLAY_STATE_DELAY,
    POKEMON_DISPLAY_STATE_WAIT_INPUT,
    POKEMON_DISPLAY_STATE_END,
};

// The TV programs whose messages ScriptCommand_PokemonDisplay_TVGenProgramMessageID picks: Interview Unova, or Pokémon
// Idol Chat for the rest of its rolls; Moves for Living; and the Personality Assessment and Horoscope
enum {
    TV_PROGRAM_INTERVIEW,
    TV_PROGRAM_MOVES_FOR_LIVING,
    TV_PROGRAM_HOROSCOPE,
};

// The steps of the camera shake event: start the shake's task, then wait until it ends
enum {
    EV_CAMERA_SHAKE_STATE_START,
    EV_CAMERA_SHAKE_STATE_WAIT,
};

static void EventFieldPokemonDisplay_InitBmpWindow(EventFieldPokemonDisplay *data);
static void EventFieldPokemonDisplay_UpdateBmpWindow(EventFieldPokemonDisplay *data);
static void EventFieldPokemonDisplay_InitCellActor(EventFieldPokemonDisplay *data, u32 species, u32 form, u32 sex,
                                                   u32 rare, u32 personality);
static void EventFieldPokemonDisplay_UpdateCellActor(EventFieldPokemonDisplay *data);
static GameEventReturnCode EventFieldPokemonDisplay_Callback(GameEvent *event, u32 *state, void *data);
static GameEventReturnCode EventEvCameraShake_Callback(GameEvent *event, u32 *state, void *data);

BOOL ScriptCommand_PokemonDisplay_CallPokemonPreview(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    u16 species;
    u16 form;
    u16 sex;
    u16 rare;
    ScriptWork *work;
    GameEvent *event;
    EventFieldPokemonDisplay *data;

    GSYS_GetField(gsys);
    species = ScriptReadAny(vm, env);
    form = ScriptReadAny(vm, env);
    sex = ScriptReadAny(vm, env);
    rare = ScriptReadAny(vm, env);
    work = FieldScriptEnv_GetScriptWork(env);
    event = GameEvent_Create(gsys, NULL, EventFieldPokemonDisplay_Callback, sizeof(EventFieldPokemonDisplay));
    data = GameEvent_GetData(event);
    data->frames = 0;
    EventFieldPokemonDisplay_InitBmpWindow(data);
    EventFieldPokemonDisplay_InitCellActor(data, species, form, sex, rare, 0);
    ScriptWork_CallEvent(work, event);
    return TRUE;
}

static void EventFieldPokemonDisplay_InitBmpWindow(EventFieldPokemonDisplay *data) {
    data->window = BmpWindow_CreateDynamic(1, 10, 3, 12, 12, 10, 1);
    GFL_BitmapFill(BmpWindow_GetBitmap(data->window), 0x11);
    BmpWindow_FlushChar(data->window);
    BmpWindow_FlushMap(data->window);
    BmpWindow_DrawFrame(data->window, 1, 1, 10);
}

static void EventFieldPokemonDisplay_UpdateBmpWindow(EventFieldPokemonDisplay *data) {
    BmpWindow_ClearFrame(data->window, 1);
}

static void EventFieldPokemonDisplay_InitCellActor(EventFieldPokemonDisplay *data, u32 species, u32 form, u32 sex,
                                                   u32 rare, u32 personality) {
    ArcTool *arc;

    data->unit = CellActorUnit_Create(1, 0, HEAPID_TAIL(HEAPID_FIELD_MAP));
    arc = MakePokemonGraphicArcHandle(HEAPID_TAIL(HEAPID_FIELD_MAP));
    data->chars = PokemonGraphic_LoadCellActorChars(arc, species, form, sex, rare, 0, 0, personality, 0,
                                                    HEAPID_TAIL(HEAPID_FIELD_MAP));
    data->palette = PokemonGraphic_LoadCellActorPalette(arc, species, form, sex, rare, 0, 0, 0, 0xc0,
                                                        HEAPID_TAIL(HEAPID_FIELD_MAP));
    GFL_ArcToolFree(arc);
    data->cellAnims =
        PokemonGraphic_LoadCellActorCellAnims(species, form, sex, rare, 0, 0, 1, 0, HEAPID_TAIL(HEAPID_FIELD_MAP));
    {
        CellActorSetup setup = { 0x80, 0x48, 0, 0, 0 };

        data->actor = CellActor_Create(data->unit, data->chars, data->palette, data->cellAnims, &setup, 0,
                                       HEAPID_TAIL(HEAPID_FIELD_MAP));
    }
}

static void EventFieldPokemonDisplay_UpdateCellActor(EventFieldPokemonDisplay *data) {
    CellActor_Delete(data->actor);
    CellActorSystem_FreeChars(data->chars);
    CellActorSystem_FreePltt(data->palette);
    CellActorSystem_FreeCellAnims(data->cellAnims);
    CellActorUnit_Delete(data->unit);
}

static GameEventReturnCode EventFieldPokemonDisplay_Callback(GameEvent *event, u32 *state, void *data) {
    EventFieldPokemonDisplay *disp = data;

    switch (*state) {
    case POKEMON_DISPLAY_STATE_DELAY:
        disp->frames++;
        if (disp->frames > 15) {
            (*state)++;
        }
        break;
    case POKEMON_DISPLAY_STATE_WAIT_INPUT:
        if (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
            EventFieldPokemonDisplay_UpdateCellActor(disp);
            EventFieldPokemonDisplay_UpdateBmpWindow(disp);
            (*state)++;
        }
        break;
    case POKEMON_DISPLAY_STATE_END:
        BmpWindow_Free(disp->window);
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

BOOL ScriptCommand_PokemonDisplay_IsOneShotDRObtained(VM *vm, FieldScriptEnv *env) {
    u16 flag = ScriptReadAny(vm, env);
    u16 *result = ScriptReadVar(vm, env);
    GameData *gameData = GSYS_GetGameData(FieldScriptEnv_GetGameSystem(env));
    TrainerCardSave *card = getTrainerCardDataBlkAddress(gameData);

    *result = isOneShotDRObtained(card, flag, GetGameDataPlayerInfo(gameData));
    return FALSE;
}

BOOL ScriptCommand_PokemonDisplay_CGearControlWarning(VM *vm, FieldScriptEnv *env) {
    ScriptFieldWork *fieldWork = ScriptWork_GetFieldWork(FieldScriptEnv_GetScriptWork(env));
    HeapID heapId = Field_GetHeapID(fieldWork->field);
    FieldMessageBG *messageBGSystem = Field_GetMessageBGSystem(fieldWork->field);

    if (VM_Read16(vm)) {
        MessageData *messageData =
            GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_C_GEAR_POWER_WARNING, heapId);
        BmpWindow *window = BmpWindow_CreateStatic(2, 1, 1, 30, 10, 14, 0x40);
        StringBuf *stringBuffer;

        GFL_BitmapFill(BmpWindow_GetBitmap(window), 0xf);
        BmpWindow_FlushChar(window);
        BmpWindow_FlushMap(window);
        BmpWindow_DrawFrame(window, 0, 1, 13);
        stringBuffer = GFL_StringBufCreate(180, heapId);
        GFL_MessageDataLoadStringBuffer(messageData, CGearPowerWarning_Text_WarningPleaseTurnC, stringBuffer);
        GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(window), 0, 0, stringBuffer,
                                     MessageBGPrinter_GetFont(messageBGSystem));
        BmpWindow_FlushChar(window);
        GFL_BGSystemQueueScriptLoad(2);
        GFL_StringBufFree(stringBuffer);
        GFL_MessageDataFree(messageData);
        BmpWindow_Free(window);
    } else {
        GFL_BGSystemFillScriptArea(2, 0, 0, 0, 32, 12, 0x11);
        GFL_BGSystemQueueScriptLoad(2);
    }
    return FALSE;
}

BOOL ScriptCommand_PokemonDisplay_RecordAdd(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    u16 id = ScriptReadAny(vm, env);
    u16 value = ScriptReadAny(vm, env);

    RecordAdd(getTrainerCardInfoBlkAddress(GameData_GetSaveControl(GSYS_GetGameData(gsys))), id, value);
    return FALSE;
}

BOOL ScriptCommand_PokemonDisplay_RecordGet(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    u16 id = ScriptReadAny(vm, env);
    u16 *result = ScriptReadVar(vm, env);

    *result = RecordGet(getTrainerCardInfoBlkAddress(GameData_GetSaveControl(GSYS_GetGameData(gsys))), id);
    return FALSE;
}

BOOL ScriptCommand_PokemonDisplay_JoinAvenueRecordActivity(VM *vm, FieldScriptEnv *env) {
    JoinAvenue_RecordActivity(VM_Read16(vm));
    return FALSE;
}

BOOL ScriptCommand_PokemonDisplay_TVGenProgramMessageID(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameData *gameData = GSYS_GetGameData(FieldScriptEnv_GetGameSystem(env));
    PlayerInfo *playerInfo = GetGameDataPlayerInfo(gameData);
    WordSet *wordSet = ScriptWork_GetWordSet(work);
    u16 kind = ScriptReadAny(vm, env);
    u16 *result = ScriptReadVar(vm, env);
    PokemonParty *party;
    HollowRivalSave *rival;
    int i;
    int count;
    u32 base;
    u32 value;

    copyVarForText(wordSet, 0, playerInfo);
    i = 0;
    party = GameData_GetParty(gameData);
    count = PokemonParty_GetPkmCount(party);
    for (; i < count; i++) {
        PartyPkm *pkm = PokemonParty_GetPkm(party, i);

        if (PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL) == 0) {
            WordSet_LoadSpeciesName(wordSet, 3, (u16)PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL));
            break;
        }
    }
    if (i == count) {
        WordSet_LoadSpeciesName(wordSet, 3, SPECIES_CINCCINO);
    }
    rival = getHollow_RivalBlk(GameData_GetSaveControl(gameData));
    if (HollowRivalSave_HasSpecies(rival) == TRUE) {
        WordSet_LoadSpeciesName(wordSet, 1, HollowRivalSave_GetSpecies(rival));
    }
    switch (kind) {
    case TV_PROGRAM_INTERVIEW:
        base = 0;
        value = GFL_RandomLC(0x24);
        if (value >= 0x16) {
            value -= 0x16;
            if ((u8)getTrainerGender(playerInfo) == GENDER_MALE) {
                base = 0x24;
            } else {
                base = 0x16;
            }
            if (value >= 10) {
                rival = getHollow_RivalBlk(GameData_GetSaveControl(gameData));
                if (value == 11) {
                    if (HollowRivalSave_IsMet(rival) == FALSE) {
                        value--;
                    }
                } else if (value == 10) {
                    if (HollowRivalSave_IsMet(rival) == TRUE) {
                        value++;
                    }
                }
                if (value == 13) {
                    if (HollowRivalSave_HasSpecies(rival) == FALSE) {
                        value--;
                    }
                } else if (value == 12) {
                    if (HollowRivalSave_HasSpecies(rival) == TRUE) {
                        value++;
                    }
                }
            }
        }
        break;
    case TV_PROGRAM_MOVES_FOR_LIVING:
        base = 0x32;
        value = GFL_RandomLC(0x32);
        break;
    case TV_PROGRAM_HOROSCOPE:
        base = 0x64;
        value = GFL_RandomLC(0x50);
        break;
    default:
        *result = 0;
        return FALSE;
    }
    *result = base + value;
    return FALSE;
}

BOOL ScriptCommand_PokemonDisplay_TVCheckCommercial(VM *vm, FieldScriptEnv *env) {
    BOOL show = FALSE;
    u16 rare = ScriptReadAny(vm, env);
    u16 *result = ScriptReadVar(vm, env);
    u32 roll = GFL_RandomLC(100);

    if (rare) {
        if (roll < 10) {
            show = TRUE;
        }
    } else if (roll < 20) {
        show = TRUE;
    }
    if (show == TRUE) {
        *result = TRUE;
    } else {
        *result = FALSE;
    }
    return FALSE;
}

BOOL ScriptCommand_PokemonDisplay_TVGenCommercialMessageID(VM *vm, FieldScriptEnv *env) {
    u16 *result;

    FieldScriptEnv_GetScriptWork(env);
    GameData_GetSaveControl(GSYS_GetGameData(FieldScriptEnv_GetGameSystem(env)));
    result = ScriptReadVar(vm, env);
    *result = GFL_RandomLC(8) + 0xb4;
    return FALSE;
}

GameEvent *EventEvCameraShake_Create(GameSystem *gsys, FieldCameraShakeSetup *setup) {
    GameEvent *event;
    EventEvCameraShake *data;

    setup->delay = 0;
    setup->mode = CAMERA_SHAKE_BOTH;
    event = GameEvent_Create(gsys, NULL, EventEvCameraShake_Callback, sizeof(EventEvCameraShake));
    data = GameEvent_GetData(event);
    data->setup = *setup;
    return event;
}

static GameEventReturnCode EventEvCameraShake_Callback(GameEvent *event, u32 *state, void *data) {
    Field *field = GSYS_GetField(GameEvent_GetGameSystem(event));
    EventEvCameraShake *shake = GameEvent_GetData(event);
    FieldCameraShakeSetup *setup = &shake->setup;

    switch (*state) {
    case EV_CAMERA_SHAKE_STATE_START:
        shake->task = FieldCameraShakeTask_Create(field, setup);
        shake->callback = FieldTask_GetCallback(shake->task);
        FieldTaskManager_AddTask(Field_GetTaskManager(field), shake->task, 0);
        (*state)++;
        break;
    case EV_CAMERA_SHAKE_STATE_WAIT:
        if (!FieldTaskManager_CheckCallbackRegistered(Field_GetTaskManager(field), shake->callback)) {
            return GAMEEVENT_DONE;
        }
        break;
    }
    return GAMEEVENT_CONTINUE;
}

BOOL ScriptCommand_PokemonDisplay_StartSwapNpcEvent(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    u16 actorId;
    u16 uid;
    VecFx32 pos;
    GameEvent *event;

    GSYS_GetField(gsys);
    actorId = ScriptReadAny(vm, env);
    uid = ScriptReadAny(vm, env);
    CopyActorWPosition(FindFieldActor(GetScriptEnvActorSystem(env), actorId), &pos);
    event = SpecialPokemonEvent_CreateAppear(gsys, &pos, actorId, uid);
    if (event == NULL) {
        return TRUE;
    }
    ScriptWork_CallEvent(work, event);
    return TRUE;
}
