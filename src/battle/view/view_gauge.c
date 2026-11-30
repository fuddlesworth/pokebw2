// The ROM names this file btlv_gauge.c.
// The battle view's gauges. The name is the ROM's string, from GFL_HeapAllocate's asserts. The names are ours; swan has
// none for this file

#include "battle/view/view_gauge.h"
#include "types.h"
#include "battle/battle_main.h"
#include "battle/battle_pokemon_param.h"
#include "constants/arc.h"
#include "constants/battle.h"
#include "constants/pokemon.h"
#include "constants/sound.h"
#include "constants/species.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_string_buffer.h"
#include "move_effect/move_effect_battle_view_effect.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nitro/math.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_pokemon_personal.h"
#include "system/save_data/save_data_pokedex.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_hp_gauge.h"
#include "system/ui/ui_palette_anim.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_string_tool.h"

// A gauge's animated value before its first step
#define GAUGE_ANIM_START ((s32)0x80000000)

// Tiles of the gauges' characters, as byte offsets
#define GAUGE_TILE_DIGITS 0x520
#define GAUGE_TILE_BLANK 0x660

// Archive 11's palettes of the gauges and of the rotation's back mons, one apart in each version
#ifdef BLACK2
#define GAUGE_PALETTE_FILE 0x1af
#define GAUGE_PALETTE_FILE_BACK 0x1b1
#else
#define GAUGE_PALETTE_FILE 0x1ae
#define GAUGE_PALETTE_FILE_BACK 0x1b0
#endif

// What a gauge shows of its mon, cleared when a mon is set, 0x44 bytes
typedef struct {
    u32 type;       // 0x00  the battle's style, BTL_STYLE_*
    u32 side;       // 0x04  1 for the opponent's
    s32 hp;         // 0x08
    s32 maxHp;      // 0x0c
    s32 hpAnim;     // 0x10  the HP shown, in 1/256 when maxHp is below the bar's 48 pixels
    s32 exp;        // 0x14  since the level started
    s32 expMax;     // 0x18  the level's EXP
    s32 nextExpMax; // 0x1c  the next level's, after a level up
    s32 expDelta;   // 0x20  the EXP to take away, so negated
    s32 expAnim;    // 0x24
    s32 hpDelta;    // 0x28  the HP to take away
    u8 level;       // 0x2c
    u8 sex;         // 0x2d  2 for no sex mark
    u8 unused2e;    // 0x2e  cleared when a mon is set, never read (aletheia's unused6e)
    u8 caught;      // 0x2f
    // 0x30
    u32 hpMoving : 1;        // bit 0
    u32 expMoving : 1;       // bit 1
    u32 levelUp : 1;         // bit 2
    u32 shown : 1;           // bit 3
    u32 levelUpSequence : 4; // bits 4-7
    u32 expSeFrames : 8;     // bits 8-15: frames since the EXP sound started
    u32 slideFrames : 4;     // bits 16-19
    u32 shaking : 1;         // bit 20
    u32 blinkCount : 5;      // bits 21-25: the lost HP's blinks left
    u32 blinking : 1;        // bit 26
    u32 changed : 1;         // bit 27
    u32 expSe : 1;           // bit 28: the EXP sound plays
    u32 visible : 1;         // bit 29
    u32 statusHidden : 1;    // bit 30
    u32 padding3031 : 1;     // bit 31  never used
    u32 hpSpeed;             // 0x34  0 to change at once
    s32 hpDots;              // 0x38  the HP bar's pixels
    u32 status;              // 0x3c  the status icon's sequence, BTLV_GAUGE_STATUS_*, in a movie's playback
    TCB *slideTask;          // 0x40
} BattleViewGaugeMon;

// A battler's gauge, 0x84 bytes
typedef struct {
    CellActor *nameActor;     // 0x00  the box with the name, sex, level and caught mark
    CellActor *hpNumberActor; // 0x04
    CellActor *hpBarActor;    // 0x08
    CellActor *damageActor;   // 0x0c  the HP the bar lost, which blinks
    CellActor *expActor;      // 0x10  the player's side in single and double battles only
    CellActor *statusActor;   // 0x14
    u32 nameChars;            // 0x18
    u32 nameCellAnims;        // 0x1c
    u32 hpNumberChars;        // 0x20
    u32 hpNumberCellAnims;    // 0x24
    u32 hpBarChars;           // 0x28
    u32 hpBarCellAnims;       // 0x2c
    u32 damageChars;          // 0x30
    u32 damageCellAnims;      // 0x34
    u32 expChars;             // 0x38
    u32 expCellAnims;         // 0x3c
    BattleViewGaugeMon mon;   // 0x40
} BattleViewGaugeEntry;

// The gauges' work, 0x46c bytes
struct BattleViewGauge {
    CellActorUnit *unit;             // 0x000
    ArcTool *arc;                    // 0x004  archive 11
    Font *font;                      // 0x008
    TCB *flashTask;                  // 0x00c
    void *charFile;                  // 0x010
    u8 *chars;                       // 0x014  the tiles the gauges are drawn from
    u32 palettes[6];                 // 0x018  by view position, the positions from 2 on taking 0 and 1's
    u32 statusChars;                 // 0x030
    u32 statusCellAnims;             // 0x034
    u32 statusPalette;               // 0x038
    u32 statusPaletteDark;           // 0x03c  for the rotation's back mons
    BattleViewGaugeEntry entries[8]; // 0x040  by view position
    // 0x460
    u32 padding4600 : 1;   // bit 0  never used
    u32 bgmFading : 1;     // bit 1
    u32 pinch : 1;         // bit 2: the pinch music plays
    u32 bgmReplayed : 1;   // bit 3
    u32 showNumbers : 1;   // bit 4: the player's HP numbers instead of the bar, in triple and rotation battles
    u32 shakeAngle : 16;   // bits 5-20
    u32 noPinchBgm : 1;    // bit 21
    u32 toggleRequest : 1; // bit 22
    u32 loaded : 1;        // bit 23
    u32 studioMode : 2;    // bits 24-25: BTL_STUDIO_MODE_*
    u32 padding46026 : 6;  // bits 26-31  never used
    u32 bgm;               // 0x464  the battle's music
    HeapID heapId;         // 0x468
}; // 0x46c

// The red flash of the gauges losing HP
typedef struct {
    BattleViewGauge *gauge;
    u32 seq;
    u32 paletteMask;
    u32 count;
} BattleViewGaugeFlashTask;

// Which tile bar DrawBar updates.
enum {
    GAUGE_BAR_HP = 0,
    GAUGE_BAR_EXP = 1,
};

// The level-up gauge sound, one-frame wait and redraw phases.
enum {
    LEVEL_UP_SEQUENCE_SOUND = 0,
    LEVEL_UP_SEQUENCE_WAIT = 1,
    LEVEL_UP_SEQUENCE_REDRAW = 2,
};

// The repeated HP-damage palette flash phases.
enum {
    FLASH_SEQUENCE_WAIT_DAMAGE = 0,
    FLASH_SEQUENCE_FADE_IN = 1,
    FLASH_SEQUENCE_FADE_OUT = 2,
    FLASH_SEQUENCE_WAIT_HP = 3,
};

static void BattleViewGauge_LoadResources(BattleViewGauge *gauge);
static void BattleViewGauge_FreeResources(BattleViewGauge *gauge);
static u32 BattleViewGauge_BackPaletteFile(void);
static void BattleViewGauge_CreateActors(BattleViewGauge *gauge, u32 type, int index);
static void BattleViewGauge_DeleteActors(BattleViewGauge *gauge, int index);
static void BattleViewGauge_Show(BattleViewGauge *gauge, u32 type, int index, PartyPkm *pkm);
static void BattleViewGauge_CalculationHpDots(BattleViewGaugeEntry *entry);
static void BattleViewGauge_SetHpTarget(BattleViewGauge *gauge, BattleViewGaugeEntry *entry, s32 hp);
static void BattleViewGauge_UpdateHp(BattleViewGauge *gauge, int index);
static void BattleViewGauge_SetExpTarget(BattleViewGaugeEntry *entry, s32 exp);
static void BattleViewGauge_UpdateExp(BattleViewGauge *gauge, int index);
static s32 BattleViewGauge_StepGauge(s32 max, s32 cur, s32 delta, s32 *anim, u8 size, u16 speed);
static u8 BattleViewGauge_CalculationBarTiles(s32 max, s32 cur, s32 delta, s32 *anim, u8 *tiles, u8 size);
static s32 BattleViewGauge_DotDistance(s32 value, s32 delta, s32 max, u8 size);
static void BattleViewGauge_DrawName(BattleViewGauge *gauge, BattleViewGaugeEntry *entry, PartyPkm *pkm);
static void BattleViewGauge_DrawSex(BattleViewGauge *gauge, BattleViewGaugeEntry *entry);
static void BattleViewGauge_DrawBar(BattleViewGauge *gauge, int index, int bar);
static void BattleViewGauge_DrawHpNumbers(BattleViewGauge *gauge, BattleViewGaugeEntry *entry, s32 hp);
static void BattleViewGauge_DrawLevel(BattleViewGauge *gauge, BattleViewGaugeEntry *entry);
static void BattleViewGauge_DrawCaughtMark(BattleViewGauge *gauge, BattleViewGaugeEntry *entry);
static void BattleViewGauge_DrawDamage(BattleViewGauge *gauge, BattleViewGaugeEntry *entry, s32 dots);
static void BattleViewGauge_UpdateLevelUp(BattleViewGauge *gauge, int index);
static void BattleViewGauge_UpdateShake(BattleViewGauge *gauge, int index);
static void BattleViewGauge_ReadStatus(BattleViewGauge *gauge, int index, u32 *color, u32 *status, BOOL fromActor);
static void BattleViewGauge_InitStatusOnly(BattleViewGauge *gauge);
static void BattleViewGauge_UpdatePinchBgm(BattleViewGauge *gauge);
static void BattleViewGauge_SlideInTask(TCB *tcb, void *data);
static void BattleViewGauge_FlashTask(TCB *tcb, void *data);
static void BattleViewGauge_PauseBgm(BOOL paused);
static u32 BattleViewGauge_CalculationFill(u32 value, u32 max, u32 width);
static void BattleViewGauge_ShowHpParts(BattleViewGauge *gauge, int index, BOOL visible);

BattleViewGauge *BattleViewGauge_Create(Font *font, u32 studioMode, HeapID heapId) {
    BattleViewGauge *gauge = GFL_HeapAllocate(heapId, sizeof(BattleViewGauge), TRUE, "btlv_gauge.c", 340);
    BattleViewGaugeFlashTask *flash;

    gauge->heapId = heapId;
    gauge->arc = GFL_ArcSystemCreateFileHandle(ARCID_BTLV, gauge->heapId);
    gauge->unit = CellActorUnit_Create(40, 0, gauge->heapId);
    gauge->font = font;
    gauge->bgm = GFL_SoundBGMGetID();
    flash = GFL_HeapAllocate(heapId, sizeof(BattleViewGaugeFlashTask), TRUE, "btlv_gauge.c", 355);
    flash->gauge = gauge;
    gauge->flashTask = GFL_TCBManagerAddTask(BattleViewEffect_GetTCBManager(), BattleViewGauge_FlashTask, flash, 0);
    gauge->studioMode = studioMode;
    if (studioMode != BTL_STUDIO_MODE_PLAYBACK) {
        BattleViewGauge_LoadResources(gauge);
    } else {
        BattleViewGauge_InitStatusOnly(gauge);
    }
    return gauge;
}

void BattleViewGauge_Delete(BattleViewGauge *gauge) {
    BattleViewGauge_FreeResources(gauge);
    if (gauge->pinch) {
        GFL_SoundBGMPop();
        BattleViewGauge_PauseBgm(FALSE);
    }
    CellActorUnit_Delete(gauge->unit);
    GFL_ArcToolFree(gauge->arc);
    GFL_HeapFree(GFL_TCBGetData(gauge->flashTask));
    GFL_TCBRemove(gauge->flashTask);
    GFL_HeapFree(gauge);
}

void BattleViewGauge_Update(BattleViewGauge *gauge) {
    int i;

    GCTX_HIDGetPressedKeys();
    if (gauge->toggleRequest) {
        u32 rule = BattleViewEffect_GetBattleStyle();

        gauge->toggleRequest = FALSE;
        if (rule != BTL_STYLE_SINGLE && rule != BTL_STYLE_DOUBLE) {
            BOOL moving = FALSE;

            for (i = 0; i < 8; i++) {
                if (gauge->entries[i].mon.hpMoving) {
                    moving = TRUE;
                    break;
                }
            }
            if (!moving) {
                gauge->showNumbers ^= 1;
                for (i = 0; i < 8; i++) {
                    if (!(i & 1) && gauge->entries[i].mon.visible == TRUE && gauge->entries[i].mon.shown) {
                        BattleViewGauge_ShowHpParts(gauge, i, TRUE);
                        BattleViewGauge_StepGauge(gauge->entries[i].mon.maxHp, gauge->entries[i].mon.hp, 0,
                                                  &gauge->entries[i].mon.hpAnim, 6, 1);
                        BattleViewGauge_DrawBar(gauge, i, GAUGE_BAR_HP);
                    }
                }
            }
        }
    }
    for (i = 0; i < 8; i++) {
        if (gauge->entries[i].mon.hpMoving) {
            BattleViewGauge_UpdateHp(gauge, i);
        }
        if (gauge->entries[i].mon.expMoving) {
            if (gauge->entries[i].mon.expSeFrames == 0) {
                GFL_SoundSEPlay(SEQ_SE_EXP);
            }
            BattleViewGauge_UpdateExp(gauge, i);
        }
        if (gauge->entries[i].mon.expSe) {
            if (gauge->entries[i].mon.expSeFrames < 16) {
                gauge->entries[i].mon.expSeFrames++;
            }
            if (!gauge->entries[i].mon.expMoving && gauge->entries[i].mon.expSeFrames == 16) {
                GFL_SoundStop();
                gauge->entries[i].mon.expSeFrames++;
                gauge->entries[i].mon.expSe = FALSE;
            }
        }
        if (gauge->entries[i].mon.levelUp) {
            BattleViewGauge_UpdateLevelUp(gauge, i);
        }
        if (gauge->entries[i].mon.shaking) {
            BattleViewGauge_UpdateShake(gauge, i);
        }
        if (gauge->entries[i].damageActor != NULL && gauge->entries[i].mon.blinking) {
            if (gauge->entries[i].mon.blinkCount == 0 || !gauge->entries[i].mon.shown ||
                !gauge->entries[i].mon.visible) {
                CellActor_SetVisible(gauge->entries[i].damageActor, FALSE);
                gauge->entries[i].mon.blinking = FALSE;
            } else {
                CellActor_SetVisible(gauge->entries[i].damageActor, gauge->entries[i].mon.blinkCount & 1);
                gauge->entries[i].mon.blinkCount--;
            }
            if (gauge->showNumbers && !(i & 1)) {
                CellActor_SetVisible(gauge->entries[i].damageActor, FALSE);
            }
        }
    }
    if (!gauge->noPinchBgm && gauge->studioMode == BTL_STUDIO_MODE_NONE) {
        BattleViewGauge_UpdatePinchBgm(gauge);
    }
}

void BattleViewGauge_SetBattleMon(BattleViewGauge *gauge, BattleMainModule *mainModule, BattleMon *mon, u32 type,
                                  int index) {
    u32 status;

    MIi_CpuClear16(0, &gauge->entries[index].mon, sizeof(BattleViewGaugeMon));
    gauge->entries[index].mon.hp = GetBattleMonStat(mon, BATTLEMON_HP);
    gauge->entries[index].mon.maxHp = GetBattleMonStat(mon, BATTLEMON_MAX_HP);
    gauge->entries[index].mon.hpAnim = GAUGE_ANIM_START;
    gauge->entries[index].mon.hpDelta = 0;
    gauge->entries[index].mon.level = GetBattleMonStat(mon, BATTLEMON_LEVEL);
    gauge->entries[index].mon.type = type;
    gauge->entries[index].mon.side = index & 1;
    gauge->entries[index].mon.changed = TRUE;
    if (gauge->entries[index].mon.level < 100) {
        u32 base = PML_UtilGetPkmLvExp(GetBattleMonSpecies(mon), GetBattleMonStat(mon, BATTLEMON_FORM),
                                       GetBattleMonStat(mon, BATTLEMON_LEVEL));

        gauge->entries[index].mon.exp = GetBattleMonStat(mon, BATTLEMON_EXP) - base;
        gauge->entries[index].mon.expMax =
            PML_UtilGetPkmLvExp(GetBattleMonSpecies(mon), GetBattleMonStat(mon, BATTLEMON_FORM),
                                GetBattleMonStat(mon, BATTLEMON_LEVEL) + 1) -
            base;
    } else {
        gauge->entries[index].mon.exp = 0;
        gauge->entries[index].mon.expMax = 0;
    }
    gauge->entries[index].mon.expAnim = GAUGE_ANIM_START;
    gauge->entries[index].mon.expDelta = 0;
    gauge->entries[index].mon.unused2e = 0;
    gauge->entries[index].mon.caught = IsMonCaught(mainModule, mon);
    if (PokemonParty_GetParam(BattleMon_GetViewSrcData(mon), PKM_PARAM_SHOW_SEX, NULL) == 0) {
        gauge->entries[index].mon.sex = GENDER_UNKNOWN;
    } else {
        gauge->entries[index].mon.sex = PokemonParty_GetSex(BattleMon_GetViewSrcData(mon));
    }
    if (Condition_IsBadlyPoisoned(GetConditionContinuationParam(mon, CONDITION_POISON)) == TRUE &&
        GetBattleMonStatus(mon) == CONDITION_POISON) {
        status = 6;
    } else {
        status = GetBattleMonStatus(mon);
    }
    BattleViewGauge_SetStatus(gauge, status, index);
    BattleViewGauge_SetPosition(gauge, index, NULL);
    BattleViewGauge_ShowHpParts(gauge, index, TRUE);
    BattleViewGauge_CalculationHpDots(&gauge->entries[index]);
    BattleViewGauge_Show(gauge, type, index, BattleMon_GetViewSrcData(mon));
}

void BattleViewGauge_SetPartyPkm(BattleViewGauge *gauge, PokemonDexSave *pokedex, PartyPkm *pkm, u32 type, int index) {
    u16 species;

    MIi_CpuClear16(0, &gauge->entries[index].mon, sizeof(BattleViewGaugeMon));
    gauge->entries[index].mon.hp = PokemonParty_GetParam(pkm, PKM_PARAM_HP, NULL);
    gauge->entries[index].mon.maxHp = PokemonParty_GetParam(pkm, PKM_PARAM_MAX_HP, NULL);
    gauge->entries[index].mon.hpAnim = GAUGE_ANIM_START;
    gauge->entries[index].mon.hpDelta = 0;
    gauge->entries[index].mon.level = PokemonParty_GetParam(pkm, PKM_PARAM_LEVEL, NULL);
    gauge->entries[index].mon.type = type;
    gauge->entries[index].mon.side = index & 1;
    gauge->entries[index].mon.changed = TRUE;
    if (gauge->entries[index].mon.level < 100) {
        u32 monsno = PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL);
        u32 form = PokemonParty_GetParam(pkm, PKM_PARAM_FORM, NULL);
        u32 base = PML_UtilGetPkmLvExp(monsno, form, gauge->entries[index].mon.level);

        gauge->entries[index].mon.exp = PokemonParty_GetParam(pkm, PKM_PARAM_EXP, NULL) - base;
        gauge->entries[index].mon.expMax =
            PML_UtilGetPkmLvExp(monsno, form, gauge->entries[index].mon.level + 1) - base;
    } else {
        gauge->entries[index].mon.exp = 0;
        gauge->entries[index].mon.expMax = 0;
    }
    gauge->entries[index].mon.expAnim = GAUGE_ANIM_START;
    gauge->entries[index].mon.expDelta = 0;
    gauge->entries[index].mon.unused2e = 0;
    species = PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL);
    gauge->entries[index].mon.caught = PokemonDex_IsCaught(pokedex, species);
    if (species != SPECIES_NIDORAN_M && species != SPECIES_NIDORAN_F) {
        gauge->entries[index].mon.sex = PokemonParty_GetSex(pkm);
    } else {
        gauge->entries[index].mon.sex = GENDER_UNKNOWN;
    }
    BattleViewGauge_SetStatus(gauge, GetStatusCond(pkm), index);
    BattleViewGauge_SetPosition(gauge, index, NULL);
    BattleViewGauge_ShowHpParts(gauge, index, TRUE);
    BattleViewGauge_CalculationHpDots(&gauge->entries[index]);
    BattleViewGauge_Show(gauge, type, index, pkm);
}

u32 BattleViewGauge_PaletteFile(void) {
    return GAUGE_PALETTE_FILE;
}

static void BattleViewGauge_LoadResources(BattleViewGauge *gauge) {
    int i;
    ArcTool *arc;
    NNSG2dCharacterData *character;
    int start;
    int end;
    u32 type;

    gauge->loaded = TRUE;
    for (i = 0; i < 6; i++) {
        gauge->palettes[i] = CellActorSystem_LoadPltt(gauge->arc, BattleViewGauge_PaletteFile(), CELL_ACTOR_VRAM_MAIN,
                                                      i * 0x20, gauge->heapId);
        PaletteFade_LoadFromVRAM(BattleViewEffect_GetPaletteFade(), PALFADE_VRAM_MAIN_OBJ,
                                 CellActorSystem_GetPlttVramAddr(gauge->palettes[i], FALSE) / 2, 0x20);
    }
    arc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), HEAPID_TAIL(gauge->heapId));
    gauge->statusChars = CellActorSystem_LoadChars(arc, AppMenuCommon_GetStatusIconCharFile(), FALSE,
                                                   CELL_ACTOR_VRAM_MAIN, gauge->heapId);
    gauge->statusCellAnims = CellActorSystem_LoadCellAnims(arc, AppMenuCommon_GetStatusIconCellFile(1),
                                                           AppMenuCommon_GetStatusIconAnimFile(1), gauge->heapId);
    gauge->statusPalette = CellActorSystem_LoadPltt(arc, AppMenuCommon_GetStatusIconPaletteFile(), CELL_ACTOR_VRAM_MAIN,
                                                    0x100, gauge->heapId);
    gauge->statusPaletteDark = CellActorSystem_LoadPltt(arc, AppMenuCommon_GetStatusIconPaletteFile(),
                                                        CELL_ACTOR_VRAM_MAIN, 0x120, gauge->heapId);
    PaletteFade_LoadFromVRAM(BattleViewEffect_GetPaletteFade(), PALFADE_VRAM_MAIN_OBJ,
                             CellActorSystem_GetPlttVramAddr(gauge->statusPalette, FALSE) / 2, 0x20);
    PaletteFade_LoadFromVRAM(BattleViewEffect_GetPaletteFade(), PALFADE_VRAM_MAIN_OBJ,
                             CellActorSystem_GetPlttVramAddr(gauge->statusPaletteDark, FALSE) / 2, 0x20);
    PaletteFade_BlendPalettes(BattleViewEffect_GetPaletteFade(), PALFADE_BUFFER_MAIN_OBJ, 1 << 9, 8, 0);
    GFL_ArcToolFree(arc);
    gauge->charFile = GFL_G2DIOReadOBJNCGRArc(gauge->arc, 0x1b2, FALSE, &character, gauge->heapId);
    gauge->chars = character->pRawData;
    switch (BattleViewEffect_GetBattleStyle()) {
    case BTL_STYLE_SINGLE:
        start = 0;
        end = 1;
        type = BTL_STYLE_SINGLE;
        break;
    case BTL_STYLE_DOUBLE:
        start = 2;
        end = 5;
        type = BTL_STYLE_DOUBLE;
        break;
    case BTL_STYLE_TRIPLE:
    default:
        start = 2;
        end = 7;
        type = BTL_STYLE_TRIPLE;
        break;
    case BTL_STYLE_ROTATION:
        start = 2;
        end = 7;
        type = BTL_STYLE_ROTATION;
        break;
    }
    for (i = start; i <= end; i++) {
        CellActorPosition pos = { 128, 0 };

        if (i & 1) {
            pos.x *= -1;
        }
        BattleViewGauge_CreateActors(gauge, type, i);
        BattleViewGauge_SetPosition(gauge, i, &pos);
    }
}

static void BattleViewGauge_FreeResources(BattleViewGauge *gauge) {
    BattleViewGaugePosition pos;
    int i;

    if (gauge->loaded == TRUE) {
        for (pos = 0; pos < BATTLE_VIEW_GAUGE_POSITION_MAX; pos++) {
            BattleViewGauge_Hide(gauge, pos);
            BattleViewGauge_DeleteActors(gauge, pos);
        }
        for (i = 0; i < 6; i++) {
            CellActorSystem_FreePltt(gauge->palettes[i]);
        }
        CellActorSystem_FreeChars(gauge->statusChars);
        CellActorSystem_FreeCellAnims(gauge->statusCellAnims);
        CellActorSystem_FreePltt(gauge->statusPalette);
        CellActorSystem_FreePltt(gauge->statusPaletteDark);
        GFL_HeapFree(gauge->charFile);
        gauge->loaded = FALSE;
    }
}

static u32 BattleViewGauge_BackPaletteFile(void) {
    return GAUGE_PALETTE_FILE_BACK;
}

static void BattleViewGauge_CreateActors(BattleViewGauge *gauge, u32 type, int index) {
    // The gauges' priorities by view position: in single and double battles, triple and rotation battles
    static const u8 sPriorities[6] = { 0, 0, 3, 3, 0, 0 };
    static const u8 sPrioritiesTriple[8] = { 3, 0, 6, 6, 3, 3, 0, 0 };
    static const u8 sPrioritiesRotation[8] = { 3, 0, 3, 3, 6, 6, 0, 0 };
    u32 charsFile;
    u32 cellFile;
    u32 animFile;

    gauge->entries[index].mon.type = type;
    switch (type) {
    case BTL_STYLE_SINGLE:
    case BTL_STYLE_DOUBLE:
    default:
        charsFile = index & 1 ? 0x1b3 : 0x1b6;
        cellFile = index & 1 ? 0x1b4 : 0x1b7;
        animFile = index & 1 ? 0x1b5 : 0x1b8;
        break;
    case BTL_STYLE_TRIPLE:
    case BTL_STYLE_ROTATION:
        charsFile = index & 1 ? 0x1b9 : 0x1bc;
        cellFile = index & 1 ? 0x1ba : 0x1bd;
        animFile = index & 1 ? 0x1bb : 0x1be;
        break;
    case 4:
        break;
    }
    if (type == BTL_STYLE_ROTATION) {
        int slot = index;
        u32 paletteFile;

        if (index >= 2) {
            slot = index - 2;
        }
        paletteFile = index < 4 ? BattleViewGauge_PaletteFile() : BattleViewGauge_BackPaletteFile();
        CellActorSystem_FreePltt(gauge->palettes[slot]);
        gauge->palettes[slot] = CellActorSystem_LoadPlttRange(gauge->arc, paletteFile, CELL_ACTOR_VRAM_MAIN,
                                                              slot * 0x20, 0, 1, gauge->heapId);
        PaletteFade_LoadFromVRAM(BattleViewEffect_GetPaletteFade(), PALFADE_VRAM_MAIN_OBJ,
                                 CellActorSystem_GetPlttVramAddr(gauge->palettes[slot], FALSE) / 2, 0x20);
    }
    gauge->entries[index].nameChars =
        CellActorSystem_LoadChars(gauge->arc, charsFile, FALSE, CELL_ACTOR_VRAM_MAIN, gauge->heapId);
    gauge->entries[index].nameCellAnims = CellActorSystem_LoadCellAnims(gauge->arc, cellFile, animFile, gauge->heapId);
    gauge->entries[index].hpNumberChars =
        CellActorSystem_LoadChars(gauge->arc, 0x1c8, FALSE, CELL_ACTOR_VRAM_MAIN, gauge->heapId);
    gauge->entries[index].hpNumberCellAnims = CellActorSystem_LoadCellAnims(gauge->arc, 0x1c9, 0x1ca, gauge->heapId);
    gauge->entries[index].hpBarChars =
        CellActorSystem_LoadChars(gauge->arc, 0x1bf, FALSE, CELL_ACTOR_VRAM_MAIN, gauge->heapId);
    gauge->entries[index].hpBarCellAnims = CellActorSystem_LoadCellAnims(gauge->arc, 0x1c0, 0x1c1, gauge->heapId);
    gauge->entries[index].damageChars =
        CellActorSystem_LoadChars(gauge->arc, 0x1c2, FALSE, CELL_ACTOR_VRAM_MAIN, gauge->heapId);
    gauge->entries[index].damageCellAnims = CellActorSystem_LoadCellAnims(gauge->arc, 0x1c3, 0x1c1, gauge->heapId);
    if (!(index & 1)) {
        gauge->entries[index].expChars =
            CellActorSystem_LoadChars(gauge->arc, 0x1c5, FALSE, CELL_ACTOR_VRAM_MAIN, gauge->heapId);
        gauge->entries[index].expCellAnims = CellActorSystem_LoadCellAnims(gauge->arc, 0x1c6, 0x1c7, gauge->heapId);
    }
    {
        CellActorSetup setup = { 0, 0, 0, 0, 1 };
        int slot = index;
        u8 priority;

        if (index >= 2) {
            slot = index - 2;
        }
        if (type == BTL_STYLE_TRIPLE) {
            priority = sPrioritiesTriple[index];
        } else if (type == BTL_STYLE_ROTATION) {
            priority = sPrioritiesRotation[index];
        } else {
            priority = sPriorities[index];
        }
        setup.priority = priority + 2;
        gauge->entries[index].nameActor =
            CellActor_Create(gauge->unit, gauge->entries[index].nameChars, gauge->palettes[slot],
                             gauge->entries[index].nameCellAnims, &setup, CELL_ACTOR_SURFACE_MAIN, gauge->heapId);
        setup.priority = priority + 1;
        gauge->entries[index].hpNumberActor =
            CellActor_Create(gauge->unit, gauge->entries[index].hpNumberChars, gauge->palettes[slot],
                             gauge->entries[index].hpNumberCellAnims, &setup, CELL_ACTOR_SURFACE_MAIN, gauge->heapId);
        gauge->entries[index].hpBarActor =
            CellActor_Create(gauge->unit, gauge->entries[index].hpBarChars, gauge->palettes[slot],
                             gauge->entries[index].hpBarCellAnims, &setup, CELL_ACTOR_SURFACE_MAIN, gauge->heapId);
        if (BattleViewEffect_GetBattleStyle() == BTL_STYLE_ROTATION && index >= 4) {
            gauge->entries[index].statusActor =
                CellActor_Create(gauge->unit, gauge->statusChars, gauge->statusPaletteDark, gauge->statusCellAnims,
                                 &setup, CELL_ACTOR_SURFACE_MAIN, gauge->heapId);
        } else {
            gauge->entries[index].statusActor =
                CellActor_Create(gauge->unit, gauge->statusChars, gauge->statusPalette, gauge->statusCellAnims, &setup,
                                 CELL_ACTOR_SURFACE_MAIN, gauge->heapId);
        }
        CellActor_SetAutoAnim(gauge->entries[index].statusActor, TRUE);
        setup.priority = priority;
        gauge->entries[index].damageActor =
            CellActor_Create(gauge->unit, gauge->entries[index].damageChars, gauge->palettes[slot],
                             gauge->entries[index].damageCellAnims, &setup, CELL_ACTOR_SURFACE_MAIN, gauge->heapId);
        CellActor_SetVisible(gauge->entries[index].damageActor, FALSE);
        if (!(index & 1) && type != BTL_STYLE_TRIPLE && type != BTL_STYLE_ROTATION) {
            gauge->entries[index].expActor =
                CellActor_Create(gauge->unit, gauge->entries[index].expChars, gauge->palettes[slot],
                                 gauge->entries[index].expCellAnims, &setup, CELL_ACTOR_SURFACE_MAIN, gauge->heapId);
        }
    }
}

static void BattleViewGauge_DeleteActors(BattleViewGauge *gauge, int index) {
    if (gauge->entries[index].nameActor != NULL) {
        CellActorSystem_FreeChars(gauge->entries[index].nameChars);
        CellActorSystem_FreeChars(gauge->entries[index].hpNumberChars);
        CellActorSystem_FreeChars(gauge->entries[index].hpBarChars);
        CellActorSystem_FreeChars(gauge->entries[index].damageChars);
        CellActorSystem_FreeCellAnims(gauge->entries[index].nameCellAnims);
        CellActorSystem_FreeCellAnims(gauge->entries[index].hpNumberCellAnims);
        CellActorSystem_FreeCellAnims(gauge->entries[index].hpBarCellAnims);
        CellActorSystem_FreeCellAnims(gauge->entries[index].damageCellAnims);
        CellActor_Delete(gauge->entries[index].nameActor);
        CellActor_Delete(gauge->entries[index].hpNumberActor);
        CellActor_Delete(gauge->entries[index].hpBarActor);
        CellActor_Delete(gauge->entries[index].damageActor);
        CellActor_Delete(gauge->entries[index].statusActor);
        gauge->entries[index].nameActor = NULL;
        gauge->entries[index].hpNumberActor = NULL;
        gauge->entries[index].hpBarActor = NULL;
        gauge->entries[index].damageActor = NULL;
        gauge->entries[index].statusActor = NULL;
        if (!(index & 1)) {
            CellActorSystem_FreeChars(gauge->entries[index].expChars);
            CellActorSystem_FreeCellAnims(gauge->entries[index].expCellAnims);
        }
        if (gauge->entries[index].expActor != NULL) {
            CellActor_Delete(gauge->entries[index].expActor);
            gauge->entries[index].expActor = NULL;
        }
    }
}

static void BattleViewGauge_Show(BattleViewGauge *gauge, u32 type, int index, PartyPkm *pkm) {
    BattleViewGauge_StepGauge(gauge->entries[index].mon.maxHp, gauge->entries[index].mon.hp, 0,
                              &gauge->entries[index].mon.hpAnim, 6, 1);
    BattleViewGauge_DrawBar(gauge, index, GAUGE_BAR_HP);
    if (gauge->entries[index].expActor != NULL) {
        BattleViewGauge_StepGauge(gauge->entries[index].mon.expMax, gauge->entries[index].mon.exp, 0,
                                  &gauge->entries[index].mon.expAnim, 10, 1);
        BattleViewGauge_DrawBar(gauge, index, GAUGE_BAR_EXP);
    }
    BattleViewGauge_DrawName(gauge, &gauge->entries[index], pkm);
    BattleViewGauge_DrawSex(gauge, &gauge->entries[index]);
    BattleViewGauge_DrawHpNumbers(gauge, &gauge->entries[index], gauge->entries[index].mon.hp);
    BattleViewGauge_DrawLevel(gauge, &gauge->entries[index]);
    if (gauge->entries[index].mon.side && !BattleViewEffect_GetBattleType()) {
        BattleViewGauge_DrawCaughtMark(gauge, &gauge->entries[index]);
    }
    gauge->entries[index].mon.shown = TRUE;
    gauge->entries[index].mon.slideFrames = 2;
    gauge->entries[index].mon.slideTask =
        GFL_TCBManagerAddTask(BattleViewEffect_GetTCBManager(), BattleViewGauge_SlideInTask, &gauge->entries[index], 0);
}

static void BattleViewGauge_CalculationHpDots(BattleViewGaugeEntry *entry) {
    if (entry->mon.maxHp < 48) {
        entry->mon.hpDots = BattleViewGauge_CalculationFill(entry->mon.hp << 8, entry->mon.maxHp, 48) >> 8;
    } else {
        entry->mon.hpDots = BattleViewGauge_CalculationFill(entry->mon.hp, entry->mon.maxHp, 48);
    }
}

void BattleViewGauge_Hide(BattleViewGauge *gauge, int index) {
    if (gauge->entries[index].mon.shown) {
        CellActorPosition pos = { 128, 0 };

        if (index & 1) {
            pos.x *= -1;
        }
        BattleViewGauge_SetPosition(gauge, index, &pos);
        gauge->entries[index].mon.shown = FALSE;
    }
    if (gauge->entries[index].mon.slideTask != NULL) {
        GFL_TCBRemove(gauge->entries[index].mon.slideTask);
        gauge->entries[index].mon.slideTask = NULL;
    }
}

void BattleViewGauge_SetPosition(BattleViewGauge *gauge, int index, const CellActorPosition *offset) {
    CellActorPosition pos;
    CellActorPosition hpBarOffsets[2] = { { 8, 7 }, { 0, 7 } };
    CellActorPosition statusOffsets[2] = { { -30, 8 }, { -38, 8 } };
    CellActorPosition basePositions[6] = {
        { 216, 120 }, { 44, 40 }, { 216, 100 }, { 48, 28 }, { 220, 128 }, { 44, 52 }
    };
    CellActorPosition triplePositions[8] = {
        { 216, 120 }, { 44, 40 }, { 216, 98 }, { 48, 20 }, { 220, 117 }, { 44, 39 }, { 224, 136 }, { 40, 58 },
    };
    CellActorPosition rotationPositions[8] = {
        { 216, 120 }, { 44, 40 }, { 220, 117 }, { 44, 39 }, { 216, 98 }, { 48, 20 }, { 224, 136 }, { 40, 58 },
    };
    int x;
    int y;
    int side;

    if (gauge->entries[index].mon.type == BTL_STYLE_TRIPLE) {
        x = triplePositions[index].x;
        y = triplePositions[index].y;
    } else if (gauge->entries[index].mon.type == BTL_STYLE_ROTATION) {
        x = rotationPositions[index].x;
        y = rotationPositions[index].y;
    } else {
        x = basePositions[index].x;
        y = basePositions[index].y;
    }
    if (offset != NULL) {
        x += offset->x;
        y += offset->y;
    }
    pos.x = x;
    pos.y = y;
    if (gauge->entries[index].nameActor != NULL) {
        CellActor_SetSurfacePosition(gauge->entries[index].nameActor, &pos, CELL_ACTOR_SURFACE_MAIN);
    }
    side = index & 1;
    if (!side && gauge->entries[index].mon.type == BTL_STYLE_SINGLE && gauge->entries[index].hpNumberActor != NULL) {
        pos.x = x + 16;
        pos.y = y + 13;
        CellActor_SetSurfacePosition(gauge->entries[index].hpNumberActor, &pos, CELL_ACTOR_SURFACE_MAIN);
    } else if (!side && gauge->entries[index].mon.type != BTL_STYLE_DOUBLE &&
               gauge->entries[index].hpNumberActor != NULL) {
        pos.x = x + 16;
        pos.y = y + 7;
        CellActor_SetSurfacePosition(gauge->entries[index].hpNumberActor, &pos, CELL_ACTOR_SURFACE_MAIN);
    }
    if (gauge->entries[index].hpBarActor != NULL) {
        pos.x = x + hpBarOffsets[side].x;
        pos.y = y + hpBarOffsets[side].y;
        CellActor_SetSurfacePosition(gauge->entries[index].hpBarActor, &pos, CELL_ACTOR_SURFACE_MAIN);
    }
    if (gauge->entries[index].statusActor != NULL) {
        pos.x = x + statusOffsets[side].x;
        pos.y = y + statusOffsets[side].y;
        CellActor_SetSurfacePosition(gauge->entries[index].statusActor, &pos, CELL_ACTOR_SURFACE_MAIN);
    }
    if (gauge->entries[index].expActor != NULL) {
        pos.x = x + 8;
        pos.y = y + 21;
        CellActor_SetSurfacePosition(gauge->entries[index].expActor, &pos, CELL_ACTOR_SURFACE_MAIN);
    }
}

void BattleViewGauge_StartHpChange(BattleViewGauge *gauge, int index, s32 hp) {
    BattleViewGauge_SetHpTarget(gauge, &gauge->entries[index], hp);
    gauge->entries[index].mon.hpSpeed = 1;
}

void BattleViewGauge_SetHpAtOnce(BattleViewGauge *gauge, int index, s32 hp) {
    BattleViewGauge_SetHpTarget(gauge, &gauge->entries[index], hp);
    gauge->entries[index].mon.hpSpeed = 0;
}

void BattleViewGauge_StartExpGain(BattleViewGauge *gauge, int index, s32 exp) {
    gauge->entries[index].mon.expSeFrames = 0;
    gauge->entries[index].mon.expSe = TRUE;
    BattleViewGauge_SetExpTarget(&gauge->entries[index], exp);
}

void BattleViewGauge_StartLevelUp(BattleViewGauge *gauge, BattleMon *mon, int index) {
    s32 exp = gauge->entries[index].mon.expMax - gauge->entries[index].mon.exp;

    gauge->entries[index].mon.hp = GetBattleMonStat(mon, BATTLEMON_HP);
    gauge->entries[index].mon.maxHp = GetBattleMonStat(mon, BATTLEMON_MAX_HP);
    gauge->entries[index].mon.hpAnim = GAUGE_ANIM_START;
    gauge->entries[index].mon.hpDelta = 0;
    gauge->entries[index].mon.level = GetBattleMonStat(mon, BATTLEMON_LEVEL);
    if (gauge->entries[index].mon.level < 100) {
        u32 next = PML_UtilGetPkmLvExp(GetBattleMonSpecies(mon), GetBattleMonStat(mon, BATTLEMON_FORM),
                                       GetBattleMonStat(mon, BATTLEMON_LEVEL) + 1);

        gauge->entries[index].mon.nextExpMax =
            next - PML_UtilGetPkmLvExp(GetBattleMonSpecies(mon), GetBattleMonStat(mon, BATTLEMON_FORM),
                                       GetBattleMonStat(mon, BATTLEMON_LEVEL));
    } else {
        u32 next = PML_UtilGetPkmLvExp(GetBattleMonSpecies(mon), GetBattleMonStat(mon, BATTLEMON_FORM),
                                       GetBattleMonStat(mon, BATTLEMON_LEVEL));

        gauge->entries[index].mon.nextExpMax =
            next - PML_UtilGetPkmLvExp(GetBattleMonSpecies(mon), GetBattleMonStat(mon, BATTLEMON_FORM),
                                       GetBattleMonStat(mon, BATTLEMON_LEVEL) - 1);
    }
    // Computed and dropped
    PML_UtilGetPkmLvExp(GetBattleMonSpecies(mon), GetBattleMonStat(mon, BATTLEMON_FORM),
                        GetBattleMonStat(mon, BATTLEMON_LEVEL));
    PML_UtilGetPkmLvExp(GetBattleMonSpecies(mon), GetBattleMonStat(mon, BATTLEMON_FORM),
                        GetBattleMonStat(mon, BATTLEMON_LEVEL) - 1);
    gauge->entries[index].mon.levelUpSequence = LEVEL_UP_SEQUENCE_SOUND;
    gauge->entries[index].mon.levelUp = TRUE;
    gauge->entries[index].mon.expSeFrames = 0;
    gauge->entries[index].mon.expSe = TRUE;
    BattleViewGauge_SetExpTarget(&gauge->entries[index], exp);
}

BOOL BattleViewGauge_IsBusy(BattleViewGauge *gauge) {
    int i;

    for (i = 0; i < 8; i++) {
        if (gauge->entries[i].mon.hpMoving || gauge->entries[i].mon.expMoving || gauge->entries[i].mon.levelUp ||
            gauge->entries[i].mon.expSe) {
            return TRUE;
        }
    }
    return FALSE;
}

void BattleViewGauge_SetSideVisible(BattleViewGauge *gauge, BOOL visible, u32 side) {
    BattleViewGaugePosition i;

    for (i = 0; i < BATTLE_VIEW_GAUGE_POSITION_MAX; i++) {
        if ((side == BATTLE_VIEW_GAUGE_SIDE_BOTH || side == gauge->entries[i].mon.side) &&
            gauge->entries[i].mon.shown) {
            BattleViewGauge_SetVisible(gauge, visible, i);
        }
    }
}

void BattleViewGauge_SetVisible(BattleViewGauge *gauge, BOOL visible, int index) {
    gauge->entries[index].mon.visible = visible;
    if (gauge->entries[index].nameActor != NULL) {
        CellActor_SetVisible(gauge->entries[index].nameActor, visible);
        BattleViewGauge_ShowHpParts(gauge, index, visible);
    }
    if (gauge->entries[index].expActor != NULL) {
        CellActor_SetVisible(gauge->entries[index].expActor, visible);
    }
    if (gauge->entries[index].statusActor != NULL && CellActor_GetSequence(gauge->entries[index].statusActor) != 0) {
        CellActor_SetVisible(gauge->entries[index].statusActor, visible);
    }
}

BOOL BattleViewGauge_IsShown(BattleViewGauge *gauge, int index) {
    if (gauge->entries[index].mon.shown) {
        return TRUE;
    }
    return FALSE;
}

BOOL BattleViewGauge_CheckChanged(BattleViewGauge *gauge, int index) {
    BOOL changed;

    if (gauge->entries[index].nameActor != NULL) {
        changed = gauge->entries[index].mon.changed;
        gauge->entries[index].mon.changed = FALSE;
    } else {
        changed = TRUE;
    }
    return changed;
}

static void BattleViewGauge_SetHpTarget(BattleViewGauge *gauge, BattleViewGaugeEntry *entry, s32 hp) {
    CellActorPosition pos;

    entry->mon.hpAnim = GAUGE_ANIM_START;
    entry->mon.hpDelta = entry->mon.hp - hp;
    if (entry->mon.hp < 0) {
        entry->mon.hp = 0;
    }
    if (entry->mon.hp > entry->mon.maxHp) {
        entry->mon.hp = entry->mon.maxHp;
    }
    entry->mon.hpMoving = TRUE;
    if (entry->mon.hpDelta > 0) {
        BattleViewGauge_CalculationHpDots(entry);
        if (entry->hpBarActor != NULL) {
            CellActor_GetSurfacePosition(entry->hpBarActor, &pos, CELL_ACTOR_SURFACE_MAIN);
        }
        pos.x -= 48 - entry->mon.hpDots;
        if (entry->damageActor != NULL) {
            CellActor_SetSurfacePosition(entry->damageActor, &pos, CELL_ACTOR_SURFACE_MAIN);
        }
        if (entry->damageActor != NULL) {
            CellActor_SetVisible(entry->damageActor, TRUE);
        }
        BattleViewGauge_DrawDamage(gauge, entry, entry->mon.hpDots);
    }
}

static void BattleViewGauge_UpdateHp(BattleViewGauge *gauge, int index) {
    BattleViewGaugeEntry *entry = &gauge->entries[index];
    s32 hp = BattleViewGauge_StepGauge(entry->mon.maxHp, entry->mon.hp, entry->mon.hpDelta, &entry->mon.hpAnim, 6,
                                       entry->mon.hpSpeed);

    BattleViewGauge_DrawBar(gauge, index, GAUGE_BAR_HP);
    if (hp == -1) {
        entry->mon.hp -= entry->mon.hpDelta;
        BattleViewGauge_DrawHpNumbers(gauge, entry, entry->mon.hp);
        entry->mon.hpMoving = FALSE;
        entry->mon.hpAnim = 0;
        if (entry->mon.hpDelta > 0) {
            entry->mon.blinkCount = 18;
            entry->mon.blinking = TRUE;
        }
    } else {
        BattleViewGauge_DrawHpNumbers(gauge, entry, hp);
    }
}

static void BattleViewGauge_SetExpTarget(BattleViewGaugeEntry *entry, s32 exp) {
    entry->mon.expAnim = GAUGE_ANIM_START;
    if (entry->mon.exp + exp < 0) {
        exp -= entry->mon.exp + exp;
    }
    if (entry->mon.exp + exp > entry->mon.expMax) {
        exp -= entry->mon.exp + exp - entry->mon.expMax;
    }
    entry->mon.expDelta = -exp;
    if (entry->mon.exp < 0) {
        entry->mon.exp = 0;
    }
    if (entry->mon.exp > entry->mon.expMax) {
        entry->mon.exp = entry->mon.expMax;
    }
    entry->mon.expMoving = TRUE;
}

static void BattleViewGauge_UpdateExp(BattleViewGauge *gauge, int index) {
    BattleViewGaugeEntry *entry = &gauge->entries[index];
    s32 dots = BattleViewGauge_DotDistance(entry->mon.exp, entry->mon.expDelta, entry->mon.expMax, 10);
    s32 speed;
    s32 exp;

    if (dots == 0) {
        dots = 1;
    }
    speed = entry->mon.expDelta / dots;
    if (speed < 0) {
        speed = -speed;
    }
    if (speed == 0) {
        speed = 1;
    }
    exp = BattleViewGauge_StepGauge(entry->mon.expMax, entry->mon.exp, entry->mon.expDelta, &entry->mon.expAnim, 10,
                                    speed);
    BattleViewGauge_DrawBar(gauge, index, GAUGE_BAR_EXP);
    if (exp == -1) {
        entry->mon.exp -= entry->mon.expDelta;
        entry->mon.expMoving = FALSE;
        entry->mon.expAnim = 0;
    }
}

// Moves anim a step from cur toward cur - delta, returning the value it shows or -1 once there. A gauge size tiles
// long with fewer points than pixels counts in 1/256 and moves a pixel a step, the others speed points
static s32 BattleViewGauge_StepGauge(s32 max, s32 cur, s32 delta, s32 *anim, u8 size, u16 speed) {
    s32 target;
    s32 value;
    u8 dots = size * 8;

    if (*anim == GAUGE_ANIM_START) {
        if (max < dots) {
            *anim = cur << 8;
        } else {
            *anim = cur;
        }
    }
    target = cur - delta;
    if (target < 0) {
        target = 0;
    } else if (target > max) {
        target = max;
    }
    if (max < dots) {
        if (target == *anim >> 8 && (*anim & 0xff) == 0) {
            return -1;
        }
    } else {
        if (target == *anim) {
            return -1;
        }
    }
    if (max < dots) {
        s32 step = (max << 8) / dots;

        if (delta < 0) {
            *anim += step;
            value = *anim >> 8;
            if (value >= target || speed == 0) {
                *anim = target << 8;
                value = target;
            }
        } else {
            *anim -= step;
            value = *anim >> 8;
            if ((*anim & 0xff) > 0) {
                value++;
            }
            if (value <= target || speed == 0) {
                *anim = target << 8;
                value = target;
            }
        }
    } else {
        if (delta < 0) {
            *anim += speed;
            if (*anim > target || speed == 0) {
                *anim = target;
            }
        } else {
            *anim -= speed;
            if (*anim < target || speed == 0) {
                *anim = target;
            }
        }
        value = *anim;
    }
    return value;
}

// Fills tiles with the pixels of each of a bar's size tiles for anim, returning the bar's pixels
static u8 BattleViewGauge_CalculationBarTiles(s32 max, s32 cur, s32 delta, s32 *anim, u8 *tiles, u8 size) {
    s32 target = cur - delta;
    int i;
    u32 dots;
    u32 fill;
    u32 rest;

    if (target < 0) {
        target = 0;
    } else if (target > max) {
        target = max;
    }
    dots = size * 8;
    for (i = 0; i < size; i++) {
        tiles[i] = 0;
    }
    if (max < dots) {
        rest = *anim * dots / max >> 8;
    } else {
        rest = *anim * dots / max;
    }
    fill = rest;
    if (rest == 0 && target > 0) {
        tiles[0] = 1;
        fill = 1;
    } else {
        for (i = 0; i < size; i++) {
            if (rest >= 8) {
                tiles[i] = 8;
                rest -= 8;
            } else {
                tiles[i] = rest;
                break;
            }
        }
    }
    return fill;
}

// The pixels a bar of size tiles moves going from value to value - delta
static s32 BattleViewGauge_DotDistance(s32 value, s32 delta, s32 max, u8 size) {
    s32 target;
    u8 dots = size * 8;
    s8 now;
    s8 next;
    s8 diff;

    target = value - delta;
    if (target < 0) {
        target = 0;
    } else if (target > max) {
        target = max;
    }
    now = value * dots / max;
    next = target * dots / max;
    diff = now - next;
    return MATH_ABS(diff);
}

static void BattleViewGauge_DrawName(BattleViewGauge *gauge, BattleViewGaugeEntry *entry, PartyPkm *pkm) {
    StringBuf *name = GFL_StringBufCreate(12, HEAPID_TAIL(gauge->heapId));
    GFLBitmap *bitmap = GFL_BitmapCreate(8, 2, 0x20, HEAPID_TAIL(gauge->heapId));
    u8 letter;
    u8 shadow;
    u8 background;
    NNSG2dImageProxy proxy;
    u8 *pixels;
    void *vram = G2_GetOBJCharPtr();

    GFL_BitmapFill(bitmap, 0);
    PokemonParty_GetParam(pkm, PKM_PARAM_NICKNAME, name);
    GFL_TextRndGetGlobalColors(&letter, &shadow, &background);
    GFL_TextRndUpdateColorIndexLUT(1, 4, 0);
    if ((s32)GFL_FontGetBlockWidth(name, gauge->font, 0) > 48) {
        GFL_TextRendererDrawToBitmap(bitmap, 2, 5, name, gauge->font);
    } else {
        GFL_TextRendererDrawToBitmap(bitmap, 8, 5, name, gauge->font);
    }
    GFL_TextRndUpdateColorIndexLUT(letter, shadow, background);
    if (entry->nameActor != NULL) {
        pixels = GFL_BitmapGetPixelData(bitmap);
        CellActor_GetImageProxy(entry->nameActor, &proxy);
        if (entry->mon.side) {
            MI_CpuCopy16(
                pixels, (void *)((u32)vram + 0x40 + proxy.vramLocation.baseAddrOfVram[NNS_G2D_VRAM_TYPE_2DMAIN]), 0xc0);
            MI_CpuCopy16(pixels + 0x100,
                         (void *)((u32)vram + 0x140 + proxy.vramLocation.baseAddrOfVram[NNS_G2D_VRAM_TYPE_2DMAIN]),
                         0xc0);
            MI_CpuCopy16(pixels + 0xc0,
                         (void *)((u32)vram + 0x400 + proxy.vramLocation.baseAddrOfVram[NNS_G2D_VRAM_TYPE_2DMAIN]),
                         0x40);
            MI_CpuCopy16(pixels + 0x1c0,
                         (void *)((u32)vram + 0x500 + proxy.vramLocation.baseAddrOfVram[NNS_G2D_VRAM_TYPE_2DMAIN]),
                         0x40);
        } else {
            MI_CpuCopy16(
                pixels, (void *)((u32)vram + 0x20 + proxy.vramLocation.baseAddrOfVram[NNS_G2D_VRAM_TYPE_2DMAIN]), 0xe0);
            MI_CpuCopy16(pixels + 0x100,
                         (void *)((u32)vram + 0x120 + proxy.vramLocation.baseAddrOfVram[NNS_G2D_VRAM_TYPE_2DMAIN]),
                         0xe0);
            MI_CpuCopy16(pixels + 0xe0,
                         (void *)((u32)vram + 0x400 + proxy.vramLocation.baseAddrOfVram[NNS_G2D_VRAM_TYPE_2DMAIN]),
                         0x20);
            MI_CpuCopy16(pixels + 0x1e0,
                         (void *)((u32)vram + 0x500 + proxy.vramLocation.baseAddrOfVram[NNS_G2D_VRAM_TYPE_2DMAIN]),
                         0x20);
        }
    }
    GFL_StringBufFree(name);
    GFL_BitmapFree(bitmap);
}

static void BattleViewGauge_DrawSex(BattleViewGauge *gauge, BattleViewGaugeEntry *entry) {
    NNSG2dImageProxy proxy;
    void *vram = G2_GetOBJCharPtr();
    u32 top = entry->mon.sex * 0x40 + 0x380;
    u32 bottom = entry->mon.sex * 0x40 + 0x3a0;

    if (entry->mon.sex == GENDER_UNKNOWN) {
        top = GAUGE_TILE_BLANK;
        bottom = GAUGE_TILE_BLANK;
    }
    if (entry->nameActor != NULL) {
        CellActor_GetImageProxy(entry->nameActor, &proxy);
        if (entry->mon.side) {
            MI_CpuCopy16(gauge->chars + top,
                         (void *)((u32)vram + 0x440 + proxy.vramLocation.baseAddrOfVram[NNS_G2D_VRAM_TYPE_2DMAIN]),
                         0x20);
            MI_CpuCopy16(gauge->chars + bottom,
                         (void *)((u32)vram + 0x540 + proxy.vramLocation.baseAddrOfVram[NNS_G2D_VRAM_TYPE_2DMAIN]),
                         0x20);
        } else {
            MI_CpuCopy16(gauge->chars + top,
                         (void *)((u32)vram + 0x420 + proxy.vramLocation.baseAddrOfVram[NNS_G2D_VRAM_TYPE_2DMAIN]),
                         0x20);
            MI_CpuCopy16(gauge->chars + bottom,
                         (void *)((u32)vram + 0x520 + proxy.vramLocation.baseAddrOfVram[NNS_G2D_VRAM_TYPE_2DMAIN]),
                         0x20);
        }
    }
}

// bar 0 is the HP bar, 1 the EXP bar
static void BattleViewGauge_DrawBar(BattleViewGauge *gauge, int index, int bar) {
    BattleViewGaugeEntry *entry = &gauge->entries[index];
    u8 dots;
    u8 tiles[10];
    NNSG2dImageProxy proxy;
    u32 color;
    s32 hp;
    u8 i;
    void *vram = G2_GetOBJCharPtr();

    if (entry->hpBarActor == NULL) {
        return;
    }
    switch (bar) {
    case GAUGE_BAR_HP:
        if (gauge->showNumbers && !(index & 1)) {
            return;
        }
        CellActor_GetImageProxy(entry->hpBarActor, &proxy);
        dots = BattleViewGauge_CalculationBarTiles(entry->mon.maxHp, entry->mon.hp, entry->mon.hpDelta,
                                                   &entry->mon.hpAnim, tiles, 6);
        hp = entry->mon.hpAnim;
        if (entry->mon.maxHp < 48) {
            hp >>= 8;
        }
        switch (HPGauge_GetColor(hp, entry->mon.maxHp)) {
        case HP_GAUGE_COLOR_GREEN:
            color = 0;
            break;
        case HP_GAUGE_COLOR_YELLOW:
            color = 0x120;
            break;
        case HP_GAUGE_COLOR_RED:
        default:
            color = 0x240;
            break;
        }
        for (i = 0; i < 6; i++) {
            MI_CpuCopy16(
                gauge->chars + (color + tiles[i] * 0x20),
                (void *)((u32)vram + (i + 1) * 0x20 + proxy.vramLocation.baseAddrOfVram[NNS_G2D_VRAM_TYPE_2DMAIN]),
                0x20);
        }
        if (entry->mon.hpDelta > 0) {
            BattleViewGauge_DrawDamage(gauge, entry, dots);
        }
        break;
    case GAUGE_BAR_EXP:
        if (entry->expActor == NULL) {
            return;
        }
        CellActor_GetImageProxy(entry->expActor, &proxy);
        BattleViewGauge_CalculationBarTiles(entry->mon.expMax, entry->mon.exp, entry->mon.expDelta, &entry->mon.expAnim,
                                            tiles, 10);
        for (i = 0; i < 10; i++) {
            MI_CpuCopy16(
                gauge->chars + (tiles[i] * 0x20 + 0x400),
                (void *)((u32)vram + (i + 1) * 0x20 + proxy.vramLocation.baseAddrOfVram[NNS_G2D_VRAM_TYPE_2DMAIN]),
                0x20);
        }
        break;
    }
}

static void BattleViewGauge_DrawHpNumbers(BattleViewGauge *gauge, BattleViewGaugeEntry *entry, s32 hp) {
    u16 hpTiles[3];
    u16 maxTiles[3];
    NNSG2dImageProxy proxy;
    int i;
    s32 maxHp;
    int n;
    void *vram = G2_GetOBJCharPtr();

    if (entry->hpNumberActor == NULL) {
        return;
    }
    CellActor_GetImageProxy(entry->hpNumberActor, &proxy);
    for (i = 0; i < 3; i++) {
        hpTiles[i] = GAUGE_TILE_BLANK;
        maxTiles[i] = GAUGE_TILE_BLANK;
    }
    if (hp >= 100) {
        hpTiles[0] = hp / 100 * 0x20 + GAUGE_TILE_DIGITS;
        hp %= 100;
    }
    if (hp >= 10 || hpTiles[0] != GAUGE_TILE_BLANK) {
        hpTiles[1] = hp / 10 * 0x20 + GAUGE_TILE_DIGITS;
        hp %= 10;
    }
    hpTiles[2] = hp * 0x20 + GAUGE_TILE_DIGITS;
    maxHp = entry->mon.maxHp;
    n = 0;
    if (maxHp >= 100) {
        maxTiles[n] = maxHp / 100 * 0x20 + GAUGE_TILE_DIGITS;
        maxHp %= 100;
        n++;
    }
    if (maxHp >= 10 || n != 0) {
        maxTiles[n] = maxHp / 10 * 0x20 + GAUGE_TILE_DIGITS;
        maxHp %= 10;
        n++;
    }
    maxTiles[n] = maxHp * 0x20 + GAUGE_TILE_DIGITS;
    for (i = 0; i < 3; i++) {
        MI_CpuCopy16(gauge->chars + hpTiles[i],
                     (void *)((u32)vram + i * 0x20 + proxy.vramLocation.baseAddrOfVram[NNS_G2D_VRAM_TYPE_2DMAIN]),
                     0x20);
        MI_CpuCopy16(gauge->chars + maxTiles[i],
                     (void *)((u32)vram + (i + 4) * 0x20 + proxy.vramLocation.baseAddrOfVram[NNS_G2D_VRAM_TYPE_2DMAIN]),
                     0x20);
    }
}

static void BattleViewGauge_DrawLevel(BattleViewGauge *gauge, BattleViewGaugeEntry *entry) {
    StringBuf *str = GFL_StringBufCreate(4, HEAPID_TAIL(gauge->heapId));
    GFLBitmap *bitmap = GFL_BitmapCreate(3, 2, 0x20, HEAPID_TAIL(gauge->heapId));
    u8 letter;
    u8 shadow;
    u8 background;
    NNSG2dImageProxy proxy;
    u8 *pixels;
    void *vram = G2_GetOBJCharPtr();

    GFL_BitmapFill(bitmap, 0);
    if (entry->nameActor != NULL) {
        GFL_WordSetFormatNumber(str, entry->mon.level, 3, 0, FALSE);
        GFL_TextRndGetGlobalColors(&letter, &shadow, &background);
        GFL_TextRndUpdateColorIndexLUT(1, 4, 0);
        GFL_TextRendererDrawToBitmap(bitmap, 0, 5, str, gauge->font);
        GFL_TextRndUpdateColorIndexLUT(letter, shadow, background);
        pixels = GFL_BitmapGetPixelData(bitmap);
        CellActor_GetImageProxy(entry->nameActor, &proxy);
        if (entry->mon.side) {
            MI_CpuCopy16(pixels,
                         (void *)((u32)vram + 0x480 + proxy.vramLocation.baseAddrOfVram[NNS_G2D_VRAM_TYPE_2DMAIN]),
                         0x60);
            MI_CpuCopy16(pixels + 0x60,
                         (void *)((u32)vram + 0x580 + proxy.vramLocation.baseAddrOfVram[NNS_G2D_VRAM_TYPE_2DMAIN]),
                         0x60);
        } else {
            MI_CpuCopy16(pixels,
                         (void *)((u32)vram + 0x460 + proxy.vramLocation.baseAddrOfVram[NNS_G2D_VRAM_TYPE_2DMAIN]),
                         0x60);
            MI_CpuCopy16(pixels + 0x60,
                         (void *)((u32)vram + 0x560 + proxy.vramLocation.baseAddrOfVram[NNS_G2D_VRAM_TYPE_2DMAIN]),
                         0x60);
        }
    }
    GFL_StringBufFree(str);
    GFL_BitmapFree(bitmap);
}

static void BattleViewGauge_DrawCaughtMark(BattleViewGauge *gauge, BattleViewGaugeEntry *entry) {
    NNSG2dImageProxy proxy;
    void *vram = G2_GetOBJCharPtr();
    u32 tile = 0x360;

    if (entry->nameActor != NULL) {
        if (!entry->mon.caught) {
            tile = GAUGE_TILE_BLANK;
        }
        CellActor_GetImageProxy(entry->nameActor, &proxy);
        MI_CpuCopy16(gauge->chars + tile,
                     (void *)((u32)vram + 0x120 + proxy.vramLocation.baseAddrOfVram[NNS_G2D_VRAM_TYPE_2DMAIN]), 0x20);
    }
}

// The HP bar's lost part, from the bar's dots before the hit down to dots
static void BattleViewGauge_DrawDamage(BattleViewGauge *gauge, BattleViewGaugeEntry *entry, s32 dots) {
    u8 tiles[6];
    NNSG2dImageProxy proxy;
    s32 lost = entry->mon.hpDots - dots;
    int i;
    void *vram = G2_GetOBJCharPtr();

    if (entry->damageActor != NULL) {
        for (i = 0; i < 6; i++) {
            tiles[i] = 8;
        }
        for (i = 5; i >= 0; i--) {
            if (lost >= 8) {
                tiles[i] = 0;
                lost -= 8;
            } else {
                tiles[i] = 8 - lost;
                break;
            }
        }
        CellActor_GetImageProxy(entry->damageActor, &proxy);
        for (i = 0; i < 6; i++) {
            MI_CpuCopy16(gauge->chars + (tiles[i] * 0x20 + 0x6a0),
                         (void *)((u32)vram + i * 0x20 + proxy.vramLocation.baseAddrOfVram[NNS_G2D_VRAM_TYPE_2DMAIN]),
                         0x20);
        }
    }
}

static void BattleViewGauge_UpdateLevelUp(BattleViewGauge *gauge, int index) {
    BattleViewGaugeEntry *entry = &gauge->entries[index];

    if (!entry->mon.expMoving) {
        switch (entry->mon.levelUpSequence) {
        case LEVEL_UP_SEQUENCE_SOUND:
            GFL_SoundSEPlay(SEQ_SE_EXPMAX);
            entry->mon.levelUpSequence++;
            break;
        case LEVEL_UP_SEQUENCE_WAIT:
            entry->mon.levelUpSequence++;
            break;
        case LEVEL_UP_SEQUENCE_REDRAW:
            entry->mon.exp = 0;
            entry->mon.expMax = entry->mon.nextExpMax;
            entry->mon.expAnim = GAUGE_ANIM_START;
            entry->mon.expDelta = 0;
            BattleViewGauge_StepGauge(entry->mon.maxHp, entry->mon.hp, 0, &entry->mon.hpAnim, 6, 1);
            BattleViewGauge_StepGauge(entry->mon.expMax, entry->mon.exp, 0, &entry->mon.expAnim, 10, 1);
            BattleViewGauge_DrawBar(gauge, index, GAUGE_BAR_HP);
            BattleViewGauge_DrawBar(gauge, index, GAUGE_BAR_EXP);
            BattleViewGauge_DrawHpNumbers(gauge, entry, entry->mon.hp);
            BattleViewGauge_DrawLevel(gauge, entry);
            entry->mon.levelUp = FALSE;
            break;
        }
    }
}

static void BattleViewGauge_UpdateShake(BattleViewGauge *gauge, int index) {
    CellActorPosition offset;

    offset.x = -16;
    offset.y = FX_SinIdx(gauge->shakeAngle) / 0x800;
    gauge->shakeAngle += 0x400;
    BattleViewGauge_SetPosition(gauge, index, &offset);
}

void BattleViewGauge_SetStatus(BattleViewGauge *gauge, u32 status, int index) {
    const u32 sequences[7] = {
        BATTLE_VIEW_GAUGE_STATUS_NONE,       BATTLE_VIEW_GAUGE_STATUS_PARALYSIS, BATTLE_VIEW_GAUGE_STATUS_SLEEP,
        BATTLE_VIEW_GAUGE_STATUS_FREEZE,     BATTLE_VIEW_GAUGE_STATUS_BURN,      BATTLE_VIEW_GAUGE_STATUS_POISON,
        BATTLE_VIEW_GAUGE_STATUS_BAD_POISON,
    };

    if (gauge->studioMode == BTL_STUDIO_MODE_PLAYBACK) {
        gauge->entries[index].mon.status = sequences[status];
        return;
    }
    if (gauge->entries[index].statusActor != NULL) {
        if (status == 0) {
            CellActor_SetVisible(gauge->entries[index].statusActor, FALSE);
            CellActor_SetSequence(gauge->entries[index].statusActor, 0);
        } else {
            CellActor_SetVisible(gauge->entries[index].statusActor, TRUE);
            CellActor_SetSequence(gauge->entries[index].statusActor, sequences[status]);
        }
    }
}

void BattleViewGauge_StartShake(BattleViewGauge *gauge, int index) {
    int i;

    for (i = 0; i < 8; i++) {
        if (gauge->entries[i].nameActor != NULL && gauge->entries[i].mon.shaking) {
            CellActorPosition pos = { -16, 0 };

            gauge->entries[i].mon.shaking = FALSE;
            BattleViewGauge_SetPosition(gauge, i, &pos);
        }
    }
    if (index != BATTLE_VIEW_GAUGE_SHAKE_STOP) {
        gauge->entries[index].mon.shaking = TRUE;
        gauge->shakeAngle = 0;
    }
}

BOOL BattleViewGauge_IsPinch(BattleViewGauge *gauge) {
    return gauge->pinch;
}

void BattleViewGauge_SetPinch(BattleViewGauge *gauge, BOOL pinch) {
    gauge->pinch = pinch;
}

void BattleViewGauge_SetBgm(BattleViewGauge *gauge, u32 bgm) {
    gauge->bgm = bgm;
}

void BattleViewGauge_SetBgmReplayed(BattleViewGauge *gauge, BOOL replayed) {
    gauge->bgmReplayed = replayed;
}

void BattleViewGauge_SetNoPinchBgm(BattleViewGauge *gauge, BOOL noPinchBgm) {
    gauge->noPinchBgm = noPinchBgm;
}

BOOL BattleViewGauge_GetStatus(BattleViewGauge *gauge, int index, u32 *color, u32 *status) {
    if (gauge->studioMode == BTL_STUDIO_MODE_PLAYBACK && gauge->entries[index].mon.shown) {
        BattleViewGauge_ReadStatus(gauge, index, color, status, FALSE);
        return TRUE;
    }
    if (gauge->entries[index].nameActor == NULL || !gauge->entries[index].mon.shown ||
        gauge->entries[index].mon.statusHidden) {
        *color = 0;
        *status = BATTLE_VIEW_GAUGE_STATUS_NONE;
        return FALSE;
    }
    BattleViewGauge_ReadStatus(gauge, index, color, status, TRUE);
    return TRUE;
}

static void BattleViewGauge_ReadStatus(BattleViewGauge *gauge, int index, u32 *color, u32 *status, BOOL fromActor) {
    if (fromActor == FALSE) {
        *status = gauge->entries[index].mon.status;
    } else {
        *status = CellActor_GetSequence(gauge->entries[index].statusActor);
    }
    *color = HPGauge_GetColor(gauge->entries[index].mon.hp, gauge->entries[index].mon.maxHp);
    if (*status == 0) {
        *status = BATTLE_VIEW_GAUGE_STATUS_NONE;
    }
}

static void BattleViewGauge_InitStatusOnly(BattleViewGauge *gauge) {
    gauge->entries[0].mon.status = BATTLE_VIEW_GAUGE_STATUS_NONE;
    gauge->entries[1].mon.status = BATTLE_VIEW_GAUGE_STATUS_NONE;
}

void BattleViewGauge_RequestNumberToggle(BattleViewGauge *gauge) {
    gauge->toggleRequest = TRUE;
}

void BattleViewGauge_HideStatus(BattleViewGauge *gauge, int index) {
    if (gauge->entries[index].nameActor != NULL) {
        gauge->entries[index].mon.statusHidden = TRUE;
    }
}

static void BattleViewGauge_UpdatePinchBgm(BattleViewGauge *gauge) {
    if (gauge->bgmFading) {
        if (GFL_SoundBGMIsFading()) {
            return;
        }
        gauge->bgmFading = FALSE;
        if (gauge->pinch) {
            GFL_SoundBGMPop();
            if (!gauge->bgmReplayed && BattleViewEffect_IsBgmChanged()) {
                GFL_SoundBGMPlay(gauge->bgm, 0xffff);
                gauge->bgmReplayed = TRUE;
            } else {
                BattleViewGauge_PauseBgm(FALSE);
            }
            GFL_SoundBGMFadeIn(24);
        } else {
            BattleViewGauge_PauseBgm(TRUE);
            GFL_SoundBGMPush();
            GFL_SoundBGMPlay(SEQ_BGM_BATTLEPINCH, 0xffff);
        }
        gauge->pinch ^= 1;
    } else {
        BOOL busy = FALSE;
        BOOL low = FALSE;
        int i;

        for (i = 0; i < 8; i++) {
            if (gauge->entries[i].mon.hpMoving || gauge->entries[i].mon.expMoving || gauge->entries[i].mon.levelUp) {
                busy = TRUE;
            } else if (gauge->entries[i].mon.side == 0 && gauge->entries[i].mon.shown &&
                       gauge->entries[i].mon.type != 4 &&
                       HPGauge_GetColor(gauge->entries[i].mon.hp, gauge->entries[i].mon.maxHp) == HP_GAUGE_COLOR_RED) {
                low = TRUE;
            }
        }
        if (gauge->pinch || GFL_SoundBGMGetID() == gauge->bgm) {
            if (!busy && ((gauge->pinch && !low) || (!gauge->pinch && low == TRUE))) {
                gauge->bgmFading = TRUE;
                GFL_SoundBGMFadeOut(8);
            }
        }
    }
}

static void BattleViewGauge_SlideInTask(TCB *tcb, void *data) {
    BattleViewGaugeEntry *entry = data;
    CellActorPosition pos;
    int dx;

    if (entry->mon.side) {
        dx = 8;
    } else {
        dx = -8;
    }
    if (entry->nameActor != NULL) {
        CellActor_GetSurfacePosition(entry->nameActor, &pos, CELL_ACTOR_SURFACE_MAIN);
        pos.x += dx;
        CellActor_SetSurfacePosition(entry->nameActor, &pos, CELL_ACTOR_SURFACE_MAIN);
        CellActor_GetSurfacePosition(entry->hpBarActor, &pos, CELL_ACTOR_SURFACE_MAIN);
        pos.x += dx;
        CellActor_SetSurfacePosition(entry->hpBarActor, &pos, CELL_ACTOR_SURFACE_MAIN);
        CellActor_GetSurfacePosition(entry->statusActor, &pos, CELL_ACTOR_SURFACE_MAIN);
        pos.x += dx;
        CellActor_SetSurfacePosition(entry->statusActor, &pos, CELL_ACTOR_SURFACE_MAIN);
        if (!entry->mon.side) {
            CellActor_GetSurfacePosition(entry->hpNumberActor, &pos, CELL_ACTOR_SURFACE_MAIN);
            pos.x += dx;
            CellActor_SetSurfacePosition(entry->hpNumberActor, &pos, CELL_ACTOR_SURFACE_MAIN);
        }
    }
    if (entry->expActor != NULL) {
        CellActor_GetSurfacePosition(entry->expActor, &pos, CELL_ACTOR_SURFACE_MAIN);
        pos.x += dx;
        CellActor_SetSurfacePosition(entry->expActor, &pos, CELL_ACTOR_SURFACE_MAIN);
    }
    entry->mon.slideFrames--;
    if (entry->mon.slideFrames == 0) {
        GFL_TCBRemove(tcb);
        entry->mon.slideTask = NULL;
    }
}

static void BattleViewGauge_FlashTask(TCB *tcb, void *data) {
    BattleViewGaugeFlashTask *work = data;
    const u32 masks[8] = { 1 << 0, 1 << 1, 1 << 0, 1 << 1, 1 << 2, 1 << 3, 1 << 4, 1 << 5 };
    int i;

    switch (work->seq) {
    case FLASH_SEQUENCE_WAIT_DAMAGE:
        work->paletteMask = 0;
        for (i = 0; i < 8; i++) {
            if (work->gauge->entries[i].mon.hpMoving && work->gauge->entries[i].mon.hpDelta > 0) {
                work->paletteMask |= masks[i];
            }
        }
        if (work->paletteMask != 0) {
            PaletteFade_StartFade(BattleViewEffect_GetPaletteFade(), 1 << PALFADE_BUFFER_MAIN_OBJ, work->paletteMask, 0,
                                  0, 8, 0x10, BattleViewEffect_GetTCBManager());
            work->seq = FLASH_SEQUENCE_FADE_IN;
        }
        break;
    case FLASH_SEQUENCE_FADE_IN:
        if (PaletteFade_GetActiveMask(BattleViewEffect_GetPaletteFade()) == 0) {
            PaletteFade_StartFade(BattleViewEffect_GetPaletteFade(), 1 << PALFADE_BUFFER_MAIN_OBJ, work->paletteMask, 0,
                                  8, 0, 0x10, BattleViewEffect_GetTCBManager());
            work->seq = FLASH_SEQUENCE_FADE_OUT;
        }
        break;
    case FLASH_SEQUENCE_FADE_OUT:
        if (PaletteFade_GetActiveMask(BattleViewEffect_GetPaletteFade()) == 0) {
            if (++work->count == 3) {
                work->count = 0;
                work->seq = FLASH_SEQUENCE_WAIT_HP;
            } else {
                work->seq = FLASH_SEQUENCE_WAIT_DAMAGE;
            }
        }
        break;
    case FLASH_SEQUENCE_WAIT_HP:
        for (i = 0; i < 8; i++) {
            if (work->gauge->entries[i].mon.hpMoving) {
                break;
            }
        }
        if (i == 8) {
            work->seq = FLASH_SEQUENCE_WAIT_DAMAGE;
        }
        break;
    }
}

static void BattleViewGauge_PauseBgm(BOOL paused) {
    if (GflNet_IsWifiGameKind() != TRUE) {
        GFL_SoundBGMSetPaused(paused);
    }
}

static u32 BattleViewGauge_CalculationFill(u32 value, u32 max, u32 width) {
    u32 fill = value * width / max;

    if (fill == 0 && value != 0) {
        fill = 1;
    }
    return fill;
}

static void BattleViewGauge_ShowHpParts(BattleViewGauge *gauge, int index, BOOL visible) {
    if ((gauge->entries[index].mon.type == BTL_STYLE_TRIPLE || gauge->entries[index].mon.type == BTL_STYLE_ROTATION) &&
        visible == TRUE && !(index & 1)) {
        if (gauge->entries[index].hpNumberActor != NULL) {
            CellActor_SetVisible(gauge->entries[index].hpNumberActor, gauge->showNumbers);
            CellActor_SetVisible(gauge->entries[index].hpBarActor, !gauge->showNumbers);
        }
    } else if (gauge->entries[index].hpNumberActor != NULL) {
        CellActor_SetVisible(gauge->entries[index].hpNumberActor, visible);
        CellActor_SetVisible(gauge->entries[index].hpBarActor, visible);
    }
}
