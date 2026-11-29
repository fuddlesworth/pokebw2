// The battle facilities' events: picking the Pokémon to enter, and a Trainer's message in a balloon. The name is a
// guess after fld_btl_inst_tool.c, which follows it
#include "types.h"
#include "app/party_list/party_list.h"
#include "app/pokemon_status/pokemon_status.h"
#include "battle/facility/facility_event.h"
#include "constants/arc.h"
#include "constants/text_banks.h"
#include "field/actor/actor.h"
#include "field/map/map.h"
#include "field/menu/menu_message_bg.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/input/input_key.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_pokemon_regulation.h"
#include "system/game/game_data.h"
#include "system/game/game_event.h"
#include "system/game/game_field_event.h"
#include "system/game/game_system.h"
#include "system/save_data/save_data_pokedex.h"
#include "system/system_easy_chat.h"

typedef struct {
    GameSystem *gsys;
    Field *field;
    PokemonStatusParam summaryParam;
    PokemonListParam partyParam;
    Regulation regulation;
    u32 *result;
    u32 *choice;
    u8 *picked;
    PokemonParty *party;
    PokemonParty *entered;
} BattleInstPokemonSelectWork;

typedef struct {
    GameSystem *gsys;
    VecFx32 pos;
    ActorMessageWindow *messageWindow;
    StringBuf *stringBuffer;
    u32 unk18;
} BattleInstTrainerMessageWork;

static GameEventReturnCode EventBattleInstPokemonSelect_Callback(GameEvent *event, u32 *state, void *data);
static GameEventReturnCode EventBattleInstTrainerMessage_Callback(GameEvent *event, u32 *state, void *data);

GameEvent *EventBattleInstPokemonSelect_Create(GameSystem *gsys, u32 battleType, u32 mode, u32 regulationId,
                                               PokemonParty *party, u8 *picked, u32 *choice, u32 *result,
                                               PokemonParty *entered) {
    Field *field = GSYS_GetField(gsys);
    GameEvent *event =
        GameEvent_Create(gsys, NULL, EventBattleInstPokemonSelect_Callback, sizeof(BattleInstPokemonSelectWork));
    BattleInstPokemonSelectWork *work = GameEvent_GetData(event);
    PokemonListParam *partyParam;
    PokemonStatusParam *summaryParam;
    GameData *gameData;
    PokemonDexSave *pokedex;

    work->gsys = gsys;
    work->field = field;
    work->picked = picked;
    work->choice = choice;
    work->result = result;
    work->party = party;
    work->entered = entered;
    partyParam = &work->partyParam;
    PokemonListParam_Setup(partyParam, GSYS_GetGameData(gsys), mode, party);
    PokemonRegulation_Load(regulationId, &work->regulation);
    partyParam->regulation = &work->regulation;
    partyParam->unk48 = battleType;
    summaryParam = &work->summaryParam;
    gameData = GSYS_GetGameData(gsys);
    pokedex = GameData_GetPokedex(gameData);
    MI_CpuFill8(summaryParam, 0, sizeof(PokemonStatusParam));
    summaryParam->party = party;
    summaryParam->dataType = PSTATUS_DATA_PARTY;
    summaryParam->partyCount = PokemonParty_GetPkmCount(party);
    summaryParam->mode = PSTATUS_MODE_NORMAL;
    summaryParam->page = PSTATUS_PAGE_INFO;
    summaryParam->gameData = gameData;
    summaryParam->isNationalDex = PokemonDex_IsNationalObtained(pokedex);
    return event;
}

static GameEventReturnCode EventBattleInstPokemonSelect_Callback(GameEvent *event, u32 *state, void *data) {
    BattleInstPokemonSelectWork *work = data;
    GameSystem *gsys = work->gsys;
    int i, count;

    switch (*state) {
    case 0:
        GameEvent_ChainNext(
            event, CallFieldMapEntranceOutTransitionDefault(gsys, work->field, FIELD_TRANSITION_FADE_BLACK, 0));
        (*state)++;
        break;
    case 1:
        GameEvent_ChainNext(event, CreateFieldCloseEvent(gsys, work->field));
        (*state)++;
        break;
    case 2:
        GameEvent_ChainNext(event, EventPokemonList_Create(gsys, work->field, &work->partyParam, &work->summaryParam));
        (*state)++;
        break;
    case 3:
        GameEvent_ChainNext(event, EventFieldOpen_CreateHeadless(gsys));
        (*state)++;
        break;
    case 4:
        GameEvent_ChainNext(
            event, CallFieldMapEntranceInTransition(gsys, work->field, FIELD_TRANSITION_FADE_BLACK, 0, 1, 0, 0));
        MI_CpuCopy8(work->partyParam.picked, work->picked, sizeof(work->partyParam.picked));
        *work->choice = work->partyParam.index;
        *work->result = work->partyParam.result;
        if (*work->choice != 7 && *work->choice != 8 && work->entered != NULL) {
            count = PokemonParty_GetCapacity(work->entered);
            for (i = 0; i < count; i++) {
                int slot = work->picked[i] - 1;

                if (slot >= 6) {
                    work->picked[i] = 1;
                }
                PokemonParty_AddPkm(work->entered, PokemonParty_GetPkm(work->party, slot));
            }
        }
        (*state)++;
        break;
    case 5:
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

GameEvent *EventBattleInstTrainerMessage_Create(GameSystem *gsys, BSubwayTrainer *trainers, u32 index, u16 actorId) {
    GameEvent *event;
    GameData *gameData = GSYS_GetGameData(gsys);
    FieldMessageBG *messageBGSystem = Field_GetMessageBGSystem(GSYS_GetField(gsys));
    BattleInstTrainerMessageWork *work;

    event = GameEvent_Create(gsys, NULL, EventBattleInstTrainerMessage_Callback, sizeof(BattleInstTrainerMessageWork));
    work = GameEvent_GetData(event);
    work->gsys = gsys;
    if (trainers->message.type == 0xffff) {
        MessageData *messageData;

        work->stringBuffer = GFL_StringBufCreate(0x5c, HEAPID_GAME_EVENT);
        messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_BATTLE_SUBWAY_TRAINER_MESSAGES,
                                                HEAPID_GAME_EVENT);
        GFL_MessageDataLoadStringBuffer(messageData, trainers->message.id, work->stringBuffer);
        GFL_MessageDataFree(messageData);
    } else {
        work->stringBuffer = EasyChatData_ToString(&trainers[index].message, HEAPID_GAME_EVENT);
    }
    CopyActorWPosition(FindFieldActor(GameData_GetMMSystem(gameData), actorId), &work->pos);
    work->messageWindow = ActorMessageWindow_CheckAndCreate(messageBGSystem, 1, &work->pos, work->stringBuffer, 0, 0);
    return event;
}

static GameEventReturnCode EventBattleInstTrainerMessage_Callback(GameEvent *event, u32 *state, void *data) {
    BattleInstTrainerMessageWork *work = data;

    switch (*state) {
    case 0:
        if (MessageBGPrinter_TalkWindowMain(work->messageWindow) == TRUE) {
            (*state)++;
        }
        break;
    case 1:
        if (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
            MessageBGPrinter_DeleteTalkWindow(work->messageWindow);
            (*state)++;
        }
        break;
    case 2:
        if (MessageBGPrinter_WaitTalkWindowClose(work->messageWindow) == TRUE) {
            GFL_StringBufFree(work->stringBuffer);
            return GAMEEVENT_DONE;
        }
        break;
    }
    return GAMEEVENT_CONTINUE;
}
