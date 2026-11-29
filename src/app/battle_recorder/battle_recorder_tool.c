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

static void BattleRecordTool_StorePkm(PartyPkm *pkm, BattleRecordPkm *rec);
static void BattleRecordTool_StoreParty(PokeParty *party, BattleRecordParty *rec);
static void BattleRecordTool_LoadParty(BattleRecordParty *rec, PokeParty *party, HeapID heapId);
static void BattleRecordTool_StoreParties(const BtlSetup *setup, BattleRecordBody *body);
static void BattleRecordTool_LoadParties(BtlSetup *setup, BattleRecordBody *body, HeapID heapId);
static void BattleRecordTool_StoreClients(const BtlSetup *setup, BattleRecordClient *clients, u32 count);
static void BattleRecordTool_StorePokestarClients(const BtlSetup *setup, BattleRecordClient *clients, u32 count,
                                                  u16 *trainerClass);
static void BattleRecordTool_LoadClients(BtlSetup *setup, BattleRecordClient *clients, u32 count);
static void BattleRecordTool_LoadPokestarClients(BtlSetup *setup, const BattleRecordClient *clients, u32 count,
                                                 u16 trainerClass);
static void BattleRecordTool_StoreTrainer(const BtlSetupTrainer *trainer, BattleRecordTrainer *rec);
static void BattleRecordTool_LoadTrainer(BtlSetupTrainer *trainer, const BattleRecordTrainer *rec);
static BOOL BattleRecordTool_StoreRecordData(const BtlSetup *setup, BattleRecordBody *body);
static BOOL BattleRecordTool_LoadRecordData(BtlSetup *setup, const BattleRecordBody *body);
static BOOL BattleRecordTool_StoreSetupParams(const BtlSetup *setup, BattleRecordSetup *rec);
static BOOL BattleRecordTool_LoadSetupParams(BtlSetup *setup, const BattleRecordSetup *rec);
static void BattleRecordTool_StorePokestarParty(const BtlSetup *setup, PokestarBlock *block);
static void BattleRecordTool_LoadPokestarParty(BtlSetup *setup, PokestarBlock *block, HeapID heapId);
static BOOL BattleRecordTool_StorePokestarRecordData(const BtlSetup *setup, PokestarBlock *block);
static BOOL BattleRecordTool_LoadPokestarRecordData(BtlSetup *setup, const PokestarBlock *block);
static void BattleRecordTool_StorePokestarPartyCore(PokeParty *party, BattleRecordParty *rec);
static void BattleRecordTool_LoadPokestarPartyCore(BattleRecordParty *rec, PokeParty *party, HeapID heapId);
static void BattleRecordTool_StorePokestarInfo(const BtlSetup *setup, PokestarBattleInfo *info);
static void BattleRecordTool_LoadPokestarInfo(BtlSetup *setup, const PokestarBattleInfo *info);
static void BattleRecordTool_StorePokestarExtra(const BtlSetup *setup, PokestarBlock *block);
static void BattleRecordTool_LoadPokestarExtra(BtlSetup *setup, const PokestarBlock *block);

// The smaller of two numbers, a on a tie
static inline int BattleRecordTool_Min(int a, int b) {
    return a <= b ? a : b;
}

static void BattleRecordTool_StorePkm(PartyPkm *pkm, BattleRecordPkm *rec) {
    PkmBlockA *blockA;
    PkmBlockB *blockB;
    PkmBlockC *blockC;
    PkmBlockD *blockD;
    int i;

    MI_CpuFill8(rec, 0, sizeof(BattleRecordPkm));
    if (!pkm->base.partyDecrypted) {
        PML_CryptoRun(&pkm->statusCond, sizeof(PartyPkm) - sizeof(BoxPkm), pkm->base.pid);
        PML_CryptoRun(&pkm->base.contentBuffer, sizeof(PkmBuffer), pkm->base.checksum);
    }
    blockA = PML_PkmGetParamBlockCore(&pkm->base, pkm->base.pid, PKM_DATA_BLOCK_A);
    blockB = PML_PkmGetParamBlockCore(&pkm->base, pkm->base.pid, PKM_DATA_BLOCK_B);
    blockC = PML_PkmGetParamBlockCore(&pkm->base, pkm->base.pid, PKM_DATA_BLOCK_C);
    blockD = PML_PkmGetParamBlockCore(&pkm->base, pkm->base.pid, PKM_DATA_BLOCK_D);

    rec->pid = pkm->base.pid;
    rec->partyDecrypted = FALSE;
    rec->boxDecrypted = FALSE;
    rec->badEgg = pkm->base.badEgg;
    rec->nature = blockB->nature;
    rec->nPokemon = blockB->nPokemon;

    rec->species = blockA->species;
    rec->item = blockA->item;
    rec->id = blockA->id;
    rec->exp = blockA->exp;
    rec->friendship = blockA->friendship;
    rec->ability = blockA->ability;
    rec->hpEV = blockA->hpEV;
    rec->atkEV = blockA->atkEV;
    rec->defEV = blockA->defEV;
    rec->speEV = blockA->speEV;
    rec->spaEV = blockA->spaEV;
    rec->spdEV = blockA->spdEV;
    rec->language = blockA->language;

    for (i = 0; i < 4; i++) {
        rec->moves[i] = blockB->moves[i];
        rec->pp[i] = blockB->pp[i];
        rec->ppUps[i] = blockB->ppUps[i];
    }
    rec->hpIV = blockB->hpIV;
    rec->atkIV = blockB->atkIV;
    rec->defIV = blockB->defIV;
    rec->speIV = blockB->speIV;
    rec->spaIV = blockB->spaIV;
    rec->spdIV = blockB->spdIV;
    rec->isEgg = blockB->isEgg;
    rec->isNicknamed = blockB->isNicknamed;
    rec->fatefulEncounter = blockB->fatefulEncounter;
    rec->gender = blockB->gender;
    rec->form = blockB->form;

    for (i = 0; i < 11; i++) {
        rec->nickname[i] = blockC->nickname[i];
    }

    for (i = 0; i < 8; i++) {
        rec->otName[i] = blockD->otName[i];
    }
    rec->ball = blockD->ball;
    rec->pokestarFame = blockD->pokestarFame;

    rec->statusCond = pkm->statusCond;
    rec->level = pkm->level;
    rec->nowHP = pkm->nowHP;
    rec->maxHP = pkm->maxHP;
    rec->atk = pkm->atk;
    rec->def = pkm->def;
    rec->spe = pkm->spe;
    rec->spa = pkm->spa;
    rec->spd = pkm->spd;

    if (!pkm->base.partyDecrypted) {
        PML_CryptoRun(&pkm->statusCond, sizeof(PartyPkm) - sizeof(BoxPkm), pkm->base.pid);
        PML_CryptoRun(&pkm->base.contentBuffer, sizeof(PkmBuffer), pkm->base.checksum);
    }
}

void BattleRecordTool_LoadPkm(BattleRecordPkm *rec, PartyPkm *pkm) {
    PkmBlockA *blockA;
    PkmBlockB *blockB;
    PkmBlockC *blockC;
    PkmBlockD *blockD;
    int i;

    MI_CpuFill8(pkm, 0, sizeof(PartyPkm));
    blockA = PML_PkmGetParamBlockCore(&pkm->base, rec->pid, PKM_DATA_BLOCK_A);
    blockB = PML_PkmGetParamBlockCore(&pkm->base, rec->pid, PKM_DATA_BLOCK_B);
    blockC = PML_PkmGetParamBlockCore(&pkm->base, rec->pid, PKM_DATA_BLOCK_C);
    blockD = PML_PkmGetParamBlockCore(&pkm->base, rec->pid, PKM_DATA_BLOCK_D);

    pkm->base.pid = rec->pid;
    pkm->base.partyDecrypted = FALSE;
    pkm->base.boxDecrypted = FALSE;
    pkm->base.badEgg = rec->badEgg;

    blockA->species = rec->species;
    blockA->item = rec->item;
    blockA->id = rec->id;
    blockA->exp = rec->exp;
    blockA->friendship = rec->friendship;
    blockA->ability = rec->ability;
    blockA->hpEV = rec->hpEV;
    blockA->atkEV = rec->atkEV;
    blockA->defEV = rec->defEV;
    blockA->speEV = rec->speEV;
    blockA->spaEV = rec->spaEV;
    blockA->spdEV = rec->spdEV;
    blockA->language = rec->language;

    for (i = 0; i < 4; i++) {
        blockB->moves[i] = rec->moves[i];
        blockB->pp[i] = rec->pp[i];
        blockB->ppUps[i] = rec->ppUps[i];
    }
    blockB->hpIV = rec->hpIV;
    blockB->atkIV = rec->atkIV;
    blockB->defIV = rec->defIV;
    blockB->speIV = rec->speIV;
    blockB->spaIV = rec->spaIV;
    blockB->spdIV = rec->spdIV;
    blockB->isEgg = rec->isEgg;
    blockB->isNicknamed = rec->isNicknamed;
    blockB->fatefulEncounter = rec->fatefulEncounter;
    blockB->gender = rec->gender;
    blockB->form = rec->form;
    blockB->nature = rec->nature;
    blockB->nPokemon = rec->nPokemon;

    for (i = 0; i < 11; i++) {
        blockC->nickname[i] = rec->nickname[i];
    }

    for (i = 0; i < 8; i++) {
        blockD->otName[i] = rec->otName[i];
    }
    blockD->ball = rec->ball;
    blockD->pokestarFame = rec->pokestarFame;

    pkm->statusCond = rec->statusCond;
    pkm->level = rec->level;
    pkm->nowHP = rec->nowHP;
    pkm->maxHP = rec->maxHP;
    pkm->atk = rec->atk;
    pkm->def = rec->def;
    pkm->spe = rec->spe;
    pkm->spa = rec->spa;
    pkm->spd = rec->spd;

    PML_CryptoRun(&pkm->statusCond, sizeof(PartyPkm) - sizeof(BoxPkm), pkm->base.pid);
    pkm->base.checksum = PML_CryptoGenKey(&pkm->base.contentBuffer, sizeof(PkmBuffer));
    PML_CryptoRun(&pkm->base.contentBuffer, sizeof(PkmBuffer), pkm->base.checksum);
}

void BattleRecordTool_StoreSetup(BtlSetup *setup) {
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

void BattleRecordTool_LoadSetup(BtlSetup *setup, u32 source, HeapID heapId) {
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

static void BattleRecordTool_StoreParty(PokeParty *party, BattleRecordParty *rec) {
    int i;

    MI_CpuFill8(rec, 0, sizeof(BattleRecordParty));
    if (PokemonParty_GetPkmCount(party) != 0) {
        rec->capacity = PokemonParty_GetCapacity(party);
        rec->count = PokemonParty_GetPkmCount(party);
        for (i = 0; i < rec->count; i++) {
            BattleRecordTool_StorePkm(PokemonParty_GetPkm(party, i), &rec->pkm[i]);
        }
    }
}

static void BattleRecordTool_LoadParty(BattleRecordParty *rec, PokeParty *party, HeapID heapId) {
    int i;
    PartyPkm *pkm = GFL_HeapAllocate(HEAPID_TAIL(heapId), PokemonParty_GetPkmRawSize(), TRUE, "battle_rec_tool.c", 266);

    PokemonParty_InitCore(party, rec->capacity);
    for (i = 0; i < rec->count; i++) {
        BattleRecordTool_LoadPkm(&rec->pkm[i], pkm);
        PokemonParty_SetParam(pkm, 0x9f, 0);
        PokemonParty_AddPkm(party, pkm);
    }
    GFL_HeapFree(pkm);
}

static void BattleRecordTool_StoreParties(const BtlSetup *setup, BattleRecordBody *body) {
    u32 i;

    MI_CpuFill8(body->parties, 0, sizeof(body->parties));
    for (i = 0; i < 4; i++) {
        if (setup->party[i] != NULL) {
            BattleRecordTool_StoreParty(setup->party[i], &body->parties[i]);
        }
    }
}

static void BattleRecordTool_LoadParties(BtlSetup *setup, BattleRecordBody *body, HeapID heapId) {
    u32 i;

    for (i = 0; i < 4; i++) {
        if (setup->party[i] != NULL) {
            BattleRecordTool_LoadParty(&body->parties[i], setup->party[i], heapId);
        }
    }
}

static void BattleRecordTool_StoreClients(const BtlSetup *setup, BattleRecordClient *clients, u32 count) {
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

static void BattleRecordTool_StorePokestarClients(const BtlSetup *setup, BattleRecordClient *clients, u32 count,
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

static void BattleRecordTool_LoadClients(BtlSetup *setup, BattleRecordClient *clients, u32 count) {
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

static void BattleRecordTool_LoadPokestarClients(BtlSetup *setup, const BattleRecordClient *clients, u32 count,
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

static void BattleRecordTool_StoreTrainer(const BtlSetupTrainer *trainer, BattleRecordTrainer *rec) {
    u32 i;

    rec->trainerId = trainer->trainerId;
    rec->trainerClass = trainer->trainerClass;
    rec->aiFlags = trainer->aiFlags;
    rec->windowWords = trainer->windowWords;
    rec->loseWords = trainer->loseWords;
    for (i = 0; i < 4; i++) {
        rec->items[i] = trainer->items[i];
    }
    GFL_StringBufStoreString(trainer->name, rec->name, 16);
}

static void BattleRecordTool_LoadTrainer(BtlSetupTrainer *trainer, const BattleRecordTrainer *rec) {
    u32 i;
    const u16 *str;

    trainer->trainerId = rec->trainerId;
    trainer->trainerClass = rec->trainerClass;
    trainer->aiFlags = rec->aiFlags;
    trainer->windowWords = rec->windowWords;
    trainer->loseWords = rec->loseWords;
    for (i = 0; i < 4; i++) {
        trainer->items[i] = rec->items[i];
    }
    GFL_StringBufLoadString(trainer->name, rec->name);
    str = GFL_StringBufGetStringPtr(trainer->name);
    while (*str != GFL_StringBufGetTerminator()) {
        str++;
    }
}

static BOOL BattleRecordTool_StoreRecordData(const BtlSetup *setup, BattleRecordBody *body) {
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

static BOOL BattleRecordTool_LoadRecordData(BtlSetup *setup, const BattleRecordBody *body) {
    setup->recordSize = body->dataSize;
    MI_CpuCopy8(body->data, setup->recordBuffer, setup->recordSize);
    return TRUE;
}

static BOOL BattleRecordTool_StoreSetupParams(const BtlSetup *setup, BattleRecordSetup *rec) {
    rec->env = setup->fieldSituation.env;
    rec->rand = setup->rand;
    rec->bgm = setup->fieldSituation.bgm;
    rec->windowBgm = setup->fieldSituation.windowBgm;
    rec->battleType = setup->battleType;
    rec->battleStyle = setup->battleStyle;
    rec->multiMode = setup->fieldSituation.multiMode;
    rec->unk30 = setup->resultCount;
    rec->playerClientId = setup->fieldSituation.playerClientId;
    rec->launcherEnabled = setup->shooterSettings.launcher ? TRUE : FALSE;
    initConfig(setup->config, (Config *)rec->config);
    return TRUE;
}

static BOOL BattleRecordTool_LoadSetupParams(BtlSetup *setup, const BattleRecordSetup *rec) {
    setup->fieldSituation.env = rec->env;
    setup->rand = rec->rand;
    setup->fieldSituation.bgm = rec->bgm;
    setup->fieldSituation.windowBgm = rec->windowBgm;
    setup->battleType = rec->battleType;
    setup->battleStyle = rec->battleStyle;
    setup->fieldSituation.multiMode = rec->multiMode;
    setup->resultCount = rec->unk30;
    setup->fieldSituation.playerClientId = rec->playerClientId;
    setup->shooterSettings.launcher = rec->launcherEnabled;
    return TRUE;
}

static void BattleRecordTool_StorePokestarParty(const BtlSetup *setup, PokestarBlock *block) {
    MI_CpuFill8(&block->party, 0, sizeof(BattleRecordParty));
    if (setup->party[0] != NULL) {
        BattleRecordTool_StorePokestarPartyCore(setup->party[0], &block->party);
    }
}

static void BattleRecordTool_LoadPokestarParty(BtlSetup *setup, PokestarBlock *block, HeapID heapId) {
    if (setup->party[0] != NULL) {
        BattleRecordTool_LoadPokestarPartyCore(&block->party, setup->party[0], heapId);
    }
}

static BOOL BattleRecordTool_StorePokestarRecordData(const BtlSetup *setup, PokestarBlock *block) {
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

static BOOL BattleRecordTool_LoadPokestarRecordData(BtlSetup *setup, const PokestarBlock *block) {
    setup->recordSize = block->dataSize;
    MI_CpuCopy8(block->data, setup->recordBuffer, setup->recordSize);
    return TRUE;
}

static void BattleRecordTool_StorePokestarPartyCore(PokeParty *party, BattleRecordParty *rec) {
    int i;

    MI_CpuFill8(rec, 0, sizeof(BattleRecordParty));
    if (PokemonParty_GetPkmCount(party) != 0) {
        rec->capacity = BattleRecordTool_Min(PARTY_SIZE, PokemonParty_GetCapacity(party));
        rec->count = BattleRecordTool_Min(PokemonParty_GetPkmCount(party), rec->capacity);
        for (i = 0; i < rec->count; i++) {
            BattleRecordTool_StorePkm(PokemonParty_GetPkm(party, i), &rec->pkm[i]);
        }
    }
}

static void BattleRecordTool_LoadPokestarPartyCore(BattleRecordParty *rec, PokeParty *party, HeapID heapId) {
    int i;
    PartyPkm *pkm = GFL_HeapAllocate(HEAPID_TAIL(heapId), PokemonParty_GetPkmRawSize(), TRUE, "battle_rec_tool.c", 742);

    PokemonParty_InitCore(party, PARTY_SIZE);
    for (i = 0; i < rec->count; i++) {
        BattleRecordTool_LoadPkm(&rec->pkm[i], pkm);
        PokemonParty_SetParam(pkm, 0x9f, 0);
        PokemonParty_AddPkm(party, pkm);
    }
    GFL_HeapFree(pkm);
}

static void BattleRecordTool_StorePokestarInfo(const BtlSetup *setup, PokestarBattleInfo *info) {
    info->movie = setup->studioMovie;
    info->ending = setup->studioEnding;
    MI_CpuCopy8(setup->studioChoices, info->studioChoices, sizeof(info->studioChoices));
}

static void BattleRecordTool_LoadPokestarInfo(BtlSetup *setup, const PokestarBattleInfo *info) {
    setup->studioMovie = info->movie;
    setup->studioEnding = info->ending;
    MI_CpuCopy8(info->studioChoices, setup->studioChoices, sizeof(setup->studioChoices));
}

static void BattleRecordTool_StorePokestarExtra(const BtlSetup *setup, PokestarBlock *block) {
    block->audienceCount = setup->audienceCount;
    block->studioCast = setup->studioCast;
    block->score = setup->studioScore;
}

static void BattleRecordTool_LoadPokestarExtra(BtlSetup *setup, const PokestarBlock *block) {
    setup->audienceCount = block->audienceCount;
    setup->studioCast = block->studioCast;
}
