// The ROM names this file plist_demo.c.
#include "app/party_list/party_list.h"
#include "constants/battle.h"
#include "constants/items.h"
#include "constants/moves.h"
#include "constants/pokemon.h"
#include "constants/sound.h"
#include "constants/species.h"
#include "gfl/g3d/g3d_particle.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_tcb.h"
#include "nitro/fx.h"
#include "nitro/rtc.h"
#include "pml/pml_move_tool.h"
#include "pml/pml_pokemon_party.h"
#include "system/game/game_rtc.h"
#include "system/save_data/save_data_bag.h"
#include "system/save_data/save_data_musical.h"
#include "system/save_data/save_data_pokedex.h"
#include "system/save_data/save_data_save_control.h"
#include "system/save_data/save_data_shortcut.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_wipe.h"
#include "text/system/party_list.h"

// The form changes that items make on the party list, with their particles, and the checks for them. Named after
// the ROM's string "plist_demo.c"

static void PokemonListDemo_CreateParticles(PokeListWork *wk, int slot, int type, int plate);
static void PokemonListDemo_Setup(PokeListWork *wk);
static void PokemonListDemo_FreeParticles(PokeListWork *wk);
static BOOL PokemonListDemo_UpdateForm(PokeListWork *wk);
static BOOL PokemonListDemo_UpdateFusion(PokeListWork *wk);
static void PokemonListDemo_Fuse(PokeListWork *wk, int form, int kyuremPosition, int partnerPosition);
static void PokemonListDemo_Separate(PokeListWork *wk, PartyPkm *kyurem);
static void PokemonListDemo_ChangeKyuremMoves(PartyPkm *pkm, u8 from, u8 to);

// The moves that change with Kyurem's form: Normal, White (fused with Reshiram) and Black (fused with Zekrom)
static const u16 sKyuremMoves[2][3] = {
    { MOVE_SCARY_FACE, MOVE_FUSION_FLARE, MOVE_FUSION_BOLT },
    { MOVE_GLACIATE, MOVE_ICE_BURN, MOVE_FREEZE_SHOCK },
};

// The particle file of each effect, and how many emitters it has
static const u8 sParticleResources[8][2] = {
    { 0x1b, 3 }, { 0x20, 2 }, { 0x1e, 4 }, { 0x1f, 3 }, { 0x22, 3 }, { 0x1c, 6 }, { 0x1d, 6 }, { 0x21, 3 },
};

void PokemonListDemo_Start(PokeListWork *wk) {
    wk->demoTimer = 0;
    GFL_BGSystemSetBGEnabled(0, FALSE);
    PokemonList_ReleaseBG0(wk);
    PokemonList_Init3D(wk);
    PokemonListDemo_Setup(wk);
    wk->state = PARTY_LIST_STATE_DEMO_UPDATE;
    wk->demoStep = PARTY_LIST_DEMO_STEP_START;
}

void PokemonListDemo_End(PokeListWork *wk) {
    void (*doneFunction)(PokeListWork *wk) = PokemonList_MessageDoneExit;

    PokemonListDemo_FreeParticles(wk);
    PokemonList_Exit3D(wk);
    PokemonList_CreateBG0(wk);
    PokemonListMessage_LoadFrame(wk, wk->message);
    switch (wk->demo) {
    case PARTY_LIST_DEMO_GIRATINA_ORIGIN:
    case PARTY_LIST_DEMO_GIRATINA_ALTERED:
        if (wk->param->mode == PARTY_LIST_MODE_FIELD) {
            doneFunction = PokemonList_MessageDoneSelect;
        }
    case PARTY_LIST_DEMO_SHAYMIN_SKY:
    case PARTY_LIST_DEMO_KYUREM_FUSE:
    case PARTY_LIST_DEMO_KYUREM_SEPARATE:
    case PARTY_LIST_DEMO_TOGGLE_THERIAN:
        PokemonListMessage_CreateWordSet(wk, wk->message);
        PokemonListMessage_SetPkmName(wk, wk->message, 0, wk->pkm);
        PokemonList_ShowMessage(wk, PartyList_Text_ChangedForme, TRUE, doneFunction);
        PokemonListMessage_FreeWordSet(wk, wk->message);
        break;
    default:
        wk->state = PARTY_LIST_STATE_EXIT_WAIT_BUTTON;
        break;
    }
}

void PokemonListDemo_Update(PokeListWork *wk) {
    BOOL done = FALSE;

    switch (wk->demo) {
    case PARTY_LIST_DEMO_GIRATINA_ORIGIN:
    case PARTY_LIST_DEMO_GIRATINA_ALTERED:
    case PARTY_LIST_DEMO_SHAYMIN_SKY:
    case PARTY_LIST_DEMO_TOGGLE_THERIAN:
        done = PokemonListDemo_UpdateForm(wk);
        break;
    case PARTY_LIST_DEMO_KYUREM_FUSE:
    case PARTY_LIST_DEMO_KYUREM_SEPARATE:
        done = PokemonListDemo_UpdateFusion(wk);
        break;
    }
    if (done) {
        wk->state = PARTY_LIST_STATE_DEMO_END;
    }
    Particle_UpdateAll();
    GFL_G3DSystemReset();
    GFL_G3DSystemMtxViewFlush();
    Particle_DrawAll();
    GFL_G3DSystemRequestSwapBuffers();
}

// Starts particle effect type in particle slot 0 or 1, over the plate's Pokémon
static void PokemonListDemo_CreateParticles(PokeListWork *wk, int slot, int type, int plate) {
    const u8 *res = sParticleResources[type];
    void *resource = Particle_ReadResource(0x4b, res[0], wk->heapId);
    CellActorPosition pos;
    VecFx32 vec;
    u8 i;
    u8 count;

    wk->particleHeaps[slot] = allocConfigDSSoftwareFeature(wk->heapId, 0x5000, "plist_demo.c", 196);
    wk->particles[slot] = Particle_CreateSystem(wk->particleHeaps[slot], 0x5000, FALSE, wk->heapId);
    Particle_SetResource(wk->particles[slot], resource, FALSE, GFL_VBlankGetTCBManager());
    PokemonListPlate_GetCursorPosition(wk, wk->plates[plate], &pos);
    pos.x -= 40;
    pos.y += 4;
    vec.x = FX32_CONST(pos.x) / 38;
    vec.y = FX32_CONST(pos.y) / 38;
    vec.z = 64 * FX32_ONE;
    count = res[1];
    for (i = 0; i < count; i++) {
        Particle_CreateEmitter(wk->particles[slot], i, &vec);
    }
}

static void PokemonListDemo_Setup(PokeListWork *wk) {
    int i;

    for (i = 0; i < 2; i++) {
        wk->particleHeaps[i] = NULL;
        wk->particles[i] = NULL;
    }
    switch (wk->demo) {
    case PARTY_LIST_DEMO_GIRATINA_ORIGIN:
    case PARTY_LIST_DEMO_GIRATINA_ALTERED:
        PokemonListDemo_CreateParticles(wk, 0, 0, wk->cursorPos);
        wk->demoLength = 65;
        wk->demoSe = SEQ_SE_SYS_04;
        break;
    case PARTY_LIST_DEMO_SHAYMIN_SKY:
        PokemonListDemo_CreateParticles(wk, 0, 1, wk->cursorPos);
        wk->demoLength = 38;
        wk->demoSe = SEQ_SE_SYS_05;
        break;
    case PARTY_LIST_DEMO_KYUREM_FUSE: {
        u8 form = wk->demoForm;

        PokemonListDemo_CreateParticles(wk, 0, 2, wk->selectPosition);
        PokemonListDemo_CreateParticles(wk, 1, form + 3, wk->cursorPos);
        wk->demoLength = 110;
        if (form != 0) {
            wk->demoSe = SEQ_SE_SW_KYUREM_01;
        } else {
            wk->demoSe = SEQ_SE_SW_KYUREM_02;
        }
        break;
    }
    case PARTY_LIST_DEMO_KYUREM_SEPARATE: {
        int zekrom = FALSE;

        if (PokemonParty_GetParam(ReshiramZekromSave_GetPkm(wk->param->reshiramZekrom), PKM_PARAM_SPECIES, NULL) ==
            SPECIES_ZEKROM) {
            zekrom = TRUE;
        }
        PokemonListDemo_CreateParticles(wk, 0, zekrom + 5, wk->cursorPos);
        wk->demoLength = 130;
        wk->demoSe = SEQ_SE_SW_KYUREM_03;
        break;
    }
    case PARTY_LIST_DEMO_TOGGLE_THERIAN:
        PokemonListDemo_CreateParticles(wk, 0, 7, wk->cursorPos);
        wk->demoLength = 25;
        wk->demoSe = SEQ_SE_SW_TOROS_FORM;
        break;
    }
}

static void PokemonListDemo_FreeParticles(PokeListWork *wk) {
    int i;

    for (i = 0; i < 2; i++) {
        if (wk->particles[i] != NULL) {
            Particle_DeleteSystem(wk->particles[i]);
            GFL_NetFreeAligned32(wk->particleHeaps[i]);
            wk->particleHeaps[i] = NULL;
            wk->particles[i] = NULL;
        }
    }
}

// A form change on one plate: the effect, the new form, then the cry
static BOOL PokemonListDemo_UpdateForm(PokeListWork *wk) {
    switch (wk->demoStep) {
    case PARTY_LIST_FORM_STEP_START:
        GFL_BGSystemSetBGEnabled(0, TRUE);
        GFL_SoundSEPlay(wk->demoSe);
        wk->demoStep++;
    case PARTY_LIST_FORM_STEP_WAIT_DELAY:
        wk->demoTimer++;
        if (wk->demoTimer > wk->demoLength) {
            PokemonListPlate_SetPkm(wk, wk->plates[wk->cursorPos], wk->pkm, 0);
            wk->demoStep++;
        }
        break;
    case PARTY_LIST_FORM_STEP_WAIT_EFFECT:
        if (Particle_GetEmitterCount(wk->particles[0]) <= 0 && GFL_SoundPlayerIsActiveAny() == FALSE) {
            wk->voice = PokemonVoice_Play(PokemonParty_GetParam(wk->pkm, PKM_PARAM_SPECIES, NULL),
                                          PokemonParty_GetParam(wk->pkm, PKM_PARAM_FORM, NULL), 64, 0, 0, 0, 0, NULL);
            wk->demoStep++;
        }
        break;
    case PARTY_LIST_FORM_STEP_WAIT_CRY:
        if (PokemonVoice_IsPlaying(wk->voice) == FALSE) {
            return TRUE;
        }
        break;
    default:
        return TRUE;
    }
    return FALSE;
}

// Kyurem fusing or separating: the effect, a white wipe while the party changes, then the cry
static BOOL PokemonListDemo_UpdateFusion(PokeListWork *wk) {
    int i;

    switch (wk->demoStep) {
    case PARTY_LIST_FUSION_STEP_START:
        GFL_BGSystemSetBGEnabled(0, TRUE);
        GFL_SEPlayKeepVol(wk->demoSe, 1);
        wk->demoStep++;
    case PARTY_LIST_FUSION_STEP_WAIT_DELAY:
        wk->demoTimer++;
        if (wk->demoTimer > wk->demoLength) {
            if (wk->demoForm != PARTY_LIST_FUSION_PARTNER_SEPARATE) {
                GFL_SoundSEPlay(SEQ_SE_SW_KYUREM_04);
            }
            GFL_WipeSet(WIPE_MODE_MAIN, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0x7fff, 12, 1, wk->heapId);
            wk->demoStep++;
        }
        break;
    case PARTY_LIST_FUSION_STEP_APPLY: {
        int count;

        if (GFL_WipeIsFinished() == FALSE || GFL_SoundPlayerIsActiveAny() == TRUE) {
            break;
        }
        for (i = 0; i < 2; i++) {
            if (wk->particles[i] != NULL && Particle_GetEmitterCount(wk->particles[i]) > 0) {
                // BUG: Meant to wait for the particles, but this leaves only the loop
#ifdef BUGFIX
                return FALSE;
#else
                break;
#endif
            }
        }
        if (wk->demoForm == PARTY_LIST_FUSION_PARTNER_SEPARATE) {
            PokemonListDemo_Separate(wk, wk->pkm);
        } else {
            PokemonListDemo_Fuse(wk, wk->demoForm, wk->selectPosition, wk->cursorPos);
        }
        if (wk->cursorPos < wk->selectPosition) {
            wk->selectPosition--;
            wk->cursorPos = wk->selectPosition;
            wk->pkm = PokemonParty_GetPkm(wk->param->party, wk->selectPosition);
        }
        count = PokemonParty_GetPkmCount(wk->param->party);
        wk->enteredCount = 0;
        for (i = 0; i < PARTY_LIST_PLATE_COUNT; i++) {
            PokemonListPlate_ClearSlid(wk, wk->plates[i], 0);
            PokemonListPlate_Free(wk, wk->plates[i]);
            if (i < count) {
                wk->plates[i] = PokemonListPlate_Create(wk, i, PokemonParty_GetPkm(wk->param->party, i));
            } else {
                wk->plates[i] = PokemonListPlate_CreateEmpty(wk, i);
            }
            if (PokemonListPlate_GetEntry(wk->plates[i]) <= 5) {
                wk->enteredCount++;
            }
        }
        CellActor_SetVisible(wk->cursor, FALSE);
        CellActor_SetVisible(wk->subCursor, FALSE);
        wk->demoStep++;
        break;
    }
    case PARTY_LIST_FUSION_STEP_WAIT_TEXT: {
        int printing;
        PartyPkm *pkm;

        // BUG: Only the last plate is checked
#ifdef BUGFIX
        printing = FALSE;
        for (i = 0; i < PARTY_LIST_PLATE_COUNT; i++) {
            printing |= PokemonListPlate_IsPrinting(wk->plates[i]);
        }
#else
        for (i = 0; i < PARTY_LIST_PLATE_COUNT; i++) {
            printing = PokemonListPlate_IsPrinting(wk->plates[i]);
        }
#endif
        if (printing > 0) {
            break;
        }
        pkm = PokemonParty_GetPkm(wk->param->party, wk->selectPosition);
        wk->voice = PokemonVoice_Play(PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL),
                                      PokemonParty_GetParam(pkm, PKM_PARAM_FORM, NULL), 64, 0, 0, 0, 0, NULL);
        wk->demoStep++;
        break;
    }
    case PARTY_LIST_FUSION_STEP_WAIT_CRY:
        if (PokemonVoice_IsPlaying(wk->voice) == FALSE) {
            GFL_WipeSet(WIPE_MODE_MAIN, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0x7fff, 12, 1, wk->heapId);
            wk->demoStep++;
        }
        break;
    case PARTY_LIST_FUSION_STEP_WAIT_FADE:
    default:
        if (GFL_WipeIsFinished() == TRUE) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The Griseous Orb given to a Giratina in its Altered Forme. Like the other checks but the Reveal Glass's, this one
// checks wk->pkm, not pkm
BOOL PokemonListDemo_CanBecomeOrigin(PokeListWork *wk, PartyPkm *pkm) {
    BOOL result = FALSE;

    if (PokemonParty_GetParam(wk->pkm, PKM_PARAM_SPECIES, NULL) != SPECIES_GIRATINA) {
        return result;
    }
    if (PokemonParty_GetParam(wk->pkm, PKM_PARAM_ITEM, NULL) != ITEM_GRISEOUS_ORB) {
        return result;
    }
    if (PokemonParty_GetParam(wk->pkm, PKM_PARAM_FORM, NULL) == 0) {
        result = TRUE;
    }
    return result;
}

void PokemonListDemo_SetOrigin(PokeListWork *wk, PartyPkm *pkm) {
    PokemonParty_ChangeForme(pkm, 1);
    addPkmToDex(wk->param->pokedex, pkm);
}

// The Griseous Orb taken from a Giratina in its Origin Forme
BOOL PokemonListDemo_CanBecomeAltered(PokeListWork *wk, PartyPkm *pkm) {
    BOOL result = FALSE;

    if (PokemonParty_GetParam(wk->pkm, PKM_PARAM_ITEM, NULL) == ITEM_GRISEOUS_ORB) {
        return result;
    }
    if (PokemonParty_GetParam(wk->pkm, PKM_PARAM_SPECIES, NULL) != SPECIES_GIRATINA) {
        return result;
    }
    if (PokemonParty_GetParam(wk->pkm, PKM_PARAM_FORM, NULL) == 1) {
        result = TRUE;
    }
    return result;
}

void PokemonListDemo_SetAltered(PokeListWork *wk, PartyPkm *pkm) {
    PokemonParty_ChangeForme(pkm, 0);
    addPkmToDex(wk->param->pokedex, pkm);
}

// The Gracidea, used on a Shaymin in its Land Forme that has met the player in a fateful encounter, in the day
BOOL PokemonListDemo_CanBecomeSky(PokeListWork *wk, PartyPkm *pkm) {
    BOOL result = FALSE;
    u8 start;
    u8 end;
    RTCTime time;

    if (PokemonParty_GetParam(wk->pkm, PKM_PARAM_SPECIES, NULL) != SPECIES_SHAYMIN) {
        return result;
    }
    if (PokemonParty_GetParam(wk->pkm, PKM_PARAM_FORM, NULL) != 0) {
        return result;
    }
    if (PokemonParty_GetParam(wk->pkm, PKM_PARAM_FATEFUL_ENCOUNTER, NULL) != TRUE) {
        return result;
    }
    // BUG: The status condition is a number, not the bits of Diamond and Pearl, where 0x20 was freeze, so a frozen
    // Shaymin changes too
#ifdef BUGFIX
    if (GetStatusCond(wk->pkm) == CONDITION_FREEZE)
#else
    if (GetStatusCond(wk->pkm) & 0x20)
#endif
    {
        return result;
    }
    start = GetLightChangeHoursForSeasons(wk->param->season, 0);
    end = GetLightChangeHoursForSeasons(wk->param->season, 3);
    RTC_GetCachedTime(&time);
    if (time.hour < start || time.hour >= end) {
        return FALSE;
    }
    return TRUE;
}

void PokemonListDemo_SetSky(PokeListWork *wk, PartyPkm *pkm) {
    PokemonParty_ChangeForme(pkm, 1);
    addPkmToDex(wk->param->pokedex, pkm);
}

u32 PokemonListDemo_CheckFuse(PokeListWork *wk, PartyPkm *pkm) {
    u32 result = PARTY_LIST_FUSION_CHECK_CAN_FUSE;

    if (PokemonParty_GetParam(wk->pkm, PKM_PARAM_SPECIES, NULL) != SPECIES_KYUREM) {
        return PARTY_LIST_FUSION_CHECK_NOT_KYUREM;
    }
    if (PokemonParty_GetParam(wk->pkm, PKM_PARAM_FORM, NULL) != 0) {
        return PARTY_LIST_FUSION_CHECK_WRONG_FORM;
    }
    if (PokemonParty_GetParam(wk->pkm, PKM_PARAM_HP, NULL) == 0) {
        result = PARTY_LIST_FUSION_CHECK_FAINTED;
    }
    return result;
}

u32 PokemonListDemo_CheckSeparate(PokeListWork *wk, PartyPkm *pkm) {
    u32 result = PARTY_LIST_FUSION_CHECK_PARTY_FULL;

    if (PokemonParty_GetParam(wk->pkm, PKM_PARAM_SPECIES, NULL) != SPECIES_KYUREM) {
        return PARTY_LIST_FUSION_CHECK_NOT_KYUREM;
    }
    if (PokemonParty_GetParam(wk->pkm, PKM_PARAM_FORM, NULL) == 0) {
        return PARTY_LIST_FUSION_CHECK_WRONG_FORM;
    }
    if (PokemonParty_GetPkmCount(wk->param->party) != 6) {
        result = PARTY_LIST_FUSION_CHECK_CAN_SEPARATE;
    }
    return result;
}

// Kyurem takes form 1 (White) or 2 (Black) from the partner, which leaves the party for the save
static void PokemonListDemo_Fuse(PokeListWork *wk, int form, int kyuremPosition, int partnerPosition) {
    PartyPkm *kyurem = PokemonParty_GetPkm(wk->param->party, kyuremPosition);

    ReshiramZekromSave_SetPkm(wk->param->reshiramZekrom, PokemonParty_GetPkm(wk->param->party, partnerPosition));
    PokemonListDemo_ChangeKyuremMoves(kyurem, 0, form + 1);
    // PokemonParty_ChangeForme takes a u16
    PokemonParty_ChangeForme(kyurem, form + 1);
    addPkmToDex(wk->param->pokedex, kyurem);
    PokemonParty_RemovePkm(wk->param->party, partnerPosition);
    BagSave_SwitchOwnedDNASplicers(wk->param->bag, 0);
    ShortcutSave_SwitchDNASplicers(wk->param->shortcut, 7);
}

static void PokemonListDemo_Separate(PokeListWork *wk, PartyPkm *kyurem) {
    PokemonListDemo_ChangeKyuremMoves(kyurem, PokemonParty_GetParam(kyurem, PKM_PARAM_FORM, NULL), 0);
    PokemonParty_ChangeForme(kyurem, 0);
    PokemonParty_AddPkm(wk->param->party, ReshiramZekromSave_GetPkm(wk->param->reshiramZekrom));
    BagSave_SwitchOwnedDNASplicers(wk->param->bag, 1);
    ShortcutSave_SwitchDNASplicers(wk->param->shortcut, 8);
}

// Replaces the moves of Kyurem's old form with those of its new one, keeping the PP within the new maximum
static void PokemonListDemo_ChangeKyuremMoves(PartyPkm *pkm, u8 from, u8 to) {
    int i;
    int j;

    for (i = 0; i < 4; i++) {
        u16 move = PokemonParty_GetParam(pkm, PKM_PARAM_MOVE1 + i, NULL);
        u16 pp = PokemonParty_GetParam(pkm, PKM_PARAM_MOVE1_PP + i, NULL);

        if (move == MOVE_NONE) {
            continue;
        }
        for (j = 0; j < 2; j++) {
            if (move == sKyuremMoves[j][from]) {
                u32 maxPP;

                move = sKyuremMoves[j][to];
                maxPP = PML_MoveGetMaxPP(move, PokemonParty_GetParam(pkm, PKM_PARAM_MOVE1_PP_UP + i, NULL));
                PokemonParty_SetParam(pkm, PKM_PARAM_MOVE1 + i, move);
                if (maxPP < pp) {
                    PokemonParty_SetParam(pkm, PKM_PARAM_MOVE1_PP + i, maxPP);
                }
                break;
            }
        }
    }
}

// The Reveal Glass, used on Tornadus, Thundurus or Landorus
BOOL PokemonListDemo_CanBecomeTherian(PokeListWork *wk, PartyPkm *pkm) {
    BOOL result = FALSE;
    u16 species = PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL);

    if (species != SPECIES_TORNADUS && species != SPECIES_THUNDURUS && species != SPECIES_LANDORUS) {
        return result;
    }
    return TRUE;
}

void PokemonListDemo_ToggleTherian(PokeListWork *wk, PartyPkm *pkm) {
    u16 form = PokemonParty_GetParam(pkm, PKM_PARAM_FORM, NULL);

    PokemonParty_ChangeForme(pkm, form ^ 1);
    addPkmToDex(wk->param->pokedex, pkm);
}
