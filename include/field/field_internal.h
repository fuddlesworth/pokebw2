#ifndef POKEBW2_FIELD_FIELD_INTERNAL_H
#define POKEBW2_FIELD_FIELD_INTERNAL_H

#include "field/camera/camera_scene_area.h"
#include "field/map/map.h"
#include "field/map/map_controller.h"
#include "field/map/map_g3d_mapper.h"
#include "field/map/map_palace_system.h"
#include "gfl/g3d/g3d_billboard.h"
#include "system/zone/zone_data.h"

// The gimmick work of Field_AllocGimmickWorkBlock, password FIELD_GIMMICK_PASSWORD_NONE for none
#define FIELD_GIMMICK_PASSWORD_NONE 0xffffffff
typedef struct {
    u32 password;
    void *work;
} FieldGimmickWorkBlock;

// Layout from swan
struct Field {
    u16 heapId;
    u16 pad02;
    GameSystem *gameSystem;
    GameData *gameData;
    AreaData *areaData;
    FieldCamera *cameraSystem;
    FieldLight *lightSystem;
    FieldFog *fog;
    FieldFogControl *fogControl;
    FieldWeather *weatherSystem;
    FieldSubscreen *subscreen;
    FieldMessageBG *messageBGSystem;
    MoneyWindow *moneyWindow;
    PlaceName *placeName;
    FieldFunfestMissionInfo *funfestMissionInfo;
    FunfestGimmick *funfestGimmick;
    FieldExpObjSystem *expObjSystem;
    MMSystem *actorSystem;
    NoGridMapper *noGridMapper;
    FieldSceneArea *sceneArea;
    FieldSceneAreaLoader *sceneAreaLoader;
    FieldG3DMapper *g3DMapper;
    u32 unk54;
    FieldG3DMapperConfig mapperConfig;
    FieldPlayer *player;
    EncounterSystem *encounterSystem;
    FieldEffects *fieldEffects;
    UnionEffect *unionEffect;
    FieldPalaceSystem *palaceSystem;
    FieldColorPostFX colorPostFX;
    FieldSkillMapEffect *skillMapEffect;
    G3DCamera *g3dCamera;
    G3DLight *g3dLights;
    TCB *asyncActorMatLoadTCB;
    BillboardActorSystem *actorBillboardActor;
    BillboardActorSystem *effectBillboardActor;
    BillboardActorSystem *wildEffectBillboardActor;
    FieldAsyncProcManager *asyncProcManager;
    // 1 when the map is loaded, 2 when closing
    u32 routineState;
    u32 routineID;
    u8 subroutinePhase;
    u8 routineAlternator;
    u16 padDA;
    u32 framesSinceStart;
    u16 zoneId;
    u16 padE2;
    ZoneSpawnInfo playerZoneState;
    VecFx32 *playerPositionPtr;
    VecFx32 playerPosition;
    fx32 actorYOffset;
    fx32 objectProjectionMatrixOffset;
    const FieldMapControlVTable *controlVTable;
    // The vtable's kind's controller: a FieldMapControlGrid, FieldMapControlNoGrid or FieldMapControlHybrid
    void *controller;
    TCBManager *tcbManager;
    void *tcbManagerHeap;
    FieldGimmickWorkBlock gimmickWork;
    FieldParticle *particleSystem;
    Field3DCutin *g3dCutin;
    DayCare *dayCare;
    u32 renderMode;
    FieldG3DObjSystem *g3DObjSystem;
    FieldTaskManager *taskManager;
    BOOL fadeFlag;
    EncounterEffect *encounterEffect;
    BOOL effectRunningFlag;
    BOOL seasonBannerOverdrawFlag;
    // The face-up of the scenes with N (fld_faceup.c)
    FaceUpWork *nDemoData;
    FieldDisplayControl *displayControl;
    CasteliaRush *casteliaRush;
    FieldLensFlare *lensFlare;
};

UnionEffect *Field_GetUnionEffect(Field *field);
void Field_InitCommonWork(FieldGimmickWorkBlock *block);

// The memory of the field's heap 0x89, in overlay 36's .bss (which file defines it isn't known yet)
extern u8 g_FieldHeapMemory[0x10000];

#endif // POKEBW2_FIELD_FIELD_INTERNAL_H
