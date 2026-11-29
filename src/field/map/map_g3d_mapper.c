// The ROM names this file field_g3d_mapper.c.
#include "types.h"
#include "field/join_avenue/join_avenue_map_create.h"
#include "field/map/map.h"
#include "field/map/map_attribute.h"
#include "field/map/map_build_model.h"
#include "field/map/map_g3d_map.h"
#include "field/map/map_g3d_mapper.h"
#include "field/map/map_ground_anim.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nitro/os.h"

// clang-format off
const FieldChunkVTable FIELD_CHUNK_VTABLES[5] = {
    // "WB", "GC", "NG" and "RD" read as little-endian 16-bit numbers
    {0x4257, FieldChunkAccessor_WB_Update, FieldChunkAccessor_WB_GetTerrain, FieldChunkAccessor_WB_GetTerrain},
    {0x4347, FieldChunkAccessor_GC_Update, FieldChunkAccessor_GC_GetTerrain, FieldChunkAccessor_GC_GetTerrainBaseLayer},
    {0x474e, FieldChunkAccessor_NG_Update, FieldChunkAccessor_NG_GetTerrain, FieldChunkAccessor_NG_GetTerrain},
    {0x4452, FieldChunkAccessor_RD_Update, FieldChunkAccessor_RD_GetTerrain, FieldChunkAccessor_RD_GetTerrain},
    {0xffffffff, FieldChunkAccessor_GC_Update, FieldChunkAccessor_GC_GetTerrain, FieldChunkAccessor_GC_GetTerrain},
};

// clang-format on

// The terrain animations of the next mapper that FieldG3DMapper_CreateTerrainAnimator makes
FieldTerrainAnimatorSetup GND_ANIM_WORK = { 0, 0, 0, 0x44, 0, 0x45, 0 };

FieldG3DMapper *FieldG3DMapper_Create(HeapID heapId, u16 season) {
    FieldG3DMapper *mapper = GFL_HeapAllocate(heapId, sizeof(FieldG3DMapper), TRUE, "field_g3d_mapper.c", 0x100);

    mapper->heapId = heapId;
    VEC_Set(&mapper->playerPosition, 0, 0, 0);
    mapper->matrixWidth = 0;
    mapper->matrixHeight = 0;
    mapper->chunkIdCount = 0;
    mapper->chunkDataIds = NULL;
    mapper->chunkSpan = 0;
    mapper->layerHeight = 0;
    mapper->locatorGenType = FIELD_G3D_MAPPER_LOCATORS_AROUND;
    mapper->chunkArcId = 0xffffffff;
    mapper->phase1MaxChunkCount = 0;
    mapper->terrainAnimator = NULL;
    mapper->propSystem = FieldPropSystem_Create(mapper->heapId, mapper, season);
    mapper->blackCityWhiteForest = FieldBlackCityWhiteForest_Create(heapId);
    mapper->joinAvenueMap = JoinAvenueMapCreate_Create(heapId);
    mapper->heightEx = HeightEx_CreateTable(0x10, heapId);
    return mapper;
}

void FieldG3DMapper_Free(FieldG3DMapper *mapper) {
    HeightEx_FreeTable(mapper->heightEx);
    FieldG3DMapper_FreeMap(mapper);
    JoinAvenueMapCreate_Free(mapper->joinAvenueMap);
    FieldBlackCityWhiteForest_Free(mapper->blackCityWhiteForest);
    if (mapper->propSystem != NULL) {
        FieldPropSystem_Free(mapper->propSystem);
        mapper->propSystem = NULL;
    }
    GFL_HeapFree(mapper);
}

void FieldG3DMapper_UpdateSync(FieldG3DMapper *mapper) {
    int i;

    if (mapper->chunkDataIds == NULL) {
        return;
    }
    for (i = 0; i < mapper->chunkCapacity; i++) {
        FieldChunkLocator_Disable(&mapper->chunkLocators[i]);
    }
    switch (mapper->locatorGenType) {
    case FIELD_G3D_MAPPER_LOCATORS_ALL:
        FieldG3DMapper_GenLocators0(mapper, &mapper->playerPosition, mapper->chunkLocators);
        break;
    case FIELD_G3D_MAPPER_LOCATORS_AROUND:
    default:
        FieldG3DMapper_GenLocators1(mapper, &mapper->playerPosition, mapper->chunkLocators);
        break;
    case FIELD_G3D_MAPPER_LOCATORS_WRAP:
        FieldG3DMapper_GenLocators2(mapper, &mapper->playerPosition, mapper->chunkLocators);
        break;
    case FIELD_G3D_MAPPER_LOCATORS_LAYERS:
        FieldG3DMapper_GenLocators3(mapper, &mapper->playerPosition, mapper->chunkLocators);
        break;
    }
    FieldG3DMapper_UpdateChunkLoad(mapper, mapper->chunkLocators);
    for (i = 0; i < mapper->chunkCapacity; i++) {
        FieldChunk_LoadFullSync(mapper->chunkHandles[i].chunk);
    }
    {
        fx32 x = FX_Div(mapper->playerPosition.x, mapper->chunkSpan);
        fx32 z = FX_Div(mapper->playerPosition.z, mapper->chunkSpan);

        mapper->chunkIdOfPlayer = (x >> FX32_SHIFT) + (z >> FX32_SHIFT) * mapper->matrixWidth;
    }
}

BOOL FieldG3DMapper_Update(FieldG3DMapper *mapper) {
    int i;
    BOOL loading;

    if (mapper->chunkDataIds == NULL) {
        return FALSE;
    }
    for (i = 0; i < mapper->chunkCapacity; i++) {
        FieldChunkLocator_Disable(&mapper->chunkLocators[i]);
    }
    switch (mapper->locatorGenType) {
    case FIELD_G3D_MAPPER_LOCATORS_ALL:
        FieldG3DMapper_GenLocators0(mapper, &mapper->playerPosition, mapper->chunkLocators);
        break;
    case FIELD_G3D_MAPPER_LOCATORS_AROUND:
    default:
        FieldG3DMapper_GenLocators1(mapper, &mapper->playerPosition, mapper->chunkLocators);
        break;
    case FIELD_G3D_MAPPER_LOCATORS_WRAP:
        FieldG3DMapper_GenLocators2(mapper, &mapper->playerPosition, mapper->chunkLocators);
        break;
    case FIELD_G3D_MAPPER_LOCATORS_LAYERS:
        FieldG3DMapper_GenLocators3(mapper, &mapper->playerPosition, mapper->chunkLocators);
        break;
    }
    FieldG3DMapper_UpdateChunkLoad(mapper, mapper->chunkLocators);
    loading = FALSE;
    FieldG3DMapper_ResetDrawCalculationState(mapper);
    for (i = 0; i < mapper->chunkCapacity; i++) {
        FieldChunkLoader *loader;

        FieldChunk_GetLoaderHandle(mapper->chunkHandles[i].chunk, &loader);
        if (loader->state == FIELD_CHUNK_LOAD_START) {
            loading = TRUE;
        }
        FieldChunk_CallLoaderUpdate(mapper->chunkHandles[i].chunk);
        FieldG3DMapper_AddDrawableChunk(mapper, mapper->chunkHandles[i].chunk, i);
    }
    FieldG3DMapper_CalculationRenderPassSplit(mapper);
    {
        fx32 x = FX_Div(mapper->playerPosition.x, mapper->chunkSpan);
        fx32 z = FX_Div(mapper->playerPosition.z, mapper->chunkSpan);

        mapper->chunkIdOfPlayer = (x >> FX32_SHIFT) + (z >> FX32_SHIFT) * mapper->matrixWidth;
    }
    FieldPropSystem_Update(mapper->propSystem);
    if (mapper->terrainAnimator != NULL) {
        FieldTerrainAnimator_Update(mapper->terrainAnimator);
    }
    return loading;
}

void FieldG3DMapper_CallAllLoaderUpdate(FieldG3DMapper *mapper) {
    int i;

    if (mapper->chunkDataIds != NULL) {
        for (i = 0; i < mapper->chunkCapacity; i++) {
            FieldChunk_CallLoaderUpdate(mapper->chunkHandles[i].chunk);
        }
        FieldG3DMapper_StampFrame(mapper);
    }
}

void FieldG3D_RenderFieldMap(FieldG3DMapper *mapper, G3DCamera *camera, u32 pass) {
    VecFx32 savedPosition;
    VecFx32 pos;
    u32 index;
    int i;
    BOOL drawn;

    if (pass == FIELD_G3D_RENDER_PHASE_1 && mapper->phase1MaxChunkCount == 0) {
        return;
    }
    for (i = 0; i < mapper->chunkCapacity; i++) {
        if (FieldG3DMapper_CheckChunkDraw(mapper, i, pass, &index)) {
            FieldChunk_GetWorldPosition(mapper->chunkHandles[index].chunk, &savedPosition);
            pos.x = savedPosition.x + mapper->chunkBasePosition.x;
            pos.y = savedPosition.y + mapper->chunkBasePosition.y;
            pos.z = savedPosition.z + mapper->chunkBasePosition.z;
            FieldChunk_SetWorldPosition(mapper->chunkHandles[index].chunk, &pos);
            drawn = FieldChunk_Draw(mapper->chunkHandles[index].chunk, camera);
            FieldChunk_SetWorldPosition(mapper->chunkHandles[index].chunk, &savedPosition);
            if (drawn && mapper->nowDrawnCount < mapper->chunkCapacity) {
                mapper->nowDrawnCount++;
            }
        }
    }
    if (pass == FIELD_G3D_RENDER_PHASE_2) {
        FieldPropSystem_DrawAllHandles(mapper->propSystem);
    }
}

HeightExList *FieldG3DMapper_GetHeightEx(FieldG3DMapper *mapper) {
    return mapper->heightEx;
}

void FieldG3DMapper_CreateMap(FieldG3DMapper *mapper, const FieldG3DMapperConfig *config,
                              FieldColorPostFX *colorPostFx) {
    FieldChunkConfig chunkConfig;
    int i;
    FieldChunk *chunk;

    mapper->chunkSpan = config->chunkSpan;
    mapper->layerHeight = config->layerHeight;
    mapper->chunkArcId = config->chunkArcId;
    mapper->matrixWidth = config->matrixWidth;
    mapper->matrixHeight = config->matrixHeight;
    mapper->chunkIdCount = config->chunkIdCount;
    mapper->locatorGenType = config->locatorGenType;
    mapper->chunkDataIds = config->chunkDataIds;
    mapper->chunkLoadDiameterX = config->chunkLoadDiameterX;
    mapper->chunkLoadDiameterZ = config->chunkLoadDiameterZ;
    mapper->chunkCapacity = config->chunkLoadDiameterX * config->chunkLoadDiameterZ;
    mapper->phase1MaxChunkCount = config->renderPhase1MaxChunkCount;
    mapper->lastDrawnCount = mapper->chunkCapacity;
    mapper->nowDrawnCount = mapper->chunkCapacity;
    switch (config->locatorGenType) {
    case FIELD_G3D_MAPPER_LOCATORS_ALL:
        if (config->chunkIdCount > mapper->chunkCapacity) {
            mapper->locatorGenType = FIELD_G3D_MAPPER_LOCATORS_AROUND;
        }
        break;
    case FIELD_G3D_MAPPER_LOCATORS_LAYERS:
        if (mapper->matrixWidth * mapper->matrixHeight > mapper->chunkCapacity / 2) {
            mapper->locatorGenType = FIELD_G3D_MAPPER_LOCATORS_AROUND;
        }
        break;
    }
    mapper->isSharedTexResource = config->isSharedTexResource;
    FieldG3DMapper_LoadMapTextures(mapper, config, colorPostFx);
    mapper->terrainAnimator = FieldG3DMapper_CreateTerrainAnimator(mapper->chunkCapacity, mapper->mapTextures,
                                                                   &config->terrainAnimInfo, mapper->heapId);
    chunkConfig.bufferSize = config->chunkBufferSize;
    chunkConfig.textureVRAMSize = 0;
    chunkConfig.vtable = FIELD_CHUNK_VTABLES;
    chunkConfig.context = NULL;
    chunkConfig.streamerBufSize = 0x800;
    chunkConfig.propCapacity1 = 0x20;
    chunkConfig.propCapacity2 = 0;
    chunkConfig.unkA8 = 0x1000000;
    chunkConfig.unkAC = 0x400000;
    mapper->chunkHandles = GFL_HeapAllocate(mapper->heapId, mapper->chunkCapacity * sizeof(FieldChunkHandle), TRUE,
                                            "field_g3d_mapper.c", 0x313);
    mapper->chunkLocators = GFL_HeapAllocate(mapper->heapId, mapper->chunkCapacity * sizeof(FieldChunkLocator), TRUE,
                                             "field_g3d_mapper.c", 0x314);
    mapper->drawnChunkIndices =
        GFL_HeapAllocate(mapper->heapId, mapper->chunkCapacity, TRUE, "field_g3d_mapper.c", 0x315);
    for (i = 0; i < mapper->chunkCapacity; i++) {
        FieldChunkLocator_Disable(&mapper->chunkHandles[i].locator);
        FieldChunkContext_Init(&mapper->chunkHandles[i].context, mapper, i, mapper->heapId);
        chunkConfig.context = &mapper->chunkHandles[i].context;
        chunk = FieldChunk_Create(&chunkConfig, mapper->heapId);
        mapper->chunkHandles[i].chunk = chunk;
        FieldChunk_BindArc(chunk, mapper->chunkArcId, mapper->heapId);
        if (mapper->mapTextures != NULL) {
            FieldChunk_BindMapTextures(chunk, mapper->mapTextures);
        }
        FieldChunk_BindPropResourceInstanceBank(chunk, FieldPropSystem_GetResourceBank(mapper->propSystem));
    }
}

void FieldG3DMapper_FreeMap(FieldG3DMapper *mapper) {
    int i;

    if (mapper->chunkHandles != NULL) {
        for (i = 0; i < mapper->chunkCapacity; i++) {
            FieldChunk_UnbindPropResourceInstanceBank(mapper->chunkHandles[i].chunk);
            FieldChunk_UnbindMapTextures(mapper->chunkHandles[i].chunk);
            FieldChunk_UnbindArc(mapper->chunkHandles[i].chunk);
            FieldChunk_Free(mapper->chunkHandles[i].chunk);
            FieldChunkContext_FreeAnimator(&mapper->chunkHandles[i].context);
        }
        GFL_HeapFree(mapper->chunkHandles);
        GFL_HeapFree(mapper->chunkLocators);
        GFL_HeapFree(mapper->drawnChunkIndices);
        mapper->chunkLocators = NULL;
        mapper->chunkHandles = NULL;
        mapper->drawnChunkIndices = NULL;
        mapper->chunkCapacity = 0;
    }
    if (mapper->terrainAnimator != NULL) {
        FieldTerrainAnimator_Free(mapper->terrainAnimator);
        mapper->terrainAnimator = NULL;
    }
    FieldG3DMapper_FreeMapTextures(mapper);
}

void FieldG3DMapper_LoadMapTextures(FieldG3DMapper *mapper, const FieldG3DMapperConfig *config,
                                    FieldColorPostFX *colorPostFx) {
    switch (config->isSharedTexResource) {
    case TRUE: {
        const FieldG3DMapperTextureFile *textures = &config->textures;

        mapper->mapTextures = GFL_G3DSystemReadArcSystemResource(textures->arcId, textures->fileId);
        if (colorPostFx != NULL) {
            FieldColorPostFX_Apply(colorPostFx, mapper->mapTextures);
        }
        GFL_G3DResourceUploadAndReleaseTexData(mapper->mapTextures);
        break;
    }
    case FALSE:
        mapper->mapTextures = NULL;
        break;
    }
}

void FieldG3DMapper_FreeMapTextures(FieldG3DMapper *mapper) {
    if (mapper->mapTextures != NULL) {
        GFL_G3DResourceFreeTexData(mapper->mapTextures);
        GFL_G3DResourceFree(mapper->mapTextures);
        mapper->mapTextures = NULL;
    }
}

void FieldG3DMapper_SetPlayerPosition(FieldG3DMapper *mapper, const VecFx32 *position) {
    VEC_Set(&mapper->playerPosition, position->x, position->y, position->z);
}

// The chunk handle that the player is in
u32 FieldG3DMapper_GetBasePositionChunkHandleIdx(FieldG3DMapper *mapper) {
    u32 i;
    VecFx32 pos;

    for (i = 0; i < mapper->chunkCapacity; i++) {
        if (FieldChunk_IsActive(mapper->chunkHandles[i].chunk)) {
            fx32 half;
            fx32 minX;
            fx32 maxX;
            fx32 minZ;
            fx32 maxZ;

            FieldChunk_GetWorldPosition(mapper->chunkHandles[i].chunk, &pos);
            half = mapper->chunkSpan / 2;
            minX = pos.x - half;
            minZ = pos.z - half;
            maxX = pos.x + half;
            maxZ = pos.z + half;
            if (mapper->playerPosition.x >= minX && mapper->playerPosition.x < maxX &&
                mapper->playerPosition.z >= minZ && mapper->playerPosition.z < maxZ) {
                return i;
            }
        }
    }
    return 0;
}

// Every chunk of the matrix, in layers
void FieldG3DMapper_GenLocators0(FieldG3DMapper *mapper, const VecFx32 *playerPosition, FieldChunkLocator *locators) {
    u32 layers;
    u32 matrixSize;
    fx32 halfSpan;
    u32 layer;
    fx32 y;
    fx32 layerHeight;
    fx32 span;
    u32 chunkId;
    s32 i;
    FieldChunkLocator *locator;

    matrixSize = mapper->matrixWidth * mapper->matrixHeight;
    layers = mapper->chunkIdCount / matrixSize;
    if (mapper->chunkIdCount % matrixSize != 0) {
        layers++;
    }
    span = mapper->chunkSpan;
    halfSpan = FX_Div(mapper->chunkSpan, FX32_CONST(2));
    chunkId = 0;
    layerHeight = mapper->layerHeight;
    for (layer = 0; layer < layers; layer++) {
        for (i = 0; i < matrixSize; i++, chunkId++) {
            s32 x = i % mapper->matrixWidth;
            s32 z = i / mapper->matrixWidth;

            y = FX_Mul(layer << FX32_SHIFT, layerHeight);
            if (chunkId >= mapper->chunkIdCount) {
                chunkId = FIELD_CHUNK_ID_NONE;
            }
            locator = &locators[chunkId];
            FieldChunkLocator_SetChunkID(locator, chunkId);
            FieldChunkLocator_SetPosition(locator, halfSpan + FX_Mul(x << FX32_SHIFT, span), y,
                                          halfSpan + FX_Mul(z << FX32_SHIFT, span));
        }
    }
}

// The chunks around the player, within the matrix
void FieldG3DMapper_GenLocators1(FieldG3DMapper *mapper, const VecFx32 *playerPosition, FieldChunkLocator *locators) {
    s32 z;
    s32 height;
    s32 width;
    fx32 span;
    fx32 halfSpan;
    s32 startX;
    s32 startZ;
    s32 x;

    width = mapper->matrixWidth;
    height = mapper->matrixHeight;
    span = mapper->chunkSpan;
    halfSpan = FX_Div(mapper->chunkSpan, FX32_CONST(2));
    if (mapper->chunkLoadDiameterX % 2 == 0) {
        startX = FieldG3DMapper_GetWindowStartEven(mapper->chunkLoadDiameterX, span, playerPosition->x);
    } else {
        startX = FieldG3DMapper_GetWindowStartOdd(mapper->chunkLoadDiameterX, span, playerPosition->x);
    }
    if (mapper->chunkLoadDiameterZ % 2 == 0) {
        startZ = FieldG3DMapper_GetWindowStartEven(mapper->chunkLoadDiameterZ, span, playerPosition->z);
    } else {
        startZ = FieldG3DMapper_GetWindowStartOdd(mapper->chunkLoadDiameterZ, span, playerPosition->z);
    }
    for (z = 0; z < mapper->chunkLoadDiameterZ; z++) {
        s32 chunkZ = startZ + z;

        if (chunkZ < 0 || chunkZ >= height) {
            continue;
        }
        for (x = 0; x < mapper->chunkLoadDiameterX; x++) {
            s32 chunkX = startX + x;
            FieldChunkLocator *locator;

            if (chunkX < 0 || chunkX >= width) {
                continue;
            }
            locator = &locators[x + z * mapper->chunkLoadDiameterX];
            FieldChunkLocator_SetChunkID(locator, chunkX + chunkZ * width);
            FieldChunkLocator_SetPosition(locator, halfSpan + FX_Mul(chunkX << FX32_SHIFT, span), 0,
                                          halfSpan + FX_Mul(chunkZ << FX32_SHIFT, span));
        }
    }
}

// The chunks around the player, wrapping around the matrix
void FieldG3DMapper_GenLocators2(FieldG3DMapper *mapper, const VecFx32 *playerPosition, FieldChunkLocator *locators) {
    s32 z;
    s32 x;
    s32 startX;
    s32 startZ;
    s32 chunkX;
    s32 chunkZ;
    s32 height;
    u16 width;
    fx32 span;
    fx32 halfSpan;
    s32 wrappedZ;
    s32 wrappedX;
    FieldChunkLocator *locator;
    fx32 posZ;

    width = mapper->matrixWidth;
    height = mapper->matrixHeight;
    span = mapper->chunkSpan;
    halfSpan = FX_Div(mapper->chunkSpan, FX32_CONST(2));
    startX = FieldG3DMapper_CalculationChunkLoadAreaStart(mapper->chunkLoadDiameterX, span, playerPosition->x);
    startZ = FieldG3DMapper_CalculationChunkLoadAreaStart(mapper->chunkLoadDiameterZ, span, playerPosition->z);
    for (z = 0; z < mapper->chunkLoadDiameterZ; z++) {
        chunkZ = startZ + z;
        wrappedZ = chunkZ % height;
        if (wrappedZ < 0) {
            wrappedZ += height;
        }
        for (x = 0; x < mapper->chunkLoadDiameterX; x++) {
            posZ = FX_Mul(chunkZ << FX32_SHIFT, span);
            chunkX = startX + x;
            wrappedX = chunkX % width;
            if (wrappedX < 0) {
                wrappedX += width;
            }
            locator = &locators[x + z * mapper->chunkLoadDiameterX];
            FieldChunkLocator_SetChunkID(locator, wrappedX + wrappedZ * width);
            FieldChunkLocator_SetPosition(locator, halfSpan + FX_Mul(chunkX << FX32_SHIFT, span), 0, halfSpan + posZ);
        }
    }
}

// The player's layer of the matrix and the nearer of the layers above and below it
void FieldG3DMapper_GenLocators3(FieldG3DMapper *mapper, const VecFx32 *playerPosition, FieldChunkLocator *locators) {
    u32 layer;
    u32 chunksPerLayer;
    fx32 layerHeight;
    fx32 halfSpan;
    u16 width;
    fx32 span;
    s32 adjacentLayerOffset;
    u32 chunkId;
    u32 locatorIndex;
    s32 chunkIndex;
    fx32 layerY;
    int chunkX;
    int chunkZ;

    width = mapper->matrixWidth;
    chunksPerLayer = width * mapper->matrixHeight;
    span = mapper->chunkSpan;
    halfSpan = FX_Div(mapper->chunkSpan, FX32_CONST(2));
    layerHeight = mapper->layerHeight;
    layer = FX_Div(playerPosition->y, layerHeight) >> FX32_SHIFT;
    if (playerPosition->y - layer * layerHeight > layerHeight / 2) {
        adjacentLayerOffset = 1;
    } else {
        adjacentLayerOffset = -1;
    }
    locatorIndex = 0;
    for (chunkIndex = 0; chunkIndex < chunksPerLayer; chunkIndex++, locatorIndex++) {
        layerY = FX_Mul(layer << FX32_SHIFT, layerHeight);
        chunkX = chunkIndex % mapper->matrixWidth;
        chunkZ = chunkIndex / mapper->matrixWidth;
        chunkId = layer * chunksPerLayer + chunkZ * width + chunkX;
        if (chunkId >= mapper->chunkIdCount) {
            chunkId = FIELD_CHUNK_ID_NONE;
        }
        FieldChunkLocator_SetChunkID(&locators[locatorIndex], chunkId);
        FieldChunkLocator_SetPosition(&locators[locatorIndex], halfSpan + FX_Mul(chunkX << FX32_SHIFT, span), layerY,
                                      halfSpan + FX_Mul(chunkZ << FX32_SHIFT, span));
    }
    for (chunkIndex = 0; chunkIndex < chunksPerLayer; chunkIndex++, locatorIndex++) {
        layerY = FX_Mul((layer + adjacentLayerOffset) << FX32_SHIFT, layerHeight);
        chunkX = chunkIndex % mapper->matrixWidth;
        chunkZ = chunkIndex / mapper->matrixWidth;
        chunkId = (layer + adjacentLayerOffset) * chunksPerLayer + chunkZ * width + chunkX;
        if (chunkId >= mapper->chunkIdCount) {
            chunkId = FIELD_CHUNK_ID_NONE;
        }
        FieldChunkLocator_SetChunkID(&locators[locatorIndex], chunkId);
        FieldChunkLocator_SetPosition(&locators[locatorIndex], halfSpan + FX_Mul(chunkX << FX32_SHIFT, span), layerY,
                                      halfSpan + FX_Mul(chunkZ << FX32_SHIFT, span));
    }
}

// Keeps the loaded chunks that are still wanted, moved to their new places, frees the others, and loads the new ones
// into them. TRUE if a chunk was loaded
BOOL FieldG3DMapper_UpdateChunkLoad(FieldG3DMapper *mapper, FieldChunkLocator *locators) {
    VecFx32 pos;
    VecFx32 newPosition;
    BOOL placed;
    BOOL found;
    BOOL loaded;
    BOOL result = FALSE;
    u32 chunkId;
    u32 dataId;
    int i;
    int j;

    for (i = 0; i < mapper->chunkCapacity; i++) {
        if (FieldChunkLocator_IsActive(&mapper->chunkHandles[i].locator)) {
            found = FALSE;
            chunkId = FieldChunkLocator_GetChunkID(&mapper->chunkHandles[i].locator);
            for (j = 0; j < mapper->chunkCapacity; j++) {
                if (chunkId == FieldChunkLocator_GetChunkID(&locators[j]) && !found) {
                    FieldChunkLocator_GetPosition(&locators[j], &pos);
                    FieldChunk_SetWorldPosition(mapper->chunkHandles[i].chunk, &pos);
                    FieldChunkLocator_Disable(&locators[j]);
                    found = TRUE;
                }
            }
            if (!found) {
                FieldChunkLocator_Disable(&mapper->chunkHandles[i].locator);
                FieldChunk_SetActive(mapper->chunkHandles[i].chunk, FALSE);
                FieldPropSystem_UnlinkChunk(mapper->propSystem, mapper->chunkHandles[i].chunk);
                FieldG3DMapper_ReleaseGroundAnimSlot(&mapper->chunkHandles[i].context);
                FieldChunk_Disable(mapper->chunkHandles[i].chunk);
            }
        }
    }
    loaded = FALSE;
    for (i = 0; i < mapper->chunkCapacity; i++) {
        if (FieldChunkLocator_IsActive(&locators[i])) {
            placed = FALSE;
            for (j = 0; j < mapper->chunkCapacity; j++) {
                if (!FieldChunkLocator_IsActive(&mapper->chunkHandles[j].locator) && !placed) {
                    dataId = mapper->chunkDataIds[FieldChunkLocator_GetChunkID(&locators[i])];
                    FieldChunkLocator_GetPosition(&locators[i], &newPosition);
                    if (dataId != FIELD_CHUNK_DATA_NONE) {
                        FieldChunk_ChangeDataID(mapper->chunkHandles[j].chunk, dataId);
                        FieldChunk_SetWorldPosition(mapper->chunkHandles[j].chunk, &newPosition);
                        FieldChunk_SetActive(mapper->chunkHandles[j].chunk, TRUE);
                    }
                    mapper->chunkHandles[j].locator = locators[i];
                    placed = TRUE;
                    loaded = TRUE;
                }
            }
        }
    }
    if (loaded == TRUE) {
        result = TRUE;
    }
    return result;
}

s32 FieldG3DMapper_GetWindowStartEven(u32 diameter, fx32 chunkSpan, fx32 pos) {
    s32 start = -(diameter / 2 - 1);
    s32 chunk = pos / chunkSpan;

    if (pos % chunkSpan < FX_Div(chunkSpan, FX32_CONST(2))) {
        start += chunk - 1;
    } else {
        start += chunk;
    }
    return start;
}

s32 FieldG3DMapper_GetWindowStartOdd(u32 diameter, fx32 chunkSpan, fx32 pos) {
    s32 start = -(diameter / 2);

    start += pos / chunkSpan;
    return start;
}

s32 FieldG3DMapper_CalculationChunkLoadAreaStart(u32 diameter, fx32 chunkSpan, fx32 pos) {
    s32 start = (FX_Div(pos, chunkSpan) >> FX32_SHIFT) - diameter / 2;

    if (!(diameter & 1)) {
        fx32 remainder = FX_ModS32(pos, chunkSpan);

        if (FX_Div(chunkSpan, FX32_CONST(2)) < remainder) {
            start++;
        }
    }
    return start;
}

void ClearMapTerrainBuf(MapTerrainBuf *terrain) {
    terrain->normal.x = 0;
    terrain->normal.y = 0;
    terrain->normal.z = 0;
    terrain->tileType = 0;
    terrain->height = 0;
}

void ClearMapTerrainSamplerOutput(FieldG3DMapperTerrain *output) {
    int i;

    for (i = 0; i < FIELD_G3D_MAPPER_LAYER_MAX; i++) {
        ClearMapTerrainBuf(&output->layers[i]);
    }
    output->layerCount = 0;
}

// The terrain layers of every chunk at the position
BOOL FieldG3DMapper_GetTerrainAll(FieldG3DMapper *mapper, const VecFx32 *position, FieldG3DMapperTerrain *output) {
    MapTerrainSamplerOutput chunkTerrain;
    VecFx32 chunkPosition;
    fx32 half;
    int i;
    u32 count;

    if (mapper->chunkDataIds == NULL) {
        return FALSE;
    }
    ClearMapTerrainSamplerOutput(output);
    count = 0;
    half = mapper->chunkSpan >> 1;
    for (i = 0; i < mapper->chunkCapacity; i++) {
        if (FieldChunk_IsActive(mapper->chunkHandles[i].chunk) == TRUE) {
            fx32 minX;
            fx32 maxX;
            fx32 minZ;
            fx32 maxZ;

            FieldChunk_GetWorldPosition(mapper->chunkHandles[i].chunk, &chunkPosition);
            minZ = chunkPosition.z - half;
            maxX = chunkPosition.x + half;
            maxZ = chunkPosition.z + half;
            minX = chunkPosition.x - half;
            if (position->x >= minX && position->x < maxX && position->z >= minZ && position->z < maxZ) {
                FieldChunk_GetTerrain(&chunkTerrain, mapper->chunkHandles[i].chunk, position, mapper->chunkSpan);
                if (chunkTerrain.layerCount != 0) {
                    u32 j;

                    if (count + chunkTerrain.layerCount >= FIELD_G3D_MAPPER_LAYER_MAX) {
                        break;
                    }
                    for (j = 0; j < chunkTerrain.layerCount; j++) {
                        output->layers[count + j].normal = chunkTerrain.layers[j].normal;
                        output->layers[count + j].tileType = chunkTerrain.layers[j].tileType;
                        output->layers[count + j].height = chunkTerrain.layers[j].height;
                    }
                    count += chunkTerrain.layerCount;
                }
            }
        }
    }
    output->layerCount = count;
    FieldG3DMapper_AppendHeightExHits(mapper, position, output);
    if (output->layerCount != 0) {
        return TRUE;
    }
    return FALSE;
}

// The terrain layer nearest to the position's height
BOOL FieldG3DMapper_GetTerrain(FieldG3DMapper *mapper, const VecFx32 *position, MapTerrainBuf *terrain) {
    FieldG3DMapperTerrain all;
    int i;
    int nearest;
    fx32 nearestDistance;

    ClearMapTerrainBuf(terrain);
    if (!FieldG3DMapper_GetTerrainAll(mapper, position, &all)) {
        return FALSE;
    }
    if (all.layerCount == 1) {
        *terrain = all.layers[0];
        return TRUE;
    }
    nearest = 0;
    nearestDistance = 0xfff000;
    for (i = 0; i < all.layerCount; i++) {
        MapTerrainBuf *layer = &all.layers[i];

        if (MapTile_IsValid(layer->tileType)) {
            fx32 distance = layer->height - position->y;

            if (distance < 0) {
                distance = FX_Mul(distance, FX32_CONST(-1));
            }
            if (distance < nearestDistance) {
                nearest = i;
                nearestDistance = distance;
            }
        }
    }
    *terrain = all.layers[nearest];
    return TRUE;
}

BOOL FieldG3DMapper_GetChunkHandleTerrain(FieldG3DMapper *mapper, u32 index, const VecFx32 *position,
                                          MapTerrainBuf *terrain) {
    MapTerrainSamplerOutput chunkTerrain;

    FieldChunk_GetTerrainBaseLayer(&chunkTerrain, mapper->chunkHandles[index].chunk, position, mapper->chunkSpan);
    terrain->tileType = chunkTerrain.layers[0].tileType;
    terrain->height = chunkTerrain.layers[0].height;
    return TRUE;
}

BOOL FieldG3DMapper_CheckChunkHandleTerrainReady(FieldG3DMapper *mapper, u32 index) {
    if (mapper->chunkDataIds == NULL) {
        return FALSE;
    }
    if (FieldChunk_IsActive(mapper->chunkHandles[index].chunk) == FALSE) {
        return FALSE;
    }
    return FieldChunk_IsTerrainReady(mapper->chunkHandles[index].chunk);
}

BOOL FieldG3DMapper_IsPositionOutOfBounds(FieldG3DMapper *mapper, const VecFx32 *position) {
    fx32 maxX;
    fx32 maxZ;

    if (mapper->chunkDataIds == NULL) {
        return TRUE;
    }
    if (mapper->locatorGenType == FIELD_G3D_MAPPER_LOCATORS_WRAP) {
        return FALSE;
    }
    maxX = mapper->matrixWidth * mapper->chunkSpan;
    maxZ = mapper->matrixHeight * mapper->chunkSpan;
    if (position->x >= 0 && position->x < maxX && position->z >= 0 && position->z < maxZ) {
        return FALSE;
    }
    return TRUE;
}

void FieldG3DMapper_SetOriginOffset(FieldG3DMapper *mapper, const VecFx32 *position) {
    mapper->chunkBasePosition = *position;
}

void FieldG3DMapper_GetOriginOffset(FieldG3DMapper *mapper, VecFx32 *out) {
    *out = mapper->chunkBasePosition;
}

// Function name from swan.
FieldPropSystem *FieldG3DMapper_GetBMSystem(FieldG3DMapper *mapper) {
    return mapper->propSystem;
}

void FieldG3DMapper_SetupBlackCityWhiteForest(FieldG3DMapper *mapper, CityState *city, BOOL isOther) {
    FieldBlackCityWhiteForest_Setup(mapper->blackCityWhiteForest, city, isOther, mapper->heapId);
}

JoinAvenueMapCreateWork *FieldG3DMapper_GetJoinAvenueMap(FieldG3DMapper *mapper) {
    return mapper->joinAvenueMap;
}

FieldTerrainAnimator *FieldG3DMapper_CreateTerrainAnimator(u16 chunkCapacity, G3DResource *mapTextures,
                                                           const FieldTerrainAnimInfo *animInfo, u32 heapId) {
    GND_ANIM_WORK.chunkCapacity = chunkCapacity;
    if (animInfo->srtAnimId == FIELD_TERRAIN_ANIM_NONE) {
        GND_ANIM_WORK.hasSRT = FALSE;
    } else {
        GND_ANIM_WORK.hasSRT = TRUE;
        GND_ANIM_WORK.idSRT = animInfo->srtAnimId;
    }
    if (animInfo->patAnimId == FIELD_TERRAIN_ANIM_NONE) {
        GND_ANIM_WORK.hasPat = FALSE;
    } else {
        GND_ANIM_WORK.hasPat = TRUE;
        GND_ANIM_WORK.idPat = animInfo->patAnimId;
    }
    return FieldTerrainAnimator_Create(&GND_ANIM_WORK, mapTextures, heapId);
}

BOOL FieldChunkContext_HasAnimator(FieldChunkContext *context) {
    return FieldChunkContext_HasAnimatorCore(context);
}

FieldTerrainSRTAnimatorChunkState *FieldChunkContext_GetSRTAnimatorState(FieldChunkContext *context) {
    return FieldChunkContext_GetSRTAnimatorStateCore(context);
}

FieldPropSystem *FieldChunkContext_GetPropSystem(FieldChunkContext *context) {
    return context->propSystem;
}

JoinAvenueMapCreateWork *FieldChunkContext_GetJoinAvenueMap(FieldChunkContext *context) {
    return context->joinAvenueMap;
}

u32 FieldChunkContext_GetChunkIndex(FieldChunkContext *context) {
    return context->chunkIndex;
}

HeapID FieldChunkContext_GetHeapID(FieldChunkContext *context) {
    return context->heapId;
}

void FieldChunkContext_Init(FieldChunkContext *context, FieldG3DMapper *mapper, u32 chunkIndex, HeapID heapId) {
    context->srtAnimatorState = FieldTerrainAnimator_GetChunkState(mapper->terrainAnimator, chunkIndex);
    context->propSystem = mapper->propSystem;
    context->blackCityWhiteForest = mapper->blackCityWhiteForest;
    context->joinAvenueMap = mapper->joinAvenueMap;
    context->chunkIndex = chunkIndex;
    context->heapId = heapId;
}

void FieldChunkContext_FreeAnimator(FieldChunkContext *context) {
    if (context->srtAnimatorState != NULL) {
        FieldTerrainSRTAnimatorChunkState_ClearUsedFlag(context->srtAnimatorState);
        context->srtAnimatorState = NULL;
    }
}

void FieldG3DMapper_ReleaseGroundAnimSlot(FieldChunkContext *context) {
    if (context->srtAnimatorState != NULL) {
        FieldTerrainSRTAnimatorChunkState_ClearUsedFlag(context->srtAnimatorState);
    }
}

BOOL FieldChunkContext_HasAnimatorCore(FieldChunkContext *context) {
    if (context->srtAnimatorState != NULL) {
        return TRUE;
    }
    return FALSE;
}

FieldTerrainSRTAnimatorChunkState *FieldChunkContext_GetSRTAnimatorStateCore(FieldChunkContext *context) {
    return context->srtAnimatorState;
}

void FieldChunkLocator_Disable(FieldChunkLocator *locator) {
    locator->chunkId = FIELD_CHUNK_ID_NONE;
    VEC_Set(&locator->position, 0, 0, 0);
}

void FieldChunkLocator_SetChunkID(FieldChunkLocator *locator, u32 chunkId) {
    locator->chunkId = chunkId;
}

BOOL FieldChunkLocator_IsActive(FieldChunkLocator *locator) {
    if (locator->chunkId != FIELD_CHUNK_ID_NONE) {
        return TRUE;
    }
    return FALSE;
}

u32 FieldChunkLocator_GetChunkID(FieldChunkLocator *locator) {
    return locator->chunkId;
}

void FieldChunkLocator_SetPosition(FieldChunkLocator *locator, fx32 x, fx32 y, fx32 z) {
    VEC_Set(&locator->position, x, y, z);
}

void FieldChunkLocator_GetPosition(FieldChunkLocator *locator, VecFx32 *position) {
    *position = locator->position;
}

// Adds the terrain layers of the map's height areas at the position
void FieldG3DMapper_AppendHeightExHits(const FieldG3DMapper *mapper, const VecFx32 *position,
                                       FieldG3DMapperTerrain *output) {
    VecFx16 normal = { 0, FX16_ONE, 0 };
    s32 added = 0;
    u32 count = output->layerCount;
    s32 areaCount = HeightEx_GetAreaCount(mapper->heightEx);
    s32 z;
    s32 x;
    s32 i;

    x = position->x / FX32_CONST(16);
    z = position->z / FX32_CONST(16);

    for (i = 0; i < areaCount; i++) {
        if (HeightEx_IsPointInAreaAt(x, z, mapper->heightEx, i)) {
            s32 index;
            MapTerrainBuf *layer;

            added++;
            index = count + added - 1;
            if (index >= FIELD_G3D_MAPPER_LAYER_MAX) {
                break;
            }
            layer = &output->layers[index];
            layer->normal = normal;
            layer->tileType = HeightEx_GetAreaAttribute(i, mapper->heightEx);
            layer->height = HeightEx_GetAreaHeight(i, mapper->heightEx);
        }
    }
    output->layerCount += (u16)added;
}

void FieldG3DMapper_ResetDrawCalculationState(FieldG3DMapper *mapper) {
    s32 elapsed;
    s32 vcount;

    MI_CpuFill8(mapper->drawnChunkIndices, FIELD_G3D_MAPPER_DRAW_END, mapper->chunkCapacity);
    mapper->drawnChunkCount = 0;
    mapper->lastDrawnCount = mapper->nowDrawnCount;
    mapper->nowDrawnCount = 0;
    mapper->chunkSizeCapPassingChunkEndIdx = 0;
    elapsed = OS_GetVBlankCount() - mapper->loaderUpdateVBlank;
    if (elapsed >= 2) {
        mapper->nowDrawScanline = 0xff;
        mapper->maxConcurrentDrawChunkByteSize = 0;
        return;
    }
    vcount = GX_GetVCount();
    mapper->nowDrawScanline = vcount;
    if (vcount > 192 || vcount <= 10) {
        mapper->maxConcurrentDrawChunkByteSize = 0xf000;
        return;
    }
    mapper->maxConcurrentDrawChunkByteSize = 0xf000 - ((vcount - 10) << 10);
}

void FieldG3DMapper_StampFrame(FieldG3DMapper *mapper) {
    mapper->loaderUpdateVBlank = OS_GetVBlankCount();
}

// Inserts the chunk in the drawing order by the room its data leaves
void FieldG3DMapper_AddDrawableChunk(FieldG3DMapper *mapper, FieldChunk *chunk, u32 index) {
    u32 size;
    u32 otherSize;
    s32 margin;
    int i;

    if (FieldChunk_GetModel(chunk) != NULL && FieldChunk_IsActive(chunk)) {
        FieldChunk_GetRawDataLength(chunk, &size);
        margin = mapper->maxConcurrentDrawChunkByteSize - size;
        for (i = mapper->drawnChunkCount; i > 0; i--) {
            s32 otherMargin;

            FieldChunk_GetRawDataLength(mapper->chunkHandles[mapper->drawnChunkIndices[i - 1]].chunk, &otherSize);
            otherMargin = mapper->maxConcurrentDrawChunkByteSize - otherSize;
            if (otherMargin >= 0 && margin >= otherMargin) {
                break;
            }
            if (margin < 0) {
                break;
            }
            mapper->drawnChunkIndices[i] = mapper->drawnChunkIndices[i - 1];
        }
        mapper->drawnChunkIndices[i] = index;
        mapper->drawnChunkCount++;
    }
}

void FieldG3DMapper_CalculationRenderPassSplit(FieldG3DMapper *mapper) {
    s32 total = 0;
    int count;
    int i;

    mapper->chunkSizeCapPassingChunkEndIdx = 0;
    count = mapper->lastDrawnCount - (mapper->chunkCapacity - mapper->phase1MaxChunkCount);
    if (count > 0) {
        for (i = 0; i < count; i++) {
            u8 index = mapper->drawnChunkIndices[i];
            u32 size;

            if (index == FIELD_G3D_MAPPER_DRAW_END) {
                break;
            }
            FieldChunk_GetRawDataLength(mapper->chunkHandles[index].chunk, &size);
            total += size;
            if (mapper->maxConcurrentDrawChunkByteSize < total) {
                break;
            }
            mapper->chunkSizeCapPassingChunkEndIdx++;
        }
    }
}

BOOL FieldG3DMapper_CheckChunkDraw(FieldG3DMapper *mapper, u32 order, u32 pass, u32 *index) {
    u8 chunkIndex = mapper->drawnChunkIndices[order];

    if (chunkIndex == FIELD_G3D_MAPPER_DRAW_END) {
        return FALSE;
    }
    *index = chunkIndex;
    if (pass == FIELD_G3D_RENDER_PHASE_1) {
        if (order < mapper->chunkSizeCapPassingChunkEndIdx) {
            return TRUE;
        }
    } else {
        if (order >= mapper->chunkSizeCapPassingChunkEndIdx) {
            return TRUE;
        }
    }
    return FALSE;
}
