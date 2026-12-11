/******************************************************************************
 *	This file is part of lite3d (Light-weight 3d engine).
 *	Copyright (C) 2026 Sirius (Korolev Nikita)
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
#pragma once

#include <lite3dpp_pipeline/lite3dpp_pipeline_base.h>

namespace lite3dpp {
namespace lite3dpp_pipeline {

//- Deffered pipeline scenario ------------------------------------------------------
// 
// Render Target        | Stage                 | Material Pass     | Scene         |
// ---------------------|-----------------------|-------------------|---------------|
// MainDepth            | DepthBuildStage       | DepthPass         | MainScene     |
// ---------------------|-----------------------|-------------------|---------------|
// ShadowMap            | ShadowBuildStage      | ShadowPass        | MainScene     |
// ---------------------|-----------------------|-------------------|---------------|
// GIProbe              | GIStage               | GIProbePass       | MainScene     |
// GIProbe              | SkyBoxStage           | GIProbePass       | SkyBox        |
// ---------------------|-----------------------|-------------------|---------------|
// GBuffer              | GBufferBuildStage     | RenderPass        | MainScene     |
// ---------------------|-----------------------|-------------------|---------------|
// -                    | -                     | SSAO (compute)    | Compute       |
// -                    | -                     | Lighting (compute)| Compute       |
// -                    | -                     | SSGI + filters    | Compute       |
// -                    | -                     | Combine (compute) | Compute       |
// Combine              | DecalStage            | DecalPass         | MainScene     |
// Combine              | TransparentStage      | RenderPass        | MainScene     |
// ---------------------|-----------------------|-------------------|---------------|
// BLOOM                | BloomBuildStage       | RenderPass        | BigTri        |
// ---------------------|-----------------------|-------------------|---------------|
// PostProcess          | PostProcessStage      | RenderPass        | BigTri        |
// ---------------------|-----------------------|-------------------|---------------|

    class LITE3DPP_PIPELINE_EXPORT PipelineDeffered : public PipelineBase
    {
    public:

        PipelineDeffered(const String &name, const String &path, Main &main);

        void enableSSAO(bool flag);
        void enableSSGI(bool flag);
        void enableProbeGI(bool flag);
        void setSkyBoxEmission(float emission) override;

    protected:
        
        void loadFromConfigImpl(const ConfigurationReader &pipelineConfig) override;
        void unloadImpl() override;
        bool beginSceneRender(Scene *scene, Camera *camera, const lite3d_scene_render_params *params) override;
        void constructCameraPipeline(const ConfigurationReader &pipelineConfig, const String &cameraName,
            SceneGenerator &sceneGenerator) override;
        void constructSkyBoxPass(const ConfigurationReader &pipelineConfig, const String &cameraName,
            const ConfigurationWriter &mainCameraConfig) override;
        
        void createTextures(const ConfigurationReader &pipelineConfig, const String &cameraName);

        virtual void constructGBufferPass(const ConfigurationReader &pipelineConfig, const String &cameraName,
            SceneGenerator &sceneGenerator);
        virtual void constructDecalPass(const ConfigurationReader &pipelineConfig, const String &cameraName,
            SceneGenerator &sceneGenerator);
        virtual void constructSSAOPass(const String &cameraName);
        virtual void constructLightComputePass(const ConfigurationReader &pipelineConfig);
        virtual void constructSSGIPass(const String &cameraName);
        virtual void constructCombineComputePass(const ConfigurationReader &pipelineConfig);
        void computeSSAO();
        void computeLighting();
        void computeSSGI();
        void computeCombine();

    protected:

        ComputeShader *mSSAOComputeShader = nullptr;
        ComputeShader *mSSAOFilterShader = nullptr;
        ComputeShader *mLightComputeShader = nullptr;
        ComputeShader *mSSGIComputeShader = nullptr;
        ComputeShader *mSSGIFilterShader = nullptr;
        ComputeShader *mCombineComputeShader = nullptr;
        Texture *mGBufferTexture = nullptr;
        TextureImage *mSSAOTexture = nullptr;
        TextureImage *mSSAOTexture2 = nullptr;
        TextureImage *mDiffuseTexture = nullptr;
        TextureImage *mSpecularTexture = nullptr;
        TextureImage *mSSGITexture = nullptr;
        TextureImage *mSSGITexture2 = nullptr;
        RenderTarget *mGBufferPass = nullptr;
        bool mSSAOEnabled = false;
        bool mSSGIEnabled = false;
        bool mProbeGIEnabled = true;
        uint32_t halfResComputeLocalThreadsX = 16;
        uint32_t halfResComputeLocalThreadsY = 16;
        uint32_t fullResComputeLocalThreadsX = 16;
        uint32_t fullResComputeLocalThreadsY = 16;
    };
}}
