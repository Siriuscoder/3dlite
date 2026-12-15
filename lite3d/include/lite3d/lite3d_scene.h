/******************************************************************************
*	This file is part of lite3d (Light-weight 3d engine).
*	Copyright (C) 2026  Sirius (Korolev Nikita)
*
*	Lite3D is free software: you can redistribute it and/or modify
*	it under the terms of the GNU General Public License as published by
*	the Free Software Foundation, either version 3 of the License, or
*	(at your option) any later version.
*
*	Lite3D is distributed in the hope that it will be useful,
*	but WITHOUT ANY WARRANTY; without even the implied warranty of
*	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
*	GNU General Public License for more details.
*
*	You should have received a copy of the GNU General Public License
*	along with Lite3D.  If not, see <http://www.gnu.org/licenses/>.
*******************************************************************************/
#ifndef LITE3D_SCENE_H
#define	LITE3D_SCENE_H

#include <lite3d/lite3d_common.h>
#include <lite3d/lite3d_camera.h>
#include <lite3d/lite3d_list.h>
#include <lite3d/lite3d_mesh.h>
#include <lite3d/lite3d_material.h>
#include <lite3d/lite3d_array.h>
#include <lite3d/lite3d_lighting.h>

#define LITE3D_MULTI_RENDER_CHUNK_INVOCATION_BUFFER "MultiRenderChunkInvocationBuffer"
#define LITE3D_MULTI_RENDER_CHUNK_INVOCATION_INDEX_BUFFER "MultiRenderChunkInvocationIndexBuffer"

// Scene render flags
#define LITE3D_RENDER_OPAQUE                        ((uint32_t)0x1)
#define LITE3D_RENDER_TRANSPARENT                   ((uint32_t)0x1 << 1)
#define LITE3D_RENDER_CLEAN_COLOR_BUFF              ((uint32_t)0x1 << 2)
#define LITE3D_RENDER_CLEAN_DEPTH_BUFF              ((uint32_t)0x1 << 3)
#define LITE3D_RENDER_CLEAN_STENCIL_BUFF            ((uint32_t)0x1 << 4)
#define LITE3D_RENDER_DEPTH_TEST                    ((uint32_t)0x1 << 5)
#define LITE3D_RENDER_COLOR_OUTPUT                  ((uint32_t)0x1 << 6)
#define LITE3D_RENDER_DEPTH_OUTPUT                  ((uint32_t)0x1 << 7)
#define LITE3D_RENDER_STENCIL_OUTPUT                ((uint32_t)0x1 << 8)
#define LITE3D_RENDER_INSTANCING                    ((uint32_t)0x1 << 9)
#define LITE3D_RENDER_OCCLUSION_QUERY               ((uint32_t)0x1 << 10)
#define LITE3D_RENDER_OCCLUSION_CULLING             ((uint32_t)0x1 << 11)
#define LITE3D_RENDER_FRUSTUM_CULLING               ((uint32_t)0x1 << 12)
#define LITE3D_RENDER_CUSTOM_VISIBILITY_CHECK       ((uint32_t)0x1 << 13)
#define LITE3D_RENDER_SORT_OPAQUE_TO_NEAR           ((uint32_t)0x1 << 14)
#define LITE3D_RENDER_SORT_TRANSPARENT_TO_NEAR      ((uint32_t)0x1 << 15)
#define LITE3D_RENDER_SORT_OPAQUE_FROM_NEAR         ((uint32_t)0x1 << 16)
#define LITE3D_RENDER_SORT_TRANSPARENT_FROM_NEAR    ((uint32_t)0x1 << 17)
#define LITE3D_RENDER_POLYGON_OFFSET                ((uint32_t)0x1 << 18)
// Scene features
#define LITE3D_SCENE_FEATURE_MULTIRENDER                   ((uint32_t)0x1)

#define LITE3D_RENDER_DEFAULT (LITE3D_RENDER_OPAQUE | LITE3D_RENDER_TRANSPARENT | LITE3D_RENDER_SORT_TRANSPARENT_TO_NEAR | \
    LITE3D_RENDER_DEPTH_TEST | LITE3D_RENDER_COLOR_OUTPUT | LITE3D_RENDER_DEPTH_OUTPUT | LITE3D_RENDER_FRUSTUM_CULLING)

typedef struct lite3d_scene_stats
{
    int32_t trianglesRendered;
    int32_t verticesRendered;
    int32_t totalNodes;
    int32_t drawCalls;
    int32_t drawCallsInstanced;
    int32_t totalPieces;
    int32_t occludedPieces;
    int32_t totalMaterials;
    int32_t textureBinds;
    int32_t bufferBinds;
    int32_t materialsSwitch;
    int32_t drawSubCommands;
} lite3d_scene_stats;

typedef struct lite3d_scene_render_params
{
    uint16_t pass;
    int32_t priority;
    uint32_t flags;
} lite3d_scene_render_params;

typedef struct lite3d_scene
{
    lite3d_scene_node rootNode;
    lite3d_scene_stats stats;
    lite3d_list materialRenderUnits;
    lite3d_array stageOpague;
    lite3d_array stageTransparent;
    lite3d_array invalidatedUnits;
    lite3d_array seriesMatrixes;
    lite3d_array invocationBufferCPU;     // CPU Буфер с инфо по каждой draw команде (матрицы, индексы материалов и тд)
    lite3d_vbo *invocationBufferGPU;       // GPU Буфер с инфо по каждой draw команде (матрицы, индексы материалов и тд)
    lite3d_array invocationIndexBufferCPU;     // CPU Буфер с индексами draw команд
    lite3d_vbo *invocationIndexBufferGPU;       // GPU Буфер с индексами draw команд
    lite3d_camera *currentCamera;
    lite3d_bounding_vol aabb;
    uint32_t features;
    void *userdata;

    int (*beginDrawBatch)(struct lite3d_scene *scene, 
        struct lite3d_scene_node *node, struct lite3d_mesh_chunk *meshChunk, struct lite3d_material *material,
        const lite3d_scene_render_params *params);
    void (*nodeInFrustum)(struct lite3d_scene *scene, 
        struct lite3d_scene_node *node, struct lite3d_mesh_chunk *meshChunk, 
        struct lite3d_material *material, struct lite3d_bounding_vol *boundingVol, 
        struct lite3d_camera *camera, const lite3d_scene_render_params *params);
    void (*nodeOutOfFrustum)(struct lite3d_scene *scene, 
        struct lite3d_scene_node *node, struct lite3d_mesh_chunk *meshChunk, 
        struct lite3d_material *material, struct lite3d_bounding_vol *boundingVol,
        struct lite3d_camera *camera, const lite3d_scene_render_params *params);
    int (*customFrustumCheck)(struct lite3d_scene *scene, 
        struct lite3d_scene_node *node, struct lite3d_mesh_chunk *meshChunk, 
        struct lite3d_material *material, struct lite3d_bounding_vol *boundingVol,
        struct lite3d_camera *camera, const lite3d_scene_render_params *params);
    void (*beforeUpdateNodes)(struct lite3d_scene *scene, struct lite3d_camera *camera, const lite3d_scene_render_params *params);
    int (*beginSceneRender)(struct lite3d_scene *scene, struct lite3d_camera *camera, const lite3d_scene_render_params *params);
    void (*endSceneRender)(struct lite3d_scene *scene, struct lite3d_camera *camera, const lite3d_scene_render_params *params);
    void (*beginOpaqueStageRender)(struct lite3d_scene *scene, struct lite3d_camera *camera, const lite3d_scene_render_params *params);
    void (*beginBlendingStageRender)(struct lite3d_scene *scene, struct lite3d_camera *camera, const lite3d_scene_render_params *params);
} lite3d_scene;

LITE3D_CEXPORT void lite3d_scene_render(lite3d_scene *scene, lite3d_camera *camera, 
    const lite3d_scene_render_params *params);
LITE3D_CEXPORT int lite3d_scene_init(lite3d_scene *scene, uint32_t features);
LITE3D_CEXPORT void lite3d_scene_purge(lite3d_scene *scene);

LITE3D_CEXPORT int lite3d_scene_add_node(lite3d_scene *scene, lite3d_scene_node *node, lite3d_scene_node *baseNode);
LITE3D_CEXPORT int lite3d_scene_rebase_node(lite3d_scene *scene, lite3d_scene_node *node, lite3d_scene_node *baseNode);
LITE3D_CEXPORT int lite3d_scene_remove_node(lite3d_scene *scene, lite3d_scene_node *node);
LITE3D_CEXPORT int lite3d_scene_multirender_support(void);
LITE3D_CEXPORT int lite3d_scene_oocclusion_query_support(void);

LITE3D_CEXPORT int lite3d_scene_node_touch_material(struct lite3d_scene_node *node, 
    struct lite3d_mesh_chunk *meshChunk, struct lite3d_mesh_chunk *bbMeshChunk, 
    struct lite3d_material *material, uint32_t instancesCount);

#endif	/* LITE3D_SCENE_H */
