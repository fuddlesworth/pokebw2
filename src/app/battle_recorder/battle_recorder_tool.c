// battle_rec_tool.c (overlay 273, the name its allocations pass): stores a battle's setup in the battle video that is
// loaded, or in Pokéstar Studios' block, and loads it back, converting the parties, the clients and the setup's
// parameters to the form they are kept in

#include "types.h"
#include "app/battle_recorder/battle_recorder_tool.h"
#include "constants/battle.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_string_buffer.h"
#include "pml/pml_pokemon_party.h"
#include "system/battle/battle_setup.h"
#include "system/game/game_config.h"
#include "system/player/player_my_status.h"

// Positions in the movie conversion helpers, independent of BATTLE_REC_CLIENT_* tags; both current callers pass one
// client
enum {
    POKESTAR_RECORD_SLOT_PLAYER = 0,
    POKESTAR_RECORD_SLOT_TRAINER = 1,
};

static void BattleRecordTool_StorePkm(PartyPkm *pkm, BattleRecordPkm *record);
static void BattleRecordTool_StoreParty(PokemonParty *party, BattleRecordParty *record);
static void BattleRecordTool_LoadParty(BattleRecordParty *record, PokemonParty *party, HeapID heapId);
static void BattleRecordTool_StoreParties(const BattleSetup *setup, BattleRecordBody *body);
static void BattleRecordTool_LoadParties(BattleSetup *setup, BattleRecordBody *body, HeapID heapId);
static void BattleRecordTool_StoreClients(const BattleSetup *setup, BattleRecordClient *clients, u32 count);
static void BattleRecordTool_StorePokestarClients(const BattleSetup *setup, BattleRecordClient *clients, u32 count,
                                                  u16 *trainerClass);
static void BattleRecordTool_LoadClients(BattleSetup *setup, BattleRecordClient *clients, u32 count);
static void BattleRecordTool_LoadPokestarClients(BattleSetup *setup, const BattleRecordClient *clients, u32 count,
                                                 u16 trainerClass);
static void BattleRecordTool_StoreTrainer(const BattleSetupTrainer *trainer, BattleRecordTrainer *record);
static void BattleRecordTool_LoadTrainer(BattleSetupTrainer *trainer, const BattleRecordTrainer *record);
static BOOL BattleRecordTool_StoreRecordData(const BattleSetup *setup, BattleRecordBody *body);
static BOOL BattleRecordTool_LoadRecordData(BattleSetup *setup, const BattleRecordBody *body);
static BOOL BattleRecordTool_StoreSetupParams(const BattleSetup *setup, BattleRecordSetup *record);
static BOOL BattleRecordTool_LoadSetupParams(BattleSetup *setup, const BattleRecordSetup *record);
static void BattleRecordTool_StorePokestarParty(const BattleSetup *setup, PokestarBlock *block);
static void BattleRecordTool_LoadPokestarParty(BattleSetup *setup, PokestarBlock *block, HeapID heapId);
static BOOL BattleRecordTool_StorePokestarRecordData(const BattleSetup *setup, PokestarBlock *block);
static BOOL BattleRecordTool_LoadPokestarRecordData(BattleSetup *setup, const PokestarBlock *block);
static void BattleRecordTool_StorePokestarPartyCore(PokemonParty *party, BattleRecordParty *record);
static void BattleRecordTool_LoadPokestarPartyCore(BattleRecordParty *record, PokemonParty *party, HeapID heapId);
static void BattleRecordTool_StorePokestarInfo(const BattleSetup *setup, PokestarBattleInfo *info);
static void BattleRecordTool_LoadPokestarInfo(BattleSetup *setup, const PokestarBattleInfo *info);
static void BattleRecordTool_StorePokestarExtra(const BattleSetup *setup, PokestarBlock *block);
static void BattleRecordTool_LoadPokestarExtra(BattleSetup *setup, const PokestarBlock *block);

// The smaller of two numbers, a on a tie
static inline int BattleRecordTool_Min(int a, int b) {
    return a <= b ? a : b;
}

static void BattleRecordTool_StorePkm(PartyPkm *pkm, BattleRecordPkm *record) {
    PkmBlockA *blockA;
    PkmBlockB *blockB;
    PkmBlockC *blockC;
    PkmBlockD *blockD;
    int i;

    MI_CpuFill8(record, 0, sizeof(BattleRecordPkm));
    if (!pkm->base.partyDecrypted) {
        PML_CryptoRun(&pkm->statusCond, sizeof(PartyPkm) - sizeof(BoxPkm), pkm->base.pid);
        PML_CryptoRun(&pkm->base.contentBuffer, sizeof(PkmBuffer), pkm->base.checksum);
    }
    blockA = PML_PkmGetParamBlockCore(&pkm->base, pkm->base.pid, PKM_DATA_BLOCK_A);
    blockB = PML_PkmGetParamBlockCore(&pkm->base, pkm->base.pid, PKM_DATA_BLOCK_B);
    blockC = PML_PkmGetParamBlockCore(&pkm->base, pkm->base.pid, PKM_DATA_BLOCK_C);
    blockD = PML_PkmGetParamBlockCore(&pkm->base, pkm->base.pid, PKM_DATA_BLOCK_D);

    record->pid = pkm->base.pid;
    record->partyDecrypted = FALSE;
    record->boxDecrypted = FALSE;
    record->badEgg = pkm->base.badEgg;
    record->nature = blockB->nature;
    record->nPokemon = blockB->nPokemon;

    record->species = blockA->species;
    record->item = blockA->item;
    record->id = blockA->id;
    record->exp = blockA->exp;
    record->friendship = blockA->friendship;
    record->ability = blockA->ability;
    record->hpEV = blockA->hpEV;
    record->atkEV = blockA->atkEV;
    record->defEV = blockA->defEV;
    record->speEV = blockA->speEV;
    record->spaEV = blockA->spaEV;
    record->spdEV = blockA->spdEV;
    record->language = blockA->language;

    for (i = 0; i < 4; i++) {
        record->moves[i] = blockB->moves[i];
        record->pp[i] = blockB->pp[i];
        record->ppUps[i] = blockB->ppUps[i];
    }
    record->hpIV = blockB->hpIV;
    record->atkIV = blockB->atkIV;
    record->defIV = blockB->defIV;
    record->speIV = blockB->speIV;
    record->spaIV = blockB->spaIV;
    record->spdIV = blockB->spdIV;
    record->isEgg = blockB->isEgg;
    record->isNicknamed = blockB->isNicknamed;
    record->fatefulEncounter = blockB->fatefulEncounter;
    record->gender = blockB->gender;
    record->form = blockB->form;

    for (i = 0; i < 11; i++) {
        record->nickname[i] = blockC->nickname[i];
    }

    for (i = 0; i < 8; i++) {
        record->otName[i] = blockD->otName[i];
    }
    record->ball = blockD->ball;
    record->pokestarFame = blockD->pokestarFame;

    record->statusCond = pkm->statusCond;
    record->level = pkm->level;
    record->nowHP = pkm->nowHP;
    record->maxHP = pkm->maxHP;
    record->atk = pkm->atk;
    record->def = pkm->def;
    record->spe = pkm->spe;
    record->spa = pkm->spa;
    record->spd = pkm->spd;

    if (!pkm->base.partyDecrypted) {
        PML_CryptoRun(&pkm->statusCond, sizeof(PartyPkm) - sizeof(BoxPkm), pkm->base.pid);
        PML_CryptoRun(&pkm->base.contentBuffer, sizeof(PkmBuffer), pkm->base.checksum);
    }
}

void BattleRecordTool_LoadPkm(BattleRecordPkm *record, PartyPkm *pkm) {
    PkmBlockA *blockA;
    PkmBlockB *blockB;
    PkmBlockC *blockC;
    PkmBlockD *blockD;
    int i;

    MI_CpuFill8(pkm, 0, sizeof(PartyPkm));
    blockA = PML_PkmGetParamBlockCore(&pkm->base, record->pid, PKM_DATA_BLOCK_A);
    blockB = PML_PkmGetParamBlockCore(&pkm->base, record->pid, PKM_DATA_BLOCK_B);
    blockC = PML_PkmGetParamBlockCore(&pkm->base, record->pid, PKM_DATA_BLOCK_C);
    blockD = PML_PkmGetParamBlockCore(&pkm->base, record->pid, PKM_DATA_BLOCK_D);

    pkm->base.pid = record->pid;
    pkm->base.partyDecrypted = FALSE;
    pkm->base.boxDecrypted = FALSE;
    pkm->base.badEgg = record->badEgg;

    blockA->species = record->species;
    blockA->item = record->item;
    blockA->id = record->id;
    blockA->exp = record->exp;
    blockA->friendship = record->friendship;
    blockA->ability = record->ability;
    blockA->hpEV = record->hpEV;
    blockA->atkEV = record->atkEV;
    blockA->defEV = record->defEV;
    blockA->speEV = record->speEV;
    blockA->spaEV = record->spaEV;
    blockA->spdEV = record->spdEV;
    blockA->language = record->language;

    for (i = 0; i < 4; i++) {
        blockB->moves[i] = record->moves[i];
        blockB->pp[i] = record->pp[i];
        blockB->ppUps[i] = record->ppUps[i];
    }
    blockB->hpIV = record->hpIV;
    blockB->atkIV = record->atkIV;
    blockB->defIV = record->defIV;
    blockB->speIV = record->speIV;
    blockB->spaIV = record->spaIV;
    blockB->spdIV = record->spdIV;
    blockB->isEgg = record->isEgg;
    blockB->isNicknamed = record->isNicknamed;
    blockB->fatefulEncounter = record->fatefulEncounter;
    blockB->gender = record->gender;
    blockB->form = record->form;
    blockB->nature = record->nature;
    blockB->nPokemon = record->nPokemon;

    for (i = 0; i < 11; i++) {
        blockC->nickname[i] = record->nickname[i];
    }

    for (i = 0; i < 8; i++) {
        blockD->otName[i] = record->otName[i];
    }
    blockD->ball = record->ball;
    blockD->pokestarFame = record->pokestarFame;

    pkm->statusCond = record->statusCond;
    pkm->level = record->level;
    pkm->nowHP = record->nowHP;
    pkm->maxHP = record->maxHP;
    pkm->atk = record->atk;
    pkm->def = record->def;
    pkm->spe = record->spe;
    pkm->spa = record->spa;
    pkm->spd = record->spd;

    PML_CryptoRun(&pkm->statusCond, sizeof(PartyPkm) - sizeof(BoxPkm), pkm->base.pid);
    pkm->base.checksum = PML_CryptoGenKey(&pkm->base.contentBuffer, sizeof(PkmBuffer));
    PML_CryptoRun(&pkm->base.contentBuffer, sizeof(PkmBuffer), pkm->base.checksum);
}

void BattleRecordTool_StoreSetup(BattleSetup *setup) {
    BattleRecordBody *body;
    PokestarBlock *block;

    switch (setup->studioMode) {
    case BTL_STUDIO_MODE_NONE:
    default:
        body = &gBattleRecordVideo->body;
        BattleRecordTool_StoreParties(setup, body);
        BattleRecordTool_StoreClients(setup, body->clients, 4);
        BattleRecordTool_StoreRecordData(setup, body);
        BattleRecordTool_StoreSetupParams(setup, &body->setup);
        break;
    case BTL_STUDIO_MODE_FILM:
    case BTL_STUDIO_MODE_PLAYBACK:
        block = getPokestarBlock();
        BattleRecordTool_StorePokestarParty(setup, block);
        BattleRecordTool_StorePokestarClients(setup, &block->client, 1, &block->trainerClass);
        BattleRecordTool_StorePokestarRecordData(setup, block);
        BattleRecordTool_StoreSetupParams(setup, &block->setup);
        BattleRecordTool_StorePokestarInfo(setup, &block->info);
        BattleRecordTool_StorePokestarExtra(setup, block);
        break;
    }
}

void BattleRecordTool_LoadSetup(BattleSetup *setup, u32 source, HeapID heapId) {
    BattleRecordBody *body;
    PokestarBlock *block;

    switch (source) {
    case BATTLE_RECORD_TOOL_SOURCE_VIDEO:
    default:
        body = &gBattleRecordVideo->body;
        BattleRecordTool_LoadParties(setup, body, heapId);
        BattleRecordTool_LoadClients(setup, body->clients, 4);
        BattleRecordTool_LoadRecordData(setup, body);
        BattleRecordTool_LoadSetupParams(setup, &body->setup);
        break;
    case BATTLE_RECORD_TOOL_SOURCE_POKESTAR:
        block = getPokestarBlock();
        BattleRecordTool_LoadPokestarParty(setup, block, heapId);
        BattleRecordTool_LoadPokestarClients(setup, &block->client, 1, block->trainerClass);
        BattleRecordTool_LoadPokestarRecordData(setup, block);
        BattleRecordTool_LoadSetupParams(setup, &block->setup);
        BattleRecordTool_LoadPokestarInfo(setup, &block->info);
        BattleRecordTool_LoadPokestarExtra(setup, block);
        setup->studioMode = BTL_STUDIO_MODE_PLAYBACK;
        break;
    }
}

static void BattleRecordTool_StoreParty(PokemonParty *party, BattleRecordParty *record) {
    int i;

    MI_CpuFill8(record, 0, sizeof(BattleRecordParty));
    if (PokemonParty_GetPkmCount(party) != 0) {
        record->capacity = PokemonParty_GetCapacity(party);
        record->count = PokemonParty_GetPkmCount(party);
        for (i = 0; i < record->count; i++) {
            BattleRecordTool_StorePkm(PokemonParty_GetPkm(party, i), &record->pkm[i]);
        }
    }
}

static void BattleRecordTool_LoadParty(BattleRecordParty *record, PokemonParty *party, HeapID heapId) {
    int i;
    PartyPkm *pkm = GFL_HeapAllocate(HEAPID_TAIL(heapId), PokemonParty_GetPkmRawSize(), TRUE, "battle_rec_tool.c", 266);

    PokemonParty_InitCore(party, record->capacity);
    for (i = 0; i < record->count; i++) {
        BattleRecordTool_LoadPkm(&record->pkm[i], pkm);
        PokemonParty_SetParam(pkm, 0x9f, 0);
        PokemonParty_AddPkm(party, pkm);
    }
    GFL_HeapFree(pkm);
}

static void BattleRecordTool_StoreParties(const BattleSetup *setup, BattleRecordBody *body) {
    u32 i;

    MI_CpuFill8(body->parties, 0, sizeof(body->parties));
    for (i = 0; i < 4; i++) {
        if (setup->party[i] != NULL) {
            BattleRecordTool_StoreParty(setup->party[i], &body->parties[i]);
        }
    }
}

static void BattleRecordTool_LoadParties(BattleSetup *setup, BattleRecordBody *body, HeapID heapId) {
    u32 i;

    for (i = 0; i < 4; i++) {
        if (setup->party[i] != NULL) {
            BattleRecordTool_LoadParty(&body->parties[i], setup->party[i], heapId);
        }
    }
}

static void BattleRecordTool_StoreClients(const BattleSetup *setup, BattleRecordClient *clients, u32 count) {
    u32 i;

    for (i = 0; i < count; i++) {
        if (setup->trainers[i] != NULL) {
            BattleRecordTool_StoreTrainer(setup->trainers[i], &clients[i].info.trainer);
            clients[i].type = BATTLE_RECORD_CLIENT_TRAINER;
        } else if (setup->playerInfo[i] != NULL) {
            PlayerInfo_Copy(setup->playerInfo[i], &clients[i].info.player);
            clients[i].type = BATTLE_RECORD_CLIENT_PLAYER;
        } else {
            clients[i].type = BATTLE_RECORD_CLIENT_NONE;
        }
        clients[i].chatterEffect = setup->chatterEffects[i];
    }
}

static void BattleRecordTool_StorePokestarClients(const BattleSetup *setup, BattleRecordClient *clients, u32 count,
                                                  u16 *trainerClass) {
    u32 i;

    for (i = 0; i < count; i++) {
        switch (i) {
        case POKESTAR_RECORD_SLOT_PLAYER:
            PlayerInfo_Copy(setup->playerInfo[i], &clients[i].info.player);
            if (setup->trainers[i] != NULL) {
                *trainerClass = setup->trainers[i]->trainerClass;
            } else if (getTrainerGender(setup->playerInfo[i]) == GENDER_MALE) {
                *trainerClass = 0;
            } else {
                *trainerClass = 1;
            }
            // The movie record holds player bytes with the trainer tag.
            clients[i].type = BATTLE_RECORD_CLIENT_TRAINER;
            break;
        case POKESTAR_RECORD_SLOT_TRAINER:
            BattleRecordTool_StoreTrainer(setup->trainers[i], &clients[i].info.trainer);
            clients[i].type = BATTLE_RECORD_CLIENT_TRAINER;
            break;
        }
        clients[i].chatterEffect = setup->chatterEffects[i];
    }
}

static void BattleRecordTool_LoadClients(BattleSetup *setup, BattleRecordClient *clients, u32 count) {
    u32 i;
    BattleRecordClient *client;

    for (i = 0; i < count; i++) {
        client = &clients[i];
        switch (clients[i].type) {
        case BATTLE_RECORD_CLIENT_PLAYER:
            PlayerInfo_Copy(&client->info.player, setup->playerInfo[i]);
            break;
        case BATTLE_RECORD_CLIENT_TRAINER:
            BattleRecordTool_LoadTrainer(setup->trainers[i], &client->info.trainer);
            break;
        }
        setup->chatterEffects[i] = client->chatterEffect;
    }
}

static void BattleRecordTool_LoadPokestarClients(BattleSetup *setup, const BattleRecordClient *clients, u32 count,
                                                 u16 trainerClass) {
    u32 i;

    for (i = 0; i < count; i++) {
        switch (i) {
        case POKESTAR_RECORD_SLOT_PLAYER:
            PlayerInfo_Copy(&clients[i].info.player, setup->playerInfo[i]);
            setup->trainers[i]->trainerId = 1;
            setup->trainers[i]->trainerClass = trainerClass;
            break;
        case POKESTAR_RECORD_SLOT_TRAINER:
            BattleRecordTool_LoadTrainer(setup->trainers[i], &clients[i].info.trainer);
            break;
        }
        setup->chatterEffects[i] = clients[i].chatterEffect;
    }
}

static void BattleRecordTool_StoreTrainer(const BattleSetupTrainer *trainer, BattleRecordTrainer *record) {
    u32 i;

    record->trainerId = trainer->trainerId;
    record->trainerClass = trainer->trainerClass;
    record->aiFlags = trainer->aiFlags;
    record->windowWords = trainer->windowWords;
    record->loseWords = trainer->loseWords;
    for (i = 0; i < 4; i++) {
        record->items[i] = trainer->items[i];
    }
    GFL_StringBufStoreString(trainer->name, record->name, 16);
}

static void BattleRecordTool_LoadTrainer(BattleSetupTrainer *trainer, const BattleRecordTrainer *record) {
    u32 i;
    const u16 *str;

    trainer->trainerId = record->trainerId;
    trainer->trainerClass = record->trainerClass;
    trainer->aiFlags = record->aiFlags;
    trainer->windowWords = record->windowWords;
    trainer->loseWords = record->loseWords;
    for (i = 0; i < 4; i++) {
        trainer->items[i] = record->items[i];
    }
    GFL_StringBufLoadString(trainer->name, record->name);
    str = GFL_StringBufGetStringPtr(trainer->name);
    while (*str != GFL_StringBufGetTerminator()) {
        str++;
    }
}

static BOOL BattleRecordTool_StoreRecordData(const BattleSetup *setup, BattleRecordBody *body) {
    void *data = setup->recordBuffer;
    u32 size;

    if (data != NULL) {
        size = setup->recordSize;
        if (size < sizeof(body->data)) {
            body->dataSize = size;
            MI_CpuCopy8(data, body->data, size);
            return TRUE;
        }
    }
    return FALSE;
}

static BOOL BattleRecordTool_LoadRecordData(BattleSetup *setup, const BattleRecordBody *body) {
    setup->recordSize = body->dataSize;
    MI_CpuCopy8(body->data, setup->recordBuffer, setup->recordSize);
    return TRUE;
}

static BOOL BattleRecordTool_StoreSetupParams(const BattleSetup *setup, BattleRecordSetup *record) {
    record->env = setup->fieldSituation.env;
    record->rand = setup->rand;
    record->bgm = setup->fieldSituation.bgm;
    record->windowBgm = setup->fieldSituation.windowBgm;
    record->battleType = setup->battleType;
    record->battleStyle = setup->battleStyle;
    record->multiMode = setup->fieldSituation.multiMode;
    record->unk30 = setup->resultCount;
    record->playerClientId = setup->fieldSituation.playerClientId;
    record->launcherEnabled = setup->shooterSettings.launcher ? TRUE : FALSE;
    initConfig(setup->config, (Config *)record->config);
    return TRUE;
}

static BOOL BattleRecordTool_LoadSetupParams(BattleSetup *setup, const BattleRecordSetup *record) {
    setup->fieldSituation.env = record->env;
    setup->rand = record->rand;
    setup->fieldSituation.bgm = record->bgm;
    setup->fieldSituation.windowBgm = record->windowBgm;
    setup->battleType = record->battleType;
    setup->battleStyle = record->battleStyle;
    setup->fieldSituation.multiMode = record->multiMode;
    setup->resultCount = record->unk30;
    setup->fieldSituation.playerClientId = record->playerClientId;
    setup->shooterSettings.launcher = record->launcherEnabled;
    return TRUE;
}

static void BattleRecordTool_StorePokestarParty(const BattleSetup *setup, PokestarBlock *block) {
    MI_CpuFill8(&block->party, 0, sizeof(BattleRecordParty));
    if (setup->party[0] != NULL) {
        BattleRecordTool_StorePokestarPartyCore(setup->party[0], &block->party);
    }
}

static void BattleRecordTool_LoadPokestarParty(BattleSetup *setup, PokestarBlock *block, HeapID heapId) {
    if (setup->party[0] != NULL) {
        BattleRecordTool_LoadPokestarPartyCore(&block->party, setup->party[0], heapId);
    }
}

static BOOL BattleRecordTool_StorePokestarRecordData(const BattleSetup *setup, PokestarBlock *block) {
    void *data = setup->recordBuffer;
    u32 size;

    if (data != NULL) {
        size = setup->recordSize;
        if (size < sizeof(block->data)) {
            block->dataSize = size;
            MI_CpuCopy8(data, block->data, size);
            return TRUE;
        }
    }
    return FALSE;
}

static BOOL BattleRecordTool_LoadPokestarRecordData(BattleSetup *setup, const PokestarBlock *block) {
    setup->recordSize = block->dataSize;
    MI_CpuCopy8(block->data, setup->recordBuffer, setup->recordSize);
    return TRUE;
}

static void BattleRecordTool_StorePokestarPartyCore(PokemonParty *party, BattleRecordParty *record) {
    int i;

    MI_CpuFill8(record, 0, sizeof(BattleRecordParty));
    if (PokemonParty_GetPkmCount(party) != 0) {
        record->capacity = BattleRecordTool_Min(PARTY_SIZE, PokemonParty_GetCapacity(party));
        record->count = BattleRecordTool_Min(PokemonParty_GetPkmCount(party), record->capacity);
        for (i = 0; i < record->count; i++) {
            BattleRecordTool_StorePkm(PokemonParty_GetPkm(party, i), &record->pkm[i]);
        }
    }
}

static void BattleRecordTool_LoadPokestarPartyCore(BattleRecordParty *record, PokemonParty *party, HeapID heapId) {
    int i;
    PartyPkm *pkm = GFL_HeapAllocate(HEAPID_TAIL(heapId), PokemonParty_GetPkmRawSize(), TRUE, "battle_rec_tool.c", 742);

    PokemonParty_InitCore(party, PARTY_SIZE);
    for (i = 0; i < record->count; i++) {
        BattleRecordTool_LoadPkm(&record->pkm[i], pkm);
        PokemonParty_SetParam(pkm, 0x9f, 0);
        PokemonParty_AddPkm(party, pkm);
    }
    GFL_HeapFree(pkm);
}

static void BattleRecordTool_StorePokestarInfo(const BattleSetup *setup, PokestarBattleInfo *info) {
    info->movie = setup->studioMovie;
    info->ending = setup->studioEnding;
    MI_CpuCopy8(setup->studioChoices, info->studioChoices, sizeof(info->studioChoices));
}

static void BattleRecordTool_LoadPokestarInfo(BattleSetup *setup, const PokestarBattleInfo *info) {
    setup->studioMovie = info->movie;
    setup->studioEnding = info->ending;
    MI_CpuCopy8(info->studioChoices, setup->studioChoices, sizeof(setup->studioChoices));
}

static void BattleRecordTool_StorePokestarExtra(const BattleSetup *setup, PokestarBlock *block) {
    block->audienceCount = setup->audienceCount;
    block->studioCast = setup->studioCast;
    block->score = setup->studioScore;
}

static void BattleRecordTool_LoadPokestarExtra(BattleSetup *setup, const PokestarBlock *block) {
    setup->audienceCount = block->audienceCount;
    setup->studioCast = block->studioCast;
}
