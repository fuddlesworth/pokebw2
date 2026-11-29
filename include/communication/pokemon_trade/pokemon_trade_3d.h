#ifndef POKEBW2_COMMUNICATION_POKEMON_TRADE_POKEMON_TRADE_3D_H
#define POKEBW2_COMMUNICATION_POKEMON_TRADE_POKEMON_TRADE_3D_H

#include "types.h"
#include "gfl/g3d/g3d_particle.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "struct_decls.h"

// The particles and the camera and emitter paths of the trade demo's 3D effects. The demo overlays 192 and 193
// allocate it and fill the fields left unknown here
struct PokemonTrade3DWork {
    ParticleSystem *systems[9];
    void *systemWork[9];
    // The sizes of the two sprites that the infrared trade's scene scales
    VecFx32 ircSpriteSizes[2];
    // The size of each of the four Pokémon sprites, as MultiCellSprite_GetScale gives it
    VecFx32 spriteSizes[4];
    G3DCurve *cameraPositionPath;
    G3DCurve *cameraTargetPath;
    // The paths that the two emitters follow
    G3DCurve *emitterPaths[2];
    SPLEmitter *emitters[2];
    // Whether the camera's paths have come to their end
    BOOL cameraPositionDone;
    BOOL cameraTargetDone;
    // The sprite of the demo's scenes
    CellActor *actor;
    void *resource;
    u8 paddingB8[2];
    HeapID heapId;
};

void PokemonTrade3D_CreateIcaStreamsForMode(PokemonTrade3DWork *work, int path);
void PokemonTrade3D_CreateIcaStreamsEnding(PokemonTrade3DWork *work);
void PokemonTrade3D_FreeParticleResources(PokemonTrade3DWork *work);
void PokemonTrade3D_InitParticleSystems(PokemonTrade3DWork *work);
void PokemonTrade3D_SetupParticleSystemsLow(PokemonTrade3DWork *work);
void PokemonTrade3D_SetupParticleSystemsHigh(PokemonTrade3DWork *work);
void PokemonTrade3D_ExitParticleManager(PokemonTrade3DWork *work, int count);
void PokemonTrade3D_InitTradeParticleSet(PokemonTrade3DWork *work);
void PokemonTrade3D_Init3DScene(PokemonTradeWork *work);
void PokemonTrade3D_Update3DScene(PokemonTradeWork *work);
void PokemonTrade3D_Delete3DScene(PokemonTradeWork *work);
void PokemonTrade3D_UploadCubeTextures(PokemonTradeWork *work);
void PokemonTrade3D_AddUnitAndInit(PokemonTradeWork *work, int sceneId);
void PokemonTrade3D_RemoveCurrentUnit(PokemonTradeWork *work);
// Adds the sprite of a Pokémon on a side, facing front or back, mirrored if asked and the species allows it
void PokemonTrade3D_AddPokemonMultiCellSprite(PokemonTradeWork *work, int side, BOOL front, PartyPkm *pkm, BOOL mirror);
// The same, but always facing front if asked
void PokemonTrade3D_AddPokemonMultiCellSpriteFlipped(PokemonTradeWork *work, int side, BOOL front, PartyPkm *pkm,
                                                     BOOL mirror, BOOL alwaysFront);
void PokemonTrade3D_AddPokemonMultiCellSpritePlain(PokemonTradeWork *work, int side, BOOL front, PartyPkm *pkm,
                                                   BOOL mirror);
void PokemonTrade3D_DeleteMultiCellSpriteSlot(PokemonTradeWork *work, int side);
void PokemonTrade3D_FadeTexturePalette(PokemonTradeWork *work);

#endif // POKEBW2_COMMUNICATION_POKEMON_TRADE_POKEMON_TRADE_3D_H
